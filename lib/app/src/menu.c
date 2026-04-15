/**
 * @file menu.c
 * @brief 菜单系统模块实现
 */

#include "menu.h"
#include "oled.h"
#include "font.h"
#include "game.h"

// 当前选中的菜单项
static MenuID_t currentSelection = MENU_ID_IMAGE;

// 当前系统状态
static SystemState_t currentState = STATE_MENU;

// 菜单项名称（中文）
static const char* menuItemNames[MENU_ID_COUNT] = {
    "图像",
    "游戏"
};

// 菜单布局参数
#define MENU_TITLE_Y      4     // 标题Y坐标
#define MENU_LINE_Y       22    // 分隔线Y坐标
#define MENU_ITEM_START_Y 28    // 第一项Y坐标
#define MENU_ITEM_HEIGHT  20    // 每项高度
#define MENU_LEFT_MARGIN  24    // 文字左边距

/**
 * @brief 菜单系统初始化
 */
void MENU_Init(void) {
    currentSelection = MENU_ID_IMAGE;
    currentState = STATE_MENU;
}

/**
 * @brief 绘制菜单界面
 */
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
            // 选中项：反色背景
            OLED_DrawFilledRectangle(0, y - 2, 128, 18, OLED_COLOR_NORMAL);
            // 绘制选择指示箭头
            OLED_PrintASCIIString(6, y, ">", &afont12x6, OLED_COLOR_REVERSED);
            // 绘制菜单项文字 (反色)
            OLED_PrintString(MENU_LEFT_MARGIN, y, (char*)menuItemNames[i],
                            &font16x16, OLED_COLOR_REVERSED);
        } else {
            // 未选中项：正常显示
            OLED_PrintASCIIString(6, y, " ", &afont12x6, OLED_COLOR_NORMAL);
            OLED_PrintString(MENU_LEFT_MARGIN, y, (char*)menuItemNames[i],
                           &font16x16, OLED_COLOR_NORMAL);
        }
    }

    OLED_ShowFrame();
}

/**
 * @brief 菜单按键处理
 * @param key 按键码
 */
void MENU_HandleKey(KeyCode_t key) {
    switch (key) {
        case KEY1_PRESSED:
            // 切换到下一个菜单项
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
                    GAME_Init();  // 初始化游戏
                    break;
                default:
                    break;
            }
            break;

        case KEY3_PRESSED:
            // 在菜单状态下KEY3无作用
            break;

        default:
            break;
    }
}

/**
 * @brief 获取当前选中的菜单项
 * @return 菜单项ID
 */
MenuID_t MENU_GetSelection(void) {
    return currentSelection;
}

/**
 * @brief 获取当前系统状态
 * @return 系统状态
 */
SystemState_t MENU_GetState(void) {
    return currentState;
}

/**
 * @brief 设置系统状态
 * @param state 新的系统状态
 */
void MENU_SetState(SystemState_t state) {
    currentState = state;
}
