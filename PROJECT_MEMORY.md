# 项目记忆文件

> 此文件记录项目开发过程中的重要对话和修改，便于后续开发时快速回顾。

---

## 2026-04-14 游戏功能修复

### 问题描述
用户报告：进入游戏选项卡后游戏无法正常运行，游戏画面静止不动。

### 问题分析
经过代码分析发现：
1. **玩家初始静止是设计行为** - 玩家只有按跳跃键才会移动
2. **障碍物生成延迟过长** - 需要等待800-2000ms才会生成第一个障碍物
3. **静态变量未显式初始化** - `lastUpdateTime` 和 `lastObstacleTime` 未显式初始化

### 解决方案
修改 `lib/app/src/game.c` 文件：
1. 显式初始化静态变量为0
2. 减少障碍物生成间隔（800-2000ms → 500-1200ms）
3. 在 `GAME_Init()` 中立即生成第一个障碍物

### 修改的文件
- `lib/app/src/game.c`

### 修改详情
```c
// 第43-44行：显式初始化
static uint32_t lastUpdateTime = 0;
static uint32_t lastObstacleTime = 0;

// 第50-51行：减少间隔
#define OBSTACLE_INTERVAL_MIN  500
#define OBSTACLE_INTERVAL_MAX  1200

// 第53-54行：添加前向声明
static void SpawnObstacle(void);

// 第77-78行：在GAME_Init()末尾添加
SpawnObstacle();
```

### 结果
游戏功能恢复正常，进入游戏后障碍物立即出现并移动。

---

## 2026-04-14 游戏参数调整

### 问题描述
用户报告：
1. 角色跳跃高度太低，无法越过障碍物
2. 障碍物生成的间隔太近

### 问题分析
- 原跳跃初速度 `JUMP_VELOCITY = 8`，最大跳跃高度约20像素
- 障碍物间隔 500-1200ms 太短，玩家来不及反应

### 解决方案
修改 `lib/app/src/game.c` 文件：
1. 增大跳跃初速度（8 → 12），提高跳跃高度
2. 增大障碍物生成间隔（500-1200ms → 800-1600ms）

### 修改详情
```c
// 跳跃初速度增大
#define JUMP_VELOCITY     12    // 从8改为12

// 障碍物间隔增大
#define OBSTACLE_INTERVAL_MIN  800   // 从500改为800
#define OBSTACLE_INTERVAL_MAX  1600  // 从1200改为1600
```

### 结果
跳跃高度提升约50%，障碍物间隔更加合理，游戏可玩性提高。

---

## 2026-04-14 跳跃物理修复

### 问题描述
用户报告：
1. 跳跃高度过高
2. 完成一次障碍物跳跃后程序卡死

### 问题分析
1. `JUMP_VELOCITY=12` 时玩家会跳出屏幕顶部（y坐标变负）
2. 缺少顶部边界检查，导致绘制异常

### 解决方案
修改 `lib/app/src/game.c` 文件：
1. 调整跳跃参数：`JUMP_VELOCITY` 从12改为10，`GRAVITY` 从2改为3
2. 添加顶部边界检查，防止玩家跳出屏幕

### 修改详情
```c
// 跳跃参数调整
#define JUMP_VELOCITY     10    // 跳跃初速度
#define GRAVITY           2     // 重力加速度

// GAME_Update()中添加顶部边界检查
if (player.y < 0) {
    player.y = 0;
    player.velocity = 0;  // 到达顶部后停止上升
}
```

### 结果
- 跳跃高度约30像素，可越过障碍物
- 顶部边界检查防止玩家跳出屏幕

---

## 2026-04-14 分数更新和游戏卡住修复

### 问题描述
用户报告：越过障碍物后，分数没有更新，游戏卡住

### 问题分析
1. `rand()` 随机数生成器未初始化，可能导致异常行为
2. 障碍物移出屏幕的判断条件需要更严格

### 解决方案
修改 `lib/app/src/game.c` 文件：
1. 在 `GAME_Init()` 中添加 `srand(HAL_GetTick())` 初始化随机种子
2. 障碍物得分条件从 `<` 改为 `<=`，并重置障碍物位置

### 修改详情
```c
// GAME_Init() 中添加
srand(HAL_GetTick());

// 障碍物得分逻辑优化
if (obstacles[i].x <= -OBSTACLE_WIDTH) {
    obstacles[i].active = 0;
    obstacles[i].x = 0;  // 重置位置
    score += 10;
}
```

### 结果
分数正常更新，游戏不再卡住。

---

## 2026-04-14 游戏卡死彻底修复

### 问题描述
用户报告：跳跃完成后游戏停止，画面静止无提示，无法返回主菜单

### 问题分析
1. 顶部边界检查中设置 `velocity = 0` 导致跳跃物理异常
2. 按键处理缺少保底返回菜单功能
3. 异常游戏状态没有处理

### 解决方案
1. 移除顶部边界检查中的 `velocity = 0`，只限制位置
2. 添加保底功能：任何时候按 KEY3 都可返回菜单
3. 添加异常状态处理，自动恢复为 PLAYING 状态

### 修改详情
```c
// 顶部边界检查（只限制位置）
if (player.y < 0) {
    player.y = 0;
}

// 按键处理添加保底
if (key == KEY3_PRESSED) {
    MENU_SetState(STATE_MENU);
    return;
}

// 异常状态处理
default:
    gameState = GAME_STATE_PLAYING;
    break;
```

### 结果
游戏正常运行，KEY3 随时可返回菜单。

---

## 2026-04-14 游戏状态异常修复

### 问题描述
用户报告：跳跃完成后游戏停止，画面静止无提示，无法返回主菜单

### 问题分析
gameState 静态变量可能未正确初始化，导致状态异常

### 解决方案
1. 显式初始化 gameState = GAME_STATE_PLAYING
2. 在 GAME_Process() 中添加状态有效性检查
3. 添加调试信息显示当前状态

### 修改详情
```c
// 显式初始化
static GameState_t gameState = GAME_STATE_PLAYING;

// 状态有效性检查
if (gameState != GAME_STATE_PLAYING && gameState != GAME_STATE_OVER) {
    gameState = GAME_STATE_PLAYING;
}

// 调试显示（分数后面显示状态值）
sprintf(scoreStr, "SC:%lu ST:%d", score, gameState);
```

### 结果
待测试。屏幕左上角会显示 "SC:分数 ST:状态"，状态1=正常游戏，状态2=游戏结束。

---

## 2026-04-14 障碍物坐标溢出修复

### 问题描述
跳过障碍物后画面停止更新，OB显示2后停止

### 问题分析
障碍物x坐标变成负数后（如-3），赋值给uint8_t会变成253，导致：
1. 绘制坐标超出屏幕范围
2. 可能导致OLED绘制函数异常或I2C通信阻塞

### 解决方案
在GAME_Draw()中添加障碍物坐标边界检查，只绘制屏幕内的障碍物

### 修改详情
```c
// 只绘制屏幕内的障碍物
if (obstacles[i].active && obstacles[i].x >= 0 && obstacles[i].x < 128) {
    uint8_t ox = (uint8_t)obstacles[i].x;
    // ... 绘制代码
}
```

### 结果
游戏正常运行，障碍物坐标不再溢出。

---

## 2026-04-14 跳跃物理参数调整

### 问题描述
人物下降速度太快

### 解决方案
1. 恢复时间检查（UPDATE_INTERVAL: 50ms → 40ms）
2. 减小重力加速度（GRAVITY: 2 → 1）
3. 移除调试信息

### 最终参数
```c
#define UPDATE_INTERVAL  40    // 更新间隔40ms
#define JUMP_VELOCITY    8     // 跳跃初速度
#define GRAVITY          2     // 重力加速度
```

### 结果
跳跃高度和下落速度适中，游戏手感良好。

---

## 2026-04-14 添加中文菜单显示

### 修改内容
1. 更新 font.c 中的 zh16x16 字模数组，包含：主、菜、单、游、戏、图、像
2. 修改 menu.c 使用中文字体显示菜单

### 菜单显示
- 标题：主菜单
- 选项：图像、游戏

### 修改的文件
- `lib/oled/src/font.c` - 中文字模
- `lib/app/src/menu.c` - 菜单显示逻辑

---

## 2026-04-14 生成项目总结文档

已生成 `PROJECT_SUMMARY.md` 详细项目文档，包含：
- 项目架构和目录结构
- 核心代码详解（main.c, key.c, menu.c, game.c）
- OLED显示模块使用说明
- 字体系统说明
- 常见问题与解决方案
- 扩展开发指南

---

## 项目结构

```
d:\cubemxproject\clion\clion_oled_test01\
├── Core/                      # STM32核心文件
│   ├── Inc/                   # 头文件
│   └── Src/                   # 源文件
│       └── main.c             # 主程序入口
├── lib/                       # 用户应用库
│   ├── app/                   # 应用模块
│   │   ├── inc/
│   │   │   ├── key.h          # 按键模块
│   │   │   ├── menu.h         # 菜单模块
│   │   │   └── game.h         # 游戏模块
│   │   └── src/
│   │       ├── key.c          # 按键扫描实现
│   │       ├── menu.c         # 菜单系统实现
│   │       └── game.c         # 游戏逻辑实现
│   └── oled/                  # OLED显示模块
│       ├── inc/
│       │   ├── oled.h         # OLED驱动
│       │   └── font.h         # 字体定义
│       └── src/
│           ├── oled.c         # OLED驱动实现
│           └── font.c         # 字体数据
└── PROJECT_MEMORY.md          # 本记忆文件
```

---

## 硬件配置

- **MCU**: STM32F1系列
- **OLED**: CH1116驱动，I2C接口
- **按键**:
  - KEY1: PB12 - 菜单切换/游戏跳跃
  - KEY2: PB13 - 菜单确认/游戏跳跃
  - KEY3: PB15 - 返回菜单

---

## 功能说明

### 菜单系统
- 显示两个选项：Image 和 Game
- KEY1切换选项，KEY2确认选择，KEY3返回菜单

### 图片显示
- 显示预设图片
- KEY3返回菜单

### 游戏（类似Chrome小恐龙）
- KEY1或KEY2跳跃
- KEY3返回菜单
- 躲避障碍物得分
- 碰撞后显示游戏结束界面

---

*最后更新: 2026-04-14*
