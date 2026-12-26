#include "App_bootloader.h"

#if bootloader2

uint8_t App_Upadte_Status = 0;
// 检查更新
void App_BootLoader_Check_Update(void)
{
    uint8_t data[3] = {0};
    Int_M24C02_read_bytes(CHECK_UPDATE_ADDR, data, 3);

    uint16_t key = (data[1] << 8) | data[2];
    if (key != CHECK_KEY)
    {
        data[0] = BOOT_NO_UPDATE;
        data[1] = (uint8_t)(CHECK_KEY >> 8);
        data[2] = (uint8_t)CHECK_KEY;
        Int_M24C02_write_bytes(CHECK_UPDATE_ADDR, data, 3);
    }
    else
    {
        App_Upadte_Status = data[0];
    }
}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == KEY1_Pin)
    {
        App_Upadte_Status = BOOT_RESET;
    }
}

void App_BootLoader_Check_Default(void)
{
    HAL_Delay(3000);
}

uint8_t meta_app_buff[9] = {0};
uint32_t app_start_addr = 0;
uint32_t app_size = 0;
uint8_t flash_data_buff[2049] = {0};

static void App_BootLoader_Check_meta_Data(void)
{
    Int_W25Q32_Read_Data(META_APP_BLOCK, META_APP_SECTOR, META_APP_PAGE, META_APP_ADDR, meta_app_buff, 8);

    app_start_addr = meta_app_buff[0] | meta_app_buff[1] << 8 | meta_app_buff[2] << 16 | meta_app_buff[3] << 24;
    app_size = meta_app_buff[4] | meta_app_buff[5] << 8 | meta_app_buff[6] << 16 | meta_app_buff[7] << 24;

    if (app_start_addr < APP_START_ADDR_MIN)
    {
        printf("app start error\n");
        return;
    }
    if (app_size < APP_SIZE_MIN || app_size > APP_SIZE_MAX)
    {
        printf("app size error\n");
        return;
    }

    Int_W25Q32_Read_Data_With_32addr(app_start_addr, meta_app_buff, 8);
    uint32_t app_stack_ptr = meta_app_buff[0] | meta_app_buff[1] << 8 | meta_app_buff[2] << 16 | meta_app_buff[3] << 24;
    uint32_t app_reset_handler = meta_app_buff[4] | meta_app_buff[5] << 8 | meta_app_buff[6] << 16 | meta_app_buff[7] << 24;

    if ((app_stack_ptr & 0xFFFF0000) != STACK_ADDR)
    {
        printf("app_stack_ptr error\r\n");
        return;
    }

    if (app_reset_handler < APP_START || app_reset_handler > APP_START + APP_SIZE_MAX)
    {
        printf("app_reset_handler error\r\n");
        return;
    }
}

static void App_flash_erase(uint8_t pages)
{
   
    FLASH_EraseInitTypeDef eraseInitStruct;
    eraseInitStruct.TypeErase = FLASH_TYPEERASE_PAGES;
    eraseInitStruct.PageAddress = APP_START;
    eraseInitStruct.NbPages = pages;
    eraseInitStruct.Banks = FLASH_BANK_1;
    uint32_t pasge_error = 0;
    HAL_FLASHEx_Erase(&eraseInitStruct, &pasge_error);
    
}

static void App_BootLoader_Write_app_Flash(void)
{

    App_BootLoader_Check_meta_Data();

    HAL_FLASH_Unlock();
    App_flash_erase((app_size / FLASH_PAGE_SIZE) + 1);

    uint32_t app_size_left = app_size;
    uint32_t write_data_size = 0;
    uint16_t data_temp = 0;

    while(app_size_left >= FLASH_PAGE_SIZE)
    {
        write_data_size = app_size - app_size_left;
        Int_W25Q32_Read_Data_With_32addr(app_start_addr + write_data_size, flash_data_buff, FLASH_PAGE_SIZE);
        app_size_left -= FLASH_PAGE_SIZE;
        for(uint16_t i = 0; i < FLASH_PAGE_SIZE; i+=2)
        {
            if(i + 1 < FLASH_PAGE_SIZE)
            {
                data_temp = flash_data_buff[i] | flash_data_buff[i + 1] << 8;
                HAL_FLASH_Program(FLASH_TYPEPROGRAM_HALFWORD, APP_START + write_data_size + i, data_temp);
            }
        }
    }

    if(app_size_left > 0)
    {
        write_data_size = app_size - app_size_left;
        Int_W25Q32_Read_Data_With_32addr(app_start_addr + write_data_size, flash_data_buff, app_size_left);
        for(uint16_t i = 0; i < app_size_left; i+=2)
        {
            if(i + 1 < app_size_left)
            {
                data_temp = flash_data_buff[i] | flash_data_buff[i + 1] << 8;
                HAL_FLASH_Program(FLASH_TYPEPROGRAM_HALFWORD, APP_START + write_data_size + i, data_temp);
            }
        }
    }
    printf("write flash done\n");

    HAL_FLASH_Lock();
}

void App_BootLoader_Update(void)
{
    if (App_Upadte_Status == BOOT_UPDATE)
    {
        Int_M24C02_write_byte(CHECK_UPDATE_ADDR, BOOT_NO_UPDATE);
        printf("update\n");
        App_BootLoader_Write_app_Flash();
    }
    else if (App_Upadte_Status == BOOT_NO_UPDATE)
    {
        printf("no update\n");
    }
    else if (App_Upadte_Status == BOOT_RESET)
    {
        printf("reset\n");
    }
}

void App_BootLoader_Jump_app(void)
{
    if (App_Upadte_Status == BOOT_RESET)
    {
        Int_BootLoader_jump_to_app(RESET_START);
    }
    else
    {
        Int_BootLoader_jump_to_app(APP_START);
    }
}

#elif bootloader1

uint8_t app_rec_start_buff[64] = {0};
uint16_t app_rec_start_len = 0;
uint16_t app_rec_total_len = 0;

BootLoader_Status bootloader_status = BOOTLOADER_STATUS_INIT;

extern uint32_t last_rec_time;
extern uint16_t uart_rec_full_len;
uint8_t flag = 0;

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == KEY1_Pin)
    {
        flag = 1;
    }
}

void App_BootLoader_Init(void)
{
    printf("bootloader start\n");
    printf("wait user send data\n");
    printf("send 'start:len' to start\n");

    bootloader_status = BOOTLOADER_STATUS_INIT;
}

void App_BootLoader_Run(void)
{
    HAL_UARTEx_ReceiveToIdle(&huart1, app_rec_start_buff, 64, &app_rec_start_len, 0xffffffff);

    if (app_rec_start_len > 0)
    {
        char *start_str = strstr((char *)app_rec_start_buff, "start:");
        if (start_str != NULL)
        {
            app_rec_total_len = atoi((char *)start_str + 6);
            if (app_rec_total_len > 0)
            {
                printf("app_rec_total_len = %d\n", app_rec_total_len);
                bootloader_status = BOOTLOADER_STATUS_RUN;
            }
            else
            {
                printf("len error\n");
            }
        }
        else
        {
            printf("send 'start:len' to start\n");
        }
    }
}

void App_BootLoader_rec_Data(void)
{
    if ((HAL_GetTick() - last_rec_time > 2000) && last_rec_time != 0)
    {
        bootloader_status = BOOTLOADER_STATUS_CHECK_DATA;
    }

    if (flag == 1)
    {
        bootloader_status = BOOTLOADER_STATUS_CHECK_DATA;
    }
}

uint8_t App_BootLoader_Check_Data(void)
{
    if (uart_rec_full_len == app_rec_total_len)
    {
        printf("app data check ok\n");
        bootloader_status = BOOTLOADER_STATUS_JUMP_APP;
        return 0;
    }
    else
    {
        printf("app data check error or timeout\n");
    }
    return 1;
}

uint8_t App_BootLoader_jump_app(void)
{
    printf("jump app\n");
    uint8_t ret = Int_BootLoader_jump_to_app();
    return ret;
}

void App_BootLoader_Work(void)
{
    switch (bootloader_status)
    {
    case BOOTLOADER_STATUS_INIT:
        App_BootLoader_Run();
        break;

    case BOOTLOADER_STATUS_RUN:
        Int_BootLoader_erase_flash(APP_START_ADDR, 10);
        printf("erase flash ok\n");
        printf("ready to rec app data\n");
        bootloader_status = BOOTLOADER_STATUS_REC_DATA;
        flag = 0;
        Int_BootLoader_rec_app();
        break;

    case BOOTLOADER_STATUS_REC_DATA:
        App_BootLoader_rec_Data();
        break;

    case BOOTLOADER_STATUS_CHECK_DATA:
        if (App_BootLoader_Check_Data())
        {
            printf("app data check error, system reset\n");
            NVIC_SystemReset();
        }
        break;

    case BOOTLOADER_STATUS_JUMP_APP:
        if (App_BootLoader_jump_app())
        {
            printf("jump app error, system reset\n");
            NVIC_SystemReset();
        }
        break;

    default:
        break;
    }
}

#endif
