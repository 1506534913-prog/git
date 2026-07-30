/**
 * @file    flash.h
 * @brief   Flash存储模块头文件
 * @note    用于掉电记忆参数保存（开关机状态+档位）
 *          存储地址：第32页（0x00004000），避开程序代码区
 */

#ifndef FLASH_H
#define FLASH_H

#ifdef __cplusplus
extern "C" {
#endif

#include "ciu32f003_std.h"
#include <string.h>

/* ========== Flash存储配置 ========== */
#define FLASH_PAGE_NUM            (0x20)
#define FLASH_ERASE_PROGRAM_ADDR  (FLASH_MEM_BASE + (FLASH_PAGE_NUM * 0x200))
#define FLASH_PAGE_SIZE           (0x200)

/* ========== 函数声明 ========== */
void flash_write_array(uint32_t start_addr, uint32_t *array, uint32_t word_count);
void flash_read_array(uint32_t start_addr, uint32_t *array, uint32_t word_count);

#ifdef __cplusplus
}
#endif

#endif /* FLASH_H */
