#ifndef __APP_BOOTLOADER_H__
#define __APP_BOOTLOADER_H__ 

#define bootloader2 1
#define bootloader1 0

#if bootloader2

#include "Int_m24c02.h"
#include "usart.h"
#include "Int_bootloader.h"
#include "Int_W25Q32.h"
// 添加校验密钥
#define CHECK_KEY_ADDR 0x11
#define CHECK_KEY 0x5566
// 存储更新状态的位置
#define CHECK_UPDATE_ADDR 0x10
// 更新状态的值
#define BOOT_UPDATE 0x01
#define BOOT_NO_UPDATE 0x02
#define BOOT_RESET 0x03

#define META_APP_ADDR 0x00
#define META_APP_BLOCK 0x00
#define META_APP_SECTOR 0x00
#define META_APP_PAGE 0x00

#define APP_START_ADDR_MIN 0x001000
#define APP_SIZE_MIN 500
#define APP_SIZE_MAX 0x78000



void App_BootLoader_Check_Update(void);

void App_BootLoader_Check_Default(void);

void App_BootLoader_Update(void);

void App_BootLoader_Jump_app(void);

#elif bootloader1
#include "Int_bootloader.h"
#include "main.h"

typedef enum
{
    BOOTLOADER_STATUS_INIT = 0,
    BOOTLOADER_STATUS_RUN,
    BOOTLOADER_STATUS_REC_DATA,
    BOOTLOADER_STATUS_CHECK_DATA,
    BOOTLOADER_STATUS_JUMP_APP, 
}BootLoader_Status;

void App_BootLoader_Init(void);

void App_BootLoader_Run(void);

void App_BootLoader_rec_Data(void);

uint8_t App_BootLoader_Check_Data(void);

uint8_t App_BootLoader_jump_app(void);

void App_BootLoader_Work(void);

#endif

#endif
