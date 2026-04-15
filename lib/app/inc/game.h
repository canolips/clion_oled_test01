#ifndef __GAME_H__
#define __GAME_H__

#include "main.h"
#include "key.h"

// 游戏状态
typedef enum {
    GAME_STATE_READY = 0,
    GAME_STATE_PLAYING,
    GAME_STATE_OVER
} GameState_t;

// 游戏初始化
void GAME_Init(void);

// 游戏主处理函数
void GAME_Process(void);

// 游戏按键处理
void GAME_HandleKey(KeyCode_t key);

// 获取游戏状态
GameState_t GAME_GetState(void);

#endif // __GAME_H__
