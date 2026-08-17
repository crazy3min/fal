/**
 * @file components/FAL/inc/fal_def.h
 * @brief FAL 内部类型定义。
 *
 * 定义 FAL 核心数据结构（flash 设备、分区表）、平台抽象宏及错误码。
 *
 * @note 日志/断言宏由 @ref fal_cfg.h 统一管理，此处仅做引用。 */

#ifndef _FAL_DEF_H_
#define _FAL_DEF_H_

#include <stdint.h>
#include <stddef.h>
#include <stdio.h>

#define FAL_SW_VERSION                 "1.0.0"     /**< FAL 软件版本号 */

/* =============== FAL 错误码宏定义 =============== */
#define FAL_OK                             0       /**< 成功 */
#define FAL_ERR_INIT_FAILED               -1       /**< Flash 初始化失败 */
#define FAL_ERR_FLASH_READ_OOB            -2       /**< Flash 读操作超出容量范围 */
#define FAL_ERR_FLASH_READ_OPS_FAILED     -3       /**< ops.read 接口执行失败 */
#define FAL_ERR_FLASH_WRITE_OOB           -4       /**< Flash 写操作超出容量范围 */
#define FAL_ERR_FLASH_WRITE_OPS_FAILED    -5       /**< ops.write 接口执行失败 */
#define FAL_ERR_FLASH_ERASE_OOB           -6       /**< Flash 擦除操作超出容量范围 */
#define FAL_ERR_FLASH_ERASE_OPS_FAILED    -7       /**< ops.erase 接口执行失败 */
#define FAL_ERR_DEV_NOT_FOUND             -8       /**< 找不到 Flash 设备 */
#define FAL_ERR_PART_READ_OOB             -9       /**< 分区读操作超出分区容量范围 */
#define FAL_ERR_PART_WRITE_OOB            -10      /**< 分区写操作超出分区容量范围 */
#define FAL_ERR_PART_ERASE_OOB            -11      /**< 分区擦除操作超出分区容量范围 */
#define FAL_ERR_LOCK_FAILED               -12      /**< 获取互斥锁失败/超时 */
#define FAL_ERR_UNINIT                    -13      /**< 设备未初始化或初始化失败 */

/** @brief Flash 设备名与分区名最大长度 */
#ifndef FAL_DEV_NAME_MAX
#define FAL_DEV_NAME_MAX 24
#endif

/** @brief Flash 设备结构体 */
struct fal_flash_dev {
    char     name[FAL_DEV_NAME_MAX]; /**< 设备名称 */
    size_t   addr;                   /**< Flash 设备起始地址（适配32/64位） */
    size_t   len;                    /**< Flash 设备总容量（字节） */
    size_t   blk_size;               /**< 擦除最小粒度（块大小，字节） */

    /** @brief Flash 设备操作函数表 */
    struct {
        /** @brief 初始化设备。
         *  @return 0 成功，负数失败 */
        int (*init)(void);
        /** @brief 读取数据。
         *  @return 大于等于0 成功，负数失败 */
        int (*read)(size_t offset, uint8_t *buf, size_t size);
        /** @brief 写入数据。
         *  @return 大于等于0 成功，负数失败 */
        int (*write)(size_t offset, const uint8_t *buf, size_t size);
        /** @brief 擦除数据。
         *  @return 大于等于0 成功，负数失败 */
        int (*erase)(size_t offset, size_t size);
    } ops;

    /** @brief 获取互斥锁。@return 0 成功，其他值为失败错误码 */
    int (*lock)(void);
    /** @brief 释放互斥锁。 */
    void (*unlock)(void);
    uint8_t  initial_ok;             /**< 0: 未初始化或初始化失败, 1: 初始化成功 */
    uint16_t write_gran;             /**< 写入粒度（bit），只允许 1/8/16/32/64 */
};
/** @brief Flash 设备句柄类型（指针） */
typedef struct fal_flash_dev *fal_flash_dev_t;

/** @brief FAL 分区描述结构体 */
struct fal_partition {
    uint32_t magic_word;             /**< 分区魔术字，标记有效分区 (@ref FAL_PART_MAGIC_WORD) */
    char     name[FAL_DEV_NAME_MAX]; /**< 分区名称 */
    char     flash_name[FAL_DEV_NAME_MAX]; /**< 所属 Flash 设备名称 */
    size_t   offset;                       /**< 分区在 Flash 设备内的偏移地址 */
    size_t   len;                          /**< 分区长度（字节） */
    uint32_t reserved;                     /**< 保留字段 */
};
/** @brief 分区句柄类型（指针） */
typedef struct fal_partition *fal_partition_t;

#endif /* _FAL_DEF_H_ */
