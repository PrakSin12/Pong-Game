#ifndef SWITCH_H_
#define SWITCH_H_

#include <stdint.h>

// Set by the GPIO ISR, cleared by main
extern volatile uint8_t s1Flag;   // S1 (PB19) pressed
extern volatile uint8_t s2Flag;   // S2 (PB24) pressed

// Configures PB19/PB24 as rising-edge interrupt inputs
void Switch_Init(void);

// Clears both flags and any pending switch interrupts
void Switch_ClearFlags(void);

#endif