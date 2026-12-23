// cdrom.c -- loads files from the disc, whole or through RenderWare's file functions, and reads merge files
//
// A merge file holds many small files. It starts with 16 bytes, of which the third word is the number of files. An
// entry of 32 bytes for each file follows: its name in the first 16 bytes, then its offset from the start of the merge
// file and its size. The size is also kept 16 bytes before the file's data. While a merge file is set, its files are
// found before those on the disc.
//
// Data in it may be packed; "CMPR" or "CMP3" in front says so. A count byte n above 0 is followed by n bytes to copy,
// one below 0 by what to repeat -n times: one byte in CMPR, three in CMP3. A count of 0 ends the data.

#include "common.h"

static void *read_buf[3] = { NULL };
static void *read_ptr[3] = { NULL };
static void *read_buf_fixed = NULL;
static int read_buf_fixed_size = 0;
static int read_buf_enable = 0;
static char **dummy_file_tbl = NULL;
static RwFileFunctions org_file_functions;
static unsigned long read_size[3];
sceCdlFILE loading_fp;
sceCdRMode loading_cdr_mode;
void *loading_adr;
int loading_flag;
static char dummy_fname[128];
static void *dummy_file_buf;
static void *dummy_read_ptr;
static char mrg_fname[128];
static void *mrg_file_buf;
static void *mrg_read_ptr;
static size_t mrg_read_size;
static int mrg_cmp_type;
static int mrg_ext_size;
static char *mrg_tmp_ext_buf_p;
static int mrg_tmp_ext_size;
static int mrg_read_cnt;
static u_long128 *mrg_read_top;
static char mrg_tmp_ext_buf[1024];
int file_exist;

/*
================
Cdrom_InitFileSystem

buf is a buffer that Cdrom_Fopen may use for its first file instead of allocating one
================
*/
void Cdrom_InitFileSystem(void *buf, int size)
{
    int i;

    dummy_file_tbl = NULL;
    dummy_file_buf = NULL;
    dummy_fname[0] = '\0';
    mrg_file_buf = NULL;
    mrg_fname[0] = '\0';
    mrg_read_ptr = NULL;
    for (i = 0; i < 3; i++) {
        read_buf[i] = NULL;
        read_ptr[i] = NULL;
    }
    read_buf_fixed = buf;
    if (!buf) {
        size = 0;
        read_buf_enable = 1;
    } else {
        read_buf_enable = 0;
    }
    read_buf_fixed_size = size;
    loading_flag = 0;
}

/*
================
Cdrom_ReadDummyFile

Loads the file that takes the place of every file in the dummy list
================
*/
int Cdrom_ReadDummyFile(char *fname)
{
    strcpy(dummy_fname, fname);
    dummy_file_buf = Cdrom_LoadFileHeapSize(dummy_fname, 128);
    return !dummy_file_buf ? -1 : 0;
}

/*
================
Cdrom_ReleaseDummyFile
================
*/
void Cdrom_ReleaseDummyFile(void)
{
    Mem_Free(dummy_file_buf);
    dummy_file_buf = NULL;
    dummy_fname[0] = '\0';
    dummy_read_ptr = NULL;
}

/*
================
Cdrom_SetDummyFileList
================
*/
void Cdrom_SetDummyFileList(char **list)
{
    dummy_file_tbl = list;
}

/*
================
Cdrom_IsDummyFile

Looks fname up in the dummy list, which ends with an empty name. Case and the direction of slashes don't count
================
*/
int Cdrom_IsDummyFile(char *fname)
{
    int i;
    int j;
    char *tbl;

    if (dummy_file_tbl) {
        for (i = 0;; i++) {
            tbl = dummy_file_tbl[i];
            if (*tbl == '\0') {
                return 0;
            }
            for (j = 0; j < strlen(fname); j++) {
                if ((tbl[j] == '\\' && fname[j] == '/') || (tbl[j] == '/' && fname[j] == '\\')) {
                    continue;
                }
                if (toupper(tbl[j]) != toupper(fname[j])) {
                    break;
                }
            }
            if (j == strlen(fname)) {
                return 1;
            }
        }
    }
    return 0;
}

/*
================
Cdrom_ReadMrgFile

Loads a merge file into memory of its own. Stops the game if one is set already
================
*/
int Cdrom_ReadMrgFile(char *fname, int size)
{
    if (mrg_file_buf) {
        for (;;) {
        }
    }
    strcpy(mrg_fname, fname);
    mrg_file_buf = Cdrom_LoadFileHeapSize(mrg_fname, size);
    return !mrg_file_buf ? -1 : 0;
}

/*
================
Cdrom_ReadMrgFile2

Loads a merge file into buf. size isn't used
================
*/
int Cdrom_ReadMrgFile2(char *fname, void *buf, int size)
{
    if (mrg_file_buf) {
        for (;;) {
        }
    }
    strcpy(mrg_fname, fname);
    if (Cdrom_LoadFile(mrg_fname, buf, 1) <= 0) {
        mrg_file_buf = NULL;
        return -1;
    } else {
        mrg_file_buf = buf;
        return 0;
    }
}

/*
================
Cdrom_SetMrgFileAdr

Sets a merge file that is in memory already
================
*/
void Cdrom_SetMrgFileAdr(void *buf)
{
    if (mrg_file_buf) {
        for (;;) {
        }
    }
    mrg_file_buf = buf;
}

/*
================
Cdrom_ReleaseMrgFile
================
*/
int Cdrom_ReleaseMrgFile(void)
{
    Mem_Free(mrg_file_buf);
    return Cdrom_ReleaseMrgFile2();
}

/*
================
Cdrom_ReleaseMrgFile2

Like Cdrom_ReleaseMrgFile, but leaves the memory to the caller
BUG: returns a value that was never set
================
*/
int Cdrom_ReleaseMrgFile2(void)
{
    int res;

    mrg_file_buf = NULL;
    mrg_fname[0] = '\0';
    return res;
}

/*
================
Cdrom_GetMrgFileNum
================
*/
int Cdrom_GetMrgFileNum(void)
{
    int num;

    if (!mrg_file_buf) {
        return 0;
    }
    num = ((int *) mrg_file_buf)[2];

    return num;
}

/*
================
Cdrom_GetMrgFilePtr
================
*/
void *Cdrom_GetMrgFilePtr(int idx)
{
    char *p;

    if (!mrg_file_buf) {
        return NULL;
    }
    if (idx >= Cdrom_GetMrgFileNum()) {
        return NULL;
    }
    p = (char *) mrg_file_buf + (idx * 32 + 16);
    p = (char *) mrg_file_buf + *(int *) &p[16];

    return p;
}

/*
================
Cdrom_GetMrgFileSize
================
*/
int Cdrom_GetMrgFileSize(int idx)
{
    int *p;

    if (!mrg_file_buf) {
        return 0;
    }
    p = (int *) ((char *) mrg_file_buf + (idx * 32 + 16) + 20);

    return *p;
}

/*
================
Cdrom_MrgFileGetName
================
*/
char *Cdrom_MrgFileGetName(int idx)
{
    char *p;

    if (!mrg_file_buf) {
        return NULL;
    }
    p = (char *) mrg_file_buf + (idx * 32 + 16);

    return p;
}

/*
================
Cdrom_GetMrgFileIdx

Finds a file in the merge file by its name without folders; case doesn't count. Returns -1 if it isn't there
================
*/
int Cdrom_GetMrgFileIdx(char *fname)
{
    int i;
    int j;
    int e1;
    int e2;
    int num;
    char *tbl;

    if (mrg_file_buf) {
        for (i = j = 0; fname[i]; i++) {
            if (fname[i] != '/' && fname[i] != '\\') {
                continue;
            }
            j = i + 1;
        }

        fname = &fname[j];
        num = ((int *) mrg_file_buf)[2];
        tbl = (char *) mrg_file_buf + 16;
        for (i = 0; i < num; i++) {
            // j ends as the length of the name if it is the same, and as 0 if not
            for (j = 0;; j++) {
                e1 = e2 = 0;
                if (tbl[j] == '\r' || tbl[j] == '\n' || tbl[j] == '\0') {
                    e1 = 1;
                }
                if (fname[j] == '\0') {
                    e2 = 1;
                }
                if (e1 || e2) {
                    if (!e1 || !e2) {
                        j = 0;
                    }
                    break;
                } else if (toupper(tbl[j]) != toupper(fname[j])) {
                    j = 0;
                    break;
                }
            }
            if (j > 0) {
                return i;
            }
            tbl += 32;
        }
    }
    return -1;
}

/*
================
Cdrom_GetMrgFileAdr
================
*/
void *Cdrom_GetMrgFileAdr(char *fname)
{
    int idx;

    idx = Cdrom_GetMrgFileIdx(fname);
    if (idx < 0) {
        return NULL;
    } else {
        return Cdrom_GetMrgFilePtr(idx);
    }
}

/*
================
Cdrom_GetMrgFileTopAdr
================
*/
void *Cdrom_GetMrgFileTopAdr(void)
{
    return mrg_file_buf;
}

/*
================
cdrom_SearchSectorTbl

guess: looked a file's place on the disc up in a table. Only the "not found" is left, and nobody calls it, but
Cdrom_LoadFile and Cdrom_Fopen still search the disc only if the size is 0
================
*/
void cdrom_SearchSectorTbl(sceCdlFILE *dst, char *fname)
{
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int n;    // unused as well

    dst->size = 0;
}

/*
================
Cdrom_ConvCdFnameAlways

Turns fname into the form that the disc needs: backslashes, upper case, a backslash after "cdrom0:" and, if flag is set,
the version number at the end
================
*/
void Cdrom_ConvCdFnameAlways(char *fname, int flag)
{
    int i;
    int j;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    for (i = 0; fname[i]; i++) {
        if (fname[i] == ':') {
            break;
        }
    }
    if (!fname[i]) {
        i = 0;
    }
    for (; fname[i]; i++) {
        if (fname[i] == '/') {
            fname[i] = '\\';
        } else {
            fname[i] = toupper(fname[i]);
        }
    }
    if (!strncmp(fname, "cdrom0:", 7) && fname[7] != '\\') {
        for (i = strlen(fname); i >= 7; i--) {
            fname[i + 1] = fname[i];
        }
        fname[7] = '\\';
    }
    if (flag) {
        if (fname[strlen(fname) - 2] != ';') {
            strcat(fname, ";1");
        }
    }
}

/*
================
Cdrom_ConvCdFname
================
*/
void Cdrom_ConvCdFname(char *fname, int flag)
{
    Cdrom_ConvCdFnameAlways(fname, flag);
}

/*
================
Cdrom_AddFilePath
================
*/
void Cdrom_AddFilePath(char *outfile, char *filename)
{
    strcpy(outfile, "cdrom0:/");
    strcat(outfile, filename);
    Cdrom_ConvCdFname(outfile, 0);
}

/*
================
Cdrom_LoadFile

Loads a file to adr, which must have room for whole sectors of 2048 bytes. If mode is 0, a file from the disc is still
being read on return: see Cdrom_IsLoadFileEnd. Returns the size, rounded up to sectors for a file from the disc, or 0 if
there is no such file
================
*/
int Cdrom_LoadFile(char *fname, void *adr, int mode)
{
    char tmp[128];
    u_int sectors;
    u_int size;
    int fd;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int ret;
    int i;
    int j;
    int k;

    if (Cdrom_IsDummyFile(fname)) {
        if (dummy_file_buf) {
            memcpy(adr, dummy_file_buf, 128);
            return 128;
        }
        return 0;
    }
    i = Cdrom_GetMrgFileIdx(fname);
    if (i >= 0) {
        if (mrg_read_ptr) {
            for (;;) {
            }
        }
        mrg_read_top = mrg_read_ptr = Cdrom_GetMrgFilePtr(i);
        mrg_read_size = Cdrom_GetMrgFileSize(i);

        mrg_ext_size = mrg_tmp_ext_size = 0;
        mrg_read_cnt = 0;
        if (!strncmp(mrg_read_ptr, "CMPR", 4)) {
            mrg_cmp_type = 1;
            mrg_read_ptr = (char *) mrg_read_ptr + 4;
            size = cdrom_DecordCmpRun(adr, -1);
        } else if (!strncmp(mrg_read_ptr, "CMP3", 4)) {
            mrg_cmp_type = 2;
            mrg_read_ptr = (char *) mrg_read_ptr + 4;
            size = cdrom_DecordCmpRun(adr, -1);
        } else {
            memcpy(adr, mrg_read_ptr, mrg_read_size);
            size = mrg_read_size;
        }
        mrg_read_ptr = NULL;
        return size;
    }

    // wait for the file before this one
    while (!Cdrom_IsLoadFileEnd()) {
        for (j = 0; j < 100000; j++) {
            ;    // the original has a line of its own here, which left no code
        }
    }

    if (!strncmp(fname, "cdrom0:", 7)) {
        strcpy(tmp, &fname[7]);
    } else {
        strcpy(tmp, fname);
    }
    Cdrom_ConvCdFname(tmp, 1);

    loading_cdr_mode.trycount = 0;
    loading_cdr_mode.spindlctrl = 1;
    loading_cdr_mode.datapattern = 0;
    loading_fp.size = 0;

    if (loading_fp.size == 0) {
        for (j = 0; j < 3; j++) {
            do {
                ret = sceCdDiskReady(0);
                for (k = 0; k < 10000; k++) {
                }
            } while (ret != 2);    // 2: the drive is ready

            ret = sceCdSearchFile(&loading_fp, tmp);
            if (ret) {
                break;
            }
        }
        if (!ret) {
            return 0;
        }
    }
    loading_adr = adr;
    cdrom_LoadFileStart();
    sectors = (loading_fp.size + 2047) / 2048;
    if (mode) {
        while (!Cdrom_IsLoadFileEnd()) {
            for (j = 0; j < 100000; j++) {
                ;
            }
        }
    }

    size = sectors * 2048;

    return size;
}

/*
================
cdrom_LoadFileStart

Starts reading loading_fp to loading_adr. The last byte is set to 0x99 first, to see later whether it was read
================
*/
void cdrom_LoadFileStart(void)
{
    int sectors;
    int ret;
    int i;

    sectors = (loading_fp.size + 2047) / 2048;
    ((u_char *) loading_adr)[sectors * 2048 - 1] = 0x99;
    do {
        do {
            ret = sceCdDiskReady(0);
            for (i = 0; i < 10000; i++) {
            }
        } while (ret != 2);    // 2: the drive is ready
        ret = sceCdRead(loading_fp.lsn, sectors, loading_adr, &loading_cdr_mode);
    } while (!ret);
    loading_flag = 1;
}

/*
================
Cdrom_IsLoadFileEnd

Returns 1 when no file is being read any more. Starts again after an error, or if the last byte is still 0x99
================
*/
int Cdrom_IsLoadFileEnd(void)
{
    int sectors;
    int err;

    if (loading_flag == 0) {
        return 1;
    }
    if (!sceCdSync(1)) {
        err = sceCdGetError();
        if (err == 0) {
            sectors = (loading_fp.size + 2047) / 2048;
            if (((u_char *) loading_adr)[0] == 0x99) {
                // nothing under this test in the release; 2001, line 595: "noting...\n"
            }
            if (((u_char *) loading_adr)[sectors * 2048 - 1] != 0x99) {
                loading_flag = 0;
                return 1;
            }
        }
        loading_flag = 0;
        cdrom_LoadFileStart();
    }

    return 0;
}

/*
================
Cdrom_LoadFileHeapSize

Loads a file of at most size bytes into memory of its own, which then shrinks to the file's size. Returns NULL if there
is no such file, and stops the game if the file is larger
================
*/
void *Cdrom_LoadFileHeapSize(char *filename, int size)
{
    void *fptr;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int read_size;
    void *p;

    size = (size + 2047) & ~2047;
    p = Mem_AllocWithType(-3, size);
    read_size = Cdrom_LoadFile(filename, p, 1);
    if (read_size <= 0) {
        Mem_Free(p);
        return NULL;
    } else if (read_size > size) {
        printf("buffer size over. '%s', (%x : %x)\n", filename, read_size, size);
        for (;;) {
        }
    }
    Mem_ReAlloc(p, read_size);

    return p;
}

/*
================
Cdrom_LoadIrx

Loads and starts a module of the IOP from the folder iop
================
*/
int Cdrom_LoadIrx(char *fname)
{
    char tmp_fname[128];

    strcpy(tmp_fname, "cdrom0:/iop/");
    strcat(tmp_fname, fname);
    Cdrom_ConvCdFname(tmp_fname, 1);
    return sceSifLoadModule(tmp_fname, 0, NULL);
}

/*
================
Cdrom_RwStreamOpen
================
*/
RwStream *Cdrom_RwStreamOpen(RwStreamType type, RwStreamAccessType accessType, void *data)
{
    return RwStreamOpen(type, accessType, data);
}

/*
================
Cdrom_RwStreamClose
================
*/
RwBool Cdrom_RwStreamClose(RwStream *stream, void *data)
{
    return RwStreamClose(stream, data);
}

/*
================
Cdrom_Fexist

name starts with a device of 7 characters, such as "cdrom0:"
================
*/
RwBool Cdrom_Fexist(char *name)
{
    char tmp[128];
    sceCdlFILE fp;
    int ret;
    int i;

    if (Cdrom_IsDummyFile(name)) {
        return TRUE;
    } else if (Cdrom_GetMrgFileIdx(name) >= 0) {
        return TRUE;
    }

    strcpy(tmp, &name[7]);
    Cdrom_ConvCdFname(tmp, 1);

    do {
        ret = sceCdDiskReady(0);
        for (i = 0; i < 10000; i++) {
        }
    } while (ret != 2);    // 2: the drive is ready
    ret = sceCdSearchFile(&fp, tmp);

    if (!ret || fp.size == 0) {
        ret = 0;
    } else {
        ret = 1;
    }

    return ret;
}

/*
================
Cdrom_Fopen

Reads the whole file into memory, unless it is in memory already. Returns a number instead of a pointer: 0x7FFF for the
dummy file, 0x7FFD less the index for a file of the merge file, and 1 to 3 for a file from the disc. Returns NULL if
there is no such file, and stops the game if three files are open
================
*/
void *Cdrom_Fopen(char *name, char *access)
{
    char tmp[128];
    char tmp2[128];    // unused in the original as well: the debug info lists it and the stack frame has room for it
    sceCdlFILE fp;
    sceCdRMode mode;
    u_int sectors;
    int ret;
    int fid;
    int rfd;    // unused as well
    int err;
    int i;
    int j;
    int mt;    // unused as well

    for (i = 0; i < 3; i++) {
        if (!read_buf[i]) {
            break;
        }
    }
    if (i >= 3) {
        for (;;) {
        }
    }
    if (Cdrom_IsDummyFile(name)) {
        if (dummy_file_buf) {
            dummy_read_ptr = dummy_file_buf;
            return (void *) 0x7FFF;
        }
        return NULL;
    }
    i = Cdrom_GetMrgFileIdx(name);
    if (i >= 0) {
        if (mrg_read_ptr) {
            for (;;) {
            }
        }
        mrg_read_ptr = Cdrom_GetMrgFilePtr(i);
        mrg_read_size = ((size_t *) mrg_read_ptr)[-4];
        if (!strncmp(mrg_read_ptr, "CMPR", 4)) {
            mrg_cmp_type = 1;
            mrg_read_ptr = (char *) mrg_read_ptr + 4;
        } else if (!strncmp(mrg_read_ptr, "CMP3", 4)) {
            mrg_cmp_type = 2;
            mrg_read_ptr = (char *) mrg_read_ptr + 4;
        } else {
            mrg_cmp_type = 0;
        }
        mrg_ext_size = mrg_tmp_ext_size = 0;
        mrg_read_top = mrg_read_ptr;
        mrg_read_cnt = 0;
        return (void *) (0x7FFD - i);
    }

    for (fid = 0; fid < 3; fid++) {
        if (!read_buf[fid]) {
            break;
        }
    }

    strcpy(tmp, &name[7]);
    Cdrom_ConvCdFname(tmp, 1);

    mode.trycount = 0;
    mode.spindlctrl = 1;
    mode.datapattern = 0;
    fp.size = 0;

    if (fp.size == 0) {
        for (j = 0; j < 3; j++) {
            do {
                ret = sceCdDiskReady(0);
                for (i = 0; i < 10000; i++) {
                }
            } while (ret != 2);    // 2: the drive is ready

            ret = sceCdSearchFile(&fp, tmp);
            if (ret) {
                break;
            }
        }
        if (!ret) {
            return NULL;
        }
    }
    sectors = (fp.size + 2047) / 2048;
    read_size[fid] = sectors * 2048;
    if (fid == 0 && read_size[fid] <= read_buf_fixed_size && read_buf_enable && read_buf_fixed) {
        read_buf[fid] = read_buf_fixed;
    } else {
        read_buf[fid] = Mem_AllocWithType(-3, read_size[fid]);
    }

    if (!read_buf[fid]) {
        for (;;) {
        }
    }

    do {
        do {
            ((u_char *) read_buf[fid])[sectors * 2048 - 1] = 0x99;
            do {
                do {
                    ret = sceCdDiskReady(0);
                    for (i = 0; i < 10000; i++) {
                    }
                } while (ret != 2);    // 2: the drive is ready
                ret = sceCdRead(fp.lsn, (fp.size + 2047) / 2048, read_buf[fid], &mode);
            } while (!ret);
            ret = sceCdSync(0);
            err = sceCdGetError();

            if (err) {
                // nothing under this test in the release; 2001, line 849: "retry:%d.\n", err
            }
        } while (err);
    } while (((u_char *) read_buf[fid])[sectors * 2048 - 1] == 0x99);

    read_ptr[fid] = read_buf[fid];

    return (void *) (fid + 1);
}

/*
================
Cdrom_Fclose
================
*/
int Cdrom_Fclose(void *fptr)
{
    int fid;

    fid = (int) fptr - 1;

    if (fid == 0x7FFE) {
        return 0;
    }

    if (fid >= 0x7000) {
        mrg_read_ptr = NULL;
        return 0;
    } else if (fid >= 3) {
        return sceClose(fid - 3);
    }
    if (read_buf[fid] == read_buf_fixed) {
        // nothing under this test in the release
    } else {
        Mem_Free(read_buf[fid]);
    }
    read_buf[fid] = NULL;

    return 0;
}

/*
================
Cdrom_Fread

Returns the number of bytes, not of items
================
*/
size_t Cdrom_Fread(void *adr, size_t size, size_t count, void *fptr)
{
    int fid;
    int cnt;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int d;    // unused as well
    size_t s;
    size_t s2;    // unused as well
    size_t s3;    // unused as well
    size_t total;
    u_long128 *top;

    s = size * count;
    fid = (int) fptr - 1;
    if (fid == 0x7FFE) {
        memcpy(adr, dummy_read_ptr, s);
        dummy_read_ptr = (char *) dummy_read_ptr + s;
    } else if (fid >= 0x7000) {
        if (mrg_cmp_type == 0) {
            // BUG: the number of bytes read is compared with the address of the file's end, so reading past it is never
            // noticed
            top = mrg_read_top;
            total = ((size_t *) top)[-4];
            if (mrg_ext_size + s > (u_int) top + total) {
                s = (u_int) top + total - mrg_ext_size;
            }
            memcpy(adr, mrg_read_ptr, s);
            mrg_read_ptr = (char *) mrg_read_ptr + s;
            mrg_ext_size += s;
        } else {
            s = cdrom_DecordCmpRun(adr, s);
        }
    } else {
        if (!read_buf[fid]) {
            return -1;
        }

        if ((u_int) read_ptr[fid] + s > (u_int) read_buf[fid] + read_size[fid]) {
            s = (u_int) read_buf[fid] + read_size[fid] - (u_int) read_ptr[fid];
        }
        memcpy(adr, read_ptr[fid], s);
        read_ptr[fid] = (char *) read_ptr[fid] + s;
    }
    return s;
}

/*
================
Cdrom_Fwrite

guess: for files opened with sceOpen, numbered from 4. Cdrom_Fopen doesn't open any in this release
================
*/
size_t Cdrom_Fwrite(void *adr, size_t size, size_t count, void *fptr)
{
    int fid;
    size_t s;

    fid = (int) fptr - 1;
    if (fid < 3) {
        return -1;
    }
    fid -= 3;
    s = size * count;
    return sceWrite(fid, adr, s);
}

/*
================
Cdrom_Fgets
================
*/
char *Cdrom_Fgets(char *bufer, int maxLen, void *fptr)
{
    return org_file_functions.rwfgets(bufer, maxLen, fptr);
}

/*
================
Cdrom_Fputs
================
*/
int Cdrom_Fputs(char *bufer, void *fptr)
{
    return org_file_functions.rwfputs(bufer, fptr);
}

/*
================
Cdrom_Feof

BUG: a merge file that isn't packed never ends: the address of its end is compared with the number of bytes read. At the
end of a packed one, read_ptr and read_buf are read far outside the arrays, because fid is no index for them
================
*/
int Cdrom_Feof(void *fptr)
{
    int fid;
    int total;
    u_long128 *top;

    fid = (int) fptr - 1;
    if (fid >= 0x7000) {
        if (mrg_cmp_type == 0) {
            top = Cdrom_GetMrgFilePtr(0x7FFC - fid);
            total = ((int *) top)[-4];
            if ((u_int) top + total > mrg_ext_size) {
                return 0;
            }
        } else {
            if (*(char *) mrg_read_ptr) {
                return 0;
            }
        }
    } else if (fid == 0x7FFE) {
        return 1;
    }
    if ((u_int) read_ptr[fid] >= (u_int) read_buf[fid] + read_size[fid]) {
        return 1;
    }
    return 0;
}

/*
================
Cdrom_Fseek

origin is 0 for the start, 1 for the current place and 2 for the end. Returns 1 if it can't seek
================
*/
int Cdrom_Fseek(void *fptr, long offset, int origin)
{
    int fid;
    u_long128 *top;
    size_t total;

    fid = (int) fptr - 1;
    if (fid == 0x7FFE) {
        if (origin == 0) {
            dummy_read_ptr = (char *) dummy_file_buf + offset;
        } else if (origin == 1) {
            dummy_read_ptr = (char *) dummy_read_ptr + offset;
        } else if (origin == 2) {
            return 1;
        }
    } else if (fid >= 0x7000) {
        if (mrg_cmp_type == 0) {
            top = mrg_read_top;
            total = ((size_t *) top)[-4];
            // BUG: for origin 0 and 2 the offset counts in units of 16 bytes, because mrg_read_top points to those
            if (origin == 0) {
                mrg_read_ptr = mrg_read_top + offset;
                mrg_ext_size = offset;
            } else if (origin == 1) {
                mrg_read_ptr = (char *) mrg_read_ptr + offset;
                mrg_ext_size += offset;
            } else if (origin == 2) {
                mrg_read_ptr = mrg_read_top + total + offset;
                mrg_ext_size = total + offset;
            }
        } else {
            return 1;
        }
    } else {
        if (origin == 0) {
            read_ptr[fid] = (char *) read_buf[fid] + offset;
        } else if (origin == 1) {
            read_ptr[fid] = (char *) read_ptr[fid] + offset;
        } else if (origin == 2) {
            read_ptr[fid] = (char *) read_buf[fid] + read_size[fid] + offset;
        }
    }
    return 0;
}

/*
================
Cdrom_Fflush
================
*/
int Cdrom_Fflush(void *fptr)
{
    return org_file_functions.rwfflush(fptr);
}

/*
================
Cdrom_RwChgFileInterface

Has RenderWare read its files through the functions above
================
*/
void Cdrom_RwChgFileInterface(RwFileFunctions *p)
{
    if (!p) {
        return;
    }
    org_file_functions = *p;
    p->rwfexist = Cdrom_Fexist;
    p->rwfopen = Cdrom_Fopen;
    p->rwfclose = Cdrom_Fclose;
    p->rwfread = Cdrom_Fread;
    p->rwfwrite = Cdrom_Fwrite;
    p->rwfgets = Cdrom_Fgets;
    p->rwfputs = Cdrom_Fputs;
    p->rwfeof = Cdrom_Feof;
    p->rwfseek = Cdrom_Fseek;
    p->rwfflush = Cdrom_Fflush;
    dummy_file_tbl = NULL;
    file_exist = 0;
}

/*
================
Cdrom_FileExist
================
*/
void Cdrom_FileExist(int flag)
{
    file_exist = flag;
}

/*
================
Cdrom_GetFixedBufAdr
================
*/
void *Cdrom_GetFixedBufAdr(void)
{
    return read_buf_fixed;
}

/*
================
Cdrom_SetFixedBufEnableSw

Returns the old setting
================
*/
int Cdrom_SetFixedBufEnableSw(int sw)
{
    int old;

    old = read_buf_enable;
    read_buf_enable = sw;
    return old;
}

/*
================
Cdrom_GetFixedBufEnableSw
================
*/
int Cdrom_GetFixedBufEnableSw(void)
{
    return read_buf_enable;
}

/*
================
cdrom_DecordCmpRun

Unpacks the next s bytes at mrg_read_ptr to adr, or all of them if s is negative. What a count leaves over is kept in
mrg_tmp_ext_buf for the next call. Returns the number of bytes
================
*/
int cdrom_DecordCmpRun(void *adr, int s)
{
    int s2;
    int s3;
    int cnt;
    int d;

    if (s < 0) {
        s = 0x10000000;
    }
    s2 = s;

    if (mrg_tmp_ext_size > 0) {
        s3 = s2 > mrg_tmp_ext_size ? mrg_tmp_ext_size : s2;
        memcpy(adr, mrg_tmp_ext_buf_p, s3);
        adr = (char *) adr + s3;
        s2 -= s3;
        mrg_tmp_ext_size -= s3;
        mrg_tmp_ext_buf_p += s3;
    }
    if (s2 > 0) {
        if (mrg_cmp_type == 1) {
            do {
                cnt = *(char *) mrg_read_ptr;
                if (cnt == 0) {
                    s -= s2;
                    break;
                } else if (cnt > 0) {
                    mrg_read_ptr = (char *) mrg_read_ptr + 1;
                    if (s2 < cnt) {
                        memcpy(adr, mrg_read_ptr, s2);

                        mrg_tmp_ext_size = cnt - s2;
                        memcpy(mrg_tmp_ext_buf, (char *) mrg_read_ptr + s2, mrg_tmp_ext_size);
                        mrg_tmp_ext_buf_p = mrg_tmp_ext_buf;
                        adr = (char *) adr + s2;
                        s2 = 0;
                    } else {
                        memcpy(adr, mrg_read_ptr, cnt);
                        adr = (char *) adr + cnt;
                        s2 -= cnt;
                    }
                    mrg_read_ptr = (char *) mrg_read_ptr + cnt;
                } else if (cnt < 0) {
                    cnt *= -1;
                    mrg_read_ptr = (char *) mrg_read_ptr + 1;
                    d = *(char *) mrg_read_ptr;
                    mrg_read_ptr = (char *) mrg_read_ptr + 1;
                    s3 = cnt > s2 ? s2 : cnt;
                    memset(adr, d, s3);
                    adr = (char *) adr + s3;

                    // BUG: mrg_tmp_ext_size isn't set, so the next call doesn't know of these bytes
                    if (cnt > s2) {
                        mrg_tmp_ext_buf_p = mrg_tmp_ext_buf;
                        memset(mrg_tmp_ext_buf, d, cnt - s2);
                    }
                    s2 -= s3;
                }
            } while (s2 > 0);
        } else if (mrg_cmp_type == 2) {
            do {
                cnt = *(char *) mrg_read_ptr;
                if (cnt == 0) {
                    s -= s2;
                    break;
                } else if (cnt > 0) {
                    mrg_read_ptr = (char *) mrg_read_ptr + 1;
                    if (s2 < cnt) {
                        memcpy(adr, mrg_read_ptr, s2);

                        mrg_tmp_ext_size = cnt - s2;
                        memcpy(mrg_tmp_ext_buf, (char *) mrg_read_ptr + s2, mrg_tmp_ext_size);
                        mrg_tmp_ext_buf_p = mrg_tmp_ext_buf;
                        adr = (char *) adr + s2;
                        s2 = 0;
                    } else {
                        memcpy(adr, mrg_read_ptr, cnt);
                        adr = (char *) adr + cnt;
                        s2 -= cnt;
                    }
                    mrg_read_ptr = (char *) mrg_read_ptr + cnt;
                } else if (cnt < 0) {
                    cnt *= -1;
                    mrg_read_ptr = (char *) mrg_read_ptr + 1;
                    d = ((u_char *) mrg_read_ptr)[0] | (((u_char *) mrg_read_ptr)[1] << 8) |
                        (((u_char *) mrg_read_ptr)[2] << 16);
                    mrg_read_ptr = (char *) mrg_read_ptr + 3;
                    for (; cnt > 0 && s2 > 0; cnt--) {
                        if (s2 < 3) {
                            if (s2 == 1) {
                                *(char *) adr = d & 0xFF;
                                adr = (char *) adr + 1;
                                mrg_tmp_ext_buf[0] = (d >> 8) & 0xFF;
                                mrg_tmp_ext_buf[1] = (d >> 16) & 0xFF;
                                s2 = 0;
                                mrg_tmp_ext_size = 2;
                            } else if (s2 == 2) {
                                *(char *) adr = d & 0xFF;
                                adr = (char *) adr + 1;
                                *(char *) adr = (d >> 8) & 0xFF;
                                adr = (char *) adr + 1;
                                mrg_tmp_ext_buf[0] = (d >> 16) & 0xFF;
                                s2 = 0;
                                mrg_tmp_ext_size = 1;
                            }
                        } else {
                            ((char *) adr)[0] = d & 0xFF;
                            ((char *) adr)[1] = (d >> 8) & 0xFF;
                            ((char *) adr)[2] = (d >> 16) & 0xFF;
                            adr = (char *) adr + 3;
                            s2 -= 3;
                        }
                    }

                    mrg_tmp_ext_buf_p = mrg_tmp_ext_buf;
                    for (; cnt > 0; cnt--) {
                        mrg_tmp_ext_buf_p[mrg_tmp_ext_size] = d & 0xFF;
                        mrg_tmp_ext_buf_p[mrg_tmp_ext_size + 1] = (d >> 8) & 0xFF;
                        mrg_tmp_ext_buf_p[mrg_tmp_ext_size + 2] = (d >> 16) & 0xFF;
                        mrg_tmp_ext_size += 3;
                    }
                }
            } while (s2 > 0);
        }
    }
    return s;
}
