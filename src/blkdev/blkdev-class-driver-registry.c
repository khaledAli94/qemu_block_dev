/* blkdev-class-driver-registry.c */
#include <blkdev.h>

static struct blkdev_t *__bdev_list = NULL;

struct blkdev_t *first_blkdev()
{
    return __bdev_list;
}

struct blkdev_t *find_blockdev(const char *name)
{
    if (!name)
        return NULL;

    for (struct blkdev_t *blkdev = __bdev_list; blkdev; blkdev = blkdev->next) {
        if (blkdev->name && strcmp(blkdev->name, name) == 0)
            return blkdev;
    }
    return NULL;
}

int register_blkdev(struct blkdev_t *blkdev)
{
    if (!blkdev || !blkdev->name)
        return -1;
    
    /* Prevent duplicate registration */
    if (find_blockdev(blkdev->name) != NULL)
        return -2;
    
    if (!blkdev->read || blkdev->block_size == 0)
        return -3;

    blkdev->next = __bdev_list;
    __bdev_list = blkdev;
    return 0;
}

void unregister_blkdev(struct blkdev_t *blkdev)
{
    if (!blkdev)
        return;

    struct blkdev_t **pp = &__bdev_list;
    while (*pp) {
        if (*pp == blkdev) {
            *pp = blkdev->next;
            blkdev->next = NULL;
            break;
        }
        pp = &(*pp)->next;
    }
}
