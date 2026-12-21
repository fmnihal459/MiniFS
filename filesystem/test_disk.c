#include <stdio.h>

#include "fs_disk.h"
#include "fs_superblock.h"

int main(void)
{
    const char *path = "storage/virtual_disk.img";

    printf("Creating MiniFS virtual disk...\n");

    if (fs_create_disk(path) != 0)
    {
        printf("Disk creation failed!\n");
        return 1;
    }

    printf("Virtual disk created successfully!\n");

    printf("Writing superblock...\n");

    if (fs_write_superblock(path) != 0)
    {
        printf("Superblock initialization failed!\n");
        return 1;
    }

    printf("Superblock initialized successfully!\n");

    return 0;
}