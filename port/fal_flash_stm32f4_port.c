/**
 * @file components/FAL/port/fal_flash_stm32f4_port.c
 * @brief FAL STM32F4 移植层——STM32F4 片上 Flash 设备实现。
 *
 * 基于 STM32 HAL (stm32f4xx_hal_flash) 提供 init/read/write/erase 操作函数，
 * 使片内 APP 分区可通过 FAL 分区表统一管理 (boot_manager 按分区名解析地址)。
 */

#define FAL_LOG_TAG "fal_stm32f4"
#include "../fal.h"
#if defined(FAL_USING_PORT_STM32F4)

#include <string.h>
#include "stm32f4xx_hal.h"

/* 设备名默认值 (可覆盖) */
#ifndef STM32F4_ONCHIP_FLASH_DEV_NAME
#define STM32F4_ONCHIP_FLASH_DEV_NAME  "stm32f4_onchip"
#endif

/* 片上 Flash 基址 / 容量 (F411CEU6 = 512KB, 可按型号覆盖) */
#ifndef STM32F4_ONCHIP_FLASH_BASE
#define STM32F4_ONCHIP_FLASH_BASE      0x08000000U
#endif
#ifndef STM32F4_ONCHIP_FLASH_SIZE
#define STM32F4_ONCHIP_FLASH_SIZE      (512 * 1024U)
#endif

/* F4 扇区划分 (F411):
 *   Sector0-3: 16KB × 4 (0x08000000-0x08010000)
 *   Sector4:   64KB     (0x08010000-0x08020000)
 *   Sector5-7: 128KB × 3 (0x08020000-0x08060000)
 */
#define STM32F4_SECTOR_16K_CNT   4U
#define STM32F4_SECTOR_16K_SIZE  0x4000U   /* 16KB */
#define STM32F4_SECTOR_64K_SIZE  0x10000U  /* 64KB */
#define STM32F4_SECTOR_128K_SIZE 0x20000U  /* 128KB */

static int init(void);
static int read(size_t offset, uint8_t *buf, size_t size);
static int write(size_t offset, const uint8_t *buf, size_t size);
static int erase(size_t offset, size_t size);

/* STM32F4 片上 Flash 设备定义 */
struct fal_flash_dev g_stm32f4_onchip_flash = {
    .name       = STM32F4_ONCHIP_FLASH_DEV_NAME,
    .addr       = STM32F4_ONCHIP_FLASH_BASE,
    .len        = STM32F4_ONCHIP_FLASH_SIZE,
    .blk_size   = STM32F4_SECTOR_16K_SIZE,   /* 最小擦除粒度 (16KB; F4 扇区不均一, 擦除按扇区处理) */
    .ops        = {
        .init  = init, 
        .read  = read, 
        .write = write, 
        .erase = erase,
    },
    .write_gran = 8,                         /* F4 最小写入单元 8bit (HAL WORD 编程) */
};

static int init(void)
{
    /* Flash 初始化通常无需特殊操作 (HAL_FLASH_Init 由启动代码完成) */
    return 0;
}

static int read(size_t offset, uint8_t *buf, size_t size)
{
    uint32_t addr = g_stm32f4_onchip_flash.addr + offset;

    /* 片上 Flash 内存映射: 直接 memcpy */
    memcpy(buf, (const void *)addr, size);
    return 0;
}

/* 设备内偏移 → F4 扇区号 (FLASH_SECTOR_0..7) */
static uint32_t __sector_of(uint32_t offset)
{
    uint32_t sect16k = STM32F4_SECTOR_16K_CNT * STM32F4_SECTOR_16K_SIZE;

    if (offset < sect16k) {
        return offset / STM32F4_SECTOR_16K_SIZE;   /* FLASH_SECTOR_0..3 */
    }
    offset -= sect16k;
    if (offset < STM32F4_SECTOR_64K_SIZE) {
        return FLASH_SECTOR_4;
    }
    offset -= STM32F4_SECTOR_64K_SIZE;
    if (offset < STM32F4_SECTOR_128K_SIZE) {
        return FLASH_SECTOR_5;
    }
    offset -= STM32F4_SECTOR_128K_SIZE;
    if (offset < STM32F4_SECTOR_128K_SIZE) {
        return FLASH_SECTOR_6;
    }
    return FLASH_SECTOR_7;
}

static int write(size_t offset, const uint8_t *buf, size_t size)
{
    uint32_t addr = g_stm32f4_onchip_flash.addr + offset;
    size_t i = 0;
    uint32_t word = 0U;
    HAL_StatusTypeDef status = HAL_OK;

    if (size == 0) {
        return 0;
    }

    if (HAL_FLASH_Unlock() != HAL_OK) {
        return -1;
    }
    /* 清除编程错误标志位 (写前防护) */
    __HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_EOP | FLASH_FLAG_OPERR | FLASH_FLAG_WRPERR |
                           FLASH_FLAG_PGAERR | FLASH_FLAG_PGPERR | FLASH_FLAG_PGSERR);

    /* 1) 起始地址未 4 字节对齐：先按字节写入，直至地址对齐 */
    while ((i < size) && (((addr + i) & 0x3U) != 0U)) {
        status = HAL_FLASH_Program(FLASH_TYPEPROGRAM_BYTE, addr + i, buf[i]);
        if (status != HAL_OK) {
            goto exit;
        }
        i++;
    }

    /* 2) 地址已 4 字节对齐：以 WORD 批量编程 */
    while ((i + 4U) <= size) {
        memcpy(&word, buf + i, 4);
        status = HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, addr + i, (uint64_t)word);
        if (status != HAL_OK) {
            goto exit;
        }
        i += 4U;
    }

    /* 3) 尾部不足 4 字节：按字节写入，仅写请求范围内字节，避免 0xFF 填充覆盖相邻数据 */
    while (i < size) {
        status = HAL_FLASH_Program(FLASH_TYPEPROGRAM_BYTE, addr + i, buf[i]);
        if (status != HAL_OK) {
            goto exit;
        }
        i++;
    }

exit:
    HAL_FLASH_Lock();
    return (status == HAL_OK) ? 0 : -1;
}

static int erase(size_t offset, size_t size)
{
    FLASH_EraseInitTypeDef erase_init;
    uint32_t sector_error = 0;
    uint32_t first, last;
    HAL_StatusTypeDef status;

    if (size == 0) {
        return 0;
    }

    first = __sector_of(offset);
    last  = __sector_of(offset + size - 1);

    if (HAL_FLASH_Unlock() != HAL_OK) {
        return -1;
    }

    erase_init.TypeErase    = FLASH_TYPEERASE_SECTORS;
    erase_init.Sector       = first;
    erase_init.NbSectors    = last - first + 1U;
    erase_init.VoltageRange = FLASH_VOLTAGE_RANGE_3;
    status = HAL_FLASHEx_Erase(&erase_init, &sector_error);

    HAL_FLASH_Lock();
    if ((status != HAL_OK) || (sector_error != 0xFFFFFFFFU)) {
        FAL_ERROR("flash erase error at off=0x%08zx, sector_error=0x%08lx",
                  offset, (unsigned long)sector_error);
        return -1;
    }
    return 0;
}

#endif /* FAL_USING_PORT_STM32F4 */
