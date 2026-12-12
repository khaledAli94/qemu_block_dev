/* blkdev.c */
#include <blkdev.h>

static struct blkdev_t *__bdev_list = NULL;

int blockdev_register(struct blkdev_t *dev)
{
    if (!dev || !dev->name || !dev->read || dev->block_size == 0)
        return -1;

    /* Prevent duplicate registration */
    if (blockdev_find(dev->name) != NULL)
        return -2;

    dev->next = __bdev_list;
    __bdev_list = dev;
    return 0;
}

struct blkdev_t *blockdev_find(const char *name)
{
    if (!name) return NULL;

    for (struct blkdev_t *curr = __bdev_list; curr != NULL; curr = curr->next) {
        if (strcmp(curr->name, name) == 0) {
            return curr;
        }
    }
    return NULL;
}

/* end of registery functions */

int blkdev_read(struct blkdev_t *dev, uint64_t lba, uint32_t count, void *buf)
{
    if (!dev || !dev->read || !buf)
        return -1;

    if (count == 0)
        return 0;

    /* Bounds check if driver reported total_blocks */
    if (dev->total_blocks > 0 && (lba + count > dev->total_blocks))
        return -2;

    return dev->read(dev, lba, count, buf);
}

int blkdev_write(struct blkdev_t *dev, uint64_t lba, uint32_t count, const void *buf)
{
    if (!dev || !dev->write || !buf)
        return -1;

    if (count == 0)
        return 0;

    if (dev->total_blocks > 0 && (lba + count > dev->total_blocks))
        return -2;

    return dev->write(dev, lba, count, buf);
}