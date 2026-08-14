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
#include "adc.h"
#include "dma.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "comm_protocol.h"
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

uint8_t uart_rx_dma_buf[64];          // DMA'in verileri yazacağı geçici dizi
MotorCmd_Payload_t current_motor_cmd; // Çözümlenen motor komutlarını tutan yapı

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
  MX_DMA_Init();
  MX_USART2_UART_Init();
  MX_ADC1_Init();
  MX_TIM1_Init();
  MX_TIM2_Init();
  /* USER CODE BEGIN 2 */

  // 1. Motor Timer Çıkışlarını (PWM) Başlat
    HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);
    HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_2);
    HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_3);
    HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_4);

    // 2. LED Timer Çıkışını Başlat
    HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1);

  // 4. UART DMA Dinlemesini Başlat (IDLE Kesmesi ile)
         // Pi Zero'dan gelecek veriler arkaplanda uart_rx_dma_buf dizisine akacak
       HAL_UARTEx_ReceiveToIdle_DMA(&huart2, uart_rx_dma_buf, sizeof(uart_rx_dma_buf));

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {

	  // 2. Gelen Paket Var Mı Diye Kontrol Et
	        if (Comm_ParseIncoming(&current_motor_cmd)) {

	            if (current_motor_cmd.arm_cmd == 1) {
	                // Sistem ARMED (Aktif)
	                // float [-1.0, 1.0] değerini uint32_t [1000, 2000] aralığına çeviriyoruz (1500 = Dur)
	                uint32_t m1_pulse = 1500 + (int32_t)(current_motor_cmd.thruster_cmds[0] * 500);
	                uint32_t m2_pulse = 1500 + (int32_t)(current_motor_cmd.thruster_cmds[1] * 500);
	                uint32_t m3_pulse = 1500 + (int32_t)(current_motor_cmd.thruster_cmds[2] * 500);
	                uint32_t m4_pulse = 1500 + (int32_t)(current_motor_cmd.thruster_cmds[3] * 500);

	                __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, m1_pulse);
	                __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_2, m2_pulse);
	                __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_3, m3_pulse);
	                __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_4, m4_pulse);

	            } else {
	                // Sistem DISARMED (Pasif) - Bütün motorlara nötr/stop sinyali gönder
	                __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, 1500);
	                __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_2, 1500);
	                __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_3, 1500);
	                __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_4, 1500);
	            }
	        }

	 	            HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13); // Döngü sağlığı için LED
	 	                  HAL_Delay(20); // 50 Hz Okuma
    /* USER CODE END WHILE */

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
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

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
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_ADC;
  PeriphClkInit.AdcClockSelection = RCC_ADCPCLK2_DIV6;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{
    if (huart->Instance == USART2) {

        // Gelen byteları dairesel tampona (Ring Buffer) aktar
        Comm_RxRingBuffer_PushBlock(uart_rx_dma_buf, Size);

        // DMA dinlemesini bir sonraki paket için hemen tekrar başlat
        HAL_UARTEx_ReceiveToIdle_DMA(&huart2, uart_rx_dma_buf, sizeof(uart_rx_dma_buf));
    }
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

#ifdef  USE_FULL_ASSERT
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
