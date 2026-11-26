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
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "OLED.h"
#include <stdio.h>
#include <string.h>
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

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* 角度转换为 CCR，1个计数 = 1us */
uint16_t AngleToCCR(float angle)
{
  if (angle < 0.0f)
    angle = 0.0f;

  if (angle > 180.0f)
    angle = 180.0f;

  float pulse = 500.0f + angle / 180.0f * 2000.0f;

  /* 两端留出安全余量 */
  if (pulse < 550.0f)
    pulse = 550.0f;

  if (pulse > 2450.0f)
    pulse = 2450.0f;

  return (uint16_t)(pulse + 0.5f);
}

/* 设置舵机目标角度 */
void Servo_SetAngle(float angle)
{
  uint16_t ccr = AngleToCCR(angle);

  __HAL_TIM_SET_COMPARE(
      &htim2,
      TIM_CHANNEL_1,
      ccr
  );
  // 显示目标角度
  OLED_ShowNum(1, 9, (uint32_t)angle, 3);

  // 显示 CCR
  OLED_ShowNum(2, 9, ccr, 4);

  // 显示脉宽，单位 ms
  OLED_ShowNum(3, 9, ccr / 1000, 1);
  OLED_ShowNum(3, 11, ccr % 1000, 3);

  char txBuf[64];

  int len = snprintf(txBuf, sizeof(txBuf),
    "Target=%3u CCR=%4u Pulse=%u.%03ums\r\n",
    (unsigned int)angle,
    (unsigned int)ccr,
    (unsigned int)(ccr / 1000),
    (unsigned int)(ccr % 1000));

  if (len > 0 && len < sizeof(txBuf))
  {
    HAL_UART_Transmit(&huart1,
                      (uint8_t *)txBuf,
                      (uint16_t)len,
                      100);
  }
}

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_TIM2_Init();
  MX_USART1_UART_Init();
  /* USER CODE BEGIN 2 */

  if (HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }

  __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, 1500);
  OLED_Init();

  OLED_ShowString(1, 1, "Target:");
  OLED_ShowString(1, 12, "deg");

  OLED_ShowString(2, 1, "CCR :");

  OLED_ShowString(3, 1, "Pulse :");
  OLED_ShowString(3, 10, ".");
  OLED_ShowString(3, 14, "ms");

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {

    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */


    static const uint8_t seq[5] =
    {0, 45, 90, 135, 180};

    static uint8_t index = 0;
    static uint8_t started = 0;
    static uint32_t last_step = 0;

    uint32_t now = HAL_GetTick();

    if (!started)
    {
      started = 1;
      last_step = now;

      Servo_SetAngle(seq[index]);
    }
    else if ((uint32_t)(now - last_step) >= 1000U)
    {
      last_step = now;

      index++;

      if (index >= 5)
      {
        index = 0;
      }

      Servo_SetAngle(seq[index]);
    }
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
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
