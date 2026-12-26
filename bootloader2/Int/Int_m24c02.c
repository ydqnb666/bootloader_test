#include "Int_m24c02.h"

uint8_t Int_M24C02_read_byte(uint16_t byte_addr)
{
    uint8_t data;

    HAL_I2C_Mem_Read(&hi2c2, M24C02_ADDR_R, byte_addr, I2C_MEMADD_SIZE_8BIT, &data, 1, 1000);

    return data;
}

void Int_M24C02_write_byte(uint16_t byte_addr, uint8_t data)
{
    HAL_I2C_Mem_Write(&hi2c2, M24C02_ADDR, byte_addr, I2C_MEMADD_SIZE_8BIT, &data, 1, 1000);
}

void Int_M24C02_read_bytes(uint16_t byte_addr, uint8_t *data, uint8_t len)
{
    HAL_I2C_Mem_Read(&hi2c2, M24C02_ADDR_R, byte_addr, I2C_MEMADD_SIZE_8BIT, data, len, 1000);
}

void Int_M24C02_write_bytes(uint16_t byte_addr, uint8_t *data, uint8_t len)
{
    if((data == NULL) || (len == 0))    return;
    if(byte_addr + len > 256)           return;

    uint8_t written = 0;
    while(written < len)
    {
        uint8_t page_left = 16 - ((byte_addr + written) % 16);
        uint8_t to_write = ((len - written) < page_left) ? (len - written) : page_left;

        HAL_I2C_Mem_Write(&hi2c2, M24C02_ADDR, byte_addr + written, I2C_MEMADD_SIZE_8BIT, data + written, to_write, 1000);
        written += to_write;
        HAL_Delay(6);
    }
    
}
