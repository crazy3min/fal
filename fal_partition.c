/**
 * @file components/FAL/src/fal_partition.c
 * @brief FAL 分区管理实现。
 */

#define FAL_LOG_TAG "fal_part"
#include "fal.h"
#include <string.h>

#define FAL_PART_MAGIC_WORD         0x45503130

#if !defined(FAL_PART_TABLE)
#error "You must defined FAL_PART_TABLE on 'fal_cfg.h'"
#endif

static const struct fal_partition sg_partition_table_def[] = FAL_PART_TABLE;
static const size_t sg_partition_table_len = sizeof(sg_partition_table_def) / sizeof(sg_partition_table_def[0]);

static uint8_t sg_fal_partition_init_ok = 0;

int fal_partition_init(void)
{
    if (sg_fal_partition_init_ok)
    {
        return FAL_OK;
    }

    /* 校验分区表 Magic Word */
    for (size_t i = 0; i < sg_partition_table_len; i++)
    {
        if (sg_partition_table_def[i].magic_word != FAL_PART_MAGIC_WORD)
        {
            FAL_ERROR("Partition [%s] magic word mismatch! Expected: 0x%08X, Got: 0x%08X",
                      sg_partition_table_def[i].name,
                      FAL_PART_MAGIC_WORD,
                      sg_partition_table_def[i].magic_word);
        }
    }

    sg_fal_partition_init_ok = 1;

#if FAL_DBG_ENABLE
    fal_show_part_table();
#endif

    return FAL_OK;
}

const struct fal_partition *fal_partition_find(const char *name)
{
    FAL_ASSERT(sg_fal_partition_init_ok);

    for (size_t i = 0; i < sg_partition_table_len; i++)
    {
        if (!strcmp(name, sg_partition_table_def[i].name))
        {
            /* 跳过无效魔术字的分区条目 */
            if (sg_partition_table_def[i].magic_word == FAL_PART_MAGIC_WORD)
            {
                return &sg_partition_table_def[i];
            }
        }
    }
    return NULL;
}

int fal_partition_read(const struct fal_partition *part, size_t addr, uint8_t *buf, size_t size)
{
    const struct fal_flash_dev *flash_dev = NULL;

    FAL_ASSERT(part);
    FAL_ASSERT(buf);

    if ((size > part->len) || (addr > part->len - size))
    {
        FAL_ERROR("Partition read error! Partition address out of bound.");
        return FAL_ERR_PART_READ_OOB;
    }

    flash_dev = fal_flash_device_find(part->flash_name);
    if (flash_dev == NULL)
    {
        FAL_ERROR("Partition read error! Flash device(%s) not found.", part->flash_name);
        return FAL_ERR_DEV_NOT_FOUND;
    }

    return fal_flash_read(flash_dev, part->offset + addr, buf, size);
}

int fal_partition_write(const struct fal_partition *part, size_t addr, const uint8_t *buf, size_t size)
{
    const struct fal_flash_dev *flash_dev = NULL;

    FAL_ASSERT(part);
    FAL_ASSERT(buf);

    if ((size > part->len) || (addr > part->len - size))
    {
        FAL_ERROR("Partition write error! Partition address out of bound.");
        return FAL_ERR_PART_WRITE_OOB;
    }

    flash_dev = fal_flash_device_find(part->flash_name);
    if (flash_dev == NULL)
    {
        FAL_ERROR("Partition write error! Flash device(%s) not found.", part->flash_name);
        return FAL_ERR_DEV_NOT_FOUND;
    }

    return fal_flash_write(flash_dev, part->offset + addr, buf, size);
}

int fal_partition_erase(const struct fal_partition *part, size_t addr, size_t size)
{
    const struct fal_flash_dev *flash_dev = NULL;

    FAL_ASSERT(part);

    if ((size > part->len) || (addr > part->len - size))
    {
        FAL_ERROR("Partition erase error! Partition address out of bound.");
        return FAL_ERR_PART_ERASE_OOB;
    }

    flash_dev = fal_flash_device_find(part->flash_name);
    if (flash_dev == NULL)
    {
        FAL_ERROR("Partition erase error! Flash device(%s) not found.", part->flash_name);
        return FAL_ERR_DEV_NOT_FOUND;
    }

    return fal_flash_erase(flash_dev, part->offset + addr, size);
}

int fal_partition_erase_all(const struct fal_partition *part)
{
    return fal_partition_erase(part, 0, part->len);
}

#if FAL_DBG_ENABLE
void fal_show_part_table(void)
{
    const char *item1 = "name", *item2 = "flash_dev";
    size_t i, part_name_max = strlen(item1), flash_dev_name_max = strlen(item2);
    const struct fal_partition *part;

    if (sg_partition_table_len)
    {
        for (i = 0; i < sg_partition_table_len; i++)
        {
            part = &sg_partition_table_def[i];
            if (strlen(part->name) > part_name_max)
            {
                part_name_max = strlen(part->name);
            }
            if (strlen(part->flash_name) > flash_dev_name_max)
            {
                flash_dev_name_max = strlen(part->flash_name);
            }
        }
    }
    FAL_DEBUG("==================== FAL partition table ====================");
    FAL_DEBUG("| %-*.*s | %-*.*s |   offset   |    length  |", 
               part_name_max, 
               FAL_DEV_NAME_MAX, 
               item1, 
               flash_dev_name_max,
               FAL_DEV_NAME_MAX, 
               item2);
    FAL_DEBUG("-------------------------------------------------------------");
    for (i = 0; i < sg_partition_table_len; i++)
    {
        part = &sg_partition_table_def[i];
        
        if(part->magic_word != FAL_PART_MAGIC_WORD) {
            continue; /* 调试时不打印无效分区 */
        }

        FAL_DEBUG("| %-*.*s | %-*.*s | 0x%08zx | 0x%08zx |", 
                   part_name_max, 
                   FAL_DEV_NAME_MAX, 
                   part->name, 
                   flash_dev_name_max,
                   FAL_DEV_NAME_MAX, 
                   part->flash_name, 
                   part->offset, 
                   part->len);
    }
    FAL_DEBUG("=============================================================");
}
#endif /* FAL_DBG_ENABLE */