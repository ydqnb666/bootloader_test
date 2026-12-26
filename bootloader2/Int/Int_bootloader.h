#ifndef __INT_BOOTLOADER_H__
#define __INT_BOOTLOADER_H__ 

#include "usart.h"
#include "string.h"
#include "stdlib.h"

#define bootloader2 1
#define bootloader1 0

#define BOOTLOADER_UART_BUFF_LEN 512
#define RESET_START 0x08004000
#define APP_START 0x08008000
#define APP_END_ADDR 0x08080000
#define STACK_ADDR 0x20000000

#define APP_START_ADDR 0x08080000

void Int_BootLoader_rec_app(void);

uint8_t Int_BootLoader_jump_to_app(uint32_t app_addr);

void Int_BootLoader_erase_flash(uint32_t page_addr, uint16_t pages);


#endif
