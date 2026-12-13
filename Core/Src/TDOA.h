#ifndef SRC_TDOA_H_
#define SRC_TDOA_H_

#include <stdint.h>

void TDOA_Init(uint16_t awd_margin);
void TDOA_Enable(void);
void TDOA_Disable(void);

float TDOA_ComputeDirectionDegrees(void);
uint32_t TDOA_EarliestCaptureTick(void);

#endif /* SRC_TDOA_H_ */
