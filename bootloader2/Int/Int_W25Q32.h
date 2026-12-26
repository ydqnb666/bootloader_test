#ifndef INT_W25Q32_H
#define INT_W25Q32_H

#include "spi.h"

#define W25Q32_READ_ID 0x9F
#define W25Q32_READ_STATUS_REG 0x05
#define W25Q32_READ_DATA 0x03
#define W25Q32_WRITE_ENABLE 0x06
#define W25Q32_WRITE_DISABLE 0x04
#define W25Q32_WRITE_DATA 0x02
#define W25Q32_SECTOR_ERASE 0x20

void Int_W25Q32_Start(void);

void Int_W25Q32_Stop(void);

void Int_W25Q32_Write_Byte(uint8_t data);

uint8_t Int_W25Q32_Read_Byte(void);

void Int_W25Q32_Read_Id(uint8_t *mf_id, uint16_t *dev_id);

void Int_W25Q32_Read_Data(uint8_t block, uint8_t sector, uint8_t page, uint8_t addr, uint8_t *data, uint16_t len);

void Int_W25Q32_Write_Data(uint8_t block, uint8_t sector, uint8_t page, uint8_t addr, uint8_t *data, uint16_t len);

void Int_W25Q32_Erase_Sector(uint8_t block,uint8_t sector);

void Int_W25Q32_Read_Data_With_32addr(uint32_t addr, uint8_t *data, uint16_t len);

#endif


