#include <stdio.h>
#include <stdint.h>

#include "fs_bitmap.h"
#include "fs_config.h"

int main(void)
{
    uint8_t bitmap[FS_BLOCK_SIZE];

    if (fs_read_bitmap("storage/virtual_disk.img", bitmap) != 0)
    {
        printf("Bitmap reading failed!\n");
        return 1;
    }

    printf("Bitmap Verification Test\n");
    printf("------------------------\n");

    int errors = 0;

    for (uint32_t i = 0; i < FS_TOTAL_BLOCKS; i++)
    {
        int used = (bitmap[i / 8] >> (i % 8)) & 1;

        int expected = (i < FS_DATA_START_BLOCK) ? 1 : 0;

        if (used != expected)
        {
            printf("Mismatch at block %u: expected %d, got %d\n",
                   i, expected, used);

            errors++;
        }
    }

    if (errors == 0)
    {
        printf("Reserved blocks: 6\n");
        printf("Available data blocks: %u\n", FS_DATA_BLOCK_COUNT);
        printf("All %u block bits verified successfully!\n",
               FS_TOTAL_BLOCKS);
    }
    else
    {
        printf("Verification failed: %d mismatches\n", errors);
        return 1;
    }

    return 0;
}