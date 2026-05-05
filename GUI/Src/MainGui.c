#include "stm32h7xx.h"

#include "FreeRTOS.h"
#include "task.h"
#include "event_groups.h"

#include "lvgl.h"
#include "lv_port_disp.h"
#include "lv_port_indev.h"
#include "lv_port_fs.h"

#include "MainGui.h"
#include "i8080.h"
#include "TIM.h"
#include "Audio.h"

#include "lpuart.h"

#include "Desktop_Gui.h"
#include "Music_Gui.h"
#include "USB_slave.h"

#if 0
lv_obj_t * gif;
uint8_t state;

uint8_t Music_state;

static void Gif_Btn_cb(lv_event_t * e)
{
	lv_obj_t * btn;
	lv_obj_t * label;
	
	if(state)
	{
		lv_obj_del(gif);
		
		btn = lv_event_get_target(e);
		label = lv_obj_get_child(btn, 0);
		lv_label_set_text(label, "创建");
		
		state = 0;
	}
	else
	{
		gif = lv_gif_create(lv_scr_act());
		lv_gif_set_src(gif, "S:PIC/test.gif");
		lv_obj_center(gif);	
		
		btn = lv_event_get_target(e);
		label = lv_obj_get_child(btn, 0);
		lv_label_set_text(label, "删除");
		
		state = 1;
	}  
}

uint8_t cnt = 0;

static void event_test(lv_event_t * e)
{
//	if((1 << cnt) > 32768)
//	{
//		cnt = 0;
//	}
//	xEventGroupSetBits(Event_Music, (1 << cnt));
//	
//	btn = lv_event_get_target(e);
//	label = lv_obj_get_child(btn, 0);
//	lv_label_set_text_fmt(label, "%d", (1 << cnt));
//	
//	cnt++;
	xEventGroupSetBits(Event_Music, 1);
	
}

static void Music_Contrl_cb(lv_event_t * e)
{
	lv_obj_t * btn;
	lv_obj_t * label;
	
	if(Music_state == 0)
	{
		xEventGroupSetBits(Event_Music, MusicTaskAudioPlay_5);
		
		btn = lv_event_get_target(e);
		label = lv_obj_get_child(btn, 0);
		lv_label_set_text(label, "暂停");
		
		Music_state = 1;
	}
	else
	{
		xEventGroupSetBits(Event_Music, MusicTaskAudioPause_2);
		
		btn = lv_event_get_target(e);
		label = lv_obj_get_child(btn, 0);
		lv_label_set_text(label, "播放");	
		Music_state = 0;		
	}	
}

static lv_obj_t * slider_label;
	
static void Music_Volume_Adjust_cb(lv_event_t * e)
{
	lv_obj_t * slider = lv_event_get_target(e);
	
//	char buf[8];
//	
//	lv_snprintf(buf, sizeof(buf), "%d", (int)lv_slider_get_value(slider));

	g_tWav.ucVolume = lv_slider_get_value(slider);
	
	lv_label_set_text_fmt(slider_label, "%d", (int)g_tWav.ucVolume);
	lv_obj_align_to(slider_label, slider, LV_ALIGN_BOTTOM_MID, 0, 20);
}

void Music_Volume_Adjust(void)
{
	lv_obj_t * slider = lv_slider_create(lv_scr_act());
	lv_obj_set_pos(slider, 30, 80);
	lv_slider_set_range(slider, 0, 63);
	lv_obj_add_event_cb(slider, Music_Volume_Adjust_cb, LV_EVENT_VALUE_CHANGED, NULL);
	
	lv_slider_set_value(slider, g_tWav.ucVolume, LV_ANIM_ON);
	
	slider_label = lv_label_create(lv_scr_act());
	lv_label_set_text_fmt(slider_label, "%d", (int)lv_slider_get_value(slider));
	
	lv_obj_align_to(slider_label, slider, LV_ALIGN_BOTTOM_MID, 0, 20);
}

void lv_example_button_1(void)
{
    lv_obj_t * label;

    lv_obj_t * btn1 = lv_btn_create(lv_scr_act());
    lv_obj_add_event_cb(btn1, Gif_Btn_cb, LV_EVENT_CLICKED, NULL);
		lv_obj_set_pos(btn1, 20, 20);
//    lv_obj_align(btn1, LV_ALIGN_CENTER, 0, -40);
//    lv_obj_remove_flag(btn1, LV_OBJ_FLAG_PRESS_LOCK);

    label = lv_label_create(btn1);
    lv_label_set_text(label, "创建");
		lv_obj_set_style_text_color(label, lv_color_hex(0x00000000), LV_STATE_DEFAULT);
    lv_obj_center(label);

//    lv_obj_t * btn2 = lv_btn_create(lv_scr_act());
//    lv_obj_add_event_cb(btn2, event_handler, LV_EVENT_ALL, NULL);
//    lv_obj_align(btn2, LV_ALIGN_CENTER, 0, 40);
//    lv_obj_add_flag(btn2, LV_OBJ_FLAG_CHECKABLE);
//    lv_obj_set_height(btn2, LV_SIZE_CONTENT);

//    label = lv_label_create(btn2);
//    lv_label_set_text(label, "Toggle");
//    lv_obj_center(label);

		lv_obj_t * btn2 = lv_btn_create(lv_scr_act());
    lv_obj_add_event_cb(btn2, event_test, LV_EVENT_CLICKED, NULL);
		lv_obj_set_pos(btn2, 100, 20);

		label = lv_label_create(btn2);
    lv_label_set_text(label, "打印");
		lv_obj_set_style_text_color(label, lv_color_hex(0x00000000), LV_STATE_DEFAULT);
    lv_obj_center(label);
		
		lv_obj_t * btn3 = lv_btn_create(lv_scr_act());
    lv_obj_add_event_cb(btn3, Music_Contrl_cb, LV_EVENT_CLICKED, NULL);
		lv_obj_set_pos(btn3, 180, 20);

		label = lv_label_create(btn3);
    lv_label_set_text(label, "播放");
		lv_obj_set_style_text_color(label, lv_color_hex(0x00000000), LV_STATE_DEFAULT);
		
    lv_obj_center(label);
		
//		lv_obj_t * label1;
//		
//		label1 = lv_label_create(lv_scr_act());
//		lv_obj_set_size(label1, 200, 150);
//		lv_label_set_text(label1, "���Ĳ���");
//		lv_obj_set_style_text_font(label1, &Chinese_Font_12, 0);
		
}

lv_obj_t * Desktop;
static lv_style_t style;
static lv_style_t style_pr;

lv_obj_t * img_music;

void Desktop_Init()
{
	Desktop = lv_obj_create(NULL);

	lv_style_init(&style);

	lv_style_set_shadow_width(&style, 8);
	lv_style_set_shadow_color(&style, lv_palette_main(LV_PALETTE_GREY));
	lv_style_set_shadow_ofs_y(&style, 8);

	lv_style_set_text_color(&style, lv_color_white());
	lv_style_set_pad_all(&style, 10);

	lv_style_init(&style_pr);

	lv_style_set_translate_y(&style_pr, 5);
	lv_style_set_shadow_ofs_y(&style_pr, 3);
	
	img_music = lv_imgbtn_create(Desktop);
	lv_imgbtn_set_src(img_music, LV_IMGBTN_STATE_RELEASED, NULL, "S:PIC/music.png", NULL);
	lv_obj_add_style(img_music, &style, 0);												
	lv_obj_add_style(img_music, &style_pr, LV_STATE_PRESSED);
	lv_obj_set_width(img_music, 48);
	//lv_obj_align(imgbtn, LV_ALIGN_CENTER, 0, 0);
	lv_obj_set_x(img_music, 98);
	lv_obj_set_y(img_music, 20);
	lv_obj_add_event_cb(img_music, music_icon_cb, LV_EVENT_CLICKED, NULL);

	lv_scr_load(Desktop);
}

void Music_Gui()
{
	LCD_Init();
	LCD_FillScreen(0xffff);
	LCD_Backlight(GPIO_PIN_SET);
	
	lv_init();
	lv_port_disp_init();
	lv_port_indev_init();
	lv_port_fs_init();
	TIM1_Init();

//	lv_example_button_1();
//	Music_Volume_Adjust();
	Desktop_Init();
	
	for(;;)
	{
		lv_task_handler();
		vTaskDelay(1);
//		LCD_FillScreen(0xffff);
//		LCD_FillScreen(0x0000);
	}
}
#endif

void Main_Gui()
{
	LCD_Init();
	LCD_FillScreen(0xffff);
	LCD_Backlight(GPIO_PIN_SET);
	
	lv_init();
	lv_port_disp_init();
	lv_port_indev_init();
	lv_port_fs_init();
	TIM1_Init();

//	lv_example_button_1();
//	Music_Volume_Adjust();
//	Desktop_Init();
	Desktop_main();
	Music_main();
	USB_Slave();
	
	lv_log_register_print_cb((lv_log_print_g_cb_t)myprintf);
	
	for(;;)
	{
		lv_task_handler();
		vTaskDelay(1);
	}
}