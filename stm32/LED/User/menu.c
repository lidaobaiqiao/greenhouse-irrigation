#include "menu.h"
#include "Key.h"
#include "OLED.h"
#include "Timer.h"

/* 屏幕 4 行 × 16 列（8x16 字库）
 * 第 1 列固定留给 '>' 光标，内容占第 2~16 列 = 15 字符。 */
#define MENU_COLS       15
#define MENU_ROWS       3      /* 内容区行数（第 2~4 行） */
#define MENU_BLINK_MS   250    /* 数值闪烁周期 */
#define MENU_TICK_MS    200    /* 页面 on_tick 的节流周期 */

/* 一层容器的上下文：本层节点、高亮项序号、窗口首行 */
typedef struct {
    uint8_t node;
    uint8_t cursor;
    uint8_t top;
} Level_t;

static const MenuItem_t *s_tab;

static Level_t s_stk[MENU_MAX_DEPTH];
static uint8_t s_depth;        /* 当前显示的列表层级 */
static uint8_t s_leafmode;     /* 1 = 正在显示叶子节点 */
static uint8_t s_leafnode;     /* 叶子节点索引 */

static int16_t  s_bak;         /* 参数编辑前的原值 */
static uint8_t  s_editing;
static uint8_t  s_shown;       /* 数值当前是否可见（闪烁用） */
static uint32_t s_blink_tick;
static uint32_t s_tick_last;   /* on_tick 节流计时 */

/* ===================== 排版小工具 ===================== */

/* 定宽拷贝：不足补空格，末尾加 '\0'。
 * 必须定宽，否则短行盖不住上一屏留下的长内容。 */
static void Menu_Fill(char *dst, const char *src)
{
    uint8_t i;
    for (i = 0; i < MENU_COLS && src[i] != '\0'; i++)
        dst[i] = src[i];
    for (; i < MENU_COLS; i++)
        dst[i] = ' ';
    dst[MENU_COLS] = '\0';
}

static void Menu_Line(uint8_t line, const char *text, uint8_t sel)
{
    char buf[MENU_COLS + 2];
    buf[0] = sel ? '>' : ' ';
    Menu_Fill(&buf[1], text);
    if (sel) OLED_ShowStringInv(line, 1, buf);
    else     OLED_ShowString(line, 1, buf);
}

static uint8_t Menu_Count(int8_t n)
{
    uint8_t k = 0;
    int8_t  c = s_tab[n].child;
    while (c >= 0) { k++; c = s_tab[c].sibling; }
    return k;
}

static int8_t Menu_Child(int8_t n, uint8_t k)
{
    int8_t c = s_tab[n].child;
    while (c >= 0 && k) { c = s_tab[c].sibling; k--; }
    return c;
}

/* 当前操作的节点：叶子模式下就是该叶子，列表模式下是光标所指项 */
static uint8_t Menu_Cur(void)
{
    if (s_leafmode) return s_leafnode;
    return (uint8_t)Menu_Child((int8_t)s_stk[s_depth].node, s_stk[s_depth].cursor);
}

/* ===================== 列表 ===================== */

static void Menu_DrawList(void)
{
    Level_t *lv = &s_stk[s_depth];
    uint8_t  n  = Menu_Count((int8_t)lv->node);
    uint8_t  i;
    char     buf[MENU_COLS + 2];

    Menu_Fill(buf, s_tab[lv->node].title);        /* 标题 = 本层容器标题 */
    OLED_ShowString(1, 1, buf);

    if (n == 0) return;

    /* 滚动窗口：保证高亮项永远落在 3 行可视区内 */
    if (lv->cursor < lv->top)
        lv->top = lv->cursor;
    else if (lv->cursor >= lv->top + MENU_ROWS)
        lv->top = (uint8_t)(lv->cursor - (MENU_ROWS - 1));

    for (i = 0; i < MENU_ROWS; i++)
    {
        int8_t c = Menu_Child((int8_t)lv->node, (uint8_t)(lv->top + i));
        if (c < 0)
        {
            Menu_Line((uint8_t)(i + 2), "", 0);    /* 显式写空白，盖掉残留 */
            continue;
        }
        Menu_Line((uint8_t)(i + 2), s_tab[c].title, (lv->top + i) == lv->cursor);
    }
}

/* ===================== 参数界面 ===================== */

static void Menu_DrawParam(void)
{
    uint8_t  node = s_leafnode;
    char     buf[MENU_COLS + 2];
    int16_t  v    = *s_tab[node].value;
    uint16_t mag  = (uint16_t)(v < 0 ? -v : v);

    Menu_Fill(buf, s_tab[node].title);
    OLED_ShowString(1, 1, buf);

    Menu_Fill(buf, "Value:");
    OLED_ShowString(2, 1, buf);

    OLED_ShowString(3, 1, "                ");     /* 先擦再画 */
    if (s_shown)
    {
        if (v < 0) OLED_ShowChar(3, 7, '-');
        OLED_ShowNum(3, 8, mag, 4);
        Menu_Fill(buf, s_tab[node].unit);
        OLED_ShowString(3, 13, buf);
    }

    Menu_Fill(buf, s_editing ? "SW:+ OK:save" : "OK:edit BK:back");
    OLED_ShowString(4, 1, buf);
}

/* ===================== 视图切换 ===================== */

static void Menu_ShowList(uint8_t depth)
{
    s_depth    = depth;
    s_leafmode = 0;
    s_editing  = 0;
    OLED_Clear();
    Menu_DrawList();
}

static void Menu_OpenLeaf(uint8_t node)
{
    s_leafmode   = 1;
    s_leafnode   = node;
    s_editing    = 0;
    s_shown      = 1;
    s_blink_tick = Timer_GetTick();

    OLED_Clear();

    if (s_tab[node].type == NODE_PARAM)  Menu_DrawParam();
    else if (s_tab[node].on_enter)       s_tab[node].on_enter();
}

/* ===================== 对外接口 ===================== */

void Menu_Init(const MenuItem_t *table)
{
    s_tab        = table;
    s_depth      = 0;
    s_leafmode   = 0;
    s_leafnode   = 0;
    s_editing    = 0;
    s_shown      = 1;
    s_blink_tick = Timer_GetTick();

    s_stk[0].node   = 0;
    s_stk[0].cursor = 0;
    s_stk[0].top    = 0;
}

void Menu_Reset(void)
{
    Menu_Init(s_tab);
    OLED_Clear();
    Menu_DrawList();
}

void Menu_Open(uint8_t node)
{
    if (s_tab == 0) return;
    if (node >= 1 && s_tab[node].type != NODE_MENU)
    {
        Menu_OpenLeaf(node);
    }
    else
    {
        Menu_ShowList(0);
    }
}

void Menu_Redraw(void)
{
    if (s_tab == 0) return;
    OLED_Clear();
    if (s_leafmode)
    {
        if (s_tab[s_leafnode].type == NODE_PARAM) Menu_DrawParam();
        else if (s_tab[s_leafnode].on_enter)      s_tab[s_leafnode].on_enter();
    }
    else
    {
        Menu_DrawList();
    }
}

void Menu_Update(uint8_t key)
{
    Level_t *lv;
    uint8_t  node;
    uint8_t  type;

    if (s_tab == 0) return;
    lv   = &s_stk[s_depth];
    node = Menu_Cur();
    type = s_tab[node].type;

    /* ================= 参数编辑 ================= */
    if (s_leafmode && type == NODE_PARAM && s_editing)
    {
        if (key & KEY_SW_PRESS)                        /* 加一档，到顶回卷 */
        {
            int32_t v = (int32_t)*s_tab[node].value + s_tab[node].vstep;
            if (v > s_tab[node].vmax) v = s_tab[node].vmin;
            *s_tab[node].value = (int16_t)v;
            s_shown      = 1;
            s_blink_tick = Timer_GetTick();
            Menu_DrawParam();
        }
        else if (key & KEY_OK_PRESS)                   /* 保存 */
        {
            s_editing = 0;
            if (s_tab[node].on_commit) s_tab[node].on_commit();
            Menu_DrawParam();
        }
        else if (key & KEY_BACK_PRESS)                 /* 放弃：恢复原值并退回 */
        {
            *s_tab[node].value = s_bak;
            Menu_ShowList(s_depth);
        }

        /* 未保存时数值闪烁，一眼看出"还在改" */
        if (s_editing && (Timer_GetTick() - s_blink_tick >= MENU_BLINK_MS))
        {
            s_blink_tick = Timer_GetTick();
            s_shown = !s_shown;
            Menu_DrawParam();
        }
        return;
    }

    /* ================= 列表导航 ================= */
    if (!s_leafmode)
    {
        uint8_t n = Menu_Count((int8_t)lv->node);

        if (key & KEY_SW_PRESS)                        /* 下移一项 */
        {
            if (n == 0) return;
            lv->cursor = (uint8_t)((lv->cursor + 1) % n);
            Menu_DrawList();
        }
        else if (key & KEY_OK_PRESS)                   /* 进入 */
        {
            int8_t c = Menu_Child((int8_t)lv->node, lv->cursor);
            if (c < 0) return;
            if (s_tab[c].type == NODE_MENU)
            {
                if (s_depth + 1 >= MENU_MAX_DEPTH) return;
                s_depth++;
                s_stk[s_depth].node   = (uint8_t)c;
                s_stk[s_depth].cursor = 0;
                s_stk[s_depth].top    = 0;
                Menu_ShowList(s_depth);
            }
            else
            {
                Menu_OpenLeaf((uint8_t)c);
            }
        }
        else if (key & KEY_BACK_PRESS)                 /* 返回上一层 */
        {
            if (s_depth == 0) return;                  /* 根菜单不再上退 */
            Menu_ShowList((uint8_t)(s_depth - 1));
        }
        return;
    }

    /* ================= 叶子节点 ================= */
    if (type == NODE_PARAM)
    {
        if (key & KEY_OK_PRESS)                        /* 开始编辑 */
        {
            s_bak        = *s_tab[node].value;
            s_editing    = 1;
            s_shown      = 1;
            s_blink_tick = Timer_GetTick();
            Menu_DrawParam();
        }
        else if (key & KEY_BACK_PRESS)
        {
            Menu_ShowList(s_depth);
        }
        return;
    }

    if (type == NODE_ACTION)
    {
        if (key & KEY_OK_PRESS)
        {
            OLED_Clear();
            if (s_tab[node].on_enter) s_tab[node].on_enter();
        }
        else if (key & KEY_BACK_PRESS)
        {
            Menu_ShowList(s_depth);
        }
        else if (s_tab[node].on_tick)
        {
            uint32_t now = Timer_GetTick();
            if (now - s_tick_last >= MENU_TICK_MS)
            {
                s_tick_last = now;
                s_tab[node].on_tick();
            }
        }
        return;
    }

    /* NODE_PAGE：BACK 或 OK 都退回它所在的父列表（页面本身没有"进入"动作），
     * 其余时间按 200ms 节流刷新，避免软 I2C 每圈主循环都刷屏。 */
    if (key & (KEY_BACK_PRESS | KEY_OK_PRESS))
    {
        Menu_ShowList(s_depth);
    }
    else if (s_tab[node].on_tick)
    {
        uint32_t now = Timer_GetTick();
        if (now - s_tick_last >= MENU_TICK_MS)
        {
            s_tick_last = now;
            s_tab[node].on_tick();
        }
    }
}
