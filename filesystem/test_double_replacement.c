#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "fs_file.h"
#include "fs_format.h"
#include "fs_inode.h"
#include "fs_superblock.h"
#include "fs_config.h"

#define LARGE_SIZE (5 * 1024 * 1024)

int main(void)
{
    const char *path = "storage/virtual_disk.img";
    const char *small_data = "Replaced double-indirect file!";

    uint32_t inode_num;
    FSSuperblock sb_before, sb_after;
    FSInode inode;

    unsigned char *large_data = malloc(LARGE_SIZE);

    printf("MiniFS Double-Indirect Replacement Test\n");
    printf("----------------------------------------\n");

    if (large_data == NULL)
    {
        printf("Memory allocation failed!\n");
        return 1;
    }

    for (size_t i = 0; i < LARGE_SIZE; i++)
        large_data[i] = (unsigned char)((i * 17) % 251);

    if (fs_format_filesystem(path) != 0)
        goto failure;

    printf("Filesystem formatted!\n");

    if (fs_create_file(path, FS_ROOT_INODE,
                       "replacement.txt", &inode_num) != 0)
        goto failure;

    if (fs_read_superblock(path, &sb_before) != 0)
        goto failure;

    if (fs_write_file(path, inode_num,
                      large_data, LARGE_SIZE) != 0)
        goto failure;

    printf("5 MB file written successfully!\n");

    if (fs_read_inode(path, inode_num, &inode) != 0)
        goto failure;

    if (inode.double_indirect == 0)
    {
        printf("Double-indirect pointer missing!\n");
        goto failure;
    }

    printf("Double-indirect structure verified!\n");

    if (fs_write_file(path, inode_num,
                      (const unsigned char *)small_data,
                      strlen(small_data)) != 0)
    {
        printf("File replacement failed!\n");
        goto failure;
    }

    printf("5 MB file replaced with small file!\n");

    if (fs_read_inode(path, inode_num, &inode) != 0)
        goto failure;

    if (inode.double_indirect != 0 ||
        inode.single_indirect != 0 ||
        inode.size != strlen(small_data))
    {
        printf("Old indirect pointers were not cleared!\n");
        goto failure;
    }

    printf("Old indirect pointers cleared successfully!\n");

    char read_buffer[128] = {0};

    if (fs_read_file(path, inode_num,
                     (unsigned char *)read_buffer,
                     sizeof(read_buffer)) != 0)
        goto failure;

    if (strcmp(read_buffer, small_data) != 0)
    {
        printf("Replacement content verification failed!\n");
        goto failure;
    }

    printf("Replacement content verified!\n");

    if (fs_read_superblock(path, &sb_after) != 0)
        goto failure;

    printf("Free blocks before replacement: %u\n",
           sb_before.free_blocks);

    printf("Free blocks after replacement:  %u\n",
           sb_after.free_blocks);

    if (sb_after.free_blocks != sb_before.free_blocks - 1)
    {
        printf("Block reclamation verification failed!\n");
        goto failure;
    }

    printf("Double-indirect block reclamation verified!\n");
    printf("\nDouble-indirect replacement test passed!\n");

    free(large_data);
    return 0;

failure:
    free(large_data);
    return 1;
}