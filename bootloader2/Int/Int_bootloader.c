#include "Int_bootloader.h"

#if bootloader1
uint8_t uart_rec_buff[BOOTLOADER_UART_BUFF_LEN] = {0};
uint16_t uart_rec_len = 0;
uint16_t uart_rec_full_len = 0;

uint32_t flash_write_offset = 0;

uint8_t last_byte = 0;
uint8_t last_byte_flag = 0;

uint32_t last_rec_time = 0;

static void Int_flash_erase(void)
{
    uint8_t is_erase = 0;
    uint32_t page_addr = 0;
    for (uint16_t i = 0; i < uart_rec_len; i++)
    {
        uint8_t data = *(volatile uint8_t *)(APP_START_ADDR + flash_write_offset + i);
        if (data != 0xff)
        {
            is_erase = 1;
            // page_addr = (APP_START_ADDR + flash_write_offset + i) & 0xfffff000;//FLASH_PAGE_SIZE
            page_addr = (APP_START_ADDR + flash_write_offset + i) -
                        (APP_START_ADDR + flash_write_offset + i) % FLASH_PAGE_SIZE;
            break;
        }
    }

    if (is_erase)
    {
        is_erase = 0;
        FLASH_EraseInitTypeDef eraseInitStruct;
        eraseInitStruct.TypeErase = FLASH_TYPEERASE_PAGES;
        eraseInitStruct.PageAddress = page_addr;
        eraseInitStruct.NbPages = 1;
        eraseInitStruct.Banks = FLASH_BANK_1;
        uint32_t pasge_error = 0;
        HAL_FLASHEx_Erase(&eraseInitStruct, &pasge_error);
    }
}

static void Int_flash_write_with_last(void)
{
    for (uint16_t i = 0; i < uart_rec_len; i += 2)
    {
        uint16_t data16;
        uint32_t flash_addr = APP_START_ADDR + flash_write_offset + i;
        if (i == 0)
        {
            data16 = last_byte | (uart_rec_buff[i] << 8);
        }
        else
        {
            data16 = uart_rec_buff[i - 1] | (uart_rec_buff[i] << 8);
        }
        HAL_FLASH_Program(FLASH_TYPEPROGRAM_HALFWORD, flash_addr, data16);
    }
}

static void Int_flash_write_no_last(void)
{
    for (uint16_t i = 0; i < uart_rec_len; i += 2)
    {
        uint16_t data16;
        uint32_t flash_addr = APP_START_ADDR + flash_write_offset + i;
        if (i + 1 < uart_rec_len)
        {
            data16 = uart_rec_buff[i] | (uart_rec_buff[i + 1] << 8);
            HAL_FLASH_Program(FLASH_TYPEPROGRAM_HALFWORD, flash_addr, data16);
        }
    }
}

static void Int_flash_write_halfword(void)
{
    if ((uart_rec_len + last_byte_flag) % 2 == 0)
    {
        if (last_byte_flag)
        {
            Int_flash_write_with_last();

            flash_write_offset = flash_write_offset + uart_rec_len + 1;
        }
        else
        {
            Int_flash_write_no_last();

            flash_write_offset += uart_rec_len;
        }
        last_byte_flag = 0;
    }
    else
    {
        if (last_byte_flag)
        {
            Int_flash_write_with_last();

            last_byte = uart_rec_buff[uart_rec_len - 1];
            flash_write_offset += uart_rec_len;
        }
        else
        {
            Int_flash_write_no_last();

            last_byte = uart_rec_buff[uart_rec_len - 1];
            flash_write_offset += uart_rec_len - 1;
        }
        last_byte_flag = 1;
    }
}

void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{
    if (huart->Instance == USART1)
    {
        last_rec_time = HAL_GetTick();

        uart_rec_len = Size;
        uart_rec_full_len += uart_rec_len;
        // printf("uart_rec_full_len = %d\r\n", uart_rec_full_len);

        HAL_FLASH_Unlock();

        Int_flash_erase();

        Int_flash_write_halfword();

        HAL_FLASH_Lock();

        memset(uart_rec_buff, 0, BOOTLOADER_UART_BUFF_LEN);

        __HAL_UART_CLEAR_OREFLAG(&huart1);
        __HAL_UART_CLEAR_IDLEFLAG(&huart1);
        HAL_UARTEx_ReceiveToIdle_IT(&huart1, uart_rec_buff, BOOTLOADER_UART_BUFF_LEN);
    }
}

void Int_BootLoader_rec_app(void)
{
    __HAL_UART_CLEAR_OREFLAG(&huart1);
    __HAL_UART_CLEAR_IDLEFLAG(&huart1);

    HAL_UARTEx_ReceiveToIdle_IT(&huart1, uart_rec_buff, BOOTLOADER_UART_BUFF_LEN);
}


void Int_BootLoader_erase_flash(uint32_t page_addr, uint16_t pages)
{
    HAL_FLASH_Unlock();
    FLASH_EraseInitTypeDef eraseInitStruct;
    eraseInitStruct.TypeErase = FLASH_TYPEERASE_PAGES;
    eraseInitStruct.PageAddress = page_addr;
    eraseInitStruct.NbPages = 1;
    eraseInitStruct.Banks = FLASH_BANK_1;
    uint32_t pasge_error = 0;
    HAL_FLASHEx_Erase(&eraseInitStruct, &pasge_error);
    HAL_FLASH_Lock();
}

#endif


#if bootloader2
uint8_t Int_BootLoader_jump_to_app(uint32_t app_start_addr)
{

    typedef void (*pFunc)(void);

    uint32_t app_stack_ptr = *(volatile uint32_t *)(app_start_addr);
    uint32_t app_reset_handler = *(volatile uint32_t *)(app_start_addr + 4);

    if ((app_stack_ptr & 0xFFFF0000) != STACK_ADDR)
    {
        printf("app_stack_ptr error\r\n");
        return 1;
    }

    if (app_reset_handler < app_start_addr || app_reset_handler > APP_END_ADDR)
    {
        printf("app_reset_handler error\r\n");
        return 1;
    }
    // 如果不关中断就跳转到程序A，中断寄存器被清0，则中断引脚被映射到0000：PA[x]引脚，如果程序A有PA5-9电平变化，则程序A会进入中断死循环
    NVIC_DisableIRQ(USART1_IRQn);
    NVIC_DisableIRQ(EXTI9_5_IRQn);

    SysTick->LOAD = 0;
    SysTick->VAL = 0;
    SysTick->CTRL = 0;

    // 释放HAL资源
    HAL_DeInit();
    // 关闭中断
    __disable_irq();
    

    // 设置栈顶
    __set_MSP(app_stack_ptr);
    // 重定向中断向量表
    SCB->VTOR = app_start_addr;

    // 跳转至程序A复位中断
    pFunc jump_to_app = (pFunc)app_reset_handler;
    jump_to_app();

    return 0;
}

#endif


