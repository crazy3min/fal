/**
 * @file components/FAL/src/fal.c
 * @brief FAL 初始化实现。
 */

#define FAL_LOG_TAG "fal"
#include "fal.h"

static uint8_t sg_fal_init_ok = 0;

int fal_init(void)
{
    extern int fal_flash_init(void);
    extern int fal_partition_init(void);

    int result = FAL_OK;

    /* initialize all flash device on FAL flash table */
    result = fal_flash_init();
    if (result < 0) {
        /* 如果底层有初始化失败的设备，依然继续初始化分区，但返回全局错误码 */
        FAL_ERROR("FAL flash initialize met some errors.");
    }

    /* initialize all flash partition on FAL partition table */
    if (fal_partition_init() < 0) {
        result = FAL_ERR_INIT_FAILED;
    }

    if (result == FAL_OK && 0 == sg_fal_init_ok)
    {
        sg_fal_init_ok = 1;
        FAL_INFO("Flash Abstraction Layer (V%s) initialize success.", FAL_SW_VERSION);
    }
    else if(result < 0)
    {
        sg_fal_init_ok = 0;
        FAL_ERROR("Flash Abstraction Layer (V%s) initialize failed.", FAL_SW_VERSION);
    }

    return result;
}
