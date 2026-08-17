/* Copyright (c) 2006-2018, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2018-05-17     armink       the first version
 */


#ifndef _FAL_CFG_H_
#define _FAL_CFG_H_

#define FAL_DBG_ENABLE 1
#define FAL_USING_SFUD_PORT /* 使用sfud */
// #define FAL_USING_PORT_AT32 /* 使用at32 */
// #define FAL_USING_PORT_STM32F4 /* 使用stm32f4 片上Flash */

#if (FAL_DBG_ENABLE == 1)
#ifndef FAL_LOG_TAG
#define FAL_LOG_TAG "fal"
#endif
#include "components/logging/log.h"
#define FAL_ASSERT(EXPR) LOG_ASSERT(EXPR)
#define FAL_ERROR(...)   LOG_E_T(FAL_LOG_TAG, __VA_ARGS__)
#define FAL_INFO(...)    LOG_I_T(FAL_LOG_TAG, __VA_ARGS__)
#define FAL_DEBUG(...)   LOG_D_T(FAL_LOG_TAG, __VA_ARGS__)
#else
#define FAL_ASSERT(EXPR) ((void)0)
#define FAL_ERROR(...)   ((void)0)
#define FAL_INFO(...)    ((void)0)
#define FAL_DEBUG(...)   ((void)0)
#endif

/* ===================== Flash device Configuration ========================= */

#if defined(FAL_USING_SFUD_PORT)
    extern struct fal_flash_dev     g_dev_fal_flash;
    #define FAL_FLASH_DEV_PORT_SFUD &g_dev_fal_flash,
    #define NOR_FLASH_DEV_NAME      "norflash0"

    #define FAL_PART_TABLE_SFUD                                                                     \
        {FAL_PART_MAGIC_WORD, "boot_flag", NOR_FLASH_DEV_NAME,           0,   1024*1024, 0},      \
        {FAL_PART_MAGIC_WORD, "download1", NOR_FLASH_DEV_NAME,   1024*1024,   1024*1024, 0},      \
        {FAL_PART_MAGIC_WORD, "download2", NOR_FLASH_DEV_NAME, 2*1024*1024,   1024*1024, 0},      \
        {FAL_PART_MAGIC_WORD, "download3", NOR_FLASH_DEV_NAME, 3*1024*1024,   1024*1024, 0},      \
        {FAL_PART_MAGIC_WORD, "download4", NOR_FLASH_DEV_NAME, 4*1024*1024,   1024*1024, 0},      \
        {FAL_PART_MAGIC_WORD, "fdb_tsdb1", NOR_FLASH_DEV_NAME, 5*1024*1024,   1024*1024, 0},      \
        {FAL_PART_MAGIC_WORD, "fdb_tsdb2", NOR_FLASH_DEV_NAME, 6*1024*1024,   1024*1024, 0},      \
        {FAL_PART_MAGIC_WORD, "fdb_kvdb1", NOR_FLASH_DEV_NAME, 7*1024*1024,   1024*1024, 0},
#else
    #define FAL_FLASH_DEV_PORT_SFUD
    #define FAL_PART_TABLE_SFUD
#endif

#if defined(FAL_USING_PORT_STM32F4)
    extern struct fal_flash_dev   g_stm32f4_onchip_flash;
    #define FAL_FLASH_DEV_PORT_STM32F4  &g_stm32f4_onchip_flash,
    #define STM32F4_ONCHIP_FLASH_DEV_NAME  "stm32f4_onchip"

    /** f4的扇区大小不一致，这里只做演示，读写擦除时注意 */
    #define FAL_PART_TABLE_STM32F4                                                              \
        {FAL_PART_MAGIC_WORD, "app1", STM32F4_ONCHIP_FLASH_DEV_NAME,        0, 96*1024, 0}, \
        {FAL_PART_MAGIC_WORD, "app2", STM32F4_ONCHIP_FLASH_DEV_NAME, 128*1024, 96*1024, 0},
#else
    #define FAL_FLASH_DEV_PORT_STM32F4
    #define FAL_PART_TABLE_STM32F4
#endif

#if defined(FAL_USING_PORT_AT32)
    extern struct fal_flash_dev   g_at32_onchip_flash;
    #define FAL_FLASH_DEV_PORT_AT32     &g_at32_onchip_flash,
    #define AT32_ONCHIP_FLASH_DEV_NAME  "at32_onchip"

    #define FAL_PART_TABLE_AT32                                                                 \
        {FAL_PART_MAGIC_WORD, "bootloader", AT32_ONCHIP_FLASH_DEV_NAME,        0,  24*1024, 0}, \
        {FAL_PART_MAGIC_WORD,        "app", AT32_ONCHIP_FLASH_DEV_NAME,  24*1024, 220*1024, 0}, \
        {FAL_PART_MAGIC_WORD,  "easyflash", AT32_ONCHIP_FLASH_DEV_NAME, 244*1024,  12*1024, 0},
#else
    #define FAL_FLASH_DEV_PORT_AT32
    #define FAL_PART_TABLE_AT32
#endif

#define FAL_FLASH_DEV_TABLE            \
{                                      \
    FAL_FLASH_DEV_PORT_SFUD            \
    FAL_FLASH_DEV_PORT_AT32            \
    FAL_FLASH_DEV_PORT_STM32F4         \
}

#define FAL_PART_TABLE          \
{                               \
    FAL_PART_TABLE_AT32         \
    FAL_PART_TABLE_SFUD         \
    FAL_PART_TABLE_STM32F4      \
}

#endif /* _FAL_CFG_H_ */
