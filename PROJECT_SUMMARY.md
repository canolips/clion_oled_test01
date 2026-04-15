# STM32 OLED 项目总结文档

> 本文档详细介绍项目的架构设计和代码实现，方便开发者理解和修改代码。

---

## 一、项目概述

### 1.1 项目简介
本项目是基于 STM32F1 系列微控制器的 OLED 显示交互项目，实现了：
- 中文菜单界面
- 图片显示功能
- 跳跃游戏（类似Chrome小恐龙）

### 1.2 硬件配置
| 硬件 | 型号/参数 | 接口 |
|------|----------|------|
| MCU | STM32F1系列 | - |
| OLED | CH1116驱动 | I2C1 |
| KEY1 | 按键 | PB12 |
| KEY2 | 按键 | PB13 |
| KEY3 | 按键 | PB15 |

### 1.3 按键功能定义
| 按键 | 菜单状态 | 游戏状态 |
|------|----------|----------|
| KEY1 | 切换菜单项 | 跳跃 |
| KEY2 | 确认选择 | 跳跃 |
| KEY3 | 无作用 | 返回菜单 |

---

## 二、项目架构

### 2.1 目录结构
```
d:\cubemxproject\clion\clion_oled_test01\
├── Core/                          # STM32 HAL库和系统文件
│   ├── Inc/                       # 头文件
│   │   ├── main.h
│   │   ├── gpio.h
│   │   ├── i2c.h
│   │   └── ...
│   └── Src/                       # 源文件
│       ├── main.c                 # 主程序入口 ★
│       ├── gpio.c
│       ├── i2c.c
│       └── ...
├── Drivers/                       # STM32驱动库(CMSIS, HAL)
├── lib/                           # 用户应用库 ★
│   ├── app/                       # 应用模块
│   │   ├── inc/
│   │   │   ├── key.h              # 按键模块头文件
│   │   │   ├── menu.h             # 菜单模块头文件
│   │   │   └── game.h             # 游戏模块头文件
│   │   └── src/
│   │       ├── key.c              # 按键扫描实现
│   │       ├── menu.c             # 菜单系统实现
│   │       └── game.c             # 游戏逻辑实现
│   └── oled/                      # OLED显示模块
│       ├── inc/
│       │   ├── oled.h             # OLED驱动头文件
│       │   └── font.h             # 字体定义头文件
│       └── src/
│           ├── oled.c             # OLED驱动实现
│           └── font.c             # 字体数据
├── CMakeLists.txt
└── clion_oled_test01.ioc          # CubeMX配置文件
```

### 2.2 模块依赖关系
```
┌─────────────────────────────────────────────────────────────┐
│                        main.c                                │
│  (主循环、状态机)                                             │
└─────────────────────┬───────────────────────────────────────┘
                      │
        ┌─────────────┼─────────────┐
        ▼             ▼             ▼
   ┌─────────┐   ┌─────────┐   ┌─────────┐
   │ menu.c  │   │ key.c   │   │ game.c  │
   │ 菜单系统 │   │ 按键扫描 │   │ 游戏逻辑 │
   └────┬────┘   └────┬────┘   └────┬────┘
        │             │             │
        └─────────────┼─────────────┘
                      ▼
               ┌─────────────┐
               │   oled.c    │
               │  OLED驱动   │
               └──────┬──────┘
                      │
               ┌──────┴──────┐
               │   font.c    │
               │  字体数据   │
               └─────────────┘
```

### 2.3 状态机设计

系统采用状态机模式管理不同界面：

```
                    ┌──────────────┐
                    │ STATE_MENU   │
                    │   主菜单     │
                    └──────┬───────┘
                           │
           ┌───────────────┼───────────────┐
           │ KEY2确认      │               │ KEY2确认
           ▼               │               ▼
    ┌──────────────┐       │       ┌──────────────┐
    │ STATE_IMAGE  │       │       │ STATE_GAME   │
    │   图片显示   │       │       │   游戏      │
    └──────┬───────┘       │       └──────┬───────┘
           │               │              │
           │ KEY3          │              │ KEY3
           │               │              │
           └───────────────┴──────────────┘
```

---

## 三、核心代码详解

### 3.1 主程序 (main.c)

主程序负责系统初始化和主循环调度。

```c
// main.c 核心代码

int main(void)
{
  // 系统初始化
  HAL_Init();
  SystemClock_Config();
  MX_GPIO_Init();
  MX_I2C1_Init();

  // 应用初始化
  OLED_Init();
  KEY_Init();
  MENU_Init();

  // 主循环
  while (1)
  {
    // 按键扫描
    KeyCode_t key = KEY_Scan();

    // 根据系统状态处理（状态机模式）
    switch (MENU_GetState())
    {
      case STATE_MENU:
        MENU_HandleKey(key);  // 处理按键
        MENU_Draw();          // 绘制界面
        break;

      case STATE_IMAGE:
        OLED_NewFrame();
        OLED_DrawImage(0, 0, &hhcImg, OLED_COLOR_NORMAL);
        OLED_ShowFrame();
        if (key == KEY3_PRESSED) {
          MENU_SetState(STATE_MENU);
        }
        break;

      case STATE_GAME:
        GAME_HandleKey(key);  // 处理按键
        GAME_Process();       // 游戏主循环
        break;
    }

    HAL_Delay(10);  // 帧率控制：约100Hz
  }
}
```

**设计要点：**
- 使用 `MENU_GetState()` 获取当前系统状态
- 每个状态有独立的处理函数
- `HAL_Delay(10)` 控制主循环频率约100Hz

---

### 3.2 按键模块 (key.c / key.h)

#### 3.2.1 头文件定义
```c
// key.h

#ifndef __KEY_H__
#define __KEY_H__

#include "main.h"

// 按键码枚举
typedef enum {
    KEY_NONE = 0,
    KEY1_PRESSED,   // KEY1按下 (PB12)
    KEY2_PRESSED,   // KEY2按下 (PB13)
    KEY3_PRESSED    // KEY3按下 (PB15)
} KeyCode_t;

// 初始化按键扫描
void KEY_Init(void);

// 扫描按键（需周期性调用，建议10ms）
KeyCode_t KEY_Scan(void);

#endif
```

#### 3.2.2 按键扫描实现
```c
// key.c 核心实现

// 消抖时间定义
#define KEY_DEBOUNCE_COUNT  2   // 20ms消抖

// 按键结构体
typedef struct {
    GPIO_TypeDef* port;
    uint16_t pin;
    uint8_t debounceCount;    // 消抖计数
    uint8_t lastState;        // 上次状态
    uint8_t pressed;          // 按键按下事件标志
} Key_t;

// 按键配置 (按键按下为低电平)
static Key_t keys[3] = {
    {GPIOB, GPIO_PIN_12, 0, 0, 0},  // KEY1
    {GPIOB, GPIO_PIN_13, 0, 0, 0},  // KEY2
    {GPIOB, GPIO_PIN_15, 0, 0, 0}   // KEY3
};

KeyCode_t KEY_Scan(void) {
    // 确保至少间隔10ms扫描一次
    if (HAL_GetTick() - lastScanTime < 10) {
        return KEY_NONE;
    }
    lastScanTime = HAL_GetTick();

    KeyCode_t result = KEY_NONE;

    for (int i = 0; i < 3; i++) {
        // 读取按键状态 (低电平表示按下)
        uint8_t pinState = (HAL_GPIO_ReadPin(keys[i].port, keys[i].pin) == GPIO_PIN_RESET) ? 1 : 0;

        if (pinState) {
            keys[i].debounceCount++;
            if (keys[i].debounceCount >= KEY_DEBOUNCE_COUNT) {
                if (keys[i].lastState == 0) {
                    // 检测到下降沿（按下事件）
                    result = (KeyCode_t)(i + 1);
                }
                keys[i].lastState = 1;
            }
        } else {
            // 按键释放，重置状态
            keys[i].debounceCount = 0;
            keys[i].lastState = 0;
        }
    }

    return result;
}
```

**设计要点：**
- 采用消抖机制，防止按键抖动
- 只返回按下事件（下降沿），不返回持续按下状态
- 扫描间隔至少10ms

---

### 3.3 菜单模块 (menu.c / menu.h)

#### 3.3.1 头文件定义
```c
// menu.h

#ifndef __MENU_H__
#define __MENU_H__

#include "main.h"
#include "key.h"

// 菜单项ID枚举
typedef enum {
    MENU_ID_IMAGE = 0,
    MENU_ID_GAME,
    MENU_ID_COUNT
} MenuID_t;

// 系统状态枚举
typedef enum {
    STATE_MENU = 0,
    STATE_IMAGE,
    STATE_GAME
} SystemState_t;

void MENU_Init(void);
void MENU_Draw(void);
void MENU_HandleKey(KeyCode_t key);
SystemState_t MENU_GetState(void);
void MENU_SetState(SystemState_t state);

#endif
```

#### 3.3.2 菜单实现
```c
// menu.c 核心实现

// 菜单项名称（中文）
static const char* menuItemNames[MENU_ID_COUNT] = {
    "图像",
    "游戏"
};

// 菜单布局参数
#define MENU_TITLE_Y      4
#define MENU_LINE_Y       22
#define MENU_ITEM_START_Y 28
#define MENU_ITEM_HEIGHT  20
#define MENU_LEFT_MARGIN  24

void MENU_Draw(void) {
    OLED_NewFrame();

    // 绘制标题 "主菜单"
    OLED_PrintString(40, MENU_TITLE_Y, "主菜单", &font16x16, OLED_COLOR_NORMAL);

    // 绘制分隔线
    OLED_DrawLine(0, MENU_LINE_Y, 127, MENU_LINE_Y, OLED_COLOR_NORMAL);

    // 绘制菜单项
    for (int i = 0; i < MENU_ID_COUNT; i++) {
        uint8_t y = MENU_ITEM_START_Y + i * MENU_ITEM_HEIGHT;

        if (i == currentSelection) {
            // 选中项：反色背景 + 箭头
            OLED_DrawFilledRectangle(0, y - 2, 128, 18, OLED_COLOR_NORMAL);
            OLED_PrintASCIIString(6, y, ">", &afont12x6, OLED_COLOR_REVERSED);
            OLED_PrintString(MENU_LEFT_MARGIN, y, (char*)menuItemNames[i],
                            &font16x16, OLED_COLOR_REVERSED);
        } else {
            // 未选中项：正常显示
            OLED_PrintString(MENU_LEFT_MARGIN, y, (char*)menuItemNames[i],
                           &font16x16, OLED_COLOR_NORMAL);
        }
    }

    OLED_ShowFrame();
}

void MENU_HandleKey(KeyCode_t key) {
    switch (key) {
        case KEY1_PRESSED:
            // 循环切换菜单项
            currentSelection = (currentSelection + 1) % MENU_ID_COUNT;
            break;

        case KEY2_PRESSED:
            // 确认选择
            switch (currentSelection) {
                case MENU_ID_IMAGE:
                    currentState = STATE_IMAGE;
                    break;
                case MENU_ID_GAME:
                    currentState = STATE_GAME;
                    GAME_Init();
                    break;
            }
            break;
    }
}
```

**设计要点：**
- 使用中文字体 `font16x16` 显示菜单
- 选中项使用反色背景突出显示
- 状态通过 `MENU_SetState()` 切换

---

### 3.4 游戏模块 (game.c / game.h)

#### 3.4.1 头文件定义
```c
// game.h

#ifndef __GAME_H__
#define __GAME_H__

#include "main.h"
#include "key.h"

// 游戏状态枚举
typedef enum {
    GAME_STATE_READY = 0,
    GAME_STATE_PLAYING,
    GAME_STATE_OVER
} GameState_t;

void GAME_Init(void);
void GAME_Process(void);
void GAME_HandleKey(KeyCode_t key);
GameState_t GAME_GetState(void);

#endif
```

#### 3.4.2 游戏参数配置
```c
// game.c 参数定义

#define GROUND_Y          54    // 地面Y坐标
#define PLAYER_X          16    // 玩家X坐标(固定)
#define PLAYER_WIDTH      8     // 玩家宽度
#define PLAYER_HEIGHT     14    // 玩家高度
#define OBSTACLE_WIDTH    6     // 障碍物宽度
#define OBSTACLE_HEIGHT   12    // 障碍物高度
#define JUMP_VELOCITY     12    // 跳跃初速度
#define GRAVITY           2     // 重力加速度
#define GAME_SPEED        3     // 游戏速度
#define MAX_OBSTACLES     4     // 最大障碍物数量
#define UPDATE_INTERVAL   40    // 更新间隔(ms)
```

#### 3.4.3 数据结构
```c
// 玩家结构体
typedef struct {
    int16_t y;              // Y坐标
    int16_t velocity;       // 垂直速度
    uint8_t isJumping;      // 是否在跳跃
} Player_t;

// 障碍物结构体
typedef struct {
    int16_t x;              // X坐标
    uint8_t active;         // 是否激活
} Obstacle_t;

// 游戏数据（静态变量）
static Player_t player;
static Obstacle_t obstacles[MAX_OBSTACLES];
static GameState_t gameState = GAME_STATE_PLAYING;
static uint32_t score = 0;
```

#### 3.4.4 游戏初始化
```c
void GAME_Init(void) {
    srand(HAL_GetTick());  // 初始化随机种子

    // 初始化玩家
    player.y = GROUND_Y - PLAYER_HEIGHT;
    player.velocity = 0;
    player.isJumping = 0;

    // 初始化障碍物
    for (int i = 0; i < MAX_OBSTACLES; i++) {
        obstacles[i].x = 0;
        obstacles[i].active = 0;
    }

    gameState = GAME_STATE_PLAYING;
    score = 0;
    lastUpdateTime = HAL_GetTick();
    lastObstacleTime = HAL_GetTick();

    SpawnObstacle();  // 立即生成第一个障碍物
}
```

#### 3.4.5 跳跃物理
```c
// 更新玩家位置(重力)
if (player.isJumping) {
    player.velocity -= GRAVITY;  // 重力减速
    player.y -= player.velocity; // 更新位置

    // 顶部边界检查
    if (player.y < 0) {
        player.y = 0;
    }

    // 落地检测
    if (player.y >= GROUND_Y - PLAYER_HEIGHT) {
        player.y = GROUND_Y - PLAYER_HEIGHT;
        player.velocity = 0;
        player.isJumping = 0;
    }
}
```

**跳跃物理说明：**
- `velocity` 为正时向上移动
- 每帧 `velocity` 减少 `GRAVITY`
- `y -= velocity` 实现位移
- 落地时重置状态

#### 3.4.6 碰撞检测
```c
static uint8_t CheckCollision(void) {
    uint8_t playerLeft = PLAYER_X;
    uint8_t playerRight = PLAYER_X + PLAYER_WIDTH;
    uint8_t playerTop = player.y;
    uint8_t playerBottom = player.y + PLAYER_HEIGHT;

    for (int i = 0; i < MAX_OBSTACLES; i++) {
        if (obstacles[i].active) {
            uint8_t obsLeft = obstacles[i].x;
            uint8_t obsRight = obstacles[i].x + OBSTACLE_WIDTH;
            uint8_t obsTop = GROUND_Y - OBSTACLE_HEIGHT;
            uint8_t obsBottom = GROUND_Y;

            // 矩形碰撞检测（AABB）
            if (playerRight > obsLeft && playerLeft < obsRight &&
                playerBottom > obsTop && playerTop < obsBottom) {
                return 1;
            }
        }
    }
    return 0;
}
```

#### 3.4.7 绘制函数
```c
static void GAME_Draw(void) {
    OLED_NewFrame();

    // 绘制地面
    OLED_DrawLine(0, GROUND_Y, 127, GROUND_Y, OLED_COLOR_NORMAL);

    // 绘制玩家(简单的小人)
    uint8_t py = player.y;
    OLED_DrawFilledCircle(PLAYER_X + 4, py + 3, 3, OLED_COLOR_NORMAL);    // 头
    OLED_DrawFilledRectangle(PLAYER_X + 2, py + 6, 4, 5, OLED_COLOR_NORMAL); // 身体
    OLED_DrawLine(PLAYER_X + 2, py + 11, PLAYER_X + 2, py + PLAYER_HEIGHT, OLED_COLOR_NORMAL); // 左腿
    OLED_DrawLine(PLAYER_X + 5, py + 11, PLAYER_X + 5, py + PLAYER_HEIGHT, OLED_COLOR_NORMAL); // 右腿

    // 绘制障碍物(仙人掌形状)
    for (int i = 0; i < MAX_OBSTACLES; i++) {
        // 边界检查：只绘制屏幕内的障碍物
        if (obstacles[i].active && obstacles[i].x >= 0 && obstacles[i].x < 128) {
            uint8_t ox = (uint8_t)obstacles[i].x;
            uint8_t oy = GROUND_Y - OBSTACLE_HEIGHT;
            // ... 绘制仙人掌形状
        }
    }

    // 绘制分数
    char scoreStr[16];
    sprintf(scoreStr, "Score:%lu", (unsigned long)score);
    OLED_PrintASCIIString(2, 2, scoreStr, &afont8x6, OLED_COLOR_NORMAL);

    // 游戏结束显示
    if (gameState == GAME_STATE_OVER) {
        // 显示 GAME OVER 和最终分数
    }

    OLED_ShowFrame();
}
```

**注意事项：**
- 障碍物坐标检查 `obstacles[i].x >= 0 && obstacles[i].x < 128` 防止负数坐标溢出

#### 3.4.8 按键处理
```c
void GAME_HandleKey(KeyCode_t key) {
    // KEY3 随时可返回菜单
    if (key == KEY3_PRESSED) {
        MENU_SetState(STATE_MENU);
        return;
    }

    switch (gameState) {
        case GAME_STATE_PLAYING:
            // KEY1/KEY2 跳跃
            if ((key == KEY1_PRESSED || key == KEY2_PRESSED) && !player.isJumping) {
                player.velocity = JUMP_VELOCITY;
                player.isJumping = 1;
            }
            break;

        case GAME_STATE_OVER:
            // KEY1/KEY2 重新开始
            if (key == KEY1_PRESSED || key == KEY2_PRESSED) {
                GAME_Init();
            }
            break;
    }
}
```

---

## 四、OLED显示模块

### 4.1 显示流程
```
OLED_NewFrame()     → 清空显存
    ↓
OLED_DrawXXX()      → 绘制图形到显存
    ↓
OLED_ShowFrame()    → 将显存内容发送到屏幕
```

### 4.2 常用绘图函数
| 函数 | 说明 |
|------|------|
| `OLED_NewFrame()` | 清空显存，开始新帧 |
| `OLED_ShowFrame()` | 显示当前帧 |
| `OLED_SetPixel(x, y, color)` | 设置像素点 |
| `OLED_DrawLine(x1, y1, x2, y2, color)` | 画线 |
| `OLED_DrawFilledRectangle(x, y, w, h, color)` | 画填充矩形 |
| `OLED_DrawFilledCircle(x, y, r, color)` | 画填充圆 |
| `OLED_PrintASCIIString(x, y, str, font, color)` | 显示ASCII字符串 |
| `OLED_PrintString(x, y, str, font, color)` | 显示中文字符串 |
| `OLED_DrawImage(x, y, img, color)` | 显示图片 |

### 4.3 颜色模式
```c
OLED_COLOR_NORMAL   // 正常模式（黑底白字）
OLED_COLOR_REVERSED // 反色模式（白底黑字）
```

---

## 五、字体系统

### 5.1 字体结构
```c
// ASCII字体
typedef struct ASCIIFont {
    uint8_t h;          // 高度
    uint8_t w;          // 宽度
    uint8_t *chars;     // 字模数据
} ASCIIFont;

// 中文字体
typedef struct Font {
    uint8_t h;              // 高度
    uint8_t w;              // 宽度
    const uint8_t *chars;   // 字库数据
    uint8_t len;            // 字库长度
    const ASCIIFont *ascii; // 缺省ASCII字体
} Font;
```

### 5.2 可用字体
| 字体 | 尺寸 | 说明 |
|------|------|------|
| `afont8x6` | 8×6 | ASCII小字体 |
| `afont12x6` | 12×6 | ASCII中字体 |
| `afont16x8` | 16×8 | ASCII大字体 |
| `font16x16` | 16×16 | 中文字体 |

### 5.3 添加中文字模
使用波特律动LED取模工具生成字模后，添加到 `font.c`：

```c
const uint8_t zh16x16[][36] = {
/* 主 */ {0xe4,0xb8,0xbb,  /* UTF-8编码(3字节) */
          0x00,0x00,0x08,0x08,... /* 字模数据(32字节) */},
/* 菜 */ {...},
// ...
};
```

---

## 六、常见问题与解决方案

### 6.1 游戏卡死问题
**原因：** 障碍物x坐标变成负数后，转成uint8_t变成大正数，导致绘制坐标异常。

**解决：** 绘制时检查坐标范围：
```c
if (obstacles[i].x >= 0 && obstacles[i].x < 128) {
    // 绘制
}
```

### 6.2 中文显示乱码
**原因：** 编译器字符集不是UTF-8。

**解决：** 在编译选项中添加 `-fexec-charset=UTF-8`

### 6.3 按键无响应
**原因：** 消抖时间设置不当或扫描间隔过长。

**解决：** 确保主循环延时约10ms，消抖次数2-3次。

---

## 七、扩展指南

### 7.1 添加新菜单项
1. 在 `menu.h` 的 `MenuID_t` 枚举中添加新ID
2. 在 `menu.c` 的 `menuItemNames` 数组中添加名称
3. 在 `MENU_HandleKey()` 中添加处理逻辑
4. 在 `main.c` 的状态机中添加新状态处理

### 7.2 修改游戏参数
在 `game.c` 开头的宏定义中修改：
```c
#define JUMP_VELOCITY     12    // 增大=跳得更高
#define GRAVITY           2     // 增大=下落更快
#define GAME_SPEED        3     // 增大=障碍物移动更快
```

### 7.3 添加新功能模块
1. 在 `lib/app/inc/` 创建头文件
2. 在 `lib/app/src/` 创建实现文件
3. 在 `CMakeLists.txt` 添加源文件
4. 在 `main.c` 包含头文件并调用

---

## 八、开发环境配置

### 8.1 所需工具
- STM32CubeMX - 硬件配置
- CLion 或 Keil - 代码开发
- OpenOCD 或 ST-Link - 程序烧录

### 8.2 编译配置
确保CMakeLists.txt中包含所有源文件：
```cmake
file(GLOB_RECURSE SOURCES
    "Core/Src/*.c"
    "Drivers/STM32F1xx_HAL_Driver/Src/*.c"
    "lib/app/src/*.c"
    "lib/oled/src/*.c"
)
```

---

/*------------user----------------------
static关键字：
1.生命周期为整个程序
2.作用域为当前文件，即使别的文件extern也无法访问




*/


*文档版本: 1.0*
*最后更新: 2026-04-14*
