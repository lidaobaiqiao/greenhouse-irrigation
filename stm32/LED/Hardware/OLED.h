#ifndef __OLED_H
#define __OLED_H

#include "stm32f10x.h"

/* 字库扩展字符：省略号（索引 95，OLED_ShowChar 传入 0x7F）。仅作字库接口，显示逻辑在上层。 */
#define OLED_CHAR_ELLIPSIS   0x7F

void OLED_Init(void);
void OLED_Clear(void);
void OLED_ShowChar(uint8_t Line, uint8_t Column, char Char);
void OLED_ShowString(uint8_t Line, uint8_t Column, char *String);
void OLED_ShowStringInv(uint8_t Line, uint8_t Column, char *String);	/*反色显示，用于选中高亮*/
void OLED_ShowNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length);
void OLED_ShowSignedNum(uint8_t Line, uint8_t Column, int32_t Number, uint8_t Length);
void OLED_ShowHexNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length);
void OLED_ShowBinNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length);

#endif
