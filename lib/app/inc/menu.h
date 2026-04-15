#ifndef __MENU_H__
#define __MENU_H__

#include "main.h"
#include "key.h"

// 菜单项ID
typedef enum {
    MENU_ID_IMAGE = 0,
    MENU_ID_GAME,
    MENU_ID_COUNT
} MenuID_t;

// 系统状态
typedef enum {
    STATE_MENU = 0,     // 菜单状态
    STATE_IMAGE,        // 图片显示状态
    STATE_GAME          // 游戏状态
} SystemState_t;

// 菜单系统初始化
void MENU_Init(void);

// 绘制菜单
void MENU_Draw(void);

// 菜单按键处理
void MENU_HandleKey(KeyCode_t key);

// 获取当前选中的菜单项
MenuID_t MENU_GetSelection(void);

// 获取当前系统状态
SystemState_t MENU_GetState(void);

// 设置系统状态
void MENU_SetState(SystemState_t state);

#endif // __MENU_H__
