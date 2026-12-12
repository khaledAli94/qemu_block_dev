#include <main.h>

/*
=== FILES ===
[FS] FAT16 Root LBA: 608, sectors: 32
[DIR]  SYSTEM~1 (0 bytes)
[FILE] LONG_F~1.TXT (63 bytes)
[FILE] TEST.TXT (24 bytes)
[FILE] 1920X1~2.BMP (6220854 bytes)
[FILE] 480X27~1.BMP (388854 bytes)
=================
*/

static void format_83_name(const char *path, unsigned len, char dest[11]) {
    int i = 0, j = 0;
    memset(dest, ' ', 11);

    // Copy name part
    while (i < len && path[i] != '.' && j < 8) {
        char c = path[i++];
        if (c >= 'a' && c <= 'z') c -= 32;
        dest[j++] = c;
    }
    // Skip dot
    while (i < len && path[i] != '.') i++;
    if (i < len && path[i] == '.') i++;
    // Copy extension
    j = 8;
    while (i < len && j < 11) {
        char c = path[i++];
        if (c >= 'a' && c <= 'z') c -= 32;
        dest[j++] = c;
    }
}

// Aligned buffers are mandatory for DMA/Cache consistency
uint8_t buf_read[512] __attribute__((aligned(32)));
uint8_t buf_write[1024] __attribute__((aligned(32)));

int main(void) {
    struct sdhci_device sd0 = {0};
    struct blkdev_t   sd0_bdev;
    struct fat_fs_t     fs;
    struct fat_file_t   file;
    int res;

    printf("\r\n=== FAT DECOUPLED BLOCKDEV  ===\r\n");

    // 0. Initialize Hardware Driver & Register Block Device
    printf("[0/4] Initializing SDHCI Block Device...\r\n");
    res = sdhc_init(&sd0, &sd0_bdev);
    if (res != 0) {
        printf("FAIL: sdhc_init error code %d\r\n", res);
        return -1;
    }

    struct blkdev_t *bdev = blockdev_find("sdhc0");
    if (!bdev) {
        printf("FAIL: blockdev 'sdhc0' not found in registry\r\n");
        return -1;
    }
    printf("PASS: Registered '%s' (block_size=%u)\r\n", bdev->name, bdev->block_size);

    // 1. Mount Filesystem via abstract blkdev_t
    printf("[1/4] Mounting FAT on %s...\r\n", bdev->name);
    res = fat_mount(&fs, bdev);
    if (res != 0) {
        printf("FAIL: Mount error code %d\r\n", res);
        return -1;
    }
    printf("PASS: Mounted. Root LBA: %u, Root Cluster: %u\r\n",
           fs.root_dir_lba, fs.root_cluster);

    // 2. Read Test (LFN + SFN + Seek)
    const char *fname = "480x272bmp24.bmp"; // Tests LFN resolution -> 480X27~1.BMP
    printf("[2/4] Opening %s...\r\n", fname);

    res = fat_open(&fs, fname, &file);
    if (res == 0) {
        printf("PASS: File Open. Size: %u bytes (expected 388854)\r\n", file.size);

        memset(buf_read, 0, 512);
        int bytes = fat_read(&fs, &file, buf_read, 512);
        printf("Read %d bytes. BMP Header: %c%c\r\n", bytes, buf_read[0], buf_read[1]);

        printf("Testing Seek to offset 0x50...\r\n");
        if (fat_seek(&fs, &file, 0x50) == 0) {
            fat_read(&fs, &file, buf_read, 4);
            printf("Bytes at offset 0x50: 0x%02X 0x%02X 0x%02X 0x%02X\r\n",
                   buf_read[0], buf_read[1], buf_read[2], buf_read[3]);
        } else {
            printf("FAIL: Seek error.\r\n");
        }
        fat_close(&fs, &file);
    } else {
        printf("WARN: %s not found (Code %d). Skipping Read Test.\r\n", fname, res);
    }

    // 3. Write Test (WRITE.TXT)
    printf("[3/4] Writing 1024 bytes to WRITE.TXT...\r\n");
    memset(buf_write, 'A', 512);
    memset(buf_write + 512, 'B', 512);

    res = fat_open(&fs, "WRITE.TXT", &file);
    if (res != 0) {
        printf("File not found, creating new...\r\n");
        res = fat_create(&fs, "WRITE.TXT", &file);
    }

    if (res == 0) {
        int written = fat_write(&fs, &file, buf_write, 1024);
        printf("Written %d bytes.\r\n", written);
        fat_close(&fs, &file);
        printf("PASS: File closed and FAT flushed.\r\n");
    } else {
        printf("FAIL: Could not open/create WRITE.TXT (Code %d)\r\n", res);
        return -1;
    }

    // 4. Verify Data Integrity
    printf("[4/4] Verifying WRITE.TXT...\r\n");
    res = fat_open(&fs, "WRITE.TXT", &file);
    if (res != 0) {
        printf("FAIL: Could not re-open WRITE.TXT\r\n");
        return -1;
    }

    memset(buf_read, 0, 512);
    fat_read(&fs, &file, buf_read, 512);
    if (memcmp(buf_read, buf_write, 512) != 0) {
        printf("FAIL: Data Mismatch in Sector 1\r\n");
    } else {
        printf("PASS: Sector 1 Data Verified ('A' x 512).\r\n");
    }

    memset(buf_read, 0, 512);
    fat_read(&fs, &file, buf_read, 512);
    if (memcmp(buf_read, buf_write + 512, 512) != 0) {
        printf("FAIL: Data Mismatch in Sector 2\r\n");
    } else {
        printf("PASS: Sector 2 Data Verified ('B' x 512).\r\n");
    }
    fat_close(&fs, &file);

    return 0;
}