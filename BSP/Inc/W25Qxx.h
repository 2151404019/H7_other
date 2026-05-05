#ifndef __W25Qxx_H
#define __W25Qxx_H

/* W25Qxx基本信息 */
#define QSPI_FLASH_SIZE												24                      /* Flash大小，2^24 = 16MB*/
#define QSPI_SECTOR_SIZE											(4 * 1024)              /* 扇区大小，4KB */
#define QSPI_PAGE_SIZE												256        				/* 页大小，256字节 */
#define QSPI_END_ADDR													(1 << QSPI_FLASH_SIZE)  /* 末尾地址 */
#define QSPI_FLASH_SIZES											16*1024*1024            /* Flash大小，2^24 = 32MB*/

/* W25Qxx相关命令 */
#define WRITE_ENABLE_CMD											0x06				/* 写使能指令 */  
#define READ_ID_CMD2													0x9F				/* 读取ID命令 */  
#define READ_STATUS_REG_CMD										0x05				/* 读取状态命令 */ 
#define BULK_ERASE_CMD												0xC7				/* 整个芯片擦除命令 */ 

/* W25Qxx	读写擦 */
#define SECTOR_ERASE_4KB											0x20				/* 24bit地址扇区擦除指令, 4KB */
#define BLOCK_ERASE_32KB											0x52				/* 24bit地址块擦除指令, 32KB */
#define BLOCK_ERASE_64KB											0xD8				/* 24bit地址块擦除指令, 64KB */

#define QUAD_INPUT_PAGE_PROG									0x32				/* 24bit地址的4线快速写入命令 */
#define QUAD_INOUT_FAST_READ									0xEB				/* 24bit地址的4线快速读取命令 */

/* W25Q256	读写擦 */
#define SUBSECTOR_ERASE_4_BYTE_ADDR_CMD				0x21    		/* 32bit地址扇区擦除指令, 4KB */
#define QUAD_IN_FAST_PROG_4_BYTE_ADDR_CMD			0x34    		/* 32bit地址的4线快速写入命令 */
#define QUAD_INOUT_FAST_READ_4_BYTE_ADDR_CMD	0xEC    		/* 32bit地址的4线快速读取命令 */

void W25Qxx_Init();
uint32_t W25Qxx_ReadID();
void QSPI_EraseSector(uint32_t _uiSectorAddr);
void QSPI_EraseChip();
uint8_t QSPI_WriteBuffer(uint8_t *_pBuf, uint32_t _uiWriteAddr, uint16_t _usWriteSize);
void QSPI_ReadBuffer(uint8_t *_pBuf, uint32_t _uiReadAddr, uint32_t _uiSize);
void QSPI_MemoryMapped();

uint8_t W25Qxx_ReadReg(uint8_t sta);

#endif