/* 菜单状态机 PC 侧验证桩（不需要硬件）
 *
 * 做法：把真实的 menu.c 连同替身头文件一起编译，
 * 只把 OLED 和 Timer 两个底层换成内存实现，逻辑代码一行不改。
 * 断言检查：进得去 / 出得来 / 光标不丢 / 参数能改能存能放弃。
 */
#include <stdio.h>
#include <string.h>
#include <stdint.h>

#include "menu.h"
#include "Key.h"

/* ===================== 假 OLED：把 4 行 16 列入屏幕缓冲 ===================== */
static char g_scr[5][17];

void OLED_Init(void) {}
void OLED_Clear(void)
{
    int i;
    memset(g_scr, ' ', sizeof(g_scr));
    for (i = 0; i < 5; i++) g_scr[i][16] = '\0';   /* 定长缓冲必须显式终止 */
}

void OLED_ShowChar(uint8_t L, uint8_t C, char ch)
{
    if (L < 1 || L > 4 || C < 1 || C > 16) return;
    g_scr[L][C - 1] = ch;
}

void OLED_ShowString(uint8_t L, uint8_t C, char *s)
{
    uint8_t i;
    for (i = 0; s[i]; i++) OLED_ShowChar(L, (uint8_t)(C + i), s[i]);
}

void OLED_ShowStringInv(uint8_t L, uint8_t C, char *s) { OLED_ShowString(L, C, s); }

void OLED_ShowNum(uint8_t L, uint8_t C, uint32_t n, uint8_t Len)
{
    char b[16];
    sprintf(b, "%0*u", Len, (unsigned)n);
    OLED_ShowString(L, C, b);
}

/* ===================== 假 Timer ===================== */
static uint32_t g_tick = 1000;
uint32_t Timer_GetTick(void) { return g_tick; }

/* ===================== 断言 ===================== */
static int g_fail = 0;
static int g_pass = 0;

static void chk(int cond, const char *msg)
{
    if (cond) { printf("  \xE2\x9C\x93 %s\n", msg); g_pass++; }
    else      { printf("  \xE2\x9C\x97 %s\n", msg); g_fail++; }
}

static int has(int line, const char *s) { return strstr(g_scr[line], s) != NULL; }

static void dump(const char *tag)
{
    int i;
    printf("    [%s]\n", tag);
    for (i = 1; i <= 4; i++) printf("      |%-16s|\n", g_scr[i]);
}

/* ===================== 被测菜单表（与 main.c 一致的最小副本） ===================== */
static int16_t v_target  = 15;
static int16_t v_trigger = 10;
static int16_t v_timeout = 45;

static int g_page_entered = 0;
static int g_action_ran   = 0;

static void P_Status(void) { OLED_ShowString(1, 1, "STATUS"); OLED_ShowString(2, 1, "IDLE"); g_page_entered++; }
static void P_Status_T(void) { OLED_ShowString(2, 1, "IDLE"); }
static void P_Summary(void) { OLED_ShowString(1, 1, "SUMMARY"); }
static void A_Action(void) { g_action_ran++; OLED_ShowString(1, 1, "ACTIONED"); }

static void Commit(void)
{
    if (v_trigger >= v_target) v_trigger = (int16_t)(v_target - 1);
    if (v_trigger < 0) v_trigger = 0;
}

enum { ROOT, STATUS, CFG, TARGET, TRIGGER, TIMEOUT, SUMMARY, RUN, ACT, ACT1 };

static const MenuItem_t tab[] = {
    { "MAIN MENU",   NODE_MENU,   -1, STATUS,  -1, 0, 0, 0, 0,0,0, 0, 0 },
    { "1.Status",    NODE_PAGE,   ROOT, -1, CFG, P_Status, P_Status_T, 0, 0,0,0, 0, 0 },
    { "2.Config",    NODE_MENU,   ROOT, TARGET, RUN, 0, 0, 0, 0,0,0, 0, 0 },
    { "Target mm",   NODE_PARAM,  CFG, -1, TRIGGER, 0, 0, &v_target, 5, 30, 1, "mm", Commit },
    { "Trigger mm",  NODE_PARAM,  CFG, -1, TIMEOUT, 0, 0, &v_trigger, 0, 25, 1, "mm", Commit },
    { "Timeout min", NODE_PARAM,  CFG, -1, SUMMARY, 0, 0, &v_timeout, 1, 120, 5, "m", Commit },
    { "Summary",     NODE_PAGE,   CFG, -1, -1, P_Summary, 0, 0, 0,0,0, 0, 0 },
    { "3.Runtime",   NODE_MENU,   ROOT, -1, ACT, 0, 0, 0, 0,0,0, 0, 0 },
    { "4.Actions",   NODE_MENU,   ROOT, ACT1, -1, 0, 0, 0, 0,0,0, 0, 0 },
    { "Run It",      NODE_ACTION, ACT, -1, -1, A_Action, 0, 0, 0,0,0, 0, 0 }
};

int main(void)
{
    /* ---- 1. 上电：直接打开状态页 ---- */
    g_tick = 1000;
    Menu_Init(tab);
    Menu_Open(STATUS);
    chk(has(1, "STATUS"), "开机显示状态页标题");
    chk(g_page_entered == 1, "状态页 on_enter 被调用一次");

    /* ---- 2. 状态页按 OK 退回根列表 ---- */
    Menu_Update(KEY_OK_PRESS);
    chk(has(1, "MAIN MENU"), "状态页按 OK 回到根菜单");
    chk(has(2, ">1.Status"), "根菜单第 2 行有 '>' 光标");

    /* ---- 3. SW 下移 ---- */
    Menu_Update(KEY_SW_PRESS);
    chk(has(3, ">2.Config"), "SW 下移：光标到第 3 行 2.Config");

    /* ---- 4. OK 进入容器 Config ---- */
    Menu_Update(KEY_OK_PRESS);
    chk(has(1, "2.Config"), "进入 Config，标题切换");
    chk(has(2, ">Target mm"), "Config 首项带光标");

    /* ---- 5. BACK 回根，光标应停在 2.Config 上 ---- */
    Menu_Update(KEY_BACK_PRESS);
    chk(has(3, ">2.Config"), "BACK 回根后光标仍停在 2.Config");

    /* ---- 6. 再次进入并打开参数项 ---- */
    Menu_Update(KEY_OK_PRESS);          /* 进 Config */
    Menu_Update(KEY_OK_PRESS);          /* 打开 Target mm */
    chk(has(1, "Target mm"), "参数页标题正确");
    chk(has(2, "Value:"), "参数页显示 Value:");

    /* ---- 7. 编辑：SW 加一档 ---- */
    {
        int16_t before = v_target;
        Menu_Update(KEY_OK_PRESS);      /* 开始编辑 */
        Menu_Update(KEY_SW_PRESS);      /* +1 */
        chk(v_target == before + 1, "编辑态 SW 使目标值 +1");
        Menu_Update(KEY_OK_PRESS);      /* 保存 */
        chk(v_target == before + 1, "保存后数值保持");
    }

    /* ---- 8. 编辑后 BACK 放弃应恢复原值 ---- */
    {
        int16_t saved = v_target;
        Menu_Update(KEY_OK_PRESS);      /* 再进编辑 */
        Menu_Update(KEY_SW_PRESS);
        Menu_Update(KEY_SW_PRESS);
        chk(v_target == saved + 2, "编辑中连续 +2");
        Menu_Update(KEY_BACK_PRESS);    /* 放弃 */
        chk(v_target == saved, "BACK 放弃修改，数值恢复原值");
    }

    /* ---- 9. 参数回卷：从最大加一档回到最小 ---- */
    {
        Menu_Update(KEY_OK_PRESS);          /* 打开参数页（尚不可编辑） */
        Menu_Update(KEY_OK_PRESS);          /* 进入编辑态 */
        v_target = 30;                      /* 直接置到上限 */
        Menu_Update(KEY_SW_PRESS);          /* 上限 +1 应回卷 */
        chk(v_target == 5, "到上限后再 +1 回卷到下限 5");
        Menu_Update(KEY_BACK_PRESS);        /* 放弃并退回列表 */
    }

    /* ---- 10. ΔH 约束：trigger 不得 >= target ---- */
    {
        v_target = 15; v_trigger = 14;
        v_trigger = 15;                     /* 人为造出违规 */
        Commit();
        chk(v_trigger < v_target, "Commit 后 trigger < target（ΔH>=1）");
    }

    /* ---- 11. 动作节点：OK 执行 ---- */
    {
        Menu_Update(KEY_BACK_PRESS);        /* 回 Config 列表 */
        Menu_Update(KEY_BACK_PRESS);        /* 回根 */
        Menu_Update(KEY_SW_PRESS);          /* ->3.Runtime */
        Menu_Update(KEY_SW_PRESS);          /* ->4.Actions */
        chk(has(4, ">4.Actions"), "SW 两次到 4.Actions");
        Menu_Update(KEY_OK_PRESS);          /* 进 Actions */
        Menu_Update(KEY_OK_PRESS);          /* 执行 Run It */
        chk(g_action_ran == 1, "动作节点 OK 触发一次");
        dump("action result");
        Menu_Update(KEY_BACK_PRESS);        /* 回 Actions 列表 */
        chk(has(1, "4.Actions"), "动作页 BACK 回到列表");
    }

    /* ---- 12. 根菜单 BACK 不越界 ---- */
    {
        Menu_Update(KEY_BACK_PRESS);
        Menu_Update(KEY_BACK_PRESS);
        int before_fail = g_fail;
        Menu_Update(KEY_BACK_PRESS);
        chk(g_fail == before_fail && has(1, "MAIN MENU"), "根菜单 BACK 不越界，仍停在 MAIN MENU");
    }

    printf("\n结果：%d 通过，%d 失败\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
