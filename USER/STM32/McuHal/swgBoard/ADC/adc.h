#ifndef ADC_H
#define ADC_H

#include "swgGlobals.h"

#define ADC_BUFFER_SIZE  2 // 2Í¨µÀ


void ADC_DMA_Init(void);
void Get_ADC_Values(uint16_t* pc2_value, uint16_t* pc3_value);
BOOLEAN adc_zhudian_on(void);
BOOLEAN adc_weidong_on(void);
#endif
