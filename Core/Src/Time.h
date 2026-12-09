#ifndef SRC_TIME_H_
#define SRC_TIME_H_

#include <stdint.h>

/* HCLK is fixed at 4 MHz. One SysTick is 10 us. */
#define HCLK_HZ            4000000U
#define SYSTICK_PERIOD_US  10U

void SysTick_Enable(void);
void SysTick_Disable(void);

void delay_us(uint32_t us);
void delay_ms(uint32_t ms);

#endif /* SRC_TIME_H_ */
