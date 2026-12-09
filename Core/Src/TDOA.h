#ifndef SRC_TDOA_H_
#define SRC_TDOA_H_

#include <stdint.h>

/*
 * Init ADC/AWD for the mics.
 * awd_margin = half-window in 12-bit ADC counts around the measured baseline.
 *   e.g. 37 ≈ ±0.030 V at Vref = 3.3 V
 * Quiet room during init; we average a short burst, then set
 *   LT = baseline - margin, HT = baseline + margin.
 */
void TDOA_Init(uint16_t awd_margin);
void TDOA_Enable(void);
void TDOA_Disable(void);

/*
 * Far-field TDOA bearing from the three latched mic timestamps.
 * Returns angle in degrees: 0 = forward, + = right (toward mic3),
 * - = left (toward mic2). Mic1 is at the rear. Range roughly -180..+180.
 * Requires all three IgnoreSound_* latched with valid stamps.
 */
float TDOA_ComputeDirectionDegrees(void);
uint32_t TDOA_EarliestCaptureTick(void);

#endif /* SRC_TDOA_H_ */
