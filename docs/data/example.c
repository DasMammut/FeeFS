#include "rfs.h"
#include <stdio.h>

static void check(TFS_ERROR status)
{
    if (status != FSE_SUCCESS) {
        fprintf(stderr, "FeeFS status %d\n", (int)status);
        exit(EXIT_FAILURE);
    }
}

int main(void)
{
    static uint8_t image[4096], relocated[sizeof image];
    TRFS_FILE *handle;
    uint8_t data[3];
    uint64_t count;
    const uint8_t message[] = {0x41, 0x00, 0x42};

    check(FS_formatDrive(image, sizeof image));
    check(FS_mountDrive(image));
    RFS_reset();
    check(RFS_createFolder("/docs"));
    check(RFS_changeDir("/docs"));

    check(RFS_openFile("note", RFS_MODE_CREATE, &handle));
    check(RFS_writeFile(handle, 0, message, sizeof message));
    check(RFS_closeFile(handle)); /* Flushes dirty data into the image. */

    memcpy(relocated, image, sizeof image);
    check(FS_mountDrive(relocated));
    RFS_reset();
    check(RFS_openFile("/docs/note", RFS_MODE_READ, &handle));
    check(RFS_readFile(handle, 0, data, sizeof data, &count));
    check(RFS_closeFile(handle));
    if (count != sizeof message || memcmp(data, message, sizeof data))
        return EXIT_FAILURE;

    check(RFS_deleteFile("/docs/note"));
    check(RFS_deleteFolder("/docs"));
    RFS_reset();
    puts("FeeFS example verified");
    return EXIT_SUCCESS;
}
