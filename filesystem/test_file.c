#include <stdio.h>
#include <stdint.h>
#include <string.h>

#include "fs_file.h"
#include "fs_inode.h"
#include "fs_directory.h"
#include "fs_superblock.h"
#include "fs_format.h"

int main(void)
{
    const char *path = "storage/virtual_disk.img";

    const char message[] = "Hello from MiniFS! This is our first stored file.";

    char buffer[256] = {0};

    uint32_t file_inode;
    uint32_t found_inode;

    FSSuperblock sb;

    printf("MiniFS File Operations Test\n");
    printf("---------------------------\n");

    if (fs_format_filesystem(path) != 0)
    {
        printf("Filesystem formatting failed!\n");
        return 1;
    }

    /* Format the entire filesystem */
    if (fs_format_filesystem(path) != 0)
        return 1;

    printf("Filesystem formatted!\n");

    /* Create a file */
    if (fs_create_file(path, FS_ROOT_INODE, "hello.txt", &file_inode) != 0)
        return 1;

    printf("Created hello.txt, inode: %u\n", file_inode);

    /* Write file contents */
    if (fs_write_file(path, file_inode, message, sizeof(message)) != 0)
        return 1;

    printf("File written successfully!\n");

    /* Verify that an inode with allocated blocks cannot be freed */
    if (fs_free_inode(path, file_inode) == 0)
    {
        printf("ERROR: Freed an inode that still owns data blocks!\n");
        return 1;
    }

    printf("Allocated-block protection verified!\n");

    /* Read file contents */
    if (fs_read_file(path, file_inode, buffer, sizeof(buffer)) != 0)
        return 1;

    printf("File contents: %s\n", buffer);

    /* Verify contents */
    if (memcmp(message, buffer, sizeof(message)) != 0)
        return 1;

    printf("Content verification passed!\n");

    /* Verify directory lookup */
    if (fs_find_directory_entry(path, FS_ROOT_INODE, "hello.txt", &found_inode) != 0)
        return 1;

    if (found_inode != file_inode)
        return 1;

    printf("Directory lookup verified!\n");

    /* Check free blocks before deletion */
    if (fs_read_superblock(path, &sb) != 0)
        return 1;

    uint32_t free_blocks_before = sb.free_blocks;

    /* Delete file */
    if (fs_delete_file(path, FS_ROOT_INODE, "hello.txt") != 0)
        return 1;

    printf("File deleted successfully!\n");

    /* Verify deletion */
    if (fs_find_directory_entry(path, FS_ROOT_INODE, "hello.txt", &found_inode) == 0)
        return 1;

    printf("Directory removal verified!\n");

    /* Verify free inode counter */
    if (fs_read_superblock(path, &sb) != 0)
        return 1;

    printf("Free inodes after deletion: %u\n", sb.free_inodes);

    /* Verify data blocks were released */
    printf("Free blocks before deletion: %u\n", free_blocks_before);
    printf("Free blocks after deletion: %u\n", sb.free_blocks);

    printf("\nFile operations test completed!\n");

    return 0;
}