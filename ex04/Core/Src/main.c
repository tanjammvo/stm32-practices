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
#include "stm32g4xx_hal.h"
#include "stm32g4xx_hal_tim.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"
#include "../../../ex01/Core/Inc/button.h"
#include "../../../ex03/Core/Inc/ringbuf.h"
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <sys/_intsup.h>
#include "servo.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define BUFFER_SIZE 20
#define LED_PIN       GPIO_PIN_5
#define BUTTON_PIN    GPIO_PIN_13

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

spsc_t spsc_instance;
uint8_t buffer[BUFFER_SIZE];
uint8_t rx_byte;
uint8_t rx_command[BUFFER_SIZE];
uint32_t rx_index = 0;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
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
  button_t button_b1;

  // servo for pan commands
  servo_t servo1 = {&htim2, TIM_CHANNEL_1, 0, 0, HAL_GetTick(), 10};

  //  servo for tilt commands
  servo_t servo2 = {&htim2, TIM_CHANNEL_2, 0, 0, HAL_GetTick(), 10};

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
  MX_USART2_UART_Init();
  /* USER CODE BEGIN 2 */

  spsc_instance.buffer_size = BUFFER_SIZE;
  spsc_instance.buffer = buffer;
  spsc_instance.head = 0;
  spsc_instance.tail = 0;

  uint8_t consumer_data[BUFFER_SIZE];
  uint8_t msg[200];
  uint32_t uart_timeout = 250;
  int angle;

  __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, 0);
  __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, 999);
  HAL_TIM_Base_Start_IT(&htim2);
  HAL_TIM_PWM_Start_IT(&htim2, TIM_CHANNEL_1);
  HAL_TIM_PWM_Start_IT(&htim2, TIM_CHANNEL_2); 
  button_init(&button_b1, GPIOC, BUTTON_PIN, GPIO_PIN_RESET);
  HAL_UART_Receive_IT(&huart2, &rx_byte, 1);

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {

    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */

    if (button_poll(&button_b1) == SHORT_PRESS){

      __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, SERVO_LOWER_CYCLE);

      sprintf((char *)msg, "Reset motor to -90 degree \n");
      HAL_UART_Transmit(&huart2, msg, strlen((const char *)msg) + 1,
                      uart_timeout);
    }

    servo_update(&servo1, HAL_GetTick());
    servo_update(&servo2, HAL_GetTick());

    if (spsc_consume(&spsc_instance, consumer_data) != SPSC_OK)
      continue;


    if (sscanf((const char*)consumer_data, "%199s %d", msg, &angle) == 2)
    {
      if (angle < 0) angle = 0;
      if (angle > 180) angle = 180;

      if (strcmp((const char *)msg, "pan") == 0)
      {
        servo_set_target_angle(&servo1, angle);
        sprintf((char *)msg, "Setting pan to %d°\n", angle);
      }
      else if (strcmp((const char *)msg, "tilt") == 0)
      {
        servo_set_target_angle(&servo2, angle);
        
      }
      else {
        sprintf((char *)msg, "Unknow command: %s. Use pan or tilt\n", consumer_data);
      }
      
      HAL_UART_Transmit(&huart2, (uint8_t *)msg, strlen((const char *)msg) + 1,uart_timeout);
    }

    memset(consumer_data, '\0', BUFFER_SIZE);
    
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

  /** Configure the main internal regulator output voltage
  */
  HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1_BOOST);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = RCC_PLLM_DIV4;
  RCC_OscInitStruct.PLL.PLLN = 85;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;
  RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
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
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

void HAL_TIM_PWM_PulseFinishedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM2 &&
        HAL_TIM_GetActiveChannel(htim) == HAL_TIM_ACTIVE_CHANNEL_1)
    {
        // Channel 1 compare event
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_3 , GPIO_PIN_RESET);
    }
    else if (htim->Instance == TIM2 &&
        HAL_TIM_GetActiveChannel(htim) == HAL_TIM_ACTIVE_CHANNEL_2)
    {
        // Channel 2 compare event
        HAL_GPIO_WritePin(GPIOA, GPIO_PIN_10 , GPIO_PIN_RESET);
    }
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM2)
    {
        // Timer rolled over at ARR; update event
        HAL_GPIO_WritePin(GPIOA, GPIO_PIN_10 , GPIO_PIN_SET);
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_3 , GPIO_PIN_SET);
    }
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) {

  if (huart != &huart2) 
    return;
  

  if (rx_byte == '\n') {
    rx_command[rx_index] = '\0';

    if (rx_index > 0) {
      spsc_produce(&spsc_instance, rx_command);
    }

    rx_index = 0;
  } else if (rx_byte != '\r') {
    if (rx_index < BUFFER_SIZE - 1) {
      rx_command[rx_index++] = rx_byte;
    } else {
      // Command overflow: discard it until the next newline
      rx_index = 0;
    }
  }

  // Interrupt reception only processes one byte per call
  HAL_UART_Receive_IT(huart, &rx_byte, 1);
}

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
