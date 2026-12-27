#include "interrupts.h"


static uint8_t IE;
static uint8_t IF;


uint8_t interrupts_pending(void) {
    return IE & IF & 0x1F;
}

uint8_t get_IE(void) {
    return IE;
}
uint8_t get_IF(void) {
    return IF;
}

void write_IE(uint8_t value) {
    IE = value;
}
void write_IF(uint8_t value) {
    IF = value;
}
void set_IF_flag(uint8_t mask) {
    IF |= mask & 0x1F;
}
void clear_IF_flag(uint8_t mask) {
    IF &= ~(mask & 0x1F);
}