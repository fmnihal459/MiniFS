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
    uint32_t nested_file_inode;
    uint32_t found_inode;

    printf("MiniFS Directory Management Test\n");
    printf("--------------------------------\n");

    /* Format the entire filesystem */
    if (fs_format_filesystem(path) != 0)
        return 1;

    printf("Filesystem formatted!\n");

    /* Create two inodes */
    if (fs_allocate_inode(path, FS_TYPE_FILE, FS_ROOT_INODE, &file_inode) != 0)
        return 1;

    if (fs_allocate_inode(path, FS_TYPE_DIRECTORY, FS_ROOT_INODE, &dir_inode) != 0)
        return 1;

    printf("Created file inode: %u\n", file_inode);
    printf("Created directory inode: %u\n", dir_inode);

    /* Add entries to root */
    if (fs_add_directory_entry(path, FS_ROOT_INODE, "hello.txt", file_inode) != 0)
        return 1;

    printf("Added hello.txt successfully!\n");

    /* A child cannot be added to the wrong parent */
    if (fs_add_directory_entry(path, dir_inode, "wrong_parent.txt", file_inode) == 0)
    {
        printf("ERROR: Added child to the wrong parent!\n");
        return 1;
    }

    printf("Parent-directory consistency verified!\n");

    /* A referenced inode must not be freed */
    if (fs_free_inode(path, file_inode) == 0)
    {
        printf("ERROR: Freed an inode still referenced by a directory!\n");
        return 1;
    }

    printf("Referenced inode protection verified!\n");

    if (fs_add_directory_entry(path, FS_ROOT_INODE, "documents", dir_inode) != 0)
        return 1;

    printf("Added documents successfully!\n");

    /* Create a file inside documents */
    if (fs_allocate_inode(path, FS_TYPE_FILE, dir_inode, &nested_file_inode) != 0)
        return 1;

    if (fs_add_directory_entry(path, dir_inode, "nested.txt", nested_file_inode) != 0)
        return 1;

    printf("Added nested.txt inside documents!\n");

    /* Verify that a non-empty directory cannot be freed */
    if (fs_free_inode(path, dir_inode) == 0)
    {
        printf("ERROR: Freed a non-empty directory!\n");
        return 1;
    }

    printf("Non-empty directory protection verified!\n");

    /* Remove the nested file and release its inode */
    if (fs_remove_directory_entry(path, dir_inode, "nested.txt") != 0)
        return 1;

    if (fs_free_inode(path, nested_file_inode) != 0)
        return 1;

    printf("Nested file removed successfully!\n");

    /* Test duplicate rejection */
    if (fs_add_directory_entry(path, FS_ROOT_INODE, "hello.txt", file_inode) == 0)
        return 1;

    printf("Duplicate filename rejection verified!\n");

    /* Search for hello.txt */
    if (fs_find_directory_entry(path, FS_ROOT_INODE, "hello.txt", &found_inode) != 0)
        return 1;

    printf("Found hello.txt, inode: %u\n", found_inode);

    if (found_inode != file_inode)
        return 1;

    /* Remove hello.txt */
    if (fs_remove_directory_entry(path, FS_ROOT_INODE, "hello.txt") != 0)
        return 1;

    printf("Removed hello.txt successfully!\n");

    /* Verify removal */
    if (fs_find_directory_entry(path, FS_ROOT_INODE, "hello.txt", &found_inode) == 0)
        return 1;

    printf("Removal verification passed!\n");

    /* Check directory is still non-empty because documents remains */
    int empty = fs_is_directory_empty(path, FS_ROOT_INODE);

    if (empty != 0)
    {
        printf("Directory emptiness check failed!\n");
        return 1;
    }

    printf("Non-empty directory check passed!\n");

    /* Test slot reuse */
    if (fs_add_directory_entry(path, FS_ROOT_INODE, "notes.txt", file_inode) != 0)
        return 1;

    printf("Reused directory entry slot successfully!\n");

    /* Remove the remaining entry */
    if (fs_remove_directory_entry(path, FS_ROOT_INODE, "documents") != 0)
    {
        printf("Failed to remove documents!\n");
        return 1;
    }

    if (fs_remove_directory_entry(path, FS_ROOT_INODE, "notes.txt") != 0)
    {
        printf("Failed to remove notes.txt!\n");
        return 1;
    }

    /* Check that the directory is now empty */
    empty = fs_is_directory_empty(path, FS_ROOT_INODE);

    if (empty != 1)
    {
        printf("Empty directory check failed!\n");
        return 1;
    }

    printf("Empty directory check passed!\n");

    printf("\nDirectory management test completed!\n");

    return 0;
}