/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file    App/custom_app.c
 * @author  MCD Application Team
 * @brief   Custom Example Application (Server) - FreeRTOS version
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
#include "app_common.h"
#include "dbg_trace.h"
#include "ble.h"
#include "custom_app.h"
#include "custom_stm.h"
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
typedef struct
{
	/* sensService */
	uint8_t               Senssendchar_Notification_Status;
	/* USER CODE BEGIN CUSTOM_APP_Context_t */

	/* USER CODE END CUSTOM_APP_Context_t */

	uint16_t              ConnectionHandle;
} Custom_App_Context_t;

/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private defines ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macros -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/**
 * START of Section BLE_APP_CONTEXT
 */

static Custom_App_Context_t Custom_App_Context;

/**
 * END of Section BLE_APP_CONTEXT
 */

uint8_t UpdateCharData[512];
uint8_t NotifyCharData[512];
uint16_t Connection_Handle;

osThreadId_t CustomAppProcessId;

const osThreadAttr_t CustomAppProcess_attr = {
		.name = CFG_CUSTOM_APP_PROCESS_NAME,
		.attr_bits = CFG_CUSTOM_APP_PROCESS_ATTR_BITS,
		.cb_mem = CFG_CUSTOM_APP_PROCESS_CB_MEM,
		.cb_size = CFG_CUSTOM_APP_PROCESS_CB_SIZE,
		.stack_mem = CFG_CUSTOM_APP_PROCESS_STACK_MEM,
		.priority = CFG_CUSTOM_APP_PROCESS_PRIORITY,
		.stack_size = CFG_CUSTOM_APP_PROCESS_STACK_SIZE
};

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
static void CustomAppProcess(void *argument);
static void Custom_Send_Sensor_Notification(void);

/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Functions Definition ------------------------------------------------------*/
void Custom_STM_App_Notification(Custom_STM_App_Notification_evt_t *pNotification)
{
	/* USER CODE BEGIN CUSTOM_STM_App_Notification_1 */

	/* USER CODE END CUSTOM_STM_App_Notification_1 */
	switch (pNotification->Custom_Evt_Opcode)
	{
	/* USER CODE BEGIN CUSTOM_STM_App_Notification_Custom_Evt_Opcode */

	/* USER CODE END CUSTOM_STM_App_Notification_Custom_Evt_Opcode */

	/* sensService */
	case CUSTOM_STM_SENSCHAR_WRITE_EVT:
		/* USER CODE BEGIN CUSTOM_STM_SENSCHAR_WRITE_EVT */

		if(pNotification->DataTransfered.pPayload[0] == 'H')
		{
			//HAL_TIM_Base_Start(&htim2);
			HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, 1);
		}
		if(pNotification->DataTransfered.pPayload[0] == 'A')
		{
			//HAL_TIM_Base_Stop(&htim2);
			HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, 0);
		}

		/* USER CODE END CUSTOM_STM_SENSCHAR_WRITE_EVT */
		break;

	case CUSTOM_STM_SENSSENDCHAR_NOTIFY_ENABLED_EVT:
		/* USER CODE BEGIN CUSTOM_STM_SENSSENDCHAR_NOTIFY_ENABLED_EVT */
		Custom_App_Context.Senssendchar_Notification_Status = 1;
		//HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, 1);

		/* USER CODE END CUSTOM_STM_SENSSENDCHAR_NOTIFY_ENABLED_EVT */
		break;

	case CUSTOM_STM_SENSSENDCHAR_NOTIFY_DISABLED_EVT:
		/* USER CODE BEGIN CUSTOM_STM_SENSSENDCHAR_NOTIFY_DISABLED_EVT */
		Custom_App_Context.Senssendchar_Notification_Status = 0;
		//HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, 0);

		/* USER CODE END CUSTOM_STM_SENSSENDCHAR_NOTIFY_DISABLED_EVT */
		break;

	case CUSTOM_STM_NOTIFICATION_COMPLETE_EVT:
		/* USER CODE BEGIN CUSTOM_STM_NOTIFICATION_COMPLETE_EVT */

		/* USER CODE END CUSTOM_STM_NOTIFICATION_COMPLETE_EVT */
		break;

	default:
		/* USER CODE BEGIN CUSTOM_STM_App_Notification_default */

		/* USER CODE END CUSTOM_STM_App_Notification_default */
		break;
	}
	/* USER CODE BEGIN CUSTOM_STM_App_Notification_2 */

	/* USER CODE END CUSTOM_STM_App_Notification_2 */
	return;
}

void Custom_APP_Notification(Custom_App_ConnHandle_Not_evt_t *pNotification)
{
	/* USER CODE BEGIN CUSTOM_APP_Notification_1 */

	/* USER CODE END CUSTOM_APP_Notification_1 */

	switch (pNotification->Custom_Evt_Opcode)
	{
	/* USER CODE BEGIN CUSTOM_APP_Notification_Custom_Evt_Opcode */

	/* USER CODE END CUSTOM_APP_Notification_Custom_Evt_Opcode */
	case CUSTOM_CONN_HANDLE_EVT:
		/* USER CODE BEGIN CUSTOM_CONN_HANDLE_EVT */
		HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, 1);

		/* USER CODE END CUSTOM_CONN_HANDLE_EVT */
		break;

	case CUSTOM_DISCON_HANDLE_EVT:
		/* USER CODE BEGIN CUSTOM_DISCON_HANDLE_EVT */
		Custom_App_Context.Senssendchar_Notification_Status = 0;
		HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, 0);
		/* USER CODE END CUSTOM_DISCON_HANDLE_EVT */
		break;

	default:
		/* USER CODE BEGIN CUSTOM_APP_Notification_default */

		/* USER CODE END CUSTOM_APP_Notification_default */
		break;
	}

	/* USER CODE BEGIN CUSTOM_APP_Notification_2 */

	/* USER CODE END CUSTOM_APP_Notification_2 */

	return;
}

void Custom_APP_Init(void)
{
	Custom_App_Context.Senssendchar_Notification_Status = 0;
	CustomAppProcessId = osThreadNew(CustomAppProcess, NULL, &CustomAppProcess_attr);
	/* USER CODE BEGIN CUSTOM_APP_Init */

	/* USER CODE END CUSTOM_APP_Init */
	return;
}

/* USER CODE BEGIN FD */

/* USER CODE END FD */

/*************************************************************
 *
 * LOCAL FUNCTIONS
 *
 *************************************************************/
static void CustomAppProcess(void *argument)
{
	UNUSED(argument);

	for(;;)
	{
		osThreadFlagsWait(1, osFlagsWaitAny, osWaitForever);
		Custom_Send_Sensor_Notification();
	}
}

/* USER CODE BEGIN FD_LOCAL_FUNCTIONS */

uint8_t TestCounter = 0;
static void Custom_Send_Sensor_Notification(void)
{
	if (Custom_App_Context.Senssendchar_Notification_Status)
	{
		/* USER CODE BEGIN Custom_Send_Sensor_Notification_1 */

		NotifyCharData[0] = 0xAA;
		NotifyCharData[1] = 0xBB;
		NotifyCharData[2] = 0xCC;
		NotifyCharData[3] = 0xDD;
		NotifyCharData[4] = TestCounter;
		TestCounter++;


		/* USER CODE END Custom_Send_Sensor_Notification_1 */

		Custom_STM_App_Update_Char_Variable_Length(CUSTOM_STM_SENSSENDCHAR, (uint8_t *)NotifyCharData, 5);
	}
}

void BLE_Send_Sensor_Action(void)
{
	osThreadFlagsSet(CustomAppProcessId, 1);
}

/* USER CODE END FD_LOCAL_FUNCTIONS */
