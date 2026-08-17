/*
 * Copyright (c) 2006-2018, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2018-01-26     armink       the first version
 */

#define FAL_LOG_TAG "fal_sfud"
#include "../fal.h"

#ifdef FAL_USING_SFUD_PORT

#include "components/sfud/inc/sfud.h"

#ifndef FAL_USING_NOR_FLASH_DEV_NAME
#define FAL_USING_NOR_FLASH_DEV_NAME             "norflash0"
#endif

/** @brief 初始化 SFUD 设备 */
static int init(void);
/** @brief 从 SFUD 设备读取数据 */
static int read(size_t offset, uint8_t *buf, size_t size);
/** @brief 向 SFUD 设备写入数据 */
static int write(size_t offset, const uint8_t *buf, size_t size);
/** @brief 擦除 SFUD 设备数据 */
static int erase(size_t offset, size_t size);

static sfud_flash_t sg_dev_sfud = NULL;
struct fal_flash_dev g_dev_fal_flash = {
    .name       = FAL_USING_NOR_FLASH_DEV_NAME,     /**< 设备名称 */
    .addr       = 0,                                 /**< 起始地址 */
    .len        = 16 * 1024 * 1024,                  /**< 容量（默认 16MB，init 时自动更新） */
    .blk_size   = 4096,                              /**< 擦除粒度（默认 4KB，init 时自动更新） */
    .ops        = {
        .init  = init, 
        .read  = read, 
        .write = write, 
        .erase = erase,
    },
    .write_gran = 1,                                   /**< NOR Flash 按字节写入 */
};

static int init(void)
{
    /* bare metal platform */
    sg_dev_sfud = sfud_get_device(SFUD_W25Q128_DEVICE_INDEX);
    if (NULL == sg_dev_sfud)
    {
        return -1;
    }
    if(SFUD_SUCCESS != sfud_device_init(sg_dev_sfud))
    {
        return -1;
    }


    /* update the flash chip information */
    g_dev_fal_flash.blk_size = sg_dev_sfud->chip.erase_gran;
    g_dev_fal_flash.len = sg_dev_sfud->chip.capacity;

    return 0;
}

static int read(size_t offset, uint8_t *buf, size_t size)
{
    FAL_ASSERT(sg_dev_sfud);
    FAL_ASSERT(sg_dev_sfud->init_ok);
    int ret = 0;
    if(SFUD_SUCCESS != sfud_read(sg_dev_sfud, g_dev_fal_flash.addr + offset, size, buf))
    {
        ret = -1;
    }
    return ret;
}

static int write(size_t offset, const uint8_t *buf, size_t size)
{
    FAL_ASSERT(sg_dev_sfud);
    FAL_ASSERT(sg_dev_sfud->init_ok);

    int ret = 0;
    if (SFUD_SUCCESS != sfud_write(sg_dev_sfud, g_dev_fal_flash.addr + offset, size, buf))
    {
        ret = -1;
    }
    return ret;
}

static int erase(size_t offset, size_t size)
{
    FAL_ASSERT(sg_dev_sfud);
    FAL_ASSERT(sg_dev_sfud->init_ok);
    int ret = 0;
    if (SFUD_SUCCESS != sfud_erase(sg_dev_sfud, g_dev_fal_flash.addr + offset, size))
    {
        ret = -1;
    }
    return ret;
}
#endif /* FAL_USING_SFUD_PORT */

