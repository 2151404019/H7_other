#include "lvgl.h"

#include "Music_Gui.h"
#include "USB_slave.h"
#include "Audio.h"

#include "gbk2utf8.h"
#include "flash_pic.h"

#include "lpuart.h"

lv_obj_t * Desktop;
lv_obj_t * Desktop_pic;
lv_obj_t * img_music;

char Btn_Midd_text1[25];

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

extern const lv_img_dsc_t DT;

void Desktop_Init()
{
	Desktop = lv_obj_create(NULL);
	
//	img_music = lv_imgbtn_create(Desktop);
//	lv_imgbtn_set_src(img_music, LV_IMGBTN_STATE_RELEASED, NULL, "S:PIC/music.png", NULL);
////	lv_obj_add_style(img_music, &style, 0);												
////	lv_obj_add_style(img_music, &style_pr, LV_STATE_PRESSED);
//	lv_obj_set_width(img_music, 48);
//	//lv_obj_align(imgbtn, LV_ALIGN_CENTER, 0, 0);
//	lv_obj_set_x(img_music, 98);
//	lv_obj_set_y(img_music, 20);
//	lv_obj_add_event_cb(img_music, music_icon_cb, LV_EVENT_CLICKED, NULL);
	
	Desktop_pic = lv_img_create(Desktop);
	lv_img_set_src(Desktop_pic, &DT);
	lv_obj_set_pos(Desktop_pic, 0, 0);
	
		lv_obj_t * btn_Music = lv_btn_create(Desktop);
    lv_obj_add_event_cb(btn_Music, music_icon_cb, LV_EVENT_CLICKED, NULL);
		lv_obj_set_pos(btn_Music, 180, 20);
	
		lv_obj_t * label_Music = lv_label_create(btn_Music);
		memset(Btn_Midd_text1, 0, sizeof(Btn_Midd_text1));
		str_gbk2utf8("“Ù¿÷", Btn_Midd_text1);
		lv_label_set_text(label_Music, Btn_Midd_text1);
		lv_obj_set_style_text_color(label_Music, lv_color_hex(0x00000000), LV_STATE_DEFAULT);
    lv_obj_center(label_Music);
		
		lv_obj_t * btn_USB = lv_btn_create(Desktop);
    lv_obj_add_event_cb(btn_USB, USB_icon_cb, LV_EVENT_CLICKED, NULL);
		lv_obj_set_pos(btn_USB, 260, 20);	

		lv_obj_t * label_USB = lv_label_create(btn_USB);
		lv_label_set_text(label_USB, "USB");
		lv_obj_set_style_text_color(label_USB, lv_color_hex(0x00000000), LV_STATE_DEFAULT);
    lv_obj_center(label_USB);
		
		lv_obj_t * slider = lv_slider_create(Desktop);
		lv_obj_set_pos(slider, 30, 80);
		lv_slider_set_range(slider, 0, 63);
		lv_obj_add_event_cb(slider, Music_Volume_Adjust_cb, LV_EVENT_VALUE_CHANGED, NULL);
		
		lv_slider_set_value(slider, g_tWav.ucVolume, LV_ANIM_ON);
		
		slider_label = lv_label_create(Desktop);
		lv_label_set_text_fmt(slider_label, "%d", (int)lv_slider_get_value(slider));
		
		lv_obj_align_to(slider_label, slider, LV_ALIGN_BOTTOM_MID, 0, 20);
	
}

void Desktop_main()
{
	Desktop_Init();
	
	lv_scr_load(Desktop);
}