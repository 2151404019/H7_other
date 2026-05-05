#include "main.h"

#include "rt_Memory.h"

#include "lpuart.h"
#include "W25Qxx.h"
#include "SDMMC.h"

#include "MainGui.h"

#include "app_audio_lib.h"
#include "Audio.h"

#include "mp3Player.h"
#include "i8080.h"
#include "OV2640.h"

/* 歌曲路径字符长度 */
#define MusicPathSzie       255 
  
void SystemClock_Config(void);
void PeriphCommonClock_Config(void);
static void MPU_Config(void);
static void MX_GPIO_Init(void);

FATFS fs;
char DiskPath[4]; /* SD卡逻辑驱动路径，比盘符0，就是"0:/" */

static TaskHandle_t app_task_t;
static TaskHandle_t Gui_task_t;
static TaskHandle_t Contrl_task_t;
static TaskHandle_t Task_resource_t;
static TaskHandle_t taskcreate_t;

EventGroupHandle_t Event_Music;				//音乐事件组
uint8_t Event_Music_isReady;					//音乐事件组就绪位
QueueHandle_t Queue_Music;						//音乐消息队列

void vApplicationStackOverflowHook(TaskHandle_t xTask, uint8_t *pcTaskName)
{
	myprintf("%s overflow\r\n", pcTaskGetName);
}

extern volatile uint32_t run_time_cnt;
void Task_resource()
{
	UBaseType_t uxFree;
	for(;;)
	{
		vTaskDelay(1000);
		uxFree = uxTaskGetStackHighWaterMark(app_task_t);
		myprintf("--------app task : %d--------\r\n", uxFree);
		uxFree = uxTaskGetStackHighWaterMark(Gui_task_t);
		myprintf("--------Gui task : %d--------\r\n", uxFree);
		uxFree = xPortGetFreeHeapSize();
		myprintf("--------Free heap : %d--------\r\n", uxFree);
	
	}
}

char *name;		//传过来的Music_name

const char s_MusicPathDir[] = {"0:/Music/"};     /* 存储器中歌曲存放的路径 */
static uint8_t s_MusicName[MusicPathSzie] = {0}; /* 用于记录当前播放的歌曲 */
void app_task()
{
	BSP_WM8978Init();
	
	BaseType_t res;

	for(;;)
	{
//		HAL_GPIO_TogglePin(GPIOG, GPIO_PIN_5);
//		vTaskDelay(500);	
//		WavMusicPlay("0:/Music/赠予你的爱之歌.wav");
//		MP3MusicPlay("0:/Music/HANABI.mp3");
//		FLACMusicPlay("0:/Music/HANABI.flac");
//		APEMusicPlay("0:/Music/明明就.ape");
		
		res = xQueueReceive(Queue_Music, 
												&name, 
												portMAX_DELAY);
		
		if(res == pdTRUE)
		{
			memset(s_MusicName, 0, MusicPathSzie);
			
			strcpy((char *)s_MusicName, s_MusicPathDir);
			strcat((char *)s_MusicName, name);
			
			if(strstr(name,".wav")||strstr(name,".WAV"))
			{
//				myprintf(path_name);
//				WavMusicPlay("0:/Music/赠予你的爱之歌.wav");
				WavMusicPlay((const char *)s_MusicName);
			}
			else if(strstr(name,".mp3")||strstr(name,".MP3"))
			{
//				myprintf(path_name);
				MP3MusicPlay((const char *)s_MusicName);
			}
		}
		else
			vTaskDelay(1);
//			myprintf("xQueueReceive time out\r\n");

	}
}

void GUI_task()
{
	for(;;)
	{
		Main_Gui();
	}
}

void Contrl_task()
{
	for(;;)
	{
		Music_Volume();
		vTaskDelay(500);
	}
}

void TaskStart()
{
	BaseType_t xbit;
	
	Event_Music = xEventGroupCreate();											//创建Musiic事件组
	Queue_Music = xQueueCreate(1, sizeof(char*));						//创建Music消息队列
	
	vTaskDelay(10);
	
	xbit = xTaskCreate(app_task, "app_task", (512 * 10), NULL, 4, &app_task_t);
	if(xbit != pdPASS)
		myprintf("task create fail\r\n");
	
	xbit = xTaskCreate(GUI_task, "GUI_task", (512 * 4), NULL, 3, &Gui_task_t);
	if(xbit != pdPASS)
		myprintf("task create fail\r\n");
	
	xbit = xTaskCreate(Contrl_task, "Contrl_task", 128, NULL, 1, &Contrl_task_t);
	if(xbit != pdPASS)
		myprintf("task create fail\r\n");	
//	xbit = xTaskCreate(Task_resource, "Task_resource", (512), NULL, 1, &Task_resource_t);
//	if(xbit != pdPASS)
//	{
//		myprintf("task create fail\r\n");
//	}	
	
	vTaskDelete(taskcreate_t);
}

int main(void)
{
  MPU_Config();

  HAL_Init();

  SystemClock_Config();
	PeriphCommonClock_Config();
	
	SCB_EnableDCache();
	SCB_EnableICache();

	MX_GPIO_Init();
  /* USER CODE BEGIN SysInit */
	MX_LPUART1_UART_Init();
	W25Qxx_Init();
	HAL_Delay(10);
	uint32_t ID = W25Qxx_ReadID();
//	myprintf("W25Qxx id is %08x\r\n", ID);
	
	FRESULT res;
	
	BSP_SD_Init();
	
	FATFS_LinkDriver(&SD_Driver, DiskPath);
	res = f_mount(&fs, "0", 0);
	if(res != FR_OK)
	{
		myprintf("res is %d", res);
	}

//  MX_USB_DEVICE_Init();
	
	xTaskCreate(TaskStart, "TaskStart", 512, NULL, 3, &taskcreate_t);
	vTaskStartScheduler();

	myprintf("FreeRTOS run error");
  while (1)
  {

//		mp3PlayerDemo("0:/test.mp3");
  }

}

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
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI48|RCC_OSCILLATORTYPE_CSI
                              |RCC_OSCILLATORTYPE_HSI|RCC_OSCILLATORTYPE_LSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_DIV1;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.LSIState = RCC_LSI_ON;
  RCC_OscInitStruct.HSI48State = RCC_HSI48_ON;
  RCC_OscInitStruct.CSIState = RCC_CSI_ON;
  RCC_OscInitStruct.CSICalibrationValue = RCC_CSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 32;
  RCC_OscInitStruct.PLL.PLLN = 480;
  RCC_OscInitStruct.PLL.PLLP = 2;
  RCC_OscInitStruct.PLL.PLLQ = 4;
  RCC_OscInitStruct.PLL.PLLR = 2;
  RCC_OscInitStruct.PLL.PLLRGE = RCC_PLL1VCIRANGE_1;
  RCC_OscInitStruct.PLL.PLLVCOSEL = RCC_PLL1VCOWIDE;
  RCC_OscInitStruct.PLL.PLLFRACN = 0;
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

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK)
  {
    Error_Handler();
  }
  HAL_RCC_MCOConfig(RCC_MCO1, RCC_MCO1SOURCE_HSI48, RCC_MCODIV_2);
  __HAL_RCC_PLL2CLKOUT_ENABLE(RCC_PLL2_DIVP);
  HAL_RCC_MCOConfig(RCC_MCO2, RCC_MCO2SOURCE_PLL2PCLK, RCC_MCODIV_6);

}

void PeriphCommonClock_Config(void)
{
  RCC_PeriphCLKInitTypeDef PeriphClkInitStruct = {0};

  /** Initializes the peripherals clock
  */
  PeriphClkInitStruct.PeriphClockSelection = RCC_PERIPHCLK_ADC|RCC_PERIPHCLK_SAI1
                              |RCC_PERIPHCLK_SPI2|RCC_PERIPHCLK_FDCAN;
  PeriphClkInitStruct.PLL2.PLL2M = 40;
  PeriphClkInitStruct.PLL2.PLL2N = 384;
  PeriphClkInitStruct.PLL2.PLL2P = 50;
  PeriphClkInitStruct.PLL2.PLL2Q = 5;
  PeriphClkInitStruct.PLL2.PLL2R = 5;
  PeriphClkInitStruct.PLL2.PLL2RGE = RCC_PLL2VCIRANGE_1;
  PeriphClkInitStruct.PLL2.PLL2VCOSEL = RCC_PLL2VCOWIDE;
  PeriphClkInitStruct.PLL2.PLL2FRACN = 0;
  PeriphClkInitStruct.PLL3.PLL3M = 32;
  PeriphClkInitStruct.PLL3.PLL3N = 100;
  PeriphClkInitStruct.PLL3.PLL3P = 1;
  PeriphClkInitStruct.PLL3.PLL3Q = 2;
  PeriphClkInitStruct.PLL3.PLL3R = 2;
  PeriphClkInitStruct.PLL3.PLL3RGE = RCC_PLL3VCIRANGE_1;
  PeriphClkInitStruct.PLL3.PLL3VCOSEL = RCC_PLL3VCOWIDE;
  PeriphClkInitStruct.PLL3.PLL3FRACN = 0;
  PeriphClkInitStruct.Sai1ClockSelection = RCC_SAI1CLKSOURCE_PLL2;
  PeriphClkInitStruct.Spi123ClockSelection = RCC_SPI123CLKSOURCE_PLL3;
  PeriphClkInitStruct.FdcanClockSelection = RCC_FDCANCLKSOURCE_PLL2;
  PeriphClkInitStruct.AdcClockSelection = RCC_ADCCLKSOURCE_PLL3;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct) != HAL_OK)
  {
    Error_Handler();
  }
	
	__HAL_RCC_CSI_ENABLE();
	__HAL_RCC_SYSCFG_CLK_ENABLE();
	HAL_EnableCompensationCell();
	
	__HAL_RCC_D2SRAM1_CLK_ENABLE();
	__HAL_RCC_D2SRAM2_CLK_ENABLE();
	__HAL_RCC_D2SRAM3_CLK_ENABLE();
}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */
	GPIO_InitTypeDef GPIO_InitStruct = {0};	
  /* GPIO Ports Clock Enable */
	__HAL_RCC_GPIOA_CLK_ENABLE();
	__HAL_RCC_GPIOB_CLK_ENABLE();
	__HAL_RCC_GPIOC_CLK_ENABLE();
	__HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOE_CLK_ENABLE();
	__HAL_RCC_GPIOF_CLK_ENABLE();
	__HAL_RCC_GPIOG_CLK_ENABLE();
	
	GPIO_InitStruct.Pin = GPIO_PIN_5;
	GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(GPIOG, &GPIO_InitStruct);
	
	GPIO_InitStruct.Pin = GPIO_PIN_7;
	GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(GPIOG, &GPIO_InitStruct);
	
	HAL_GPIO_WritePin(GPIOG, GPIO_PIN_5, 0);
	HAL_GPIO_WritePin(GPIOG, GPIO_PIN_7, 0);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

 /* MPU Configuration */

void MPU_Config(void)
{
  MPU_Region_InitTypeDef MPU_InitStruct = {0};

  /* Disables the MPU */
  HAL_MPU_Disable();

	MPU_InitStruct.Enable 					= MPU_REGION_ENABLE;
  MPU_InitStruct.Number 					= MPU_REGION_NUMBER0;
  MPU_InitStruct.BaseAddress 			= 0x24000000;
  MPU_InitStruct.Size 						= MPU_REGION_SIZE_512KB;
  MPU_InitStruct.SubRegionDisable = 0x00;
  MPU_InitStruct.TypeExtField 		= MPU_TEX_LEVEL1;
  MPU_InitStruct.AccessPermission = MPU_REGION_FULL_ACCESS;
  MPU_InitStruct.DisableExec 			= MPU_INSTRUCTION_ACCESS_ENABLE;
  MPU_InitStruct.IsShareable 			= MPU_ACCESS_NOT_SHAREABLE;
  MPU_InitStruct.IsCacheable 			= MPU_ACCESS_NOT_CACHEABLE;
  MPU_InitStruct.IsBufferable 		= MPU_ACCESS_NOT_BUFFERABLE;
	
	HAL_MPU_ConfigRegion(&MPU_InitStruct);
	
	MPU_InitStruct.Enable 					= MPU_REGION_ENABLE;
  MPU_InitStruct.Number 					= MPU_REGION_NUMBER0;
  MPU_InitStruct.BaseAddress 			= 0x30000000;
  MPU_InitStruct.Size 						= MPU_REGION_SIZE_128KB;
  MPU_InitStruct.SubRegionDisable = 0x00;
  MPU_InitStruct.TypeExtField 		= MPU_TEX_LEVEL1;
  MPU_InitStruct.AccessPermission = MPU_REGION_FULL_ACCESS;
  MPU_InitStruct.DisableExec 			= MPU_INSTRUCTION_ACCESS_DISABLE;
  MPU_InitStruct.IsShareable 			= MPU_ACCESS_NOT_SHAREABLE;
  MPU_InitStruct.IsCacheable 			= MPU_ACCESS_NOT_CACHEABLE;
  MPU_InitStruct.IsBufferable 		= MPU_ACCESS_NOT_BUFFERABLE;
	
//	HAL_MPU_ConfigRegion(&MPU_InitStruct);
	
	MPU_InitStruct.Enable 					= MPU_REGION_ENABLE;
  MPU_InitStruct.Number 					= MPU_REGION_NUMBER1;
  MPU_InitStruct.BaseAddress 			= 0x60000000;
  MPU_InitStruct.Size 						= MPU_REGION_SIZE_256MB;
  MPU_InitStruct.SubRegionDisable = 0x00;
  MPU_InitStruct.TypeExtField 		= MPU_TEX_LEVEL0;
  MPU_InitStruct.AccessPermission = MPU_REGION_FULL_ACCESS;
  MPU_InitStruct.DisableExec 			= MPU_INSTRUCTION_ACCESS_ENABLE;
  MPU_InitStruct.IsShareable 			= MPU_ACCESS_NOT_SHAREABLE;
  MPU_InitStruct.IsCacheable 			= MPU_ACCESS_NOT_CACHEABLE;
  MPU_InitStruct.IsBufferable 		= MPU_ACCESS_BUFFERABLE;

  HAL_MPU_ConfigRegion(&MPU_InitStruct);
  /* Enables the MPU */
  HAL_MPU_Enable(MPU_PRIVILEGED_DEFAULT);

}

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  myprintf("Error_Handler\r\n");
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
