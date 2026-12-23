// game_mn2.c -- menus: the main menu, the options, the mini games, the training
//
// The screens are made alike. Each has a table of its pictures and some of these functions, with a short name for the screen:
//
// game_Read..MrgFile     loads the screen's merge file: its pictures and its layouts (src/layout/layout.c). First it gives the
//                        sound driver some time to finish reading from the disc
// game_Set..Sprite       makes sprites of the pictures, shows the first layout, and frees the file
// game_Disp..Sprite      called for each frame: gives the layout's parts the pictures that fit the choice made so far
// game_Delete..Sprite    frees the sprites and the layout
//
// Gmode is the main menu, Ws the start of the world tour, Op the options, Mi the mini games, Tr the training, Te the team mode's
// title. The end of a picture's name says how it looks: "a" plain, "b" chosen. The names that start with hm are help texts.
//
// Mi and Tr are left over from Hard Hitter 2: nobody calls the functions of Mi, and no menu leads to the training.

#include "common.h"

static Gmode_LocalWork glocalwork;
static Gmode_LocalWork *glw = &glocalwork;

RwInt32 Effect_stepCol = 0;
RwInt32 Effect_Init = 0;

GameMenuSpriteData gmode_sprdata[] = {
    { 4, "gmd_bg01", NULL, 1 },
    { 4, "gmd_sp01", NULL, 1 },
    { 4, "gmd_sp02", NULL, 1 },
    { 4, "gmd_sp03", NULL, 1 },
    { -1, "", NULL, 1 }
};

/*
================
game_ReadGmodeMrgFile
================
*/
void game_ReadGmodeMrgFile(void)
{
    int i;
    char filename[255];

    for (i = 0; i < 10000; i++) {
        if (!Sound_IsCdReading()) {
            break;
        }
    }

    memset(&glocalwork, 0, sizeof(glocalwork));
    strcpy(filename, GAME_menu_dir);
    strcat(filename, "gmd.mrg");
    Cdrom_ReadMrgFile(filename, 0x100000);
    game_SetMrgfileAddress(Cdrom_GetMrgFileTopAdr());
}

/*
================
game_ReqMoveGmodeSprite

Starts the change to another entry of the main menu: the help text of the old one fades out
================
*/
void game_ReqMoveGmodeSprite(Game *game, int old)
{
    glw->offx = 1.0f;
    glw->bselect = old;
}

/*
================
game_SetGmodeSprite
================
*/
void game_SetGmodeSprite(void)
{
    int gid;

    game_SetupSprite(gmode_sprdata);
    Layout_Init();
    gid = Layout_SetData(Cdrom_GetMrgFileAdr("gmd_lay.lbn"), "layout0");
    Layout_SetDisp(gid);

    game_ChangeGmodeColorInit();
    Cdrom_ReleaseMrgFile();
}

/*
================
game_DispGmodeSprite

The main menu. select is the entry, sub_select the one of the world tour's own menu, which is open while game_mode is 1. A single
match (2) has one too: singles or doubles. The main entries are half transparent while one of the two is open
================
*/
void game_DispGmodeSprite(Game *game, int select, int sub_select)
{
    static char *mname[5][3] = {
        { "mn01a", "mn01b", "hm01_1" },
        { "mn02a", "mn02b", "hm02_1" },
        { "mn03a", "mn03b", "hm03_1" },
        { "mn05a", "mn05b", "hm05_1" }
    };
    static char *mname2[2][3] = {
        { "mn_wt01a", "mn_wt01b", "hm01_1" },
        { "mn_wt02a", "mn_wt02b", "hm01_1" }
    };
    static char *mname3[2][3] = {
        { "mn_ex01a", "mn_ex01b", "hm01_1" },
        { "mn_ex02a", "mn_ex02b", "hm01_1" }
    };
    LayObj *obj;
    LayObj *lay;
    float tmp;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int i;
    int disp;

    for (i = 0; i < 4; i++) {
        obj = Layout_GetLayObj("layout2", i);
        Layout_ChangeLayout_Parts(obj, mname[i][0]);
        obj->disp = 1;
    }

    if (game->game_mode == 1) {
        disp = 1;
    } else {
        disp = 0;
    }
    for (i = 0; i < 2; i++) {
        obj = Layout_GetLayObj("layout4", i);
        Layout_ChangeLayout_Parts(obj, mname2[i][0]);
        if (disp) {
            obj->disp = 1;
        } else {
            obj->disp = 0;
        }
    }
    if (disp) {
        obj = Layout_GetLayObj("layout4", sub_select);
        Layout_ChangeLayout_Parts(obj, mname2[sub_select][1]);

        for (i = 0; i < 4; i++) {
            obj = Layout_GetLayObj("layout2", i);
            obj->col.alpha *= 0.9f;
        }
    } else {
        for (i = 0; i < 4; i++) {
            float tmp;

            obj = Layout_GetLayObj("layout2", i);
            tmp = 255 - obj->col.alpha;
            tmp *= 0.9f;
            obj->col.alpha = 255.0f - tmp;
        }
    }
    if (game->game_mode == 2) {
        disp = 1;
    } else {
        disp = 0;
    }
    for (i = 0; i < 2; i++) {
        obj = Layout_GetLayObj("layout5", i);
        Layout_ChangeLayout_Parts(obj, mname3[i][0]);
        if (disp) {
            obj->disp = 1;
        } else {
            obj->disp = 0;
        }
    }
    if (disp) {
        obj = Layout_GetLayObj("layout5", 1 - game->is_singles);
        Layout_ChangeLayout_Parts(obj, mname3[1 - game->is_singles][1]);

        for (i = 0; i < 4; i++) {
            obj = Layout_GetLayObj("layout2", i);
            obj->col.alpha *= 0.9f;
        }
    } else {
        for (i = 0; i < 4; i++) {
            float tmp;

            obj = Layout_GetLayObj("layout2", i);
            tmp = 255 - obj->col.alpha;
            tmp *= 0.9f;
            obj->col.alpha = 255.0f - tmp;
        }
    }

    lay = Layout_GetLayObj("layout2", select);
    Layout_ChangeLayout_Parts(lay, mname[select][1]);
    lay->col.alpha = 255;

    lay = Layout_GetLayObj("layout3", 2);
    Layout_ChangeLayout_Parts(lay, mname[select][2]);
    lay->col.alpha = (1.0f - glw->offx) * 255.0f;
    lay = Layout_GetLayObj("layout3", 3);
    Layout_ChangeLayout_Parts(lay, mname[glw->bselect][2]);
    lay->col.alpha = glw->offx * 255.0f;

    glw->offx *= 0.9;
    {
        RwRGBA colTbl[16] = {
            { 255, 255, 0, 255 },
            { 255, 255, 255, 255 },
            { 200, 0, 0, 255 },
            { 255, 160, 0, 255 },
            { 0, 255, 255, 255 },
            { 255, 255, 255, 255 },
            { 255, 255, 0, 255 },
            { 255, 160, 0, 255 }
        };
        RwInt32 colNum[] = {
            0x00010203, 0x01020300, 0x02030001, 0x03000102,
            0x04050607, 0x05060704, 0x06070405, 0x07040506,
            -1
        };
        LayObj *lay;

        lay = Layout_GetLayObj_PN(Layout_GetLayObj_NN("layout0", "layout1", 0), "gmd_bg01", 0);

        game_ChangeGmodeColorMain(lay, colTbl, 16, colNum, 0x02020202);
    }
}

/*
================
game_DeleteGmodeSprite
================
*/
void game_DeleteGmodeSprite(void)
{
    game_EraseSprite(gmode_sprdata);
    Layout_TermData();
}

/*
================
game_ChangeGmodeColorInit

Starts the colours of game_ChangeGmodeColorMain again
================
*/
void game_ChangeGmodeColorInit(void)
{
    RwInt32 i;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    Effect_stepCol = 0;
    Effect_Init = 1;
}

/*
================
game_ChangeGmodeColorMain

Lets the colours of a picture's four corners run through a list. Each number of colNum has the corners' four indexes in
colTbl, a byte each; -1 ends the list. The colours move by spdColorChange, a byte each for red, green, blue and alpha.
Returns FALSE when the list starts again. All menus use the same place in the list
================
*/
BOOL game_ChangeGmodeColorMain(LayObj *lay, RwRGBA *colTbl, RwInt32 cntColTbl, RwInt32 *colNum, RwInt32 spdColorChange)
{
    RwInt32 i;
    RwInt32 endCnt = 0;
    RwInt32 num[4];
    RwInt32 spd[4];

    if (!lay || !colTbl || !colNum) {
        printf("game_ChangeGmodeColorMain Error %3d %s \n", 289, "game/game_mn2.c");    // surely __LINE__ and __FILE__
        return FALSE;
    }

    num[0] = (colNum[Effect_stepCol] >> 24) & 0xFF;
    num[1] = (colNum[Effect_stepCol] >> 16) & 0xFF;
    num[2] = (colNum[Effect_stepCol] >> 8) & 0xFF;
    num[3] = colNum[Effect_stepCol] & 0xFF;

    spd[0] = (spdColorChange >> 24) & 0xFF;
    spd[1] = (spdColorChange >> 16) & 0xFF;
    spd[2] = (spdColorChange >> 8) & 0xFF;
    spd[3] = spdColorChange & 0xFF;

    switch (Effect_Init) {
    case 1:
        for (i = 0; i < 4; i++) {
            if (num[i] >= cntColTbl) {
                continue;
            }
            lay->vc[i] = colTbl[num[i]];
        }

        Effect_Init = 0;
        lay->vc4f = 1;
        return TRUE;
    }

    for (i = 0; i < 4; i++) {
        if (num[i] >= cntColTbl) {
            continue;
        }
        endCnt += GetUpColor(&lay->vc[i].red, colTbl[num[i]].red, spd[0]);
        endCnt += GetUpColor(&lay->vc[i].green, colTbl[num[i]].green, spd[1]);
        endCnt += GetUpColor(&lay->vc[i].blue, colTbl[num[i]].blue, spd[2]);
        endCnt += GetUpColor(&lay->vc[i].alpha, colTbl[num[i]].alpha, spd[3]);
    }

    if (endCnt >= 16) {
        Effect_stepCol++;

        if (colNum[Effect_stepCol] == -1) {
            Effect_stepCol = 0;
            return FALSE;
        }
    }

    lay->vc4f = 1;

    return TRUE;
}

/*
================
GetUpColor

Moves *colMain by add towards colTarget. Returns 1 when it is there
================
*/
RwInt32 GetUpColor(RwUInt8 *colMain, RwInt32 colTarget, RwInt32 add)
{
    RwInt32 col;
    RwInt32 sub;

    col = *colMain;
    sub = col - colTarget;

    if (sub > 0) {
        add = -abs(add);
        if (colTarget <= col + add) {
            col += add;
        } else {
            *colMain = colTarget;
            return 1;
        }
    } else if (sub < 0) {
        add = abs(add);
        if (col + add <= colTarget) {
            col += add;
        } else {
            *colMain = colTarget;
            return 1;
        }
    } else {
        return 1;
    }
    *colMain = col;

    return 0;
}

static Ws_LocalWork wslocalwork;
static Ws_LocalWork *wslw = &wslocalwork;

GameMenuSpriteData ws_sprdata[] = {
    { 3, "ws_bg01", NULL, 1 },
    { 3, "ws_sp01", NULL, 1 },
    { -1, "", NULL, 1 }
};

/*
================
game_MnuWstart

The start of the world tour, with a new player or the one on the memory card. Nothing goes to its phase any more: the main menu
asks the same

stat 0  loads the pictures
     1  the entries and the help text grow
     2  the choice
     3  sets up loading from the memory card
     4  loads
     5  sends a player who isn't growing any more to the growth screen (38) first
     6  leaves for phase_after_exit
================
*/
void game_MnuWstart(Game *game)
{
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int old;
    int num;    // unused as well
    int ret;
    float scale;
    RwRGBA colTbl[16] = {
        { 255, 255, 0, 255 },
        { 255, 255, 255, 255 },
        { 200, 0, 0, 255 },
        { 255, 160, 0, 255 },
        { 0, 255, 255, 255 },
        { 255, 255, 255, 255 },
        { 255, 255, 0, 255 },
        { 255, 160, 0, 255 }
    };
    RwInt32 colNum[] = {
        0x00010203, 0x01020300, 0x02030001, 0x03000102,
        0x04050607, 0x05060704, 0x06070405, 0x07040506,
        -1
    };
    LayObj *lay;

    Mem_SetType2(40);

    switch (game->stat) {
    case 0:
        memset(&wslocalwork, 0, sizeof(wslocalwork));

        game_ChangeGmodeColorInit();

        game_ReadWsMrgFile();
        game_SetWsSprite(game);

        game_McInitDisp(game);

        game->enter_timer = 0;
        game->disp = 1;
        game->stat++;
        // fall through
    case 1:
        scale = game->enter_timer * 0.05f;
        Layout_SetScaleLayout_Parts(Layout_GetLayObj_NN("ws_lay0", "ws_lay2", 0), 1.0f, scale);
        Layout_SetScaleLayout_Parts(Layout_GetLayObj_NN("ws_lay0", "ws_lay3", 0), 1.0f, scale);
        if (game->enter_timer++ > 20) {
            game->stat++;
        }
        break;
    case 2:
        old = wslw->sel;

        if (IPT_menu_pad->btn_e & 0x11000) {
            wslw->sel = 0;
        } else if (IPT_menu_pad->btn_e & 0x24000) {
            wslw->sel = 1;
        } else if (IPT_menu_pad->btn_e & 0x840) {
            game_SndPlaySystem(game, 0);
            switch (wslw->sel) {
            case 0:
                game->phase_after_exit = 12;
                game->stat = 6;
                break;
            case 1:
                game->phase_after_exit = 15;
                game->stat = 3;
                break;
            }
        } else if (IPT_menu_pad->btn_e & 0x10) {
            game_SndPlaySystem(game, 2);
            game->phase_after_exit = 6;
            game->stat = 6;
        }
        if (old != wslw->sel) {
            game_SndPlaySystem(game, 1);
        }
        break;
    case 3:
        Memcard_SetMode(MC_MODE_LOAD);
        MemCardSetAddress(&save_buf);
        MemCardSetLength(sizeof(save_buf));
        game->mc.focus = FOCUS_INIT;
        game->mc.rno[0] = 0;

        game->stat++;
        break;
    case 4:
        ret = game_MemCardMain(game, 1);

        FlushCache(0);
        if (ret < 0) {
            game->plyr[0].chara_no |= 0x40;
            game->phase_after_exit = -1;
            game_McUndisp();
            game->stat = 2;
        } else if (ret > 0) {
            game->plyr_save_buf[0] = save_buf.plyr;
            game->plyr[0].save = save_buf.plyr;
            game->wt = save_buf.wt;
            game->plyr[0].chara_no = 16;
            game->save_seq_no_rec[0] = game->save_seq_no++;

            game_ContinueWorldTour(game);
            game->stat++;
        }
        break;
    case 5:
        if (!game->plyr[0].save.growing) {
            game->phase_after_exit = 38;
        }
        game->stat++;
        // fall through
    case 6:
        game_McTermDisp(game);

        game_DeleteWsSprite();
        game->disp = 0;
        game->next_phase = game->phase_after_exit;
    }
    if (game->disp) {
        lay = Layout_GetLayObj_PN(Layout_GetLayObj_NN("ws_lay0", "ws_lay1", 0), "ws_bg01", 0);

        game_ChangeGmodeColorMain(lay, colTbl, 16, colNum, 0x02020202);
        game_DispWsSprite(game);
    }

    Mem_ReturnType2();
}

/*
================
game_ReadWsMrgFile
================
*/
void game_ReadWsMrgFile(void)
{
    int i;
    char filename[255];

    for (i = 0; i < 10000; i++) {
        if (!Sound_IsCdReading()) {
            break;
        }
    }
    strcpy(filename, GAME_menu_dir);
    strcat(filename, "wstart.mrg");
    Cdrom_ReadMrgFile(filename, 0x100000);

    game_SetMrgfileAddress(Cdrom_GetMrgFileTopAdr());
}

/*
================
game_SetWsSprite
================
*/
void game_SetWsSprite(Game *game)
{
    int gid;

    game_SetupSprite(ws_sprdata);

    Layout_Init();
    gid = Layout_SetData(Cdrom_GetMrgFileAdr("ws_lay.lbn"), "ws_lay0");
    Layout_SetDisp(gid);
    Cdrom_ReleaseMrgFile();
}

/*
================
game_DispWsSprite
================
*/
void game_DispWsSprite(Game *game)
{
    switch (wslw->sel) {
    case 0:
        Layout_ChangeLayout_Parts(Layout_GetLayObj("ws_lay2", 0), "mn01b");
        Layout_ChangeLayout_Parts(Layout_GetLayObj("ws_lay2", 1), "mn02a");
        Layout_ChangeLayout_Parts(Layout_GetLayObj("ws_lay3", 2), "hm01_1");
        break;
    case 1:
        Layout_ChangeLayout_Parts(Layout_GetLayObj("ws_lay2", 0), "mn01a");
        Layout_ChangeLayout_Parts(Layout_GetLayObj("ws_lay2", 1), "mn02b");
        Layout_ChangeLayout_Parts(Layout_GetLayObj("ws_lay3", 2), "hm02_1");
        break;
    }
}

/*
================
game_DeleteWsSprite
================
*/
void game_DeleteWsSprite(void)
{
    game_EraseSprite(ws_sprdata);
    Layout_TermData();
}

GameMenuSpriteData op_sprdata[] = {
    { 1, "op_bg01", NULL, 1 },
    { 1, "op_bg02", NULL, 1 },
    { 4, "op_sp01", NULL, 1 },
    { 4, "op_sp02", NULL, 1 },
    { -1, "", NULL, 1 }
};

/*
================
game_ReadOpMrgFile
================
*/
void game_ReadOpMrgFile(void)
{
    int i;
    char filename[255];

    for (i = 0; i < 10000; i++) {
        if (!Sound_IsCdReading()) {
            break;
        }
    }
    strcpy(filename, GAME_menu_dir);
    strcat(filename, "option.mrg");
    Cdrom_ReadMrgFile(filename, 0x100000);

    game_SetMrgfileAddress(Cdrom_GetMrgFileTopAdr());

    game_ChangeGmodeColorInit();
}

/*
================
game_SetOpSprite
================
*/
void game_SetOpSprite(Game *game)
{
    int gid;

    game_SetupSprite(op_sprdata);
    Layout_Init();
    gid = Layout_SetData(Cdrom_GetMrgFileAdr("op_lay.lbn"), "op_lay0");
    Layout_SetDisp(gid);

    Cdrom_ReleaseMrgFile();
}

/*
================
game_DispOpSprite

The options: a line each for the volume of the music, stereo, advice, change of ends, power gauge and scope, with two arrows
and the setting, and a seventh for loading them. game_MnuOption (game_mnu.c) has the choice itself
================
*/
void game_DispOpSprite(Game *game)
{
    LayObj *parent;
    LayObj *parent2;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    LayObj *obj;
    LayObj *lay;
    int i;
    int sel;
    char str[128];
    static int help[7] = { 1, 2, 3, 4, 5, 7, 6 };
    int menu[6];
    RwRGBA colTbl[16] = {
        { 255, 255, 0, 255 },
        { 255, 255, 255, 255 },
        { 200, 0, 0, 255 },
        { 255, 160, 0, 255 },
        { 0, 255, 255, 255 },
        { 255, 255, 255, 255 },
        { 255, 255, 0, 255 },
        { 255, 160, 0, 255 }
    };
    RwInt32 colNum[] = {
        0x00010203, 0x01020300, 0x02030001, 0x03000102,
        0x04050607, 0x05060704, 0x06070405, 0x07040506,
        -1
    };

    sel = game->menu_csr;

    for (i = 0; i < 7; i++) {
        parent = Layout_GetLayObj("op_lay0", i + 1);
        Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, 0), "op_bga");
        sprintf(str, "op_mn%02da", help[i]);
        Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, 1), str);
        if (i < 6) {
            obj = Layout_GetLayObj_P(parent, 2);
            obj->col.red = obj->col.blue = obj->col.green = 64;
            obj = Layout_GetLayObj_P(parent, 3);
            obj->col.red = obj->col.blue = obj->col.green = 64;
            Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, 4), "op_selb");
        }
    }

    parent = Layout_GetLayObj("op_lay0", sel + 1);
    Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, 0), "op_bgb");
    sprintf(str, "op_mn%02db", help[sel]);
    Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, 1), str);
    if (sel < 6) {
        obj = Layout_GetLayObj_P(parent, 2);
        obj->col.red = obj->col.blue = obj->col.green = 255;
        obj = Layout_GetLayObj_P(parent, 3);
        obj->col.red = obj->col.blue = obj->col.green = 255;
        Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, 4), "op_sela");
    }

    for (i = 0; i < 6; i++) {
        menu[i] = 'a';
    }
    menu[sel] = 'b';
    parent = Layout_GetLayObj_NN("op_lay0", "op_lay2", 0);
    sprintf(str, "op_n%d%c", game->menu_csr_ary[0], menu[0]);
    Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, 5), str);

    parent = Layout_GetLayObj_NN("op_lay0", "op_lay3", 0);
    sprintf(str, "op_k%02d%c", game->menu_csr_ary[1] + 1, menu[1]);
    Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, 5), str);
    parent = Layout_GetLayObj_NN("op_lay0", "op_lay4", 0);
    sprintf(str, "op_k%02d%c", game->menu_csr_ary[2] + 3, menu[2]);
    Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, 5), str);
    parent = Layout_GetLayObj_NN("op_lay0", "op_lay5", 0);
    sprintf(str, "op_k%02d%c", game->menu_csr_ary[3] + 3, menu[3]);
    Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, 5), str);
    parent = Layout_GetLayObj_NN("op_lay0", "op_lay6", 0);
    sprintf(str, "op_k%02d%c", game->menu_csr_ary[4] + 3, menu[4]);
    Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, 5), str);
    parent = Layout_GetLayObj_NN("op_lay0", "op_lay7", 0);
    sprintf(str, "op_k%02d%c", game->menu_csr_ary[5] + 3, menu[5]);
    Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, 5), str);

    parent = Layout_GetLayObj_NN("op_lay0", "op_lay9", 0);
    sprintf(str, "hm%02d_1", help[sel]);
    Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, 2), str);

    lay = Layout_GetLayObj_PN(Layout_GetLayObj_NN("op_lay0", "op_lay1", 0), "op_bg01", 0);

    game_ChangeGmodeColorMain(lay, colTbl, 16, colNum, 0x02020202);
}

/*
================
game_DeleteOpSprite
================
*/
void game_DeleteOpSprite(void)
{
    game_EraseSprite(op_sprdata);
    Layout_TermData();
}

GameMenuSpriteData mi_sprdata[] = {
    { 1, "mi_bg01", NULL, 1 },
    { 4, "mi_sp01", NULL, 1 },
    { 4, "mi_sp02", NULL, 1 },
    { 4, "mi_sp03", NULL, 1 },
    { -1, "", NULL, 1 }
};

/*
================
game_ReadMiMrgFile

Not called in this release
================
*/
void game_ReadMiMrgFile(void)
{
    int i;
    char filename[255];

    for (i = 0; i < 10000; i++) {
        if (!Sound_IsCdReading()) {
            break;
        }
    }
    strcpy(filename, GAME_menu_dir);
    strcat(filename, "minigame.mrg");
    Cdrom_ReadMrgFile(filename, 0x100000);

    game_SetMrgfileAddress(Cdrom_GetMrgFileTopAdr());

    game_ChangeGmodeColorInit();
}

/*
================
game_SetMiSprite

Not called in this release
================
*/
void game_SetMiSprite(Game *game)
{
    int gid;

    game_SetupSprite(mi_sprdata);
    Layout_Init();
    gid = Layout_SetData(Cdrom_GetMrgFileAdr("mi_lay.lbn"), "mi_lay0");
    Layout_SetDisp(gid);

    Cdrom_ReleaseMrgFile();
}

/*
================
game_DispMiSprite

Not called in this release
================
*/
void game_DispMiSprite(Game *game)
{
    LayObj *lay;
    int i;
    char str[128];
    RwRGBA colTbl[16] = {
        { 255, 255, 0, 255 },
        { 255, 255, 255, 255 },
        { 200, 0, 0, 255 },
        { 255, 160, 0, 255 },
        { 0, 255, 255, 255 },
        { 255, 255, 255, 255 },
        { 255, 255, 0, 255 },
        { 255, 160, 0, 255 }
    };
    RwInt32 colNum[] = {
        0x00010203, 0x01020300, 0x02030001, 0x03000102,
        0x04050607, 0x05060704, 0x06070405, 0x07040506,
        -1
    };

    for (i = 0; i < 3; i++) {
        lay = Layout_GetLayObj("mi_lay3", i);
        sprintf(str, "mn%02da", i + 1);
        Layout_ChangeLayout_Parts(lay, str);
    }

    lay = Layout_GetLayObj("mi_lay3", game->mini_slct);
    sprintf(str, "mn%02db", game->mini_slct + 1);
    Layout_ChangeLayout_Parts(lay, str);

    lay = Layout_GetLayObj("mi_lay2", 1);
    sprintf(str, "image%02d", game->mini_slct + 1);
    Layout_ChangeLayout_Parts(lay, str);

    lay = Layout_GetLayObj("mi_lay4", 2);
    sprintf(str, "hm%02d_1", game->mini_slct + 1);
    Layout_ChangeLayout_Parts(lay, str);

    lay = Layout_GetLayObj_PN(Layout_GetLayObj_NN("mi_lay0", "mi_lay1", 0), "mi_bg01", 0);

    game_ChangeGmodeColorMain(lay, colTbl, 16, colNum, 0x02020202);
}

/*
================
game_DeleteMiSprite

Not called in this release
================
*/
void game_DeleteMiSprite(void)
{
    game_EraseSprite(mi_sprdata);
    Layout_TermData();
}

static Tr_LocalWork trlocalwork;
static Tr_LocalWork *trlw = &trlocalwork;

GameMenuSpriteData tr_sprdata[] = {
    { 1, "tr_bg01", NULL, 1 },
    { 1, "tr_bg02", NULL, 1 },
    { 4, "tr_sp01", NULL, 1 },
    { 4, "tr_sp02", NULL, 1 },
    { 4, "num1", NULL, 1 },
    { -1, "", NULL, 1 }
};

static int clear_training_level = 11;

/*
================
game_MnuTraining

The choice of the training's exercise. Returns 1 when the player goes on with it (phase 31) or gives up (41)
================
*/
int game_MnuTraining(Game *game)
{
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int old;
    int num;    // unused as well

    old = game->trng_level;

    if (IPT_menu_pad->btn_r & 0x48000) {
        game->trng_level--;
        if (game->trng_level < 0) {
            game->trng_level = 0;
        }
    } else if (IPT_menu_pad->btn_r & 0x82000) {
        game->trng_level++;
        if (game->trng_level > clear_training_level) {
            game->trng_level = clear_training_level;
        }
    } else if (IPT_menu_pad->btn_e & 0x840) {
        game_SndPlaySystem(game, 0);

        game->game_mode = 0;
        game_InitTrainingModeWork(game);
        game->phase_after_exit = 31;
    } else if (IPT_menu_pad->btn_e & 0x10) {
        game_SndPlaySystem(game, 2);
        game->phase_after_exit = 41;

        game_EraseSprite(tr_sprdata);
    }

    if (old != game->trng_level) {
        game_SndPlaySystem(game, 1);
    }

    if (game->phase_after_exit >= 0) {
        Layout_SetUndisp(trlw->gid);
        return 1;
    }

    return 0;
}

/*
================
game_TrainingSelInit
================
*/
void game_TrainingSelInit(Game *game)
{
    memset(&trlocalwork, 0, sizeof(trlocalwork));
    game_ReadTrMrgFile();
    game_SetTrSprite(game);

    game_ChangeGmodeColorInit();
}

/*
================
game_ReadTrMrgFile
================
*/
void game_ReadTrMrgFile(void)
{
    int i;
    char filename[255];

    for (i = 0; i < 10000; i++) {
        if (!Sound_IsCdReading()) {
            break;
        }
    }
    strcpy(filename, GAME_menu_dir);
    strcat(filename, "training.mrg");
    Cdrom_ReadMrgFile(filename, 0x100000);

    game_SetMrgfileAddress(Cdrom_GetMrgFileTopAdr());
}

/*
================
game_SetTrSprite
================
*/
void game_SetTrSprite(Game *game)
{
    game_SetupSprite(tr_sprdata);

    trlw->gid = Layout_SetData(Cdrom_GetMrgFileAdr("tr_lay.lbn"), "tr_lay0");
    Layout_SetDisp(trlw->gid);

    Cdrom_ReleaseMrgFile();
}

/*
================
game_RedispTrSprite

Shows the layout again after game_MnuTraining has hidden it
================
*/
void game_RedispTrSprite(Game *game)
{
    Layout_SetDisp(trlw->gid);
}

/*
================
game_DispTrSprite

The number of the exercise, its texts, and an arrow on each side where there is another one
================
*/
void game_DispTrSprite(Game *game)
{
    int tmp;
    LayObj *lay;
    char str[128];
    RwRGBA colTbl[16] = {
        { 255, 255, 0, 255 },
        { 255, 255, 255, 255 },
        { 200, 0, 0, 255 },
        { 255, 160, 0, 255 },
        { 0, 255, 255, 255 },
        { 255, 255, 255, 255 },
        { 255, 255, 0, 255 },
        { 255, 160, 0, 255 }
    };
    RwInt32 colNum[] = {
        0x00010203, 0x01020300, 0x02030001, 0x03000102,
        0x04050607, 0x05060704, 0x06070405, 0x07040506,
        -1
    };

    tmp = game->trng_level + 1;

    lay = Layout_GetLayObj("tr_lay2", 1);
    sprintf(str, "num%02d", tmp / 10);
    Layout_ChangeLayout_Parts(lay, str);
    lay->disp = 1;

    lay = Layout_GetLayObj("tr_lay2", 2);
    sprintf(str, "num%02d", tmp % 10);
    Layout_ChangeLayout_Parts(lay, str);
    lay->disp = 1;

    if (tmp == 1) {
        Layout_GetLayObj("tr_lay2", 3)->disp = 0;
    } else {
        Layout_GetLayObj("tr_lay2", 3)->disp = 1;
    }
    if (tmp - 1 >= clear_training_level) {
        Layout_GetLayObj("tr_lay2", 4)->disp = 0;
    } else {
        Layout_GetLayObj("tr_lay2", 4)->disp = 1;
    }
    lay = Layout_GetLayObj("tr_lay2", 5);
    sprintf(str, "sp_sel%02d", tmp);
    Layout_ChangeLayout_Parts(lay, str);
    lay->disp = 1;

    lay = Layout_GetLayObj("tr_lay3", 2);
    sprintf(str, "hm%02d_1", tmp);
    Layout_ChangeLayout_Parts(lay, str);
    lay->disp = 1;

    lay = Layout_GetLayObj_PN(Layout_GetLayObj_NN("tr_lay0", "tr_lay1", 0), "tr_bg01", 0);

    game_ChangeGmodeColorMain(lay, colTbl, 16, colNum, 0x02020202);
}

/*
================
game_DeleteTrSprite
================
*/
void game_DeleteTrSprite(void)
{
    game_EraseSprite(tr_sprdata);
}

GameMenuSpriteData te_sprdata[] = {
    { 1, "te_bg01", NULL, 1 },
    { 1, "te_bg02", NULL, 1 },
    { 4, "te_sp01", NULL, 1 },
    { -1, "", NULL, 1 }
};

/*
================
game_ReadTeMrgFile
================
*/
void game_ReadTeMrgFile(void)
{
    int i;
    char filename[255];

    for (i = 0; i < 10000; i++) {
        if (!Sound_IsCdReading()) {
            break;
        }
    }
    strcpy(filename, GAME_menu_dir);
    strcat(filename, "team.mrg");
    Cdrom_ReadMrgFile(filename, 0x100000);

    game_SetMrgfileAddress(Cdrom_GetMrgFileTopAdr());
}

/*
================
game_SetTeSprite
================
*/
void game_SetTeSprite(Game *game)
{
    game_SetupSprite(te_sprdata);
    game->team_title_gid = Layout_SetData(Cdrom_GetMrgFileAdr("te_lay.lbn"), "te_lay0");
    Layout_SetDispGroup(game->team_title_gid);

    Cdrom_ReleaseMrgFile();
}

/*
================
game_DispTeSprite
================
*/
void game_DispTeSprite(Game *game)
{
}

/*
================
game_DeleteTeSprite
================
*/
void game_DeleteTeSprite(void)
{
    game_EraseSprite(te_sprdata);
    Layout_TermData();
}

