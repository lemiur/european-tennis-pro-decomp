// main.c -- starts the drivers and modules, runs the game frame by frame, and counts frames

#include "common.h"

// timer 1's mode register, with the name of Sony's manual
#define T1_MODE ((volatile unsigned int *) 0x10000810)

static void main_ExitAll(void);
static void main_InitRw(void);
static void main_InitDriver(void);
static void main_DrwNowLoading(void);

static int main_vout_handler_id;
static int main_vout_enable_backup;
unsigned int main_v_cnt;
static sceGsDBuff db;
static int main_fps;
static int main_vag_enable;
static void *main_read_buf;
static int main_min_iop_free_mem;

/*
================
main
================
*/
int main(void)
{
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int res;
    int mt;
    Tsk *tsk;    // unused as well
    static int init_flag;
    static unsigned int old_v;

    Mem_Init();
    main_InitDriver();

    mem_DispMemInfoInError();

    main_read_buf = Mem_AllocWithType(-3, 1152 * 1024);
    Cdrom_InitFileSystem(main_read_buf, 1152 * 1024);
    DSOUND_InitModule();
    DBG_SetErrCbFunc(NULL);
    main_v_cnt = 0;
    MAIN_SetFPS(50);
    Timer_Init();
    main_InitRw();
    Rwutl_WorldCreate(100.0f);
    sceGsSyncVCallback(main_VinFunc);
    Cdrom_ReadMrgFile("cdrom0:/font.mrg", 32 * 1024);
    DBG_FontInitialize(NULL);
    Cdrom_ReleaseMrgFile();

    TSK_InitMdul();
    IPT_InitMdul(0);

    main_vout_handler_id = -1;

    UTL_InitMdul(320.0f, 256.0f);
    LGT_InitMdul();
    Mem_SetType(-9);
    CAM_InitMdul(Rwutl_GetWorld(), 10, 640, 512);
    DBG_SetErrCbFunc(UTL_DispErrFunc);
    Mem_ReturnType();
    Spr_InitModule(320.0f, 256.0f);
    Cdrom_ReadDummyFile("cdrom0:/dummy.bmp");
    TEX_InitMdul();
    MemCardSystemInit();
    RND_Init(0, 1234567);

    DSOUND_InitData(1);
    init_flag = 0;
    old_v = 0;
    main_vag_enable = 1;
    main_min_iop_free_mem = 0;

    while (1) {
        Timer_Start(0);
        Timer_Start(1);
        IPT_Exec();
        mt = Mem_SetType(0);
        res = GAME_Exec(&init_flag);
        Mem_SetType(mt);
        if (res) {
            break;
        }
        TSK_Exec(0, 1);
        TSK_Exec(-1, 1);
        if (main_vag_enable) {
            Sound_Exec();
        }
        RND_Generate(0);
        Timer_End(1);

        MAIN_WaitVSync(1);

        // at a lower rate, a frame that was ready in time waits for one more
        if (main_fps < 50) {
            if (Timer_Get(1) / 256.0f < 20.0f) {    // milliseconds
                MAIN_WaitVSync(1);
            }
        }
        Timer_End(0);

        old_v = main_v_cnt;
    }
    main_ExitAll();
    return 0;
}

/*
================
main_ExitAll

Ends what main started. The main loop only stops when GAME_Exec asks for it
================
*/
static void main_ExitAll(void)
{
    int n;
    int err;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    CAM_TermMdul();
    LGT_TermMdul();
    DBG_FontFinalize(NULL);
    Rwutl_TexDictionaryDestroy();

    RwEngineStop();
    RwEngineClose();
    RwEngineTerm();
    Timer_Term();
    n = Mem_FreeAll(-1, -1);

    Mem_Init();
}

/*
================
main_InitRw

Starts RenderWare and hands it the disc functions and the image formats
================
*/
static void main_InitRw(void)
{
    RwEngineOpenParams openParams;
    RwMemoryFunctions func;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    RwVideoMode info;    // unused as well
    int i;    // unused as well
    int mt;

    mt = Mem_SetType(-5);

    if (!RwEngineInit(NULL, rwENGINEINITNOFREELISTS)) {
        DBG_FatalErr("RwEngineInit failed.", NULL, NULL, NULL);
    }
    if (!RpWorldPluginAttach() || !RhSkinAnimPluginAttach()) {
        DBG_FatalErr("RW plugin attach failed.", NULL, NULL, NULL);
    }
    openParams.displayID = NULL;
    if (!RwEngineOpen(&openParams)) {
        DBG_FatalErr("RwEngineOpen failed.", NULL, NULL, NULL);
    }

    RwEngineSetVideoMode(38);

    if (!RwEngineStart()) {
        RwEngineClose();
        RwEngineTerm();
        DBG_FatalErr("RwEngineStart failed.", NULL, NULL, NULL);
    }
    RwResourcesSetArenaSize(4608 * 1024);
    Cdrom_RwChgFileInterface(RwOsGetFileInterface());

    if (!RwImageRegisterImageFormat("png", RwImageReadPNG, NULL) ||
        !RwImageRegisterImageFormat("bmp", RwImageReadBMP, NULL)) {
        DBG_FatalErr("RwImageRegisterImageFormat failed.", NULL, NULL, NULL);
    }

    Mem_SetType(-7);
    Rwutl_TexDictionaryCreate();
    Mem_SetType(mt);
}

/*
================
main_VinFunc

Called at the start of every vertical blank
================
*/
int main_VinFunc(int arg)
{
    TSK_Exec(-2, 1);
    main_v_cnt++;
    return 0;
}

/*
================
main_VoutFunc

Interrupt handler for the end of the vertical blank. Nobody installs it in this release
================
*/
int main_VoutFunc(int ca)
{
    IPT_VBlankExec();
    TSK_Exec(-3, 1);
    ExitHandler();
    return 0;
}

/*
================
MAIN_WaitVSync

Waits until cnt vertical blanks have passed
================
*/
void MAIN_WaitVSync(int cnt)
{
    unsigned int s;

    s = main_v_cnt;
    while (s + cnt > main_v_cnt) {
    }
}

/*
================
main_InitDriver

Restarts the IOP with the image on the disc, loads the drivers for pads and memory cards, and resets the graphics
================
*/
static void main_InitDriver(void)
{
    void *p;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    void *p2;    // unused as well
    char tmp[128];    // unused as well
    int club;    // unused as well
    int attr;    // unused as well
    int prevDist_rest;    // unused as well
    float pre_dist;    // unused as well
    float ball;    // unused as well

    sceSifInitRpc(0);

    sceCdInit(0);
    sceCdMmode(1);    // 1: the disc is a CD

    while (!sceSifRebootIop("cdrom0:\\IOP\\IOPRP255.IMG;1")) {
    }
    while (!sceSifSyncIop()) {
    }
    sceSifInitRpc(0);

    sceCdInit(0);
    sceCdMmode(1);
    sceFsReset();

    sceCdDiskReady(0);

    if (Cdrom_LoadIrx("sio2man.irx") < 0) {
        exit(0);
    }

    if (Cdrom_LoadIrx("mtapman.irx") < 0) {
        exit(0);
    }

    if (Cdrom_LoadIrx("mcman.irx") < 0) {
        exit(0);
    }
    if (Cdrom_LoadIrx("mcserv.irx") < 0) {
        exit(0);
    }
    if (Cdrom_LoadIrx("padman.irx") < 0) {
        exit(0);
    }

    sceDevVif0Reset();
    sceDevVu0Reset();
    sceGsResetPath();
    sceDmaReset(1);

    *T1_MODE = 0x83;    // count horizontal blanks

    sceGsResetGraph(0, 1, 2, 1);                     // interlaced NTSC
    sceGsSetDefDBuff(&db, 0, 640, 224, 3, 49, 1);    // 32-bit colour, 24-bit depth

    db.clear0.rgbaq.R = 0;
    db.clear0.rgbaq.G = 0;
    db.clear0.rgbaq.B = 32;
    db.clear1.rgbaq.R = 0;
    db.clear1.rgbaq.G = 0;
    db.clear1.rgbaq.B = 32;
}

/*
================
MAIN_GetFPS
================
*/
int MAIN_GetFPS(void)
{
    return main_fps;
}

/*
================
MAIN_SetFPS

60, or less to have the main loop wait for a second vertical blank. Returns the old value
================
*/
int MAIN_SetFPS(int fps)
{
    int prev;

    prev = main_fps;
    main_fps = fps;

    return prev;
}

/*
================
main_DrwNowLoading

Nobody calls it in this release
================
*/
static void main_DrwNowLoading(void)
{
    Cam cam;
    RwTexture *tex;
    SprInfo *spr;

    CAM_Init(&cam, 0);
    CAM_SetCurrent(&cam);
    CAM_Clear();
    CAM_Begin();
    tex = UTL_PreLoadTim2Tex("cdrom0:/", "nowload", 0, 0.0f, 0);
    spr = Spr_SetSprite(tex->raster, "nowload");
    Spr_NormSpr(spr, 400.0f, 350.0f, 1.0f, 255);
    CAM_End();
    CAM_ShowRaster();
    UTL_ReleasePreLoadTex();
    Spr_Delete(spr);
    CAM_Term(&cam);
}

/*
================
MAIN_SetVagSw

Whether the main loop calls Sound_Exec
================
*/
void MAIN_SetVagSw(int sw)
{
    main_vag_enable = sw;
}

/*
================
MAIN_CheckIOPFreeMem

Finds the largest block of IOP memory that can be had, no larger than the last time. Nobody calls it in this release
================
*/
void MAIN_CheckIOPFreeMem(void)
{
    int size;
    void *p;

    if (main_min_iop_free_mem <= 0) {
        size = 8 * 1024 * 1024;
    } else {
        size = main_min_iop_free_mem;
    }

    do {
        p = sceSifAllocIopHeap(size);
        if (p) {
            sceSifFreeIopHeap(p);
            break;
        } else {
            size -= 1024;
        }
    } while (size > 0);

    main_min_iop_free_mem = size;
}

/*
================
MAIN_GetMinIOPFreeMem

Always 0 in this release: not what MAIN_CheckIOPFreeMem found. 2001 has `return main_min_iop_free_mem;` behind the return
================
*/
int MAIN_GetMinIOPFreeMem(void)
{
    return 0;
}
