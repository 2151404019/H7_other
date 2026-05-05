#ifndef __GT911_H
#define __GT911_H

/*支持的触摸点数*/
#define TOUCH_NUM 1
 
/*是否需要调试打印信息*/
#if 0 
#define GT911_DEBUG
#endif
 
/*是否需要配置寄存器*/
#if 1 
#define GT911_SET_CONFIG
#define GT911_X_MAX 480           					// 改成你的配置 X轴最大值
#define GT911_Y_MAX 320           					// 改成你的配置 Y轴最大值
#define GT911_TOUCH_NUM TOUCH_NUM 					// 触摸点数 1~5
#define GT911_INT_MODE 1          					// 改成你的配置 中断模式 0：上升沿触发 1：下降沿触发  2：低电平触发 3：高电平触发
#define GT911_X2Y_SWAP 0          					// 改成你的配置 X Y坐标互换 0：竖屏 1：横屏
#endif
 
/* GT911 地址*/
#define GT911_CMD_WR_0x28 0X28 							// 写命令
#define GT911_CMD_RD_0x29 0X29							// 读命令
 
/* GT911 寄存器*/
#define GT911_CTRL_REG_0x8040 0X8040  			// GT911控制寄存器
#define GT911_CFGS_REG_0x8047 0X8047  			// GT911配置起始地址寄存器
#define GT911_CHECK_REG_0x80FF 0X80FF 			// GT911校验和寄存器
#define GT911_PID_REG_0x8140 0X8140   			// GT911产品ID寄存器
#define GT911_GSTID_REG_0x814E 0X814E 			// GT911当前检测到的触摸情况
#define GT911_TP1_REG_0x8150 0X8150   			// 第一个触摸点数据地址
#define GT911_TP2_REG_0x8158 0X8158   			// 第二个触摸点数据地址
#define GT911_TP3_REG_0x8160 0X8160   			// 第三个触摸点数据地址
#define GT911_TP4_REG_0x8168 0X8168   			// 第四个触摸点数据地址
#define GT911_TP5_REG_0x8170 0X8170   			// 第五个触摸点数据地址
 
/* GT911触摸点数据结构体*/
typedef struct
{
    int tp_id[TOUCH_NUM]; 									// 触摸ID(1~5)
    uint16_t tp_x[TOUCH_NUM]; 							// 触摸X坐标
    uint16_t tp_y[TOUCH_NUM]; 							// 触摸Y坐标
    int tp_active[TOUCH_NUM]; 							// 触摸状态 0为新点 1为旧点
																						/* 读到坐标触摸状态 0为新点 1为旧点 ，
																							静态坐标触摸状态 0为无效数据 1为有效数据 ，
																							发出坐标触摸状态 0为无触摸 1为有触摸*/
} TouchPoint_t;
 
/* 初始化GT911*/
extern void GT911_init(void);
/* 读取GT911触摸坐标*/
extern uint8_t GT911_Read_XY(uint16_t *point_x, uint16_t *point_y);
/* 读取GT911多个触摸坐标*/
extern uint8_t GT911_Read_XY_multi(uint16_t *point_x, uint16_t *point_y);
/* 坐标处理函数*/
extern TouchPoint_t GT911_Output_XY_multi(uint16_t *point_x, uint16_t *point_y, uint8_t Num); 


#endif