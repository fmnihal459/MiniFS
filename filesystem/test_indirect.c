
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

#include "fs_config.h"
#include "fs_format.h"
#include "fs_file.h"
#include "fs_inode.h"
#include "fs_superblock.h"
#include "fs_bitmap.h"

int main(void)
{
    const char *path = "storage/virtual_disk.img";
    const size_t file_size = 60 * 1024;

    unsigned char *write_buffer = malloc(file_size);
    unsigned char *read_buffer = malloc(file_size);

    if (write_buffer == NULL || read_buffer == NULL)
    {
        printf("Memory allocation failed!\n");
        free(write_buffer);
        free(read_buffer);
        return 1;
    }

    printf("MiniFS Single-Indirect Addressing Test\n");
    printf("--------------------------------------\n");

    /* Prepare recognizable test data. */
    for (size_t i = 0; i < file_size; i++)
        write_buffer[i] = (unsigned char)(i % 251);

    if (fs_format_filesystem(path) != 0)
    {
        printf("Filesystem formatting failed!\n");
        goto failure;
    }

    printf("Filesystem formatted!\n");

    uint32_t inode_num;

    if (fs_create_file(path, FS_ROOT_INODE, "large.txt", &inode_num) != 0)
    {
        printf("File creation failed!\n");
        goto failure;
    }

    printf("Created large.txt, inode: %u\n", inode_num);

    FSSuperblock sb_before;
    FSSuperblock sb_after_write;
    FSSuperblock sb_after_delete;

    if (fs_read_superblock(path, &sb_before) != 0)
        goto failure;

    /* Write 60 KB, exceeding direct-pointer capacity. */
    if (fs_write_file(path, inode_num, write_buffer, file_size) != 0)
    {
        printf("Large file write failed!\n");
        goto failure;
    }

    printf("60 KB file written successfully!\n");

    FSInode inode;

    if (fs_read_inode(path, inode_num, &inode) != 0)
        goto failure;

    if (inode.single_indirect == 0)
    {
        printf("FAIL: Single-indirect pointer was not allocated!\n");
        goto failure;
    }

    printf("Single-indirect pointer verified: block %u\n", inode.single_indirect);

    if (fs_read_superblock(path, &sb_after_write) != 0)
        goto failure;

    printf("Blocks allocated: %u\n",
           sb_before.free_blocks - sb_after_write.free_blocks);

    /* Read the file back. */
    memset(read_buffer, 0, file_size);

    if (fs_read_file(path, inode_num, read_buffer, file_size) != 0)
    {
        printf("Large file read failed!\n");
        goto failure;
    }

    printf("60 KB file read successfully!\n");

    if (memcmp(write_buffer, read_buffer, file_size) != 0)
    {
        printf("FAIL: File contents do not match!\n");
        goto failure;
    }

    printf("Content verification passed!\n");

    /* Delete the file and verify block reclamation. */
    if (fs_delete_file(path, FS_ROOT_INODE, "large.txt") != 0)
    {
        printf("File deletion failed!\n");
        goto failure;
    }

    printf("Large file deleted successfully!\n");

    if (fs_read_superblock(path, &sb_after_delete) != 0)
        goto failure;

    printf("Free blocks before deletion: %u\n", sb_after_write.free_blocks);
    printf("Free blocks after deletion: %u\n", sb_after_delete.free_blocks);

    if (sb_after_delete.free_blocks != sb_before.free_blocks)
    {
        printf("FAIL: Block allocation mismatch after deletion!\n");
        goto failure;
    }

    printf("Block reclamation verified!\n");

    printf("\nSingle-indirect addressing test completed!\n");

    free(write_buffer);
    free(read_buffer);
    return 0;

failure:
    free(write_buffer);
    free(read_buffer);
    return 1;
}
