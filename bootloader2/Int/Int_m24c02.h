#ifndef __INT_M24C02_H__
#define __INT_M24C02_H__ 

#include "i2c.h"

#define M24C02_ADDR 0xA0
#define M24C02_ADDR_R 0xA1

#define M24C02_ADDR_SIZE 8
#define M24C02_PAGE_SIZE 16


uint8_t Int_M24C02_read_byte(uint16_t byte_addr);

void Int_M24C02_write_byte(uint16_t byte_addr, uint8_t data);

void Int_M24C02_read_bytes(uint16_t byte_addr, uint8_t *data, uint8_t len);

void Int_M24C02_write_bytes(uint16_t byte_addr, uint8_t *data, uint8_t len);

#endif

