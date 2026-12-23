// mcmain.c -- the memory card: finds, makes, loads and saves the game's files
//
// All of them are in the folder BESLES-51813: icon.sys, the icon, an almost empty file with the name of the folder, and
// the save files, whose names end with a number of two digits. Save file 0 holds the options and the rankings
// (SAVE_BUFS), 1 to 10 a player and the world tour (SAVE_BUF). Each starts with a memcard_header.
//
// Memcard_SaveLoadMode is an MC_MODE: SYSSAVE and SYSLOAD are for save file 0, SAVE and LOAD for the others.

#include "common.h"

static void init_work(void);
static void _MCerror(char *msg);
static int _MCerrcheck(int n);
static void memcard_LoadIconData(void);

static unsigned char rwbuff[1024];
static void *icon_data;
static int icon_data_size;
static char buffer[38 * 1024];
int Memcard_SaveLoadMode = MC_MODE_SYSSAVE_BOOT;
static struct {
    RwUInt32 code;
    RwUInt32 mainstep;
    int errcnt;                                             // tries so far
    int count;                                              // save files found
    int mode;
    int port;
    int slot;
    int type;                                               // of the card, from sceMcGetInfo: 2 for a PS2 memory card
    int free;                                               // clusters of 1024 bytes
    int format;                                             // 0 if the card isn't formatted
    int cmd;                                                // what sceMcSync waited for
    int result;                                             // and how it ended
    int fd;
    int entry;                                              // entries in dir
    int newdata;                                            // the entry that was looked for, or -1
    int sel;                                                // number of the chosen save file
    int size;
    sceMcIconSys icon;
    sceMcTblGetDir dir[16] __attribute__((aligned(64)));
    sceMcTblGetDir ent[11];                                 // by number of the save file
    int check_header[11];                                   // 1 if the save file could be read
    unsigned char fname[64];
    memcard_header mch;
} localwork, *lw = &localwork;
static unsigned char *MCiconname[3] = { "icon1.ico", "icon1.ico", "icon1.ico" };
static int flag_ps1[2] = { 0 };
static struct {
    void *address;
    size_t length;
} specwork, *spec = &specwork;
int debugsavefreesize;

/*
================
MemCardSetAddress

The data to save, or where to load it
================
*/
void MemCardSetAddress(void *address)
{
    spec->address = address;
}

/*
================
MemCardSetLength
================
*/
void MemCardSetLength(size_t length)
{
    spec->length = length;
}

/*
================
init_work
================
*/
static void init_work(void)
{
    memset(&localwork, 0, sizeof(localwork));
}

/*
================
MemCardSetSlot
================
*/
void MemCardSetSlot(int slot)
{
    lw->port = slot;
}

/*
================
MemCardGetType
================
*/
int MemCardGetType(void)
{
    return lw->type;
}

/*
================
MemCardGetFormat
================
*/
int MemCardGetFormat(void)
{
    return lw->format;
}

/*
================
MemCardSetSelect

Chooses a save file by its number
================
*/
int MemCardSetSelect(int sel)
{
    lw->sel = sel;
    return lw->sel;
}

/*
================
calc_sum

Adds up len bytes
================
*/
signed char calc_sum(unsigned char *p, long len)
{
    signed char s;

    s = 0;
    while (len--) {
        s += *p++;
    }
    return s;
}

/*
================
MemCardInitHeader

Fills in icon.sys: the title, the names of the icons, and the colours and lights behind them
================
*/
void MemCardInitHeader(sceMcIconSys *icon)
{
    static sceVu0IVECTOR bgcolor[4] = {
        { 128 },
        { 0, 128 },
        { 0, 0, 128 },
        { 128, 128, 128 }
    };
    static sceVu0FVECTOR lightdir[3] = {
        { 0.5f, 0.5f, 0.5f },
        { 0.0f, -0.4f, -0.1f },
        { -0.5f, -0.5f, 0.5f }
    };
    static sceVu0FVECTOR lightcol[3] = {
        { 0.48f, 0.48f, 0.03f },
        { 0.5f, 0.33f, 0.2f },
        { 0.14f, 0.14f, 0.38f }
    };
    static sceVu0FVECTOR ambient = { 0.5f, 0.5f, 0.5f };

    strcpy(icon->Head, "PS2D");
    icon->Reserv1 = 0;
    icon->OffsLF = 22;
    icon->Reserv2 = 0;
    icon->TransRate = 96;

    memcpy(icon->BgColor, bgcolor, sizeof(bgcolor));
    memcpy(icon->LightDir, lightdir, sizeof(lightdir));
    memcpy(icon->LightColor, lightcol, sizeof(lightcol));
    memcpy(icon->Ambient, ambient, sizeof(ambient));

    strcpy(icon->TitleName, "ＥＵＲＯＰＥＡＮ　　　ＴＥＮＮＩＳ　ＰＲＯ");

    strcpy(icon->FnameView, "icon1.ico");
    strcpy(icon->FnameCopy, "icon1.ico");
    strcpy(icon->FnameDel, "icon1.ico");

    bzero(icon->Reserve3, sizeof(icon->Reserve3));
}

/*
================
MemCardSystemInit

-101, -120 and -121 are the errors of sceMcInit
================
*/
void MemCardSystemInit(void)
{
    int ret;

    init_work();

    MemCardLoadIopModule();

    MemCardInitHeader(&lw->icon);
    memcard_LoadIconData();

    ret = sceMcInit();
    switch (ret) {
    case -101:
        _MCerror("MCinit Failed.\n");
        break;
    case -120:
        _MCerror("MCinit InvalidVersion mcserv.irx.\n");
        break;
    case -121:
        _MCerror("MCinit InvalidVersion mcman.irx.\n");
        break;
    default:
        printf("MCinit ok.\n");
    }
}

/*
================
MemCardSystemEnd
================
*/
void MemCardSystemEnd(void)
{
}

/*
================
MemCardSystemTerm

Does one step of the work with the card, and waits until it is done. seq says which:

3   is it a PS2 memory card
4   is it one, and is it formatted
5   is the game's folder there
6   are the files in it that it should have
7   read all save files for the panels, and add a panel for a new one
8   does the chosen save file exist
9   read all save files for the panels again
10  nothing
31  format the card
32  save
33  load
34  make the folder and its files
40  is there a PS2 memory card in the first slot
43  can a game be saved on the card in the first slot

Returns 0 for yes or success, and otherwise
1   it failed, or the data is damaged; for 43: no room
2   not a PS2 memory card
3   no card, or an error of the card
4   not formatted
5   no folder
6   a file is missing or has a wrong size
7   there is a folder
8   the files are all there
9   the save file exists
10  no save file
11  not enough room
12  an empty save file
13  given up after 20 tries
================
*/
int MemCardSystemTerm(int seq)
{
    int ret;
    int i;
    int j;
    int start;
    int end;
    int size;
    int tmpsize;
    int datasize1;
    int datasize;
    int src;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int f;
    unsigned char tmpstr[128];
    char icon_name[128];    // unused as well
    void *p;
    int left_size;

    if (Memcard_SaveLoadMode == 0 || Memcard_SaveLoadMode == 1 ||
        Memcard_SaveLoadMode == 2 || Memcard_SaveLoadMode == 3) {
        start = end = 0;
        datasize1 = 37;
        datasize = 37 * 1024 - sizeof(lw->mch);
    } else {
        start = 1;
        end = 10;
        datasize1 = 7;
        datasize = 7 * 1024 - sizeof(lw->mch);
    }
    switch (seq) {
    case 4:
        lw->errcnt = 0;

        do {
            sceMcSync(0, &lw->cmd, &lw->result);

            ret = sceMcGetInfo(lw->port, lw->slot, &lw->type, &lw->free, &lw->format);
            lw->errcnt++;
            sceMcSync(0, &lw->cmd, &lw->result);
        } while (_MCerrcheck(ret) && lw->errcnt < 20);

        if (lw->errcnt == 20) {
            return 13;
        }
        if (lw->result < -4) {
            ret = MemCardGetType();
            switch (ret) {
            case 1:
            case 2:
            case 3:
                return 2;
            case 0:
                return 3;
            }
            return 2;
        }
        if (lw->result == 0) {
            // nothing under this test in the release
        } else if (lw->result == -1) {
            // nothing under this test in the release
        } else if (lw->result == -2) {
            // nothing under this test in the release
        } else {
            // nothing under this test in the release
        }

        ret = MemCardGetType();
        switch (ret) {
        case 2:
            if (lw->format == 0) {
                return 4;
            }
            return 0;
        }
        return 2;
    case 5:
        lw->result = 0;
        lw->newdata = -1;

        while (1) {
            strcpy(lw->fname, "/");
            strcat(lw->fname, "BESLES-51813");
            lw->errcnt = 0;

            do {
                sceMcSync(0, &lw->cmd, &lw->result);

                ret = sceMcGetDir(lw->port, lw->slot, lw->fname, lw->result, 16, lw->dir);
                sceMcSync(0, &lw->cmd, &lw->result);

                lw->errcnt++;
            } while (_MCerrcheck(ret) && lw->errcnt < 20);
            if (lw->errcnt == 20) {
                return 13;
            }

            if (lw->result < -4) {
                return 3;
            }
            lw->entry = lw->result;

            lw->newdata = MemCardIsFileExist("BESLES-51813");
            if (lw->result > 16 && lw->newdata < 0) {
                continue;
            }
            break;
        }

        if (lw->newdata >= 0) {
            return 7;
        }
        return 5;
    case 6:
        lw->result = 0;
        lw->newdata = -1;

        while (1) {
            strcpy(lw->fname, "/");
            strcat(lw->fname, "BESLES-51813");
            strcat(lw->fname, "/*");
            lw->errcnt = 0;

            do {
                sceMcSync(0, &lw->cmd, &lw->result);

                ret = sceMcGetDir(lw->port, lw->slot, lw->fname, lw->result, 16, lw->dir);
                sceMcSync(0, &lw->cmd, &lw->result);

                lw->errcnt++;
            } while (_MCerrcheck(ret) && lw->errcnt < 20);
            if (lw->errcnt == 20) {
                return 13;
            }
            if (lw->result < -4) {
                return 3;
            }
            lw->entry = lw->result;
            lw->newdata = MemCardIsFileExist("icon.sys");
            if (lw->result > 16 && lw->newdata < 0) {
                continue;
            }
            break;
        }

        if (lw->newdata == -1) {
            return 6;
        }

        lw->newdata = MemCardCompareFileSize(lw->newdata, sizeof(lw->icon));
        if (lw->newdata == -1) {
            return 6;
        }

        for (i = 0; i < 3; i++) {
            lw->result = 0;
            lw->newdata = -1;

            while (1) {
                strcpy(lw->fname, "/");
                strcat(lw->fname, "BESLES-51813");
                strcat(lw->fname, "/*");

                lw->errcnt = 0;

                do {
                    sceMcSync(0, &lw->cmd, &lw->result);

                    ret = sceMcGetDir(lw->port, lw->slot, lw->fname, lw->result, 16, lw->dir);
                    lw->errcnt++;
                    sceMcSync(0, &lw->cmd, &lw->result);
                } while (_MCerrcheck(ret) && lw->errcnt < 20);

                if (lw->errcnt == 20) {
                    return 13;
                }

                if (lw->result < -4) {
                    return 3;
                }
                lw->newdata = MemCardIsFileExist(MCiconname[i]);
                if (lw->result > 16 && lw->newdata < 0) {
                    continue;
                }
                break;
            }

            if (lw->newdata == -1) {
                return 6;
            }

            {
                int MCiconsize[] = { 17550, 17550, 17550 };

                lw->newdata = MemCardCompareFileSize(lw->newdata, MCiconsize[i]);
                lw->newdata = 0;    // NOTE: so the size of the icons doesn't matter
                if (lw->newdata == -1) {
                    return 6;
                }
            }
        }

        lw->result = 0;
        lw->newdata = -1;

        while (1) {
            strcpy(lw->fname, "/");
            strcat(lw->fname, "BESLES-51813");
            strcat(lw->fname, "/*");
            lw->errcnt = 0;

            do {
                sceMcSync(0, &lw->cmd, &lw->result);

                ret = sceMcGetDir(lw->port, lw->slot, lw->fname, lw->result, 16, lw->dir);
                sceMcSync(0, &lw->cmd, &lw->result);

                lw->errcnt++;
            } while (_MCerrcheck(ret) && lw->errcnt < 20);
            if (lw->errcnt == 20) {
                return 13;
            }
            if (lw->result < -4) {
                return 3;
            }
            lw->entry = lw->result;
            lw->newdata = MemCardIsFileExist("BESLES-51813");
            if (lw->result > 16 && lw->newdata < 0) {
                continue;
            }
            break;
        }

        if (lw->newdata == -1) {
            return 6;
        }
        lw->newdata = MemCardCompareFileSize(lw->newdata, 1);
        if (lw->newdata == -1) {
            return 6;
        }

        lw->result = 0;
        lw->newdata = -1;

        while (1) {
            strcpy(lw->fname, "/");
            strcat(lw->fname, "BESLES-51813");
            strcat(lw->fname, "/*");
            ret = sceMcGetDir(lw->port, lw->slot, lw->fname, lw->result, 16, lw->dir);
            sceMcSync(0, &lw->cmd, &lw->result);

            if (lw->result < -4) {
                return 3;
            }

            sprintf(tmpstr, "%s%02d", "BESLES-51813", 0);

            lw->entry = lw->result;
            lw->newdata = MemCardIsFileExist(tmpstr);
            if (lw->result > 16 && lw->newdata < 0) {
                continue;
            }
            break;
        }

        if (lw->newdata == -1) {
            return 6;
        }

        return 8;
    case 31:
        lw->errcnt = 0;

        do {
            sceMcSync(0, &lw->cmd, &lw->result);

            ret = sceMcFormat(lw->port, lw->slot);
            lw->errcnt++;
            sceMcSync(0, &lw->cmd, &lw->result);
        } while (_MCerrcheck(ret) && lw->errcnt < 20);

        if (lw->errcnt == 20) {
            return 13;
        }
        if (lw->result < 0) {
            return 1;
        }
        return 0;
    case 34:
        lw->errcnt = 0;

        do {
            sceMcSync(0, &lw->cmd, &lw->result);

            ret = sceMcGetInfo(lw->port, lw->slot, &lw->type, &lw->free, &lw->format);
            lw->errcnt++;
            sceMcSync(0, &lw->cmd, &lw->result);
        } while (_MCerrcheck(ret) && lw->errcnt < 20);

        if (lw->errcnt == 20) {
            return 13;
        }

        printf("【MC】空き容量＝[%d]クラスタ\n", lw->free);
        if (lw->free < 110) {
            return 11;
        }
        size = sizeof(lw->icon);
        size = (size + 1023) / 1024;
        if (size > lw->free) {
            return 11;
        }

        tmpsize = 0;
        for (i = 0; i < 1; i++) {
            tmpsize = icon_data_size;
        }

        tmpsize = (tmpsize + 1023) / 1024;
        if (tmpsize > lw->free) {
            return 11;
        }

        // the folder
        strcpy(lw->fname, "/");
        strcat(lw->fname, "BESLES-51813");
        lw->errcnt = 0;

        do {
            sceMcSync(0, &lw->cmd, &lw->result);

            ret = sceMcMkdir(lw->port, lw->slot, lw->fname);
            lw->errcnt++;
            sceMcSync(0, &lw->cmd, &lw->result);
        } while (_MCerrcheck(ret) && lw->errcnt < 20);

        if (lw->errcnt == 20) {
            return 13;
        }
        if (lw->result < -4) {
            return 3;
        }

        // icon.sys
        strcpy(lw->fname, "/");
        strcat(lw->fname, "BESLES-51813");
        strcat(lw->fname, "/");
        strcat(lw->fname, "icon.sys");
        lw->errcnt = 0;

        do {
            sceMcSync(0, &lw->cmd, &lw->result);

            ret = sceMcOpen(lw->port, lw->slot, lw->fname, 0x203);
            lw->errcnt++;
            sceMcSync(0, &lw->cmd, &lw->result);
        } while (_MCerrcheck(ret) && lw->errcnt < 20);

        if (lw->errcnt == 20) {
            return 13;
        }
        if (lw->result <= -1) {
            return 3;
        }

        lw->fd = lw->result;

        lw->errcnt = 0;

        do {
            sceMcSync(0, &lw->cmd, &lw->result);

            ret = sceMcWrite(lw->fd, &lw->icon, sizeof(lw->icon));
            lw->errcnt++;
            sceMcSync(0, &lw->cmd, &lw->result);
        } while (_MCerrcheck(ret) && lw->errcnt < 20);

        if (lw->errcnt == 20) {
            return 13;
        }
        if (lw->result <= -1) {
            return 3;
        }

        lw->errcnt = 0;

        do {
            sceMcSync(0, &lw->cmd, &lw->result);

            ret = sceMcClose(lw->fd);
            lw->errcnt++;
            sceMcSync(0, &lw->cmd, &lw->result);
        } while (_MCerrcheck(ret) && lw->errcnt < 20);

        if (lw->errcnt == 20) {
            return 13;
        }
        if (lw->result <= -1) {
            return 3;
        }

        // the file with the name of the folder: one byte
        strcpy(lw->fname, "/");
        strcat(lw->fname, "BESLES-51813");
        strcat(lw->fname, "/");
        strcat(lw->fname, "BESLES-51813");
        lw->errcnt = 0;

        do {
            sceMcSync(0, &lw->cmd, &lw->result);

            ret = sceMcOpen(lw->port, lw->slot, lw->fname, 0x203);
            lw->errcnt++;
            sceMcSync(0, &lw->cmd, &lw->result);
        } while (_MCerrcheck(ret) && lw->errcnt < 20);

        if (lw->errcnt == 20) {
            return 13;
        }
        if (lw->result <= -1) {
            return 3;
        }

        lw->fd = lw->result;

        rwbuff[0] = 0;
        sceMcWrite(lw->fd, rwbuff, 1);
        sceMcSync(0, &lw->cmd, &lw->result);

        if (lw->result <= -1) {
            return 3;
        }

        lw->errcnt = 0;

        do {
            sceMcSync(0, &lw->cmd, &lw->result);

            ret = sceMcClose(lw->fd);
            lw->errcnt++;
            sceMcSync(0, &lw->cmd, &lw->result);
        } while (_MCerrcheck(ret) && lw->errcnt < 20);

        if (lw->errcnt == 20) {
            return 13;
        }
        if (lw->result <= -1) {
            return 3;
        }

        // the icon, in pieces of 1024 bytes
        for (i = 0; i < 1; i++) {
            strcpy(lw->fname, "/");
            strcpy(lw->fname, "BESLES-51813");    // BUG: strcat was meant; it still finds the folder
            strcat(lw->fname, "/");
            strcat(lw->fname, MCiconname[i]);

            lw->errcnt = 0;

            do {
                sceMcSync(0, &lw->cmd, &lw->result);

                ret = sceMcOpen(lw->port, lw->slot, lw->fname, 0x203);
                lw->errcnt++;
                sceMcSync(0, &lw->cmd, &lw->result);
            } while (_MCerrcheck(ret) && lw->errcnt < 20);

            if (lw->errcnt == 20) {
                return 13;
            }
            if (lw->result <= -1) {
                return 3;
            }

            lw->fd = lw->result;

            size = 1024;
            p = icon_data;
            left_size = icon_data_size;
            while (size == 1024) {
                memcpy(rwbuff, p, 1024);
                if (left_size >= 1024) {
                    size = 1024;
                } else {
                    size = left_size;
                }
                p = (char *) p + size;
                left_size -= size;

                sceMcWrite(lw->fd, rwbuff, size);
                sceMcSync(0, &lw->cmd, &lw->result);

                if (lw->result <= -1) {
                    return 3;
                }
            }

            sceMcClose(lw->fd);
            sceMcSync(0, &lw->cmd, &lw->result);
        }

        if (lw->result <= -1) {
            return 3;
        }

        // save file 0
        strcpy(lw->fname, "/");
        strcat(lw->fname, "BESLES-51813");
        strcat(lw->fname, "/");

        sprintf(tmpstr, "%s%02d", "BESLES-51813", 0);
        strcat(lw->fname, tmpstr);

        lw->errcnt = 0;

        do {
            sceMcSync(0, &lw->cmd, &lw->result);

            ret = sceMcOpen(lw->port, lw->slot, lw->fname, 0x203);
            lw->errcnt++;
            sceMcSync(0, &lw->cmd, &lw->result);
        } while (_MCerrcheck(ret) && lw->errcnt < 20);

        if (lw->errcnt == 20) {
            return 13;
        }
        if (lw->result <= -1) {
            return 3;
        }

        lw->fd = lw->result;

        lw->mch.version = 1;

        lw->mch.sum = 0;

        sceMcWrite(lw->fd, &lw->mch, sizeof(lw->mch));
        sceMcSync(0, &lw->cmd, &lw->result);

        if (lw->result <= -1) {
            return 3;
        }

        sceMcFlush(lw->fd);
        sceMcSync(0, &lw->cmd, &lw->result);

        if (lw->result <= -1) {
            return 3;
        }

        memset(buffer, 0, sizeof(buffer));
        memcpy(buffer, spec->address, spec->length);
        sceMcWrite(lw->fd, buffer, 37 * 1024 - sizeof(lw->mch));
        sceMcSync(0, &lw->cmd, &lw->result);

        if (lw->result <= -1) {
            return 3;
        }

        sceMcFlush(lw->fd);
        sceMcSync(0, &lw->cmd, &lw->result);

        if (lw->result <= -1) {
            return 3;
        }

        lw->errcnt = 0;

        do {
            sceMcSync(0, &lw->cmd, &lw->result);

            ret = sceMcClose(lw->fd);
            lw->errcnt++;
            sceMcSync(0, &lw->cmd, &lw->result);
        } while (_MCerrcheck(ret) && lw->errcnt < 20);

        if (lw->errcnt == 20) {
            return 13;
        }
        if (lw->result <= -1) {
            return 3;
        }

        return 0;
    case 7:
        memset(lw->ent, 0, sizeof(lw->ent));
        for (i = start; i <= end; i++) {
            lw->result = 0;
            lw->newdata = -1;

            do {
                strcpy(lw->fname, "/");
                strcat(lw->fname, "BESLES-51813");
                strcat(lw->fname, "/");
                sprintf(tmpstr, "%s%02d", "BESLES-51813", i);
                strcat(lw->fname, tmpstr);

                ret = sceMcGetDir(lw->port, lw->slot, lw->fname, lw->result, 16, lw->dir);
                sceMcSync(0, &lw->cmd, &lw->result);

                if (lw->result < -4) {
                    return 3;
                }

                lw->newdata = MemCardIsFileExist(tmpstr);

                if (lw->newdata >= 0) {
                    memcpy(&lw->ent[i], &lw->dir[lw->newdata], sizeof(lw->ent[i]));
                    break;
                }
            } while (lw->result > 16);
        }

        for (i = 0; i < 11; i++) {
            SetPanelField(i, NULL, NULL, 2);
        }
        j = -1;
        lw->count = 0;
        for (i = start; i <= end; i++) {
            int tmp;

            strcpy(lw->fname, "/");
            strcat(lw->fname, "BESLES-51813");
            strcat(lw->fname, "/");
            sprintf(tmpstr, "%s%02d", "BESLES-51813", i);
            strcat(lw->fname, tmpstr);

            lw->sel = i;
            tmp = MemCardIsFileExist(tmpstr);

            if (tmp != -1) {
                if (lw->dir[tmp].FileSizeByte == datasize + sizeof(lw->mch)) {
                    ret = MemCardSystemLoad(buffer, datasize);
                    switch (ret) {
                    case 3:
                        return 3;
                    case 12:
                        lw->check_header[i] = 0;
                        break;
                    case 1:
                        lw->check_header[i] = 0;
                        SetPanelField(i, NULL, NULL, 2);
                        j = i;
                        lw->count++;
                        break;
                    default:
                        lw->check_header[i] = 1;
                        SetPanelField(i, buffer, &lw->dir[tmp], 0);
                        j = i;
                        lw->count++;
                    }
                } else {
                    lw->check_header[i] = 0;
                    SetPanelField(i, NULL, NULL, 2);
                    j = i;
                    lw->count++;
                }
            }
        }
        // is there room for a new one
        f = 0;
        if (lw->free > datasize1 && j < 10) {
            if (Memcard_SaveLoadMode == 4) {
                f = 1;
            }
            if (j < 0 && (Memcard_SaveLoadMode == 0 || Memcard_SaveLoadMode == 1)) {
                f = 1;
            }
        }
        if (f) {
            j++;
            if (Memcard_SaveLoadMode == 4 && j == 0) {
                j = 1;
            }
            SetPanelField(j, NULL, NULL, 1);
        }

        MemCardSetEntry(j + 1);

        if (Memcard_SaveLoadMode == 5 || Memcard_SaveLoadMode == 2 || Memcard_SaveLoadMode == 3) {
            if (lw->count == 0) {
                return 10;
            }
        }

        if (Memcard_SaveLoadMode == 4 || Memcard_SaveLoadMode == 0 || Memcard_SaveLoadMode == 1) {
            if (lw->count == 0 && f == 0) {
                return 11;
            }
        }
        return 0;
    case 9:
        lw->result = 0;
        lw->newdata = -1;

        while (1) {
            strcpy(lw->fname, "/");
            strcat(lw->fname, "BESLES-51813");
            strcat(lw->fname, "/*");
            lw->errcnt = 0;

            do {
                sceMcSync(0, &lw->cmd, &lw->result);

                ret = sceMcGetDir(lw->port, lw->slot, lw->fname, lw->result, 16, lw->dir);
                lw->errcnt++;
                sceMcSync(0, &lw->cmd, &lw->result);
            } while (_MCerrcheck(ret) && lw->errcnt < 20);

            if (lw->errcnt == 20) {
                return 13;
            }
            if (lw->result < -4) {
                return 3;
            }
            lw->entry = lw->result;
            lw->newdata = MemCardIsFileExist("icon.sys");
            if (lw->result > 16 && lw->newdata < 0) {
                continue;
            }
            break;
        }

        memset(lw->ent, 0, sizeof(lw->ent));

        for (i = start; i <= end; i++) {
            lw->result = 0;
            lw->newdata = -1;

            do {
                strcpy(lw->fname, "/");
                strcat(lw->fname, "BESLES-51813");
                strcat(lw->fname, "/");
                sprintf(tmpstr, "%s%02d", "BESLES-51813", i);
                strcat(lw->fname, tmpstr);

                lw->errcnt = 0;

                do {
                    sceMcSync(0, &lw->cmd, &lw->result);

                    ret = sceMcGetDir(lw->port, lw->slot, lw->fname, lw->result, 16, lw->dir);
                    lw->errcnt++;
                    sceMcSync(0, &lw->cmd, &lw->result);
                } while (_MCerrcheck(ret) && lw->errcnt < 20);

                if (lw->errcnt == 20) {
                    return 13;
                }
                if (lw->result < -4) {
                    return 3;
                }

                lw->newdata = MemCardIsFileExist(tmpstr);

                if (lw->newdata >= 0) {
                    memcpy(&lw->ent[i], &lw->dir[lw->newdata], sizeof(lw->ent[i]));
                    break;
                }
            } while (lw->result > 16);
        }

        for (i = 0; i < 11; i++) {
            SetPanelField(i, NULL, NULL, 2);
        }
        lw->count = 0;
        j = 0;
        for (i = start; i <= end; i++) {
            int tmp;

            strcpy(lw->fname, "/");
            strcat(lw->fname, "BESLES-51813");
            strcat(lw->fname, "/");
            sprintf(tmpstr, "%s%02d", "BESLES-51813", i);
            strcat(lw->fname, tmpstr);

            lw->sel = i;
            tmp = MemCardIsFileExist(tmpstr);

            if (tmp != -1) {
                if (lw->dir[tmp].FileSizeByte == datasize + sizeof(lw->mch)) {
                    ret = MemCardSystemLoad(buffer, datasize);
                    switch (ret) {
                    case 3:
                        return 3;
                    case 12:
                        lw->check_header[i] = 0;
                        break;
                    case 1:
                        lw->check_header[i] = 0;
                        SetPanelField(i, NULL, NULL, 2);
                        j = i;
                        lw->count++;
                        break;
                    default:
                        lw->check_header[i] = 1;
                        SetPanelField(i, buffer, &lw->dir[tmp], 0);
                        j = i;
                        lw->count++;
                    }
                } else {
                    lw->check_header[i] = 0;
                    SetPanelField(i, NULL, NULL, 2);
                    j = i;
                    lw->count++;
                }
            }
        }
        MemCardSetEntry(j + 1);

        return 0;
    case 8:
        strcpy(lw->fname, "/");
        strcat(lw->fname, "BESLES-51813");
        strcat(lw->fname, "/");
        sprintf(tmpstr, "%s%02d", "BESLES-51813", lw->sel);
        strcat(lw->fname, tmpstr);

        lw->errcnt = 0;

        do {
            sceMcSync(0, &lw->cmd, &lw->result);

            ret = sceMcGetInfo(lw->port, lw->slot, &lw->type, &lw->free, &lw->format);
            lw->errcnt++;
            sceMcSync(0, &lw->cmd, &lw->result);
        } while (_MCerrcheck(ret) && lw->errcnt < 20);

        if (lw->errcnt == 20) {
            return 13;
        }
        if (lw->result < -4) {
            return 3;
        }

        ret = MemCardIsFileExistEntry(tmpstr, lw->sel);
        if (ret >= 0) {
            return 9;
        }
        return 10;
    case 32:
        memset(buffer, 0, sizeof(buffer));
        memcpy(buffer, spec->address, spec->length);
        ret = MemCardSystemSave(buffer, datasize);
        return ret;
    case 33:
        // NOTE: copies whatever is in the buffer even if loading failed
        ret = MemCardSystemLoad(buffer, datasize);
        memcpy(spec->address, buffer, spec->length);
        return ret;
    case 3:
        ret = sceMcGetInfo(lw->port, lw->slot, &lw->type, NULL, NULL);
        sceMcSync(0, &lw->cmd, &lw->result);
        ret = MemCardGetType();
        switch (ret) {
        case 1:
        case 3:
            return 2;
        }
        if (lw->result < -4) {
            return 3;
        }
        return 0;
    case 10:
        return 0;
    case 40:
        for (i = 0; i < 1; i++) {
            lw->port = i;
            lw->slot = 0;

            sceMcGetInfo(lw->port, lw->slot, &lw->type, NULL, NULL);
            sceMcSync(0, &lw->cmd, &lw->result);

            if (lw->cmd != 1) {
                continue;
            }
            ret = MemCardGetType();
            if (lw->result < -4) {
                switch (ret) {
                case 1:
                case 3:
                    return 2;
                }
                continue;
            }
            switch (lw->result) {
            case -2:
            case -1:
            case 0:
                switch (ret) {
                case 1:
                case 3:
                    return 2;
                case 2:
                    return 0;
                }
                break;
            }
        }
        return 3;
    case 43:
        f = 0;
        for (i = 0; i < 1; i++) {
            lw->port = i;
            lw->slot = 0;
            lw->errcnt = 0;

            do {
                sceMcSync(0, &lw->cmd, &lw->result);
                ret = sceMcGetInfo(lw->port, lw->slot, &lw->type, &lw->free, &lw->format);
                sceMcSync(0, &lw->cmd, &lw->result);

                lw->errcnt++;
            } while (_MCerrcheck(ret) && lw->errcnt < 20);
            if (lw->errcnt == 20) {
                continue;
            }
            ret = MemCardGetType();
            switch (ret) {
            case 0:
            case 1:
            case 3:
            default:
                continue;
            case 2:
                if (lw->free >= 110) {
                    return 0;
                }
                if (lw->format == 0) {
                    return 0;
                }
                break;
            }

            strcpy(lw->fname, "/");
            strcat(lw->fname, "BESLES-51813");
            strcat(lw->fname, "/");
            sprintf(tmpstr, "%s%02d", "BESLES-51813", 0);
            strcat(lw->fname, tmpstr);

            lw->errcnt = 0;

            do {
                sceMcSync(0, &lw->cmd, &lw->result);
                ret = sceMcGetDir(lw->port, lw->slot, lw->fname, lw->result, 16, lw->dir);
                lw->errcnt++;
                sceMcSync(0, &lw->cmd, &lw->result);
            } while (_MCerrcheck(ret) && lw->errcnt < 20);

            if (lw->errcnt == 20) {
                continue;
            }
            if (lw->result < -4) {
                continue;
            }
            lw->entry = lw->result;

            lw->newdata = MemCardIsFileExist(tmpstr);
            if (lw->newdata >= 0) {
                return 0;
            }

            f++;
        }
        if (f) {
            return 1;
        }
        return 3;
    }
    return 1;
}

/*
================
MemCardLoadIopModule

Does nothing in this release: main.c loads the modules
================
*/
void MemCardLoadIopModule(void)
{
}

/*
================
MemCardSystemLoad

Loads the chosen save file. Returns the same numbers as MemCardSystemTerm
================
*/
int MemCardSystemLoad(void *address, long length)
{
    int ret;
    unsigned char tmpstr[128];
    signed char sum;

    strcpy(lw->fname, "/");
    strcat(lw->fname, "BESLES-51813");
    strcat(lw->fname, "/");

    sprintf(tmpstr, "%s%02d", "BESLES-51813", lw->sel);
    strcat(lw->fname, tmpstr);

    printf("【MC】load..%s\n", lw->fname);

    lw->errcnt = 0;

    do {
        sceMcSync(0, &lw->cmd, &lw->result);

        ret = sceMcOpen(lw->port, lw->slot, lw->fname, 1);
        lw->errcnt++;
        sceMcSync(0, &lw->cmd, &lw->result);
    } while (_MCerrcheck(ret) && lw->errcnt < 20);

    if (lw->errcnt == 20) {
        return 13;
    }
    if (lw->result <= -1) {
        return 3;
    }

    lw->fd = lw->result;

    sceMcRead(lw->fd, &lw->mch, sizeof(lw->mch));
    sceMcSync(0, &lw->cmd, &lw->result);

    if (lw->result < -4) {
        return 3;
    } else if (lw->result <= -1) {
        return 1;
    }

    printf("【MC】header_version = %d\n", lw->mch.version);
    if (lw->mch.version == 0xFF) {
        sceMcClose(lw->fd);
        sceMcSync(0, &lw->cmd, &lw->result);

        if (lw->result <= -1) {
            return 3;
        }
        return 12;
    }

    sum = 0;

    sceMcRead(lw->fd, address, length);
    sceMcSync(0, &lw->cmd, &lw->result);

    if (lw->result < -4) {
        return 3;
    } else if (lw->result <= -1) {
        return 1;
    }
    if (lw->result != length) {
        return 1;
    }

    if (lw->sel > 0) {
        sum = lw->mch.sum - (calc_sum(address, length) + lw->sel);
    }

    if (sum) {
        printf("/ / / / / / チェックサムエラー（%d）\n", sum);
        sceMcClose(lw->fd);
        sceMcSync(0, &lw->cmd, &lw->result);

        if (lw->result <= -1) {
            return 3;
        }
        return 1;
    }

    sceMcClose(lw->fd);
    sceMcSync(0, &lw->cmd, &lw->result);

    if (lw->result <= -1) {
        return 3;
    }

    return 0;
}

/*
================
MemCardSystemSave

Writes the chosen save file. Returns the same numbers as MemCardSystemTerm
================
*/
int MemCardSystemSave(void *address, long length)
{
    int ret;
    unsigned char tmpstr[128];
    int size;

    strcpy(lw->fname, "/");
    strcat(lw->fname, "BESLES-51813");
    strcat(lw->fname, "/");

    sprintf(tmpstr, "%s%02d", "BESLES-51813", lw->sel);
    strcat(lw->fname, tmpstr);

    lw->errcnt = 0;

    do {
        sceMcSync(0, &lw->cmd, &lw->result);

        ret = sceMcGetInfo(lw->port, lw->slot, &lw->type, &lw->free, &lw->format);
        lw->errcnt++;
        sceMcSync(0, &lw->cmd, &lw->result);
    } while (_MCerrcheck(ret) && lw->errcnt < 20);

    if (lw->errcnt == 20) {
        return 13;
    }
    printf("【MC】空き容量＝[%d]クラスタ\n", lw->free);

    if (lw->count == lw->sel) {
        // BUG: never true, so nothing checks for enough room
        if (MemCardIsFileExist(lw->fname) < -1) {
            size = (length + sizeof(lw->mch) + 1023) / 1024;

            if (size > lw->free) {
                return 11;
            }
        }
    }

    ret = sceMcOpen(lw->port, lw->slot, lw->fname, 0x203);
    sceMcSync(0, &lw->cmd, &lw->result);

    if (lw->result <= -1) {
        return 3;
    }

    lw->fd = lw->result;

    lw->mch.version = 1;
    lw->mch.sum = 0;

    if (lw->sel > 0) {
        lw->mch.sum = calc_sum(address, length) + lw->sel;
    }

    size = sizeof(lw->mch);
    sceMcWrite(lw->fd, &lw->mch, size);
    sceMcSync(0, &lw->cmd, &lw->result);

    if (lw->result < -4) {
        return 3;
    }
    if (lw->result >= 0) {
        if (lw->result != size) {
            return 1;
        }
    }
    switch (lw->result) {
    case -5:
    case -4:
    case -3:
    case -2:
        return 1;
    }

    sceMcFlush(lw->fd);
    sceMcSync(0, &lw->cmd, &lw->result);

    if (lw->result <= -1) {
        return 3;
    }

    size = length;
    sceMcWrite(lw->fd, address, size);
    sceMcSync(0, &lw->cmd, &lw->result);

    if (lw->result < -4) {
        return 3;
    }
    if (lw->result >= 0) {
        if (lw->result != size) {
            return 1;
        }
    }
    switch (lw->result) {
    case -5:
    case -4:
    case -3:
    case -2:
        return 1;
    }

    sceMcFlush(lw->fd);
    sceMcSync(0, &lw->cmd, &lw->result);

    if (lw->result <= -1) {
        return 3;
    }

    lw->errcnt = 0;

    do {
        sceMcSync(0, &lw->cmd, &lw->result);

        ret = sceMcClose(lw->fd);
        lw->errcnt++;
        sceMcSync(0, &lw->cmd, &lw->result);
    } while (_MCerrcheck(ret) && lw->errcnt < 20);

    if (lw->errcnt == 20) {
        return 13;
    }
    if (lw->result <= -1) {
        return 3;
    }

    return 0;
}

/*
================
MemCardIsFileExist

Looks for name among the entries of the last sceMcGetDir. Returns its index, or -1
================
*/
int MemCardIsFileExist(unsigned char *name)
{
    int i;
    int ret = 0;

    for (i = 0; i < lw->entry; i++) {
        ret = strcmp(name, lw->dir[i].EntryName);
        if (ret == 0) {
            return i;
        }
    }

    return -1;
}

/*
================
MemCardIsFileExistEntry

Returns 0 if save file n has this name and could be read, otherwise -1
================
*/
int MemCardIsFileExistEntry(unsigned char *name, int n)
{
    int ret = 0;

    ret = strcmp(name, lw->ent[n].EntryName);
    if (ret == 0) {
        if (lw->check_header[n] == 1) {
            return 0;
        } else {
            return -1;
        }
    }

    return -1;
}

/*
================
MemCardCompareFileSize

Returns 0 if entry n of the last sceMcGetDir has this size, otherwise -1
================
*/
int MemCardCompareFileSize(int n, size_t size)
{
    if (lw->dir[n].FileSizeByte == size) {
        return 0;
    }

    return -1;
}

/*
================
_halt
================
*/
void _halt(void)
{
}

/*
================
_MCerror
================
*/
static void _MCerror(char *msg)
{
    printf("【MC】Error:%s\n", msg);
}

/*
================
_MCerrcheck

For the result of a function of the card library: 0 if it started, otherwise n
================
*/
static int _MCerrcheck(int n)
{
    switch (n) {
    case 0:
        return 0;
    default:
        if (n > 0) {
            _MCerror("Mc MultipleFunctions.\n");
        } else {
            _MCerror("Mc Err in.\n");
        }
    }

    return n;
}

// by the number of the function that sceMcSync waited for
static char *str_cmd[] = {
    "(none)", " 1.sceMcFuncNoCardInfo", " 2.sceMcFuncNoOpen", " 3.sceMcFuncNoClose", " 4.sceMcFuncNoSeek",
    " 5.sceMcFuncNoRead", " 6.sceMcFuncNoWrite", " 7.", " 8.", " 9.", "10.sceMcFuncNoFlush", "11.sceMcFuncNoMkdir",
    "12.sceMcFuncNoChdir", "13.sceMcFuncNoGetDir", "14.sceMcFuncNoFileInfo", "15.sceMcFuncNoDelete",
    "16.sceMcFuncNoFormat", "17.sceMcFuncNoUnformat", "18.sceMcFuncNoEntSpace"
};

/*
================
MCprintinfo
================
*/
void MCprintinfo(void)
{
    printf("【MC】[PORT=%d][SLOT=%d][cmd=%-24s][result=%d][type=%d][fd=%d]\n",
           lw->port, lw->slot, str_cmd[lw->cmd],
           lw->result, lw->type, lw->fd);
}

/*
================
MCprintinfoEx
================
*/
void MCprintinfoEx(void)
{
}

/*
================
MCprint_result
================
*/
void MCprint_result(void)
{
}

/*
================
MCprint_dirinfo
================
*/
void MCprint_dirinfo(void)
{
    int i;

    for (i = 0; i < lw->entry; i++) {
        printf("作成：%d年 %d月 %d日 %d;%02d:%02d\n",
               lw->dir[i]._Create.Year, lw->dir[i]._Create.Month, lw->dir[i]._Create.Day,
               lw->dir[i]._Create.Hour, lw->dir[i]._Create.Min, lw->dir[i]._Create.Sec);

        printf("修正：%d年 %d月 %d日 %d;%02d:%02d\n",
               lw->dir[i]._Modify.Year, lw->dir[i]._Modify.Month, lw->dir[i]._Modify.Day,
               lw->dir[i]._Modify.Hour, lw->dir[i]._Modify.Min, lw->dir[i]._Modify.Sec);

        printf("ファイルサイズ：%d Byte\n", lw->dir[i].FileSizeByte);
        printf("ファイル属性：%x\n", lw->dir[i].AttrFile);
        printf("エントリ名：%s\n", lw->dir[i].EntryName);
        printf("\n");
    }
}

/*
================
MemCardPrintFileList

Prints the save files that MemCardSystemTerm found
================
*/
void MemCardPrintFileList(void)
{
    int i;
    int start;
    int end;

    if (Memcard_SaveLoadMode == MC_MODE_SYSSAVE_BOOT || Memcard_SaveLoadMode == MC_MODE_SYSSAVE
            || Memcard_SaveLoadMode == MC_MODE_SYSLOAD_BOOT || Memcard_SaveLoadMode == MC_MODE_SYSLOAD) {
        start = end = 0;
    } else {
        start = 1;
        end = 10;
    }
    for (i = start; i <= end; i++) {
        printf("ファイル %d\n", i);
        printf("作成：%d年 %d月 %d日 %d;%02d:%02d\n",
               lw->ent[i]._Create.Year, lw->ent[i]._Create.Month, lw->ent[i]._Create.Day,
               lw->ent[i]._Create.Hour, lw->ent[i]._Create.Min, lw->ent[i]._Create.Sec);

        printf("修正：%d年 %d月 %d日 %d;%02d:%02d\n",
               lw->ent[i]._Modify.Year, lw->ent[i]._Modify.Month, lw->ent[i]._Modify.Day,
               lw->ent[i]._Modify.Hour, lw->ent[i]._Modify.Min, lw->ent[i]._Modify.Sec);

        printf("ファイルサイズ：%d Byte\n", lw->ent[i].FileSizeByte);
        printf("ファイル属性：%x\n", lw->ent[i].AttrFile);
        printf("エントリ名：%s\n", lw->ent[i].EntryName);
        printf("\n");
    }
}

/*
================
Memcard_SetMode
================
*/
void Memcard_SetMode(int mode)
{
    Memcard_SaveLoadMode = mode;
}

/*
================
Memcard_GetMode
================
*/
int Memcard_GetMode(void)
{
    return Memcard_SaveLoadMode;
}

/*
================
memcard_LoadIconData

Loads the icon from the disc and keeps trying until it is there. Nobody frees it
================
*/
static void memcard_LoadIconData(void)
{
    static char icon_name[128];
    int src;

    icon_data = Mem_Alloc(100 * 1024);
    strcpy(icon_name, "cdrom0:/icon.ico");
    Cdrom_ConvCdFname(icon_name, 1);

    do {
        src = sceOpen(icon_name, 1);
    } while (src < 0);
    icon_data_size = sceRead(src, icon_data, 100 * 1024);
    sceClose(src);
}
