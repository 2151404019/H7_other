#ifndef __AUDIO_H
#define __AUDIO_H

#include "FreeRTOS.h"
#include "task.h"
#include "event_groups.h"
#include "queue.h"

#include "ff.h"
#include "ff_gen_drv.h"

#include "lvgl.h"

#include "SAI.h"

#include "app_audio_lib.h"
#include "app_wav_lib.h"
#include "app_ape_lib.h"
#include "app_flac_lib.h"
#include "app_mp3_lib.h"

#ifndef TRUE
	#define TRUE  1
#endif

#ifndef FALSE
	#define FALSE 0
#endif

/*
*********************************************************************************************************
*                                           宏定义
*********************************************************************************************************
*/
/* 音乐播放器用到的事件标志 */
#define MusicTaskReserved_0	        		(1 << 0)
#define MusicTaskAudioAdjust_1	        (1 << 1)
#define MusicTaskAudioPause_2						(1 << 2)
#define MusicTaskAudioResume_3					(1 << 3)
#define MusicTaskReserved_4							(1 << 4)
#define MusicTaskAudioPlay_5						(1 << 5)
#define MusicTaskAudioReturn_6					(1 << 6)
#define MusicTaskAudioGetTime_7					(1 << 7)
#define MusicTaskAudioStart_8						(1 << 8)
#define MusicTaskAudioFillBuffer1_9			(1 << 9)
#define MusicTaskAudioFillBuffer0_10		(1 << 10)
#define MusicTaskReserved_11						(1 << 11)
#define MusicTaskReserved_12						(1 << 12)
#define MusicTaskReserved_13						(1 << 13)
#define MusicTaskReserved_14						(1 << 14)
#define MusicTaskReserved_15						(1 << 15)

#define MusicTaskWaitFlag   		  	 	 	(MusicTaskAudioFillBuffer0_10 | MusicTaskAudioFillBuffer1_9 | MusicTaskAudioReturn_6 | MusicTaskAudioGetTime_7)
#define MusicTaskWaitBuffer  		    		(MusicTaskAudioFillBuffer0_10 | MusicTaskAudioFillBuffer1_9)

/*
*********************************************************************************************************
*                                          FatFS
*********************************************************************************************************
*/
extern char DiskPath[4]; /* SD卡逻辑驱动路径，比盘符0，就是"0:/" */
extern Diskio_drvTypeDef  SD_Driver;

extern FRESULT result;
extern FIL file;
extern UINT bw;
extern FATFS fs;

extern EventGroupHandle_t Event_Music;
extern QueueHandle_t Queue_Music;	

extern lv_obj_t* next_btn;

extern uint8_t Event_Music_isReady;

#endif