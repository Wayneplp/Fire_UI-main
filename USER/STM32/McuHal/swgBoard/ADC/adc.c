#include "adc.h"

// DMA缓冲区
uint16_t ADC_Buffer[ADC_BUFFER_SIZE];
volatile uint16_t dma_transfer_complete = 0;

void ADC_DMA_Init(void)
{
    
    // swgDelay1s(2);
    DMA_ITConfig(DMA2_Stream0, DMA_IT_TC, DISABLE);
    DMA_Cmd(DMA2_Stream0, DISABLE);
    GPIO_InitTypeDef GPIO_InitStructure;
    ADC_InitTypeDef ADC_InitStructure;
    DMA_InitTypeDef DMA_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    // 1. 启用时钟
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC | RCC_AHB1Periph_DMA2, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_ADC1, ENABLE);

    // 2. 配置PC2和PC3为模拟输入
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2 | GPIO_Pin_3;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AN;
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;
    GPIO_Init(GPIOC, &GPIO_InitStructure);

    // 3. 配置DMA
    DMA_DeInit(DMA2_Stream0);  // 先复位DMA配置
    DMA_InitStructure.DMA_Channel = DMA_Channel_0;
    DMA_InitStructure.DMA_PeripheralBaseAddr = (uint32_t)&ADC1->DR;
    DMA_InitStructure.DMA_Memory0BaseAddr = (uint32_t)ADC_Buffer;
    DMA_InitStructure.DMA_DIR = DMA_DIR_PeripheralToMemory;
    DMA_InitStructure.DMA_BufferSize = ADC_BUFFER_SIZE;
    DMA_InitStructure.DMA_PeripheralInc = DMA_PeripheralInc_Disable;
    DMA_InitStructure.DMA_MemoryInc = DMA_MemoryInc_Enable;
    DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_HalfWord;
    DMA_InitStructure.DMA_MemoryDataSize = DMA_MemoryDataSize_HalfWord;
    DMA_InitStructure.DMA_Mode = DMA_Mode_Circular;
    DMA_InitStructure.DMA_Priority = DMA_Priority_High;
    DMA_InitStructure.DMA_FIFOMode = DMA_FIFOMode_Disable;         
    DMA_InitStructure.DMA_FIFOThreshold = DMA_FIFOThreshold_Full;
    DMA_InitStructure.DMA_MemoryBurst = DMA_MemoryBurst_Single;
    DMA_InitStructure.DMA_PeripheralBurst = DMA_PeripheralBurst_Single;
    DMA_Init(DMA2_Stream0, &DMA_InitStructure);

    // 4. 配置DMA中断
    NVIC_InitStructure.NVIC_IRQChannel = DMA2_Stream0_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
    
    // 5. 启用DMA传输完成中断
    DMA_ClearFlag(DMA2_Stream0, DMA_FLAG_TCIF0);  // 清除传输完成标志
    DMA_ITConfig(DMA2_Stream0, DMA_IT_TC, ENABLE);
    DMA_Cmd(DMA2_Stream0, ENABLE);

    // 6. 配置ADC
    ADC_DeInit();  // 先复位ADC配置
    ADC_InitStructure.ADC_Resolution = ADC_Resolution_12b;
    ADC_InitStructure.ADC_ScanConvMode = ENABLE;
    ADC_InitStructure.ADC_ContinuousConvMode = ENABLE;
    ADC_InitStructure.ADC_ExternalTrigConvEdge = ADC_ExternalTrigConvEdge_None;
    ADC_InitStructure.ADC_ExternalTrigConv = ADC_ExternalTrigConv_T1_CC1;
    ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right;
    ADC_InitStructure.ADC_NbrOfConversion = 2;
    ADC_Init(ADC1, &ADC_InitStructure);

    // 7. 配置ADC通道和采样时间
    ADC_RegularChannelConfig(ADC1, ADC_Channel_12, 1, ADC_SampleTime_144Cycles);
    ADC_RegularChannelConfig(ADC1, ADC_Channel_13, 2, ADC_SampleTime_144Cycles);

    // 8. 配置ADC DMA
    ADC_DMARequestAfterLastTransferCmd(ADC1, ENABLE);
    ADC_DMACmd(ADC1, ENABLE);
    // 9. 启用ADC并等待稳定
    ADC_Cmd(ADC1, ENABLE);
    //ADC_GetCalibrationFactor(ADC1);
    swgDelay1ms(10);  // 等待ADC稳定

    // 10. 启动ADC转换
    ADC_SoftwareStartConv(ADC1);
}



uint16_t pc2_value = 0;
uint16_t pc3_value = 0;
void DMA2_Stream0_IRQHandler(void)
{
    if(DMA_GetITStatus(DMA2_Stream0, DMA_IT_TCIF0) != RESET)
    {
        // 清除DMA传输完成标志
        DMA_ClearITPendingBit(DMA2_Stream0, DMA_IT_TCIF0);
        // 设置传输完成标志
        pc3_value = ADC_Buffer[0];
        pc2_value = ADC_Buffer[1];
        // swgPrt("pc2_value=%d,pc3_value=%d\n",pc2_value,pc3_value);
        // dma_transfer_complete = 1;
    }
}


BOOLEAN adc_zhudian_on(void)
{
    static uint16_t pc2_value_last = 1000;
        // swgPrt("pc2_value=%d\n",pc2_value);//靠近高压继电器，
    pc2_value_last = pc2_value*0.1+pc2_value_last*0.9;
    // swgPrt("\n主电：tmp=%d,last=%d\n",pc2_value,pc2_value_last);
    if(pc2_value_last> 400)
    {
        // clr_trig(41);
        return 1;
    }
    // set_trig(41);
    return 0;
}

//用作手动报警
BOOLEAN adc_weidong_on(void)
{
    static uint16_t pc3_value_last = 0;
        // swgPrt("pc3_value=%d\n",pc3_value);//靠近定位孔的
    
    pc3_value_last = pc3_value*0.1+pc3_value_last*0.9;
    // swgPrt("\n备电：tmp=%d,last=%d\n",pc3_value,pc3_value_last);
    if(pc3_value_last>400)
    {
        return 1;
    }
    return 0;
}   
