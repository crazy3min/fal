/**
 * @file components/FAL/inc/fal.h
 * @brief FAL (Flash Abstraction Layer) 公开 API。
 */

#ifndef _FAL_H_
#define _FAL_H_

#include "port/fal_cfg.h"
#include "fal_def.h"

/**
 * @brief 初始化 FAL，扫描并初始化所有 Flash 设备。
 * @return 0 成功，负数失败
 */
int fal_init(void);

/* =============== Flash 设备操作 API =============== */

const struct fal_flash_dev * fal_flash_device_find(const char *name);
int fal_flash_read(const struct fal_flash_dev * dev, size_t offset, uint8_t *buf, size_t size);
int fal_flash_write(const struct fal_flash_dev * dev, size_t offset, const uint8_t *buf, size_t size);
int fal_flash_erase(const struct fal_flash_dev * dev, size_t offset, size_t size);

/* =============== 分区操作 API =============== */

const struct fal_partition *fal_partition_find(const char *name);
int fal_partition_read(const struct fal_partition *part, size_t addr, uint8_t *buf, size_t size);
int fal_partition_write(const struct fal_partition *part, size_t addr, const uint8_t *buf, size_t size);
int fal_partition_erase(const struct fal_partition *part, size_t addr, size_t size);
int fal_partition_erase_all(const struct fal_partition *part);

#if FAL_DBG_ENABLE
void fal_show_part_table(void);
#endif /* FAL_DBG_ENABLE */

#endif /* _FAL_H_ */