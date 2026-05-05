#include "stm32h7xx_hal.h"

#include "FreeRTOS.h"
#include "task.h"

#include "GT911.h"
#include "I2C.h"

#define GT911_RST_GPIO		GPIO_PIN_5
#define GT911_RST_PORT		GPIOB
#define GT911_INT_GPIO		GPIO_PIN_0
#define GT911_INT_PORT		GPIOE

#define	GT911_delay(ms)		vTaskDelay(ms)

/**
 * 函数名：GT911_WriteReg
 * 功能：向gt911寄存器中写入数据
 * 参数：_usRegAddr：寄存器地址；_pRegBuf：写入的数据指针；_ucLen：写入的数据长度
 * 返回值：无
 */
static void GT911_WriteReg(uint16_t _usRegAddr, uint8_t *_pRegBuf, uint8_t _ucLen)
{
	I2C4_Send(GT911_CMD_WR_0x28, _usRegAddr, _ucLen, _pRegBuf);
}

/**
 * 函数名：GT911_ReadReg
 * 功能：从gt911寄存器中读取数据
 * 参数：_usRegAddr：寄存器地址；_pRegBuf：读取的数据指针；_ucLen：读取的数据长度
 * 返回值：无
 */
static uint8_t GT911_ReadReg(uint16_t _usRegAddr, uint8_t *_pRegBuf, uint8_t _ucLen)
{
	return I2C4_Receive(GT911_CMD_RD_0x29, _usRegAddr, _ucLen, _pRegBuf);
}

/**
 * GT911_Address_Config
 * 功能：配置GT911的I2C地址
 * 参数：无
 * 返回值：无
 */
static void GT911_Address_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0}; 											// 定义GPIO初始化结构体并清零
					
    /* 配置GT911_RESET端口 */					
    GPIO_InitStruct.Pin = GT911_RST_GPIO;             						// 设置重置引脚
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;        						// 设置为推挽输出模式
    GPIO_InitStruct.Pull = GPIO_PULLUP;                						// 设置上拉电阻
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;       						// 设置低速
    HAL_GPIO_Init(GT911_RST_PORT, &GPIO_InitStruct);		 										// 初始化重置引脚
					
    /* 配置GT911_INT端口 */					
    GPIO_InitStruct.Pin = GT911_INT_GPIO;             						// 设置中断引脚
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;      							// 设置为推挽输出模式
    GPIO_InitStruct.Pull = GPIO_PULLUP;              							// 设置上拉电阻
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;     							// 设置低速
    HAL_GPIO_Init(GT911_INT_PORT, &GPIO_InitStruct); 											// 初始化中断引脚
 
    /*改变IIC的地址，变为0x28/0x29*/
    HAL_GPIO_WritePin(GT911_INT_PORT, GT911_INT_GPIO, GPIO_PIN_RESET);     // 将中断引脚置为低电平
    HAL_GPIO_WritePin(GT911_RST_PORT, GT911_RST_GPIO, GPIO_PIN_RESET); 		// 将重置引脚置为低电平
    GT911_delay(10);																								// 延时10毫秒
    HAL_GPIO_WritePin(GT911_INT_PORT, GT911_INT_GPIO, GPIO_PIN_SET);       // 将中断引脚置为高电平
    GT911_delay(10);																								// 延时10毫秒
    HAL_GPIO_WritePin(GT911_RST_PORT, GT911_RST_GPIO, GPIO_PIN_SET);   		// 将重置引脚置为高电平
    GT911_delay(10);																								// 延时10毫秒
#if defined GT911_DEBUG
    printf("GT911改变IIC的地址,写地址0x28 读地址0x29 \n");
#endif
    /* 重新配置GT911_INT端口 */
    GPIO_InitStruct.Pin = GT911_INT_GPIO;             						// 重新设置中断引脚
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;          							// 设置为输入模式
    GPIO_InitStruct.Pull = GPIO_NOPULL;              							// 不带上下拉，浮空模式
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;     							// 设置低速
    HAL_GPIO_Init(GT911_INT_PORT, &GPIO_InitStruct); 											// 初始化中断引脚为输入模式
    GT911_delay(100);                                  							// 延时100毫秒
 
#if defined GT911_DEBUG
    printf("GT911初始化完成 \n");
    // 读取GT911的ID
    uint8_t GT911_DEBUG_chip_id[4];
    GT911_ReadReg(GT911_PID_REG_0x8140, GT911_DEBUG_chip_id, 4);
    printf("GT911 ID: %c %c %c %c\n", GT911_DEBUG_chip_id[0], GT911_DEBUG_chip_id[1], GT911_DEBUG_chip_id[2], GT911_DEBUG_chip_id[3]);
#endif
}
 
 
/**
 * 函数名：GT911_Software_Reset
 * 功能：软件复位gt911
 * 参数：无
 * 返回值：无
 */
static void GT911_Software_Reset(void)
{
    uint8_t _temp = 2; 																						// 中间变量
																																	// 往gt911中寄存器0x8040中写入2,使之复位
    GT911_WriteReg(GT911_CTRL_REG_0x8040, &_temp, 1);
#if defined GT911_DEBUG
    printf("软件复位GT911\n");
#endif
}
 
/**
 * 函数名：GT911_Set_Read_XY_status
 * 功能：读取GT911状态
 * 参数：无
 * 返回值：无
 */
static void GT911_Set_Read_XY_status(void)
{
    uint8_t _temp = 0; 																						// 中间变量
																																	// 往gt911中寄存器0x8040中写入0,使之读取状态
    GT911_WriteReg(GT911_CTRL_REG_0x8040, &_temp, 1);
#if defined GT911_DEBUG
    uint8_t GT911_DEBUG_REG_0x8040 = 0;
    GT911_ReadReg(GT911_CTRL_REG_0x8040, &GT911_DEBUG_REG_0x8040, 1);
    if (GT911_DEBUG_REG_0x8040==0)
        printf("设置GT911读状态\n");
    else
        printf("设置GT911读状态失败\n");
#endif
}
 
#if defined GT911_SET_CONFIG
// GT911 800*480配置参数表 (横屏带校验)
unsigned char GT911_800x480_config[] = {
    0x41, 0x20, 0x03, 0xE0, 0x01, 0x05, 0x0D, 0x00, 0x01, 0x08,
    0x28, 0x05, 0x50, 0x32, 0x03, 0x05, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x08, 0x00, 0x00, 0x00, 0x00, 0x8B, 0x2B, 0x0E,
    0x54, 0x56, 0xEB, 0x04, 0x00, 0x00, 0x02, 0x01, 0x02, 0x1D,
    0x00, 0x01, 0x00, 0x00, 0x00, 0x03, 0x64, 0x32, 0x00, 0x00,
    0x00, 0x48, 0x7E, 0x94, 0xC5, 0x02, 0x07, 0x00, 0x00, 0x04,
    0x8A, 0x4C, 0x00, 0x7E, 0x55, 0x00, 0x74, 0x5F, 0x00, 0x6C,
    0x6A, 0x00, 0x63, 0x77, 0x00, 0x63, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x1C, 0x1A, 0x18, 0x16, 0x14, 0x12, 0x10, 0x0E,
    0x0C, 0x0A, 0x08, 0x06, 0x04, 0x02, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x02, 0x04, 0x06, 0x08, 0x0A, 0x0C, 0x0F,
    0x10, 0x12, 0x13, 0x16, 0x18, 0x1C, 0x1D, 0x1E, 0x1F, 0x20,
    0x21, 0x22, 0x24, 0x26, 0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x80, 0x01};
 
/**
 * 函数名：GT911_Send_Config
 * 功能：发送GT911配置参数
 * 参数：无
 * 返回值：无
 */
static void GT911_Send_Config(void)
{
    uint8_t buf = 0; 																														 // 校验和
    uint8_t Reg_Num = sizeof(GT911_800x480_config);															 // 配置参数长度
 
    GT911_800x480_config[1] = GT911_X_MAX & 0xff;                                // 设置X轴最大值 低字节
    GT911_800x480_config[2] = GT911_X_MAX >> 8;                                  // 设置X轴最大值 高字节
    GT911_800x480_config[3] = GT911_Y_MAX & 0xff;                                // 设置Y轴最大值 低字节
    GT911_800x480_config[4] = GT911_Y_MAX >> 8;                                  // 设置Y轴最大值 高字节
    GT911_800x480_config[5] = GT911_TOUCH_NUM;                                   // 设置触摸点数
    GT911_800x480_config[6] = (GT911_X2Y_SWAP << 3) | (1 << 2) | GT911_INT_MODE; // 设置中断模式和坐标互换
 
    /* 计算校验和 */
    for (uint8_t i = 0; i < (Reg_Num-2); i++)
    {
        buf += GT911_800x480_config[i]; 
    }
    buf = (~buf) + 1;
    GT911_800x480_config[Reg_Num - 2] = buf;
 
    /* 发送寄存器配置,写入校验和,和配置更新标记 */  
   GT911_WriteReg(GT911_CFGS_REG_0x8047, (uint8_t *)GT911_800x480_config, sizeof(GT911_800x480_config));
#if defined GT911_DEBUG
   GT911_delay(100); // 延时100ms
   unsigned char GT911_DEBUG_config[186];
   GT911_ReadReg(GT911_CFGS_REG_0x8047, (uint8_t *)GT911_DEBUG_config, sizeof(GT911_DEBUG_config));
   for(uint8_t i = 0; i < sizeof(GT911_DEBUG_config); i++)
   {
      printf("%02x ", GT911_DEBUG_config[i]);
   }
   printf("\n");
   printf("设置屏幕宽度：%d\n", GT911_DEBUG_config[1] + (GT911_DEBUG_config[2] << 8));
   printf("设置屏幕高度：%d\n", GT911_DEBUG_config[3] + (GT911_DEBUG_config[4] << 8));
   printf("设置触摸点数：%d\n", GT911_DEBUG_config[5]);
   int it = GT911_DEBUG_config[6] & 0x03;
   if (it == 0x00)
   {
       printf("设置触摸中断模式:上升沿触发\n");
   }
   else if (it == 0x01)
   {
       printf("设置触摸中断模式:下降沿触发\n");
   }
   else if (it == 0x02)
   {
       printf("设置触摸中断模式:低电平触发\n");
   }
   else if (it == 0x03)
   {
       printf("设置触摸中断模式:高电平触发\n");
   } 
#endif
}
#endif
 
/**
 * 函数名：GT911_init
 * 功能：初始化GT911触摸屏
 * 参数： 无
 * 返回值：无
*/
void GT911_init(void)
{
		MX_I2C2_Init();
    // 配置GT911的I2C地址
    GT911_Address_Config();
 
    // 软件复位GT911
    GT911_Software_Reset();
    // 等待GT911复位完成
    GT911_delay(50);
 
    //是否需要配置寄存器
#if defined GT911_SET_CONFIG   
        GT911_Send_Config();
#endif    
    GT911_delay(50);
 
    // 设置读取坐标状态
    GT911_Set_Read_XY_status();  
}
 
/**
 * 函数名：GT911_Read_XY_State
 * 功能：读取触摸点坐标状态
 * 参数：无
 * 返回值：触摸点个数
 */
static uint8_t GT911_Read_XY_State(void)
{
    uint8_t touch_state = 0;  // 触摸状态
    uint8_t touch_flag = 0;   // 触摸标志位
    uint8_t touch_number = 0; // 触摸点个数
    uint8_t reg_reset = 0;    // GT911_GSTID_REG_0x814E寄存器复位值
 
    /* 读取GT911数据失败则重新初始化*/
    uint8_t i2c_state = GT911_ReadReg(GT911_GSTID_REG_0x814E, &touch_state, 1);
    touch_flag = touch_state & 0x80;   // 触摸标志位
    touch_number = touch_state & 0x0F; // 触摸点个数
 
    if (i2c_state == 1)
    {
        GT911_init(); // 重新初始化
        return 0;
    }
    
    /* 0x814E寄存器有数据，即有触摸并且触摸点为1~5 */
    if (touch_flag == 0x80 && touch_number > 0 && touch_number < 6)
    {
        return touch_number;
    }
 
    /* 0x814E寄存器没有数据，即没有触摸并且触摸点为0 */
 
    GT911_WriteReg(GT911_GSTID_REG_0x814E, &reg_reset, 1); // 清除触摸标志位
    return 0;
}
 
/**
 * 函数名：GT911_Read_XY
 * 功能：读取触摸点坐标
 * 参数：x：触摸点x坐标指针；y：触摸点y坐标指针 ；
 * 返回值：读取触摸点个数
 */
uint8_t GT911_Read_XY(uint16_t *point_x, uint16_t *point_y)
{ 
    uint8_t reg_reset = 0;    // GT911_GSTID_REG_0x814E寄存器复位值
    uint8_t touch_point[4];   // 触摸点数据，x,y坐标各占2个字节
    uint8_t touch_number=GT911_Read_XY_State();//读取触摸点个数
    
    /* 读取触摸点坐标 */
    if(touch_number>0)
    {
        GT911_ReadReg(GT911_TP1_REG_0x8150, touch_point, 4); // 读取触摸点数据
        *point_x = (touch_point[1] << 8) | touch_point[0];   // 将x坐标高低位组合成16位
        *point_y = (touch_point[3] << 8) | touch_point[2];   // 将y坐标高低位组合成16位
#if defined GT911_DEBUG
        printf("GT911_Read_XY: %d %d\n", *point_x, *point_y);
#endif
    } 
    else
    {
        *point_x = 0;
        *point_y = 0;
    } 
    GT911_WriteReg(GT911_GSTID_REG_0x814E, &reg_reset, 1);       // 清除触摸标志位
    return touch_number;
}
/**
 * 函数名：GT911_Read_XY_multi
 * 功能：读取多个触摸点坐标
 * 参数：point_x：触摸点x坐标指针数组；point_y：触摸点y坐标指针数组 ；
 * 返回值：触摸点数量
 */
uint8_t GT911_Read_XY_multi(uint16_t *point_x, uint16_t *point_y)
{
    uint8_t reg_reset = 0; // GT911_GSTID_REG_0x814E寄存器复位值
    uint16_t x_temp;
    uint16_t y_temp;
    uint8_t touch_point[4]; // b触 摸点数据，x,y坐标各占2个字节
    uint8_t touch_num = 0;  // 触摸点个数
    /* 清除触摸点坐标数组 */
    for (int i = 0; i < TOUCH_NUM; i++)
    {
        point_x[i] = 0;
        point_y[i] = 0;
    }
    touch_num = GT911_Read_XY_State();
    /* 读取触摸点坐标 */
    for (int i = 0; i < touch_num; i++)
    {
        GT911_ReadReg(GT911_TP1_REG_0x8150 + i * 8, touch_point, 4); // 读取触摸点数据
        x_temp = (touch_point[1] << 8) | touch_point[0];             // 将x坐标高低位组合成16位
        y_temp = (touch_point[3] << 8) | touch_point[2];             // 将y坐标高低位组合成16位
        point_x[i] = x_temp;                                         // 保存x坐标
        point_y[i] = y_temp;                                         // 保存y坐标
    }
#if defined GT911_DEBUG
    if (touch_num>0)
    {
        printf("GT911_Read_XY_multi: %d\n", touch_num);
        for (int i = 0; i < touch_num; i++)
        {
            printf("point_x[%d]: %d, point_y[%d]: %d\n", i, point_x[i], i, point_y[i]);
        }
    }
     
#endif
    // 清除触摸标志位
    GT911_WriteReg(GT911_GSTID_REG_0x814E, &reg_reset, 1);
    // 返回触摸点个数
    return touch_num;
}
 
/**
 * 函数名：GT911_Output_XY_multi
 * 功能：整理多点触摸数据并保存     
 * 参数：point_x：x坐标数组；point_y：y坐标数组；Num：触摸点个数
 * 返回值：触摸点数据结构体
 */
TouchPoint_t GT911_Output_XY_multi(uint16_t *point_x, uint16_t *point_y, uint8_t Num)
{
    static TouchPoint_t temp = {0};      // 静态变量，用于存储上一次的触摸点数据
    TouchPoint_t Out_touch_point = {0};  // 定义一个触摸点数据结构体变量,用于存储输出数据
    
    if (Num>0)
    {
        TouchPoint_t Read_touch_point = {0}; // 用于保存读到的坐标数据
        /* 重新保存读到坐标数据到Read_touch_point结构体变量里*/
        for (int i = 0; i < TOUCH_NUM; i++)
        {
            Read_touch_point.tp_x[i] = point_x[i];
            Read_touch_point.tp_y[i] = point_y[i];
        }
 
        /*整理读到坐标结构体和静态坐标结构体数据*/
        for (int i = 0; i < TOUCH_NUM; i++)
        {
            // 清除静态变量坐标结构体和读到坐标结构体的状态
            temp.tp_active[i] = 0;
            Read_touch_point.tp_active[i] = 0;
            // 将读到的坐标结构体里的id全部置为-1，标记静态结构体的id
            Read_touch_point.tp_id[i] = -1;
            temp.tp_id[i] = i;
        }
 
        /* 读到坐标结构体与静态坐标结构体比较来标记的状态和对应的ID*/
        int count = 0;
        for (int i = 0; i < TOUCH_NUM; i++)
        {
            for (int j = count; j < Num; j++)
            {
                if (temp.tp_x[i] - 25 <= Read_touch_point.tp_x[j] &&
                    Read_touch_point.tp_x[j] <= temp.tp_x[i] + 25 &&
                    temp.tp_y[i] - 25 <= Read_touch_point.tp_y[j] &&
                    Read_touch_point.tp_y[j] <= temp.tp_y[i] + 25)
                {
                    temp.tp_active[i] = 1;             // 如果上一次的触摸点与读到坐标触摸点坐标相近，则认为该触摸点为有效触摸点
                    Read_touch_point.tp_active[j] = 1; // 如果读到坐标触摸点与上一次的触摸点坐标相近，则认为该触摸点为旧的触摸点
                    Read_touch_point.tp_id[j] = i;     // 标记读到坐标结构体触摸点的id号
                    count++;
                    break;
                }
            }
        }
 
        /*补全读取结构体坐标触摸点数据的id*/
        count = 0;
        for (int i = 0; i < TOUCH_NUM; i++)
        {
            if (temp.tp_active[i] == 0) // 寻找静态坐标结构体状态为无效数的ID
            {
                for (int j = count; j < TOUCH_NUM; j++)
                {
                    if (Read_touch_point.tp_id[j] == -1) // 寻找读到坐标结构体未标记id
                    {
                        Read_touch_point.tp_id[j] = i; // 将无效坐标id添加到读到坐标结构体id
                        count++;
                        break;
                    }
                }
            }
        }
 
        /* 把旧点坐标数据更新到静态变量有效数据中*/
        count = 0;
        for (int i = 0; i < TOUCH_NUM; i++)
        {
            if (Read_touch_point.tp_active[i] == 1) // 获取读到坐标结构体旧点坐标id
            {
                for (int j = count; j < TOUCH_NUM; j++)
                {
                    if (temp.tp_active[j] == 1) // 获取静态坐标结构体有效数据的id
                    {
                        temp.tp_x[j] = Read_touch_point.tp_x[i]; // 更新x坐标
                        temp.tp_y[j] = Read_touch_point.tp_y[i]; // 更新y坐标
                        count++;
                        break;
                    }
                }
            }
        }
 
        /* 把静态变量中状态标记为0的触摸点坐标清零*/
        for (int i = 0; i < TOUCH_NUM; i++)
        {
            if (temp.tp_active[i] == 0) // 获取静态坐标结构体无效数据的id
            {
                temp.tp_x[i] = 0;
                temp.tp_y[i] = 0;
            }
        }
 
        /* 把静态结构体坐标数据和状态更新到输出数据中*/
        Out_touch_point = temp; // 更新输出数据
 
        /* 把新点坐标按顺序添加到静态变量中空位上*/
        for (int i = 0; i < TOUCH_NUM; i++)
        {
            if (Read_touch_point.tp_active[i] == 0) // 获取新点坐标的id
            {
                temp.tp_x[Read_touch_point.tp_id[i]] = Read_touch_point.tp_x[i];
                temp.tp_y[Read_touch_point.tp_id[i]] = Read_touch_point.tp_y[i];
            }
        }
    }
    return Out_touch_point;
}
