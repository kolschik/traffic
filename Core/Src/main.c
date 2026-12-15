/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "traffic_light.h"
/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
void TL_SetOutputs(bool r, bool y, bool g)
{
    r ? LL_GPIO_SetOutputPin(RED_GPIO_Port, RED_Pin) : LL_GPIO_ResetOutputPin(RED_GPIO_Port, RED_Pin);
    y ? LL_GPIO_SetOutputPin(YELLOW_GPIO_Port, YELLOW_Pin) : LL_GPIO_ResetOutputPin(YELLOW_GPIO_Port, YELLOW_Pin);
    g ? LL_GPIO_SetOutputPin(GREEN_GPIO_Port, GREEN_Pin) : LL_GPIO_ResetOutputPin(GREEN_GPIO_Port, GREEN_Pin);
}

volatile uint32_t uwTick = 0;
void HAL_IncTick(void)
{
  uwTick += (uint32_t)1;
}

/**
  * @brief Provides a tick value in millisecond.
  * @note This function is declared as __weak to be overwritten in case of other
  *       implementations in user file.
  * @retval tick value
  */
uint32_t HAL_GetTick(void)
{
  return uwTick;
}

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_IWDG_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */
  traffic_light_t tl;
  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_SYSCFG);
  LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_PWR);

  /* SysTick_IRQn interrupt configuration */
  NVIC_SetPriority(SysTick_IRQn, 3);

  /* USER CODE BEGIN Init */
  static uint32_t deb_key[3] = {0};
  static uint32_t stat_key[3] = {0};
  static uint32_t key[3] = {0};  
  static uint32_t last_key[3] = {0};

  static uint32_t yellow_mode = 0;
  static uint32_t red_mode = 0;
  static uint32_t green_mode = 0;  
  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */
    NVIC_EnableIRQ(SysTick_IRQn);
    SysTick->CTRL |= SysTick_CTRL_TICKINT_Msk;
  __enable_irq();
  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_IWDG_Init();
  /* USER CODE BEGIN 2 */
  TL_Init(&tl);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */
  LL_IWDG_ReloadCounter(IWDG);

  uint32_t key_buf[3];
  key_buf[0] = LL_GPIO_IsInputPinSet(KEY1_GPIO_Port, KEY1_Pin);
  key_buf[1] = LL_GPIO_IsInputPinSet(KEY2_GPIO_Port, KEY2_Pin);
  key_buf[2] = LL_GPIO_IsInputPinSet(KEY3_GPIO_Port, KEY3_Pin);  
  static uint32_t tick_last = 0;
  uint32_t tick = HAL_GetTick();

  for (int i = 0; i < 3; i++) {
      if (key_buf[i] != stat_key[i]) {
        deb_key[i] = 0;
      }
      stat_key[i] = key_buf[i];


      if (tick != tick_last) {
        if (deb_key[i] < 50) {
          deb_key[i]++;
        } else {
          key[i] = key_buf[i];
        }
      }
  }
  tick_last = tick;

  if (last_key[0] != key[0] && key[0] == 1){
      red_mode ^= 1;
      TL_SetMode(&tl, red_mode ? TL_MODE_RED : TL_MODE_NORMAL, HAL_GetTick());
      yellow_mode = 0;
      green_mode = 0;  
  }

  if (last_key[1] != key[1] && key[1] == 1){
      yellow_mode ^= 1;
      TL_SetMode(&tl, yellow_mode ? TL_MODE_FLASH_YELLOW : TL_MODE_NORMAL, HAL_GetTick());
      red_mode = 0;
      green_mode = 0;  
  }

  if (last_key[2] != key[2] && key[2] == 1){
      green_mode ^= 1;
      TL_SetMode(&tl, green_mode ? TL_MODE_GREEN : TL_MODE_NORMAL, HAL_GetTick());
      red_mode = 0;
      yellow_mode = 0;  
  }

  for (int i = 0; i < 3; i++) {
    last_key[i] = key[i];
  }


  (void) yellow_mode;
(void) red_mode;
(void) green_mode;

  TL_Update(&tl, HAL_GetTick());
    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  /* HSI configuration and activation */
  LL_RCC_HSI_Enable();
  while(LL_RCC_HSI_IsReady() != 1)
  {
  }

  /* LSI configuration and activation */
  LL_RCC_LSI_Enable();
  while(LL_RCC_LSI_IsReady() != 1)
  {
  }

  /* Set AHB prescaler*/
  LL_RCC_SetAHBPrescaler(LL_RCC_SYSCLK_DIV_1);

  /* Sysclk activation on the HSI */
  LL_RCC_SetSysClkSource(LL_RCC_SYS_CLKSOURCE_HSI);
  while(LL_RCC_GetSysClkSource() != LL_RCC_SYS_CLKSOURCE_STATUS_HSI)
  {
  }

  /* Set APB1 prescaler*/
  LL_RCC_SetAPB1Prescaler(LL_RCC_APB1_DIV_1);

  LL_Init1msTick(16000000);

  /* Update CMSIS variable (which can be updated also through SystemCoreClockUpdate function) */
  LL_SetSystemCoreClock(16000000);
}

/**
  * @brief IWDG Initialization Function
  * @param None
  * @retval None
  */
static void MX_IWDG_Init(void)
{

  /* USER CODE BEGIN IWDG_Init 0 */

  /* USER CODE END IWDG_Init 0 */

  /* USER CODE BEGIN IWDG_Init 1 */

  /* USER CODE END IWDG_Init 1 */
  //LL_IWDG_Enable(IWDG);
  LL_IWDG_EnableWriteAccess(IWDG);
  LL_IWDG_SetPrescaler(IWDG, LL_IWDG_PRESCALER_4);
  LL_IWDG_SetReloadCounter(IWDG, 4095);
 // while (LL_IWDG_IsReady(IWDG) != 1)
  {
  }

  LL_IWDG_ReloadCounter(IWDG);
  /* USER CODE BEGIN IWDG_Init 2 */

  /* USER CODE END IWDG_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  LL_GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  LL_IOP_GRP1_EnableClock(LL_IOP_GRP1_PERIPH_GPIOB);
  LL_IOP_GRP1_EnableClock(LL_IOP_GRP1_PERIPH_GPIOA);

  /**/
  LL_GPIO_ResetOutputPin(YELLOW_GPIO_Port, YELLOW_Pin);

  /**/
  LL_GPIO_ResetOutputPin(RED_GPIO_Port, RED_Pin);

  /**/
  LL_GPIO_ResetOutputPin(GREEN_GPIO_Port, GREEN_Pin);

  /**/
  GPIO_InitStruct.Pin = KEY1_Pin;
  GPIO_InitStruct.Mode = LL_GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = LL_GPIO_PULL_DOWN;
  LL_GPIO_Init(KEY1_GPIO_Port, &GPIO_InitStruct);

  GPIO_InitStruct.Pin = KEY2_Pin;
  GPIO_InitStruct.Mode = LL_GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = LL_GPIO_PULL_DOWN;
  LL_GPIO_Init(KEY2_GPIO_Port, &GPIO_InitStruct); 

  GPIO_InitStruct.Pin = KEY3_Pin;
  GPIO_InitStruct.Mode = LL_GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = LL_GPIO_PULL_DOWN;
  LL_GPIO_Init(KEY3_GPIO_Port, &GPIO_InitStruct);
  /**/
  GPIO_InitStruct.Pin = YELLOW_Pin;
  GPIO_InitStruct.Mode = LL_GPIO_MODE_OUTPUT;
  GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_LOW;
  GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
  GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
  LL_GPIO_Init(YELLOW_GPIO_Port, &GPIO_InitStruct);

  /**/
  GPIO_InitStruct.Pin = RED_Pin;
  GPIO_InitStruct.Mode = LL_GPIO_MODE_OUTPUT;
  GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_LOW;
  GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
  GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
  LL_GPIO_Init(RED_GPIO_Port, &GPIO_InitStruct);

  /**/
  GPIO_InitStruct.Pin = GREEN_Pin;
  GPIO_InitStruct.Mode = LL_GPIO_MODE_OUTPUT;
  GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_LOW;
  GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
  GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
  LL_GPIO_Init(GREEN_GPIO_Port, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
