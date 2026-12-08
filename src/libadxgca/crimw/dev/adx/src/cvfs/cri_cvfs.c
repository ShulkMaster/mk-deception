#include "runtime/cstdio.h"
#include "runtime/cstring.h"
#include "cri/cri_cvfs.h"
#include "cri/cri_build.h"

#define NULL ((void*)0)

typedef struct CvFsObject CvFsObject;

struct CvFsObject {
    CvFsInterface* interface;
    void* object;
};

typedef struct CvFsDevice {
    CvFsInterface* interface;
    char name[9];
} CvFsDevice;

const char* const volatile cvfs_build =
    "\nCVFS/GC Ver.2.35 Build:" CVFS_BUILD_DATE " " CVFS_BUILD_TIME "\n";

static CvFsErrorCallback cvfs_errfn = NULL;
static void* cvfs_errobj = NULL;
int cvfs_init_cnt = 0;
static char add_dev_tmp[297];
static char cvfs_defdev[9];
static CvFsDevice cvfs_tbl[32];
static CvFsObject cvfs_obj[40];

/* TODO: [provisional] linker-stripped (MAP UNUSED 0x15C); RE4 body, compiles to 0x80; defined first, its references set the retail .bss order. */
void cvFsInit(void)
{
    cvfs_build;
    cvfs_errfn = NULL;
    cvfs_errobj = NULL;
    if (cvfs_init_cnt == 0) {
        add_dev_tmp[0] = '\0';
        cvfs_defdev[0] = '\0';
        memset(cvfs_tbl, 0, sizeof(cvfs_tbl));
        memset(cvfs_obj, 0, sizeof(cvfs_obj));
    }
    cvfs_init_cnt++;
}

static void cvFsError(const char* message)
{
    if (cvfs_errfn != NULL) {
        cvfs_errfn(cvfs_errobj, message, NULL);
    }
}

static void toUpperStr(char* string)
{
    u32 i;
    u32 length = strlen(string);

    for (i = 0; i < length + 1; i++) {
        if (string[i] >= 'a' && string[i] <= 'z') {
            string[i] -= 'a' - 'A';
        }
    }
}

static CvFsInterface* getDevice(const char* name)
{
    unsigned int length = strlen(name);
    u32 i;

    for (i = 0; i < 32; i++) {
        if (strncmp(name, cvfs_tbl[i].name, length) == 0) {
            return cvfs_tbl[i].interface;
        }
    }
    return NULL;
}

static int isExistDev(const char* name, int length)
{
    int i;

    for (i = 0; i < 32; i++) {
        if (strncmp(name, cvfs_tbl[i].name, length) == 0) {
            return 1;
        }
    }
    return 0;
}

static void getDefDev(char* name)
{
    u32 length = strlen(cvfs_defdev);

    if (cvfs_defdev[0] == '\0') {
        name[0] = '\0';
    } else {
        memcpy(name, cvfs_defdev, length + 1);
    }
}

static inline void getDevName(char* device, char* file, const char* path)
{
    int device_index;
    int file_index;
    int write_index;

    if (path == NULL) {
        return;
    }

    for (device_index = 0; device_index < 297; device_index++) {
        if (path[device_index] == ':' || path[device_index] == '\0') {
            break;
        }
        device[device_index] = path[device_index];
    }

    if (path[device_index] == '\0') {
        device[device_index] = '\0';
        memcpy(file, device, strlen(device) + 1);
        device[0] = '\0';
        return;
    }

    device[device_index] = '\0';
    device_index++;
    if (device_index == 2) {
        device_index = 0;
        device[0] = '\0';
    }

    write_index = device_index;
    for (file_index = device_index; file_index < 297; file_index++) {
        if (path[file_index] == '\0') {
            break;
        }
        file[write_index++ - device_index] = path[file_index];
    }
    file[write_index - device_index] = '\0';
    toUpperStr(device);
}

static inline int callOptFn1(CvFsInterface* interface, void* object,
                             int operation, int arg1, int arg2)
{
    int result;

    if (interface == NULL) {
        result = 0;
    } else if (interface->OptFn1 != NULL) {
        result = interface->OptFn1(object, operation, arg1, arg2);
    } else {
        result = 0;
    }
    return result;
}

static int isNeedDevName(const char* name)
{
    return callOptFn1(getDevice(name), NULL, 100, 0, 0);
}

static void addDevName(char* file, const char* name)
{
    if (name == NULL) {
        name = cvfs_defdev;
    }
    if (isNeedDevName(name) == 1) {
        strcpy(add_dev_tmp, file);
        sprintf(file, "%s:%s", name, add_dev_tmp);
    }
}

static CvFsInterface* variousProc(char* device, char* file,
                                  const char* original_path)
{
    CvFsInterface* interface;

    if (device[0] == '\0') {
        getDefDev(device);
        if (device[0] == '\0') {
            return NULL;
        }
    }
    addDevName(file, device);
    interface = getDevice(device);
    if (interface == NULL) {
        getDefDev(device);
        interface = getDevice(device);
        if (interface == NULL) {
            return NULL;
        }
        strcpy(file, original_path);
    }
    return interface;
}

static void* allocCvFsHn(void)
{
    int i;

    for (i = 0; i < 40; i++) {
        if (cvfs_obj[i].object == NULL) {
            break;
        }
    }
    if (i == 40) {
        return NULL;
    }
    return &cvfs_obj[i];
}

static void releaseCvFsHn(CvFsObject* handle)
{
    handle->object = NULL;
    handle->interface = NULL;
}

static CvFsInterface* addDevice(char* name, CvFsInterfaceFactory factory)
{
    CvFsInterface* interface;
    int i;

    toUpperStr(name);
    interface = factory();
    if (getDevice(name) != NULL) {
        return interface;
    }

    for (i = 0; i < 32; i++) {
        if (cvfs_tbl[i].name[0] == '\0') {
            break;
        }
    }
    if (i == 32) {
        return NULL;
    }

    cvfs_tbl[i].interface = interface;
    memcpy(cvfs_tbl[i].name, name, strlen(name) + 1);
    return interface;
}

/* TODO: [provisional] linker-stripped (MAP UNUSED 0xA8); RE4 cvFsGetDevIf body, compiles to 0xA8. */
CvFsInterface* cvFsIsExistDevice(const char* name)
{
    if (name == NULL) {
        name = cvfs_defdev;
    }
    return getDevice(name);
}

/* TODO: [provisional] linker-stripped (MAP UNUSED 0x140); RE4 body, compiles to 0x144. */
void cvFsSetDefVol(const char* device_name, const char* volume_name)
{
    CvFsInterface* interface;

    if (device_name == NULL) {
        cvFsError("cvFsSetDefVol #1:illegal device name");
        return;
    }
    if (volume_name == NULL) {
        cvFsError("cvFsSetDefVol #2:illegal volume name");
        return;
    }
    interface = cvFsIsExistDevice(device_name);
    if (interface == NULL) {
        cvFsError("cvFsSetDefVol #3:device not found");
        return;
    }
    callOptFn1(interface, NULL, 1, (int)volume_name, 0);
}

/* TODO: [provisional] linker-stripped (MAP UNUSED 0x15C); RE4 body, compiles to 0x164. */
int cvFsGetVolumeInfo(const char* device_name, const char* volume_name, void* info)
{
    CvFsInterface* interface;

    if (device_name == NULL) {
        cvFsError("cvFsGetVolumeInfo #1:illegal device name");
        return 0;
    }
    if (volume_name == NULL) {
        cvFsError("cvFsGetVolumeInfo #2:illegal volume name");
        return 0;
    }
    interface = cvFsIsExistDevice(device_name);
    if (interface == NULL) {
        cvFsError("cvFsGetVolumeInfo #3:device not found");
        return 0;
    }
    return callOptFn1(interface, NULL, 2, (int)volume_name, (int)info);
}

/* TODO: [provisional] linker-stripped (MAP UNUSED 0x154); RE4 body, compiles to 0x144. */
void cvFsDelVolume(const char* device_name, const char* volume_name)
{
    CvFsInterface* interface;

    if (device_name == NULL) {
        cvFsError("cvFsDelVolume #1:illegal device name");
        return;
    }
    if (volume_name == NULL) {
        cvFsError("cvFsDelVolume #2:illegal volume name");
        return;
    }
    interface = cvFsIsExistDevice(device_name);
    if (interface == NULL) {
        cvFsError("cvFsDelVolume #3:device not found");
        return;
    }
    callOptFn1(interface, NULL, 3, (int)volume_name, 0);
}

/* TODO: [provisional] linker-stripped (MAP UNUSED 0x194); RE4 body, compiles to 0x174. */
void cvFsAddVolumeEx(const char* device_name, const char* volume_name, void* image)
{
    CvFsInterface* interface;

    if (device_name == NULL) {
        cvFsError("cvFsAddVolumeEx #1:illegal device name");
        return;
    }
    if (volume_name == NULL) {
        cvFsError("cvFsAddVolumeEx #2:illegal volume name");
        return;
    }
    if (image == NULL) {
        cvFsError("cvFsAddVolumeEx #3:illegal image handle");
        return;
    }
    interface = cvFsIsExistDevice(device_name);
    if (interface == NULL) {
        cvFsError("cvFsAddVolumeEx #3:device not found");
        return;
    }
    callOptFn1(interface, NULL, 4, (int)volume_name, (int)image);
}

/* TODO: [provisional] linker-stripped (MAP UNUSED 0x154); RE4 body, compiles to 0x144. */
void cvFsSetCurVolume(const char* device_name, void* image)
{
    CvFsInterface* interface;

    if (device_name == NULL) {
        cvFsError("cvFsSetCurVolume #1:illegal device name");
        return;
    }
    if (image == NULL) {
        cvFsError("cvFsSetCurVolume #2:illegal image handle");
        return;
    }
    interface = cvFsIsExistDevice(device_name);
    if (interface == NULL) {
        cvFsError("cvFsSetCurVolume #3:device not found");
        return;
    }
    callOptFn1(interface, NULL, 5, (int)image, 0);
}

/* TODO: [provisional] linker-stripped (MAP UNUSED 0xC0); RE4 checks in the cvFsReqRd shape, compiles to 0xC0. */
int cvFsOptFn2(CvFsObject* handle, int operation, int arg1, int arg2)
{
    int result;

    if (handle == NULL) {
        cvFsError("cvFsOptFn2 #1:handle error");
        return 0;
    }
    if (handle->interface->OptFn2 != NULL) {
        result = handle->interface->OptFn2(handle->object, operation, arg1, arg2);
    } else {
        result = 0;
        cvFsError("cvFsOptFn2 #2:vtbl error");
    }
    return result;
}

/* TODO: [provisional] linker-stripped (MAP UNUSED 0xC0); RE4 checks in the cvFsReqRd shape, compiles to 0xC0. */
int cvFsOptFn1(CvFsObject* handle, int operation, int arg1, int arg2)
{
    int result;

    if (handle == NULL) {
        cvFsError("cvFsOptFn1 #1:handle error");
        return 0;
    }
    if (handle->interface->OptFn1 != NULL) {
        result = handle->interface->OptFn1(handle->object, operation, arg1, arg2);
    } else {
        result = 0;
        cvFsError("cvFsOptFn1 #2:vtbl error");
    }
    return result;
}

void cvFsEntryErrFunc(CvFsErrorCallback callback, void* object)
{
    if (callback == NULL) {
        cvfs_errfn = NULL;
        cvfs_errobj = NULL;
        return;
    }
    cvfs_errfn = callback;
    cvfs_errobj = object;
}

/* TODO: [provisional] linker-stripped (MAP UNUSED 0x104); RE4 body, compiles to 0xA4. */
const char* cvFsGetDevName(CvFsObject* handle)
{
    int i;

    if (handle == NULL || handle->interface == NULL) {
        cvFsError("cvFsGetDevName #1:vtbl error");
        return NULL;
    }
    for (i = 0; i < 32; i++) {
        if (cvfs_tbl[i].interface == handle->interface) {
            return cvfs_tbl[i].name;
        }
    }
    return NULL;
}

/* TODO: [provisional] linker-stripped (MAP UNUSED 0x4A4); RE4 checks in the cvFsGetFileSize shape, compiles to 0x4A4. */
int cvFsDeleteFile(const char* filename)
{
    CvFsInterface* interface;
    char device[297];
    char file[297];
    char* device_name;

    if (filename == NULL) {
        cvFsError("cvFsDeleteFile #1:illegal file name");
        return 0;
    }

    getDevName(device, file, filename);
    if (file[0] == '\0') {
        cvFsError("cvFsDeleteFile #1:illegal file name");
        return 0;
    }

    interface = variousProc(device_name = device, file, filename);
    if (device == NULL) {
        cvFsError("cvFsDeleteFile #2:illegal device name");
    }
    if (interface == NULL) {
        cvFsError("cvFsDeleteFile #3:device not found");
    }
    if (interface->DeleteFile != NULL) {
        return interface->DeleteFile(file);
    }
    cvFsError("cvFsDeleteFile #4:vtbl error");
    return 0;
}

/* TODO: [provisional] linker-stripped (MAP UNUSED 0x4A4); RE4 checks in the cvFsGetFileSize shape, compiles to 0x4A4. */
int cvFsRemoveDir(const char* dirname)
{
    CvFsInterface* interface;
    char device[297];
    char file[297];
    char* device_name;

    if (dirname == NULL) {
        cvFsError("cvFsRemoveDir #1:illegal directory name");
        return 0;
    }

    getDevName(device, file, dirname);
    if (file[0] == '\0') {
        cvFsError("cvFsRemoveDir #1:illegal directory name");
        return 0;
    }

    interface = variousProc(device_name = device, file, dirname);
    if (device == NULL) {
        cvFsError("cvFsRemoveDir #2:illegal device name");
    }
    if (interface == NULL) {
        cvFsError("cvFsRemoveDir #3:device not found");
    }
    if (interface->RemoveDir != NULL) {
        return interface->RemoveDir(file);
    }
    cvFsError("cvFsRemoveDir #4:vtbl error");
    return 0;
}

/* TODO: [provisional] linker-stripped (MAP UNUSED 0x4A4); RE4 checks in the cvFsGetFileSize shape, compiles to 0x4A4. */
int cvFsMakeDir(const char* dirname)
{
    CvFsInterface* interface;
    char device[297];
    char file[297];
    char* device_name;

    if (dirname == NULL) {
        cvFsError("cvFsMakeDir #1:illegal directory name");
        return 0;
    }

    getDevName(device, file, dirname);
    if (file[0] == '\0') {
        cvFsError("cvFsMakeDir #1:illegal directory name");
        return 0;
    }

    interface = variousProc(device_name = device, file, dirname);
    if (device == NULL) {
        cvFsError("cvFsMakeDir #2:illegal device name");
    }
    if (interface == NULL) {
        cvFsError("cvFsMakeDir #3:device not found");
    }
    if (interface->MakeDir != NULL) {
        return interface->MakeDir(file);
    }
    cvFsError("cvFsMakeDir #4:vtbl error");
    return 0;
}

/* TODO: [provisional] linker-stripped (MAP UNUSED 0xB0); RE4 body, compiles to 0xB0. */
int cvFsGetMaxByteRate(CvFsObject* handle)
{
    if (handle == NULL) {
        cvFsError("cvFsGetMaxByteRate #1:handle error");
        return 0;
    }
    if (handle->interface->GetMaxByteRate == NULL) {
        cvFsError("cvFsGetMaxByteRate #2:vtbl error");
        return 0;
    }
    return handle->interface->GetMaxByteRate(handle->object);
}

/* TODO: [provisional] linker-stripped (MAP UNUSED 0x478); RE4 body, compiles to 0x47C. */
int cvFsIsExistFile(const char* filename)
{
    CvFsInterface* interface;
    char device[297];
    char file[297];

    getDevName(device, file, filename);
    if (device == NULL) {
        cvFsError("cvFsIsExistFile #2:illegal device name");
        return 0;
    }
    if (filename == NULL) {
        cvFsError("cvFsIsExistFile #1:illegal file name");
        return 0;
    }
    interface = variousProc(device, file, filename);
    if (interface == NULL) {
        cvFsError("cvFsIsExistFile #3:device not found");
        return 0;
    }
    if (interface->IsExistFile == NULL) {
        cvFsError("cvFsIsExistFile #4:vtbl error");
        return 0;
    }
    return interface->IsExistFile(file);
}

/* TODO: [provisional] linker-stripped (MAP UNUSED 0x4A4); RE4 checks in the cvFsGetFileSize shape, compiles to 0x4A4. */
int cvFsChangeDir(const char* dirname)
{
    CvFsInterface* interface;
    char device[297];
    char file[297];
    char* device_name;

    if (dirname == NULL) {
        cvFsError("cvFsChangeDir #1:illegal directory name");
        return 0;
    }

    getDevName(device, file, dirname);
    if (file[0] == '\0') {
        cvFsError("cvFsChangeDir #1:illegal directory name");
        return 0;
    }

    interface = variousProc(device_name = device, file, dirname);
    if (device == NULL) {
        cvFsError("cvFsChangeDir #2:illegal device name");
    }
    if (interface == NULL) {
        cvFsError("cvFsChangeDir #3:device not found");
    }
    if (interface->ChangeDir != NULL) {
        return interface->ChangeDir(file);
    }
    cvFsError("cvFsChangeDir #4:vtbl error");
    return 0;
}

/* TODO: [provisional] linker-stripped (MAP UNUSED 0xC0); RE4 checks in the cvFsTell shape, compiles to 0xC0. */
int cvFsGetNumTr(CvFsObject* handle)
{
    int result;

    if (handle == NULL) {
        cvFsError("cvFsGetNumTr #1:handle error");
        return 0;
    }
    if (handle->interface->GetNumTr != NULL) {
        result = handle->interface->GetNumTr(handle->object);
    } else {
        result = 0;
        cvFsError("cvFsGetNumTr #2:vtbl error");
    }
    return result;
}

/* TODO: [provisional] linker-stripped (MAP UNUSED 0xA8); RE4 checks in the cvFsStopTr shape, compiles to 0xA8. */
void cvFsSetSctLen(CvFsObject* handle, int sector_length)
{
    if (handle == NULL) {
        cvFsError("cvFsSetSctLen #3:handle error");
    } else {
        if (handle->interface->SetSctLen != NULL) {
            handle->interface->SetSctLen(handle->object, sector_length);
            return;
        }
        cvFsError("cvFsSetSctLen #4:vtbl error");
    }
}

/* TODO: [provisional] linker-stripped (MAP UNUSED 0xC0); RE4 checks in the cvFsTell shape, compiles to 0xC0. */
int cvFsGetSctLen(CvFsObject* handle)
{
    int result;

    if (handle == NULL) {
        cvFsError("cvFsGetSctLen #1:handle error");
        return 0;
    }
    if (handle->interface->GetSctLen != NULL) {
        result = handle->interface->GetSctLen(handle->object);
    } else {
        result = 0;
        cvFsError("cvFsGetSctLen #2:vtbl error");
    }
    return result;
}

/* TODO: [provisional] linker-stripped (MAP UNUSED 0x190); RE4 body, compiles to 0x100. */
int cvFsGetFreeSize(const char* device_name)
{
    CvFsInterface* interface;

    interface = cvFsIsExistDevice(device_name);
    if (interface == NULL) {
        cvFsError("cvFsGetFreeSize #5:device not found");
        return 0;
    }
    if (interface->GetFreeSize == NULL) {
        cvFsError("cvFsGetFreeSize #6:vtbl error");
        return 0;
    }
    return interface->GetFreeSize();
}

/* TODO: [provisional] linker-stripped (MAP UNUSED 0x94); RE4 body, compiles to 0x9C. */
int cvFsGetFileSizeByHndl(CvFsObject* handle)
{
    if (handle == NULL) {
        cvFsError("cvFsGetFileSizeByHndl #1:illegal file handle");
        return 0;
    }
    return callOptFn1(handle->interface, handle->object, 17, 0, 0);
}

/* TODO: [provisional] linker-stripped (MAP UNUSED 0x4AC); RE4 checks in the cvFsGetFileSize shape, compiles to 0x4AC. */
int cvFsGetFileSizeEx(const char* filename, void* parameter)
{
    CvFsInterface* interface;
    char device[297];
    char file[297];
    char* device_name;

    if (filename == NULL) {
        cvFsError("cvFsGetFileSizeEx #1:illegal file name");
        return 0;
    }

    getDevName(device, file, filename);
    if (file[0] == '\0') {
        cvFsError("cvFsGetFileSizeEx #1:illegal file name");
        return 0;
    }

    interface = variousProc(device_name = device, file, filename);
    if (device == NULL) {
        cvFsError("cvFsGetFileSizeEx #2:illegal device name");
    }
    if (interface == NULL) {
        cvFsError("cvFsGetFileSizeEx #3:device not found");
    }
    if (interface->GetFileSizeEx != NULL) {
        return interface->GetFileSizeEx(file, parameter);
    }
    cvFsError("cvFsGetFileSizeEx #4:vtbl error");
    return 0;
}


int cvFsGetFileSize(const char* filename)
{
    CvFsInterface* interface;
    char device[297];
    char file[297];
    char* device_name;

    if (filename == NULL) {
        cvFsError("cvFsGetFileSize #1:illegal file name");
        return 0;
    }

    getDevName(device, file, filename);
    if (file[0] == '\0') {
        cvFsError("cvFsGetFileSize #1:illegal file name");
        return 0;
    }

    interface = variousProc(device_name = device, file, filename);
    if (device == NULL) {
        cvFsError("cvFsGetFileSize #2:illegal device name");
    }
    if (interface == NULL) {
        cvFsError("cvFsGetFileSize #3:device not found");
    }
    if (interface->GetFileSize != NULL) {
        return interface->GetFileSize(file);
    }
    cvFsError("cvFsGetFileSize #4:vtbl error");
    return 0;
}

CvFsStatus cvFsGetStat(CvFsObject* handle)
{
    CvFsStatus status = CVFS_STATUS_ERROR;

    if (handle == NULL) {
        cvFsError("cvFsGetStat #1:handle error");
        return status;
    }
    if (handle->interface->GetStat != NULL) {
        status = handle->interface->GetStat(handle->object);
    } else {
        cvFsError("cvFsGetStat #2:vtbl error");
    }
    return status;
}

void cvFsExecServer(void)
{
    int i;
    CvFsInterface* interface;

    for (i = 0; i < 32; i++) {
        interface = cvfs_tbl[i].interface;
        if (interface != NULL && interface->ExecServer != NULL) {
            interface->ExecServer();
        }
    }
}

void cvFsStopTr(CvFsObject* handle)
{
    if (handle == NULL) {
        cvFsError("cvFsStopTr #1:handle error");
    } else {
        if (handle->interface->StopTr != NULL) {
            handle->interface->StopTr(handle->object);
            return;
        }
        cvFsError("cvFsStopTr #2:vtbl error");
    }
}

/* TODO: [provisional] linker-stripped (MAP UNUSED 0xC0); RE4 checks in the cvFsReqRd shape, compiles to 0xC0. */
int cvFsReqWr(CvFsObject* handle, int sectors, void* buffer)
{
    int result;

    if (handle == NULL) {
        cvFsError("cvFsReqWr #1:handle error");
        return 0;
    }
    if (handle->interface->ReqWr != NULL) {
        result = handle->interface->ReqWr(handle->object, sectors, buffer);
    } else {
        result = 0;
        cvFsError("cvFsReqWr #2:vtbl error");
    }
    return result;
}

int cvFsReqRd(CvFsObject* handle, int sectors, void* buffer)
{
    int result;

    if (handle == NULL) {
        cvFsError("cvFsReqRd #1:handle error");
        return 0;
    }
    if (handle->interface->ReqRd != NULL) {
        result = handle->interface->ReqRd(handle->object, sectors, buffer);
    } else {
        result = 0;
        cvFsError("cvFsReqRd #2:vtbl error");
    }
    return result;
}

int cvFsSeek(CvFsObject* handle, int offset, int origin)
{
    int result;

    if (handle == NULL) {
        cvFsError("cvFsSeek #1:handle error");
        return 0;
    }
    if (handle->interface->Seek != NULL) {
        result = handle->interface->Seek(handle->object, offset, origin);
    } else {
        result = 0;
        cvFsError("cvFsSeek #2:vtbl error");
    }
    return result;
}

int cvFsTell(CvFsObject* handle)
{
    int result;

    if (handle == NULL) {
        cvFsError("cvFsTell #1:handle error");
        return 0;
    }
    if (handle->interface->Tell != NULL) {
        result = handle->interface->Tell(handle->object);
    } else {
        result = 0;
        cvFsError("cvFsTell #2:vtbl error");
    }
    return result;
}

void cvFsClose(CvFsObject* handle)
{
    if (handle == NULL) {
        cvFsError("cvFsClose #1:handle error");
    } else if (handle->interface->Close != NULL) {
        handle->interface->Close(handle->object);
        releaseCvFsHn(handle);
    } else {
        cvFsError("cvFsClose #2:vtbl error");
    }
}

CvFsObject* cvFsOpen(const char* filename, void* parameter, int mode)
{
    CvFsObject* handle;
    char device[297];
    char file[297];
    char* device_name;

    if (filename == NULL) {
        cvFsError("cvFsOpen #1:illegal file name");
        return NULL;
    }

    getDevName(device, file, filename);
    if (file[0] == '\0') {
        cvFsError("cvFsOpen #1:illegal file name");
        return NULL;
    }

    handle = allocCvFsHn();
    if (handle == NULL) {
        cvFsError("cvFsOpen #3:failed handle alloced");
        return NULL;
    }

    handle->interface = variousProc(device_name = device, file, filename);
    if (device == NULL) {
        releaseCvFsHn(handle);
        cvFsError("cvFsOpen #2:illegal device name");
        return NULL;
    }
    if (handle->interface == NULL) {
        releaseCvFsHn(handle);
        cvFsError("cvFsOpen #4:device not found");
        return NULL;
    }
    if (handle->interface->Open != NULL) {
        handle->object = handle->interface->Open(file, parameter, mode);
    } else {
        releaseCvFsHn(handle);
        cvFsError("cvFsOpen #5:vtbl error");
        return NULL;
    }
    if (handle->object == NULL) {
        releaseCvFsHn(handle);
        cvFsError("cvFsOpen #6:open failed");
        return NULL;
    }
    return handle;
}

void cvFsSetDefDev(char* name)
{
    u32 length;

    if (name == NULL) {
        cvFsError("cvFsSetDefDev #1:illegal device name");
        return;
    }
    length = strlen(name);
    if (length == 0) {
        cvfs_defdev[0] = '\0';
        return;
    }

    toUpperStr(name);
    if (isExistDev(name, length) == 1) {
        memcpy(cvfs_defdev, name, length + 1);
        return;
    }
    cvFsError("cvFsSetDefDev #2:unknown device name");
}

/* TODO: [provisional] linker-stripped (MAP UNUSED 0xAC); RE4 body, compiles to 0xAC. */
void cvFsDelDev(const char* name)
{
    int i;

    if (name == NULL) {
        cvFsError("cvFsDelDev #1:illegal device name");
        return;
    }
    for (i = 0; i < 32; i++) {
        if (strcmp(name, cvfs_tbl[i].name) == 0) {
            cvfs_tbl[i].interface = NULL;
            cvfs_tbl[i].name[0] = '\0';
        }
    }
}

void cvFsAddDev(char* name, CvFsInterfaceFactory factory, void* init_parameter)
{
    CvFsInterface* interface;

    cvfs_build;

    if (name == NULL) {
        cvFsError("cvFsAddDev #1:illegal device name");
        return;
    }
    if (factory == NULL) {
        cvFsError("cvFsAddDev #2:illegal I/F func name");
        return;
    }

    interface = addDevice(name, factory);
    if (interface == NULL) {
        cvFsError("cvFsAddDev #3:failed added a device");
    } else if (interface->EntryErrFunc != NULL) {
        interface->EntryErrFunc(cvFsCallUsrErrFn, NULL);
    }
}

void cvFsCallUsrErrFn(void* object, const char* message, void* handle)
{
    if (cvfs_errfn != NULL) {
        cvfs_errfn(cvfs_errobj, message, handle);
    }
}
