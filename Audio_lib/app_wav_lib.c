/*
*********************************************************************************************************
*
*	模块名称 : WAV播放应用
*	文件名称 : app_wav_lib.c
*	版    本 : V1.0
*	说    明 : WAV软解的实现，WAV相对比较简单，除了头文件，剩下的就是音频数据。
*              功能说明：
*              1. 函数LoadWavHead和DumpWavHead用于WAV文件的解析。
*              2. WavMusicPlay的实现是基于uCOS-III操作系统的。
*              3. 支持上一曲，下一曲，快进和快退，常用的采样率都支持，单声道和立体声也都支持。
*                 当前仅支持16位音频，如果是24位的WAV会被转换成16位进行播放。
*              4. 仅g_tWav是全局变量，其余都是使用局部变量和动态内存。
*
*	修改记录 :
*		版本号    日期         作者         说明
*       V1.0    2016-02-16   Eric2013       首发
*
*	Copyright (C), 2015-2020, 安富莱电子 www.armfly.com
*
*********************************************************************************************************
//*/
//#include "includes.h"
//#include "MainTask.h"
#include "stm32h7xx.h"

#include "app_wav_lib.h"
#include "app_audio_lib.h"
#include "Audio.h"

#include "rt_Memory.h"
#include "lpuart.h"

#include "string.h"
#include "stdio.h"

#include "W25Qxx.h"

/*
*********************************************************************************************************
*	                                  用于本文件的调试
*********************************************************************************************************
*/
#if 0
	#define printf_Wavdbg myprintf
#else
	#define printf_Wavdbg(...)
#endif


/*
*********************************************************************************************************
*	                                         宏定义
*********************************************************************************************************
*/
#define Wav_DMABufferSize     1024*5  /* 定义的DMA双缓冲大小，单位字节 */


/*
*********************************************************************************************************
                                          文件内部调用的函数
*********************************************************************************************************
*/
static uint8_t LoadWavHead(FIL *_pFile, WavHead_T *_WavHead);
static void DumpWavHead(WavHead_T *_WavHead);
static uint32_t Wav_FillAudio(FIL *_pFile, 
	                          uint16_t *_ptr, 
                              uint16_t *_ptrtemp, 
                              uint16_t _usSize, 
                              uint8_t usBitsPerSample);
static void Wav_TimeShow(FIL *_pFile, WavHead_T * _WavHead);
static void Wav_TimeSet(FIL *_pFile, WavHead_T * _WavHead);


/*
*********************************************************************************************************
*	函 数 名: LoadWavHead
*	功能说明: 解析Wav音频头文件
*	形    参: _pFile     文件句柄
*             _WavHead   Wav头文件结构体变量地址
*	返 回 值: TRUE(1) 表示成功， FALSE(0)表示失败
*********************************************************************************************************
*/
static uint8_t LoadWavHead(FIL *_pFile, WavHead_T *_WavHead)
{
	RiffHead_T   tRiffChunk;
	FactBlock_T  tFactChunk;
	INFO_Child_T tInfoChunk;
	UINT BytesRead;
	
	memset(g_tWav.Songer_name, 0, sizeof(g_tWav.Songer_name));		//清空buf
	
	sprintf(g_tWav.Songer_name, "null");
	
	/* 定位到文件起始地址进行读取 */
	f_lseek (_pFile, 0);
	/* 第1步：先读取RiffChunk并验证ID和Type是否正确 *******************************************************/
	f_read(_pFile, (BYTE *)&(tRiffChunk), sizeof(tRiffChunk), &BytesRead);
	
	if(strncmp((char *)tRiffChunk.ucRiffID, "RIFF", 4) || strncmp((char *)tRiffChunk.ucWaveID, "WAVE", 4))
	{
		return 0;	
	}
		
	/* 第2步：读取FmtChunk ******************************************************************************/
	f_read(_pFile, (BYTE *)(&_WavHead->tFmt), sizeof(_WavHead->tFmt)-2, &BytesRead);
	
	/*
	   一般情况下uiSize为16，此时最后附加信息没有；如果为18则最后多了2个字节的附加信息。
       主要由一些软件制成的wav格式中含有该2个字节的，如果有附件信息则进行读取。
	*/
	if(_WavHead->tFmt.uiSize == 18)
	{
		f_read(_pFile, _WavHead->tFmt.ucAddtional, 2, &BytesRead);
	}
		
	/* 第3步：读取FactChunk ****************************************************************************/
	f_read(_pFile, &tFactChunk, sizeof(tFactChunk), &BytesRead);
	
	/* 检查是否为FactChunk，如果不是执行如下代码 */
	//https://www.recordingblogs.com/wiki/list-chunk-of-a-wave-file 	 LIST-INFO解析
	if(strncmp((char *)tFactChunk.ucFactID, "LIST", 4) && strncmp((char *)tFactChunk.ucFactID, "fact", 4))
	{
//		if(strncmp((char*)tFactChunk.ucFactID, "LIST", 4) == 0)		//fact 标识 LIST
//		{
//			memcpy(_WavHead->tData.ucDataID, tFactChunk.ucFactID, 4);
//			_WavHead->tData.uiDataSize = tFactChunk.uiFactSize;
//			_WavHead->uiDataOffset = 28 + _WavHead->tFmt.uiSize;
//		}
		
		/* 进一步检查是否为DataChunk*/
		if(strncmp((char*)tFactChunk.ucFactID, "data", 4)==0)
		{
			memcpy(_WavHead->tData.ucDataID, tFactChunk.ucFactID, 4);
			_WavHead->tData.uiDataSize = tFactChunk.uiFactSize;
			/* tRiffChunk + FmtChunk前两个成员 + DataBlock_T = 12 + 8 + 8 = 28 */
			_WavHead->uiDataOffset = 28 + _WavHead->tFmt.uiSize;
			
			return TRUE;
		}
		else 
		{
			return FALSE;
		}
	}
	/* 检查是否为FactChunk，如果是执行如下代码 */
	else 
	{
		uint16_t point = _pFile->fptr;	

		uint8_t List_header[4];
		
		if(strncmp((char *)tFactChunk.ucFactID, "LIST", 4) == 0)
		{
			f_read(_pFile, List_header, 4, &BytesRead);
			
			if(strncmp((char *)List_header, "INFO", 4) == 0)
			{
				while((_pFile->fptr - point) < tFactChunk.uiFactSize)
				{
					f_read(_pFile, &tInfoChunk, sizeof(tInfoChunk), &BytesRead);
					
					if(strncmp((char *)tInfoChunk.ucLIST_Child, "IART", 4) == 0)			//歌手
					{
						f_read(_pFile, &g_tWav.Songer_name, tInfoChunk.uiSize + 1, &BytesRead);
						f_lseek(_pFile, _pFile->fptr - tInfoChunk.uiSize - 1);
					}
					
					if(strncmp((char *)tInfoChunk.ucLIST_Child, "INAM", 4) == 0)			//歌名
					{
						
					}
					
					f_lseek(_pFile, _pFile->fptr + tInfoChunk.uiSize + 1);
				}
			}
		}
		else					//fact 无专辑信息
		{
			f_lseek(_pFile, point + tFactChunk.uiFactSize);
		}
	}
	
	/* 第4步：读取DataChunk ***********************************************************************/
	f_read(_pFile, &_WavHead->tData, sizeof(_WavHead->tData), &BytesRead);
	if(strncmp((char*)_WavHead->tData.ucDataID,"data",4))
	{
		return FALSE;
	}
	
	/* tRiffChunk + FmtChunk前两个成员 + FactChunk前两个成员 + DataBlock_T = 12 + 8 + 8 + 8 = 36 */
	_WavHead->uiDataOffset = 36 + _WavHead->tFmt.uiSize +  tFactChunk.uiFactSize;
	
	return TRUE;
}

/*
*********************************************************************************************************
*	函 数 名: DumpWavHead
*	功能说明: 解析Wav音频头文件，获得音频执行时间和相关的音频信息记录到变量g_tWav.usInfo里面
*	形    参: _WavHead   Wav头文件结构体变量地址
*	返 回 值: 无
*********************************************************************************************************
*/
typedef struct
{
	uint32_t Fs;
	uint8_t  pFs[8]; 
}DispFS_T;

const DispFS_T g_tDispFS[]=
{ 
	{8000 ,  "8KHz"}, 
	{16000,  "16KHz"},	
	{32000,  "32KHz"},	
	{48000,  "48KHz"},	
	{96000,  "96KHz"},  
	{192000, "192KHz"}, 
	
	{110250,  "11.02KHz"}, 
	{22050,  "22.05KHz"},  
	{44100,  "44.1KHz"},  
}; 

static void DumpWavHead(WavHead_T *_WavHead)
{
	uint32_t n;
	
	/* 1. 通过采样率获得采样率的字符型 */
	for(n = 0; n < (sizeof(g_tDispFS)/sizeof(g_tDispFS[0])); n++)
	{
		if(_WavHead->tFmt.uiSamplePerSec == g_tDispFS[n].Fs)
		{
			break;
		}	
	}
	
	/* 2. 记录采样率，采样位数和立体声（单通道）到变量g_tWav.usInfo里面 */
	sprintf((char *)g_tWav.usInfo, "%s/%dbits/",  g_tDispFS[n].pFs, _WavHead->tFmt.usBitsPerSample);
	switch(_WavHead->tFmt.usChannels)
	{
		case 2:
			strcat((char *)g_tWav.usInfo, "Stereo");
			break;

		case 1:
			strcat((char *)g_tWav.usInfo, "Mono");
			break;
		
		default:
			break;
	}
	
	/* 3.获得音频的执行时间 */
	if((_WavHead->tFmt.uiSamplePerSec != 0 && _WavHead->tFmt.usChannels != 0) && (_WavHead->tFmt.usBitsPerSample != 0))
	{
		g_tWav.uiTotalTime = _WavHead->tData.uiDataSize / _WavHead->tFmt.uiSamplePerSec / _WavHead->tFmt.usChannels;
		g_tWav.uiTotalTime = g_tWav.uiTotalTime * 8 / _WavHead->tFmt.usBitsPerSample;

	}
}

/*
*********************************************************************************************************
*	函 数 名: Wav_FillAudio
*	功能说明: 读取音频数据填充到DMA的双缓冲中
*	形    参: _pFile            FIL文件
*             _ptr              读取的音频数据放到此缓存中
*             _ptrtemp          用于数据的临时存放
*             _usSize           要读取的数据大小
*             usBitsPerSample   音频采样大小，16位或者24位
*	返 回 值: 返回实际读取的字节数
*********************************************************************************************************
*/
static uint32_t Wav_FillAudio(FIL *_pFile, uint16_t *_ptr, uint16_t *_ptrtemp, uint16_t _usSize, uint8_t usBitsPerSample)
{
	uint32_t NumBytesReq;
//	uint32_t NumBytesRead;
	UINT NumBytesRead;
	uint32_t i;
	uint8_t *p;
	
	FRESULT res;
	
	/* 24位音频转换为16位进行播放，SAI音频接口的24位音频播放暂时未解决 */
	if(usBitsPerSample == 24)
	{
		/* 需要读取的字节数 */
		NumBytesReq=(_usSize / 2) * 3;						

		f_read(_pFile, _ptrtemp, NumBytesReq, &NumBytesRead);	
		p = (uint8_t *)_ptrtemp;
		for(i = 0; i < _usSize; i += 2, p += 3)
		{
			_ptr[i]   = p[1];
			_ptr[i+1] = p[2]; 
		} 
		
		/* 实际需读取的字节数 */
		NumBytesRead = (NumBytesRead / 3) * 2;		
	}
	/* 16位音频 */
	else 
	{
		f_read(_pFile, (uint16_t *)_ptr, _usSize, &NumBytesRead);	
	}
	
	if(NumBytesRead < _usSize)
	{
		/* 不足的补0 */
		for(i = NumBytesRead; i < _usSize; i++)
		{
			_ptr[i] = 0; 				
		}
	}
	
	return NumBytesRead;
} 

/*
*********************************************************************************************************
*	函 数 名: Wav_TimeShow
*	功能说明: 用于获取和设置音频当前的播放时间 
*	形    参: _pFile   FIL文件
*             _WavHead Wav头文件结构体变量地址
*	返 回 值: 无
*********************************************************************************************************
*/
static void Wav_TimeShow(FIL *_pFile, WavHead_T * _WavHead)
{	
	uint32_t uiPos;
	
	uiPos = _pFile->fptr -  _WavHead->uiDataOffset;
	g_tWav.uiCurTime  = uiPos / _WavHead->tFmt.uiSamplePerSec / _WavHead->tFmt.usChannels;
	g_tWav.uiCurTime  = g_tWav.uiCurTime * 8 / _WavHead->tFmt.usBitsPerSample;
}

static void Wav_TimeSet(FIL *_pFile, WavHead_T * _WavHead)
{	
	uint32_t uiPos;
	
	uiPos  = g_tWav.uiCurTime * _WavHead->tFmt.usBitsPerSample / 8;
	uiPos = uiPos *  _WavHead->tFmt.usChannels *  _WavHead->tFmt.uiSamplePerSec;
	uiPos = _WavHead->uiDataOffset + uiPos;
	f_lseek(_pFile, uiPos);
}

/*
*********************************************************************************************************
*	函 数 名: GetWavRuntime
*	功能说明: 专门用于获取Wav音频的运行时间，方便emWin显示歌曲列表时时间的显示。
*	形    参: _pPath       文件所在路径
*             uiTotalTime  歌曲执行时间
*	返 回 值: TRUE(1) 表示成功， FALSE(0)表示失败
*********************************************************************************************************
*/
uint32_t GetWavRuntime(uint8_t *_pPath, uint32_t *uiTotalTime)
{
	WavHead_T tWavHead;
	FIL fout;
	FRESULT res;
	
	
	/* 1. 打开wav音频文件解析其头文件信息 */
	res = f_open(&fout, (TCHAR*)_pPath, FA_READ);
	
	if(res == FR_OK)
	{
		LoadWavHead(&fout, &tWavHead);
		f_close(&fout);
	}
	else
	{
		return FALSE;		
	}

	/* 2. 获得WAV音频的执行时间 */
	if((tWavHead.tFmt.uiSamplePerSec!=0 && tWavHead.tFmt.usChannels!=0) && (tWavHead.tFmt.usBitsPerSample!=0))
	{
		*uiTotalTime = tWavHead.tData.uiDataSize / tWavHead.tFmt.uiSamplePerSec / tWavHead.tFmt.usChannels;
		*uiTotalTime = *uiTotalTime * 8 / tWavHead.tFmt.usBitsPerSample;
		return TRUE;
	}
	
	return FALSE;
}

/*
*********************************************************************************************************
*	函 数 名: GetWavInfo
*	功能说明: 专门用于获取Wav音频的运行时间，方便emWin显示歌曲列表时时间的显示。
*	形    参: _pPath       文件所在路径
*	返 回 值: TRUE(1) 表示成功， FALSE(0)表示失败
*********************************************************************************************************
*/
uint32_t GetWavInfo(uint8_t *_pPath)
{
	WavHead_T tWavHead;
	FIL fout;
	FRESULT res;

	/* 1. 打开wav音频文件解析其头文件信息 */	
	res = f_open(&fout, (TCHAR*)_pPath, FA_READ);
	
	if(res == FR_OK)
	{
		LoadWavHead(&fout, &tWavHead);
		DumpWavHead(&tWavHead);
		f_close(&fout);
		return TRUE;
	}
	
	return FALSE;
}

/*
*********************************************************************************************************
*	函 数 名: WavMusicPlay
*	功能说明: 播放WAV音频
*	形    参: filename  歌曲的路径 
*	返 回 值: 无
*********************************************************************************************************
*/
void WavMusicPlay(const char *filename)
{
//	OS_ERR       err;
//	CPU_TS	     ts;
//	OS_FLAGS     xResult;
	
	EventBits_t xResult;
	
	FRESULT res = 20;
	
	WavHead_T tWavHead;
	uint32_t uiNumBytesFill = Wav_DMABufferSize; 
	FIL fout;
	UINT NumBytesRead;
	uint8_t ucFileOpenFlag = 0;
	uint16_t *pI2SBuffer0;
	uint16_t *pI2SBuffer1;
	uint16_t *pI2STempBuff;   
	
	pI2SBuffer0 = (uint16_t *)pvPortMalloc(Wav_DMABufferSize);
	pI2SBuffer1 = (uint16_t *)pvPortMalloc(Wav_DMABufferSize);
	pI2STempBuff = (uint16_t *)pvPortMalloc(Wav_DMABufferSize/2 * 3);
	
//	/* 申请所需的动态内存 */
//	pI2SBuffer0 = (uint8_t *)rt_alloc_mem(AppMalloc, Wav_DMABufferSize);
//	pI2SBuffer1 = (uint8_t *)rt_alloc_mem(AppMalloc, Wav_DMABufferSize); 
//	pI2STempBuff = (uint8_t *)rt_alloc_mem(AppMalloc, Wav_DMABufferSize/2*3);
	
//	uint8_t pI2SBuffer0[Wav_DMABufferSize];
//	uint8_t pI2SBuffer1[Wav_DMABufferSize];
//	uint8_t pI2STempBuff[Wav_DMABufferSize/2*3];
	
//	myprintf("pI2SBuffer0 = %x, %x, %x\r\n", (int)pI2SBuffer0, (int)pI2SBuffer1, (int)pI2STempBuff);	
	
	Event_Music_isReady = 0;
	
	while(1)
	{
		xResult = xEventGroupWaitBits(Event_Music,
																	0xffff,//(~MusicTaskReserved_0),
																	pdTRUE,
																	pdFALSE,
																	portMAX_DELAY);
		
//		xResult = OSFlagPend ((OS_FLAG_GRP  *)&FLAG_Music,
//							  (OS_FLAGS      )0xFFFE,
//							  (OS_TICK       )0,
//							  (OS_OPT        )OS_OPT_PEND_FLAG_SET_ANY + OS_OPT_PEND_FLAG_CONSUME,
//							  (CPU_TS       *)&ts,
//							  (OS_ERR       *)&err);

		switch (xResult)
		{
			/* 如果启用emWin多任务的话，此位是被emWin多任务使用 */
			case MusicTaskReserved_0:
				break;
			
			/* 实现快进快退 */
			case MusicTaskAudioAdjust_1:
				Wav_TimeSet(&fout, &tWavHead);
				break;
		
			/* 暂停 */
			case MusicTaskAudioPause_2:
				SAI_Play_Pause();
				break;
		
			/* 继续 */
			case MusicTaskAudioResume_3:
				SAI_Play_Resume();
				break;	
		
			/* 此位暂未使用 */
			case MusicTaskReserved_4:
				break;	
			
			/* 开始播放 */
			case MusicTaskAudioPlay_5:
				/* 打开WAV音频文件并获得相关信息 */
				res = f_open(&fout, (TCHAR*)filename, FA_READ);
				if(res != 0)
					myprintf("[wav] file open return %d\r\n", res);
				
				ucFileOpenFlag = 1;
				LoadWavHead(&fout, &tWavHead);
				DumpWavHead(&tWavHead);
				Wav_TimeShow(&fout, &tWavHead);
				
				SAI_Play_Stop();
		
				/* 往双缓冲中填充数据 */
				uiNumBytesFill = Wav_FillAudio(&fout, pI2SBuffer0, pI2STempBuff, Wav_DMABufferSize, tWavHead.tFmt.usBitsPerSample);
				uiNumBytesFill = Wav_FillAudio(&fout, pI2SBuffer1, pI2STempBuff, Wav_DMABufferSize, tWavHead.tFmt.usBitsPerSample);
		
				/* 配置STM32的SAI音频接口 */	
//				AUDIO_Init(1, I2S_Standard_Phillips, SAI_DataSize_16b, tWavHead.tFmt.uiSamplePerSec, tWavHead.tFmt.usChannels);
				SAI_Tx_Config(SAI_I2S_STANDARD, SAI_PROTOCOL_DATASIZE_16BIT, tWavHead.tFmt.uiSamplePerSec);	
//				myprintf("[wav file]The AudioFreq is %x\r\n", tWavHead.tFmt.uiSamplePerSec);
//				Play_DMA_Init(pI2SBuffer0, pI2SBuffer1, Wav_DMABufferSize/2);
				SAI_Tx_DMA_Init((uint32_t)pI2SBuffer0, (uint32_t)pI2SBuffer1, Wav_DMABufferSize/2);
				SAI_Play_Start();
				
				Event_Music_isReady = 1;
				break;	
				
			/* 退出音频播放 */				
			case MusicTaskAudioReturn_6:
				SAI_Play_Stop();
				if(res == FR_OK)
				{
					uint8_t r = 20;
					r = f_close(&fout);
					if(r != FR_OK)
						myprintf("[wav] file close return %d\r\n", r);
				}		
					
				vPortFree(pI2SBuffer0);
				vPortFree(pI2SBuffer1);
				vPortFree(pI2STempBuff);
				return;
		
			/* 获取歌曲播放信息 */
			case MusicTaskAudioGetTime_7:
				if(ucFileOpenFlag == 1)
				{
					Wav_TimeShow(&fout, &tWavHead);							
				}
				break;
				
			/* 开始播放，歌曲切换下一曲使用 */
			case MusicTaskAudioStart_8:
				/* 打开WAV音频文件并获得相关信息 */
				res = f_open(&fout, (TCHAR*)filename, FA_READ);
				ucFileOpenFlag = 1;
				LoadWavHead(&fout, &tWavHead);
				DumpWavHead(&tWavHead);
				Wav_TimeShow(&fout, &tWavHead);
		
				/* 往双缓冲中填充数据 */
				uiNumBytesFill = Wav_FillAudio(&fout, pI2SBuffer0, pI2STempBuff, Wav_DMABufferSize, tWavHead.tFmt.usBitsPerSample);
				uiNumBytesFill = Wav_FillAudio(&fout, pI2SBuffer1, pI2STempBuff, Wav_DMABufferSize, tWavHead.tFmt.usBitsPerSample);
		
				/* 配置STM32的SAI音频接口 */	
//				AUDIO_Init(1, I2S_Standard_Phillips, SAI_DataSize_16b, tWavHead.tFmt.uiSamplePerSec, tWavHead.tFmt.usChannels);
				SAI_Tx_Config(SAI_I2S_STANDARD, SAI_PROTOCOL_DATASIZE_16BIT, tWavHead.tFmt.uiSamplePerSec);	
//				Play_DMA_Init(pI2SBuffer0, pI2SBuffer1, Wav_DMABufferSize/2);
				SAI_Tx_DMA_Init((uint32_t)pI2SBuffer0, (uint32_t)pI2SBuffer1, Wav_DMABufferSize/2);
				SAI_Play_Start();
				SAI_Play_Stop();
				break;
				
			/* 当前使用的是缓冲0，填充缓冲1 */
			case MusicTaskAudioFillBuffer1_9:
//				DSP_FFT64(&pI2SBuffer0[Wav_DMABufferSize - 256]);
					uiNumBytesFill = Wav_FillAudio(&fout, 
																				pI2SBuffer1, 
																				pI2STempBuff, 
																				Wav_DMABufferSize, 
																				tWavHead.tFmt.usBitsPerSample);
				break;
		
			/* 当前使用的是缓冲1，填充缓冲0 */
			case MusicTaskAudioFillBuffer0_10:
//				DSP_FFT64(&pI2SBuffer1[Wav_DMABufferSize - 256]);
				uiNumBytesFill = Wav_FillAudio(&fout, 
																				pI2SBuffer0, 
																				pI2STempBuff, 
																				Wav_DMABufferSize, 
																				tWavHead.tFmt.usBitsPerSample);
				break;	
			
			/* 后5位暂未使用 */
			default: 
				break;
		}	
		
		/* 这一步主要用于歌曲的自动切换 */
		if(uiNumBytesFill < Wav_DMABufferSize)//播放结束?
		{
			Event_Music_isReady = 0;
			SAI_Play_Stop();
			/* 等待其中一个缓冲完成 */
//			xResult = OSFlagPend ((OS_FLAG_GRP  *)&FLAG_Music,
//									(OS_FLAGS      )MusicTaskWaitBuffer,
//									(OS_TICK       )0,
//									(OS_OPT        )OS_OPT_PEND_FLAG_SET_ANY + OS_OPT_PEND_FLAG_CONSUME,
//									(CPU_TS       *)&ts,
//									(OS_ERR       *)&err);	
			
//			xResult = xEventGroupWaitBits(Event_Music,
//																		MusicTaskWaitBuffer,
//																		pdTRUE,
//																		pdFALSE,
//																		pdMS_TO_TICKS(10000));			
//			
//			/* 缓冲清零，防止播放快结束的时候重复播放存储的音频数据 */
//			if(xResult & MusicTaskAudioFillBuffer1_9)
//			{
//				memset(pI2SBuffer1, 0, Wav_DMABufferSize);
//			}
//			else
//			{
//				memset(pI2SBuffer0, 0, Wav_DMABufferSize);
//			}
			
			/* 等待另一个缓冲完成 */
//			xResult = OSFlagPend ((OS_FLAG_GRP  *)&FLAG_Music,
//								  (OS_FLAGS      )MusicTaskWaitBuffer,
//								  (OS_TICK       )0,
//								  (OS_OPT        )OS_OPT_PEND_FLAG_SET_ANY + OS_OPT_PEND_FLAG_CONSUME,
//								  (CPU_TS       *)&ts,
//								  (OS_ERR       *)&err);
//			xResult = xEventGroupWaitBits(Event_Music,
//																		MusicTaskWaitBuffer,
//																		pdTRUE,
//																		pdFALSE,
//																		pdMS_TO_TICKS(10000));					
//			
//			/* 缓冲清零，防止播放快结束的时候重复播放存储的音频数据 */
//			if(xResult & MusicTaskAudioFillBuffer1_9)
//			{
//				memset(pI2SBuffer1, 0, Wav_DMABufferSize);
//			}
//			else
//			{
//				memset(pI2SBuffer0, 0, Wav_DMABufferSize);
//			}					
			
			/* 等待一次播放时间获取，保证音乐播放的进度条完整显示完毕 */
//			OSFlagPend ((OS_FLAG_GRP  *)&FLAG_Music,
//						(OS_FLAGS      )MusicTaskAudioGetTime_7,
//						(OS_TICK       )0,
//						(OS_OPT        )OS_OPT_PEND_FLAG_SET_ANY + OS_OPT_PEND_FLAG_CONSUME,
//						(CPU_TS       *)&ts,
//						(OS_ERR       *)&err);	
//			xResult = xEventGroupWaitBits(Event_Music,
//																		MusicTaskAudioGetTime_7,
//																		pdTRUE,
//																		pdFALSE,
//																		pdMS_TO_TICKS(10000));				
						
			Wav_TimeShow(&fout, &tWavHead);	
			
			vTaskDelay(1500);
				
			/* 关闭SAI音频接口和MP3文件 */
			
			if(res == FR_OK)
			{
				f_close (&fout); 
			}

			/* 释放相关动态内存 */
			if(pI2SBuffer0 != NULL)
				vPortFree(pI2SBuffer0);
			if(pI2SBuffer1 != NULL)
				vPortFree(pI2SBuffer1);
			if(pI2STempBuff != NULL)
				vPortFree(pI2STempBuff);
			
			/* 给emWin的音乐播放器发消息，切换到下一首歌曲播放 */
//			WM_SendMessageNoPara(hWinMusic, MSG_NextMusic);
			lv_event_send(next_btn, LV_EVENT_CLICKED, NULL);
			
			return;			
		} 	
	}
}

/***************************** 安富莱电子 www.armfly.com (END OF FILE) *********************************/
