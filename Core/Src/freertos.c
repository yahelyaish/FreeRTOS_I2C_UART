/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : freertos.c
  * Description        : Code for freertos applications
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
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "i2c.h"
#include "usart.h"
#include "timers.h"
#include "queue.h"
#include "semphr.h"
#include "string.h"

#define MSG_LEN 50
#define SLAVE_ADDR (0x48<<1)
#define SLAVE_I2C hi2c2
#define MASTER_I2C hi2c1
#define CONSOLE_UART huart3

QueueHandle_t i2cMsgQueue;
SemaphoreHandle_t i2cStartSem;
SemaphoreHandle_t i2cRxDoneSem;
TimerHandle_t myTimer;


TaskHandle_t uartTaskHandle;
TaskHandle_t i2cTaskHandle;


uint8_t buffTX[MSG_LEN]="hello world";
uint8_t buffRX[MSG_LEN];
uint8_t uartTX[MSG_LEN];

//uint8_t chRX;
//uint8_t chTX;
//uint8_t uart_chTX;


//volatile rxDoneFLag;
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
void i2cTask(void* param);
void uartTask(void* param);
void HAL_I2C_SlaveRxCpltCallback(I2C_HandleTypeDef * hi2c);
void i2cTimerCallback(TimerHandle_t xTimer);

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */

/* USER CODE END Variables */
/* Definitions for defaultTask */
osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
  .name = "defaultTask",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */




/* USER CODE END FunctionPrototypes */

void StartDefaultTask(void *argument);

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */

	  i2cMsgQueue  = xQueueCreate(16, MSG_LEN);

	  i2cStartSem  = xSemaphoreCreateBinary();
	  i2cRxDoneSem = xSemaphoreCreateBinary();

	  myTimer = xTimerCreate("I2C_TIMER",pdMS_TO_TICKS(1000),pdFALSE,NULL,i2cTimerCallback);

	  xTaskCreate(uartTask, "UART", 256, NULL, 1, NULL);
	  xTaskCreate(i2cTask,  "I2C",  256, NULL, 2, NULL);

	  xTimerStart(myTimer, 0);

  /* USER CODE END Init */

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of defaultTask */
  defaultTaskHandle = osThreadNew(StartDefaultTask, NULL, &defaultTask_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

}

/* USER CODE BEGIN Header_StartDefaultTask */
/**
  * @brief  Function implementing the defaultTask thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartDefaultTask */
void StartDefaultTask(void *argument)
{
  /* USER CODE BEGIN StartDefaultTask */
  /* Infinite loop */
  for(;;)
  {
    osDelay(1);
  }
  /* USER CODE END StartDefaultTask */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */


void i2cTimerCallback(TimerHandle_t xTimer)
{
	 BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    xSemaphoreGiveFromISR(i2cStartSem,&xHigherPriorityTaskWoken);
}


void i2cTask(void* param){
	for(;;)
	  {
		if(xSemaphoreTake(i2cStartSem,portMAX_DELAY)==pdTRUE){
            HAL_GPIO_TogglePin(led_GPIO_Port, led_Pin);
		}
		HAL_I2C_Slave_Receive_IT(&hi2c2,buffRX,strlen((char*)buffTX));
		HAL_I2C_Master_Transmit_IT(&hi2c1, SLAVE_ADDR,buffTX,strlen((char*)buffTX));
	    if(xSemaphoreTake(i2cRxDoneSem,portMAX_DELAY)==pdTRUE){
           HAL_GPIO_TogglePin(led_GPIO_Port, led_Pin);
	    }
	    xQueueSend(i2cMsgQueue,buffRX,portMAX_DELAY);
	  }

}

void HAL_I2C_SlaveRxCpltCallback(I2C_HandleTypeDef * hi2c){
	if(hi2c==&SLAVE_I2C)
	{
        BaseType_t xHigherPriorityTaskWoken = pdFALSE;
        xSemaphoreGiveFromISR(i2cRxDoneSem,&xHigherPriorityTaskWoken);
        portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
	}
}


void uartTask(void* param){

	for(;;)
	  {
		if(xQueueReceive(i2cMsgQueue, uartTX,portMAX_DELAY)==pdTRUE){
	       HAL_GPIO_TogglePin(led_GPIO_Port, led_Pin);
		}
		HAL_UART_Transmit_IT(&CONSOLE_UART,uartTX,strlen((char*)uartTX));
	  }
}


/* USER CODE END Application */

