#ifndef SRC_TIME_H_
#define SRC_TIME_H_

#include <stdint.h>

void SysTick_UpdateForNewClock(void);

void SysTick_Enable(void);
void SysTick_Disable(void);

void delay_us(uint32_t us);
void delay_ms(uint32_t ms);

#endif /* SRC_TIME_H_ */
