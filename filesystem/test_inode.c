#include <stdio.h>
#include <stdint.h>

#include "fs_inode.h"
#include "fs_superblock.h"
#include "fs_format.h"

int main(void)
{
    const char *path = "storage/virtual_disk.img";

    uint32_t file_inode, dir_inode;
    FSInode inode;
    FSSuperblock sb;

    printf("MiniFS Inode Management Test\n");
    printf("----------------------------\n");

    /* Format the entire filesystem */
    if (fs_format_filesystem(path) != 0)
        return 1;

    printf("Filesystem formatted successfully!\n");

    /* Verify root inode */
    if (fs_read_inode(path, FS_ROOT_INODE, &inode) != 0)
        return 1;

    printf("Root inode type: %u\n", inode.type);

    /* Allocate a file inode */
    if (fs_allocate_inode(path, FS_TYPE_FILE,
                          FS_ROOT_INODE, &file_inode) != 0)
        return 1;

    printf("Allocated file inode: %u\n", file_inode);

    /* Allocate a directory inode */
    if (fs_allocate_inode(path, FS_TYPE_DIRECTORY,
                          FS_ROOT_INODE, &dir_inode) != 0)
        return 1;

    printf("Allocated directory inode: %u\n", dir_inode);

    /* Read and verify file inode */
    if (fs_read_inode(path, file_inode, &inode) != 0)
        return 1;

    printf("File inode type: %u\n", inode.type);
    printf("File permissions: %o\n", inode.permissions);

    /* Check free inode counter */
    if (fs_read_superblock(path, &sb) != 0)
        return 1;

    printf("Free inodes after allocation: %u\n", sb.free_inodes);

    /* Free file inode */
    if (fs_free_inode(path, file_inode) != 0)
        return 1;

    printf("File inode freed successfully!\n");

    /* Free directory inode */
    if (fs_free_inode(path, dir_inode) != 0)
        return 1;

    printf("Directory inode freed successfully!\n");

    /* Verify final counter */
    if (fs_read_superblock(path, &sb) != 0)
        return 1;

    printf("Free inodes after freeing: %u\n", sb.free_inodes);

    /* Verify root cannot be freed */
    if (fs_free_inode(path, FS_ROOT_INODE) == 0)
        return 1;

    printf("Root inode protection verified!\n");

    printf("\nInode management test completed!\n");

    return 0;
}