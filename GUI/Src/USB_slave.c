#include "Audio.h"

#include "usb_device.h"
#include "usbd_customhid.h"

#include "gbk2utf8.h"
#include "utf82gbk.h"
#include "lpuart.h"

#include "SAI.h"

static char Btn_Midd_text[25];

USB_Slave_t USB_Device = none;
extern uint8_t Event_Music_isReady;
extern EventGroupHandle_t Event_Music;
extern USBD_HandleTypeDef hUsbDeviceFS;

/*
BYTE1:
	bit7～3：补充的常数，无意义，这里为0即可
	bit2: 1表示中键按下
	bit1: 1表示右键按下 0表示右键抬起
	bit0: 1表示左键按下 0表示左键抬起
BYTE2 — X坐标变化量，与byte的bit4组成9位符号数,负数表示向左移，正数表右移。用补码表示变化量
BYTE3 — Y坐标变化量，与byte的bit5组成9位符号数，负数表示向下移，正数表上移。用补码表示变化量
BYTE4 — 滚轮变化。0x01表示滚轮向前滚动一格；0xFF表示滚轮向后滚动一格；0x80是个中间值，不滚动。
*/
uint8_t MouseBuff[4] = {0, 0, 0, 0};
/*
BYTE0:
	bit7:	RightGUI
	bit6:	RightAlt
	bit5:	RightShift
	bit4:	RightControl
	bit3:	LeftGUI
	bit2:	LeftAlt
	bit1:	LeftShift
	bit0:	LeftControl
BYTE1:	Reserved
BYTE2:	Keyboard Page Usage
BYTE3:	Keyboard Page Usage
BYTE4:	Keyboard Page Usage 
BYTE5:	Keyboard Page Usage
BYTE6:	Keyboard Page Usage
BYTE7:	Keyboard Page Usage
*/
uint8_t KeyboardBuff[8] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

uint8_t USB_Slave_State = 0;				//USB 是否初始化		0 DeInit	1 Init

char USB_Slave_Str[10] = "Audio";		//存放从roller获取选中的USB从机设备

//extern volatile lv_indev_data_t *GetPoint;		//从lvgl indev同步获取坐标   !!!加入键盘组件（按键矩阵）之后获取坐标异常改用下面的了
extern uint16_t PointX1, PointY1;
extern bool Point_state;
uint16_t PointX, PointY;						//存放上一次Point坐标

extern lv_obj_t* Desktop;
lv_obj_t * USB;

lv_obj_t * USB_Slave_roller;				//滚轮选择USB从机
lv_obj_t * USB_Slave_btn;						//USB从机Init/DeInit
lv_obj_t * USB_Slave_btn_label;			
lv_obj_t * USB_Return_btn;					//退出按键
lv_obj_t * USB_HID_Mouse_Right_btn;	//UBS-Mouse右键实现，因为触摸没有双指
lv_obj_t * USB_HID_Mouse_Right_btn_label;
lv_obj_t * USB_HID_Mouse_Roller;		//USB-Mouse滚轮 没有竖向slider 先用上下按键代替
lv_obj_t * USB_HID_Mouse_UP;				//USB-Mouse滚轮代替
lv_obj_t * USB_HID_Mouse_DOWN;			//USB-Mouse滚轮代替
lv_obj_t * USB_HID_KeyBoard;				//USB_Mouse键盘

bool USB_HID_Mouse_Right_btn_state;
uint8_t USB_HID_Mouse_UP_state, USB_HID_Mouse_DOWN_state;

lv_timer_t * TC_Timer;		//触摸定时器发送
lv_timer_t * KB_Timer;		//键盘定时器发送

static USB_Slave_t Get_USB_Slave(char *Str)
{
	USB_Slave_t Device;
	
	if(strcmp(Str, "Audio") == 0)
	{
		Device =	Audio_Slave;
	}
	else if(strcmp(Str, "MSC") == 0)
	{
		Device = MSC_Slave;
	}
	else if(strcmp(Str, "HID") == 0)
	{
		Device = HID_Slave;
	}
	else
	{
		Device = none;
	}
	
	return Device;
}

uint16_t indev_cnt_flag = 0;		//当point.state 从0到1时开始自增 表示touch状态切换, 计数计算按键
bool Click;											//点击标志
uint8_t TC_time_cnt;						//计数
uint8_t KB_Value_Change_flag;		//键盘是否有变化
bool HID_Object;
static void TC_Timer_cb()
{
//	USBD_MOUSE_HID_SendReport(&hUsbDeviceFS, MouseBuff, 4);

//	KeyboardBuff[2] = 0x1D;
//	USBD_KEYBOADR_HID_SendReport(&hUsbDeviceFS, KeyboardBuff, 8);

//	KeyboardBuff[2] = 0x00;
//	USBD_KEYBOADR_HID_SendReport(&hUsbDeviceFS, KeyboardBuff, 8);
	
	if(HID_Object){
	/*==========================键盘====================================*/
	if(KB_Value_Change_flag & 0x01)
	{
		KB_Value_Change_flag -= 0x01;
	}
	else
	{
		KeyboardBuff[0] = 0;
	}
	
	if(KB_Value_Change_flag & 0x10)
	{
		KB_Value_Change_flag -= 0x10;
	}
	else
	{
		KeyboardBuff[2] = 0;
	}
	HID_Object = 0; 
	USBD_KEYBOADR_HID_SendReport(&hUsbDeviceFS, KeyboardBuff, 8);
	}
	/*==================================================================*/
	else
	/*=============================触摸===================================*/
//	myprintf("PointX: %d, PointY: %d, PointState: %d\r\n",GetPoint->point.x, GetPoint->point.y, GetPoint->state);
//	myprintf("PointX: %d, PointY: %d, PointState: %d\r\n",PointX1, PointY1, Point_state);
	{
//		if(GetPoint->point.x > 0 && GetPoint->point.y > 0 && GetPoint->point.x < 320 && GetPoint->point.y < 480)
		if(PointX1 > 0 && PointY1 > 0 && PointX1 < 320 && PointY1 < 480)
		{
			MouseBuff[0] = 0;
			if(Point_state)		//有触摸操作
			{
				if(Click)
				{
					MouseBuff[0] = 1;
				}
				
				if(indev_cnt_flag == 0)
				{
					PointX = PointX1;
					PointY = PointY1;			
				}
				else
				{
		
					MouseBuff[1] = (PointX1 - PointX)/ 2;
					MouseBuff[2] = (PointY1 - PointY)/ 2;
					
					PointX = PointX1;
					PointY = PointY1;
				}	
				
				TC_time_cnt = 0;
				indev_cnt_flag += 1;
			}
			else
			{
				TC_time_cnt += 1;
				
				if(TC_time_cnt > 4)		//估计lv_indev_data_t的state置1有延迟，所以多等几个回调再清零
				{
					Click = 0;
				}
					
				MouseBuff[0] = 0;	MouseBuff[1] = 0;	MouseBuff[2] = 0;	MouseBuff[3] = 0;		//
				
				if((indev_cnt_flag > 0) && (indev_cnt_flag <= 8))		//单击事件
				{
					if(PointX1 < 250)
					{
						if(PointY1 < 250)
						{
//							myprintf("x %d, y %d\r\n", GetPoint->point.x, GetPoint->point.y);
							MouseBuff[0] = 1;
							Click = 1;
						}
					}
				}
				
				indev_cnt_flag = 0;
			}
			
			if(USB_HID_Mouse_Right_btn_state)
			{
				MouseBuff[0] += 2;		//右键按下
				USB_HID_Mouse_Right_btn_state = 0;
			}
			
			if(USB_HID_Mouse_UP_state == 0x01)
			{
				MouseBuff[3] = 0x01;
				USB_HID_Mouse_UP_state = 0;
			}
			else if(USB_HID_Mouse_UP_state == 0x10)
			{
				MouseBuff[3] = 0x01;
			}
			
			if(USB_HID_Mouse_DOWN_state == 0x01)
			{
				MouseBuff[3] = 0xFF;
				USB_HID_Mouse_DOWN_state = 0;
			}
			else if(USB_HID_Mouse_DOWN_state == 0x10)
			{
					MouseBuff[3] = 0xFF;
			}
//			myprintf("%d, %d, %d, %d\r\n", MouseBuff[0], MouseBuff[1], MouseBuff[2], MouseBuff[3]);
			USBD_MOUSE_HID_SendReport(&hUsbDeviceFS, MouseBuff, 4);
			HID_Object = 1;
		}
	}
	/*==================================================================*/
}

static void USB_HID_Mouse_Right_btn_cb(lv_event_t* e)
{
	lv_event_code_t code = lv_event_get_code(e);

	if (code == LV_EVENT_CLICKED)
	{  
		USB_HID_Mouse_Right_btn_state = 1;
	}
}

static void USB_HID_Mouse_UP_cb(lv_event_t* e)
{
	lv_event_code_t code = lv_event_get_code(e);

	if (code == LV_EVENT_CLICKED)
	{  
		USB_HID_Mouse_UP_state = 0x01;
	}	
	else if(code == LV_EVENT_LONG_PRESSED)
	{
		USB_HID_Mouse_UP_state = 0x10;
	}
}

static void USB_HID_Mouse_DOWN_cb(lv_event_t* e)
{
	lv_event_code_t code = lv_event_get_code(e);

	if (code == LV_EVENT_CLICKED)
	{  
		USB_HID_Mouse_DOWN_state = 0x01;
	}	
	else if(code == LV_EVENT_LONG_PRESSED)
	{
		USB_HID_Mouse_DOWN_state = 0x10;
	}
}

static void USB_HID_Mouse_Slider_cb(lv_event_t* e)
{
	
}

lv_obj_t * A_btn;
lv_obj_t * ctrl_btn;
static void HID_GUI_Draw(lv_obj_t * obj)
{
	USB_HID_Mouse_Right_btn = lv_btn_create(obj);
	lv_obj_set_size(USB_HID_Mouse_Right_btn, 60, 30);
	lv_obj_add_event_cb(USB_HID_Mouse_Right_btn, USB_HID_Mouse_Right_btn_cb, LV_EVENT_CLICKED, NULL);
	lv_obj_align(USB_HID_Mouse_Right_btn, LV_ALIGN_TOP_RIGHT, 0, 0);
	
	USB_HID_Mouse_Right_btn_label = lv_label_create(USB_HID_Mouse_Right_btn);
	lv_label_set_text(USB_HID_Mouse_Right_btn_label, "Right");
	lv_obj_center(USB_HID_Mouse_Right_btn_label);
	
	//USB_HID_Mouse_Slider = lv_slider_create(obj);
	//lv_obj_add_event_cb(USB_HID_Mouse_Slider, USB_HID_Mouse_Slider_cb, LV_EVENT_VALUE_CHANGED, NULL);
	//lv_obj_align_to(USB_HID_Mouse_Slider, USB_HID_Mouse_Right_btn, LV_ALIGN_OUT_BOTTOM_MID, 0, 0);
	
	USB_HID_Mouse_UP = lv_btn_create(obj);
	lv_obj_set_size(USB_HID_Mouse_UP, 60, 30);
	lv_obj_add_event_cb(USB_HID_Mouse_UP, USB_HID_Mouse_UP_cb, LV_EVENT_ALL, NULL);			//短按&长按
	lv_obj_align(USB_HID_Mouse_UP, LV_ALIGN_TOP_RIGHT, 0, 40);
	
	USB_HID_Mouse_Right_btn_label = lv_label_create(USB_HID_Mouse_UP);
	lv_label_set_text(USB_HID_Mouse_Right_btn_label, "UP");
	lv_obj_center(USB_HID_Mouse_Right_btn_label);
	
	USB_HID_Mouse_DOWN = lv_btn_create(obj);
	lv_obj_set_size(USB_HID_Mouse_DOWN, 60, 30);
	lv_obj_add_event_cb(USB_HID_Mouse_DOWN, USB_HID_Mouse_DOWN_cb, LV_EVENT_ALL, NULL);	//短按&长按
	lv_obj_align(USB_HID_Mouse_DOWN, LV_ALIGN_TOP_RIGHT, 0, 80);
	
	USB_HID_Mouse_Right_btn_label = lv_label_create(USB_HID_Mouse_DOWN);
	lv_label_set_text(USB_HID_Mouse_Right_btn_label, "DOWN");
	lv_obj_center(USB_HID_Mouse_Right_btn_label);
	
//	ctrl_btn = lv_btn_create(obj);
//	lv_obj_set_size(ctrl_btn, 60, 30);
//	lv_obj_add_event_cb(ctrl_btn, ctrl_btn_cb, LV_EVENT_CLICKED, NULL);
//	lv_obj_align(ctrl_btn, LV_ALIGN_TOP_MID, 0, 380);
//	
//	USB_HID_Mouse_Right_btn_label = lv_label_create(ctrl_btn);
//	lv_label_set_text(USB_HID_Mouse_Right_btn_label, "ctrl");
//	lv_obj_center(USB_HID_Mouse_Right_btn_label);
//	
//	A_btn = lv_btn_create(obj);
//	lv_obj_set_size(A_btn, 60, 30);
//	lv_obj_add_event_cb(A_btn, A_btn_cb, LV_EVENT_CLICKED, NULL);
//	lv_obj_align(A_btn, LV_ALIGN_TOP_MID, 80, 380);
//	
//	USB_HID_Mouse_Right_btn_label = lv_label_create(A_btn);
//	lv_label_set_text(USB_HID_Mouse_Right_btn_label, "A");
//	lv_obj_center(USB_HID_Mouse_Right_btn_label);
	
	USB_HID_KeyBoard = lv_keyboard_create(obj);
	lv_obj_set_style_text_font(USB_HID_KeyBoard, &lv_font_montserrat_12, 0);
	lv_obj_set_height(USB_HID_KeyBoard, 160);
	
	lv_obj_add_flag(USB_HID_Mouse_Right_btn, LV_OBJ_FLAG_HIDDEN);
	lv_obj_add_flag(USB_HID_Mouse_UP, LV_OBJ_FLAG_HIDDEN);
	lv_obj_add_flag(USB_HID_Mouse_DOWN, LV_OBJ_FLAG_HIDDEN);
	lv_obj_add_flag(USB_HID_KeyBoard, LV_OBJ_FLAG_HIDDEN);
}

static void USB_Slave_Switch_cb(lv_event_t * e)
{
	lv_event_code_t code = lv_event_get_code(e);
	lv_obj_t * obj = lv_event_get_target(e);
	
	if(code == LV_EVENT_VALUE_CHANGED)
	{
		lv_roller_get_selected_str(obj, USB_Slave_Str, sizeof(USB_Slave_Str));
	}
}

static void USB_Slave_Switch(lv_obj_t * obj)
{
	USB_Slave_roller = lv_roller_create(obj);
	
	lv_roller_set_options(USB_Slave_roller,
												"Audio\n""MSC\n""HID",
												LV_ROLLER_MODE_NORMAL);
	
	lv_roller_set_visible_row_count(USB_Slave_roller, 4);
	lv_obj_align(USB_Slave_roller, LV_ALIGN_CENTER, 40, 0);
	lv_obj_set_style_text_font(USB_Slave_roller, &Chinese_Font_20, 0);
	lv_obj_set_size(USB_Slave_roller, 80, 100);
	lv_obj_add_event_cb(USB_Slave_roller, USB_Slave_Switch_cb, LV_EVENT_ALL, NULL);
}

static void USB_Slave_ctrl_cb(lv_event_t * e)
{
	lv_obj_t* btn;
	lv_obj_t* label;

	if (USB_Slave_State == 0)
	{
		btn = lv_event_get_target(e);
		label = lv_obj_get_child(btn, 0);
	
		lv_obj_add_state(USB_Slave_roller, LV_STATE_DISABLED);		//禁止滚轮操作
		lv_obj_add_flag(USB_Return_btn, LV_OBJ_FLAG_HIDDEN);			//禁止推出按键操作
		
		lv_obj_align(btn, LV_ALIGN_CENTER, -40, 0);
		
		USB_Device = Get_USB_Slave(USB_Slave_Str);		//获取选中类型并init_USB
		MX_USB_DEVICE_Init();
		
		if(USB_Device == HID_Slave)			//HID设备开启软件定时器定时发送触摸&键盘数据
		{
			TC_Timer = lv_timer_create(TC_Timer_cb, 10, NULL);
			TC_time_cnt = 0;
			HID_Object = 0;
			
			lv_obj_clear_flag(USB_HID_Mouse_Right_btn, LV_OBJ_FLAG_HIDDEN);
			lv_obj_clear_flag(USB_HID_Mouse_UP, LV_OBJ_FLAG_HIDDEN);
			lv_obj_clear_flag(USB_HID_Mouse_DOWN, LV_OBJ_FLAG_HIDDEN);
			lv_obj_clear_flag(USB_HID_KeyBoard, LV_OBJ_FLAG_HIDDEN);
		}
		
		memset(Btn_Midd_text, 0, sizeof(Btn_Midd_text));
		str_gbk2utf8("拔出", Btn_Midd_text);
		lv_label_set_text(label, Btn_Midd_text);
	
		USB_Slave_State = 1;
	}
	else
	{
		btn = lv_event_get_target(e);
		label = lv_obj_get_child(btn, 0);
	
		lv_obj_clear_state(USB_Slave_roller, LV_STATE_DISABLED);	//恢复滚轮操作
		lv_obj_clear_flag(USB_Return_btn, LV_OBJ_FLAG_HIDDEN);		//恢复推出按键操作		
		
		lv_obj_align(btn, LV_ALIGN_CENTER, -60, 0);
		
		MX_USB_DEVICE_DeInit();					//DeInit_USB
		if(USB_Device == Audio_Slave)		//Audio设备额外处理DMA
		{
			SAI_Tx_DMA_DeInit();
		}
		if(USB_Device == HID_Slave)
		{
			lv_timer_del(TC_Timer);
			
			lv_obj_add_flag(USB_HID_Mouse_Right_btn, LV_OBJ_FLAG_HIDDEN);
			lv_obj_add_flag(USB_HID_Mouse_UP, LV_OBJ_FLAG_HIDDEN);
			lv_obj_add_flag(USB_HID_Mouse_DOWN, LV_OBJ_FLAG_HIDDEN);
			lv_obj_add_flag(USB_HID_KeyBoard, LV_OBJ_FLAG_HIDDEN);
		}
		
		memset(Btn_Midd_text, 0, sizeof(Btn_Midd_text));
		str_gbk2utf8("插入", Btn_Midd_text);
		lv_label_set_text(label, Btn_Midd_text);
	
		USB_Slave_State = 0;
	}
}

static void USB_Slave_ctrl(lv_obj_t * obj)
{
	USB_Slave_btn = lv_btn_create(obj);
	lv_obj_add_event_cb(USB_Slave_btn, USB_Slave_ctrl_cb, LV_EVENT_CLICKED, NULL);
	lv_obj_align(USB_Slave_btn, LV_ALIGN_CENTER, -60, 0);

	USB_Slave_btn_label = lv_label_create(USB_Slave_btn);
	memset(Btn_Midd_text, 0, sizeof(Btn_Midd_text));
	str_gbk2utf8("插入", Btn_Midd_text);
	lv_label_set_text(USB_Slave_btn_label, Btn_Midd_text);
	lv_obj_set_style_text_color(USB_Slave_btn_label, lv_color_hex(0x00000000), LV_STATE_DEFAULT);
	lv_obj_center(USB_Slave_btn_label);
}

static void return_btn_cb(lv_event_t* e)
{
	lv_event_code_t code = lv_event_get_code(e);

	if (code == LV_EVENT_CLICKED)
	{  
			
		lv_scr_load(Desktop);
	}
}

static void return_btn(lv_obj_t* obj)
{
    lv_obj_t* label;

    USB_Return_btn = lv_btn_create(obj);
    lv_obj_align(USB_Return_btn, LV_ALIGN_TOP_LEFT, 5, 5);
    lv_obj_add_event_cb(USB_Return_btn, return_btn_cb, LV_EVENT_CLICKED, NULL);
    //lv_obj_set_pos(On_ff_btn, 80, 20);
    label = lv_label_create(USB_Return_btn);
		memset(Btn_Midd_text, 0, sizeof(Btn_Midd_text));
		str_gbk2utf8("返回", Btn_Midd_text);
		lv_label_set_text(label, Btn_Midd_text);
    lv_obj_set_style_text_color(label, lv_color_hex(0x00000000), LV_STATE_DEFAULT);
    lv_obj_center(label);
}

void USB_icon_cb(lv_event_t* e)
{
	  lv_event_code_t code = lv_event_get_code(e);

    if (code == LV_EVENT_CLICKED)
    {
//			if(Event_Music_isReady)
//			{
//				xEventGroupSetBits(Event_Music, MusicTaskAudioReturn_6);
//			}
			
			lv_scr_load(USB);
    }
}

void USB_Slave()
{
	USB = lv_obj_create(NULL);
	
	return_btn(USB);
	HID_GUI_Draw(USB);
	
	USB_Slave_ctrl(USB);
	USB_Slave_Switch(USB);
	
//	MX_USB_DEVICE_Init();
}