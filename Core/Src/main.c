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
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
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

I2C_HandleTypeDef hi2c1;

UART_HandleTypeDef hlpuart1;

SPI_HandleTypeDef hspi6;

/* Definitions for defaultTask */
osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
  .name = "defaultTask",
  .stack_size = 512 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for mpu_task */
osThreadId_t mpu_taskHandle;
const osThreadAttr_t mpu_task_attributes = {
  .name = "mpu_task",
  .stack_size = 512 * 4,
  .priority = (osPriority_t) osPriorityLow,
};
/* Definitions for pb_task */
osThreadId_t pb_taskHandle;
const osThreadAttr_t pb_task_attributes = {
  .name = "pb_task",
  .stack_size = 512 * 4,
  .priority = (osPriority_t) osPriorityLow,
};
/* Definitions for Q_pb */
osMessageQueueId_t Q_pbHandle;
const osMessageQueueAttr_t Q_pb_attributes = {
  .name = "Q_pb"
};
/* Definitions for Q_lcdupdate */
osMessageQueueId_t Q_lcdupdateHandle;
const osMessageQueueAttr_t Q_lcdupdate_attributes = {
  .name = "Q_lcdupdate"
};
/* Definitions for MTX_printf */
osMutexId_t MTX_printfHandle;
const osMutexAttr_t MTX_printf_attributes = {
  .name = "MTX_printf"
};
/* Definitions for MTX_roll_pitch */
osMutexId_t MTX_roll_pitchHandle;
const osMutexAttr_t MTX_roll_pitch_attributes = {
  .name = "MTX_roll_pitch"
};
/* Definitions for MTX_i2c */
osMutexId_t MTX_i2cHandle;
const osMutexAttr_t MTX_i2c_attributes = {
  .name = "MTX_i2c"
};
/* Definitions for MTX_spi */
osMutexId_t MTX_spiHandle;
const osMutexAttr_t MTX_spi_attributes = {
  .name = "MTX_spi"
};
/* USER CODE BEGIN PV */
float g_roll = 0;
float g_pitch = 0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MPU_Config(void);
static void MX_GPIO_Init(void);
static void MX_LPUART1_UART_Init(void);
static void MX_SPI6_Init(void);
static void MX_I2C1_Init(void);
void StartDefaultTask(void *argument);
void start_mpu_task(void *argument);
void start_pb_task(void *argument);

/* USER CODE BEGIN PFP */
typedef struct {
    uint32_t cmd;
} msg_lcd_t;

typedef struct {
    uint32_t bt_status;     //0 - no tap; 1 - tapped
} msg_pb_t;
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

#define LCD_IMPLEMENTATION
#include "usermain.h"

int16_t byte2sign16(uint8_t msb, uint8_t lsb) {
    return (int16_t)((msb << 8) | lsb);
}

//redirect printf()
int _write(int file, char *ptr, int len) {
    HAL_UART_Transmit(&hlpuart1, (uint8_t *)ptr, len, HAL_MAX_DELAY);
    return len;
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

  /* MPU Configuration--------------------------------------------------------*/
  MPU_Config();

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
  MX_LPUART1_UART_Init();
  MX_SPI6_Init();
  MX_I2C1_Init();
  /* USER CODE BEGIN 2 */

  /* USER CODE END 2 */

  /* Init scheduler */
  osKernelInitialize();
  /* Create the mutex(es) */
  /* creation of MTX_printf */
  MTX_printfHandle = osMutexNew(&MTX_printf_attributes);

  /* creation of MTX_roll_pitch */
  MTX_roll_pitchHandle = osMutexNew(&MTX_roll_pitch_attributes);

  /* creation of MTX_i2c */
  MTX_i2cHandle = osMutexNew(&MTX_i2c_attributes);

  /* creation of MTX_spi */
  MTX_spiHandle = osMutexNew(&MTX_spi_attributes);

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* Create the queue(s) */
  /* creation of Q_pb */
  Q_pbHandle = osMessageQueueNew (16, sizeof(uint16_t), &Q_pb_attributes);

  /* creation of Q_lcdupdate */
  Q_lcdupdateHandle = osMessageQueueNew (16, sizeof(uint16_t), &Q_lcdupdate_attributes);

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of defaultTask */
  defaultTaskHandle = osThreadNew(StartDefaultTask, NULL, &defaultTask_attributes);

  /* creation of mpu_task */
  mpu_taskHandle = osThreadNew(start_mpu_task, NULL, &mpu_task_attributes);

  /* creation of pb_task */
  pb_taskHandle = osThreadNew(start_pb_task, NULL, &pb_task_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

  /* Start scheduler */
  osKernelStart();

  /* We should never get here as control is now taken by the scheduler */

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

  /** Supply configuration update enable
  */
  HAL_PWREx_ConfigSupply(PWR_LDO_SUPPLY);

  /** Configure the main internal regulator output voltage
  */
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE0);

  while(!__HAL_PWR_GET_FLAG(PWR_FLAG_VOSRDY)) {}

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_DIV1;
  RCC_OscInitStruct.HSICalibrationValue = 64;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 4;
  RCC_OscInitStruct.PLL.PLLN = 34;
  RCC_OscInitStruct.PLL.PLLP = 1;
  RCC_OscInitStruct.PLL.PLLQ = 2;
  RCC_OscInitStruct.PLL.PLLR = 2;
  RCC_OscInitStruct.PLL.PLLRGE = RCC_PLL1VCIRANGE_3;
  RCC_OscInitStruct.PLL.PLLVCOSEL = RCC_PLL1VCOWIDE;
  RCC_OscInitStruct.PLL.PLLFRACN = 3072;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2
                              |RCC_CLOCKTYPE_D3PCLK1|RCC_CLOCKTYPE_D1PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.SYSCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB3CLKDivider = RCC_APB3_DIV2;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_APB1_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_APB2_DIV2;
  RCC_ClkInitStruct.APB4CLKDivider = RCC_APB4_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_3) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief I2C1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C1_Init(void)
{

  /* USER CODE BEGIN I2C1_Init 0 */

  /* USER CODE END I2C1_Init 0 */

  /* USER CODE BEGIN I2C1_Init 1 */

  /* USER CODE END I2C1_Init 1 */
  hi2c1.Instance = I2C1;
  hi2c1.Init.Timing = 0x60404E72;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.OwnAddress2Masks = I2C_OA2_NOMASK;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Analogue filter
  */
  if (HAL_I2CEx_ConfigAnalogFilter(&hi2c1, I2C_ANALOGFILTER_ENABLE) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Digital filter
  */
  if (HAL_I2CEx_ConfigDigitalFilter(&hi2c1, 0) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

}

/**
  * @brief LPUART1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_LPUART1_UART_Init(void)
{

  /* USER CODE BEGIN LPUART1_Init 0 */

  /* USER CODE END LPUART1_Init 0 */

  /* USER CODE BEGIN LPUART1_Init 1 */

  /* USER CODE END LPUART1_Init 1 */
  hlpuart1.Instance = LPUART1;
  hlpuart1.Init.BaudRate = 115200;
  hlpuart1.Init.WordLength = UART_WORDLENGTH_8B;
  hlpuart1.Init.StopBits = UART_STOPBITS_1;
  hlpuart1.Init.Parity = UART_PARITY_NONE;
  hlpuart1.Init.Mode = UART_MODE_TX_RX;
  hlpuart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  hlpuart1.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  hlpuart1.Init.ClockPrescaler = UART_PRESCALER_DIV1;
  hlpuart1.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  hlpuart1.FifoMode = UART_FIFOMODE_DISABLE;
  if (HAL_UART_Init(&hlpuart1) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetTxFifoThreshold(&hlpuart1, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetRxFifoThreshold(&hlpuart1, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_DisableFifoMode(&hlpuart1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN LPUART1_Init 2 */

  /* USER CODE END LPUART1_Init 2 */

}

/**
  * @brief SPI6 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SPI6_Init(void)
{

  /* USER CODE BEGIN SPI6_Init 0 */

  /* USER CODE END SPI6_Init 0 */

  /* USER CODE BEGIN SPI6_Init 1 */

  /* USER CODE END SPI6_Init 1 */
  /* SPI6 parameter configuration*/
  hspi6.Instance = SPI6;
  hspi6.Init.Mode = SPI_MODE_MASTER;
  hspi6.Init.Direction = SPI_DIRECTION_2LINES_TXONLY;
  hspi6.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi6.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi6.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi6.Init.NSS = SPI_NSS_SOFT;
  hspi6.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_8;
  hspi6.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi6.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi6.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi6.Init.CRCPolynomial = 0x0;
  hspi6.Init.NSSPMode = SPI_NSS_PULSE_ENABLE;
  hspi6.Init.NSSPolarity = SPI_NSS_POLARITY_LOW;
  hspi6.Init.FifoThreshold = SPI_FIFO_THRESHOLD_01DATA;
  hspi6.Init.TxCRCInitializationPattern = SPI_CRC_INITIALIZATION_ALL_ZERO_PATTERN;
  hspi6.Init.RxCRCInitializationPattern = SPI_CRC_INITIALIZATION_ALL_ZERO_PATTERN;
  hspi6.Init.MasterSSIdleness = SPI_MASTER_SS_IDLENESS_00CYCLE;
  hspi6.Init.MasterInterDataIdleness = SPI_MASTER_INTERDATA_IDLENESS_00CYCLE;
  hspi6.Init.MasterReceiverAutoSusp = SPI_MASTER_RX_AUTOSUSP_DISABLE;
  hspi6.Init.MasterKeepIOState = SPI_MASTER_KEEP_IO_STATE_DISABLE;
  hspi6.Init.IOSwap = SPI_IO_SWAP_DISABLE;
  if (HAL_SPI_Init(&hspi6) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI6_Init 2 */

  /* USER CODE END SPI6_Init 2 */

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
  __HAL_RCC_GPIOG_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOG, p_led_Pin|p_lcd_csn_Pin|p_lcd_bl_Pin|p_lcd_dc_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pins : p_pb0_Pin p_pb1_Pin p_pb2_Pin p_pb3_Pin */
  GPIO_InitStruct.Pin = p_pb0_Pin|p_pb1_Pin|p_pb2_Pin|p_pb3_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOF, &GPIO_InitStruct);

  /*Configure GPIO pins : p_led_Pin p_lcd_csn_Pin p_lcd_bl_Pin p_lcd_dc_Pin */
  GPIO_InitStruct.Pin = p_led_Pin|p_lcd_csn_Pin|p_lcd_bl_Pin|p_lcd_dc_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOG, &GPIO_InitStruct);

/* USER CODE BEGIN MX_GPIO_Init_2 */
/* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/* USER CODE BEGIN Header_StartDefaultTask */
/**
  * @brief  Function implementing the defaultTask thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartDefaultTask */
void StartDefaultTask(void *argument)
{
  /* USER CODE BEGIN 5 */
  uint32_t count = 0;
  // msg_lcd_t msg_lcd = {.cmd = 0x01};
  msg_pb_t msg_pb = {.bt_status = 0x00};


  if (osMutexAcquire(MTX_printfHandle, osWaitForever) == osOK) {
      printf("LCD init\r\n");
      osMutexRelease(MTX_printfHandle);
  }
  ILI9341_Init();
  if (osMutexAcquire(MTX_printfHandle, osWaitForever) == osOK) {
      printf("draw menu\r\n");
      osMutexRelease(MTX_printfHandle);
  }
  ILI9341_FillScreen(ILI9341_BLACK);
  lcd_drawmenu();
  if (osMutexAcquire(MTX_printfHandle, osWaitForever) == osOK) {
      printf("done draw menu\r\n");
      osMutexRelease(MTX_printfHandle);
      /* Infinite loop */
  }
  for(;;)
  {
    //testmeter_hldr();
    if (osMessageQueueGet(Q_pbHandle, &msg_pb, NULL, osWaitForever) == osOK) {
        if (osMutexAcquire(MTX_printfHandle, osWaitForever) == osOK) {
            printf("defaultTask %ld %08lX\r\n", count++, msg_pb.bt_status);
            osMutexRelease(MTX_printfHandle);
        }
        if (msg_pb.bt_status == 0x01) btn0_up_hdlr();
        if (msg_pb.bt_status == 0x02) btn1_dn_hdlr();
        if (msg_pb.bt_status == 0x04) btn2_enter_hdlr();
        if (msg_pb.bt_status == 0x08) btn3_esc_hdlr();
     }
    osDelay(100);
    //osMessageQueuePut(Q_lcdupdateHandle, &msg, NULL, osWaitForever);
  }
  /* USER CODE END 5 */
}

/* USER CODE BEGIN Header_start_mpu_task */
/**
* @brief Function implementing the mpu_task thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_start_mpu_task */
void start_mpu_task(void *argument)
{
  /* USER CODE BEGIN start_mpu_task */
#define MPU6050_ADDR    0x68
#define ALPHA           0.98      //0.985
    uint8_t buf[16];

    float accAngleX, accAngleY;
    // int cur_time=0, prev_time=0;
    float dt=0;
    volatile int roll=0;
    volatile int pitch=0;
    HAL_StatusTypeDef status;
    uint32_t cnt = 0;

    //dummy to wake up
    buf[0] = 0x00;
    osKernelLock();
    HAL_I2C_Mem_Write(&hi2c1, (MPU6050_ADDR << 1), 0x6B, I2C_MEMADD_SIZE_8BIT, buf, 1, 100);
    buf[0] = 0x03;    // DLPF_CFG: 1kHz output, 42Hz LPF
    HAL_I2C_Mem_Write(&hi2c1, (MPU6050_ADDR << 1), 0x1A, I2C_MEMADD_SIZE_8BIT, buf, 1, 100);
    buf[0] = 0x13;    // SMPLRT_DIV: 50Hz sammpling rate
    HAL_I2C_Mem_Write(&hi2c1, (MPU6050_ADDR << 1), 0x19, I2C_MEMADD_SIZE_8BIT, buf, 1, 100);
    osKernelUnlock();

    for(;;)
    {
        osKernelLock();
        status = HAL_I2C_Mem_Read(&hi2c1,
                (MPU6050_ADDR<<1), 0x3B,
                I2C_MEMADD_SIZE_8BIT, //MPU6050 register is 8-bit
                buf,
                6,                    // 6 bytes. 3 Accel words (MSB first)
                200);     // (ms)
        osKernelUnlock();

        if (status == HAL_OK) {
            float accX = byte2sign16(buf[0], buf[1]) / 16384.0;
            float accY = byte2sign16(buf[2], buf[3]) / 16384.0;
            float accZ = byte2sign16(buf[4], buf[5]) / 16384.0;

            // printf("acc XYZ: %ld, %ld, %ld\r\n", accX*100, accY*100, accZ*100);

            accAngleX = (atan(accY / sqrt(pow(accX, 2) + pow(accZ, 2))) * 180 / PI);
            accAngleY = (atan(-1 * accX / sqrt(pow(accY, 2) + pow(accZ, 2))) * 180 / PI);

            // cur_time = osKernelGetTickCount();
            // dt = (cur_time - prev_time) / osKernelGetTickFreq();
            // prev_time = cur_time;
            dt = 0.04; //50Hz should be 0.2.  0.04;

            osKernelLock();
            status = HAL_I2C_Mem_Read(&hi2c1,
                    (MPU6050_ADDR<<1), 0x43,
                    I2C_MEMADD_SIZE_8BIT, //MPU6050 register is 8-bit
                    buf,
                    4,                    // 4 bytes. 2 Accel words (MSB first)
                    200);                 // (ms)
            osKernelUnlock();

            if (status == HAL_OK) {
                float gyroX = byte2sign16(buf[0], buf[1]) / 131.0; // +/-250 deg/s
                float gyroY = byte2sign16(buf[2], buf[3]) / 131.0;

                // printf("gyro XY: %f, %f\r\n", gyroX, gyroY);

                roll = ALPHA * (roll + gyroX * dt) + (1 - ALPHA) * accAngleX;
                pitch = ALPHA * (pitch + gyroY * dt) + (1 - ALPHA) * accAngleY;
            } else {
                printf("I2C read error2\r\n");
            }
        } else {
            printf("I2C read error1\r\n");
        }

        if (osMutexAcquire(MTX_roll_pitchHandle, osWaitForever) == osOK) {
            g_roll  = roll; 
            g_pitch = pitch;
            osMutexRelease(MTX_roll_pitchHandle);
        }
        cnt++;
        // if (cnt % 50 == 0) {
        //     if (osMutexAcquire(MTX_printfHandle, osWaitForever) == osOK) {
        //         printf("mpu %8ld: roll: %ld, pitch: %ld, dt: %ld\r\n", cnt, g_roll, g_pitch, dt*1000000);
        //         osMutexRelease(MTX_printfHandle);
        //     }
        // }
        osDelay(2);  // ~50Hz
    }
  /* USER CODE END start_mpu_task */
}

/* USER CODE BEGIN Header_start_pb_task */
/**
* @brief Function implementing the pb_task thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_start_pb_task */
void start_pb_task(void *argument)
{
  /* USER CODE BEGIN start_pb_task */
  msg_pb_t msg_pb = {.bt_status = 0x00};
  uint32_t btn_status = 0;
  uint32_t old_btn_status = 0;
  uint32_t btn_cnt[4] = {0,0,0,0};     // debounce counter
  /* Infinite loop */
  for(;;)
  {
     if (HAL_GPIO_ReadPin(p_pb0_GPIO_Port, p_pb0_Pin) == GPIO_PIN_RESET) {
      if (btn_cnt[0] != 0x10) {
             btn_status |= (1<<0);
             btn_cnt[0]++;
         }
     } else {
         btn_status &= ~(1<<0);
         btn_cnt[0] = 0;
     }

     if (HAL_GPIO_ReadPin(p_pb1_GPIO_Port, p_pb1_Pin) == GPIO_PIN_RESET) {
         if (btn_cnt[1] != 0x10) {
             btn_status |= (1<<1);
             btn_cnt[1]++;
         }
     } else {
         btn_cnt[1] = 0;
         btn_status &= ~(1<<1);
     }

     if (HAL_GPIO_ReadPin(p_pb2_GPIO_Port, p_pb2_Pin) == GPIO_PIN_RESET) {
         if (btn_cnt[2] != 0x10) {
             btn_status |= (1<<2);
             btn_cnt[2]++;
         }
     } else {
         btn_cnt[2] = 0;
         btn_status &= ~(1<<2);
     }

     if (HAL_GPIO_ReadPin(p_pb3_GPIO_Port, p_pb3_Pin) == GPIO_PIN_RESET) {
         if (btn_cnt[3] != 0x10) {
             btn_status |= (1<<3);
             btn_cnt[3]++;
         }
     } else {
         btn_cnt[3] = 0;
         btn_status &= ~(1<<3);
     }

     if (btn_status != old_btn_status) {
         msg_pb.bt_status = btn_status;
         old_btn_status = btn_status;
         osMessageQueuePut(Q_pbHandle, &msg_pb, 0, osWaitForever);
     }
     osDelay(10);     // 10ms
  }
  /* USER CODE END start_pb_task */
}

 /* MPU Configuration */

void MPU_Config(void)
{
  MPU_Region_InitTypeDef MPU_InitStruct = {0};

  /* Disables the MPU */
  HAL_MPU_Disable();

  /** Initializes and configures the Region and the memory to be protected
  */
  MPU_InitStruct.Enable = MPU_REGION_ENABLE;
  MPU_InitStruct.Number = MPU_REGION_NUMBER0;
  MPU_InitStruct.BaseAddress = 0x0;
  MPU_InitStruct.Size = MPU_REGION_SIZE_4GB;
  MPU_InitStruct.SubRegionDisable = 0x87;
  MPU_InitStruct.TypeExtField = MPU_TEX_LEVEL0;
  MPU_InitStruct.AccessPermission = MPU_REGION_NO_ACCESS;
  MPU_InitStruct.DisableExec = MPU_INSTRUCTION_ACCESS_DISABLE;
  MPU_InitStruct.IsShareable = MPU_ACCESS_SHAREABLE;
  MPU_InitStruct.IsCacheable = MPU_ACCESS_NOT_CACHEABLE;
  MPU_InitStruct.IsBufferable = MPU_ACCESS_NOT_BUFFERABLE;

  HAL_MPU_ConfigRegion(&MPU_InitStruct);
  /* Enables the MPU */
  HAL_MPU_Enable(MPU_PRIVILEGED_DEFAULT);

}

/**
  * @brief  Period elapsed callback in non blocking mode
  * @note   This function is called  when TIM17 interrupt took place, inside
  * HAL_TIM_IRQHandler(). It makes a direct call to HAL_IncTick() to increment
  * a global variable "uwTick" used as application time base.
  * @param  htim : TIM handle
  * @retval None
  */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  /* USER CODE BEGIN Callback 0 */

  /* USER CODE END Callback 0 */
  if (htim->Instance == TIM17) {
    HAL_IncTick();
  }
  /* USER CODE BEGIN Callback 1 */

  /* USER CODE END Callback 1 */
}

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
