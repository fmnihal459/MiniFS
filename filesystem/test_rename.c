#include <stdio.h>
#include <stdint.h>

#include "fs_config.h"
#include "fs_format.h"
#include "fs_inode.h"
#include "fs_directory.h"

#define TEST_DISK "filesystem/test_rename.img"

int main(void)
{
    printf("MiniFS Rename Test\n");
    printf("-------------------\n");

    if (fs_format_filesystem(TEST_DISK) != 0)
    {
        printf("[FAIL] Filesystem formatting\n");
        return 1;
    }

    printf("[PASS] Filesystem formatting\n");

    uint32_t file_inode;

    if (fs_allocate_inode(TEST_DISK, FS_TYPE_FILE, 0, &file_inode) != 0)
    {
        printf("[FAIL] File inode allocation\n");
        return 1;
    }

    if (fs_add_directory_entry(TEST_DISK, 0, "old.txt", file_inode) != 0)
    {
        printf("[FAIL] Directory entry creation\n");
        return 1;
    }

    printf("[PASS] File creation\n");

    if (fs_rename_directory_entry(TEST_DISK, 0, "old.txt", "new.txt") != 0)
    {
        printf("[FAIL] File rename\n");
        return 1;
    }

    printf("[PASS] File rename\n");

    uint32_t found_inode;

    if (fs_find_directory_entry(TEST_DISK, 0, "old.txt", &found_inode) == 0)
    {
        printf("[FAIL] Old filename still exists\n");
        return 1;
    }

    printf("[PASS] Old filename no longer exists\n");

    if (fs_find_directory_entry(TEST_DISK, 0, "new.txt", &found_inode) != 0 ||
        found_inode != file_inode)
    {
        printf("[FAIL] New filename or inode verification\n");
        return 1;
    }

    printf("[PASS] New filename retains original inode\n");

    uint32_t another_inode;

    if (fs_allocate_inode(TEST_DISK, FS_TYPE_FILE, 0, &another_inode) != 0 ||
        fs_add_directory_entry(TEST_DISK, 0, "existing.txt", another_inode) != 0)
    {
        printf("[FAIL] Second file creation\n");
        return 1;
    }

    if (fs_rename_directory_entry(TEST_DISK, 0, "new.txt", "existing.txt") == 0)
    {
        printf("[FAIL] Duplicate filename was accepted\n");
        return 1;
    }

    printf("[PASS] Duplicate filename rejected\n");

    if (fs_rename_directory_entry(TEST_DISK, 0, "missing.txt", "other.txt") == 0)
    {
        printf("[FAIL] Nonexistent filename was accepted\n");
        return 1;
    }

    printf("[PASS] Nonexistent filename rejected\n");

    if (fs_rename_directory_entry(TEST_DISK, 0, "new.txt", "new.txt") != 0)
    {
        printf("[FAIL] Same-name rename\n");
        return 1;
    }

    printf("[PASS] Same-name rename\n");

    if (fs_rename_directory_entry(TEST_DISK, 0, "new.txt", "") == 0)
    {
        printf("[FAIL] Empty filename was accepted\n");
        return 1;
    }

    printf("[PASS] Empty filename rejected\n");

        uint32_t directory_inode;

    if (fs_allocate_inode(TEST_DISK, FS_TYPE_DIRECTORY, 0, &directory_inode) != 0 ||
        fs_add_directory_entry(TEST_DISK, 0, "old_folder", directory_inode) != 0)
    {
        printf("[FAIL] Directory creation\n");
        return 1;
    }

    if (fs_rename_directory_entry(TEST_DISK, 0, "old_folder", "new_folder") != 0)
    {
        printf("[FAIL] Directory rename\n");
        return 1;
    }

    if (fs_find_directory_entry(TEST_DISK, 0, "new_folder", &found_inode) != 0 ||
        found_inode != directory_inode)
    {
        printf("[FAIL] Directory inode verification\n");
        return 1;
    }

    printf("[PASS] Directory rename and inode preservation\n");

    printf("\nAll rename tests passed!\n");

    return 0;
}