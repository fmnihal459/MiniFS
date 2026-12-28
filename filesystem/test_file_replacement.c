
#include <stdio.h>
#include <stdint.h>
#include <string.h>

#include "fs_file.h"
#include "fs_format.h"
#include "fs_inode.h"
#include "fs_superblock.h"
#include "fs_config.h"

#define TEST_SIZE (70 * 1024)

int main(void)
{
    const char *path = "storage/virtual_disk.img";

    uint32_t inode_num;
    FSSuperblock sb_before, sb_after;
    FSInode inode;

    unsigned char small_data[] = "Small file contents";
    unsigned char new_small_data[] = "Replacement small contents";

    unsigned char large_data[TEST_SIZE];
    unsigned char second_large_data[TEST_SIZE];
    unsigned char read_buffer[TEST_SIZE];

    printf("MiniFS File Replacement Test\n");
    printf("----------------------------\n");

    /* Prepare two different large-file contents. */
    for (size_t i = 0; i < TEST_SIZE; i++)
    {
        large_data[i] = (unsigned char)(i % 251);
        second_large_data[i] = (unsigned char)((i * 7) % 253);
    }

    if (fs_format_filesystem(path) != 0)
    {
        printf("Filesystem formatting failed!\n");
        return 1;
    }

    printf("Filesystem formatted!\n");


    if (fs_create_file(path, FS_ROOT_INODE,
                       "replacement.txt", &inode_num) != 0)
    {
        printf("File creation failed!\n");
        return 1;
    }

    printf("Created replacement.txt, inode: %u\n", inode_num);

    if (fs_read_superblock(path, &sb_before) != 0)
        return 1;

    /* Test 1: Write a small file. */
    if (fs_write_file(path, inode_num,
                      small_data, sizeof(small_data)) != 0)
    {
        printf("Initial small-file write failed!\n");
        return 1;
    }

    printf("Initial small file written successfully!\n");

    /* Test 2: Replace small file with a large file. */
    if (fs_write_file(path, inode_num,
                      large_data, sizeof(large_data)) != 0)
    {
        printf("Small-to-large replacement failed!\n");
        return 1;
    }

    if (fs_read_inode(path, inode_num, &inode) != 0 ||
        inode.single_indirect == 0)
    {
        printf("Indirect pointer allocation failed!\n");
        return 1;
    }

    printf("Small-to-large replacement passed!\n");

    memset(read_buffer, 0, sizeof(read_buffer));

    if (fs_read_file(path, inode_num,
                     read_buffer, sizeof(read_buffer)) != 0 ||
        memcmp(read_buffer, large_data, sizeof(large_data)) != 0)
    {
        printf("Large-file content verification failed!\n");
        return 1;
    }

    printf("Large-file content verified!\n");

    /* Test 3: Replace one large file with another. */
    if (fs_write_file(path, inode_num,
                      second_large_data,
                      sizeof(second_large_data)) != 0)
    {
        printf("Large-to-large replacement failed!\n");
        return 1;
    }

    memset(read_buffer, 0, sizeof(read_buffer));

    if (fs_read_file(path, inode_num,
                     read_buffer, sizeof(read_buffer)) != 0 ||
        memcmp(read_buffer, second_large_data,
               sizeof(second_large_data)) != 0)
    {
        printf("Second large-file verification failed!\n");
        return 1;
    }

    printf("Large-to-large replacement passed!\n");

    /* Test 4: Replace large file with a small file. */
    if (fs_write_file(path, inode_num,
                      new_small_data,
                      sizeof(new_small_data)) != 0)
    {
        printf("Large-to-small replacement failed!\n");
        return 1;
    }

    if (fs_read_inode(path, inode_num, &inode) != 0 ||
        inode.single_indirect != 0)
    {
        printf("Old indirect pointer was not cleared!\n");
        return 1;
    }

    memset(read_buffer, 0, sizeof(read_buffer));

    if (fs_read_file(path, inode_num,
                     read_buffer, sizeof(read_buffer)) != 0 ||
        memcmp(read_buffer, new_small_data,
               sizeof(new_small_data)) != 0)
    {
        printf("Small-file content verification failed!\n");
        return 1;
    }

    printf("Large-to-small replacement passed!\n");

    /* Test 5: Replace the file with empty content. */
    if (fs_write_file(path, inode_num, NULL, 0) != 0)
    {
        printf("Empty-file replacement failed!\n");
        return 1;
    }

    if (fs_read_inode(path, inode_num, &inode) != 0 ||
        inode.size != 0 || inode.single_indirect != 0)
    {
        printf("Empty-file inode verification failed!\n");
        return 1;
    }

    if (fs_read_file(path, inode_num,
                     read_buffer, sizeof(read_buffer)) != 0)
    {
        printf("Empty-file read failed!\n");
        return 1;
    }

    printf("Empty-file replacement passed!\n");

    /* Verify that all allocated data blocks were reclaimed. */
    if (fs_read_superblock(path, &sb_after) != 0)
        return 1;

    printf("Free blocks before testing: %u\n", sb_before.free_blocks);
    printf("Free blocks after testing:  %u\n", sb_after.free_blocks);

    if (sb_before.free_blocks != sb_after.free_blocks)
    {
        printf("Block reclamation verification failed!\n");
        return 1;
    }

    printf("Block reclamation verified!\n");

    printf("\nAll file replacement tests completed successfully!\n");

    return 0;
}
