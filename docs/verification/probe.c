/* Compile with -I pointing to a FeeFS source copy. Include fs.c for ABI inspection. */
#include <assert.h>
#include <inttypes.h>
#include <stddef.h>
#include <stdio.h>
#include "fs.c"
#include "rfs.h"

#define OK(call) assert((call) == FSE_SUCCESS)
#define FIELD(type, field) printf(#type "." #field "=%zu\n", offsetof(type, field))

static void measure_abi(void)
{
    printf("ABI sizes: disk=%zu block=%zu entry=%zu folder=%zu API-file=%zu handle=%zu bool=%zu pointer=%zu\n",
           sizeof(THeaderDisk), sizeof(THeaderBlock), sizeof(TFolderRecord),
           sizeof(TFolder), sizeof(TFS_FILE), sizeof(TRFS_FILE), sizeof(bool), sizeof(void *));
    printf("ABI alignment: disk=%zu block=%zu entry=%zu folder=%zu API-file=%zu handle=%zu\n",
           _Alignof(THeaderDisk), _Alignof(THeaderBlock), _Alignof(TFolderRecord),
           _Alignof(TFolder), _Alignof(TFS_FILE), _Alignof(TRFS_FILE));
    FIELD(THeaderDisk, CHECK); FIELD(THeaderDisk, diskSize);
    FIELD(THeaderDisk, startRootBlockAddr); FIELD(THeaderDisk, blockCount);
    FIELD(THeaderDisk, freeSize);
    FIELD(THeaderBlock, blockSize); FIELD(THeaderBlock, nextBlockAddr);
    FIELD(THeaderBlock, nextRecordBlockAddr); FIELD(THeaderBlock, deadSize);
    FIELD(THeaderBlock, free); FIELD(THeaderBlock, data);
    FIELD(TFolderRecord, startBlockAddr); FIELD(TFolderRecord, sizeBytes);
    FIELD(TFolderRecord, blockCount); FIELD(TFolderRecord, folder);
    FIELD(TFolderRecord, ownRootFolder);
    FIELD(TFolder, sizeBytes); FIELD(TFolder, blockCount);
    FIELD(TFolder, entryCount); FIELD(TFolder, records);
    FIELD(TFS_FILE, name); FIELD(TFS_FILE, size); FIELD(TFS_FILE, data);
    FIELD(TRFS_FILE, dir); FIELD(TRFS_FILE, file); FIELD(TRFS_FILE, capacity);
    FIELD(TRFS_FILE, writable); FIELD(TRFS_FILE, dirty);
}

static THeaderDisk header(const uint8_t *image)
{
    THeaderDisk value;
    memcpy(&value, image, sizeof value);
    return value;
}

static THeaderBlock block_at(const uint8_t *image, uint64_t offset)
{
    THeaderBlock value;
    memcpy(&value, image + offset, sizeof value);
    return value;
}

static void create_sized(char *name, uint64_t size)
{
    uint8_t data[8192] = {0};
    assert(size <= sizeof data);
    TFS_FILE file = {name, size, data};
    OK(FS_createFile("", &file));
}

static TFolderRecord file_record(char *name)
{
    TFolder folder;
    OK(copyBlocked(&folder, 0, sizeof folder, rootBlockPTR));
    for (uint64_t i = 0; i < folder.entryCount; ++i) {
        TFolderRecord entry;
        OK(copyBlocked(&entry, sizeof folder + i * sizeof entry,
                       sizeof entry, rootBlockPTR));
        if (!entry.folder && cmpName(offsetToPTR(entry.startBlockAddr), name))
            return entry;
    }
    assert(!"file missing from root");
    return (TFolderRecord){0};
}

static void check_accounting(const uint8_t *image, uint64_t length)
{
    THeaderDisk disk = header(image);
    assert(disk.diskSize == length);
    uint64_t offset = disk.startRootBlockAddr, count = 0, free_bytes = 0;
    do {
        assert(offset <= length - sizeof(THeaderBlock));
        THeaderBlock block = block_at(image, offset);
        assert(block.blockSize <= length - offset - sizeof block);
        uint64_t end = offset + sizeof block + block.blockSize;
        assert(block.nextBlockAddr == (end == length ? 0 : end));
        if (block.free) free_bytes += block.blockSize;
        offset = block.nextBlockAddr;
        assert(++count <= disk.blockCount);
    } while (offset);
    assert(count == disk.blockCount && free_bytes == disk.freeSize);
}

static void fragmented_relocation(void)
{
    uint8_t image[8192] = {0}, relocated[sizeof image], payload[2200], actual[2200];
    OK(FS_formatDrive(image, sizeof image));
    OK(FS_mountDrive(image));
    THeaderDisk fresh = header(image);
    THeaderBlock root = block_at(image, fresh.startRootBlockAddr);
    THeaderBlock free_block = block_at(image, root.nextBlockAddr);
    printf("fresh: size=%" PRIu64 " root=%" PRIu64 " root-payload=%" PRIu64
           " free-header=%" PRIu64 " free-payload=%" PRIu64 " blocks=%" PRIu64 "\n",
           fresh.diskSize, fresh.startRootBlockAddr, root.blockSize,
           root.nextBlockAddr, free_block.blockSize, fresh.blockCount);
    printf("fresh[0..39]:");
    for (size_t i = 0; i < sizeof fresh; ++i) printf(" %02x", image[i]);
    puts("");

    create_sized("a", 998);
    create_sized("b", 32);
    create_sized("c", 1498);
    create_sized("d", 32);
    create_sized("filler", header(image).freeSize - 320);
    OK(FS_deleteFile("", "a"));
    OK(FS_deleteFile("", "c"));
    uint64_t largest = 0;
    for (uint64_t o = fresh.startRootBlockAddr; o;) {
        THeaderBlock block = block_at(image, o);
        if (block.free && block.blockSize > largest) largest = block.blockSize;
        o = block.nextBlockAddr;
    }
    assert(largest < sizeof payload + sizeof "frag");
    assert(header(image).freeSize >= sizeof payload + sizeof "frag");
    printf("fragmentation before create: largest=%" PRIu64 " free=%" PRIu64 "\n",
           largest, header(image).freeSize);

    create_sized("frag", sizeof payload);
    TFolderRecord record = file_record("frag");
    assert(record.blockCount > 1);
    assert(record.sizeBytes == sizeof payload + sizeof "frag");
    printf("frag chain:");
    for (uint64_t o = record.startBlockAddr; o;) {
        THeaderBlock block = block_at(image, o);
        printf(" @%" PRIu64 "(physical=%" PRIu64 ",usable=%" PRIu64 ")", o,
               block.blockSize, blockDataSize(&block));
        o = block.nextRecordBlockAddr;
    }
    puts("");

    for (size_t i = 0; i < sizeof payload; ++i)
        payload[i] = (uint8_t)(i * 73u + (i >> 3) + 19u);
    TRFS_FILE *handle;
    OK(RFS_openFile("/frag", RFS_MODE_WRITE, &handle));
    OK(RFS_writeFile(handle, 0, payload, sizeof payload));
    OK(RFS_closeFile(handle));
    check_accounting(image, sizeof image);
    memcpy(relocated, image, sizeof image);
    memset(image, 0, sizeof image);
    OK(FS_mountDrive(relocated));
    OK(FS_mountDrive(relocated));
    OK(RFS_openFile("/frag", RFS_MODE_READ, &handle));
    uint64_t read;
    OK(RFS_readFile(handle, 0, actual, sizeof actual, &read));
    assert(read == sizeof actual && memcmp(actual, payload, sizeof actual) == 0);
    OK(RFS_closeFile(handle));
    check_accounting(relocated, sizeof relocated);
    printf("relocation: %" PRIu64 " bytes equal, blocks=%" PRIu64 ", free=%" PRIu64 "\n",
           read, header(relocated).blockCount, header(relocated).freeSize);
}

static void namespace_and_io(void)
{
    uint8_t image[4096] = {0}, data[8] = {0};
    TRFS_FILE *writer, *reader;
    uint64_t n;
    char *cwd;
    OK(FS_formatDrive(image, sizeof image));
    OK(FS_mountDrive(image));
    OK(RFS_createFolder("docs"));
    OK(RFS_changeDir("docs"));
    OK(RFS_createFolder("sub"));
    OK(RFS_changeDir("missing/../sub///"));
    OK(RFS_getWorkingDir(&cwd));
    assert(strcmp(cwd, "/docs/sub") == 0);
    free(cwd);
    assert(RFS_changeDir("/..") == FSE_PATH_NOT_FOUND);
    OK(RFS_openFile("../note", RFS_MODE_CREATE, &writer));
    OK(RFS_writeFile(writer, 4, "xy", 2));
    OK(RFS_openFile("/docs/note", RFS_MODE_READ, &reader));
    OK(RFS_fileSize(reader, &n));
    assert(n == 0);
    assert(RFS_writeFile(reader, 0, "x", 1) == FSE_INVALID_ARGUMENT);
    OK(RFS_flushFile(writer));
    OK(RFS_fileSize(reader, &n));
    assert(n == 0);
    OK(RFS_closeFile(reader));
    OK(RFS_openFile("../note", RFS_MODE_READ, &reader));
    OK(RFS_readFile(reader, 0, data, sizeof data, &n));
    assert(n == 6 && memcmp(data, "\0\0\0\0xy", 6) == 0);
    OK(RFS_readFile(reader, 6, data, sizeof data, &n));
    assert(n == 0);
    OK(RFS_closeFile(reader));
    assert(RFS_writeFile(writer, UINT64_MAX, "x", 1) == FSE_INVALID_ARGUMENT);
    OK(RFS_resizeFile(writer, 2));
    OK(RFS_closeFile(writer));
    OK(RFS_getItemCount("..", &n));
    assert(n == 2);
    OK(RFS_deleteFolder("/docs"));
    OK(RFS_getWorkingDir(&cwd));
    assert(strcmp(cwd, "/") == 0);
    free(cwd);
    OK(RFS_getItemCount("", &n));
    assert(n == 0);
    OK(RFS_closeFile(NULL));
    OK(FS_mountDrive(image));
    check_accounting(image, sizeof image);
    assert(header(image).blockCount == 2 && header(image).freeSize == sizeof image - 117);
    RFS_reset();
    puts("namespace and I/O: relative lookup, lexical cancellation, EOF, snapshots, zero fill, resize, recursive delete and coalescing verified");
}

static void failures(void)
{
    uint8_t image[1024] = {0}, copy[sizeof image];
    char long_name[832];
    memset(long_name, 'n', sizeof long_name - 1);
    long_name[sizeof long_name - 1] = 0;
    OK(FS_formatDrive(image, sizeof image));
    uint64_t count;
    OK(FS_getItemCount("", &count)); /* Format binds the singleton. */
    assert(FS_deleteFile("", "absent") == FSE_BLOCKS_CORRUPTED);
    assert(FS_deleteFolder("", "absent") == FSE_BLOCKS_CORRUPTED);
    uint64_t before = header(image).freeSize;
    assert(FS_createFolder("", long_name) == FSE_NO_SPACE_AVALAIBLE);
    uint64_t after = header(image).freeSize;
    assert(after == before - 26);
    OK(FS_mountDrive(image));
    OK(FS_getItemCount("", &count));
    assert(count == 0);
    check_accounting(image, sizeof image);
    printf("failed folder create: root still empty, free payload %" PRIu64 " -> %" PRIu64 "\n", before, after);

    memcpy(copy, image, sizeof copy);
    copy[0] ^= 1;
    assert(FS_mountDrive(copy) == FSE_NOT_FORMATED);
    assert(FS_getItemCount("", &count) == FSE_NOT_MOUNTED);
    memcpy(copy, image, sizeof copy);
    THeaderDisk disk = header(copy);
    ++disk.freeSize;
    memcpy(copy, &disk, sizeof disk);
    assert(FS_mountDrive(copy) == FSE_BLOCKS_CORRUPTED);
    memcpy(copy, image, sizeof copy);
    disk = header(copy);
    ++disk.blockCount;
    memcpy(copy, &disk, sizeof disk);
    assert(FS_mountDrive(copy) == FSE_BLOCKS_CORRUPTED);
    OK(FS_mountDrive(image));

    TRFS_FILE *writer;
    OK(RFS_openFile("/item", RFS_MODE_CREATE, &writer));
    OK(RFS_resizeFile(writer, 2048));
    assert(RFS_flushFile(writer) == FSE_NO_SPACE_AVALAIBLE);
    assert(writer->dirty);
    assert(RFS_closeFile(writer) == FSE_NO_SPACE_AVALAIBLE);
    OK(RFS_openFile("/item", RFS_MODE_READ, &writer));
    OK(RFS_fileSize(writer, &count));
    assert(count == 0);
    OK(RFS_closeFile(writer));
    check_accounting(image, sizeof image);
    puts("failure paths: empty-root delete status, magic/count/free total rejection, and no-space flush/close verified");
}

int main(void)
{
    measure_abi();
    fragmented_relocation();
    namespace_and_io();
    failures();
    return 0;
}
