#ifndef __FMQ_H
#define __FMQ_H

void FMQ_Init(void);
void FMQ_On(void);      /* 蜂鸣器响 */
void FMQ_Off(void);     /* 蜂鸣器停 */
void FMQ_Toggle(void);  /* 翻转（用于产生方波音调） */

#endif
