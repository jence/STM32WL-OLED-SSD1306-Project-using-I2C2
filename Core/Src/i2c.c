/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    i2c.c
  * @brief   I2C2 for the SSD1306 OLED  (PA12 = SCL, PA11 = SDA, AF4)
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "i2c.h"

/* USER CODE BEGIN 0 */
/* ==========================================================================
 * I2C2 kernel clock = PCLK1 = 48 MHz   (MSI 48 MHz, AHB/APB1/APB2/AHB3 = /1)
 *
 * OLED_I2C_SPEED_KHZ : 100 = Standard mode (default, recommended)
 *                      400 = Fast mode     (optional, see note)
 *
 * --- 100 kHz  TIMINGR = 0xB0521113 -----------------------------------------
 *  PRESC  = 0xB  tPRESC  = 12/48 MHz = 250 ns
 *  SCLL   = 0x13 tLOW    = 20*250 ns = 5.00 us   (spec >= 4.7 us)
 *  SCLH   = 0x11 tHIGH   = 18*250 ns = 4.50 us   (spec >= 4.0 us)
 *  SCLDEL = 0x5  tSCLDEL =  6*250 ns = 1.50 us   (>= tr 1000 ns + tSU 250 ns)
 *  SDADEL = 0x2  tSDADEL = 500 ns                (< 3.45 us)
 *  -> SCL ~ 97 kHz including rise/fall/sync
 *
 * --- 400 kHz  TIMINGR = 0x20710B15 -----------------------------------------
 *  PRESC  = 0x2  tPRESC  = 3/48 MHz  = 62.5 ns
 *  SCLL   = 0x15 tLOW    = 22*62.5   = 1.375 us  (spec >= 1.3 us)
 *  SCLH   = 0x0B tHIGH   = 12*62.5   = 0.750 us  (spec >= 0.6 us)
 *  SCLDEL = 0x7  tSCLDEL =  8*62.5   = 500 ns    (>= tr 340 ns + tSU 100 ns)
 *  SDADEL = 0x1  tSDADEL = 62.5 ns
 *  -> SCL ~ 385 kHz.  NOTE: with 10k external + internal pull-up (~8k) the rise
 *  time is ~340 ns @ 50 pF, i.e. slightly above the 300 ns Fast-mode limit.
 *  It usually works with an SSD1306, but 100 kHz is the safe choice.
 *
 * Both values are ONLY valid for PCLK1 = 48 MHz (checked at run time below).
 * ========================================================================== */
#define OLED_I2C_SPEED_KHZ   100

#if   (OLED_I2C_SPEED_KHZ == 100)
#define OLED_I2C_TIMING      0xB0521113UL
#elif (OLED_I2C_SPEED_KHZ == 400)
#define OLED_I2C_TIMING      0x20710B15UL
#else
#error "OLED_I2C_SPEED_KHZ must be 100 or 400"
#endif
/* USER CODE END 0 */

I2C_HandleTypeDef hi2c2;

/* I2C2 init function */
void MX_I2C2_Init(void)
{

  /* USER CODE BEGIN I2C2_Init 0 */
  /* The timing value below assumes PCLK1 = 48 MHz: refuse to run otherwise */
  if (HAL_RCC_GetPCLK1Freq() != 48000000UL)
  {
    Error_Handler();
  }
  /* USER CODE END I2C2_Init 0 */

  /* USER CODE BEGIN I2C2_Init 1 */

  /* USER CODE END I2C2_Init 1 */
  hi2c2.Instance = I2C2;
  hi2c2.Init.Timing = OLED_I2C_TIMING;
  hi2c2.Init.OwnAddress1 = 0;
  hi2c2.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c2.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c2.Init.OwnAddress2 = 0;
  hi2c2.Init.OwnAddress2Masks = I2C_OA2_NOMASK;
  hi2c2.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c2.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c2) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Analogue filter
  */
  if (HAL_I2CEx_ConfigAnalogFilter(&hi2c2, I2C_ANALOGFILTER_ENABLE) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Digital filter
  */
  if (HAL_I2CEx_ConfigDigitalFilter(&hi2c2, 0) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C2_Init 2 */

  /* USER CODE END I2C2_Init 2 */

}

void HAL_I2C_MspInit(I2C_HandleTypeDef* i2cHandle)
{

  GPIO_InitTypeDef GPIO_InitStruct = {0};
  RCC_PeriphCLKInitTypeDef PeriphClkInitStruct = {0};
  if(i2cHandle->Instance==I2C2)
  {
  /* USER CODE BEGIN I2C2_MspInit 0 */

  /* USER CODE END I2C2_MspInit 0 */

  /** Initializes the peripherals clocks
  */
    PeriphClkInitStruct.PeriphClockSelection = RCC_PERIPHCLK_I2C2;
    PeriphClkInitStruct.I2c2ClockSelection = RCC_I2C2CLKSOURCE_PCLK1;
    if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct) != HAL_OK)
    {
      Error_Handler();
    }

    __HAL_RCC_GPIOA_CLK_ENABLE();
    /**I2C2 GPIO Configuration
    PA11     ------> I2C2_SDA
    PA12     ------> I2C2_SCL
    */
    GPIO_InitStruct.Pin = GPIO_PIN_11|GPIO_PIN_12;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_OD;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    GPIO_InitStruct.Alternate = GPIO_AF4_I2C2;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    /* I2C2 clock enable */
    __HAL_RCC_I2C2_CLK_ENABLE();
  /* USER CODE BEGIN I2C2_MspInit 1 */
    /* Pin electrical setup (kept in USER CODE so CubeMX regeneration keeps it):
       - open-drain alternate function (required by I2C)
       - internal pull-up ON in addition to the 10k external pull-ups
       - GPIO speed HIGH = fast, clean edges (fall time) */
    GPIO_InitStruct.Mode  = GPIO_MODE_AF_OD;
    GPIO_InitStruct.Pull  = GPIO_PULLUP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
  /* USER CODE END I2C2_MspInit 1 */
  }
}

void HAL_I2C_MspDeInit(I2C_HandleTypeDef* i2cHandle)
{

  if(i2cHandle->Instance==I2C2)
  {
  /* USER CODE BEGIN I2C2_MspDeInit 0 */

  /* USER CODE END I2C2_MspDeInit 0 */
    /* Peripheral clock disable */
    __HAL_RCC_I2C2_CLK_DISABLE();

    /**I2C2 GPIO Configuration
    PA11     ------> I2C2_SDA
    PA12     ------> I2C2_SCL
    */
    HAL_GPIO_DeInit(GPIOA, GPIO_PIN_11);

    HAL_GPIO_DeInit(GPIOA, GPIO_PIN_12);

  /* USER CODE BEGIN I2C2_MspDeInit 1 */

  /* USER CODE END I2C2_MspDeInit 1 */
  }
}

/* USER CODE BEGIN 1 */

/* USER CODE END 1 */
