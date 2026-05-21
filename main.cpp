/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.cpp
  * @brief          : RTOS Queue Driven State Pattern Example
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

/* Private variables ---------------------------------------------------------*/

QueueHandle_t ledQueue;

/* Function Prototypes -------------------------------------------------------*/

void SystemClock_Config(void);
static void MX_GPIO_Init(void);

static void status_task_handler(void* parameters);
static void alert_task_handler(void* parameters);
static void error_task_handler(void* parameters);
static void led_manager_task_handler(void* parameters);

/* -------------------------------------------------------------------------- */
/*                            System State Enum                               */
/* -------------------------------------------------------------------------- */

typedef enum
{
    SYSTEM_NORMAL = 0,
    SYSTEM_ALERT,
    SYSTEM_ERROR

} SystemState_t;

/* -------------------------------------------------------------------------- */
/*                             Event Structure                                */
/* -------------------------------------------------------------------------- */

typedef struct
{
    SystemState_t requestedState;

} LedEvent_t;

/* -------------------------------------------------------------------------- */
/*                              State Pattern                                 */
/* -------------------------------------------------------------------------- */

class LedState
{
public:

    virtual void onEntry()
    {

    }

    virtual void execute() = 0;

    virtual void onExit()
    {

    }

    virtual const char* getName() = 0;

    virtual ~LedState()
    {

    }
};

/* -------------------------------------------------------------------------- */
/*                            NORMAL STATE                                    */
/* -------------------------------------------------------------------------- */

class NormalState : public LedState
{
public:

    void onEntry() override
    {
        HAL_GPIO_WritePin(GPIOD,
                          GPIO_PIN_12,
                          GPIO_PIN_RESET);
    }

    void execute() override
    {
        HAL_GPIO_TogglePin(GPIOD,
                           GPIO_PIN_12);

        vTaskDelay(pdMS_TO_TICKS(1000));
    }

    void onExit() override
    {

    }

    const char* getName() override
    {
        return "NORMAL";
    }
};

/* -------------------------------------------------------------------------- */
/*                            ALERT STATE                                     */
/* -------------------------------------------------------------------------- */

class AlertState : public LedState
{
public:

    void onEntry() override
    {
        HAL_GPIO_WritePin(GPIOD,
                          GPIO_PIN_13,
                          GPIO_PIN_RESET);
    }

    void execute() override
    {
        HAL_GPIO_TogglePin(GPIOD,
                           GPIO_PIN_13);

        vTaskDelay(pdMS_TO_TICKS(300));
    }

    void onExit() override
    {

    }

    const char* getName() override
    {
        return "ALERT";
    }
};

/* -------------------------------------------------------------------------- */
/*                            ERROR STATE                                     */
/* -------------------------------------------------------------------------- */

class ErrorState : public LedState
{
public:

    void onEntry() override
    {
        HAL_GPIO_WritePin(GPIOD,
                          GPIO_PIN_14,
                          GPIO_PIN_RESET);
    }

    void execute() override
    {
        HAL_GPIO_TogglePin(GPIOD,
                           GPIO_PIN_14);

        vTaskDelay(pdMS_TO_TICKS(100));
    }

    void onExit() override
    {

    }

    const char* getName() override
    {
        return "ERROR";
    }
};

/* -------------------------------------------------------------------------- */
/*                              LED MANAGER                                   */
/* -------------------------------------------------------------------------- */

class LEDManager
{
public:

    void setState(LedState* newState)
    {
        /* Guard against null */

        if(newState == nullptr)
        {
            return;
        }

        /* Avoid unnecessary transitions */

        if(currentState == newState)
        {
            return;
        }

        /* Exit current state */

        if(currentState != nullptr)
        {
            currentState->onExit();
        }

        /* Transition */

        currentState = newState;

        /* Enter new state */

        currentState->onEntry();
    }

    void processState()
    {
        if(currentState != nullptr)
        {
            currentState->execute();
        }
    }

    const char* getCurrentState()
    {
        if(currentState != nullptr)
        {
            return currentState->getName();
        }

        return "NONE";
    }

private:

    LedState* currentState = nullptr;
};

/* -------------------------------------------------------------------------- */
/*                        State Object Instances                              */
/* -------------------------------------------------------------------------- */

NormalState normalState;
AlertState  alertState;
ErrorState  errorState;

LEDManager ledManager;

/* -------------------------------------------------------------------------- */
/*                                  MAIN                                      */
/* -------------------------------------------------------------------------- */

int main(void)
{
    HAL_Init();

    /* Configure the system clock */
    SystemClock_Config();

    MX_GPIO_Init();

    /* Queue Creation */

    ledQueue = xQueueCreate(10,
                            sizeof(LedEvent_t));

    configASSERT(ledQueue != NULL);

    /* Task Handles */

    TaskHandle_t managerHandle;
    TaskHandle_t normalHandle;
    TaskHandle_t alertHandle;
    TaskHandle_t errorHandle;

    BaseType_t status;

    /* ---------------------------------------------------------------------- */
    /*                     LED MANAGER TASK                                   */
    /* ---------------------------------------------------------------------- */

    status = xTaskCreate(led_manager_task_handler,
                         "LED_MANAGER",
                         256,
                         NULL,
                         4,
                         &managerHandle);

    configASSERT(status == pdPASS);

    /* ---------------------------------------------------------------------- */
    /*                     NORMAL TASK                                        */
    /* ---------------------------------------------------------------------- */

    status = xTaskCreate(status_task_handler,
                         "NORMAL_TASK",
                         256,
                         NULL,
                         1,
                         &normalHandle);

    configASSERT(status == pdPASS);

    /* ---------------------------------------------------------------------- */
    /*                     ALERT TASK                                         */
    /* ---------------------------------------------------------------------- */

    status = xTaskCreate(alert_task_handler,
                         "ALERT_TASK",
                         256,
                         NULL,
                         2,
                         &alertHandle);

    configASSERT(status == pdPASS);

    /* ---------------------------------------------------------------------- */
    /*                     ERROR TASK                                         */
    /* ---------------------------------------------------------------------- */

    status = xTaskCreate(error_task_handler,
                         "ERROR_TASK",
                         256,
                         NULL,
                         3,
                         &errorHandle);

    configASSERT(status == pdPASS);

    /* Start Scheduler */

    vTaskStartScheduler();

    while(1)
    {

    }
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
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);
  /** Initializes the CPU, AHB and APB busses clocks
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 8;
  RCC_OscInitStruct.PLL.PLLN = 168;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 7;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }
  /** Initializes the CPU, AHB and APB busses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOE_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(CS_I2C_SPI_GPIO_Port, CS_I2C_SPI_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(OTG_FS_PowerSwitchOn_GPIO_Port, OTG_FS_PowerSwitchOn_Pin, GPIO_PIN_SET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOD, LD4_Pin|LD3_Pin|LD5_Pin|LD6_Pin
                          |Audio_RST_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : CS_I2C_SPI_Pin */
  GPIO_InitStruct.Pin = CS_I2C_SPI_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(CS_I2C_SPI_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : OTG_FS_PowerSwitchOn_Pin */
  GPIO_InitStruct.Pin = OTG_FS_PowerSwitchOn_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(OTG_FS_PowerSwitchOn_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : PDM_OUT_Pin */
  GPIO_InitStruct.Pin = PDM_OUT_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  GPIO_InitStruct.Alternate = GPIO_AF5_SPI2;
  HAL_GPIO_Init(PDM_OUT_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : B1_Pin */
  GPIO_InitStruct.Pin = B1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(B1_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : I2S3_WS_Pin */
  GPIO_InitStruct.Pin = I2S3_WS_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  GPIO_InitStruct.Alternate = GPIO_AF6_SPI3;
  HAL_GPIO_Init(I2S3_WS_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : SPI1_SCK_Pin SPI1_MISO_Pin SPI1_MOSI_Pin */
  GPIO_InitStruct.Pin = SPI1_SCK_Pin|SPI1_MISO_Pin|SPI1_MOSI_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  GPIO_InitStruct.Alternate = GPIO_AF5_SPI1;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pin : BOOT1_Pin */
  GPIO_InitStruct.Pin = BOOT1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(BOOT1_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : CLK_IN_Pin */
  GPIO_InitStruct.Pin = CLK_IN_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  GPIO_InitStruct.Alternate = GPIO_AF5_SPI2;
  HAL_GPIO_Init(CLK_IN_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : LD4_Pin LD3_Pin LD5_Pin LD6_Pin
                           Audio_RST_Pin */
  GPIO_InitStruct.Pin = LD4_Pin|LD3_Pin|LD5_Pin|LD6_Pin
                          |Audio_RST_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);

  /*Configure GPIO pins : I2S3_MCK_Pin I2S3_SCK_Pin I2S3_SD_Pin */
  GPIO_InitStruct.Pin = I2S3_MCK_Pin|I2S3_SCK_Pin|I2S3_SD_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  GPIO_InitStruct.Alternate = GPIO_AF6_SPI3;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure GPIO pin : VBUS_FS_Pin */
  GPIO_InitStruct.Pin = VBUS_FS_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(VBUS_FS_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : OTG_FS_ID_Pin OTG_FS_DM_Pin OTG_FS_DP_Pin */
  GPIO_InitStruct.Pin = OTG_FS_ID_Pin|OTG_FS_DM_Pin|OTG_FS_DP_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  GPIO_InitStruct.Alternate = GPIO_AF10_OTG_FS;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pin : OTG_FS_OverCurrent_Pin */
  GPIO_InitStruct.Pin = OTG_FS_OverCurrent_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(OTG_FS_OverCurrent_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : Audio_SCL_Pin Audio_SDA_Pin */
  GPIO_InitStruct.Pin = Audio_SCL_Pin|Audio_SDA_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_OD;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  GPIO_InitStruct.Alternate = GPIO_AF4_I2C1;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pin : MEMS_INT2_Pin */
  GPIO_InitStruct.Pin = MEMS_INT2_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_EVT_RISING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(MEMS_INT2_GPIO_Port, &GPIO_InitStruct);

}
/* -------------------------------------------------------------------------- */
/*                          STATUS TASK                                       */
/* -------------------------------------------------------------------------- */

static void status_task_handler(void* parameters)
{
    LedEvent_t event;

    event.requestedState = SYSTEM_NORMAL;

    while(1)
    {
        xQueueSend(ledQueue,
                   &event,
                   portMAX_DELAY);

        vTaskDelay(pdMS_TO_TICKS(5000));
    }
}

/* -------------------------------------------------------------------------- */
/*                          ALERT TASK                                        */
/* -------------------------------------------------------------------------- */

static void alert_task_handler(void* parameters)
{
    LedEvent_t event;

    event.requestedState = SYSTEM_ALERT;

    while(1)
    {
        xQueueSend(ledQueue,
                   &event,
                   portMAX_DELAY);

        vTaskDelay(pdMS_TO_TICKS(7000));
    }
}

/* -------------------------------------------------------------------------- */
/*                          ERROR TASK                                        */
/* -------------------------------------------------------------------------- */

static void error_task_handler(void* parameters)
{
    LedEvent_t event;

    event.requestedState = SYSTEM_ERROR;

    while(1)
    {
        xQueueSend(ledQueue,
                   &event,
                   portMAX_DELAY);

        vTaskDelay(pdMS_TO_TICKS(10000));
    }
}

/* -------------------------------------------------------------------------- */
/*                        LED MANAGER TASK                                    */
/* -------------------------------------------------------------------------- */

static void led_manager_task_handler(void* parameters)
{
    LedEvent_t receivedEvent;

    while(1)
    {
        if(xQueueReceive(ledQueue,
                         &receivedEvent,
                         portMAX_DELAY) == pdPASS)
        {
            switch(receivedEvent.requestedState)
            {
                case SYSTEM_NORMAL:

                    ledManager.setState(&normalState);
                    break;

                case SYSTEM_ALERT:

                    ledManager.setState(&alertState);
                    break;

                case SYSTEM_ERROR:

                    ledManager.setState(&errorState);
                    break;

                default:
                    /* Invalid transition protection */
                    break;
            }

            ledManager.processState();
        }
    }
}

/* -------------------------------------------------------------------------- */
/*                          Architecture Notes                                */
/* -------------------------------------------------------------------------- */

/*

Architecture Flow:
------------------

Tasks --> Queue --> LED Manager --> State Object --> GPIO

Key Features:
--------------

1. Queue-driven RTOS architecture
2. Centralized GPIO ownership
3. Runtime polymorphic state execution
4. Entry/Exit action support
5. Transition validation support
6. Modular scalable design
7. Improved maintainability
8. Reduced GPIO race conditions

State Pattern Benefits:
------------------------

- Cleaner separation of behaviors
- Easier scalability
- Better extensibility
- Reduced switch-case complexity
- Improved readability

*/
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  /* USER CODE BEGIN Callback 0 */

  /* USER CODE END Callback 0 */
  if (htim->Instance == TIM6) {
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
     tex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */

