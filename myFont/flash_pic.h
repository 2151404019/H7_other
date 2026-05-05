#ifndef __FLASH_PIC_H
#define __FLASH_PIC_H

extern lv_img_dsc_t Desptop_pic;

void read_flash_image(const uint32_t image_start_address, uint8_t *data, const uint32_t image_size);

#endif