#include <stdint.h>
#include <ti/devices/msp/msp.h>
#include "../inc/LaunchPad.h"
#include "LED.h"

void LED_Init(void){
  IOMUX->SECCFG.PINCM[0] = 0x00000081;
  IOMUX->SECCFG.PINCM[49] = 0x00000081;
  IOMUX->SECCFG.PINCM[56] = 0x00000081;
  IOMUX->SECCFG.PINCM[57] = 0x00000081;
  GPIOA->DOESET31_0 = 1U;
  GPIOB->DOESET31_0 = (1U<<22) | (1U<<26) | (1U<<27);
  GPIOA->DOUTCLR31_0 = 1U;
  GPIOB->DOUTCLR31_0 = (1U<<22) | (1U<<26) | (1U<<27);
}
void LED_On(uint32_t data){
  GPIOA->DOUTSET31_0 = data & 1U;
  GPIOB->DOUTSET31_0 = data & ((1U<<22)|(1U<<26)|(1U<<27));
}
void LED_Off(uint32_t data){
  GPIOA->DOUTCLR31_0 = data & 1U;
  GPIOB->DOUTCLR31_0 = data & ((1U<<22)|(1U<<26)|(1U<<27));
}
void LED_Toggle(uint32_t data){
  GPIOA->DOUTTGL31_0 = data & 1U;
  GPIOB->DOUTTGL31_0 = data & ((1U<<22)|(1U<<26)|(1U<<27));
}
