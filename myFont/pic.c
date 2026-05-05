#include "lvgl.h"

#include "W25Qxx.h"
#include "W25Qxx_Data_Addr.h"

#include "flash_pic.h"

lv_img_dsc_t Desptop_pic = {
  .header.cf = LV_IMG_CF_INDEXED_8BIT,
  .header.always_zero = 0,
  .header.reserved = 0,
  .header.w = 320,
  .header.h = 480,
  .data_size = 154624,
//  .data = Desptop_pic_map,
};

void read_flash_image(const uint32_t image_start_address, uint8_t *data, const uint32_t image_size)
{
	QSPI_ReadBuffer(data, PIC_ADDR + 4 + image_start_address, image_size);
}