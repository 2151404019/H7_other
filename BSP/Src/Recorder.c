#include "stm32h7xx_hal.h"

#include "ff.h"

#include "lpuart.h"
#include "WM8978.h"
#include "SAI.h"

#include <inttypes.h>
#include "stdio.h"
#include "stdalign.h"

#define RECORDERDIR		"0:/recorder"
#define	FMT_COUNT			6

#define RECBUFFER_SIZE  1024*8

#if 0
#define mydelay(ms)		HAL_Delay(ms)

/* 录音机状态 */
enum
{
	STA_ERR = 0,			/*  error  */
	STA_IDLE,					/* 待机状态 */
	STA_RECORDING,		/* 录音状态 */
	STA_PLAYING,			/* 放音状态 */
};

typedef struct
{
	uint8_t ucInput;			/* 输入源：0:MIC, 1:线输入 */
	uint8_t ucFmtIdx;			/* 音频格式：标准、位长、采样频率 */
	uint8_t ucVolume;			/* 当前放音音量 */
	uint8_t ucGain;			  /* 当前增益 */	
	uint8_t ucStatus;			/* 录音机状态，0表示待机，1表示录音中，2表示播放中 */	
}REC_TYPE;	

/* WAV文件头格式 */
typedef __packed struct
{ 
	uint32_t	riff;							/* = "RIFF"	0x46464952*/
	uint32_t	size_8;						/* 从下个地址开始到文件尾的总字节数	*/
	uint32_t	wave;							/* = "WAVE" 0x45564157*/
	
	uint32_t	fmt;							/* = "fmt " 0x20746d66*/
	uint32_t	fmtSize;					/* 下一个结构体的大小(一般为16) */
	uint16_t	wFormatTag;				/* 编码方式,一般为1	*/
	uint16_t	wChannels;				/* 通道数，单声道为1，立体声为2 */
	uint32_t	dwSamplesPerSec;	/* 采样率 */
	uint32_t	dwAvgBytesPerSec;	/* 每秒字节数(= 采样率 × 每个采样点字节数) */
	uint16_t	wBlockAlign;			/* 每个采样点字节数(=量化比特数/8*通道数) */
	uint16_t	wBitsPerSample;		/* 量化比特数(每个采样需要的bit数) */
																			  
	uint32_t	data;							/* = "data" 0x61746164*/
	uint32_t	datasize;					/* 纯数据长度 */
} WavHead;

static REC_TYPE Recorder;          /* 录音设备 */
static uint8_t Isread=0;           /* DMA传输完成标志 */
static uint8_t bufflag=0;          /* 数据缓存区选择标志 */
static WavHead rec_wav;            /* WAV设备  */
static uint32_t wavsize=0;         /* wav音频数据大小 */

FIL wav_file;
FRESULT wav_result;
UINT wav_bw;

//__align(4) uint16_t buffer0[RECBUFFER_SIZE];
//__align(4) uint16_t buffer1[RECBUFFER_SIZE];
uint16_t buffer0[RECBUFFER_SIZE];
uint16_t buffer1[RECBUFFER_SIZE];

static char recfilename[25]={"0:/recorder/rec001.wav"};

uint32_t g_FmtList[FMT_COUNT][3] =
{
	{SAI_I2S_STANDARD, SAI_PROTOCOL_DATASIZE_16BIT, SAI_AUDIO_FREQUENCY_44K},
	{SAI_I2S_STANDARD, SAI_PROTOCOL_DATASIZE_16BIT, SAI_AUDIO_FREQUENCY_44K},
	{SAI_I2S_STANDARD, SAI_PROTOCOL_DATASIZE_16BIT, SAI_AUDIO_FREQUENCY_44K},
	{SAI_I2S_STANDARD, SAI_PROTOCOL_DATASIZE_16BIT, SAI_AUDIO_FREQUENCY_44K},
	{SAI_I2S_STANDARD, SAI_PROTOCOL_DATASIZE_16BIT, SAI_AUDIO_FREQUENCY_44K},
	{SAI_I2S_STANDARD, SAI_PROTOCOL_DATASIZE_16BIT, SAI_AUDIO_FREQUENCY_44K},
};

uint16_t recplaybuf[4]={0X0000,0X0000};//2个16位数据,用于录音时I2S Master发送.循环发送0.

uint8_t i = 0;
uint16_t data[100];
int Buffer[100];
void fill(int *p)
{
	int i = 0;
	for(; i < 100; i++)
	{
		Buffer[i] = i;
	}
}

static void DispStatus()
{
	char buf[100];
	
	sprintf(buf, "Philips, 16Bit, %d.%dkHz  \r\n",
					g_FmtList[Recorder.ucFmtIdx][2]/ 1000,
					(g_FmtList[Recorder.ucFmtIdx][2]%1000)/ 100
					);
	lpuart_SendString(buf);
	
	if(Recorder.ucStatus == STA_IDLE)
	{
		lpuart_SendString("Free\r\n");
	}
	else if(Recorder.ucStatus == STA_RECORDING)
	{
		lpuart_SendString("Recording\r\n");
	}
	else if(Recorder.ucStatus == STA_PLAYING)
	{
		lpuart_SendString("Playing\r\n");
	}
	
	sprintf(buf, "Gain is %d  \r\n", Recorder.ucGain);
	lpuart_SendString(buf);
	
	sprintf(buf, "Volume is %d   \r\n", Recorder.ucVolume);
	lpuart_SendString(buf);
}

void StartPlay(const char *filename)
{
	lpuart_SendString((char*)filename);
	lpuart_SendString("\r\n");
	
	wav_result = f_open(&wav_file, "0:test.wav", FA_OPEN_EXISTING | FA_READ);
	if(wav_result != FR_OK)
	{
		lpuart_SendString("open fail\r\n");
		wav_result = f_close(&wav_file);
		Recorder.ucStatus = STA_ERR;
		
		return;
	}
	else if(wav_result == FR_OK)
	{
		lpuart_SendString("open Success\r\n");
	}
	
	wav_result = f_read(&wav_file, &rec_wav, sizeof(rec_wav), &wav_bw);
	
	wav_result = f_read(&wav_file,(uint16_t *)buffer0,RECBUFFER_SIZE,&wav_bw);
	wav_result = f_read(&wav_file,(uint16_t *)buffer1,RECBUFFER_SIZE,&wav_bw);
	
	mydelay(10);
	
	SAI_Play_Stop();
	WM8978_Reset();
	WM8978_CtrlGPIO1(1);
	Recorder.ucStatus = STA_PLAYING;
	
	WM8978_CfgAudioPath(DAC_ON, SPK_ON);
	WM8978_SetOUT1Volume(Recorder.ucVolume);
	WM8978_CfgAudioIF(SAI_I2S_STANDARD, 16);
	
	SAI_Tx_Config(g_FmtList[Recorder.ucFmtIdx][0], g_FmtList[Recorder.ucFmtIdx][1], g_FmtList[Recorder.ucFmtIdx][2]);
	
	SAI_Tx_DMA_Init((uint32_t)buffer0, (uint32_t)buffer1, RECBUFFER_SIZE);
	SAI_Play_Start();
}

void StartRecord(const char *filename)
{
	wav_result = f_close (&wav_file);  
	wav_result = f_open(&wav_file,filename,FA_CREATE_ALWAYS|FA_WRITE);
	if(wav_result != FR_OK)
	{
		lpuart_SendString("open warefile fail\r\n");
		wav_result = f_close (&wav_file);
		Recorder.ucStatus = STA_ERR;
		return;
	}
	
	// 写入WAV文件头，这里必须写入写入后文件指针自动偏移到sizeof(rec_wav)位置，
	// 接下来写入音频数据才符合格式要求。
	wav_result=f_write(&wav_file,(const void *)&rec_wav,sizeof(rec_wav),&wav_bw);
	
	mydelay(10);		/* 延迟一段时间，等待I2S中断结束 */
	SAI_Rec_Stop();			/* 停止I2S录音和放音 */
  SAI_Play_Stop();
	WM8978_Reset();		/* 复位WM8978到复位状态 */
	WM8978_CtrlGPIO1(0);
	Recorder.ucStatus = STA_RECORDING;		/* 录音状态 */
		
	/* 调节放音音量，左右相同音量 */
	WM8978_SetOUT1Volume(Recorder.ucVolume);

	if(Recorder.ucInput == 1)   /* 线输入 */
	{
		/* 配置WM8978芯片，输入为线输入，输出为耳机 */
		WM8978_CfgAudioPath(LINE_ON | ADC_ON, EAR_LEFT_ON | EAR_RIGHT_ON);
		WM8978_SetLineGain(Recorder.ucGain);
	}
	else   /* MIC输入 */
	{
		/* 配置WM8978芯片，输入为Mic，输出为耳机 */
		WM8978_CfgAudioPath(MIC_LEFT_ON | MIC_RIGHT_ON | ADC_ON, EAR_LEFT_ON | EAR_RIGHT_ON);	
		WM8978_SetMicGain(Recorder.ucGain);	
	}
		
	/* 配置WM8978音频接口为飞利浦标准I2S接口，16bit */
	WM8978_CfgAudioIF(SAI_I2S_STANDARD, 16);

  SAI_Tx_DMA_Init((uint32_t)&recplaybuf[0],(uint32_t)&recplaybuf[1],1);
  __HAL_DMA_DISABLE_IT(&h_txdma,DMA_IT_TC);
  SAI_Rx_DMA_Init((uint32_t)buffer0,(uint32_t)buffer1,RECBUFFER_SIZE);

  SAI_Rec_Start();
  SAI_Play_Start();
}

void RecorderDemo(void)
{
	uint8_t i;
	uint8_t ucRefresh;	/* 通过串口打印相关信息标志 */
	DIR dir;

	Recorder.ucStatus=STA_IDLE;    /* 开始设置为空闲状态  */
	Recorder.ucInput=0;            /* 缺省MIC输入  */
	Recorder.ucFmtIdx=3;           /* 缺省飞利浦I2S标准，16bit数据长度，44K采样率  */
	Recorder.ucVolume=10;          /* 缺省耳机音量  */
	if(Recorder.ucInput==0) //MIC 
	{
		Recorder.ucGain=50;          /* 缺省MIC增益  */
		rec_wav.wChannels=2;         /* 缺省MIC单通道 */
	}
	else                    //LINE
	{
		Recorder.ucGain=6;           /* 缺省线路输入增益 */
		rec_wav.wChannels=2;         /* 缺省线路输入双声道 */
	}
	
	rec_wav.riff=0x46464952;       /* “RIFF”; RIFF 标志 */
	rec_wav.size_8=0;              /* 文件长度，未确定 */
	rec_wav.wave=0x45564157;       /* “WAVE”; WAVE 标志 */ 
	
	rec_wav.fmt=0x20746d66;        /* “fmt ”; fmt 标志，最后一位为空 */
	rec_wav.fmtSize=16;            /* sizeof(PCMWAVEFORMAT) */ 
	rec_wav.wFormatTag=1;          /* 1 表示为PCM 形式的声音数据 */ 
	/* 每样本的数据位数，表示每个声道中各个样本的数据位数。 */
	rec_wav.wBitsPerSample=16;
	/* 采样频率（每秒样本数） */
	rec_wav.dwSamplesPerSec=g_FmtList[Recorder.ucFmtIdx][2];
	/* 每秒数据量；其值为通道数×每秒数据位数×每样本的数据位数／ 8。 */
	rec_wav.dwAvgBytesPerSec=rec_wav.wChannels*rec_wav.dwSamplesPerSec*rec_wav.wBitsPerSample/8;  
	/* 数据块的调整数（按字节算的），其值为通道数×每样本的数据位值／8。 */
	rec_wav.wBlockAlign=rec_wav.wChannels*rec_wav.wBitsPerSample/8; 
	
	rec_wav.data=0x61746164;       /* “data”; 数据标记符 */
	rec_wav.datasize=0;            /* 语音数据大小 目前未确定*/

	/*  如果路径不存在，创建文件夹  */
	wav_result = f_opendir(&dir,RECORDERDIR);
	while(wav_result != FR_OK)
	{
		f_mkdir(RECORDERDIR);
		wav_result = f_opendir(&dir,RECORDERDIR);
	}	

  //SAI_Play_Stop();
  SAI_Tx_Config(g_FmtList[Recorder.ucFmtIdx][0],g_FmtList[Recorder.ucFmtIdx][1],g_FmtList[Recorder.ucFmtIdx][2]);
//	SAI_Rx_Config(g_FmtList[Recorder.ucFmtIdx][0],g_FmtList[Recorder.ucFmtIdx][1],g_FmtList[Recorder.ucFmtIdx][2]);
  //SAI_DMA_TX_Callback=MusicPlayer_SAI_DMA_TX_Callback;
  ucRefresh = 1;
	bufflag=0;
	Isread=0;
  
	/* 进入主程序循环体 */
	while (Recorder.ucStatus)
	{
		/* 如果使能串口打印标志则打印相关信息 */
		if (ucRefresh == 1)
		{						
			DispStatus();		/* 显示当前状态，频率，音量等 */
			ucRefresh = 0;
		}
		if(Recorder.ucStatus == STA_IDLE)
		{			
			
			StartPlay(recfilename);
			ucRefresh = 1;

		}
		
		/* DMA传输完成 */
		if(Isread==1)
		{
			Isread=0;
			switch (Recorder.ucStatus)
			{
				case STA_IDLE:
					break;
				case STA_RECORDING:  // 录音功能，写入数据到文件  
              
						if(bufflag==0){
              SCB_InvalidateDCache_by_Addr((uint32_t*)buffer0, RECBUFFER_SIZE*2);
              wav_result=f_write(&wav_file,buffer0,RECBUFFER_SIZE*2,(UINT*)&wav_bw);//写入文件
            }              
						else{  
              SCB_InvalidateDCache_by_Addr((uint32_t*)buffer1, RECBUFFER_SIZE*2);
              wav_result=f_write(&wav_file,buffer1,RECBUFFER_SIZE*2,(UINT*)&wav_bw);//写入文件.         
            }
						wavsize+=RECBUFFER_SIZE*2;	
					break;
				case STA_PLAYING:   // 回放功能，读取数据到播放缓冲区
						
						if(bufflag==0){
							wav_result = f_read(&wav_file,buffer0,RECBUFFER_SIZE*2,&wav_bw);
            }
						else
            {
							wav_result = f_read(&wav_file,buffer1,RECBUFFER_SIZE*2,&wav_bw);

            }
						/* 播放完成或读取出错停止工作 */
						if((wav_result!=FR_OK) && (wav_file.fptr != wav_file.fsize))
						{
							lpuart_SendString("play fail\r\n");
							SAI_Play_Stop();
							wav_file.fptr=0;
							f_close(&wav_file);
							Recorder.ucStatus = STA_ERR;		/* 待机状态 */
//							SAI_Play_Start();		/* 停止I2S录音和放音 */
//							WM8978_Reset();	/* 复位WM8978到复位状态 */							
						}		
					break;
			}			
		}
		if(wav_file.fptr == wav_file.fsize)
		{
			myprintf("END\r\n");
			Recorder.ucStatus = STA_ERR;
		}
	}
	SAI_Play_Stop();
	Recorder.ucStatus = STA_IDLE;
	f_close(&wav_file);
}

/* DMA发送完成中断回调函数 */
/* 缓冲区内容已经播放完成，需要切换缓冲区，进行新缓冲区内容播放 
   同时读取WAV文件数据填充到已播缓冲区  */
void MusicPlayer_SAI_DMA_TX_Callback(void)
{
	if(Recorder.ucStatus == STA_PLAYING)
	{
		if(DMA1_Stream2->CR&(1<<19)) //当前使用Memory1数据
		{
			bufflag=0;                       //可以将数据读取到缓冲区0
		}
		else                               //当前使用Memory0数据
		{
			bufflag=1;                       //可以将数据读取到缓冲区1
		}
		Isread=1;                          // DMA传输完成标志
	}
}
void MusicPlayer_SAI_DMA_RX_Callback(void)
{
	if(Recorder.ucStatus == STA_RECORDING)
	{
		if(DMA1_Stream3->CR&(1<<19)) //当前使用Memory1数据
		{
			bufflag=0;                       //可以将数据读取到缓冲区0
		}
		else                               //当前使用Memory0数据
		{
			bufflag=1;                       //可以将数据读取到缓冲区1
		}
		Isread=1;                          // DMA传输完成标志
	}
}

#endif