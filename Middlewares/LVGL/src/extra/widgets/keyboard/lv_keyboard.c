
/**
 * @file lv_keyboard.c
 *
 */

/*********************
 *      INCLUDES
 *********************/
#include "lv_keyboard.h"
#if LV_USE_KEYBOARD

#include "../../../widgets/lv_textarea.h"
#include "../../../misc/lv_assert.h"

#include <stdlib.h>

/*********************
 *      DEFINES
 *********************/
#define MY_CLASS    &lv_keyboard_class
#define LV_KB_BTN(width) LV_BTNMATRIX_CTRL_POPOVER | width

/**********************
 *      TYPEDEFS
 **********************/
 
/**********************
 *      USER
 **********************/
extern uint8_t KeyboardBuff[8];
extern uint8_t KB_Value_Change_flag;	

typedef struct{
	char* str;					//¼üÖµ
	uint8_t num;				//ASCII£¿  HID Usage ID
	bool Special_Key;		//ÌØÊâ¼üÖµÊäÈë 
}KB_ASCII_t;

const KB_ASCII_t kb_ASCII[110] = {
	// Ð¡Ð´×ÖÄ¸ a-z
	{"a", 0x04, 0}, {"b", 0x05, 0}, {"c", 0x06, 0}, {"d", 0x07, 0}, {"e", 0x08, 0},
	{"f", 0x09, 0}, {"g", 0x0A, 0}, {"h", 0x0B, 0}, {"i", 0x0C, 0}, {"j", 0x0D, 0},
	{"k", 0x0E, 0}, {"l", 0x0F, 0}, {"m", 0x10, 0}, {"n", 0x11, 0}, {"o", 0x12, 0},
	{"p", 0x13, 0}, {"q", 0x14, 0}, {"r", 0x15, 0}, {"s", 0x16, 0}, {"t", 0x17, 0},
	{"u", 0x18, 0}, {"v", 0x19, 0}, {"w", 0x1A, 0}, {"x", 0x1B, 0}, {"y", 0x1C, 0},
	{"z", 0x1D, 0},
	
	// ´óÐ´×ÖÄ¸ A-Z
	{"A", 0x04, 1}, {"B", 0x05, 1}, {"C", 0x06, 1}, {"D", 0x07, 1}, {"E", 0x08, 1},
	{"F", 0x09, 1}, {"G", 0x0A, 1}, {"H", 0x0B, 1}, {"I", 0x0C, 1}, {"J", 0x0D, 1},
	{"K", 0x0E, 1}, {"L", 0x0F, 1}, {"M", 0x10, 1}, {"N", 0x11, 1}, {"O", 0x12, 1},
	{"P", 0x13, 1}, {"Q", 0x14, 1}, {"R", 0x15, 1}, {"S", 0x16, 1}, {"T", 0x17, 1},
	{"U", 0x18, 1}, {"V", 0x19, 1}, {"W", 0x1A, 1}, {"X", 0x1B, 1}, {"Y", 0x1C, 1},
	{"Z", 0x1D, 1},
	
	// Êý×Ö 0-9
	{"0", 0x27, 0}, {"1", 0x1E, 0}, {"2", 0x1F, 0}, {"3", 0x20, 0}, {"4", 0x21, 0},
	{"5", 0x22, 0}, {"6", 0x23, 0}, {"7", 0x24, 0}, {"8", 0x25, 0}, {"9", 0x26, 0},

	// ·ûºÅ¼ü
	{"!", 0x1E, 1}, {"@", 0x1F, 1}, {"#", 0x20, 1}, {"$", 0x21, 1}, {"%", 0x22, 1},
	{"^", 0x23, 1}, {"&", 0x24, 1}, {"*", 0x25, 1}, {"(", 0x26, 1}, {")", 0x27, 1},
	{"-", 0x2D, 0}, {"_", 0x2D, 1}, {"=", 0x2E, 0}, {"+", 0x2E, 1},
	{"[", 0x2F, 0}, {"{", 0x2F, 1}, {"]", 0x30, 0}, {"}", 0x30, 1},
	{"\\",0x31,0}, {"|",0x31,1}, {";", 0x33,0}, {":", 0x33,1},
	{"'", 0x34,0}, {"\"",0x34,1}, {"`",0x35,0}, {"~",0x35,1},
	{",", 0x36,0}, {"<", 0x36,1}, {".", 0x37,0}, {">", 0x37,1},
	{"/", 0x38,0}, {"?", 0x38,1},
	
	// ¿ØÖÆ¼ü
//	{"\b", 0x2A, 0},   // Backspace
	{"Tab", 0x2B, 0},   // Tab
//	{"\n", 0x28, 0},   // Enter
	{"Esc", 0x29, 0},  // Escape
	{" ", 0x2C, 0},    // Space
	{"Del", 0x4C, 0},  // Delete
	
	// ¹¦ÄÜ¼ü
	{"F1", 0x3A,0}, {"F2", 0x3B,0}, {"F3", 0x3C,0}, {"F4", 0x3D,0}, {"F5", 0x3E,0},
	{"F6", 0x3F,0}, {"F7", 0x40,0}, {"F8", 0x41,0}, {"F9", 0x42,0}, {"F10", 0x43,0},
	{"F11", 0x44,0}, {"F12", 0x45,0},

	// ¼ýÍ·¼ü
//	{"UP", 0x52,0}, {"DOWN", 0x51,0}, {"LEFT", 0x50,0}, {"RIGHT", 0x4F,0},
};

/**********************
 *  STATIC PROTOTYPES
 **********************/
static void lv_keyboard_constructor(const lv_obj_class_t * class_p, lv_obj_t * obj);

static void lv_keyboard_update_map(lv_obj_t * obj);

static void lv_keyboard_update_ctrl_map(lv_obj_t * obj);

/**********************
 *  STATIC VARIABLES
 **********************/
const lv_obj_class_t lv_keyboard_class = {
    .constructor_cb = lv_keyboard_constructor,
    .width_def = LV_PCT(100),
    .height_def = LV_PCT(50),
    .instance_size = sizeof(lv_keyboard_t),
    .editable = 1,
    .base_class = &lv_btnmatrix_class
};

static const char * const default_kb_map_lc[] = {
                                                 "Esc", "F1", "F2", "F3", "F4", "F5", "F6", "F7", "F8", "F9", "F10", "F11", "F12", "Del", "\n",
                                                 "1#", "q", "w", "e", "r", "t", "y", "u", "i", "o", "p", LV_SYMBOL_BACKSPACE, "\n",
                                                 "ABC", "a", "s", "d", "f", "g", "h", "j", "k", "l", LV_SYMBOL_NEW_LINE, "\n",
                                                 "Shift", "z", "x", "c", "v", "b", "n", "m", ".", ",", ":", "\n",
                                                 "Ctrl", "Win", "Alt", " ", LV_SYMBOL_LEFT, LV_SYMBOL_UP, LV_SYMBOL_DOWN, LV_SYMBOL_RIGHT, ""
                                                };

static const lv_btnmatrix_ctrl_t default_kb_ctrl_lc_map[] = {
    LV_KEYBOARD_CTRL_BTN_FLAGS | 5, LV_KB_BTN(4), LV_KB_BTN(4), LV_KB_BTN(4), LV_KB_BTN(4), LV_KB_BTN(4), LV_KB_BTN(4), LV_KB_BTN(4), LV_KB_BTN(4), LV_KB_BTN(4), LV_KB_BTN(4), LV_KB_BTN(4), LV_KB_BTN(4), LV_KEYBOARD_CTRL_BTN_FLAGS | 5,
    LV_KEYBOARD_CTRL_BTN_FLAGS | 5, LV_KB_BTN(4), LV_KB_BTN(4), LV_KB_BTN(4), LV_KB_BTN(4), LV_KB_BTN(4), LV_KB_BTN(4), LV_KB_BTN(4), LV_KB_BTN(4), LV_KB_BTN(4), LV_KB_BTN(4), LV_BTNMATRIX_CTRL_CHECKED | 7,
    LV_KEYBOARD_CTRL_BTN_FLAGS | 6, LV_KB_BTN(3), LV_KB_BTN(3), LV_KB_BTN(3), LV_KB_BTN(3), LV_KB_BTN(3), LV_KB_BTN(3), LV_KB_BTN(3), LV_KB_BTN(3), LV_KB_BTN(3), LV_BTNMATRIX_CTRL_CHECKED | 7,
    LV_KEYBOARD_CTRL_BTN_FLAGS | 2, LV_KB_BTN(1), LV_KB_BTN(1), LV_KB_BTN(1), LV_KB_BTN(1), LV_KB_BTN(1), LV_KB_BTN(1), LV_KB_BTN(1), LV_BTNMATRIX_CTRL_CHECKED | LV_KB_BTN(1), LV_BTNMATRIX_CTRL_CHECKED | LV_KB_BTN(1), LV_BTNMATRIX_CTRL_CHECKED | LV_KB_BTN(1),
    LV_KEYBOARD_CTRL_BTN_FLAGS | 4, LV_KEYBOARD_CTRL_BTN_FLAGS | 4, LV_KEYBOARD_CTRL_BTN_FLAGS | 4, 12, LV_BTNMATRIX_CTRL_CHECKED | 3, LV_BTNMATRIX_CTRL_CHECKED | 3,LV_BTNMATRIX_CTRL_CHECKED | 3,LV_BTNMATRIX_CTRL_CHECKED | 3,
};

static const char * const default_kb_map_uc[] = {
                                                 "Esc", "F1", "F2", "F3", "F4", "F5", "F6", "F7", "F8", "F9", "F10", "F11", "F12", "Del", "\n",
                                                 "1#", "Q", "W", "E", "R", "T", "Y", "U", "I", "O", "P", LV_SYMBOL_BACKSPACE, "\n",
                                                 "abc", "A", "S", "D", "F", "G", "H", "J", "K", "L", LV_SYMBOL_NEW_LINE, "\n",
                                                 "Shift", "Z", "X", "C", "V", "B", "N", "M", ".", ",", ":", "\n",
                                                 "Ctrl", "Win", "Alt", " ", LV_SYMBOL_LEFT, LV_SYMBOL_UP, LV_SYMBOL_DOWN, LV_SYMBOL_RIGHT, ""
                                                };

static const lv_btnmatrix_ctrl_t default_kb_ctrl_uc_map[] = {
    LV_KEYBOARD_CTRL_BTN_FLAGS | 5, LV_KB_BTN(4), LV_KB_BTN(4), LV_KB_BTN(4), LV_KB_BTN(4), LV_KB_BTN(4), LV_KB_BTN(4), LV_KB_BTN(4), LV_KB_BTN(4), LV_KB_BTN(4), LV_KB_BTN(4), LV_KB_BTN(4), LV_KB_BTN(4), LV_KEYBOARD_CTRL_BTN_FLAGS | 5,
    LV_KEYBOARD_CTRL_BTN_FLAGS | 5, LV_KB_BTN(4), LV_KB_BTN(4), LV_KB_BTN(4), LV_KB_BTN(4), LV_KB_BTN(4), LV_KB_BTN(4), LV_KB_BTN(4), LV_KB_BTN(4), LV_KB_BTN(4), LV_KB_BTN(4), LV_BTNMATRIX_CTRL_CHECKED | 7,
    LV_KEYBOARD_CTRL_BTN_FLAGS | 6, LV_KB_BTN(3), LV_KB_BTN(3), LV_KB_BTN(3), LV_KB_BTN(3), LV_KB_BTN(3), LV_KB_BTN(3), LV_KB_BTN(3), LV_KB_BTN(3), LV_KB_BTN(3), LV_BTNMATRIX_CTRL_CHECKED | 7,
    LV_KEYBOARD_CTRL_BTN_FLAGS | 2, LV_KB_BTN(1), LV_KB_BTN(1), LV_KB_BTN(1), LV_KB_BTN(1), LV_KB_BTN(1), LV_KB_BTN(1), LV_KB_BTN(1), LV_BTNMATRIX_CTRL_CHECKED | LV_KB_BTN(1), LV_BTNMATRIX_CTRL_CHECKED | LV_KB_BTN(1), LV_BTNMATRIX_CTRL_CHECKED | LV_KB_BTN(1),
    LV_KEYBOARD_CTRL_BTN_FLAGS | 4, LV_KEYBOARD_CTRL_BTN_FLAGS | 4, LV_KEYBOARD_CTRL_BTN_FLAGS | 4, 12, LV_BTNMATRIX_CTRL_CHECKED | 3, LV_BTNMATRIX_CTRL_CHECKED | 3,LV_BTNMATRIX_CTRL_CHECKED | 3,LV_BTNMATRIX_CTRL_CHECKED | 3,
};

static const char * const default_kb_map_spec[] = {
                                                   "Esc", "F1", "F2", "F3", "F4", "F5", "F6", "F7", "F8", "F9", "F10", "F11", "F12", "Del", "\n",
                                                   "Aa", "1", "2", "3", "4", "5", "6", "7", "8", "9", "0", LV_SYMBOL_BACKSPACE, "\n",
                                                   "Tab", "~", "&", "/", "*", "%", "!", "?", "#", "<", ">", "_", "`", "\n",
                                                   "+", "-", "=", "\\", "@", "$", "(", ")", "{", "}", "[", "]", ";", "\"", "'", "\n",
                                                   "Ctrl", "Win", "Alt", " ", LV_SYMBOL_LEFT, LV_SYMBOL_UP, LV_SYMBOL_DOWN, LV_SYMBOL_RIGHT, ""
                                                  };

static const lv_btnmatrix_ctrl_t default_kb_ctrl_spec_map[] = {
    LV_KEYBOARD_CTRL_BTN_FLAGS | 5, LV_KB_BTN(4), LV_KB_BTN(4), LV_KB_BTN(4), LV_KB_BTN(4), LV_KB_BTN(4), LV_KB_BTN(4), LV_KB_BTN(4), LV_KB_BTN(4), LV_KB_BTN(4), LV_KB_BTN(4), LV_KB_BTN(4), LV_KB_BTN(4), LV_KEYBOARD_CTRL_BTN_FLAGS | 5,
    LV_KEYBOARD_CTRL_BTN_FLAGS | 5, LV_KB_BTN(4), LV_KB_BTN(4), LV_KB_BTN(4), LV_KB_BTN(4), LV_KB_BTN(4), LV_KB_BTN(4), LV_KB_BTN(4), LV_KB_BTN(4), LV_KB_BTN(4), LV_KB_BTN(4), LV_BTNMATRIX_CTRL_CHECKED | 7,
    LV_KEYBOARD_CTRL_BTN_FLAGS | 12, LV_KB_BTN(5), LV_KB_BTN(5), LV_KB_BTN(5), LV_KB_BTN(5), LV_KB_BTN(5), LV_KB_BTN(5), LV_KB_BTN(5), LV_KB_BTN(5), LV_KB_BTN(5), LV_KB_BTN(5), LV_KB_BTN(5), LV_KB_BTN(5),
    LV_KB_BTN(1), LV_KB_BTN(1), LV_KB_BTN(1), LV_KB_BTN(1), LV_KB_BTN(1), LV_KB_BTN(1), LV_KB_BTN(1), LV_KB_BTN(1), LV_KB_BTN(1), LV_KB_BTN(1), LV_KB_BTN(1), LV_KB_BTN(1), LV_KB_BTN(1), LV_KB_BTN(1), LV_KB_BTN(1),
    LV_KEYBOARD_CTRL_BTN_FLAGS | 4, LV_KEYBOARD_CTRL_BTN_FLAGS | 4, LV_KEYBOARD_CTRL_BTN_FLAGS | 4, 12, LV_BTNMATRIX_CTRL_CHECKED | 3, LV_BTNMATRIX_CTRL_CHECKED | 3,LV_BTNMATRIX_CTRL_CHECKED | 3,LV_BTNMATRIX_CTRL_CHECKED | 3,
};

static const char * const default_kb_map_num[] = {"1", "2", "3", LV_SYMBOL_KEYBOARD, "\n",
                                                  "4", "5", "6", LV_SYMBOL_OK, "\n",
                                                  "7", "8", "9", LV_SYMBOL_BACKSPACE, "\n",
                                                  "+/-", "0", ".", LV_SYMBOL_LEFT, LV_SYMBOL_RIGHT, ""
                                                 };

static const lv_btnmatrix_ctrl_t default_kb_ctrl_num_map[] = {
    1, 1, 1, LV_KEYBOARD_CTRL_BTN_FLAGS | 2,
    1, 1, 1, LV_KEYBOARD_CTRL_BTN_FLAGS | 2,
    1, 1, 1, 2,
    1, 1, 1, 1, 1
};

static const char * * kb_map[9] = {
    (const char * *)default_kb_map_lc,
    (const char * *)default_kb_map_uc,
    (const char * *)default_kb_map_spec,
    (const char * *)default_kb_map_num,
    (const char * *)default_kb_map_lc,
    (const char * *)default_kb_map_lc,
    (const char * *)default_kb_map_lc,
    (const char * *)default_kb_map_lc,
    (const char * *)NULL,
};
static const lv_btnmatrix_ctrl_t * kb_ctrl[9] = {
    default_kb_ctrl_lc_map,
    default_kb_ctrl_uc_map,
    default_kb_ctrl_spec_map,
    default_kb_ctrl_num_map,
    default_kb_ctrl_lc_map,
    default_kb_ctrl_lc_map,
    default_kb_ctrl_lc_map,
    default_kb_ctrl_lc_map,
    NULL,
};

/**********************
 *      MACROS
 **********************/

/**********************
 *   GLOBAL FUNCTIONS
 **********************/

/**
 * Create a Keyboard object
 * @param parent pointer to an object, it will be the parent of the new keyboard
 * @return pointer to the created keyboard
 */
lv_obj_t * lv_keyboard_create(lv_obj_t * parent)
{
    LV_LOG_INFO("begin");
    lv_obj_t * obj = lv_obj_class_create_obj(&lv_keyboard_class, parent);
    lv_obj_class_init_obj(obj);
    return obj;
}

/*=====================
 * Setter functions
 *====================*/

/**
 * Assign a Text Area to the Keyboard. The pressed characters will be put there.
 * @param kb pointer to a Keyboard object
 * @param ta pointer to a Text Area object to write there
 */
void lv_keyboard_set_textarea(lv_obj_t * obj, lv_obj_t * ta)
{
    if(ta) {
        LV_ASSERT_OBJ(ta, &lv_textarea_class);
    }

    LV_ASSERT_OBJ(obj, MY_CLASS);
    lv_keyboard_t * keyboard = (lv_keyboard_t *)obj;

    /*Hide the cursor of the old Text area if cursor management is enabled*/
    if(keyboard->ta) {
        lv_obj_clear_state(obj, LV_STATE_FOCUSED);
    }

    keyboard->ta = ta;

    /*Show the cursor of the new Text area if cursor management is enabled*/
    if(keyboard->ta) {
        lv_obj_add_flag(obj, LV_STATE_FOCUSED);
    }
}

/**
 * Set a new a mode (text or number map)
 * @param kb pointer to a Keyboard object
 * @param mode the mode from 'lv_keyboard_mode_t'
 */
void lv_keyboard_set_mode(lv_obj_t * obj, lv_keyboard_mode_t mode)
{
    LV_ASSERT_OBJ(obj, MY_CLASS);
    lv_keyboard_t * keyboard = (lv_keyboard_t *)obj;
    if(keyboard->mode == mode) return;

    keyboard->mode = mode;
    lv_keyboard_update_map(obj);
}

/**
 * Show the button title in a popover when pressed.
 * @param kb pointer to a Keyboard object
 * @param en whether "popovers" mode is enabled
 */
void lv_keyboard_set_popovers(lv_obj_t * obj, bool en)
{
    lv_keyboard_t * keyboard = (lv_keyboard_t *)obj;

    if(keyboard->popovers == en) {
        return;
    }

    keyboard->popovers = en;
    lv_keyboard_update_ctrl_map(obj);
}

/**
 * Set a new map for the keyboard
 * @param kb pointer to a Keyboard object
 * @param mode keyboard map to alter 'lv_keyboard_mode_t'
 * @param map pointer to a string array to describe the map.
 *            See 'lv_btnmatrix_set_map()' for more info.
 */
void lv_keyboard_set_map(lv_obj_t * obj, lv_keyboard_mode_t mode, const char * map[],
                         const lv_btnmatrix_ctrl_t ctrl_map[])
{
    kb_map[mode] = map;
    kb_ctrl[mode] = ctrl_map;
    lv_keyboard_update_map(obj);
}

/*=====================
 * Getter functions
 *====================*/

/**
 * Assign a Text Area to the Keyboard. The pressed characters will be put there.
 * @param kb pointer to a Keyboard object
 * @return pointer to the assigned Text Area object
 */
lv_obj_t * lv_keyboard_get_textarea(const lv_obj_t * obj)
{
    LV_ASSERT_OBJ(obj, MY_CLASS);
    lv_keyboard_t * keyboard = (lv_keyboard_t *)obj;
    return keyboard->ta;
}

/**
 * Set a new a mode (text or number map)
 * @param kb pointer to a Keyboard object
 * @return the current mode from 'lv_keyboard_mode_t'
 */
lv_keyboard_mode_t lv_keyboard_get_mode(const lv_obj_t * obj)
{
    LV_ASSERT_OBJ(obj, MY_CLASS);
    lv_keyboard_t * keyboard = (lv_keyboard_t *)obj;
    return keyboard->mode;
}

/**
 * Tell whether "popovers" mode is enabled or not.
 * @param kb pointer to a Keyboard object
 * @return true: "popovers" mode is enabled; false: disabled
 */
bool lv_btnmatrix_get_popovers(const lv_obj_t * obj)
{
    lv_keyboard_t * keyboard = (lv_keyboard_t *)obj;
    return keyboard->popovers;
}

/*=====================
 * Other functions
 *====================*/

/**
 * Default keyboard event to add characters to the Text area and change the map.
 * If a custom `event_cb` is added to the keyboard this function can be called from it to handle the
 * button clicks
 * @param kb pointer to a keyboard
 * @param event the triggering event
 */
bool Aa = 0;
void lv_keyboard_def_event_cb(lv_event_t * e)
{
    lv_obj_t * obj = lv_event_get_target(e);
    
    LV_ASSERT_OBJ(obj, MY_CLASS);
    lv_keyboard_t * keyboard = (lv_keyboard_t *)obj;
    uint16_t btn_id   = lv_btnmatrix_get_selected_btn(obj);
    if(btn_id == LV_BTNMATRIX_BTN_NONE) return;

    const char * txt = lv_btnmatrix_get_btn_text(obj, lv_btnmatrix_get_selected_btn(obj));
    if(txt == NULL) return;
	
//		KeyboardBuff[2] = 0x04;
//		if(!(KB_Value_Change_flag & 0x10))
//		{
//			KB_Value_Change_flag += 0x10;
//		}

    if(strcmp(txt, "Aa") == 0) {
        if (Aa)
        {
            keyboard->mode = LV_KEYBOARD_MODE_TEXT_UPPER;
            lv_btnmatrix_set_map(obj, kb_map[LV_KEYBOARD_MODE_TEXT_UPPER]);
        }
        else
        {
            keyboard->mode = LV_KEYBOARD_MODE_TEXT_LOWER;
            lv_btnmatrix_set_map(obj, kb_map[LV_KEYBOARD_MODE_TEXT_LOWER]);
        }
        
        lv_keyboard_update_ctrl_map(obj);
        return;
    }
    else if(strcmp(txt, "ABC") == 0) {
        keyboard->mode = LV_KEYBOARD_MODE_TEXT_UPPER;
        lv_btnmatrix_set_map(obj, kb_map[LV_KEYBOARD_MODE_TEXT_UPPER]);
        lv_keyboard_update_ctrl_map(obj);

        Aa = 1;
        return;
    }
    else if (strcmp(txt, "abc") == 0) {
        keyboard->mode = LV_KEYBOARD_MODE_TEXT_LOWER;
        lv_btnmatrix_set_map(obj, kb_map[LV_KEYBOARD_MODE_TEXT_LOWER]);
        lv_keyboard_update_ctrl_map(obj);

        Aa = 0;
        return;
    }
    else if(strcmp(txt, "1#") == 0) {
        keyboard->mode = LV_KEYBOARD_MODE_SPECIAL;
        lv_btnmatrix_set_map(obj, kb_map[LV_KEYBOARD_MODE_SPECIAL]);
        lv_keyboard_update_ctrl_map(obj);
        return;
    }
		else if(strcmp(txt, "Ctrl") == 0)			//Ctrl
		{
			KeyboardBuff[0] = 1;
			if(!(KB_Value_Change_flag & 0x01))
			{
				KB_Value_Change_flag += 0x01;
			}
			return;
		}
		else if(strcmp(txt, "Shift") == 0)			//Shift
		{
			KeyboardBuff[0] = 2;
			if(!(KB_Value_Change_flag & 0x01))
			{
				KB_Value_Change_flag += 0x01;
			}
			return;
		}
		else if(strcmp(txt, "Alt") == 0)			//Alt
		{
			KeyboardBuff[0] = 4;
			if(!(KB_Value_Change_flag & 0x01))
			{
				KB_Value_Change_flag += 0x01;
			}
			return;
		}
		else if(strcmp(txt, LV_SYMBOL_BACKSPACE) == 0)			//»ØÍË¼ü
		{
			KeyboardBuff[2] = 0x2A;
			if(!(KB_Value_Change_flag & 0x10))
			{
				KB_Value_Change_flag += 0x10;
			}
			return;
		}
		else if(strcmp(txt, LV_SYMBOL_NEW_LINE) == 0)			//»Ø³µ¼ü
		{
			KeyboardBuff[2] = 0x28;
			if(!(KB_Value_Change_flag & 0x10))
			{
				KB_Value_Change_flag += 0x10;
			}
			return;
		}
		else if(strcmp(txt, LV_SYMBOL_UP) == 0)			//ÉÏ¼ü
		{
			KeyboardBuff[2] = 0x52;
			if(!(KB_Value_Change_flag & 0x10))
			{
				KB_Value_Change_flag += 0x10;
			}
			return;
		}
		else if(strcmp(txt, LV_SYMBOL_DOWN) == 0)			//ÏÂ¼ü
		{
			KeyboardBuff[2] = 0x51;
			if(!(KB_Value_Change_flag & 0x10))
			{
				KB_Value_Change_flag += 0x10;
			}
			return;
		}
		else if(strcmp(txt, LV_SYMBOL_LEFT) == 0)			//×ó¼ü
		{
			KeyboardBuff[2] = 0x50;
			if(!(KB_Value_Change_flag & 0x10))
			{
				KB_Value_Change_flag += 0x10;
			}
			return;
		}
		else if(strcmp(txt, LV_SYMBOL_RIGHT) == 0)			//ÓÒ¼ü
		{
			KeyboardBuff[2] = 0x4F;
			if(!(KB_Value_Change_flag & 0x10))
			{
				KB_Value_Change_flag += 0x10;
			}
			return;
		}
		else
		{
			uint8_t cnt;
			for(cnt = 0; cnt < 110; cnt++)
			{
				if(strcmp(txt, kb_ASCII[cnt].str) == 0)
				{
					KeyboardBuff[2] = kb_ASCII[cnt].num;
					if(!(KB_Value_Change_flag & 0x10))
					{
						KB_Value_Change_flag += 0x10;
					}
					
					if(kb_ASCII[cnt].Special_Key)
					{
						KeyboardBuff[0] = 0x02;
						if(!(KB_Value_Change_flag & 0x01))
						{
							KB_Value_Change_flag += 0x01;
						}
					}
				}
			}
		}
		
		/*
    else if(strcmp(txt, LV_SYMBOL_CLOSE) == 0 || strcmp(txt, LV_SYMBOL_KEYBOARD) == 0) {
        lv_res_t res = lv_event_send(obj, LV_EVENT_CANCEL, NULL);
        if(res != LV_RES_OK) return;

        if(keyboard->ta) {
            res = lv_event_send(keyboard->ta, LV_EVENT_CANCEL, NULL);
            if(res != LV_RES_OK) return;
        }
        return;
    }
    else if(strcmp(txt, LV_SYMBOL_OK) == 0) {
        lv_res_t res = lv_event_send(obj, LV_EVENT_READY, NULL);
        if(res != LV_RES_OK) return;

        if(keyboard->ta) {
            res = lv_event_send(keyboard->ta, LV_EVENT_READY, NULL);
            if(res != LV_RES_OK) return;
        }
        return;
    }
		*/
		
    /*Add the characters to the text area if set*/
		
		/*
    if(keyboard->ta == NULL) return;

    if(strcmp(txt, "Enter") == 0 || strcmp(txt, LV_SYMBOL_NEW_LINE) == 0) {
        lv_textarea_add_char(keyboard->ta, '\n');
        if(lv_textarea_get_one_line(keyboard->ta)) {
            lv_res_t res = lv_event_send(keyboard->ta, LV_EVENT_READY, NULL);
            if(res != LV_RES_OK) return;
        }
    }
    else if(strcmp(txt, LV_SYMBOL_LEFT) == 0) {
        lv_textarea_cursor_left(keyboard->ta);
    }
    else if(strcmp(txt, LV_SYMBOL_RIGHT) == 0) {
        lv_textarea_cursor_right(keyboard->ta);
    }
    else if(strcmp(txt, LV_SYMBOL_BACKSPACE) == 0) {
        lv_textarea_del_char(keyboard->ta);
    }
    else if(strcmp(txt, "+/-") == 0) {
        uint16_t cur        = lv_textarea_get_cursor_pos(keyboard->ta);
        const char * ta_txt = lv_textarea_get_text(keyboard->ta);
        if(ta_txt[0] == '-') {
            lv_textarea_set_cursor_pos(keyboard->ta, 1);
            lv_textarea_del_char(keyboard->ta);
            lv_textarea_add_char(keyboard->ta, '+');
            lv_textarea_set_cursor_pos(keyboard->ta, cur);
        }
        else if(ta_txt[0] == '+') {
            lv_textarea_set_cursor_pos(keyboard->ta, 1);
            lv_textarea_del_char(keyboard->ta);
            lv_textarea_add_char(keyboard->ta, '-');
            lv_textarea_set_cursor_pos(keyboard->ta, cur);
        }
        else {
            lv_textarea_set_cursor_pos(keyboard->ta, 0);
            lv_textarea_add_char(keyboard->ta, '-');
            lv_textarea_set_cursor_pos(keyboard->ta, cur + 1);
        }
    }
    else {
        lv_textarea_add_text(keyboard->ta, txt);
    }
		*/
}

/**********************
 *   STATIC FUNCTIONS
 **********************/

static void lv_keyboard_constructor(const lv_obj_class_t * class_p, lv_obj_t * obj)
{
    LV_UNUSED(class_p);
    lv_obj_clear_flag(obj, LV_OBJ_FLAG_CLICK_FOCUSABLE);

    lv_keyboard_t * keyboard = (lv_keyboard_t *)obj;
    keyboard->ta         = NULL;
    keyboard->mode       = LV_KEYBOARD_MODE_TEXT_LOWER;
    keyboard->popovers   = 0;

    lv_obj_align(obj, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_add_event_cb(obj, lv_keyboard_def_event_cb, LV_EVENT_VALUE_CHANGED, NULL);
    lv_obj_set_style_base_dir(obj, LV_BASE_DIR_LTR, 0);

    lv_keyboard_update_map(obj);
}

/**
 * Update the key and control map for the current mode
 * @param obj pointer to a keyboard object
 */
static void lv_keyboard_update_map(lv_obj_t * obj)
{
    lv_keyboard_t * keyboard = (lv_keyboard_t *)obj;
    lv_btnmatrix_set_map(obj, kb_map[keyboard->mode]);
    lv_keyboard_update_ctrl_map(obj);
}

/**
 * Update the control map for the current mode
 * @param obj pointer to a keyboard object
 */
static void lv_keyboard_update_ctrl_map(lv_obj_t * obj)
{
    lv_keyboard_t * keyboard = (lv_keyboard_t *)obj;

    if(keyboard->popovers) {
        /*Apply the current control map (already includes LV_BTNMATRIX_CTRL_POPOVER flags)*/
        lv_btnmatrix_set_ctrl_map(obj, kb_ctrl[keyboard->mode]);
    }
    else {
        /*Make a copy of the current control map*/
        lv_btnmatrix_t * btnm = (lv_btnmatrix_t *)obj;
        lv_btnmatrix_ctrl_t * ctrl_map = lv_mem_alloc(btnm->btn_cnt * sizeof(lv_btnmatrix_ctrl_t));
        lv_memcpy(ctrl_map, kb_ctrl[keyboard->mode], sizeof(lv_btnmatrix_ctrl_t) * btnm->btn_cnt);

        /*Remove all LV_BTNMATRIX_CTRL_POPOVER flags*/
        for(uint16_t i = 0; i < btnm->btn_cnt; i++) {
            ctrl_map[i] &= (~LV_BTNMATRIX_CTRL_POPOVER);
        }

        /*Apply new control map and clean up*/
        lv_btnmatrix_set_ctrl_map(obj, ctrl_map);
        lv_mem_free(ctrl_map);
    }
}

#endif  /*LV_USE_KEYBOARD*/
