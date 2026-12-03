#include "pixcopyproc.h"

#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void test_rotation_90(void)
{
    const pixcopy_config_t config = {2U, 2U, 2U, 2U, 90U, 1U};
    const uint8_t source[16] = {
        1U, 0U, 0U, 0U, 2U, 0U, 0U, 0U,
        3U, 0U, 0U, 0U, 4U, 0U, 0U, 0U
    };
    uint8_t destination[16] = {0U};
    char error[128];
    const uint8_t expected[16] = {
        3U, 0U, 0U, 0U, 1U, 0U, 0U, 0U,
        4U, 0U, 0U, 0U, 2U, 0U, 0U, 0U
    };

    assert(pixcopy_copy_frame(&config, source, destination, sizeof(source),
                              sizeof(destination), error, sizeof(error)) == 0);
    assert(memcmp(destination, expected, sizeof(expected)) == 0);
}

static void test_invalid_aspect_ratio(void)
{
    const pixcopy_config_t config = {640U, 480U, 640U, 480U, 90U, 1U};
    char error[128];

    assert(pixcopy_validate_config(&config, error, sizeof(error)) != 0);
}

int main(void)
{
    test_rotation_90();
    test_invalid_aspect_ratio();
    (void)puts("PixCopyProc tests passed");
    return 0;
}
