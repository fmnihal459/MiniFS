
#include <stdio.h>

#include "fs_config.h"
#include "fs_format.h"
#include "fs_superblock.h"
#include "fs_inode.h"

int main(void)
{
    const char *path = "storage/virtual_disk.img";

    FSSuperblock sb;
    FSInode root;

    printf("MiniFS Format Test\n");
    printf("------------------\n");

    if (fs_format_filesystem(path) != 0) {
        printf("Filesystem formatting failed!\n");
        return 1;
    }

    printf("Filesystem formatted successfully!\n");

    if (fs_read_superblock(path, &sb) != 0) {
        printf("Superblock read failed!\n");
        return 1;
    }

    if (fs_read_inode(path, FS_ROOT_INODE, &root) != 0) {
        printf("Root inode read failed!\n");
        return 1;
    }

    printf("Free blocks: %u\n", sb.free_blocks);
    printf("Free inodes: %u\n", sb.free_inodes);
    printf("Root inode type: %u\n", root.type);

    if (sb.free_blocks != FS_DATA_BLOCK_COUNT ||
        sb.free_inodes != FS_INODE_COUNT - 1 ||
        root.type != FS_TYPE_DIRECTORY) {
        printf("Formatting verification failed!\n");
        return 1;
    }

    printf("\nAll formatting checks passed!\n");

    return 0;
}
