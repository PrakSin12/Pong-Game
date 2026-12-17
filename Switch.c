#include <stdint.h>
#include <ti/devices/msp/msp.h>
#include "Switch.h"

#define S1 (1U << 19)  // PB19
#define S2 (1U << 24)  // PB24

// PINCM index = datasheet PINCM number - 1
// PB19 = PINCM45 -> 44, PB24 = PINCM52 -> 51
#define PB19INDEX 44
#define PB24INDEX 51

volatile uint8_t s1Flag = 0;
volatile uint8_t s2Flag = 0;

void Switch_Init(void){

  // GPIO function + input enable
  IOMUX->SECCFG.PINCM[PB19INDEX] = 0x00040081;
  IOMUX->SECCFG.PINCM[PB24INDEX] = 0x00040081;

  GPIOB->DOE31_0 &= ~(S1 | S2);

  // Rising-edge detect: 2 bits per pin, 01 = rising edge
  // PB19 -> bits 7:6, PB24 -> bits 17:16 of POLARITY31_16
  GPIOB->POLARITY31_16 &= ~((3U << 6) | (3U << 16));
  GPIOB->POLARITY31_16 |=  ((1U << 6) | (1U << 16));

  // Clear pending flags, then unmask the two pins
  GPIOB->CPU_INT.ICLR = S1 | S2;
  GPIOB->CPU_INT.IMASK |= (S1 | S2);

  // GPIOB is in interrupt group 1 (IRQ 1) -> GROUP1_IRQHandler
  NVIC->ICPR[0] = (1U << 1);
  NVIC->ISER[0] = (1U << 1);
}

void Switch_ClearFlags(void){
  s1Flag = 0;
  s2Flag = 0;
  GPIOB->CPU_INT.ICLR = S1 | S2;
}

// Second ISR: button presses
void GROUP1_IRQHandler(void){

  uint32_t status = GPIOB->CPU_INT.RIS & (S1 | S2);

  GPIOB->CPU_INT.ICLR = status;   // acknowledge

  if(status & S1){
    s1Flag = 1;
  }
  if(status & S2){
    s2Flag = 1;
  }
}