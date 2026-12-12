#ifndef __BLOCKDEV_H__
#define __BLOCKDEV_H__

#include <stdint.h>
#include <stddef.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

struct blkdev_t {
    const char *name;
    uint32_t block_size;
    uint64_t total_blocks;

    int (*read)(struct blkdev_t *dev, uint64_t lba, uint32_t count, void *buf);
    int (*write)(struct blkdev_t *dev, uint64_t lba, uint32_t count, const void *buf);
    
    struct blkdev_t *next;
    void *prv;
};

int blockdev_register(struct blkdev_t *dev);
struct blkdev_t *blockdev_find(const char *name);

int blkdev_read(struct blkdev_t *dev, uint64_t lba, uint32_t count, void *buf);
int blkdev_write(struct blkdev_t *dev, uint64_t lba, uint32_t count, const void *buf);


#ifdef __cplusplus
}
#endif

#endif /* __BLOCKDEV_H__ */
