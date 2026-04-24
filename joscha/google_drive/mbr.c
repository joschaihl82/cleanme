#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <sys/ioctl.h>
#include <linux/hdreg.h>

#define SECTOR_SIZE 512
#define MAX_CYLINDERS 1024
#define MAX_HEADS 255
#define SECTOR 1 // Always start with the first sector for MBR

typedef struct {
    int cylinder;
    int head;
} CHS;

long CHS_to_LBA(CHS chs, int heads, int sectors_per_track) {
    return (chs.cylinder * heads + chs.head) * sectors_per_track + (SECTOR - 1);
}

int read_sector(int fd, CHS chs, int heads, int sectors_per_track, unsigned char *buffer) {
    long lba = CHS_to_LBA(chs, heads, sectors_per_track);
    off_t offset = lseek(fd, lba * SECTOR_SIZE, SEEK_SET);
    if (offset == (off_t)-1) {
        perror("lseek");
        return -1;
    }
    ssize_t bytes_read = read(fd, buffer, SECTOR_SIZE);
    if (bytes_read != SECTOR_SIZE) {
        perror("read");
        return -1;
    }
    return 0;
}

void write_mbr_to_file(const char *filename, unsigned char *buffer) {
    FILE *file = fopen(filename, "wb");
    if (!file) {
        perror("fopen");
        return;
    }
    fwrite(buffer, 1, SECTOR_SIZE, file);
    fclose(file);
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <device>\n", argv[0]);
        return EXIT_FAILURE;
    }

    char *device = argv[1];
    int fd = open(device, O_RDONLY);
    if (fd == -1) {
        perror("open");
        return EXIT_FAILURE;
    }

    struct hd_geometry geo;
    if (ioctl(fd, HDIO_GETGEO, &geo) == -1) {
        perror("ioctl");
        close(fd);
        return EXIT_FAILURE;
    }

    int heads = geo.heads;
    int sectors_per_track = geo.sectors;

    unsigned char buffer[SECTOR_SIZE];
    int count = 0;

    for (int cylinder = 0; cylinder < MAX_CYLINDERS; cylinder++) {
        for (int head = 0; head < heads; head++) {
            CHS chs = {cylinder, head};
            if (read_sector(fd, chs, heads, sectors_per_track, buffer) == 0) {
                char filename[256];
                snprintf(filename, sizeof(filename), "mbr_%d_%d.bin", cylinder, head);
                write_mbr_to_file(filename, buffer);
                printf("MBR saved to %s\n", filename);
                count++;
            }
        }
    }

    close(fd);
    printf("Total MBRs found and saved: %d\n", count);
    return EXIT_SUCCESS;
}
