#include <stdio.h>
#include <stdint.h>

#include "fs_directory.h"
#include "fs_inode.h"
#include "fs_format.h"

int main(void)
{
    const char *path = "storage/virtual_disk.img";

    uint32_t file_inode;
    uint32_t dir_inode;
    uint32_t found_inode;

    printf("MiniFS Directory Management Test\n");
    printf("--------------------------------\n");

    /* Format the entire filesystem */
    if (fs_format_filesystem(path) != 0)
        return 1;

    printf("Filesystem formatted!\n");

    /* Create two inodes */
    if (fs_allocate_inode(path, FS_TYPE_FILE,
                          FS_ROOT_INODE, &file_inode) != 0)
        return 1;

    if (fs_allocate_inode(path, FS_TYPE_DIRECTORY,
                          FS_ROOT_INODE, &dir_inode) != 0)
        return 1;

    printf("Created file inode: %u\n", file_inode);
    printf("Created directory inode: %u\n", dir_inode);

    /* Add entries to root */
    if (fs_add_directory_entry(path, FS_ROOT_INODE,
                               "hello.txt", file_inode) != 0)
        return 1;

    printf("Added hello.txt successfully!\n");

    if (fs_add_directory_entry(path, FS_ROOT_INODE,
                               "documents", dir_inode) != 0)
        return 1;

    printf("Added documents successfully!\n");

    /* Test duplicate rejection */
    if (fs_add_directory_entry(path, FS_ROOT_INODE,
                               "hello.txt", file_inode) == 0)
        return 1;

    printf("Duplicate filename rejection verified!\n");

    /* Search for hello.txt */
    if (fs_find_directory_entry(path, FS_ROOT_INODE,
                                "hello.txt", &found_inode) != 0)
        return 1;

    printf("Found hello.txt, inode: %u\n", found_inode);

    if (found_inode != file_inode)
        return 1;

    /* Remove hello.txt */
    if (fs_remove_directory_entry(path, FS_ROOT_INODE,
                                  "hello.txt") != 0)
        return 1;

    printf("Removed hello.txt successfully!\n");

    /* Verify removal */
    if (fs_find_directory_entry(path, FS_ROOT_INODE,
                                "hello.txt", &found_inode) == 0)
        return 1;

    printf("Removal verification passed!\n");

    /* Test slot reuse */
    if (fs_add_directory_entry(path, FS_ROOT_INODE,
                               "notes.txt", file_inode) != 0)
        return 1;

    printf("Reused directory entry slot successfully!\n");

    printf("\nDirectory management test completed!\n");

    return 0;
}