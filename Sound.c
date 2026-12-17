
#include <stdint.h>
#include <ti/devices/msp/msp.h>
#include "Sound.h"
#include "../inc/DAC5.h"

#define SOUND_RATE 11025U
#define DAC_MID 16U

// 32-sample sine wave, centered at 16
static const uint8_t sineWave[32] = {
  16,19,22,24,27,29,30,31,
  31,31,30,29,27,24,22,19,
  16,13,10,8,5,3,2,1,
  1,1,2,3,5,8,10,13
};

static volatile uint32_t soundCount = 0;
static volatile uint32_t phaseAccumulator = 0;
static volatile uint32_t phaseIndex = 0;
static volatile uint32_t soundFrequency = 440;
static volatile uint32_t soundVolume = 8;

static void Sound_StartTone(uint32_t frequency,
                            uint32_t durationMs){

  // Do not restart an active sound.
  if(soundCount != 0U){
    return;
  }

  SysTick->CTRL = 0;

  soundFrequency = frequency;
  soundVolume = 8;

  phaseAccumulator = 0;
  phaseIndex = 0;

  soundCount = (SOUND_RATE * durationMs) / 1000U;

  SysTick->LOAD = (80000000U / SOUND_RATE) - 1U;
  SysTick->VAL = 0;

  SysTick->CTRL = 0x07;
}

void Sound_Init(void){

  soundCount = 0;
  phaseAccumulator = 0;
  phaseIndex = 0;

  SysTick->CTRL = 0;

  DAC5_Init();
  DAC5_Out(DAC_MID);
}

void SysTick_Handler(void){

  uint32_t sample;
  uint32_t scaled;
  uint32_t increment;

  if(soundCount > 0U){

    // Advance sine wave according to selected frequency
    increment = soundFrequency * 32U;

    phaseAccumulator += increment;

    while(phaseAccumulator >= SOUND_RATE){
      phaseAccumulator -= SOUND_RATE;
      phaseIndex = (phaseIndex + 1U) & 31U;
    }

    sample = sineWave[phaseIndex];

    // Reduce volume to keep DAC output moderate
    if(sample >= DAC_MID){
      scaled = DAC_MID +
               ((sample - DAC_MID) * soundVolume) / 8U;
    }
    else{
      scaled = DAC_MID -
               ((DAC_MID - sample) * soundVolume) / 8U;
    }

    DAC5_Out(scaled);

    soundCount--;

    if(soundCount == 0U){
      DAC5_Out(DAC_MID);
      SysTick->CTRL = 0;
    }

  }else{

    DAC5_Out(DAC_MID);
    SysTick->CTRL = 0;
  }
}

// Player or CPU paddle hits the ball
void Sound_Shoot(void){
  Sound_StartTone(440U, 120U);
}

// Player scores
void Sound_Killed(void){
  Sound_StartTone(880U, 250U);
}

// CPU scores
void Sound_Explosion(void){
  Sound_StartTone(220U, 250U);
}

// Compatibility functions
void Sound_Fastinvader1(void){ Sound_Shoot(); }
void Sound_Fastinvader2(void){ Sound_Killed(); }
void Sound_Fastinvader3(void){ Sound_Explosion(); }
void Sound_Fastinvader4(void){ Sound_Shoot(); }
void Sound_Highpitch(void){ Sound_Killed(); }

void Sound_Wait(void){
  while(soundCount != 0U){
  }
}
