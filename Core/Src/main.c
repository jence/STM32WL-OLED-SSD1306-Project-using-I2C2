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
#include "i2c.h"
#include "rtc.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "ssd1306.h"
#include "ssd1306_fonts.h"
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
/* Debugger-visible OLED status (add to Live Expressions) */
volatile HAL_StatusTypeDef oled_i2c_ready = HAL_ERROR; /* HAL_OK(0): OLED ACKed 0x3C   */
volatile uint32_t          oled_i2c_error = 0;         /* HAL_I2C_GetError() on failure */
volatile uint8_t           oled_stage     = 0;         /* 1 ready,2 init,3 text shown,0xEE no ACK */
/* Actual bus clocks, read back from the hardware (expect 48000000 for all) */
volatile uint32_t clk_sysclk = 0;
volatile uint32_t clk_hclk   = 0;
volatile uint32_t clk_pclk1  = 0;
volatile uint32_t clk_pclk2  = 0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
static void OLED_Test(void);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
/* OLED dimensions */
#define OLED_WIDTH  128
#define OLED_HEIGHT 32

/* Font_7x10: approximately 7 pixels wide */
#define LETTER_WIDTH 7

/* JENCE centered */
#define LOGO_X 46
#define LOGO_Y 11

/* Draw a single character */
void DrawLetter(char letter, uint8_t x, uint8_t y)
{
    char str[2];

    str[0] = letter;
    str[1] = '\0';

    ssd1306_SetCursor(x, y);
    ssd1306_WriteString(str, Font_7x10, White);
}

/* Draw letters that have already settled */
void DrawFixedLetters(char *word, int count)
{
    for (int i = 0; i < count; i++)
    {
        DrawLetter(word[i], LOGO_X + (i * LETTER_WIDTH), LOGO_Y);
    }
}

/* Startup animation */
void JENCE_Animation(void)
{
    char word[] = "JENCE";

    /* --------------------------------
       STEP 1: LETTERS SLIDE TO CENTER
       -------------------------------- */

    for (int letter = 0; letter < 5; letter++)
    {
        int targetX = LOGO_X + (letter * LETTER_WIDTH);

        /* Start from left side, outside the screen */
        for (int x = -LETTER_WIDTH; x <= targetX; x += 2)
        {
            ssd1306_Fill(Black);

            /* Draw previously settled letters */
            DrawFixedLetters(word, letter);

            /* Draw current letter in motion */
            DrawLetter(word[letter], x, LOGO_Y);

            ssd1306_UpdateScreen();
            HAL_Delay(0);
        }

        // Ensure letter is exactly in its final position */
        ssd1306_Fill(Black);
        DrawFixedLetters(word, letter + 1);
        ssd1306_UpdateScreen();
    }

    /* --------------------------------
       STEP 2: HOLD JENCE
       -------------------------------- */

    HAL_Delay(500);

    /* --------------------------------
       STEP 3: LETTERS MOVE RIGHT
       -------------------------------- */

    for (int letter = 0; letter < 5; letter++)
    {
        int startX = LOGO_X + (letter * LETTER_WIDTH);

        for (int x = startX; x < OLED_WIDTH; x += 2)
        {
            ssd1306_Fill(Black);

            /* Draw letters not yet removed */
            for (int i = letter + 1; i < 5; i++)
            {
                DrawLetter(word[i], LOGO_X + (i * LETTER_WIDTH), LOGO_Y);
            }

            /* Move the current letter right */
            DrawLetter(word[letter], x, LOGO_Y);

            ssd1306_UpdateScreen();
            HAL_Delay(0);
        }
    }

    /* Clear OLED after logo animation */
    ssd1306_Fill(Black);
    ssd1306_UpdateScreen();
}

/* Infinite elapsed-time counter */

void DigitalCounter(void)
{
    RTC_TimeTypeDef sTime = {0};
    RTC_DateTypeDef sDate = {0};

    char timeString[6];
    char dateString[12];
    char dayString[10];

    uint8_t screenMode = 0;
    uint32_t screenStart = HAL_GetTick();

    const char *monthString[] =
    {
        "JAN", "FEB", "MAR", "APR", "MAY", "JUN",
        "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"
    };

    while (1)
    {
        uint32_t elapsed = HAL_GetTick() - screenStart;

        /*
         * Screen schedule:
         * Mode 0: Clock for 15 seconds
         * Mode 1: Date for 3 seconds
         * Mode 2: Clock for 25 seconds
         * Mode 3: Weekday for 2 seconds
         */

        switch (screenMode)
        {
            case 0:     // Clock - 15 seconds
                if (elapsed >= 15000)
                {
                    screenMode = 1;
                    screenStart = HAL_GetTick();
                }
                break;

            case 1:     // Date - 3 seconds
                if (elapsed >= 3000)
                {
                    screenMode = 2;
                    screenStart = HAL_GetTick();
                }
                break;

            case 2:     // Clock - 25 seconds
                if (elapsed >= 25000)
                {
                    screenMode = 3;
                    screenStart = HAL_GetTick();
                }
                break;

            case 3:     // Weekday - 2 seconds
                if (elapsed >= 2000)
                {
                    screenMode = 0;
                    screenStart = HAL_GetTick();
                }
                break;
        }

        // Read RTC (time must be read before date)
        HAL_RTC_GetTime(&hrtc, &sTime, RTC_FORMAT_BIN);
        HAL_RTC_GetDate(&hrtc, &sDate, RTC_FORMAT_BIN);

        ssd1306_Fill(Black);

        if (screenMode == 0 || screenMode == 2)
        {
            // Convert 24-hour RTC time to 12-hour format
            uint8_t hour12 = sTime.Hours;
            char ampm[3];

            if (hour12 >= 12)
                strcpy(ampm, "PM");
            else
                strcpy(ampm, "AM");

            if (hour12 == 0)
                hour12 = 12;
            else if (hour12 > 12)
                hour12 -= 12;

            // Format HH:MM
            snprintf(timeString, sizeof(timeString),
                     "%02d:%02d",
                     (int)hour12, (int)sTime.Minutes);

            // Large clock: 16x26
            ssd1306_SetCursor(24, 3);
            ssd1306_WriteString(timeString, Font_16x26, White);

            // AM / PM indicator
            ssd1306_SetCursor(108, 12);
            ssd1306_WriteString(ampm, Font_6x8, White);
        }
        else if (screenMode == 1)
        {
            // DATE SCREEN ONLY

            if (sDate.Month >= RTC_MONTH_JANUARY &&
                sDate.Month <= RTC_MONTH_DECEMBER)
            {
                snprintf(dateString, sizeof(dateString),
                         "%02d %s %02d",
                         (int)sDate.Date,
                         monthString[sDate.Month - 1],
                         (int)sDate.Year);

                ssd1306_SetCursor(15, 11);
                ssd1306_WriteString(dateString, Font_11x18, White);
            }
        }
        else if (screenMode == 3)
        {
            // WEEKDAY SCREEN ONLY

            switch (sDate.WeekDay)
            {
                case RTC_WEEKDAY_MONDAY:
                    strcpy(dayString, "MONDAY");
                    break;

                case RTC_WEEKDAY_TUESDAY:
                    strcpy(dayString, "TUESDAY");
                    break;

                case RTC_WEEKDAY_WEDNESDAY:
                    strcpy(dayString, "WEDNESDAY");
                    break;

                case RTC_WEEKDAY_THURSDAY:
                    strcpy(dayString, "THURSDAY");
                    break;

                case RTC_WEEKDAY_FRIDAY:
                    strcpy(dayString, "FRIDAY");
                    break;

                case RTC_WEEKDAY_SATURDAY:
                    strcpy(dayString, "SATURDAY");
                    break;

                case RTC_WEEKDAY_SUNDAY:
                    strcpy(dayString, "SUNDAY");
                    break;

                default:
                    strcpy(dayString, "UNKNOWN");
                    break;
            }

            // Center weekday name
            ssd1306_SetCursor(28, 11);
            ssd1306_WriteString(dayString, Font_11x18, White);
        }

        ssd1306_UpdateScreen();

        HAL_Delay(0);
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
  MX_I2C2_Init();
  MX_RTC_Init();
  /* USER CODE BEGIN 2 */
  OLED_Test();            /* I2C2 ACK check -> ssd1306_Init -> "HELLO STM32WL" proof-of-life */

  /* Same flow as the Nucleo-F334R8 project */
  JENCE_Animation();      /* startup logo animation */
  DigitalCounter();       /* clock / date / weekday - never returns */
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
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

  /** Configure LSE Drive Capability
  */
  HAL_PWR_EnableBkUpAccess();
  __HAL_RCC_LSEDRIVE_CONFIG(RCC_LSEDRIVE_LOW);

  /** Configure the main internal regulator output voltage
  */
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_LSI|RCC_OSCILLATORTYPE_LSE
                              |RCC_OSCILLATORTYPE_MSI;
  RCC_OscInitStruct.LSEState = RCC_LSE_ON;
  RCC_OscInitStruct.MSIState = RCC_MSI_ON;
  RCC_OscInitStruct.MSICalibrationValue = RCC_MSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.MSIClockRange = RCC_MSIRANGE_11;
  RCC_OscInitStruct.LSIDiv = RCC_LSI_DIV1;
  RCC_OscInitStruct.LSIState = RCC_LSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure the SYSCLKSource, HCLK, PCLK1 and PCLK2 clocks dividers
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK3|RCC_CLOCKTYPE_HCLK
                              |RCC_CLOCKTYPE_SYSCLK|RCC_CLOCKTYPE_PCLK1
                              |RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_MSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.AHBCLK3Divider = RCC_SYSCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */
/**
  * @brief  OLED bring-up on I2C2 (PA12 SCL / PA11 SDA), address 0x3C.
  *         Halts in Error_Handler() if the display does not acknowledge.
  */
static void OLED_Test(void)
{
  /* Read back the real clock tree (check in Live Expressions) */
  clk_sysclk = HAL_RCC_GetSysClockFreq();
  clk_hclk   = HAL_RCC_GetHCLKFreq();
  clk_pclk1  = HAL_RCC_GetPCLK1Freq();
  clk_pclk2  = HAL_RCC_GetPCLK2Freq();

  HAL_Delay(100);                                   /* OLED power-up time */

  oled_i2c_ready = HAL_I2C_IsDeviceReady(&hi2c2, (0x3C << 1), 5, 100);
  if (oled_i2c_ready != HAL_OK)
  {
    oled_i2c_error = HAL_I2C_GetError(&hi2c2);
    oled_stage = 0xEE;
    Error_Handler();                                /* not silent: stops here */
  }
  oled_stage = 1;

  ssd1306_Init();
  oled_stage = 2;

  ssd1306_Fill(Black);

  ssd1306_SetCursor(0, 0);
  ssd1306_WriteString("HELLO STM32WL", Font_7x10, White);

  ssd1306_SetCursor(0, 16);
  ssd1306_WriteString("OLED WORKING!", Font_7x10, White);

  ssd1306_UpdateScreen();
  oled_stage = 3;

  HAL_Delay(1500);        /* keep the proof-of-life text visible */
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
