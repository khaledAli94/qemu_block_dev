/* blkdev.c */
#include <blkdev.h>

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