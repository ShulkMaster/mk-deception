#include "platform/gcmcard.h"

#include "game/memcard.h"
#include "game/mcardmsg.h"
#include "game/nbc.h"
#include "game/plyrprofile.h"
#include "platform/gcmcardmsg.h"
#include "platform/gcmcicon.h"
#include "runtime/cstring.h"

static void detached_slot_a(s32 chan, s32 result);
static void detached_slot_b(s32 chan, s32 result);
static int gc_get_memcard_serial_number(int device, u64* out);

static unsigned char mc_workArea_0[CARD_WORKAREA_SIZE] __attribute__((aligned(32)));
static unsigned char mc_workArea_1[CARD_WORKAREA_SIZE] __attribute__((aligned(32)));
static unsigned char gc_memcard_io_buffer[0x8000] __attribute__((aligned(32)));

static int last_card_state;
static int removals;
static int insertions;
int gc_seek_position;
int force_removals;
int force_insertions;

static u64 last_card_serial_no[2] = {0, 0};

const int mcmasks[2] = {1, 2};

static int gc_crc_failure_routine(const char* name, int device)
{
    int continue_loading;

    mcard_msg_crc_failure(name, device);
    switch (msg_crc_failure_answer) {
    case 2:
        continue_loading = 0;
        break;
    case 3:
        f_writing_to_memcard = 1;
        mcard_msg_deleting_file(device);
        if (gc_delete_file(device, "MKD") != 0) {
            mcard_msg_delete_successful(device);
            continue_loading = 0;
            f_writing_to_memcard = 0;
        } else {
            mcard_msg_delete_failed(device);
            continue_loading = 1;
            f_writing_to_memcard = 0;
        }
        break;
    case 1:
    default:
        continue_loading = 1;
        break;
    }
    return continue_loading;
}

static void reset_last_card_serial_number(int device) {
    if (device >= 0 && device < STORAGE_MAX_DEVICES) {
        last_card_serial_no[device] = 0;
    }
}

static int memcard_card_changes_in_slot_since_last_scan(int device) {
    if ((removals & mcmasks[device]) != 0 || (insertions & mcmasks[device]) != 0) {
        return 1;
    }
    return 0;
}

static int mem_card_mount(int device, int slot, int check) {
    unsigned char* work;
    CARDCallback detach;
    s32 rc;

    if (device < 0 || device >= STORAGE_MAX_DEVICES || slot < 0 || slot >= 1)
        return -99;
    if (device == 0) {
        work = mc_workArea_0;
        detach = detached_slot_a;
    } else {
        work = mc_workArea_1;
        detach = detached_slot_b;
    }
    do {
        rc = CARDMount(device, work, detach);
    } while (rc == CARD_RESULT_BUSY);
    if (check && (rc == CARD_RESULT_READY || rc == CARD_RESULT_BROKEN)) {
        do {
            rc = CARDCheck(device);
        } while (rc == CARD_RESULT_BUSY);
    }
    switch (rc) {
    case CARD_RESULT_READY:
        return 0;
    case CARD_RESULT_NOCARD:
        return -10;
    case CARD_RESULT_WRONGDEVICE:
        return -0x32;
    case CARD_RESULT_BROKEN:
        return -0x33;
    case CARD_RESULT_ENCODING:
        return -0x34;
    case CARD_RESULT_BUSY:
    case CARD_RESULT_IOERROR:
    case CARD_RESULT_FATAL_ERROR:
    default:
        return -99;
    }
}

static int mem_card_unmount(int device, int slot) {
    s32 rc;

    if (device < 0 || device >= STORAGE_MAX_DEVICES || slot < 0 || slot >= 1)
        return -99;
    do {
        rc = CARDUnmount(device);
    } while (rc == CARD_RESULT_BUSY);
    switch (rc) {
    case CARD_RESULT_READY:
        return 0;
    case CARD_RESULT_NOCARD:
        return -10;
    case CARD_RESULT_FATAL_ERROR:
    default:
        return -99;
    }
}

static void gc_mem_card_status_changes(void) {
    int i;

    for (i = 0; i < STORAGE_MAX_DEVICES; i++) {
        gc_mem_card_status_changes_for_one_device(i);
    }
}

static int mem_card_format(int device) {
    s32 rc;
    int result;

    do {
        rc = CARDFormat(device);
    } while (rc == CARD_RESULT_BUSY);
    switch (rc) {
    case CARD_RESULT_READY:
        result = 0;
        break;
    case CARD_RESULT_NOCARD:
        result = -10;
        break;
    case CARD_RESULT_IOERROR:
    case CARD_RESULT_FATAL_ERROR:
    default:
        result = -99;
        break;
    }
    return result;
}

static int mem_card_open(int device, int slot, const char* fileName, CARDFileInfo* fileInfo) {
    s32 rc;

    if (device < 0 || device >= STORAGE_MAX_DEVICES || slot < 0 || slot >= 1) {
        return -99;
    }
    do {
        rc = CARDOpen(device, fileName, fileInfo);
    } while (rc == CARD_RESULT_BUSY);
    switch (rc) {
    case CARD_RESULT_READY: return 0;
    case CARD_RESULT_NOCARD: return -10;
    case CARD_RESULT_NOFILE: return -4;
    case CARD_RESULT_BROKEN:
    case CARD_RESULT_NOPERM:
    case CARD_RESULT_FATAL_ERROR:
    default: return -99;
    }
}

static unsigned int get_gc_offset(unsigned int offset) {
    unsigned int block = 0;

    if (offset >= 0x28B8U) {
        block = (offset - 0x28B8U) / 0x1F54U + 2;
    }
    return block;
}

static int mem_card_seek(CARDFileInfo* fileInfo, unsigned int offset, int mode) {
    if (mode != 0) {
        return -99;
    }
    gc_seek_position = get_gc_offset(offset);
    return 0;
}

static int calc_data_checksum(unsigned char* buffer, unsigned int length) {
    unsigned char* p = buffer;
    int sum = 0;
    unsigned char bit = 0x80;
    unsigned int i;

    for (i = 0; i < length; i++) {
        sum += (unsigned char)(*p++ | bit);
        bit = bit >> 1;
        if (bit == 0) {
            bit = 0x80;
        }
    }
    return sum;
}

static int mem_card_close(CARDFileInfo* fileInfo) {
    s32 rc;

    gc_seek_position = 0;
    do {
        rc = CARDClose(fileInfo);
    } while (rc == CARD_RESULT_BUSY);
    switch (rc) {
    case CARD_RESULT_READY: return 0;
    case CARD_RESULT_NOCARD: return -10;
    case CARD_RESULT_FATAL_ERROR:
    default: return -99;
    }
}

static int mem_card_write(CARDFileInfo* fileInfo, void* buffer, const int size) {
    s32 writeLen;
    s32 rc;
    int result;

    writeLen = ((size + 0x1FFF) / 0x2000) * 0x2000;
    if ((unsigned int)writeLen > sizeof(gc_memcard_io_buffer)) {
        return -99;
    } else {
        memcpy(gc_memcard_io_buffer, buffer, size);
        if (writeLen - size > 0) {
            memset((unsigned char*)buffer + size, 0, writeLen - size);
        }
        do {
            rc = CARDWrite(fileInfo, gc_memcard_io_buffer, writeLen, gc_seek_position << 13);
        } while (rc == CARD_RESULT_BUSY);
        switch (rc) {
        case CARD_RESULT_READY: result = 0; break;
        case CARD_RESULT_NOCARD: result = -10; break;
        case CARD_RESULT_NOFILE: result = -4; break;
        case CARD_RESULT_IOERROR:
        case CARD_RESULT_NOPERM:
        case CARD_RESULT_LIMIT:
        case CARD_RESULT_CANCELED:
        case CARD_RESULT_FATAL_ERROR:
        default: result = -99; break;
        }
    }
    return result;
}

int init_gc_memcard(void) {
    CARDInit();
    last_card_state = 0;
    load_icon_data();
    return 1;
}

static void detached_slot_a(s32 chan, s32 result) {
}

static void detached_slot_b(s32 chan, s32 result) {
}

int mem_card_read(CARDFileInfo* fileInfo, void* buffer, int size) {
    CARDStat stat;
    int readLen;
    int result;

    do {
        result = CARDGetStatus(fileInfo->chan, fileInfo->fileNo, &stat);
    } while (result == CARD_RESULT_BUSY);

    if (stat.iconAddr != 0x40) {
        return -0x35;
    }
    if (stat.commentAddr != 0) {
        return -0x35;
    }

    if (gc_seek_position == 0) {
        if (mc_icon_file_size == 0) {
            return 0;
        }
        readLen = mc_icon_file_size + 0x1FF;
        readLen = size + readLen;
        readLen = (readLen / 0x200) * 0x200;
    } else {
        readLen = size + 0x1FF;
        readLen = (readLen / 0x200) * 0x200;
    }
    do {
        result = CARDRead(fileInfo, gc_memcard_io_buffer, readLen,
                          gc_seek_position << 13);
    } while (result == CARD_RESULT_BUSY);

    switch (result) {
    case CARD_RESULT_READY:
        if (gc_seek_position == 0) {
            memcpy(buffer, gc_memcard_io_buffer + stat.offsetData, size);
        } else {
            memcpy(buffer, gc_memcard_io_buffer, size);
        }
        result = 0;
        break;
    case CARD_RESULT_NOCARD:
        result = -0xA;
        break;
    case CARD_RESULT_NOFILE:
        result = -0x4;
        break;
    case CARD_RESULT_NOPERM:
    case CARD_RESULT_LIMIT:
    case CARD_RESULT_CANCELED:
    case CARD_RESULT_FATAL_ERROR:
    default:
        result = -0x63;
        break;
    }
    return result;
}

int update_storage_status(int flag) {
    int device;
    int any = 0;

    for (device = 0; device < STORAGE_MAX_DEVICES; device++) {
        if (update_storage_status_for_one_device(device)) {
            any = 1;
        }
    }
    return any;
}

int update_storage_status_for_one_device(long device) {
    int changed = 0;
    unsigned int mask;

    if (device < 0 || device >= STORAGE_MAX_DEVICES) {
        return changed;
    }
    gc_mem_card_status_changes_for_one_device(device);
    if ((removals & mcmasks[device]) || (force_removals & mcmasks[device])) {
        reset_ppwls_timeout();
        removals &= ~mcmasks[device];
        remove_mu(device, 0, device);
        changed = 1;
        mask = mcmasks[device];
        force_removals &= (int)~mask;
    }
    if ((insertions & mcmasks[device]) || (force_insertions & mcmasks[device])) {
        reset_ppwls_timeout();
        insertions &= ~mcmasks[device];
        changed = 1;
        insert_mu(device, 0, device);
        mask = mcmasks[device];
        force_insertions &= (int)~mask;
    }
    return changed;
}

static int gc_get_memcard_serial_number(int device, u64* out) {
    s32 serialRc;
    u64 serial;
    int mapped;
    int result;
    int readSerial;

    result = 0;
    serial = 0;
    *out = 0;

    if (device > 0 || device < STORAGE_MAX_DEVICES) {
        mapped = mem_card_mount(device, 0, 0);

        switch (mapped) {
        case 0:
            result = 0;
            readSerial = 1;
            break;
        case -0x33:
            result = CARD_RESULT_BROKEN;
            readSerial = 1;
            break;
        case -0x34:
            result = CARD_RESULT_ENCODING;
            readSerial = 1;
            break;
        case -99:
            result = CARD_RESULT_FATAL_ERROR;
            readSerial = 0;
            break;
        case -10:
            result = CARD_RESULT_NOCARD;
            readSerial = 0;
            break;
        case -0x32:
            result = CARD_RESULT_WRONGDEVICE;
            readSerial = 0;
            break;
        default:
            result = CARD_RESULT_FATAL_ERROR;
            readSerial = 0;
            break;
        }

        if (readSerial) {
            do {
                serialRc = CARDGetSerialNo(device, &serial);
            } while (serialRc == CARD_RESULT_BUSY);
            switch (serialRc) {
            case CARD_RESULT_READY:
                *out = serial;
                break;
            case CARD_RESULT_NOCARD:
            case CARD_RESULT_FATAL_ERROR:
            default:
                result = serialRc;
                *out = 0;
                break;
            }
            mem_card_unmount(device, 0);
        }
    }
    return result;
}

void gc_mem_card_status_changes_for_one_device(int device) {
    int serialRc;
    u64 serial;

    serial = 0;
    do {
    } while (CARDProbeEx(device, 0, 0) == CARD_RESULT_BUSY);

    serialRc = gc_get_memcard_serial_number(device, &serial);

    switch (serialRc) {
    case CARD_RESULT_READY: {
        unsigned int mask = mcmasks[device];
        if ((last_card_state & (int)mask) != 0) {
            if (serial != last_card_serial_no[device]) {
                removals |= (int)mask;
                insertions |= (int)mask;
                last_card_state |= (int)mask;
                last_card_serial_no[device] = serial;
            }
            return;
        }
        insertions |= (int)mask;
        last_card_state |= (int)mask;
        last_card_serial_no[device] = serial;
        return;
    }
    case CARD_RESULT_BROKEN:
    case CARD_RESULT_WRONGDEVICE:
    case CARD_RESULT_ENCODING:
    case CARD_RESULT_FATAL_ERROR: {
        unsigned int mask = mcmasks[device];
        if ((last_card_state & (int)mask) == 0) {
            insertions |= (int)mask;
            last_card_state |= (int)mask;
        }
        last_card_serial_no[device] = 0;
        return;
    }
    case CARD_RESULT_NOCARD: {
        unsigned int mask = mcmasks[device];
        insertions &= ~(int)mask;
        if ((last_card_state & (int)mask) != 0) {
            removals |= (int)mask;
            last_card_state &= ~(int)mask;
        }
        last_card_serial_no[device] = 0;
        return;
    }
    default:
        last_card_serial_no[device] = 0;
        break;
    }
}

int save_to_memcard2(const int device, int modeFlag, unsigned int offset, int createFlag,
                     const char* unusedStr, const char* fileName, void* buffer, int size,
                     unsigned int* freeBlocks,
                     int* freeBytes, int skipChecksum, int unused0, int unusedMode, int unused1) {
    s32 sectorSize;
    s32 rc;
    unsigned int chan;
    int status;
    int result;
    int checksumWord;
    unsigned int checksumLength;
    CARDFileInfo fileInfo;

    sectorSize = 0;
    *freeBytes = 0;
    gc_seek_position = 0;
    if (device < 0 || device >= STORAGE_MAX_DEVICES) {
        return 0;
    }
    if (modeFlag != 0) {
        return 0;
    }

    checksumLength = size - sizeof(checksumWord);
    if (skipChecksum != 0) {
        checksumWord = 0;
    } else {
        checksumWord = calc_data_checksum(buffer, size - sizeof(checksumWord));
    }
    *(int*)((unsigned char*)buffer + checksumLength) = checksumWord;

    chan = device;
    do {
        rc = CARDProbeEx(chan, 0, &sectorSize);
    } while (rc == CARD_RESULT_BUSY);
    gc_mem_card_status_changes();
    if (rc != 0) {
        switch (rc) {
        case CARD_RESULT_NOCARD: result = 1; break;
        case CARD_RESULT_WRONGDEVICE: result = 10; break;
        case CARD_RESULT_FATAL_ERROR:
        default: result = 4; break;
        }
        goto done;
    }
    if (sectorSize != 0x2000) {
        result = 8;
        goto done;
    }

    mem_card_seek(&fileInfo, offset, 0);
    status = mem_card_mount(chan, 0, 1);
    if (status != 0) {
        switch (status) {
        case -10: result = 1; goto done;
        case -50: result = 10; goto done;
        case -51: result = 11; break;
        case -52: result = 9; break;
        case -99:
        default: result = 4; goto done;
        }
        goto unmount_only;
    }

    *freeBlocks = 0;
    do {
        rc = CARDFreeBlocks(chan, (s32*)freeBlocks, (s32*)freeBytes);
    } while (rc == CARD_RESULT_BUSY);
    if (rc != 0) {
        *freeBlocks = 0;
        switch (rc) {
        case CARD_RESULT_NOCARD: result = 1; break;
        case CARD_RESULT_BROKEN: result = 11; break;
        case CARD_RESULT_FATAL_ERROR:
        default: result = 4; break;
        }
        goto close_file;
    }
    *freeBlocks = (*freeBlocks + 0x1FFF) >> 13;

    if (createFlag != 0) {
        if (create_memorycard_write_buffer(buffer, size) == 0) {
            result = 4;
            goto unmount_file;
        }
        do {
            rc = CARDCreate(chan, fileName, 0x74000, &fileInfo);
        } while (rc == CARD_RESULT_BUSY);
        if (rc != 0) {
            switch (rc) {
            case CARD_RESULT_NOCARD: result = 0; break;
            case CARD_RESULT_NOENT:
            case CARD_RESULT_INSSPACE: result = 5; break;
            case CARD_RESULT_WRONGDEVICE: result = 7; break;
            case CARD_RESULT_EXIST: result = 6; break;
            case CARD_RESULT_IOERROR:
            case CARD_RESULT_NAMETOOLONG:
            case CARD_RESULT_FATAL_ERROR:
            default:
                reset_last_card_serial_number(device);
                result = 4;
                break;
            }
            goto unmount_file;
        }
        do {
            rc = CARDSetAttributes(fileInfo.chan, fileInfo.fileNo, 0xc);
        } while (rc == CARD_RESULT_BUSY);
        if (rc != 0) {
            switch (rc) {
            case CARD_RESULT_NOFILE: result = 2; break;
            case CARD_RESULT_NOCARD: result = 1; break;
            case CARD_RESULT_IOERROR:
            case CARD_RESULT_NOPERM:
            case CARD_RESULT_FATAL_ERROR:
            default: result = 4; break;
            }
            goto unmount_file;
        }
    } else {
        if (create_memorycard_write_buffer(buffer, size) == 0) {
            result = 4;
            goto unmount_file;
        }
        status = mem_card_open(chan, 0, fileName, &fileInfo);
        if (status != 0) {
            switch (status) {
            case -2: result = 7; break;
            case -6: result = 5; break;
            case -4: result = 2; break;
            case -10: result = 1; break;
            case -3:
            case -9:
            case -99:
            default: result = 4; break;
            }
            goto unmount_file;
        }
    }

    status = mem_card_write(&fileInfo, mc_data_buffer, mc_data_buffer_size);
    if (status != 0) {
        switch (status) {
        case -10: result = 1; break;
        case -4: result = 2; break;
        case -99:
        default: result = 4; break;
        }
        goto close_file;
    }
    if (update_memory_card_status(&fileInfo) == 0) {
        result = 4;
        goto close_file;
    }
    *freeBlocks = 0;
    do {
        rc = CARDFreeBlocks(chan, (s32*)freeBlocks, (s32*)freeBytes);
    } while (rc == CARD_RESULT_BUSY);
    if (rc != 0) {
        *freeBlocks = 0;
        switch (rc) {
        case CARD_RESULT_NOCARD: result = 1; break;
        case CARD_RESULT_BROKEN: result = 11; break;
        case CARD_RESULT_FATAL_ERROR:
        default: result = 4; break;
        }
        goto close_file;
    }
    *freeBlocks = (*freeBlocks + 0x1FFF) >> 13;
    status = mem_card_close(&fileInfo);
    if (status != 0) {
        switch (status) {
        case -2: result = 7; break;
        case -10: result = 1; break;
        case -4: result = 2; break;
        case -3:
        case -9:
        case -99:
        default: result = 4; break;
        }
        goto unmount_file;
    }
    status = mem_card_unmount(chan, 0);
    if (status != 0) {
        switch (status) {
        case -10: result = 1; break;
        case -99:
        default: result = 4; break;
        }
        goto unload_buffer;
    }
    unload_memorycard_write_buffer();
    return status;

unmount_only:
    mem_card_unmount(chan, 0);
    return result;

close_file:
    mem_card_close(&fileInfo);
unmount_file:
    mem_card_unmount(chan, 0);
unload_buffer:
    unload_memorycard_write_buffer();
done:
    return result;
}

int load_from_memcard2(const int device, int modeFlag, unsigned int offset, const char* unusedStr,
                       const char* fileName, void* buffer, int size, const char* unusedCardName,
                       int unusedNameLen, unsigned int* freeBlocks, int* freeBytes,
                       int* checksumFailOut) {
    s32 sectorSize;
    s32 rc;
    unsigned int chan;
    int status;
    int result;
    CARDFileInfo fileInfo;
    int storedChecksum;
    char* checksumAddress;

    sectorSize = 0;
    *freeBlocks = 0;
    *freeBytes = 0;
    *checksumFailOut = 0;
    gc_seek_position = 0;

    if (device < 0 || device >= STORAGE_MAX_DEVICES)
        return 4;
    if (modeFlag != 0)
        return 4;

    chan = device;
    do {
        rc = CARDProbeEx(chan, 0, &sectorSize);
    } while (rc == CARD_RESULT_BUSY);
    if (rc != 0) {
        switch (rc) {
        case CARD_RESULT_NOCARD: result = 1; break;
        case CARD_RESULT_WRONGDEVICE: result = 10; break;
        case CARD_RESULT_FATAL_ERROR:
        default: result = 4; break;
        }
        goto done;
    }
    if (sectorSize != 0x2000) {
        result = 8;
        goto done;
    }

    status = mem_card_mount(chan, 0, 1);
    if (status != 0) {
        switch (status) {
        case -10: result = 1; goto done;
        case -50: result = 10; goto done;
        case -51: result = 11; break;
        case -52: result = 9; break;
        case -99:
        default: result = 4; goto done;
        }
        goto unmount_file;
    }

    do {
        rc = CARDFreeBlocks(chan, (s32*)freeBlocks, (s32*)freeBytes);
    } while (rc == CARD_RESULT_BUSY);
    if (rc != 0) {
        *freeBlocks = 0;
        switch (rc) {
        case CARD_RESULT_NOCARD: result = 1; break;
        case CARD_RESULT_BROKEN:
        case CARD_RESULT_FATAL_ERROR:
        default: result = 4; break;
        }
        goto unmount_file;
    }
    *freeBlocks = (*freeBlocks + 0x1FFF) >> 13;

    status = mem_card_open(chan, 0, fileName, &fileInfo);
    if (status != 0) {
        switch (status) {
        case -2: result = 7; break;
        case -6: result = 5; break;
        case -4: result = 2; break;
        case -10: result = 1; break;
        case -3:
        case -9:
        case -99:
        default: result = 4; break;
        }
        goto unmount_file;
    }

    mem_card_seek(&fileInfo, offset, 0);
    rc = mem_card_read(&fileInfo, buffer, size);
    if (rc != 0) {
        switch (rc) {
        case -2: result = 7; break;
        case -10: result = 1; break;
        case -4: result = 2; break;
        case -53: result = 6; break;
        case -3:
        case -52:
        case -51:
        case -50:
        case -99:
        default: result = 4; break;
        }
        goto close_file;
    }

    status = mem_card_close(&fileInfo);
    if (status != 0) {
        switch (status) {
        case -2: result = 7; break;
        case -10: result = 1; break;
        case -4: result = 2; break;
        case -3:
        case -9:
        case -99:
        default: result = 4; break;
        }
        goto unmount_file;
    }

    storedChecksum = calc_data_checksum(buffer, (unsigned int)size - sizeof(storedChecksum));
    checksumAddress = buffer;
    checksumAddress += (unsigned int)size - sizeof(storedChecksum);
    if (compare_checksums(checksumAddress, (const char*)&storedChecksum) == 0) {
        *checksumFailOut = 1;
        result = 6;
        goto unmount_file;
    }
    status = mem_card_unmount(chan, 0);
    if (status != 0) {
        switch (status) {
        case -10: result = 1; break;
        case -99:
        default: result = 4; break;
        }
        goto unmount_file;
    }
    return status;

close_file:
    mem_card_close(&fileInfo);
unmount_file:
    mem_card_unmount(chan, 0);
done:
    return result;
}

int gc_delete_file(int device, const char* fileName) {
    s32 rc;
    int mapped;
    unsigned int chan;
    int result;

    if (device < 0 || device >= STORAGE_MAX_DEVICES) {
        return 0;
    }

    chan = device;
    mapped = mem_card_mount(chan, 0, 1);
    if (mapped != 0) {
        switch (mapped) {
        case -10: result = 1; break;
        case -50: result = 10; break;
        case -51: result = 11; break;
        case -52: result = 9; break;
        case -99:
        default: result = 4; break;
        }
        goto unmount_file;
    }
    do {
        rc = CARDDelete(chan, fileName);
    } while (rc == CARD_RESULT_BUSY);
    if (rc != 0) {
        switch (rc) {
        case CARD_RESULT_NOCARD: result = 1; break;
        case CARD_RESULT_NOFILE: result = 2; break;
        case CARD_RESULT_NOPERM: result = 5; break;
        case CARD_RESULT_FATAL_ERROR:
        default: result = 4; break;
        }
        goto unmount_file;
    }
    mapped = mem_card_unmount(chan, 0);
    if (mapped != 0)
        mapped = 4;
    if (mapped == 0)
        return 1;
    return 0;

unmount_file:
    mem_card_unmount(chan, 0);
    return 0;
}

int gc_format_procedure(int device) {
    int mask;
    s32 sectorSize;
    s32 rc;
    int confirmed;
    int formatted;
    int slot;
    unsigned int chan;

    mask = mcmasks[device];
    sectorSize = 0;
    confirmed = 0;
    slot = 0;
    chan = 0;
    removals &= ~mask;
    insertions &= ~mask;
    last_card_state |= mask;

    while (!confirmed) {
        mcard_msg_format_confirmation(device);
        if (msg_format_confirmation_answer != 1) {
            return 0;
        }
        confirmed = 1;
    }

    formatted = 0;
    while (!formatted) {
        f_writing_to_memcard = 1;
        mcard_msg_formating(device);
        slot = 0;
        chan = device;
        do {
            rc = CARDProbeEx(device, 0, &sectorSize);
        } while (rc == CARD_RESULT_BUSY);

        gc_mem_card_status_changes();

        if (memcard_card_changes_in_slot_since_last_scan(device)) {
            mcard_msg_card_changed_at_format(device);
            if (mcard_msg_card_changed_at_format_answer == 2) {
                f_writing_to_memcard = 0;
                return 0;
            }
            do {
                rc = CARDProbeEx(device, 0, &sectorSize);
            } while (rc == CARD_RESULT_BUSY);
            gc_mem_card_status_changes();
            mcard_msg_formating(device);
        }

        if (rc != 0 || sectorSize != 0x2000) {
            goto fail;
        }

        rc = mem_card_mount(chan, slot, 1);

        if (rc != 0 && (unsigned int)(rc + 0x34) > 1) {
            goto fail;
        }

        rc = mem_card_format(chan);
        if (rc != 0) {
            mcard_msg_format_failed(device);
            if (msg_format_failed_answer == 2) {
                f_writing_to_memcard = 0;
                return 0;
            }
        } else {
            formatted = 1;
        }
    }

    if (mem_card_unmount(chan, slot) == 0) {
        mcard_msg_format_successful(device);
        f_writing_to_memcard = 0;
        return 1;
    }
fail:
    f_writing_to_memcard = 0;
    return 0;
}

int format_card_and_create_mkda_file(int device) {
    int result;

    result = gc_format_procedure(device);
    if (result != 0) {
        reset_storage_device_status_structure(device);
        DEVICE_AT(device)->status = STORAGE_STATUS_NO_FILE;
    }
    if (result != 0) {
        result = create_new_mk5_profile_file(device);
    }
    mcard_msg_end();
    return result;
}

int check_save_profile_result(int* result, int device, int flag) {
    int cont;
    int answer;
    const char* name;

    DEVICE_AT(device)->status = *result;

    switch (*result) {
    case 8:
        name = nbc_find_text(0x70, 0);
        mcard_msg_incompatible_card(name, device);
        if (mcard_msg_incompatible_card_answer == 2)
            cont = 0;
        else
            cont = 1;
        break;
    case 9:
        name = nbc_find_text(0x70, 0);
        mcard_msg_another_market(name, device);
        answer = msg_another_market_answer;
        switch (answer) {
        case 1:
        default:
            cont = 1;
            break;
        case 2:
            cont = 0;
            break;
        case 3:
            gc_format_procedure(device);
            cont = 0;
            break;
        }
        break;
    case 10:
        name = nbc_find_text(0x70, 0);
        mcard_msg_wrong_device(name, device);
        if (mcard_msg_wrong_device_answer == 2)
            cont = 0;
        else
            cont = 1;
        break;
    case 11:
        name = nbc_find_text(0x70, 0);
        mcard_msg_sys_corrupt(name, device);
        answer = msg_sys_corrupt_answer;
        switch (answer) {
        case 1:
        default:
            cont = 1;
            break;
        case 2:
            cont = 0;
            break;
        case 3:
            gc_format_procedure(device);
            cont = 0;
            break;
        }
        break;
    case 0:
        storage_status_change_calculations(device);
        cont = 1;
        break;
    case 1:
        name = nbc_find_text(0x70, 0);
        mcard_msg_mu_removed(name, device);
        if (mcard_msg_mu_removed_answer == 1)
            cont = 1;
        else
            cont = 0;
        break;
    case 2:
        if (is_storage_device_full(device) != 0) {
            *result = STORAGE_STATUS_FULL;
            DEVICE_AT(device)->status = STORAGE_STATUS_FULL;
            name = nbc_find_text(0x70, 0);
            cont = !gc_no_space_routine(name, device);
        } else {
            mcard_msg_no_file(device);
            if (msg_no_file_answer == 1) {
                create_new_mk5_profile_file(device);
                cont = 0;
            } else {
                cont = 1;
            }
        }
        break;
    case 5:
        name = nbc_find_text(0x70, 0);
        cont = !gc_no_space_routine(name, device);
        break;
    case 4:
        name = nbc_find_text(0x70, 0);
        mcard_msg_card_damaged(name, device);
        if (mcard_msg_card_damaged_answer == 1)
            cont = 1;
        else
            cont = 0;
        break;
    case 3:
    case 6:
    case 7:
    default:
        cont = 1;
        break;
    }

    summarize_unlocked_items();
    DEVICE_AT(device)->status = *result;
    return cont;
}

int check_load_profile_result(int* result, int device) {
    StorageDevice* dev;
    int cont;
    int answer;
    const char* name;

    DEVICE_AT(device)->status = *result;
    dev = DEVICE_AT(device);

    switch (*result) {
    case 8:
        reset_storage_device_status_structure(device);
        strcpy(dev->name, "");
        DEVICE_AT(device)->freeBlocks = 0;
        name = nbc_find_text(0x70, 0);
        mcard_msg_incompatible_card(name, device);
        if (mcard_msg_incompatible_card_answer == 2)
            cont = 0;
        else
            cont = 1;
        break;
    case 9:
        reset_storage_device_status_structure(device);
        strcpy(dev->name, "");
        DEVICE_AT(device)->freeBlocks = 0;
        name = nbc_find_text(0x70, 0);
        mcard_msg_another_market(name, device);
        answer = msg_another_market_answer;
        switch (answer) {
        case 1:
        default:
            cont = 1;
            break;
        case 2:
            cont = 0;
            break;
        case 3:
            gc_format_procedure(device);
            cont = 0;
            break;
        }
        break;
    case 10:
        reset_storage_device_status_structure(device);
        strcpy(dev->name, "");
        DEVICE_AT(device)->freeBlocks = 0;
        name = nbc_find_text(0x70, 0);
        mcard_msg_wrong_device(name, device);
        if (mcard_msg_wrong_device_answer == 2)
            cont = 0;
        else
            cont = 1;
        break;
    case 11:
        reset_storage_device_status_structure(device);
        strcpy(dev->name, "");
        DEVICE_AT(device)->freeBlocks = 0;
        name = nbc_find_text(0x70, 0);
        mcard_msg_sys_corrupt(name, device);
        answer = msg_sys_corrupt_answer;
        switch (answer) {
        case 1:
        default:
            cont = 1;
            break;
        case 2:
            cont = 0;
            break;
        case 3:
            if (gc_format_procedure(device) != 0)
                cont = 0;
            else
                cont = 0;
            break;
        }
        break;
    case 0:
        storage_status_change_calculations(device);
        cont = 1;
        break;
    case 1:
        reset_storage_device_status_structure(device);
        strcpy(dev->name, "");
        DEVICE_AT(device)->freeBlocks = 0;
        name = nbc_find_text(0x70, 0);
        mcard_msg_mu_removed(name, device);
        if (mcard_msg_mu_removed_answer == 1)
            cont = 1;
        else
            cont = 0;
        break;
    case 2:
        if (is_storage_device_full(device) != 0) {
            reset_storage_device_status_structure(device);
            strcpy(dev->name, "");
            *result = STORAGE_STATUS_FULL;
            dev->status = STORAGE_STATUS_FULL;
            name = nbc_find_text(0x70, 0);
            cont = !gc_no_space_routine(name, device);
        } else {
            reset_storage_device_status_structure(device);
            cont = 1;
        }
        break;
    case 5:
        reset_storage_device_status_structure(device);
        strcpy(dev->name, "");
        name = nbc_find_text(0x70, 0);
        cont = !gc_no_space_routine(name, device);
        break;
    case 6:
        reset_storage_device_status_structure(device);
        strcpy(dev->name, "");
        DEVICE_AT(device)->freeBlocks = 0;
        name = nbc_find_text(0x70, 0);
        cont = gc_crc_failure_routine(name, device);
        break;
    case 4:
        name = nbc_find_text(0x70, 0);
        mcard_msg_card_damaged(name, device);
        if (mcard_msg_card_damaged_answer == 1)
            cont = 1;
        else
            cont = 0;
        break;
    case 3:
    case 7:
    default:
        reset_storage_device_status_structure(device);
        strcpy(dev->name, "");
        cont = 1;
        DEVICE_AT(device)->freeBlocks = 0;
        break;
    }

    summarize_unlocked_items();
    DEVICE_AT(device)->status = *result;
    check_new_mu_for_in_use_profiles(device);
    return cont;
}

int check_save_region_data_result(int* result, int device, int mode) {
    int cont;

    switch (*result) {
    case 0:
        storage_status_change_calculations(device);
        cont = 1;
        break;
    case 1:
    case 2:
    case 5:
    case 7:
        mcard_msg_save_no_card_konq_region_hault(p1_profile.common.name, 0);
        if (msg_save_no_card_konq_region_hault_answer == 1) {
            cont = 0;
        } else {
            mcard_msg_end();
            if (mode == 5) {
                cont = 1;
            } else {
                mcard_msg_quit_confirmation();
                if (msg_quit_confirmation_answer == 1)
                    cont = 1;
                else
                    cont = 0;
            }
        }
        break;
    case -1:
    case 3:
    case 4:
    case 6:
    case 8:
    case 9:
    case 10:
    case 11:
    default:
        mcard_msg_save_error_konq_region(device);
        if (msg_save_error_konq_region_answer == 1) {
            cont = 0;
        } else {
            mcard_msg_end();
            mcard_msg_quit_confirmation();
            if (msg_quit_confirmation_answer == 1)
                cont = 1;
            else
                cont = 0;
        }
        break;
    }
    summarize_unlocked_items();
    return cont;
}

int bad_save_region_data_result_resolution(int* result, int device) {
    switch (*result) {
    case 0:
        return 1;
    default:
        quit_from_konquest();
        return 1;
    }
}

int check_load_region_data_result(int* result, int device, int scratch, int flag) {
    int cont = 1;

    DEVICE_AT(device)->status = *result;
    switch (*result) {
    case 0:
        storage_status_change_calculations(device);
        cont = 1;
        break;
    case 6:
        if (flag != 0) {
            mcard_msg_profile_damaged_in_konquest();
            quit_from_konquest();
        } else {
            region_data_corruption_message_handler();
        }
    case 1:
    case 2:
    case 5:
    case 7:
        mcard_msg_load_no_card_konq_region_hault(p1_profile.common.name, 0, device);
        if (msg_load_no_card_konq_region_hault_answer == 2) {
            quit_from_konquest();
            return 0;
        }
        break;
    case -1:
    case 3:
    case 4:
    case 8:
    case 9:
    case 10:
    case 11:
    default:
        region_data_corruption_message_handler();
        break;
    }
    summarize_unlocked_items();
    DEVICE_AT(device)->status = *result;
    check_new_mu_for_in_use_profiles(device);
    return cont;
}

int bad_load_region_data_result_resolution(int* result, int device) {
    switch (*result) {
    case 0:
        return 1;
    default:
        quit_from_konquest();
        return 1;
    }
}

const char* get_device_reference_name(int device) {
    const char* name = "";

    if (device < 0 || device >= STORAGE_MAX_DEVICES) {
        return name;
    }
    return nbc_find_text(gc_mc_default_name[device], 0);
}
