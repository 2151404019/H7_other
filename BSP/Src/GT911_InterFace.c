#include "lvgl.h"

#include "GT911.h"
#include "lpuart.h"

//volatile lv_indev_data_t *GetPoint;

uint16_t PointX1, PointY1;
bool Point_state;

/**
 * @struct GT911_indev_t
 * @brief GT911输入设备结构体
 * 该结构体用于管理GT911触摸屏设备的输入设备相关信息
 */
typedef struct
{
    lv_indev_t* indev_touchpad;    /*< LVGL输入设备对象指针 */
    lv_indev_drv_t indev_drv;     /*< LVGL输入设备驱动指针 */
} GT911_indev_t;
 
/**
 * @var gt911_indev
 * @brief GT911输入设备全局变量
 * 用于存储GT911触摸屏设备的输入设备实例
 */
GT911_indev_t gt911_indev[TOUCH_NUM] = {0};
 
/**
 * @brief 触摸屏0号设备的读取函数
 * @param indev_drv 输入设备驱动指针
 * @param data 输入设备数据结构指针
 * @note 该函数用于读取GT911触摸屏的坐标数据并更新输入设备状态
 */
#if TOUCH_NUM == 1
static void touchpad_read_0(lv_indev_drv_t *indev_drv, lv_indev_data_t *data)
{
    /* 上次触摸坐标缓存 */
    static lv_coord_t last_x = 0;
    static lv_coord_t last_y = 0;
    
    /* 当前触摸坐标 */
    uint16_t x;
    uint16_t y;
    
    /* 尝试读取GT911触摸坐标 */
    if (GT911_Read_XY(&x, &y))
    {
        /* 更新坐标缓存 */
        last_x = x;
        last_y = y;
        /* 设置按下状态 */
        data->state = LV_INDEV_STATE_PR;
    }
    else
    {
        /* 设置释放状态 */
        data->state = LV_INDEV_STATE_REL;
    }
		
    /* 更新输入设备坐标数据 */
    data->point.x = last_x;
    data->point.y = last_y;
		
//		GetPoint = data;
		PointX1 = last_x;
		PointY1 = last_y;
		Point_state = data->state;
//		myprintf("X:%d  Y:%d\r\n", GetPoint->point.x, GetPoint->point.y);
}
#endif
 
 
/**
 * @brief 触摸屏0号设备的读取函数
 * @param indev_drv 输入设备驱动指针
 * @param data 输入设备数据结构指针
 * @note 该函数用于读取GT911触摸屏的坐标数据并更新输入设备状态
 */
#if TOUCH_NUM >= 2
TouchPoint_t Point = {0}; // 保存最后一次触摸坐标
static void touchpad_read_0(lv_indev_drv_t *indev_drv, lv_indev_data_t *data)
{
    /*读GT911触摸屏保存坐标数组*/
    uint16_t touch_x[TOUCH_NUM] = {0};
    uint16_t touch_y[TOUCH_NUM] = {0};
    /*静态变量存储上次触摸坐标*/
    static lv_coord_t last_x = 0;
    static lv_coord_t last_y = 0;
    /*读GT911触摸屏保存触摸点数*/
    uint8_t Num = 0;
    /*读GT911触摸屏坐标*/
    Num=GT911_Read_XY_multi(touch_x, touch_y);
    /*排序重新排列坐标，保存到结构体*/
    Point = GT911_Output_XY_multi(touch_x, touch_y, Num);
    /* 判断是否有有效触摸*/
    if (Point.tp_active[0])
    {
        /*更新最后触摸坐标*/
        last_x = Point.tp_x[0];
        last_y = Point.tp_y[0];
        // 设置输入状态为按下
        data->state = LV_INDEV_STATE_PR;
    }
    else
    {
        // 设置输入状态为释放
        data->state = LV_INDEV_STATE_REL;
    }
    // 填充触摸点坐标数据
    data->point.x = last_x;
    data->point.y = last_y;
}
/**
 * 触摸板读取函数1
 * 用于处理触摸板1的输入数据
 * @param indev_drv 输入设备驱动指针
 * @param data 输入设备数据结构指针
 */
static void touchpad_read_1(lv_indev_drv_t *indev_drv, lv_indev_data_t *data)
{
    static lv_coord_t last_x = 0;
    static lv_coord_t last_y = 0;
    if (Point.tp_active[1])
    {
        last_x = Point.tp_x[1];
        last_y = Point.tp_y[1];
 
        data->state = LV_INDEV_STATE_PR;
    }
    else
    {
        data->state = LV_INDEV_STATE_REL;
    }
    data->point.x = last_x;
    data->point.y = last_y;
}
#endif
 
/**
 * @brief 读取触摸板2的输入数据
 * 该函数用于读取第二个触摸板的输入状态和坐标数据，
 * 并更新到LVGL输入设备数据结构中。
 * @param indev_drv LVGL输入设备驱动指针
 * @param data LVGL输入设备数据结构指针
 */
#if TOUCH_NUM >= 3
static void touchpad_read_2(lv_indev_drv_t *indev_drv, lv_indev_data_t *data)
{
    static lv_coord_t last_x = 0;
    static lv_coord_t last_y = 0;
    if (Point.tp_active[2])
    {
        last_x = Point.tp_x[2];
        last_y = Point.tp_y[2];
        data->state = LV_INDEV_STATE_PR;
    }
    else
    {
        data->state = LV_INDEV_STATE_REL;
    }
    data->point.x = last_x;
    data->point.y = last_y;
}
#endif
 
/**
 * @brief 读取触摸板3的输入数据
 * 该函数用于读取第三个触摸板的输入状态和坐标数据，
 * 并更新到LVGL输入设备数据结构中。
 * @param indev_drv LVGL输入设备驱动指针
 * @param data LVGL输入设备数据结构指针
 */
#if TOUCH_NUM >= 4
static void touchpad_read_3(lv_indev_drv_t *indev_drv, lv_indev_data_t *data)
{
    static lv_coord_t last_x = 0;
    static lv_coord_t last_y = 0;
    if (Point.tp_active[3])
    {
        last_x = Point.tp_x[3];
        last_y = Point.tp_y[3];
        data->state = LV_INDEV_STATE_PR;
    }
    else
    {
        data->state = LV_INDEV_STATE_REL;
    }
    data->point.x = last_x;
    data->point.y = last_y;
}
#endif
/**
 * @brief 读取触摸板4的输入数据
 * 该函数用于读取第四个触摸板的输入状态和坐标数据，
 * 并更新到LVGL输入设备数据结构中。
 * @param indev_drv LVGL输入设备驱动指针
 * @param data LVGL输入设备数据结构指针
 */
#if TOUCH_NUM >= 5
static void touchpad_read_4(lv_indev_drv_t *indev_drv, lv_indev_data_t *data)
{
    static lv_coord_t last_x = 0;
    static lv_coord_t last_y = 0;
    if (Point.tp_active[4])
    {
        last_x = Point.tp_x[4];
        last_y = Point.tp_y[4];
        data->state = LV_INDEV_STATE_PR;
    }
    else
    {
        data->state = LV_INDEV_STATE_REL;
    }
    data->point.x = last_x;
    data->point.y = last_y;
}
#endif
 
/**
 * GT911触摸板多点设备应用初始化函数
 * 该函数用于初始化多点GT911触摸板设备，并为每个点分配输入设备驱动和输入设备对象
 */
void Touchpad_GT911_Multi_App(void)
{
    // 初始化GT911触摸控制器
    GT911_init();
    // 配置并注册每个触摸点的输入设备
    for (size_t i = 0; i < TOUCH_NUM; i++)
    {
        // 初始化LVGL输入设备驱动
        lv_indev_drv_init(&gt911_indev[i].indev_drv);
        // 设置输入设备类型
        gt911_indev[i].indev_drv.type = LV_INDEV_TYPE_POINTER;
        // 根据触摸点索引设置对应的读取回调函数
        if(i == 0)
        {
            gt911_indev[i].indev_drv.read_cb = touchpad_read_0;
        }
        else if(i == 1)
        {
//            gt911_indev[i].indev_drv.read_cb = touchpad_read_1;
        }
        else if(i == 2)
        {
//            gt911_indev[i].indev_drv.read_cb = touchpad_read_2;
        }
        else if(i == 3)
        {
//            gt911_indev[i].indev_drv.read_cb = touchpad_read_3;
        }
        else if(i == 4)
        {
//            gt911_indev[i].indev_drv.read_cb = touchpad_read_4;
        }
        // 注册输入设备驱动并保存返回的设备指针
        gt911_indev[i].indev_touchpad = lv_indev_drv_register(&gt911_indev[i].indev_drv);
    }
}
