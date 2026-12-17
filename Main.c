#include <stdint.h>
#include <ti/devices/msp/msp.h>
#include "../inc/ST7735.h"
#include "../inc/Clock.h"
#include "../inc/LaunchPad.h"
#include "../inc/ADC1.h"
#include "Sound.h"
#include "Switch.h"

#define BLACK  0x0000
#define WHITE  0xFFFF
#define RED    0xF800
#define BLUE   0x001F
#define GRAY   0x7BEF
#define YELLOW 0xFFE0

#define PADDLE_W 4
#define PADDLE_H 28
#define BALL_SIZE 6

#define PLAYER_X 8
#define CPU_X 116

#define FIELD_TOP 14
#define FIELD_BOTTOM 154

#define WINNING_SCORE 15

#define PADDLE_SPEED 4

#define CPU_SPEED     2   
#define CPU_DEADZONE  2  
#define CPU_ERROR     28  // max aim error

#define LANG_ENGLISH 0
#define LANG_SPANISH 1

void PLL_Init(void){
  Clock_Init_HFXT_40_80MHz(0);
}

int clampY(int y){
  if(y < FIELD_TOP) return FIELD_TOP;
  if(y > 160 - PADDLE_H) return 160 - PADDLE_H;
  return y;
}

static uint32_t rngState = 12345;

// Returns a random offset between -CPU_ERROR and +CPU_ERROR
int NewCpuOffset(void){
  rngState = rngState * 1664525U + 1013904223U;
  return (int)((rngState >> 16) % (2 * CPU_ERROR + 1)) - CPU_ERROR;
}

const uint8_t digitPatterns[10][7] = {
  {14,17,19,21,25,17,14},
  {4,12,4,4,4,4,14},
  {14,17,1,2,4,8,31},
  {30,1,1,14,1,1,30},
  {2,6,10,18,31,2,2},
  {31,16,16,30,1,1,30},
  {14,16,16,30,17,17,14},
  {31,1,2,4,8,8,8},
  {14,17,17,14,17,17,14},
  {14,17,17,15,1,1,14}
};

void DrawBigDigit(int x, int digit){
  int row, col;

  if(digit < 0 || digit > 9) return;

  for(row = 0; row < 7; row++){
    for(col = 0; col < 5; col++){
      if(digitPatterns[digit][row] & (1 << (4-col))){
        ST7735_FillRect(x + col*2, row*2, 2, 2, YELLOW);
      }
    }
  }
}

void DrawScore(int playerScore, int cpuScore){
  ST7735_FillRect(0, 0, 128, 14, BLACK);

  DrawBigDigit(35, (playerScore / 10) % 10);
  DrawBigDigit(47, playerScore % 10);

  ST7735_FillRect(59, 6, 10, 2, YELLOW);

  DrawBigDigit(71, (cpuScore / 10) % 10);
  DrawBigDigit(83, cpuScore % 10);
}

void DrawLanguageScreen(void){
  ST7735_FillScreen(BLACK);
  ST7735_SetTextColor(YELLOW);

  ST7735_SetCursor(3, 3);
  ST7735_OutString("SELECT LANGUAGE");

  ST7735_SetCursor(3, 4);
  ST7735_OutString("SELECCIONE IDIOMA");

  ST7735_SetCursor(4, 8);
  ST7735_OutString("S1: English");

  ST7735_SetCursor(4, 10);
  ST7735_OutString("S2: Espanol");
}

void DrawInstructionScreen(int language){
  ST7735_FillScreen(BLACK);
  ST7735_SetTextColor(YELLOW);

  if(language == LANG_SPANISH){

    ST7735_SetCursor(5, 1);
    ST7735_OutString("COMO JUGAR");

    ST7735_SetCursor(1, 4);
    ST7735_OutString("Pot mueve la paleta");

    ST7735_SetCursor(1, 6);
    ST7735_OutString("Primero a 15 gana");

    ST7735_SetCursor(1, 8);
    ST7735_OutString("S1: Pausa/Reanudar");

    ST7735_SetCursor(1, 10);
    ST7735_OutString("S2: Reiniciar (fin)");

    ST7735_SetCursor(1, 14);
    ST7735_OutString("Oprima S1: iniciar");
  }
  else{

    ST7735_SetCursor(5, 1);
    ST7735_OutString("HOW TO PLAY");

    ST7735_SetCursor(1, 4);
    ST7735_OutString("Pot moves paddle");

    ST7735_SetCursor(1, 6);
    ST7735_OutString("First to 15 wins");

    ST7735_SetCursor(1, 8);
    ST7735_OutString("S1: Pause/Resume");

    ST7735_SetCursor(1, 10);
    ST7735_OutString("S2: Restart (end)");

    ST7735_SetCursor(1, 14);
    ST7735_OutString("Press S1 to start");
  }
}

void DrawEndScreen(int playerScore, int cpuScore, int language){
  ST7735_FillScreen(BLACK);

  ST7735_SetTextColor(YELLOW);

  if(language == LANG_SPANISH){

    ST7735_SetCursor(4, 7);
    ST7735_OutString("FIN DEL JUEGO");

    ST7735_SetCursor(3, 9);
    if(playerScore >= WINNING_SCORE){
      ST7735_OutString("Ganador: Usuario");
    }
    else{
      ST7735_OutString("Ganador: CPU");
    }

    ST7735_SetCursor(3, 12);
    ST7735_OutString("Puntuacion Final");
  }
  else{

    ST7735_SetCursor(4, 7);
    ST7735_OutString("GAME OVER");

    ST7735_SetCursor(3, 9);
    if(playerScore >= WINNING_SCORE){
      ST7735_OutString("Winner: User");
    }
    else{
      ST7735_OutString("Winner: CPU");
    }

    ST7735_SetCursor(4, 12);
    ST7735_OutString("Final Score");
  }

  ST7735_SetCursor(6, 14);
  ST7735_OutUDec(playerScore);
  ST7735_OutString("-");
  ST7735_OutUDec(cpuScore);
}

int main(void){

  uint32_t pot;

  int playerScore = 0;
  int cpuScore = 0;

  int playerY = 66;
  int cpuY = 66;

  int ballX = 61;
  int ballY = 84;

  int ballVX = -2;
  int ballVY = 2;

  // Alternates the horizontal direction of each serve
  int serveDirection = -2;

  int newY;
  int oldBallX;
  int oldBallY;
  int oldCpuY;

  // CPU aiming state
  int cpuOffset = 0;
  int lastBallVX = 0;

  // Switch game state
  int paused = 0;
  int gameOver = 0;
  int language = LANG_ENGLISH;
  int languageChosen = 0;
  int gameStarted = 0;

  __disable_irq();

  PLL_Init();
  LaunchPad_Init();
  Switch_Init();

  ST7735_InitPrintf(INITR_REDTAB);
  ADCinit();

  Sound_Init();

  __enable_irq();

  //Language selection screen 
  DrawLanguageScreen();
  Clock_Delay1ms(50);
  Switch_ClearFlags();

  while(!languageChosen){

    if(s1Flag){
      language = LANG_ENGLISH;
      languageChosen = 1;
    }
    else if(s2Flag){
      language = LANG_SPANISH;
      languageChosen = 1;
    }
    else{
      Clock_Delay1ms(20);
    }
  }

  Clock_Delay1ms(50);        // debounce
  Switch_ClearFlags();

  
  DrawInstructionScreen(language);

  while(!gameStarted){

    if(s1Flag){
      gameStarted = 1;
    }
    else{
      s2Flag = 0;            
      Clock_Delay1ms(20);
    }
  }

  Clock_Delay1ms(50);        
  Switch_ClearFlags();

  
  ST7735_FillScreen(BLACK);

  DrawScore(playerScore, cpuScore);
  ST7735_DrawFastVLine(64, FIELD_TOP, 160 - FIELD_TOP, GRAY);

  ST7735_FillRect(PLAYER_X, playerY, PADDLE_W, PADDLE_H, WHITE);
  ST7735_FillRect(CPU_X, cpuY, PADDLE_W, PADDLE_H, BLUE);
  ST7735_FillRect(ballX, ballY, BALL_SIZE, BALL_SIZE, RED);

  while(1){

    
    if(gameOver){

      if(s2Flag){

        playerScore = 0;
        cpuScore = 0;

        playerY = 66;
        cpuY = 66;

        ballX = 61;
        ballY = 84;

        ballVX = -2;
        ballVY = 2;

        serveDirection = -2;

        cpuOffset = 0;
        lastBallVX = 0;

        paused = 0;
        gameOver = 0;

        ST7735_FillScreen(BLACK);

        DrawScore(playerScore, cpuScore);
        ST7735_DrawFastVLine(64, FIELD_TOP, 160 - FIELD_TOP, GRAY);

        ST7735_FillRect(PLAYER_X, playerY, PADDLE_W, PADDLE_H, WHITE);
        ST7735_FillRect(CPU_X, cpuY, PADDLE_W, PADDLE_H, BLUE);
        ST7735_FillRect(ballX, ballY, BALL_SIZE, BALL_SIZE, RED);

        Clock_Delay1ms(50);        
        Switch_ClearFlags();
      }
      else{
        s1Flag = 0;                
        Clock_Delay1ms(20);
      }
      continue;
    }

    //S1 toggles pause
    if(s1Flag){
      paused = !paused;
      Clock_Delay1ms(50);          
      Switch_ClearFlags();
    }

    s2Flag = 0;                    
    if(paused){
      Clock_Delay1ms(20);
      continue;
    }

    // Normal gameplay
    pot = ADCin();

    /
    newY = FIELD_TOP +
           (int)(((4095U - pot) *
           (160 - PADDLE_H - FIELD_TOP)) / 4095U);

    newY = clampY(newY);

    // Player paddle: limited speed per frame
    if(newY > playerY + PADDLE_SPEED){
      newY = playerY + PADDLE_SPEED;
    }
    else if(newY < playerY - PADDLE_SPEED){
      newY = playerY - PADDLE_SPEED;
    }

    if(newY != playerY){

      ST7735_FillRect(PLAYER_X, playerY,
                      PADDLE_W, PADDLE_H, BLACK);

      playerY = newY;

      ST7735_FillRect(PLAYER_X, playerY,
                      PADDLE_W, PADDLE_H, WHITE);
    }

    oldBallX = ballX;
    oldBallY = ballY;
    oldCpuY = cpuY;

    // Move ball
    ballX += ballVX;
    ballY += ballVY;

    // Bounce off top and bottom
    if(ballY <= FIELD_TOP){
      ballY = FIELD_TOP;
      ballVY = -ballVY;
    }

    if(ballY >= FIELD_BOTTOM - BALL_SIZE){
      ballY = FIELD_BOTTOM - BALL_SIZE;
      ballVY = -ballVY;
    }

    // CPU paddle: imperfect aim, only tracks when ball is coming toward it
    {
      int targetY;
      int cpuCenter = cpuY + PADDLE_H/2;

      // Ball just started heading toward the CPU: pick a new aim error
      if(ballVX > 0 && lastBallVX <= 0){
        cpuOffset = NewCpuOffset();
      }
      lastBallVX = ballVX;

      targetY = ballY + BALL_SIZE/2 + cpuOffset;

      if(ballVX > 0){
        if(cpuCenter < targetY - CPU_DEADZONE){
          cpuY += CPU_SPEED;
        }
        else if(cpuCenter > targetY + CPU_DEADZONE){
          cpuY -= CPU_SPEED;
        }
      }
    }

    cpuY = clampY(cpuY);

    // Computer scores
    if(ballX + BALL_SIZE <= 0){

      cpuScore++;

      Sound_Explosion();

      if(cpuScore >= WINNING_SCORE){
        DrawEndScreen(playerScore, cpuScore, language);
        Switch_ClearFlags();
        gameOver = 1;
        continue;
      }

      ballX = 61;
      ballY = 84;

      // Alternate serve direction
      ballVX = serveDirection;
      serveDirection = -serveDirection;

      ballVY = 2;

      lastBallVX = 0;   // CPU picks a fresh aim error on the next serve

      DrawScore(playerScore, cpuScore);
    }

    // Player scores
    else if(ballX >= 128){

      playerScore++;

      Sound_Killed();

      if(playerScore >= WINNING_SCORE){
        DrawEndScreen(playerScore, cpuScore, language);
        Switch_ClearFlags();
        gameOver = 1;
        continue;
      }

      ballX = 61;
      ballY = 84;

      // Alternate serve direction
      ballVX = serveDirection;
      serveDirection = -serveDirection;

      ballVY = 2;

      lastBallVX = 0;   // CPU picks a fresh aim error on the next serve

      DrawScore(playerScore, cpuScore);
    }

    // Player paddle collision
    if(ballVX < 0 &&
       ballX <= PLAYER_X + PADDLE_W &&
       ballX + BALL_SIZE >= PLAYER_X &&
       ballY + BALL_SIZE >= playerY &&
       ballY <= playerY + PADDLE_H){

      ballX = PLAYER_X + PADDLE_W;
      ballVX = 2;

      Sound_Shoot();
    }

    // Computer paddle collision
    if(ballVX > 0 &&
       ballX + BALL_SIZE >= CPU_X &&
       ballX <= CPU_X + PADDLE_W &&
       ballY + BALL_SIZE >= cpuY &&
       ballY <= cpuY + PADDLE_H){

      ballX = CPU_X - BALL_SIZE;
      ballVX = -2;

      Sound_Shoot();
    }

    // Erase old ball and CPU paddle
    ST7735_FillRect(oldBallX, oldBallY,
                    BALL_SIZE, BALL_SIZE, BLACK);

    ST7735_FillRect(CPU_X, oldCpuY,
                    PADDLE_W, PADDLE_H, BLACK);

    ST7735_DrawFastVLine(64, FIELD_TOP,
                         160 - FIELD_TOP, GRAY);

    // Draw new positions
    ST7735_FillRect(CPU_X, cpuY,
                    PADDLE_W, PADDLE_H, BLUE);

    ST7735_FillRect(ballX, ballY,
                    BALL_SIZE, BALL_SIZE, RED);

    Clock_Delay1ms(20);
  }
}
