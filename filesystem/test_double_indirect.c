
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "fs_file.h"
#include "fs_format.h"
#include "fs_inode.h"
#include "fs_superblock.h"
#include "fs_config.h"

#define TEST_SIZE (5 * 1024 * 1024)

int main(void)
{
    const char *path = "storage/virtual_disk.img";

    uint32_t inode_num;
    FSSuperblock sb_before, sb_after;
    FSInode inode;

    unsigned char *write_buffer = malloc(TEST_SIZE);
    unsigned char *read_buffer = malloc(TEST_SIZE);

    printf("MiniFS Double-Indirect Addressing Test\n");
    printf("---------------------------------------\n");

    if (write_buffer == NULL || read_buffer == NULL)
    {
        printf("Memory allocation failed!\n");
        free(write_buffer);
        free(read_buffer);
        return 1;
    }

    /* Prepare test data. */
    for (size_t i = 0; i < TEST_SIZE; i++)
        write_buffer[i] = (unsigned char)((i * 13) % 251);

    if (fs_format_filesystem(path) != 0)
    {
        printf("Filesystem formatting failed!\n");
        goto failure;
    }

    printf("Filesystem formatted!\n");

    if (fs_create_file(path, FS_ROOT_INODE,
                       "huge.txt", &inode_num) != 0)
    {
        printf("File creation failed!\n");
        goto failure;
    }

    printf("Created huge.txt, inode: %u\n", inode_num);

    /* Record free blocks after directory allocation. */
    if (fs_read_superblock(path, &sb_before) != 0)
        goto failure;

    /* Write a 5 MB file. */
    if (fs_write_file(path, inode_num,
                      write_buffer, TEST_SIZE) != 0)
    {
        printf("5 MB file write failed!\n");
        goto failure;
    }

    printf("5 MB file written successfully!\n");

    /* Verify inode addressing pointers. */
    if (fs_read_inode(path, inode_num, &inode) != 0)
        goto failure;

    if (inode.single_indirect == 0 ||
        inode.double_indirect == 0)
    {
        printf("Indirect pointer verification failed!\n");
        goto failure;
    }

    printf("Single-indirect pointer: %u\n",
           inode.single_indirect);

    printf("Double-indirect root pointer: %u\n",
           inode.double_indirect);

    /* Read the file back. */
    memset(read_buffer, 0, TEST_SIZE);

    if (fs_read_file(path, inode_num,
                     read_buffer, TEST_SIZE) != 0)
    {
        printf("5 MB file read failed!\n");
        goto failure;
    }

    printf("5 MB file read successfully!\n");

    if (memcmp(write_buffer, read_buffer, TEST_SIZE) != 0)
    {
        printf("Content verification failed!\n");
        goto failure;
    }

    printf("Content verification passed!\n");

    /* Verify block allocation. */
    if (fs_read_superblock(path, &sb_after) != 0)
        goto failure;

    uint32_t allocated =
        sb_before.free_blocks - sb_after.free_blocks;

    printf("Blocks allocated: %u\n", allocated);

    /* 1280 data blocks + 3 pointer blocks. */
    if (allocated != 1283)
    {
        printf("Unexpected block allocation count!\n");
        goto failure;
    }

    printf("Block allocation verified!\n");

    /* Delete the large file. */
    if (fs_delete_file(path, FS_ROOT_INODE, "huge.txt") != 0)
    {
        printf("Large file deletion failed!\n");
        goto failure;
    }

    printf("Large file deleted successfully!\n");

    if (fs_read_superblock(path, &sb_after) != 0)
        goto failure;

    printf("Free blocks before deletion: %u\n",
           sb_before.free_blocks - 1);

    printf("Free blocks after deletion:  %u\n",
           sb_after.free_blocks);

    if (sb_before.free_blocks != sb_after.free_blocks)
    {
        printf("Block reclamation verification failed!\n");
        goto failure;
    }

    printf("Block reclamation verified!\n");

    printf("\nDouble-indirect addressing test completed successfully!\n");

    free(write_buffer);
    free(read_buffer);

    return 0;

failure:
    free(write_buffer);
    free(read_buffer);
    return 1;
}
