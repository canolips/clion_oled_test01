/**
 * @file game.c
 * @brief 跳跃游戏模块实现 (类似Chrome小恐龙)
 */

#include "game.h"
#include "menu.h"
#include "oled.h"
#include "font.h"
#include <stdlib.h>
#include <stdio.h>

// 游戏参数定义
#define GROUND_Y          54    // 地面Y坐标
#define PLAYER_X          16    // 玩家X坐标(固定)
#define PLAYER_WIDTH      8     // 玩家宽度
#define PLAYER_HEIGHT     14    // 玩家高度
#define OBSTACLE_WIDTH    6     // 障碍物宽度
#define OBSTACLE_HEIGHT   12    // 障碍物高度
#define JUMP_VELOCITY     12    // 跳跃初速度
#define GRAVITY           2     // 重力加速度
#define GAME_SPEED        3     // 游戏速度(障碍物移动速度)
#define MAX_OBSTACLES     4     // 最大障碍物数量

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

// 游戏数据
static Player_t player;
static Obstacle_t obstacles[MAX_OBSTACLES];
static GameState_t gameState = GAME_STATE_PLAYING;  // 显式初始化
static uint32_t score = 0;
static uint32_t lastUpdateTime = 0;
static uint32_t lastObstacleTime = 0;

// 更新间隔(毫秒)
#define UPDATE_INTERVAL  40

// 障碍物生成间隔(毫秒)
#define OBSTACLE_INTERVAL_MIN  800
#define OBSTACLE_INTERVAL_MAX  1600

// 前向声明
static void SpawnObstacle(void);

/**
 * @brief 游戏初始化
 */
void GAME_Init(void) {
    // 初始化随机种子
    srand(HAL_GetTick());

    // 初始化玩家
    player.y = GROUND_Y - PLAYER_HEIGHT;
    player.velocity = 0;
    player.isJumping = 0;

    // 初始化障碍物
    for (int i = 0; i < MAX_OBSTACLES; i++) {
        obstacles[i].x = 0;
        obstacles[i].active = 0;
    }

    // 初始化游戏状态
    gameState = GAME_STATE_PLAYING;
    score = 0;
    lastUpdateTime = HAL_GetTick();
    lastObstacleTime = HAL_GetTick();

    // 立即生成第一个障碍物，让游戏开始就有动态元素
    SpawnObstacle();
}

/**
 * @brief 生成新障碍物
 */
static void SpawnObstacle(void) {
    for (int i = 0; i < MAX_OBSTACLES; i++) {
        if (!obstacles[i].active) {
            obstacles[i].x = 128;  // 从屏幕右侧出现
            obstacles[i].active = 1;
            break;
        }
    }
}

/**
 * @brief 检查碰撞
 * @return 1表示碰撞，0表示未碰撞
 */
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

            // 矩形碰撞检测
            if (playerRight > obsLeft && playerLeft < obsRight &&
                playerBottom > obsTop && playerTop < obsBottom) {
                return 1;
            }
        }
    }
    return 0;
}

/**
 * @brief 更新游戏状态
 */
static void GAME_Update(void) {
    uint32_t currentTime = HAL_GetTick();

    // 定时更新
    if (currentTime - lastUpdateTime < UPDATE_INTERVAL) {
        return;
    }
    lastUpdateTime = currentTime;

    // 更新玩家位置(重力)
    if (player.isJumping) {
        player.velocity -= GRAVITY;
        player.y -= player.velocity;

        // 检查顶部边界（只限制位置，不停止速度）
        if (player.y < 0) {
            player.y = 0;
        }

        // 检查是否落地
        if (player.y >= GROUND_Y - PLAYER_HEIGHT) {
            player.y = GROUND_Y - PLAYER_HEIGHT;
            player.velocity = 0;
            player.isJumping = 0;
        }
    }

    // 更新障碍物位置
    for (int i = 0; i < MAX_OBSTACLES; i++) {
        if (obstacles[i].active) {
            obstacles[i].x -= GAME_SPEED;

            // 障碍物离开屏幕（玩家成功躲避）
            if (obstacles[i].x <= -OBSTACLE_WIDTH) {
                obstacles[i].active = 0;
                obstacles[i].x = 0;  // 重置位置
                score += 10;  // 成功躲避得分
            }
        }
    }

    // 简化障碍物生成：固定间隔
    uint32_t timeSinceLastObstacle = currentTime - lastObstacleTime;
    if (timeSinceLastObstacle > 1000) {  // 固定1秒生成一个
        SpawnObstacle();
        lastObstacleTime = currentTime;
    }

    // 碰撞检测
    if (CheckCollision()) {
        gameState = GAME_STATE_OVER;
    }
}

/**
 * @brief 绘制游戏画面
 */
static void GAME_Draw(void) {
    OLED_NewFrame();

    // 绘制地面
    OLED_DrawLine(0, GROUND_Y, 127, GROUND_Y, OLED_COLOR_NORMAL);

    // 绘制玩家(简单的小人)
    uint8_t py = player.y;
    // 头
    OLED_DrawFilledCircle(PLAYER_X + 4, py + 3, 3, OLED_COLOR_NORMAL);
    // 身体
    OLED_DrawFilledRectangle(PLAYER_X + 2, py + 6, 4, 5, OLED_COLOR_NORMAL);
    // 腿
    OLED_DrawLine(PLAYER_X + 2, py + 11, PLAYER_X + 2, py + PLAYER_HEIGHT, OLED_COLOR_NORMAL);
    OLED_DrawLine(PLAYER_X + 5, py + 11, PLAYER_X + 5, py + PLAYER_HEIGHT, OLED_COLOR_NORMAL);

    // 绘制障碍物(仙人掌形状)
    for (int i = 0; i < MAX_OBSTACLES; i++) {
        if (obstacles[i].active && obstacles[i].x >= 0 && obstacles[i].x < 128) {
            uint8_t ox = (uint8_t)obstacles[i].x;
            uint8_t oy = GROUND_Y - OBSTACLE_HEIGHT;

            // 主干
            OLED_DrawFilledRectangle(ox + 2, oy, 2, OBSTACLE_HEIGHT, OLED_COLOR_NORMAL);
            // 左枝
            OLED_DrawFilledRectangle(ox, oy + 3, 2, 4, OLED_COLOR_NORMAL);
            // 右枝
            OLED_DrawFilledRectangle(ox + 4, oy + 5, 2, 3, OLED_COLOR_NORMAL);
        }
    }

    // 绘制分数
    char scoreStr[16];
    sprintf(scoreStr, "Score:%lu", (unsigned long)score);
    OLED_PrintASCIIString(2, 2, scoreStr, &afont8x6, OLED_COLOR_NORMAL);

    // 游戏结束显示
    if (gameState == GAME_STATE_OVER) {
        // 半透明遮罩效果(通过交替像素实现)
        for (int y = 20; y < 44; y++) {
            for (int x = 20; x < 108; x++) {
                if ((x + y) % 2 == 0) {
                    OLED_SetPixel(x, y, OLED_COLOR_NORMAL);
                }
            }
        }

        OLED_PrintASCIIString(36, 24, "GAME OVER", &afont12x6, OLED_COLOR_NORMAL);
        char finalScore[16];
        sprintf(finalScore, "Score: %lu", (unsigned long)score);
        OLED_PrintASCIIString(36, 40, finalScore, &afont8x6, OLED_COLOR_NORMAL);
    }

    OLED_ShowFrame();
}

/**
 * @brief 游戏主处理函数
 */
void GAME_Process(void) {
    // 状态有效性检查
    if (gameState != GAME_STATE_PLAYING && gameState != GAME_STATE_OVER) {
        gameState = GAME_STATE_PLAYING;  // 异常状态自动恢复
    }

    if (gameState == GAME_STATE_PLAYING) {
        GAME_Update();
    }
    GAME_Draw();
}

/**
 * @brief 游戏按键处理
 * @param key 按键码
 */
void GAME_HandleKey(KeyCode_t key) {
    // 任何时候按 KEY3 都可以返回菜单（保底功能）
    if (key == KEY3_PRESSED) {
        MENU_SetState(STATE_MENU);
        return;
    }

    switch (gameState) {
        case GAME_STATE_PLAYING:
            if ((key == KEY1_PRESSED || key == KEY2_PRESSED) && !player.isJumping) {
                // 跳跃
                player.velocity = JUMP_VELOCITY;
                player.isJumping = 1;
            }
            break;

        case GAME_STATE_OVER:
            if (key == KEY1_PRESSED || key == KEY2_PRESSED) {
                // 重新开始
                GAME_Init();
            }
            break;

        default:
            // 异常状态，重新初始化游戏
            gameState = GAME_STATE_PLAYING;
            break;
    }
}

/**
 * @brief 获取游戏状态
 * @return 游戏状态
 */
GameState_t GAME_GetState(void) {
    return gameState;
}
