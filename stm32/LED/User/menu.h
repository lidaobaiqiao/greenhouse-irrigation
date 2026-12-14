#ifndef __MENU_H
#define __MENU_H

#include "stm32f10x.h"

/* ===================== 通用菜单框架 =====================
 * 整棵菜单树用一张静态 const 表描述，节点之间用 int8 索引互联
 * （-1 表示没有）。表可以任意顺序书写，无需前向声明，不占堆。
 *
 * 屏幕 4 行 × 16 列（8x16 字库），第 1 列留给 '>' 光标：
 *   NODE_MENU  —— 框架画「标题 + 子项列表」，超过 3 项自动滚动
 *   NODE_PARAM —— 框架画「标题 + 数值编辑」
 *   NODE_PAGE / NODE_ACTION —— 框架只清屏，整屏由 on_enter 自绘
 *
 * 导航模型：
 *   s_stk[] 存每一层容器的「节点 / 高亮项 / 窗口首行」，
 *   BACK 退回上一层时原样恢复，光标仍停在原来的项上。
 *   视图分两种：list（显示某一层的列表）和 leaf（显示一个叶子节点）。
 *
 * 三个按键（对应 Key.h 的 KEY_SW / KEY_OK / KEY_BACK）：
 *   SW   —— 列表下移 / 参数加一档
 *   OK   —— 进入 / 参数保存 / 动作执行
 *   BACK —— 返回上一层 / 参数放弃修改
 */

#define MENU_MAX_DEPTH   6

typedef enum {
    NODE_MENU   = 0,
    NODE_PAGE   = 1,
    NODE_PARAM  = 2,
    NODE_ACTION = 3
} MenuNodeType_t;

typedef struct {
    const char *title;
    uint8_t     type;

    int8_t      parent;     /* 父节点索引，根为 -1 */
    int8_t      child;      /* 首个子节点索引 */
    int8_t      sibling;    /* 下一个兄弟索引 */

    void      (*on_enter)(void);   /* PAGE/ACTION：画完整一屏（含标题） */
    void      (*on_tick)(void);    /* PAGE：周期局部刷新，不得清屏 */

    int16_t    *value;             /* PARAM：被编辑的变量 */
    int16_t     vmin;
    int16_t     vmax;
    int16_t     vstep;
    const char *unit;
    void      (*on_commit)(void);  /* PARAM：保存后回调 */
} MenuItem_t;

void Menu_Init(const MenuItem_t *table);
void Menu_Update(uint8_t key);   /* 每轮主循环调用一次，传 Key_Scan() 返回值 */
void Menu_Open(uint8_t node);    /* 上电直接显示某个叶子节点（开机状态页用） */
void Menu_Redraw(void);          /* 强制重画当前界面 */
void Menu_Reset(void);           /* 回到根菜单，光标归零并绘制 */

#endif
