#ifndef SRC_ULTRASONIC_H_
#define SRC_ULTRASONIC_H_

#include <stdint.h>

#define ULTRASONIC_NO_ECHO  0xFFFFFFFFU

void Ultrasonic_Init(void);
void Ultrasonic_Enable(void);
void Ultrasonic_Disable(void);
uint32_t Ultrasonic_GetDistance(void);

#endif /* SRC_ULTRASONIC_H_ */
