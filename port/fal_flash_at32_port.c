/**
 * @file components/FAL/port/fal_flash_at32_port.c
 * @brief FAL AT32 移植层——AT32F415 片上 Flash 设备实现。
 *
 * 基于 AT32F415 内部 Flash 控制器，提供 init/read/write/erase 操作函数。 */

/*
 * Copyright (c) 2020, Armink, <armink.ztl@gmail.com>
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#define FAL_LOG_TAG "fal_at32"
#include "../fal.h"


#if defined(FAL_USING_PORT_AT32)

#include <string.h>
#include "at32f415_flash.h" // 引入提供的 AT32 闪存头文件

/* AT32F415 的 Page 大小通常为 2048 字节 (2KB) */
#define AT32_PAGE_SIZE     2048

#ifndef AT32_ONCHIP_FLASH_DEV_NAME
#define AT32_ONCHIP_FLASH_DEV_NAME  "at32_onchip"
#endif



static int init(void);
static int read(size_t offset, uint8_t *buf, size_t size);
static int write(size_t offset, const uint8_t *buf, size_t size);
static int erase(size_t offset, size_t size);

/* AT32F415 内部 Flash 设备定义 */
struct fal_flash_dev g_at32_onchip_flash = {
    .name       = AT32_ONCHIP_FLASH_DEV_NAME,
    .addr       = 0x08000000,
    .len        = 256 * 1024,   // 根据具体型号调整容量，此处默认为 256KB
    .blk_size   = AT32_PAGE_SIZE,
    .ops        = {
        .init  = init, 
        .read  = read, 
        .write = write, 
        .erase = erase,
    },
    .write_gran = 32,            // 写入粒度
};

static int init(void)
{
    /* Flash 初始化通常无需特殊操作，确保库函数可用即可 */
    return 0;
}

static int read(size_t offset, uint8_t *buf, size_t size) {
    uint32_t addr = g_at32_onchip_flash.addr + offset;
    /* 性能优化：使用片内 Flash 直接内存拷贝 */
    memcpy(buf, (const void *)addr, size);
    return 0;
}

static int write(size_t offset, const uint8_t *buf, size_t size) {
    uint32_t addr = g_at32_onchip_flash.addr + offset;
    size_t i = 0;
    uint32_t write_val = 0;
    flash_status_type status = FLASH_OPERATE_DONE;

    if (size == 0) {
        return 0;
    }

    flash_unlock();
    flash_flag_clear(FLASH_PRGMERR_FLAG | FLASH_EPPERR_FLAG);

    /* 1) 起始地址未 4 字节对齐：先按字节写入，直至地址对齐 */
    while ((i < size) && (((addr + i) & 0x3U) != 0U)) {
        status = flash_byte_program(addr + i, buf[i]);
        if (FLASH_OPERATE_DONE != status) {
            goto exit;
        }
        i++;
    }

    /* 2) 地址已 4 字节对齐：以 WORD 批量编程 */
    while ((i + 4U) <= size) {
        memcpy(&write_val, buf + i, 4);
        status = flash_word_program(addr + i, write_val);
        if (FLASH_OPERATE_DONE != status) {
            goto exit;
        }
        i += 4U;
    }

    /* 3) 尾部不足 4 字节：按字节写入，仅写请求范围内字节，避免 0xFF 填充覆盖相邻数据 */
    while (i < size) {
        status = flash_byte_program(addr + i, buf[i]);
        if (FLASH_OPERATE_DONE != status) {
            goto exit;
        }
        i++;
    }

exit:
    flash_lock();
    return (FLASH_OPERATE_DONE == status) ? 0 : -1;
}

static int erase(size_t offset, size_t size) {
    uint32_t addr = g_at32_onchip_flash.addr + offset;

    /* 自动向上取整计算页数 */
    size_t pages = (size + AT32_PAGE_SIZE - 1) / AT32_PAGE_SIZE;
    flash_status_type status = FLASH_OPERATE_DONE;

    flash_unlock();
    flash_flag_clear(FLASH_PRGMERR_FLAG | FLASH_EPPERR_FLAG);

    for (size_t i = 0; i < pages; i++) {
        uint32_t page_addr = addr + (i * AT32_PAGE_SIZE);
        /* 直接执行擦除操作 */
        status = flash_sector_erase(page_addr);
        if (status != FLASH_OPERATE_DONE) {
            FAL_ERROR("flash erase error at 0x%08x, status code: %d", page_addr, status);
            break;
        }
        
        /* FLash操作可能非常耗时，如果有看门狗需要喂狗，以下代码由用户实现 */
    }

    flash_lock();
    return (FLASH_OPERATE_DONE == status) ? 0 : -1;
}

#endif
