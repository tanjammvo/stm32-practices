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
#include "usart.h"
#include "gpio.h"
#include "ringbuf.h"
#include "stm32g474xx.h"
#include "stm32g4xx_hal.h"
#include "stm32g4xx_hal_gpio.h"
#include "stm32g4xx_hal_uart.h"
#include "stm32g4xx_nucleo.h"
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define BUFFER_SIZE 20
#define DEBUG 0
#define RELAY_PIN GPIO_PIN_1
#define LED_PIN GPIO_PIN_5

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

spsc_t spsc_instance;
uint8_t buffer[BUFFER_SIZE];
uint8_t rx_byte;
uint8_t rx_command[BUFFER_SIZE];
uint32_t rx_index = 0;

/* USER CODE BEGIN PV */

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
int main(void) {

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick.
   */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_USART2_UART_Init();
  /* USER CODE BEGIN 2 */
  spsc_instance.buffer_size = BUFFER_SIZE;
  spsc_instance.buffer = buffer;
  spsc_instance.head = 0;
  spsc_instance.tail = 0;

  uint8_t consumer_data[BUFFER_SIZE];
  uint8_t msg[200];
  uint32_t uart_timeout = 250;

  HAL_UART_Receive_IT(&huart2, &rx_byte, 1);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1) {

    /* USER CODE END WHILE */
#if DEBUG
    if (HAL_GetTick() % 2000 == 0) {
      sprintf((char *)msg, "tail: %ld head: %ld rx_command: %s\n",
              spsc_instance.tail, spsc_instance.head, rx_command);
      HAL_UART_Transmit(&huart2, msg, strlen((const char *)msg) + 1,
                        uart_timeout);
    }
#endif

    if (spsc_consume(&spsc_instance, consumer_data) != SPSC_OK)
      continue;

#if DEBUG
    sprintf((char *)msg, "command: %s size: %d \n", consumer_data,
            strlen((const char *)consumer_data));
    HAL_UART_Transmit(&huart2, msg, strlen((const char *)msg) + 1,
                      uart_timeout);
#endif

    if (strcmp((const char *)consumer_data, "led on") == 0) {
      HAL_GPIO_WritePin(GPIOA, LED_PIN, GPIO_PIN_SET);
      HAL_UART_Transmit(&huart2, (const uint8_t *)"led on OK\n", 11,
                        uart_timeout);
    } else if (strcmp((const char *)consumer_data, "led off") == 0) {
      HAL_GPIO_WritePin(GPIOA, LED_PIN, GPIO_PIN_RESET);
      HAL_UART_Transmit(&huart2, (const uint8_t *)"led off OK\n", 12,
                        uart_timeout);
    } else if (strcmp((const char *)consumer_data, "relay toggle") == 0) {
      HAL_GPIO_TogglePin(GPIOA, RELAY_PIN);
      HAL_UART_Transmit(&huart2, (const uint8_t *)"relay toggle OK\n", 17,
                        uart_timeout);
    } else if (strcmp((const char *)consumer_data, "status") == 0) {

      sprintf((char *)msg,
              "Uptime: %ld ms Led state: %s Relay state: %s buffer tail: %ld "
              "buffer head: %ld \n",
              HAL_GetTick(),
              HAL_GPIO_ReadPin(GPIOA, LED_PIN) == GPIO_PIN_SET ? "on" : "off",
              HAL_GPIO_ReadPin(GPIOA, RELAY_PIN) == GPIO_PIN_RESET ? "on"
                                                                   : "off",
              spsc_instance.tail, spsc_instance.head);
              
      HAL_UART_Transmit(&huart2, msg, strlen((const char *)msg) + 1,
                        uart_timeout);
    } else if (strcmp((const char *)consumer_data, "help") == 0) {
      HAL_UART_Transmit(
          &huart2,
          (const uint8_t *)"Available commands:\n\tled on: Turn led B2 "
                           "on\n\tled off: turn led B2 off\n\trelay toggle: "
                           "Toggle the relay state\n\tstatus: Current state of "
                           "the controller\n\thelp: get available commands\n",
          180, uart_timeout);
    }

    memset(consumer_data, '\0', BUFFER_SIZE);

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
