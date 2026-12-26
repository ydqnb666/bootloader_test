#include "Int_W25Q32.h"

void Int_W25Q32_Start(void)
{
    HAL_GPIO_WritePin(W25Q32_CS_GPIO_Port, W25Q32_CS_Pin, GPIO_PIN_RESET);
}

void Int_W25Q32_Stop(void)
{
    HAL_GPIO_WritePin(W25Q32_CS_GPIO_Port, W25Q32_CS_Pin, GPIO_PIN_SET);
}

void Int_W25Q32_Write_Byte(uint8_t data)
{
    HAL_SPI_Transmit(&hspi1, &data, 1, 1000);
}

uint8_t Int_W25Q32_Read_Byte(void)
{
    uint8_t data;
    HAL_SPI_Receive(&hspi1, &data, 1, 1000);
    return data;
}

void Int_W25Q32_Read_Id(uint8_t *mf_id, uint16_t *dev_id)
{
    Int_W25Q32_Start();

    Int_W25Q32_Write_Byte(W25Q32_READ_ID);

    *mf_id = Int_W25Q32_Read_Byte();

    *dev_id = Int_W25Q32_Read_Byte() << 8 | Int_W25Q32_Read_Byte();

    Int_W25Q32_Stop();
}

static void Int_W25Q32_Wait_Busy(void)
{
    Int_W25Q32_Start();

    // while (1)
    // {
    //     Int_W25Q32_Write_Byte(W25Q32_READ_STATUS_REG);
    //     uint8_t status = Int_W25Q32_Read_Byte();
    //     if ((status & 0x01) == 0)
    //     {
    //         break;
    //     }
    // }

    Int_W25Q32_Write_Byte(W25Q32_READ_STATUS_REG);
    while (Int_W25Q32_Read_Byte() & 0x01)
    {
    }

    Int_W25Q32_Stop();
}


// 3FFFFF 共22位   3F F F FF 分别是块 扇区 页码 地址  有64块 每块16个扇区 每个扇区16个页 每页256字节
void Int_W25Q32_Read_Data(uint8_t block, uint8_t sector, uint8_t page, uint8_t addr, uint8_t *data, uint16_t len)
{
    Int_W25Q32_Wait_Busy();

    Int_W25Q32_Start();

    Int_W25Q32_Write_Byte(W25Q32_READ_DATA);

    uint32_t addr_22 = (block << 16) | (sector << 12) | (page << 8) | addr;
    Int_W25Q32_Write_Byte(addr_22 >> 16);
    Int_W25Q32_Write_Byte(addr_22 >> 8);
    Int_W25Q32_Write_Byte(addr_22);

    for(uint16_t i = 0; i < len; i++)
    {
        data[i] = Int_W25Q32_Read_Byte();
    }

    Int_W25Q32_Stop();
}


void Int_W25Q32_Read_Data_With_32addr(uint32_t addr, uint8_t *data, uint16_t len)
{
    Int_W25Q32_Wait_Busy();

    Int_W25Q32_Start();

    Int_W25Q32_Write_Byte(W25Q32_READ_DATA);

    Int_W25Q32_Write_Byte((addr >> 16) & 0xFF);
    Int_W25Q32_Write_Byte((addr >> 8) & 0xFF);
    Int_W25Q32_Write_Byte(addr & 0xFF);

    for(uint16_t i = 0; i < len; i++)
    {
        data[i] = Int_W25Q32_Read_Byte();
    }

    Int_W25Q32_Stop();
}


static void Int_W25Q32_Write_Enable(void)
{
    Int_W25Q32_Start();
    Int_W25Q32_Write_Byte(W25Q32_WRITE_ENABLE);
    Int_W25Q32_Stop();
}

static void Int_W25Q32_Write_Disable(void)
{
    Int_W25Q32_Start();
    Int_W25Q32_Write_Byte(W25Q32_WRITE_DISABLE);
    Int_W25Q32_Stop();
}

void Int_W25Q32_Write_Data(uint8_t block, uint8_t sector, uint8_t page, uint8_t addr, uint8_t *data, uint16_t len)
{
    Int_W25Q32_Wait_Busy();
    Int_W25Q32_Write_Enable();
    Int_W25Q32_Start();
    Int_W25Q32_Write_Byte(W25Q32_WRITE_DATA);
    uint32_t addr_22 = (block << 16) | (sector << 12) | (page << 8) | addr;
    Int_W25Q32_Write_Byte(addr_22 >> 16);
    Int_W25Q32_Write_Byte(addr_22 >> 8);
    Int_W25Q32_Write_Byte(addr_22);

    for(uint16_t i = 0; i < len; i++)
    {
        Int_W25Q32_Write_Byte(data[i]);
    }
    Int_W25Q32_Stop();
    Int_W25Q32_Write_Disable();
}


void Int_W25Q32_Erase_Sector(uint8_t block, uint8_t sector)
{
    Int_W25Q32_Wait_Busy();
    Int_W25Q32_Write_Enable();
    Int_W25Q32_Start();
    Int_W25Q32_Write_Byte(W25Q32_SECTOR_ERASE);
    uint32_t addr_22 = (block << 16) | (sector << 12);
    Int_W25Q32_Write_Byte(addr_22 >> 16);
    Int_W25Q32_Write_Byte(addr_22 >> 8);
    Int_W25Q32_Write_Byte(addr_22);
    Int_W25Q32_Stop();
    Int_W25Q32_Write_Disable();
}
