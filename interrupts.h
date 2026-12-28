#pragma once
#include <stdint.h>

#define INT_VBLANK  (1u << 0)
#define INT_LCD     (1u << 1)
#define INT_TIMER   (1u << 2)
#define INT_SERIAL  (1u << 3)
#define INT_JOYPAD  (1u << 4)

#define INT_VBLANK_VECTOR  0x0040
#define INT_LCD_VECTOR     0x0048
#define INT_TIMER_VECTOR   0x0050
#define INT_SERIAL_VECTOR  0x0058
#define INT_JOYPAD_VECTOR  0x0060

uint8_t interrupts_pending(void);
uint8_t get_IE(void);
uint8_t get_IF(void);
void write_IE(uint8_t value);
void write_IF(uint8_t value);
void set_IF_flag(uint8_t mask);
void clear_IF_flag(uint8_t mask);