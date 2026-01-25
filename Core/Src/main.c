/**
 * @file main.c
 * @brief Punkt wejścia aplikacji i integracja modułów.
 *
 * @details
 * Plik wygenerowany przez STM32CubeMX i rozszerzony o logikę projektu:
 * - inicjalizacja peryferiów (UART/I2C/TIM/ADC itp.),
 * - inicjalizacja modułów: PID, setpoint, LCD, komunikacja ESP32, wentylator,
 * - pętla główna realizująca cykliczną regulację i wysyłkę danych.
 */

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
#include "eth.h"
#include "i2c.h"
#include "tim.h"
#include "usart.h"
#include "usb_otg.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include <string.h>
#include "bmp280.h"
#include "lcd_i2c.h"
#include <stdbool.h>
#include <stdlib.h>
#include "pid.h"
#include "fan.h"
#include "setpoint.h"
#include "esp.h"

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define FAN_Pin GPIO_PIN_5
#define FAN_GPIO_Port GPIOB

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
BMP280_HandleTypedef bmp280;
float pressure, temperature, humidity;

extern UART_HandleTypeDef huart3;



// ====== Proces ======
volatile float setpoint    = 30.0f;   // z UART


// ====== Flagi ======
volatile uint8_t temp_ready          = 0;
volatile uint8_t lcd_update_req      = 0;
volatile uint8_t lcd_temp_update_req = 0;
static uint8_t fan_on = 0;
// ====== UART RX (terminal)======
static char     rxbuf[32];
static uint8_t  rx_i  = 0;
static uint8_t  rx_ch = 0;
// ===== UART2 RX (ESP32) =====

static uint8_t  rx2_ch = 0;

// ====== PID ======
PID_t pid;
float duty;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */


static inline void Heater_SetDuty(float duty)
{
    if (duty < 0.0f)   duty = 0.0f;
    if (duty > 100.0f) duty = 100.0f;

    uint32_t arr = __HAL_TIM_GET_AUTORELOAD(&htim3);
    uint32_t ccr = (uint32_t)((duty / 100.0f) * (arr + 1));

    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, ccr);
}

static inline void Fan_Set(uint8_t on)
{
    fan_on = on;
    HAL_GPIO_WritePin(FAN_GPIO_Port, FAN_Pin, on ? GPIO_PIN_SET : GPIO_PIN_RESET);
}
/*
static inline void Fan_SetDuty(float duty)
{
    if (duty < 0.0f) duty = 0.0f;
    if (duty > 100.0f) duty = 100.0f;

    uint32_t arr = __HAL_TIM_GET_AUTORELOAD(&htim4);
    uint32_t ccr = (uint32_t)((duty / 100.0f) * (arr + 1));

    __HAL_TIM_SET_COMPARE(&htim4, TIM_CHANNEL_1, ccr);
}
static inline float clamp_0_100(float x)
{
    if (x < 0.0f) return 0.0f;
    if (x > 100.0f) return 100.0f;
    return x;
}

static void Apply_HeatingCooling(float u)
{
    float heater = 0.0f;
    float fan    = 0.0f;

    if (u >= 0.0f) {
        heater = u;
        fan    = 0.0f;
    } else {
        heater = 0.0f;
        fan    = -u;
    }

    Heater_SetDuty(clamp_0_100(heater));
    Fan_SetDuty(clamp_0_100(fan));
}*/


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
  MX_ETH_Init();
  MX_I2C1_Init();
  MX_USART3_UART_Init();
  MX_USB_OTG_FS_PCD_Init();
  MX_TIM6_Init();
  MX_TIM3_Init();
  MX_I2C2_Init();
  MX_TIM4_Init();
  MX_USART2_UART_Init();
  /* USER CODE BEGIN 2 */
  HAL_TIM_Base_Start_IT(&htim6);
  HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
  //HAL_TIM_PWM_Start(&htim4, TIM_CHANNEL_1);


  bmp280_params_t params;
  bmp280_init_default_params(&params);
  bmp280.addr = BMP280_I2C_ADDRESS_0;
  bmp280.i2c = &hi2c1;
  bmp280_init(&bmp280, &params);
  LCD_Init(&hi2c2);


  HAL_UART_Receive_IT(&huart3, &rx_ch, 1);
  HAL_UART_Receive_IT(&huart2, &rx2_ch, 1);
  PID_Init(&pid,
               30.0f,   // Kp
               0.3f,    // Ki
               0.0f,    // Kd
               1.0f,    // Th
               0.0f, 100.0f,
			   2.0f);
  Fan_Init();
  Setpoint_Init(30.0f);
  ESPUART_Init(&huart2);

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */


	  static uint32_t last_tx = 0;
	  static uint32_t last_print = 0;
	  if (temp_ready)
	         {


		  temp_ready = 0;

		          float sp = Setpoint_Get();

		          duty = PID_Update(&pid, sp, temperature);
		          Heater_SetDuty(duty);
		          Fan_Control(sp, temperature);
		          LCD_ShowDuty(duty);
		          if (HAL_GetTick() - last_tx >= 500)
		          {
		              ESPUART_SendTemperature(temperature);
		              last_tx = HAL_GetTick();
		          }
		  	  	 /*
	             temp_ready = 0;

	                const float DB = 0.2f;  // martwa strefa w °C
	                float e = setpoint - temperature;

	                if (e > -DB && e < DB)
	                {
	                    Heater_SetDuty(0.0f);
	                    Fan_SetDuty(0.0f);
	                }
	                else
	                {
	                    float u = PID_Update(&pid, setpoint, temperature); // -100..100
	                    duty = u;
	                    Apply_HeatingCooling(u);
	                }
	                if (HAL_GetTick() - last_tx >= 500)
	                 {
	                     ESP32_SendTemperature(temperature);
	                     last_tx = HAL_GetTick();
	                 }*/
	         }


	             LCD_ShowSetpoint(Setpoint_Get());
;


	         if (lcd_temp_update_req)
	         {
	             lcd_temp_update_req = 0;
	             LCD_ShowTemperature(temperature);
	         }

	         if (HAL_GetTick() - last_print >= 1000)
	         {
	             printf("T=%.2f SP=%.2f duty=%.1f\r\n", temperature, Setpoint_Get(), duty);
	             last_print = HAL_GetTick();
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

  /** Configure LSE Drive Capability
  */
  HAL_PWR_EnableBkUpAccess();

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE3);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_BYPASS;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 4;
  RCC_OscInitStruct.PLL.PLLN = 72;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 3;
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
/* USER CODE BEGIN 4 */

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM6)
    {

        if (bmp280_read_float(&bmp280, &temperature, &pressure, &humidity)) {
        	temp_ready = 1;
        	lcd_temp_update_req = 1;

        }
    }
}
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == huart3.Instance)
    {

    char c = (char)rx_ch;

    // ENTER kończy wpisywanie liczby
    if (c == '\r' || c == '\n')
    {
        if (rx_i > 0)
        {
            rxbuf[rx_i] = '\0';   // zakończ string

            // zamiana ',' na '.' (opcjonalnie)
            for (uint8_t i = 0; i < rx_i; i++)
                if (rxbuf[i] == ',') rxbuf[i] = '.';

            char *endptr = NULL;
            float val = strtof(rxbuf, &endptr);

            if (endptr == rxbuf)
            {
                printf("ERR: to nie jest liczba\r\n");
            }
            else if (val < 25.0f || val > 50.0f)
            {
                printf("ERR: zakres 25.0 - 50.0 (podano %.2f)\r\n", (double)val);
            }
            else
            {
            	if (Setpoint_Set(val, SETPOINT_SRC_UART3))
            	{
            	    lcd_update_req = 1;
            	    // opcjonalnie: wyślij stan SP do ESP32, żeby WWW też widziało zmianę
            	    ESPUART_SendSetpoint(Setpoint_Get());
            	}  // żeby WWW też wiedziało


            }

            rx_i = 0;   // wyczyść bufor
        }
    }
    else
    {
        // zbieraj znaki do bufora
        if (rx_i < sizeof(rxbuf) - 1)
            rxbuf[rx_i++] = (uint8_t)c;
        else
            rx_i = 0;   // overflow -> reset
    }

    // ODBIERAJ DALEJ KOLEJNY BAJT (MUSI BYĆ)
    HAL_UART_Receive_IT(&huart3, &rx_ch, 1);
    return;
    }
    ESPUART_RxCallback(huart);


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
