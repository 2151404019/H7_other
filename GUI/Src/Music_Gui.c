#include "lvgl.h"
#include <stdio.h>

#include "ff.h"

#include "Audio.h"

#include "gbk2utf8.h"
#include "utf82gbk.h"
#include "lpuart.h"

char *Music_File_Path = "0:/Music";

extern lv_obj_t* Desktop;
static lv_obj_t* Music = NULL;

lv_obj_t * Music_pic;

lv_obj_t* time_bar;
lv_obj_t* time_bar_run_label;
lv_obj_t* time_bar_end_label;

lv_obj_t* On_ff_btn;
lv_obj_t* next_btn;
lv_obj_t* last_btn;

lv_obj_t* Song_name_label;
lv_obj_t* Songer_name_label;
lv_obj_t* Time_label;
lv_obj_t* btn_label;

lv_obj_t* MusicList;

lv_obj_t* Pic_canvas;
static lv_color_t Pic_canvas_buf[(32 * 200) / 8 * 200] __attribute__((section(".ARM.__at_0x30000000")));

lv_timer_t * Music_timer;

uint16_t run_time = 0;

char Song_text[255];					//音乐名
uint32_t Song_time;						//音乐时长
uint16_t Song_cnt = 0;				//选中音乐计数
uint16_t Song_max_num = 0;		//音乐总数

char Music_name_U2G[255];			//音乐名utf8转gbk数组	全部路径名称

BaseType_t MusicGui_res;

static char Btn_Midd_text[25];

uint8_t music_sta = 0;
uint8_t first_into_file = 1;

void Music_main();
void Title(lv_obj_t* obj);

void Music_Pic(lv_obj_t* obj)
{
//		Pic_canvas_buf = (lv_color_t*)lv_mem_alloc((32 * 200) / 8 * 200);
//		Pic_canvas_buf = (lv_color_t*)pvPortMalloc((32 * 200) / 8 * 200);

		Pic_canvas = lv_canvas_create(obj);

    //static lv_color_t Pic_canvas_buf[(32 * 200) / 8 * 200];

    lv_canvas_set_buffer(Pic_canvas, Pic_canvas_buf, 200, 200, LV_IMG_CF_TRUE_COLOR);

    lv_obj_align(Pic_canvas, LV_ALIGN_CENTER, 0, -50);
}

//延时执行，防止事件组未就绪
void Auto_Event()
{
	xEventGroupSetBits(Event_Music, MusicTaskAudioPlay_5);
	
    lv_label_set_text(Songer_name_label, g_tWav.Songer_name);
    lv_obj_set_width(Songer_name_label, 100);
    lv_label_set_long_mode(Songer_name_label, LV_LABEL_LONG_SCROLL_CIRCULAR);
    lv_obj_set_style_text_font(Songer_name_label, &Chinese_Font_12, 0);
    lv_obj_set_style_text_align(Songer_name_label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align_to(Songer_name_label, Song_name_label, LV_ALIGN_BOTTOM_MID, 0, 20);	
}

static void Music_List_cb(lv_event_t* e)
{
	xEventGroupSetBits(Event_Music, MusicTaskAudioReturn_6);
	
	lv_obj_t * dd = lv_event_get_target(e);
	memset(Song_text, 0, 100);
	
	lv_dropdown_get_selected_str(dd, Song_text, sizeof(Song_text));
	
	Song_cnt = lv_dropdown_get_selected(dd);
	
	lv_label_set_text(Song_name_label, Song_text);
	lv_obj_set_width(Song_name_label, 150);
	lv_label_set_long_mode(Song_name_label, LV_LABEL_LONG_SCROLL_CIRCULAR);
	lv_obj_set_style_text_font(Song_name_label, &Chinese_Font_20, 0);
	lv_obj_set_style_text_align(Song_name_label, LV_TEXT_ALIGN_CENTER, 0);
	lv_obj_align(Song_name_label, LV_ALIGN_TOP_MID, 0, 5);
	
	char *Music_name_Midd;										//只是音乐名，后续要拼路径
	Music_name_Midd = pvPortMalloc(255);
	
	str_utf82gbk(Song_text, Music_name_Midd);			//重新转到gbk，读文件信息
	sprintf(Music_name_U2G, "%s/%s", Music_File_Path, Music_name_Midd);		//拼接文件路径
	
	Song_time = 0;
	
		if(strstr(Music_name_U2G,".wav")||strstr(Music_name_U2G,".WAV"))
		{
			GetWavRuntime((uint8_t *)Music_name_U2G, &Song_time);
		}
		if(strstr(Music_name_U2G,".mp3")||strstr(Music_name_U2G,".MP3"))
		{
			GetMP3Runtime((uint8_t *)Music_name_U2G, &Song_time);
		}
		
    //更新进度条消息
    lv_label_set_text_fmt(time_bar_end_label, "%02d:%02d", Song_time / 60, Song_time % 60);
    lv_obj_align_to(time_bar_end_label, time_bar, LV_ALIGN_BOTTOM_RIGHT, 10, 20);
		
		//切歌时先发送推出音乐while，再发送消息队列
		MusicGui_res = xQueueSend(Queue_Music,
															&Music_name_Midd,
															portMAX_DELAY);

    //canvas_test(table[cnt].color);
		vPortFree(Music_name_Midd);
		
    lv_label_set_text(Songer_name_label, g_tWav.Songer_name);
    lv_obj_set_width(Songer_name_label, 100);
    lv_label_set_long_mode(Songer_name_label, LV_LABEL_LONG_SCROLL_CIRCULAR);
    lv_obj_set_style_text_font(Songer_name_label, &Chinese_Font_12, 0);
    lv_obj_set_style_text_align(Songer_name_label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align_to(Songer_name_label, Song_name_label, LV_ALIGN_BOTTOM_MID, 0, 20);
		
		if(music_sta)				//上一次为播放，切换后直接播放
		{
			//xEventGroupSetBits(Event_Music, MusicTaskAudioPlay_5);
			lv_async_call(Auto_Event, Music);
		}		
		else
		{
			first_into_file = 1;
		}	
		
		run_time = 0;
		
		lv_bar_set_range(time_bar, 0, Song_time);
		lv_bar_set_value(time_bar, run_time, LV_ANIM_OFF);	
		
		lv_label_set_text_fmt(time_bar_run_label, "%02d:%02d", run_time / 60, run_time % 60);
    lv_obj_align_to(time_bar_run_label, time_bar, LV_ALIGN_BOTTOM_LEFT, -10, 20);
}

void Get_MusicFile(lv_obj_t * obj)
{
	FRESULT 		Music_res;
	FIL 				Music_flie;
	FILINFO 		Music_info;
	DIR					Music_dir;
	
	char *Music_name_G2U;		//	
	Music_name_G2U = pvPortMalloc(255);
	
	MusicList = lv_dropdown_create(obj);
	lv_dropdown_set_symbol(MusicList, NULL);
	lv_obj_align(MusicList, LV_ALIGN_BOTTOM_MID, 0, 0);
	lv_obj_set_size(MusicList, 320, 40);
	lv_obj_add_event_cb(MusicList, Music_List_cb, LV_EVENT_VALUE_CHANGED, NULL);
	
	lv_dropdown_clear_options(MusicList);
	
	Music_res = f_opendir(&Music_dir, Music_File_Path);
	if( Music_res != FR_OK)
	{
		vPortFree(Music_name_G2U);
		return;
	}

	while(f_readdir(&Music_dir, &Music_info) == FR_OK)
	{
		if(Music_info.fname[0] == 0)
		{
			break;
		}
		
		if(Music_info.fname[0] == '.')
		{
			continue;
		}
		
		if(Music_info.fattrib & AM_ARC)
		{
			memset(Music_name_G2U, 0, 100);
			
			if(strstr(Music_info.fname,".wav")||strstr(Music_info.fname,".WAV"))
			{
				
				str_gbk2utf8(Music_info.fname, Music_name_G2U);
				lv_dropdown_add_option(MusicList, Music_name_G2U, 0);
//				lv_dropdown_add_option(MusicList, Music_info.fname, 0);
			}
			if(strstr(Music_info.fname,".mp3")||strstr(Music_info.fname,".MP3"))
			{
				
				str_gbk2utf8(Music_info.fname, Music_name_G2U);
				lv_dropdown_add_option(MusicList, Music_name_G2U, 0);
//				lv_dropdown_add_option(MusicList, Music_info.fname, 0);
			}
		}
	}
	
	lv_dropdown_get_selected_str(MusicList, Song_text, sizeof(Song_text));		//当前选中音乐
	Song_max_num = lv_dropdown_get_option_cnt(MusicList);											//获取音乐总数
	
	char *Music_name_Midd;										//只是音乐名，后续要拼路径
	Music_name_Midd = pvPortMalloc(255);
	
	str_utf82gbk(Song_text, Music_name_Midd);			//重新转到gbk，读文件信息
	sprintf(Music_name_U2G, "%s/%s", Music_File_Path, Music_name_Midd);		//拼接文件路径
	
	Song_time = 0;
	
	if(strstr(Music_name_U2G,".wav")||strstr(Music_name_U2G,".WAV"))
	{
		GetWavRuntime((uint8_t *)Music_name_U2G, &Song_time);
	}
	if(strstr(Music_name_U2G,".mp3")||strstr(Music_name_U2G,".MP3"))
	{
		GetMP3Runtime((uint8_t *)Music_name_U2G, &Song_time);
	}
	
	MusicGui_res = xQueueSend(Queue_Music,
														&Music_name_Midd,
														portMAX_DELAY);
	
	vPortFree(Music_name_Midd);
	vPortFree(Music_name_G2U);
}

void music_icon_cb(lv_event_t* e)
{
    lv_event_code_t code = lv_event_get_code(e);

    if (code == LV_EVENT_CLICKED)
    {
//      Music_main();
//			Music_Pic(Music);
//			lv_canvas_fill_bg(Pic_canvas, lv_color_hex(0x000000), LV_OPA_50);
//			f_mount(&fs, "0", 0);
//			
//			music_sta = 0;
//			first_into_file = 1;
			
			lv_scr_load(Music);
    }
}

void On_ff_btn_cb(lv_event_t* e)
{
    lv_obj_t* btn;
    lv_obj_t* label;

    if (music_sta == 0)			//暂停2播放
    {
			
        btn = lv_event_get_target(e);
        label = lv_obj_get_child(btn, 0);
				
				memset(Btn_Midd_text, 0, sizeof(Btn_Midd_text));
				str_gbk2utf8("暂停", Btn_Midd_text);
        lv_label_set_text(label, Btn_Midd_text);
			
				if(first_into_file)
				{
					first_into_file = 0;
					xEventGroupSetBits(Event_Music, MusicTaskAudioPlay_5);
					
				}
				else
				{
					xEventGroupSetBits(Event_Music, MusicTaskAudioResume_3);
					
				}

        music_sta = 1;
    }
    else										//播放2暂停
    {
			
        btn = lv_event_get_target(e);
        label = lv_obj_get_child(btn, 0);
			
				memset(Btn_Midd_text, 0, sizeof(Btn_Midd_text));
				str_gbk2utf8("播放", Btn_Midd_text);
        lv_label_set_text(label, Btn_Midd_text);
			
				xEventGroupSetBits(Event_Music, MusicTaskAudioPause_2);

        music_sta = 0;
    }
}

void last_btn_cb(lv_event_t* e)			//上
{
    if (Song_cnt == 0)
    {
        Song_cnt = Song_max_num - 1;
    }
    else
    {
        Song_cnt--;
    }
		
		//关闭打开的文件，负责获取时长失败
		xEventGroupSetBits(Event_Music, MusicTaskAudioReturn_6);

    //更新标题头
		lv_dropdown_set_selected(MusicList, Song_cnt);
		lv_dropdown_get_selected_str(MusicList, Song_text, sizeof(Song_text));
//    lv_label_set_text(Song_name_label, table[Song_cnt].Song_name);
		lv_label_set_text(Song_name_label, Song_text);
    lv_obj_set_width(Song_name_label, 150);
    lv_label_set_long_mode(Song_name_label, LV_LABEL_LONG_SCROLL_CIRCULAR);
    lv_obj_set_style_text_font(Song_name_label, &Chinese_Font_20, 0);
    lv_obj_set_style_text_align(Song_name_label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(Song_name_label, LV_ALIGN_TOP_MID, 0, 5);
		
		char *Music_name_Midd;										//只是音乐名，后续要拼路径
		Music_name_Midd = pvPortMalloc(255);
		
		str_utf82gbk(Song_text, Music_name_Midd);			//重新转到gbk，读文件信息
		sprintf(Music_name_U2G, "%s/%s", Music_File_Path, Music_name_Midd);		//拼接文件路径
		
		Song_time = 0;
		
		if(strstr(Music_name_U2G,".wav")||strstr(Music_name_U2G,".WAV"))
		{
			GetWavRuntime((uint8_t *)Music_name_U2G, &Song_time);
		}
		if(strstr(Music_name_U2G,".mp3")||strstr(Music_name_U2G,".MP3"))
		{
			GetMP3Runtime((uint8_t *)Music_name_U2G, &Song_time);
		}
		
    //更新进度条消息
    lv_label_set_text_fmt(time_bar_end_label, "%02d:%02d", Song_time / 60, Song_time % 60);
    lv_obj_align_to(time_bar_end_label, time_bar, LV_ALIGN_BOTTOM_RIGHT, 10, 20);
		
		//切歌时先发送推出音乐while，再发送消息队列
		MusicGui_res = xQueueSend(Queue_Music,
															&Music_name_Midd,
															portMAX_DELAY);

    //canvas_test(table[cnt].color);
		vPortFree(Music_name_Midd);
		
    lv_label_set_text(Songer_name_label, g_tWav.Songer_name);
    lv_obj_set_width(Songer_name_label, 100);
    lv_label_set_long_mode(Songer_name_label, LV_LABEL_LONG_SCROLL_CIRCULAR);
    lv_obj_set_style_text_font(Songer_name_label, &Chinese_Font_12, 0);
    lv_obj_set_style_text_align(Songer_name_label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align_to(Songer_name_label, Song_name_label, LV_ALIGN_BOTTOM_MID, 0, 20);
		
		if(music_sta)				//上一次为播放，切换后直接播放
		{
			//xEventGroupSetBits(Event_Music, MusicTaskAudioPlay_5);
			lv_async_call(Auto_Event, Music);
		}
		else
		{
			first_into_file = 1;
		}
		
		run_time = 0;
		
		lv_bar_set_range(time_bar, 0, Song_time);
		lv_bar_set_value(time_bar, run_time, LV_ANIM_OFF);
		
		lv_label_set_text_fmt(time_bar_run_label, "%02d:%02d", run_time / 60, run_time % 60);
    lv_obj_align_to(time_bar_run_label, time_bar, LV_ALIGN_BOTTOM_LEFT, -10, 20);
		
}

void next_btn_cb(lv_event_t* e)
{
    if (Song_cnt == Song_max_num - 1)
    {
        Song_cnt = 0;
    }
    else
    {
        Song_cnt++;
    }
		
		xEventGroupSetBits(Event_Music, MusicTaskAudioReturn_6);
		
    //更新标题头
		lv_dropdown_set_selected(MusicList, Song_cnt);
		lv_dropdown_get_selected_str(MusicList, Song_text, sizeof(Song_text));
//    lv_label_set_text(Song_name_label, table[Song_cnt].Song_name);
		lv_label_set_text(Song_name_label, Song_text);
    lv_obj_set_width(Song_name_label, 150);
    lv_label_set_long_mode(Song_name_label, LV_LABEL_LONG_SCROLL_CIRCULAR);
    lv_obj_set_style_text_font(Song_name_label, &Chinese_Font_20, 0);
    lv_obj_set_style_text_align(Song_name_label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(Song_name_label, LV_ALIGN_TOP_MID, 0, 5);
		
		char *Music_name_Midd;										//只是音乐名，后续要拼路径
		Music_name_Midd = pvPortMalloc(255);
		
		str_utf82gbk(Song_text, Music_name_Midd);			//重新转到gbk，读文件信息
		sprintf(Music_name_U2G, "%s/%s", Music_File_Path, Music_name_Midd);		//拼接文件路径
		
		Song_time = 0;
		
		if(strstr(Music_name_U2G,".wav")||strstr(Music_name_U2G,".WAV"))
		{
			GetWavRuntime((uint8_t *)Music_name_U2G, &Song_time);
		}
		if(strstr(Music_name_U2G,".mp3")||strstr(Music_name_U2G,".MP3"))
		{
			GetMP3Runtime((uint8_t *)Music_name_U2G, &Song_time);
		}

    //更新进度条消息
    lv_label_set_text_fmt(time_bar_end_label, "%02d:%02d", Song_time / 60, Song_time % 60);
    lv_obj_align_to(time_bar_end_label, time_bar, LV_ALIGN_BOTTOM_RIGHT, 10, 20);
		
		//切歌时先发送推出音乐while，再发送消息队列
		MusicGui_res = xQueueSend(Queue_Music,
															&Music_name_Midd,
															portMAX_DELAY);		

    //canvas_test(table[cnt].color);		
		vPortFree(Music_name_Midd);
		
    lv_label_set_text(Songer_name_label, g_tWav.Songer_name);
    lv_obj_set_width(Songer_name_label, 100);
    lv_label_set_long_mode(Songer_name_label, LV_LABEL_LONG_SCROLL_CIRCULAR);
    lv_obj_set_style_text_font(Songer_name_label, &Chinese_Font_12, 0);
    lv_obj_set_style_text_align(Songer_name_label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align_to(Songer_name_label, Song_name_label, LV_ALIGN_BOTTOM_MID, 0, 20);
		
		if(music_sta)				//上一次为播放，切换后直接播放
		{
			//xEventGroupSetBits(Event_Music, MusicTaskAudioPlay_5);
			lv_async_call(Auto_Event, Music);
		}
		else
		{
			first_into_file = 1;
		}
		
		run_time = 0;
		
		lv_bar_set_range(time_bar, 0, Song_time);
		lv_bar_set_value(time_bar, run_time, LV_ANIM_OFF);
		
		lv_label_set_text_fmt(time_bar_run_label, "%02d:%02d", run_time / 60, run_time % 60);
    lv_obj_align_to(time_bar_run_label, time_bar, LV_ALIGN_BOTTOM_LEFT, -10, 20);
}

void return_btn_cb(lv_event_t* e)
{
    lv_event_code_t code = lv_event_get_code(e);

    if (code == LV_EVENT_CLICKED)
    {  
//				lv_obj_clean(Music);					//Screen 的所有子项
//				if(Event_Music_isReady)
//					xEventGroupSetBits(Event_Music, MusicTaskAudioReturn_6);
//				
//				f_mount(NULL, DiskPath, 0);
        lv_scr_load(Desktop);
//				lv_obj_del(Music);						//加载完后再删除Screen
			
    }
}

static void return_btn(lv_obj_t* obj)
{
    lv_obj_t* btn;
    lv_obj_t* label;

    btn = lv_btn_create(obj);
    lv_obj_align(btn, LV_ALIGN_TOP_LEFT, 5, 5);
    lv_obj_add_event_cb(btn, return_btn_cb, LV_EVENT_CLICKED, NULL);
    //lv_obj_set_pos(On_ff_btn, 80, 20);
    label = lv_label_create(btn);
		memset(Btn_Midd_text, 0, sizeof(Btn_Midd_text));
		str_gbk2utf8("返回", Btn_Midd_text);
		lv_label_set_text(label, Btn_Midd_text);
    lv_obj_set_style_text_color(label, lv_color_hex(0x00000000), LV_STATE_DEFAULT);
    lv_obj_center(label);
}

void Music_bar(lv_obj_t* obj)
{
    time_bar = lv_bar_create(obj);
    lv_obj_align_to(time_bar, On_ff_btn, LV_ALIGN_CENTER, 0, -50);

    time_bar_run_label = lv_label_create(obj);
    lv_label_set_text_fmt(time_bar_run_label, "%02d:%02d", run_time / 60, run_time % 60);
    lv_obj_align_to(time_bar_run_label, time_bar, LV_ALIGN_BOTTOM_LEFT, -10, 20);

    time_bar_end_label = lv_label_create(obj);
    lv_label_set_text_fmt(time_bar_end_label, "%02d:%02d", Song_time / 60, Song_time % 60);
    lv_obj_align_to(time_bar_end_label, time_bar, LV_ALIGN_BOTTOM_RIGHT, 10, 20);
	
		lv_bar_set_range(time_bar, 0, Song_time);
		lv_bar_set_value(time_bar, run_time, LV_ANIM_OFF);
}

void Contrl(lv_obj_t* obj)
{
    last_btn = lv_btn_create(obj);
    lv_obj_add_event_cb(last_btn, last_btn_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_align(last_btn, LV_ALIGN_LEFT_MID, 20, 160);
    btn_label = lv_label_create(last_btn);
		memset(Btn_Midd_text, 0, sizeof(Btn_Midd_text));
		str_gbk2utf8("上一首", Btn_Midd_text);
		lv_label_set_text(btn_label, Btn_Midd_text);
    lv_obj_set_style_text_color(btn_label, lv_color_hex(0x00000000), LV_STATE_DEFAULT);
    lv_obj_center(btn_label);

    On_ff_btn = lv_btn_create(obj);
    lv_obj_add_event_cb(On_ff_btn, On_ff_btn_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_align(On_ff_btn, LV_ALIGN_CENTER, 0, 160);
    btn_label = lv_label_create(On_ff_btn);
		memset(Btn_Midd_text, 0, sizeof(Btn_Midd_text));
		str_gbk2utf8("播放", Btn_Midd_text);
		lv_label_set_text(btn_label, Btn_Midd_text);
    lv_obj_set_style_text_color(btn_label, lv_color_hex(0x00000000), LV_STATE_DEFAULT);
    lv_obj_center(btn_label);

    next_btn = lv_btn_create(obj);
    lv_obj_add_event_cb(next_btn, next_btn_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_align(next_btn, LV_ALIGN_RIGHT_MID, -20, 160);
    btn_label = lv_label_create(next_btn);
		memset(Btn_Midd_text, 0, sizeof(Btn_Midd_text));
		str_gbk2utf8("下一首", Btn_Midd_text);
		lv_label_set_text(btn_label, Btn_Midd_text);
    lv_obj_set_style_text_color(btn_label, lv_color_hex(0x00000000), LV_STATE_DEFAULT);
    lv_obj_center(btn_label);
}

void Title(lv_obj_t* obj)
{
    Song_name_label = lv_label_create(obj);
    Songer_name_label = lv_label_create(obj);
    //Time_label = lv_label_create(obj);

    lv_label_set_text(Song_name_label, Song_text);
    lv_obj_set_width(Song_name_label, 150);
    lv_label_set_long_mode(Song_name_label, LV_LABEL_LONG_SCROLL_CIRCULAR);
    lv_obj_set_style_text_font(Song_name_label, &Chinese_Font_20, 0);
    lv_obj_set_style_text_align(Song_name_label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(Song_name_label, LV_ALIGN_TOP_MID, 0, 5);

//    lv_label_set_text(Songer_name_label, table[Song_cnt].Songer_name);
		lv_label_set_text(Songer_name_label, g_tWav.Songer_name);
    lv_obj_set_width(Songer_name_label, 100);
    lv_label_set_long_mode(Songer_name_label, LV_LABEL_LONG_SCROLL_CIRCULAR);
    lv_obj_set_style_text_font(Songer_name_label, &Chinese_Font_12, 0);
    lv_obj_set_style_text_align(Songer_name_label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align_to(Songer_name_label, Song_name_label, LV_ALIGN_BOTTOM_MID, 0, 20);
	
}

//音乐播放进度
void Music_Run_time_cb()
{
	if(Event_Music_isReady && music_sta == 1)
	{
		xEventGroupSetBits(Event_Music, MusicTaskAudioGetTime_7);
		
		run_time = g_tWav.uiCurTime;
		
		lv_label_set_text_fmt(time_bar_run_label, "%02d:%02d", run_time / 60, run_time % 60);
    lv_obj_align_to(time_bar_run_label, time_bar, LV_ALIGN_BOTTOM_LEFT, -10, 20);
		
		lv_bar_set_value(time_bar, run_time, LV_ANIM_OFF);
	}
	else
	{
		
	}
}

void Gui_Timer()
{
	Music_timer = lv_timer_create(Music_Run_time_cb, 1000, NULL);
}

extern const lv_img_dsc_t MT;
//uint8_t Music_sta = 1;
void Music_main()
{
//    if (Music_sta)
//    {
        Music = lv_obj_create(NULL);

	Music_pic = lv_img_create(Music);
	lv_img_set_src(Music_pic, &MT);
	lv_obj_set_pos(Music_pic, 0, 0);
	
				Get_MusicFile(Music);

        Contrl(Music);
        Music_bar(Music);
        return_btn(Music);
        Title(Music);
	
				Gui_Timer();
	
				Music_Pic(Music);
	
//	f_mount(NULL, DiskPath, 0);

//        Music_sta = 0;
//    }

//    lv_scr_load(Music);
}
