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

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "stdio.h"
#include "string.h"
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
UART_HandleTypeDef huart2;

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART2_UART_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

#define DS_PORT GPIOB
#define DS_PIN GPIO_PIN_4

// microsecond delay for timing
static void delay_us(uint32_t us)
{
  uint32_t start = DWT->CYCCNT;
  uint32_t ticks = us * (SystemCoreClock / 1000000U);

  while ((uint32_t)(DWT->CYCCNT - start) < ticks);
}

// pull the data line LOW
static void DS_Low(void)
{
  HAL_GPIO_WritePin(DS_PORT, DS_PIN, GPIO_PIN_RESET);
}

// release data line from being LOW
static void DS_Release(void)
{
  HAL_GPIO_WritePin(DS_PORT, DS_PIN, GPIO_PIN_SET);
}

// reset bus + detect sensor
static uint8_t DS_Reset(void)
{
  uint8_t presence;

  DS_Release();
  delay_us(10);

  DS_Low();
  delay_us(480);

  DS_Release();
  delay_us(70);

  presence = (HAL_GPIO_ReadPin(DS_PORT, DS_PIN) == GPIO_PIN_RESET);

  delay_us(410);

  return presence;
}

// write one bit
static void DS_WriteBit(uint8_t bit)
{
  DS_Low();

  if (bit)
  {
    delay_us(6);
    DS_Release();
    delay_us(64);
  }
  else
  {
    delay_us(60);
    DS_Release();
    delay_us(10);
  }
}

// read one bit
static uint8_t DS_ReadBit(void)
{
  uint8_t bit;

  DS_Low();
  delay_us(2);

  DS_Release();
  delay_us(8);

  bit = (HAL_GPIO_ReadPin(DS_PORT, DS_PIN) == GPIO_PIN_SET);

  delay_us(60);

  return bit;
}

// write one byte
static void DS_WriteByte(uint8_t data)
{
  for (int i = 0; i < 8; i++)
  {
    DS_WriteBit(data & 0x01);
    data >>= 1;
  }
}

// read one byte
static uint8_t DS_ReadByte(void)
{
  uint8_t data = 0;

  for (int i = 0; i < 8; i++)
  {
    if (DS_ReadBit())
    {
      data |= (1U << i);
    }
  }

  return data;
}

// calculate the CRC-8
static uint8_t DS_CRC8(const uint8_t *data, uint8_t length)
{
  uint8_t crc = 0;

  for (uint8_t i = 0; i < length; i++)
  {
    uint8_t byte = data[i];

    for (uint8_t bit = 0; bit < 8; bit++)
    {
      uint8_t mix = (crc ^ byte) & 0x01;

      crc >>= 1;

      if (mix)
      {
        crc ^= 0x8C;
      }

      byte >>= 1;
    }
  }

  return crc;
}

// read temperature in Celsius
static uint8_t DS_ReadTemperature(float *temperature)
{
  uint8_t scratchpad[9];

  // detect sensor if its connected
  if (!DS_Reset())
    return 0;

  // skip the ROM
  DS_WriteByte(0xCC);

  // start temp conversion
  DS_WriteByte(0x44);

  // wait for the conversion
  HAL_Delay(750);

  // reset bus
  if (!DS_Reset())
    return 0;

  // skip the ROM
  DS_WriteByte(0xCC);

  // read scratchpad
  DS_WriteByte(0xBE);
  for (uint8_t i = 0; i < 9; i++)
  {
    scratchpad[i] = DS_ReadByte();
  }

  // verify CRC
  if (DS_CRC8(scratchpad, 8) != scratchpad[8])
  {
    return 0;
  }

  int16_t raw = (int16_t)(((uint16_t)scratchpad[1] << 8) | scratchpad[0]);

  // convert to Celsius
  *temperature = raw / 16.0f;

  return 1;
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
  MX_USART2_UART_Init();

  /* USER CODE BEGIN 2 */

  char msg[64];
  
  float temperature = 0.0f;

  // enable the DWT cycle counter
  CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;

  DWT->CYCCNT = 0;
  DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    
    DS_ReadTemperature(&temperature);

    if (DS_ReadTemperature(&temperature))
    {
      sprintf(msg, "%.2fC\r\n", temperature);
    } 
    else
    {
      sprintf(msg, "no sensor\r\n");
    }

    HAL_UART_Transmit(&huart2, (uint8_t*)msg, strlen(msg), HAL_MAX_DELAY);
    
    HAL_Delay(250);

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

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief USART2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART2_UART_Init(void)
{

  /* USER CODE BEGIN USART2_Init 0 */

  /* USER CODE END USART2_Init 0 */

  /* USER CODE BEGIN USART2_Init 1 */

  /* USER CODE END USART2_Init 1 */
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 38400;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  huart2.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart2.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOF_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_4, GPIO_PIN_RESET);

  /*Configure GPIO pin : PB4 */
  GPIO_InitStruct.Pin = GPIO_PIN_4;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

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
