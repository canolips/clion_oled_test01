/**
 * @file key.c
 * @brief 按键扫描模块实现
 */

#include "key.h"

// 消抖时间定义 (单位: 扫描次数, 每次扫描约10ms)
#define KEY_DEBOUNCE_COUNT  2   // 20ms消抖

// 按键结构体
typedef struct {
    GPIO_TypeDef* port;
    uint16_t pin;
    uint8_t debounceCount;    // 消抖计数
    uint8_t lastState;        // 上次状态 (0=释放, 1=按下)
    uint8_t pressed;          // 按键按下事件标志
} Key_t;

// 按键配置数组 (按键按下为低电平)
static Key_t keys[3] = {
    {GPIOB, GPIO_PIN_12, 0, 0, 0},  // KEY1
    {GPIOB, GPIO_PIN_13, 0, 0, 0},  // KEY2
    {GPIOB, GPIO_PIN_15, 0, 0, 0}   // KEY3
};

// 上次扫描时间
static uint32_t lastScanTime = 0;

/**
 * @brief 初始化按键扫描
 */
void KEY_Init(void) {
    lastScanTime = 0;
    for (int i = 0; i < 3; i++) {
        keys[i].debounceCount = 0;
        keys[i].lastState = 0;
        keys[i].pressed = 0;
    }
}

/**
 * @brief 扫描按键状态
 * @return 按下的按键码，无按键返回KEY_NONE
 * @note 需周期性调用(建议10ms)，按键按下为低电平
 */
KeyCode_t KEY_Scan(void) {
    uint32_t currentTime = HAL_GetTick();

    // 确保至少间隔10ms扫描一次
    if (currentTime - lastScanTime < 10) {
        return KEY_NONE;
    }
    lastScanTime = currentTime;

    KeyCode_t result = KEY_NONE;

    for (int i = 0; i < 3; i++) {
        // 读取按键状态 (低电平表示按下)
        uint8_t pinState = (HAL_GPIO_ReadPin(keys[i].port, keys[i].pin) == GPIO_PIN_RESET) ? 1 : 0;

        if (pinState) {
            // 按键按下
            keys[i].debounceCount++;

            // 消抖完成后检测下降沿
            if (keys[i].debounceCount >= KEY_DEBOUNCE_COUNT) {
                if (keys[i].lastState == 0) {
                    // 从释放到按下的跳变
                    keys[i].pressed = 1;
                    result = (KeyCode_t)(i + 1);  // 返回按键码 (1, 2, 3)
                }
                keys[i].lastState = 1;
            }
        } else {
            // 按键释放
            keys[i].debounceCount = 0;
            keys[i].lastState = 0;
            keys[i].pressed = 0;
        }
    }

    return result;
}
