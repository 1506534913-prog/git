/**
 * @file    flash.c
 * @brief   Flash存储模块实现
 * @note    使用CIU32F003内部Flash第32页（0x00004000）存储掉电记忆参数
 *          写入流程：解锁 → 擦除页 → 逐字编程并校验 → 加锁
 */

#include "flash.h"

void flash_write_array(uint32_t start_addr, uint32_t *array, uint32_t word_count)
{
    uint32_t i;
    uint32_t page_start, page_end;
    uint32_t erase_addr;

    if (word_count == 0) return;

    page_start = (start_addr & ~(FLASH_PAGE_SIZE - 1));
    page_end   = ((start_addr + word_count * 4 - 1) & ~(FLASH_PAGE_SIZE - 1));

    std_flash_clear_flag(FLASH_FLAG_EOP | FLASH_FLAG_WRPERR);
    std_flash_unlock();

    for (erase_addr = page_start; erase_addr <= page_end; erase_addr += FLASH_PAGE_SIZE)
    {
        if (STD_OK != std_flash_erase(FLASH_MODE_PAGE_ERASE, erase_addr))
        {
            std_flash_lock();
        }
    }

    for (i = 0; i < word_count; i++)
    {
        if (STD_OK != std_flash_word_program(start_addr + i * 4, array[i]))
        {
            std_flash_lock();
        }

        if (*(uint32_t *)(start_addr + i * 4) != array[i])
        {
            std_flash_lock();
        }
    }

    std_flash_lock();
}

void flash_read_array(uint32_t start_addr, uint32_t *array, uint32_t word_count)
{
    if (word_count == 0) return;
    memcpy(array, (const void *)start_addr, word_count * 4);
}
