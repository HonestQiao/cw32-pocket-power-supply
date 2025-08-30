#ifndef _GPIO_H_
#define _GPIO_H_
#include "main.h"
void gpio_init(void);
void open_mos_out(void);
void close_mos_out(void);
uint8_t get_mos_out_state(void);
#endif
