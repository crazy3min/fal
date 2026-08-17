/**
 * @file components/FAL/src/fal_flash.c
 * @brief FAL Flash 设备管理实现。
 */

#define FAL_LOG_TAG "fal_flash"
#include "fal.h"
#include <string.h>

#if !defined(FAL_FLASH_DEV_TABLE)
#error "You must defined flash device table (FAL_FLASH_DEV_TABLE) on 'fal_cfg.h'"
#endif

static struct fal_flash_dev * const sg_device_table[] = FAL_FLASH_DEV_TABLE;
static const size_t sg_device_table_len = sizeof(sg_device_table) / sizeof(sg_device_table[0]);
static uint8_t sg_fal_flash_init_ok = 0;

/**
 * @brief 初始化所有注册的 Flash 设备。
 *
 * @return FAL_OK 成功（至少有一个设备初始化成功），
 *         FAL_ERR_INIT_FAILED 全部设备均初始化失败
 */
int fal_flash_init(void)
{
    size_t i;
    size_t fail_count = 0; /* 新增失败计数器 */

    if (sg_fal_flash_init_ok)
    {
        return FAL_OK;
    }

    for (i = 0; i < sg_device_table_len; i++)
    {
        struct fal_flash_dev *dev = sg_device_table[i];

        dev->initial_ok = 0; /* 默认置为未初始化，任一步骤失败则保持 0 */

        FAL_ASSERT(dev->ops.read);
        FAL_ASSERT(dev->ops.write);
        FAL_ASSERT(dev->ops.erase);

        /* 强制校验 write_gran 合法性 */
        if (dev->write_gran != 1 && dev->write_gran != 8 && 
            dev->write_gran != 16 && dev->write_gran != 32 && 
            dev->write_gran != 64)
        {
            FAL_ERROR("Flash device | %s | init failed! Invalid write_gran: %u", 
                      dev->name,
                      dev->write_gran);
            fail_count++; /* 记录失败 */
            continue;
        }

        /* 初始化底层驱动 */
        if (dev->ops.init)
        {
            int ret = dev->ops.init();
            if (ret < 0)
            {
                FAL_ERROR("Flash device | %s | init failed, ret=%d", dev->name, ret);
                fail_count++; /* 记录失败 */
                continue; /* 初始化失败，标记保留为 0，不阻塞后续设备 */
            }
        }

        dev->initial_ok = 1; /* 标记该设备初始化成功 */
        FAL_INFO("Flash device | %*.*s | addr: 0x%08zx | len: 0x%08zx | blk_size: 0x%08zx | initialized finish.",
                   FAL_DEV_NAME_MAX, 
                   FAL_DEV_NAME_MAX, 
                   dev->name, 
                   dev->addr, 
                   dev->len,
                   dev->blk_size);
    }

    /* 校验是否全部初始化失败 */
    if (fail_count == sg_device_table_len)
    {
        FAL_ERROR("All flash devices initialize failed!");
        return FAL_ERR_INIT_FAILED;
    }

    sg_fal_flash_init_ok = 1; /* 没有全部失败，就是完成了初始化 */

    return FAL_OK;
}

const struct fal_flash_dev * fal_flash_device_find(const char *name)
{
    FAL_ASSERT(sg_fal_flash_init_ok);
    FAL_ASSERT(name);

    for (size_t i = 0; i < sg_device_table_len; i++)
    {
        if (!strcmp(name, sg_device_table[i]->name)) {
            return sg_device_table[i];
        }
    }

    return NULL;
}

int fal_flash_read(const struct fal_flash_dev * dev, size_t offset, uint8_t *buf, size_t size)
{
    int ret = 0;

    FAL_ASSERT(dev);
    FAL_ASSERT(buf);

    if (!dev->initial_ok)
    {
        FAL_ERROR("%s is not initialized properly!", dev->name);
        return FAL_ERR_UNINIT;
    }

    if ((size > dev->len) || (offset > dev->len - size))
    {
        FAL_ERROR("%s read OFFSET=%zu SIZE=%zu MAX=%zu | out of bound", 
                  dev->name, offset, size, dev->len);
        return FAL_ERR_FLASH_READ_OOB;
    }

    if (dev->lock && (dev->lock() < 0))
    {
        FAL_ERROR("%s get lock failed", dev->name);
        return FAL_ERR_LOCK_FAILED;
    }

    ret = dev->ops.read(offset, buf, size);

    if (dev->unlock) {dev->unlock();}

    if (ret < 0)
    {
        FAL_ERROR("%s read ops failed. ret: %d", dev->name, ret);
        return FAL_ERR_FLASH_READ_OPS_FAILED;
    }

    return ret;
}

int fal_flash_write(const struct fal_flash_dev * dev, size_t offset, const uint8_t *buf, size_t size)
{
    int ret = 0;

    FAL_ASSERT(dev);
    FAL_ASSERT(buf);

    if (!dev->initial_ok)
    {
        FAL_ERROR("%s is not initialized properly!", dev->name);
        return FAL_ERR_UNINIT;
    }

    if ((size > dev->len) || (offset > dev->len - size))
    {
        FAL_ERROR("%s write OFFSET=%zu SIZE=%zu MAX=%zu | out of bound", 
                  dev->name, offset, size, dev->len);
        return FAL_ERR_FLASH_WRITE_OOB;
    }

    if (dev->lock && (dev->lock() < 0))
    {
        FAL_ERROR("%s get lock failed", dev->name);
        return FAL_ERR_LOCK_FAILED;
    }

    ret = dev->ops.write(offset, buf, size);

    if (dev->unlock) {dev->unlock();}

    if (ret < 0)
    {
        FAL_ERROR("%s write ops failed. ret: %d", dev->name, ret);
        return FAL_ERR_FLASH_WRITE_OPS_FAILED;
    }

    return ret;
}

int fal_flash_erase(const struct fal_flash_dev * dev, size_t offset, size_t size)
{
    int ret = 0;

    FAL_ASSERT(dev);

    if (!dev->initial_ok)
    {
        FAL_ERROR("%s is not initialized properly!", dev->name);
        return FAL_ERR_UNINIT;
    }

    if ((size > dev->len) || (offset > dev->len - size))
    {
        FAL_ERROR("%s erase OFFSET=%zu SIZE=%zu MAX=%zu | out of bound", 
                  dev->name, offset, size, dev->len);
        return FAL_ERR_FLASH_ERASE_OOB;
    }

    if (dev->lock && (dev->lock() < 0))
    {
        FAL_ERROR("%s get lock failed", dev->name);
        return FAL_ERR_LOCK_FAILED;
    }

    ret = dev->ops.erase(offset, size);

    if (dev->unlock) {dev->unlock();}

    if (ret < 0)
    {
        FAL_ERROR("%s erase ops failed. ret: %d", dev->name, ret);
        return FAL_ERR_FLASH_ERASE_OPS_FAILED;
    }

    return ret;
}