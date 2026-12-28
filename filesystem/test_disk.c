
#include <stdio.h>

#include "fs_format.h"

int main(void)
{
    const char *path = "storage/virtual_disk.img";

    printf("Creating and formatting MiniFS virtual disk...\n");

    if (fs_format_filesystem(path) != 0)
    {
        printf("Filesystem formatting failed!\n");
        return 1;
    }

    printf("Virtual disk created successfully!\n");
    printf("Superblock initialized successfully!\n");
    printf("Bitmap initialized successfully!\n");
    printf("Inode table initialized successfully!\n");

    printf("\nDisk formatting test completed!\n");

    return 0;
}
