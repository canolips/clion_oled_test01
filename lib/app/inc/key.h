#ifndef __KEY_H__
#define __KEY_H__

#include "main.h"

// 按键定义
typedef enum {
    KEY_NONE = 0,
    KEY1_PRESSED,   // KEY1按下 (PB12) - 菜单切换/游戏跳跃
    KEY2_PRESSED,   // KEY2按下 (PB13) - 菜单确认/游戏跳跃
    KEY3_PRESSED    // KEY3按下 (PB15) - 返回菜单
} KeyCode_t;

// 初始化按键扫描
void KEY_Init(void);

// 扫描按键（需周期性调用，建议10ms）
// 返回按下的按键码，无按键返回KEY_NONE
KeyCode_t KEY_Scan(void);

#endif // __KEY_H__
