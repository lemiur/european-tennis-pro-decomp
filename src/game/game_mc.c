// game_mc.c -- the game's side of the memory card: the steps of saving and loading, and what they show
//
// game->mc.focus is the step, 0 to 51. The names (FOCUS_INIT and so on, in library.h) are the original's: game_MCprintSeq has them as
// text. Each step has its own picture, msg00 to msg51. The work with the card itself is in memcard/mcmain.c: MemCardSystemSeq does one piece of it and
// returns how it went (the numbers are at MemCardSystemTerm). What is saved is save_buf, a player with their world tour, or
// save_bufs, the options and the rankings of the mini games ("system data"): Memcard_GetMode tells which, and whether to
// save or to load.
//
// An older display of the files has left its traces: functions without content and places that nothing draws at.

#include "common.h"

static int aft_save_sw = 0;
static int opModeSw3 = 0;    // not used
static int last_data_num = 0;    // the file that was chosen last, and what its panel said
static DateStruct last_data = { 0 };
SAVE_BUF save_buf;
SAVE_BUFS save_bufs;

// one for each panel in the list of files
SprInfo *spr_parts[11];
SprInfo *spr_name[11][14];    // only cleared
int spr_name_dat[11][14];    // small letters
int spr_date_dat[11][12];    // year, month, day, hour and minute, two digits each
int spr_face_dat[11];
SprInfo spr[20];    // not used
MagVec spr_parts_p[11];
MagVec spr_name_p[11][14];    // not used
MagVec spr_face_p[11];    // not used
MagVec spr_p[11];    // not used
int opModeSw5;    // only set
int lw_entry;    // how many panels there are

// What SetPanelField has been told. The first one is the system data; it isn't shown when a player is saved or loaded
static DateStruct GlobalDate[11];

/*
================
game_MemCardInitHeader

Fills in icon.sys, which tells the console's browser the title, the icon and how to light it
================
*/
void game_MemCardInitHeader(sceMcIconSys *icon)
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

    strcpy((char *) icon->Head, "PS2D");
    icon->Reserv1 = 0;
    icon->OffsLF = 22;
    icon->Reserv2 = 0;
    icon->TransRate = 96;

    memcpy(icon->BgColor, bgcolor, sizeof(icon->BgColor));
    memcpy(icon->LightDir, lightdir, sizeof(icon->LightDir));
    memcpy(icon->LightColor, lightcol, sizeof(icon->LightColor));
    memcpy(icon->Ambient, ambient, sizeof(icon->Ambient));

    strcpy((char *) icon->TitleName, "ＥＵＲＯＰＥＡＮ　　　ＴＥＮＮＩＳ　ＰＲＯ");

    strcpy((char *) icon->FnameView, "icon1.ico");
    strcpy((char *) icon->FnameCopy, "icon1.ico");
    strcpy((char *) icon->FnameDel, "icon1.ico");

    memset(icon->Reserve3, 0, sizeof(icon->Reserve3));
}

/*
================
game_MemCardInitWork
================
*/
void game_MemCardInitWork(Game *game)
{
    memset(&game->mc, 0, sizeof(game->mc));
}

/*
================
game_MemCardSetMode
================
*/
int game_MemCardSetMode(Game *game, int mode)
{
    game->mc.mode = mode;
    return game->mc.mode;
}

/*
================
game_MemCardBootCheck

Runs the check of the card at the start of the game. Returns 0 until it is done
================
*/
int game_MemCardBootCheck(Game *game)
{
    game_MemCardSetMode(game, 0);
    return game_MemCardMain(game, 4);
}

/*
================
MemCardSystemSeq
================
*/
int MemCardSystemSeq(int seq)
{
    return MemCardSystemTerm(seq);
}

/*
================
game_CsrDelete

Does nothing, like game_KillDateFiles, game_CsrSlct, game_SelectPanel and game_WakuSelect
================
*/
void game_CsrDelete(void)
{
}

/*
================
game_MakeDataFiles

Gets the panels ready for game_McDispFile: which kind each one is, the name, the face and the date
================
*/
void game_MakeDataFiles(Game *game)
{
    int m;
    RwInt32 ii;
    RwInt32 jj;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    RwInt32 i;
    RwInt32 j;
    RwInt32 k;
    RwInt32 s;    // unused as well
    RwReal y0;
    RwReal y1;
    RwReal y2;
    DateStruct *gd;
    static char str[4] = "c_a";
    SuujiStruct *Sp;    // unused as well

    m = Memcard_GetMode();
    game->mc.entry = lw_entry;
    game_KillDateFiles(game);

    for (ii = 0; ii < game->mc.entry; ii++) {
        gd = &GlobalDate[ii];
        if (m == MC_MODE_SAVE || m == MC_MODE_LOAD) {
            gd++;
        }
        y0 = y1 = y2 = ii * 76;
        y0 += 100.0f;
        y1 += 110.0f;
        y2 += 140.0f;

        switch (gd->stat) {
        case 0:
            spr_parts[ii] = Spr_GetSprInfoByName("parts");
            spr_parts_p[ii].x = 70.0f;
            spr_parts_p[ii].y = y0;

            for (j = 0; j < 15; j++) {
                int tmp;    // unused as well

                if (gd->name[j] == '\0') {
                    break;
                }
                i = tolower(gd->name[j]);
                spr_name_dat[ii][j] = i;
            }
            for (; j < 15; j++) {    // BUG: the arrays have 14 places
                spr_name[ii][j] = NULL;
                spr_name_dat[ii][j] = '\0';
            }

            spr_face_dat[ii] = gd->face;
            k = 0;

            j = MIN(99, MAX(0, gd->YY - 2000));
            spr_date_dat[ii][k] = j / 10;
            k++;
            spr_date_dat[ii][k] = j % 10;
            k++;

            j = MIN(12, MAX(1, gd->MM));
            spr_date_dat[ii][k] = j / 10;
            k++;
            spr_date_dat[ii][k] = j % 10;
            k++;

            j = MIN(31, MAX(1, gd->DD));
            spr_date_dat[ii][k] = j / 10;
            k++;
            spr_date_dat[ii][k] = j % 10;
            k++;

            j = MIN(23, MAX(0, gd->HH));
            spr_date_dat[ii][k] = j / 10;
            k++;
            spr_date_dat[ii][k] = j % 10;
            k++;

            j = MIN(59, MAX(0, gd->FF));
            spr_date_dat[ii][k] = j / 10;
            k++;
            spr_date_dat[ii][k] = j % 10;
            k++;

            opModeSw5 = ii + 1;
            break;
        case 1:
            spr_parts[ii] = Spr_GetSprInfoByName("newdata");
            spr_parts_p[ii].x = 70.0f;
            spr_parts_p[ii].y = y0;
            break;
        case 2:
            spr_parts[ii] = Spr_GetSprInfoByName("broken");
            spr_parts_p[ii].x = 70.0f;
            spr_parts_p[ii].y = y0;
            break;
        }
    }
}

/*
================
game_KillDateFiles
================
*/
void game_KillDateFiles(Game *game)
{
}

/*
================
game_MessAllDelete
================
*/
void game_MessAllDelete(Game *game)
{
    game_CsrDelete();
    game_KillDateFiles(game);
}

/*
================
game_MemCardCheckInSlot

Goes to the step for a missing card if there is none
================
*/
void game_MemCardCheckInSlot(Game *game)
{
    int m;

    switch (MemCardSystemSeq(3)) {
    case 3:
        m = Memcard_GetMode();
        if (m == MC_MODE_SYSSAVE_BOOT || m == MC_MODE_SYSLOAD_BOOT) {
            game->mc.focus = FOCUS_ERR_NOCARD_BOOT;
        } else {
            game->mc.focus = FOCUS_ERR_NOCARD;
        }
        game_MessAllDelete(game);
        break;
    }
}

/*
================
game_CsrSe

Plays the sound for the button that was pressed, if it is in UseKey
================
*/
void game_CsrSe(Game *game, int UseKey)
{
    if (IPT_menu_pad->btn_e & UseKey & 0x840) {
        game_SndPlaySystem(game, 0);
    } else if (IPT_menu_pad->btn_e & UseKey & 0x10) {
        game_SndPlaySystem(game, 2);
    } else if (IPT_menu_pad->btn_e & UseKey & 0xCA000) {
        game_SndPlaySystem(game, 1);
    } else if (IPT_menu_pad->btn_e & UseKey & 0x35000) {
        game_SndPlaySystem(game, 1);
    }
}

/*
================
game_CsrSlct
================
*/
void game_CsrSlct(RwInt32 sel)
{
}

/*
================
game_SelectPanel
================
*/
void game_SelectPanel(Game *game)
{
}

/*
================
game_WakuSelect
================
*/
void game_WakuSelect(Game *game, RwInt32 no, RwInt32 se, RwInt32 nn)
{
}

/*
================
game_ProgramMsg
================
*/
RwInt32 game_ProgramMsg(Game *game, RwInt32 no)
{
    RwInt32 ret = 1;

    return ret;
}

// the last one ends the list
GameMenuSpriteData sltype_sprdata[] = {
    { 4, "sl_sp01", NULL, 1 },
    { 4, "moji0", NULL, 1 },
    { 4, "suji0", NULL, 1 },
    { -1, "", NULL, 1 }
};

/*
================
game_McInitDisp

Loads the pictures and the layout
================
*/
void game_McInitDisp(Game *game)
{
    RwTexture *tex;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    char *mrg;
    char str[255];
    int i;
    int j;
    int gid;

    if (game->mc_init) {
        return;
    }
    game->mc.spr = Mem_AllocWithType(14, 256);
    game->mc.tex = Mem_AllocWithType(14, 256);

    Cdrom_ReadMrgFile(game_GetDirFileName2("saveload.mrg"), 0x100000);

    mrg = Cdrom_GetMrgFileTopAdr();
    game->mc.spr_num = 52;
    if (game->mc.spr_num > 64) {
        DBG_FatalErr("mc spr num over(%d)\n", (void *) game->mc.spr_num, (void *) 64, NULL);
    }

    for (i = 0; i < game->mc.spr_num; i++) {
        sprintf(str, "msg%02d", i);
        game->mc.tex[i] = UTL_LoadTim2Tex("", str, 0, 0.0f, 1);

        for (j = 0;; j++) {
            if (str[j] == '\0') {
                break;
            }
            if (str[j] == '.') {
                str[j] = '\0';
                break;
            }

            str[j] = tolower(str[j]);
        }
        game->mc.spr[i] = Spr_SetSprite(game->mc.tex[i]->raster, str);
    }
    game_SetMrgfileAddress(Cdrom_GetMrgFileTopAdr());
    game_SetupSprite(sltype_sprdata);

    gid = Layout_SetData(Cdrom_GetMrgFileAdr("sl_lay.lbn"), "sl_lay0");
    Layout_SetDisp(gid);
    Layout_SetUndispLayout_Parts(Layout_GetLayObj("sl_lay0", -1));

    game->mc_init = 1;
    Cdrom_ReleaseMrgFile();
}

/*
================
game_McTermDisp

Releases what game_McInitDisp has loaded
================
*/
void game_McTermDisp(Game *game)
{
    int i;

    if (!game->mc_init) {
        return;
    }
    for (i = 0; i < game->mc.spr_num; i++) {
        RwTextureDestroy(game->mc.tex[i]);
        Spr_Delete(game->mc.spr[i]);
    }
    Mem_Free(game->mc.tex);
    Mem_Free(game->mc.spr);

    game_EraseSprite(sltype_sprdata);

    game->mc.tex = NULL;
    game->mc.spr = NULL;
    game->mc_init = 0;
}

/*
================
game_MCclearLastData

Forgets which file was chosen last
================
*/
void game_MCclearLastData(void)
{
    memset(&last_data, 0, sizeof(last_data));
}

/*
================
game_MCprintSeq

A new step begins: prints its name and puts the cursor where it starts. -1 means that there is nothing to choose
================
*/
void game_MCprintSeq(Game *game, int n)
{
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int stype;
    static unsigned char seqname[52][256] = {
        "FOCUS_INIT メモリーカード処理初期化",
        "FOCUS_SELECT_SLOT スロット選択：左右で選択 ○で決定",
        "FOCUS_SELECT_FILE ファイル選択：上下で選択 ○で決定",
        "FOCUS_CHECK_INCARD カードさしこみチェック中",
        "FOCUS_CHECK_SLOT スロットチェック中です",
        "FOCUS_CHECK_DIR ディレクトリ情報取得中",
        "FOCUS_CHECK_ICON アイコン定義データ取得中",
        "FOCUS_CHECK_FILE ファイルチェック中",
        "FOCUS_CHECK_FILE_EXIST ファイル存在チェック中",
        "FOCUS_CHECK_END_SAVE セーブ終了時のチェック中",
        "FOCUS_CHECK_CARDCHANGE スロット1&2 カード差しかえられたか？",
        "FOCUS_CONFIRM_EXIT_SAVE セーブ時の終了選択：左右で選択 ○で決定",
        "FOCUS_CONFIRM_EXIT_LOAD ロード時の終了選択：左右で選択 ○で決定",
        "FOCUS_CONFIRM_FORMAT 初期化選択：左右で選択 ○で決定",
        "FOCUS_CONFIRM_NEW_SYSFILE 新規システムデータ作成選択：左右で選択 ○で決定",
        "FOCUS_CONFIRM_NEWFILE 新規プレイヤーデータ作成選択：左右で選択 ○で決定",
        "FOCUS_CONFIRM_OVERWRITE_SYSFILE システムデータオーバライト選択：左右で選択 ○で決定",
        "FOCUS_CONFIRM_OVERWRITE プレイヤーデータオーバライト選択：左右で選択 ○で決定",
        "FOCUS_CONFIRM_LOAD ロード選択：左右で選択 ○で決定",
        "FOCUS_ERR_NOCARD カードが抜かれたor検出できなかった",
        "FOCUS_ERR_NOFORMAT フォーマットされていません",
        "FOCUS_ERR_NOSPACE_FILE キャラクターファイルの空き容量がありません",
        "FOCUS_ERR_NOSPACE 空き容量がありません",
        "FOCUS_ERR_NOFILE ファイルがありません",
        "FOCUS_ERR_BADCARD PS2形式ではないメモリーカードです",
        "FOCUS_ERR_FORMAT 初期化に失敗しました",
        "FOCUS_ERR_SYNC 同期に失敗しました",
        "FOCUS_ERR_MAKENEWDATA 新規データ作成に失敗しました",
        "FOCUS_ERR_SAVE セーブに失敗しました",
        "FOCUS_ERR_LOAD ロードに失敗しました",
        "FOCUS_ERR_CANNOT_SYSLOAD 破損データをロードしようとしました",
        "FOCUS_IN_FORMAT 初期化中です",
        "FOCUS_IN_SAVE セーブ中です",
        "FOCUS_IN_LOAD ロード中です",
        "FOCUS_IN_MAKENEWDATA 新規データ作成中です",
        "FOCUS_END_FORMAT 初期化終了しました",
        "FOCUS_END_MAKENEWDATA 新規データ作成が終了しました",
        "FOCUS_END_SAVE セーブが終了しました",
        "FOCUS_END_LOAD ロードが終了しました",
        "FOCUS_FINISH メモリーカード処理を終了します",
        "FOCUS_CHECK_NOCARD_BOOT カード抜き起動チェック",
        "FOCUS_ERR_NOCARD_BOOT カードがありません",
        "FOCUS_CONFIRM_NOCARD_BOOT カード無しで起動するか：左右で選択 ○で決定",
        "FOCUS_CHECK_NOSPACE_BOOT カード容量不足起動チェック",
        "FOCUS_ERR_NOSPACE_BOOT 空き容量がありません",
        "FOCUS_CONFIRM_NOSPACE_BOOT 容量なしで起動するか：左右で選択 ○で決定",
        "FOCUS_CHECKING_CARDCHANGE カード交換チェック中",
        "FOCUS_CONFIRM_NOCARD カード無しで続けるか：左右で選択 ○で決定",
        "FOCUS_CONFIRM_NOSPACE 容量なしで続ける：左右で選択 ○で決定",
        "FOCUS_ERR_NOSYSFILE システムファイルがありません",
        "FOCUS_ERR_CANNOT_LOAD 破損キャラクターデータをロードしようとしました",
        "FOCUS_CONFIRM_INVALID_CARD_BOOT 未初期化や容量不足など、無効なカードを差したまま起動するか"
    };

    printf("PROGRAM %02d %s\n", n, seqname[n]);

    switch (n) {
    case FOCUS_SELECT_FILE:
        // nothing under these tests in the release
        break;
    case FOCUS_SELECT_SLOT:
        break;
    }

    switch (n) {
    case FOCUS_SELECT_FILE:
        // stype: 0 the first file, 1 the last one, which is new, 2 the latest, 3 the one that was chosen before
        if (game->phase == 22) {
            if (game->mc.entry >= 10) {
                stype = 0;
            } else {
                stype = 1;
            }
        } else if (game->game_mode == 1 && game->phase == 39) {
            if (last_data.YY == 0) {
                if (game->mc.entry >= 10) {
                    stype = 0;
                } else {
                    stype = 1;
                }
            } else {
                stype = 3;
            }
        } else {
            if (last_data.YY == 0) {
                stype = 2;
            } else {
                stype = 3;
            }
        }

        switch (stype) {
        case 0:
            game->mc.sel = 0;
            break;
        case 1:
            game->mc.sel = game->mc.entry - 1;
            break;
        case 2:
            {
                int max;
                int max_j;
                int tmp;
                int j;
                DateStruct *date;
                DateStruct *gd;    // unused as well

                max = 0;
                max_j = 0;

                for (j = 0; j < game->mc.entry; j++) {
                    date = &GlobalDate[j + 1];
                    tmp = date->YY + date->MM * 100 + date->DD;    // BUG: the year counts like a day
                    tmp *= 10000;
                    tmp += date->HH * 60 + date->FF;
                    if (max < tmp) {
                        max = tmp;
                        max_j = j;
                    }
                }
                game->mc.sel = max_j;
                game->mc.file = max_j;
            }
            break;
        case 3:
            game->mc.sel = last_data_num;
            game->mc.file = last_data_num;
            break;
        }
        break;
    case FOCUS_SELECT_SLOT:
    case FOCUS_CONFIRM_EXIT_SAVE:
    case FOCUS_CONFIRM_EXIT_LOAD:
    case FOCUS_CONFIRM_NEW_SYSFILE:
    case FOCUS_CONFIRM_NEWFILE:
    case FOCUS_CONFIRM_OVERWRITE_SYSFILE:
    case FOCUS_CONFIRM_LOAD:
    case FOCUS_CONFIRM_NOCARD_BOOT:
    case FOCUS_CONFIRM_NOSPACE_BOOT:
    case FOCUS_CONFIRM_NOCARD:
    case FOCUS_CONFIRM_NOSPACE:
    case FOCUS_CONFIRM_INVALID_CARD_BOOT:
        game->mc.sel = 0;
        break;
    case FOCUS_CONFIRM_FORMAT:
    case FOCUS_CONFIRM_OVERWRITE:
        game->mc.sel = 1;
        break;
    default:
        game->mc.sel = -1;
    }
}

/*
================
SetPanelField

Fills in panel n. c is a SAVE_BUF and dir its file; type is 0 for a file, 1 for the panel of a new file, 2 for a broken one
================
*/
void SetPanelField(int n, void *c, sceMcTblGetDir *dir, int type)
{
    int m;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    RwInt32 ii;    // unused as well
    DateStruct *gd = &GlobalDate[n];
    PLYR_SAVE *save;
    sceCdCLOCK rtc;
    GameWorldTourInfo *wt;

    if (n > 10) {
        return;
    }
    GlobalDate[n].stat = type;

    if (type == 0) {
        // The card has the time in Japan, and this makes local time of it (from knowledge of the library). The library wants
        // two decimal digits in a byte
        rtc.stat = 0;
        rtc.second = INT2BCD(dir->_Modify.Sec);
        rtc.minute = INT2BCD(dir->_Modify.Min);
        rtc.hour = INT2BCD(dir->_Modify.Hour);
        rtc.pad = 0;
        rtc.day = INT2BCD(dir->_Modify.Day);
        rtc.month = INT2BCD(dir->_Modify.Month);
        rtc.year = INT2BCD(dir->_Modify.Year % 100);
        sceScfGetLocalTimefromRTC(&rtc);
        gd->YY = BCD2INT(rtc.year) + 2000;
        gd->MM = BCD2INT(rtc.month);
        gd->DD = BCD2INT(rtc.day);
        gd->HH = BCD2INT(rtc.hour);
        gd->FF = BCD2INT(rtc.minute);
        gd->SS = BCD2INT(rtc.second);

        save = c;
        wt = &((SAVE_BUF *) c)->wt;

        gd->face = save->face;
        gd->point = 0;
        strcpy(gd->name, save->name);

        gd->month = wt->month;
        gd->week = wt->week;
        gd->growing = wt->tour_end & 1;
    }
}

/*
================
game_MemCardMain

Runs the steps, one call per frame. mode is 0 to save, 1 to load, 4 for the check at the start.
Returns 0 until it is over, then 1, or -1 if the check finds a card that can be used, or if the player gives up loading
================
*/
int game_MemCardMain(Game *game, int mode)
{
    int ret;
    int reply;
    int m;
    static int timer;

    game->mc.entry = lw_entry;
    reply = 0;
    switch (game->mc.rno[0]) {
    case 0:
        game->mc.mode = mode;
        game->mc.focus = FOCUS_INIT;
        game->mc.focusold = -1;
        game->mc.sel = 0;
        game->mc.file = 0;
        game->mc.cont_save = 0;
        aft_save_sw = 0;
        game->mc.rno[0]++;
        // fall through
    case 1:
        if (game->mc.focus != game->mc.focusold) {
            if (game_ProgramMsg(game, game->mc.focus)) {
                game->mc.focusold = game->mc.focus;
                game_MCprintSeq(game, game->mc.focus);
            }
            break;
        }

        switch (game->mc.focus) {
        case FOCUS_INIT:
            if (mode == 4) {
                game->mc.retry = 0;
                game->mc.focus = FOCUS_CHECK_NOCARD_BOOT;
            } else {
                game->mc.focus = FOCUS_SELECT_SLOT;
            }
            game->mc.rno[1] = 0;
            break;
        case FOCUS_SELECT_SLOT:
            game->mc.slot = game->mc.sel;
            MemCardSetSlot(game->mc.slot);
            game->mc.focus = FOCUS_CHECK_SLOT;
            break;

            // The choice of the slot, switched off by the `break;`, as in 2001 (line 759). Of this, the release has only the text of
            // the print. guess: the rest is still that of 2001
            game_CsrSe(game, 0xCA850);
            game_CsrSlct(game->mc.sel);
            game->mc.slot = -1;
            if (IPT_menu_pad->btn_e & 0x840) {
                game_CsrDelete();
                game->mc.slot = game->mc.sel;
                MemCardSetSlot(game->mc.slot);
                game->mc.focus = FOCUS_CHECK_SLOT;
                break;
            }
            if (IPT_menu_pad->btn_e & 0x10) {
                game_CsrDelete();
                if (Memcard_GetMode() == MC_MODE_SAVE || Memcard_GetMode() == MC_MODE_SYSSAVE_BOOT || Memcard_GetMode() == MC_MODE_SYSSAVE) {
                    game->mc.focus = FOCUS_CONFIRM_EXIT_SAVE;
                } else {
                    game->mc.focus = FOCUS_CONFIRM_EXIT_LOAD;
                }
                break;
            }
            if (IPT_menu_pad->btn_e & 0xCA000) {
                if (IPT_menu_pad->btn_e & 0x48000) {
                    if (game->mc.sel > 0) {
                        game->mc.sel--;
                    }
                }
                if (IPT_menu_pad->btn_e & 0x82000) {
                    if (game->mc.sel <= 0) {
                        game->mc.sel++;
                    }
                }
                printf("スロット %d\n", game->mc.sel);
                break;
            }
            break;
        case FOCUS_CHECK_SLOT:
            ret = MemCardSystemSeq(4);
            m = Memcard_GetMode();
            switch (ret) {
            case 3:
                if (m == MC_MODE_SYSSAVE_BOOT || m == MC_MODE_SYSLOAD_BOOT) {
                    game->mc.focus = FOCUS_ERR_NOCARD_BOOT;
                } else {
                    game->mc.focus = FOCUS_ERR_NOCARD;
                }
                break;
            case 4:
                game->mc.focus = FOCUS_ERR_NOFORMAT;
                break;
            case 2:
                game->mc.focus = FOCUS_ERR_BADCARD;
                break;
            case 0:
                game->mc.focus = FOCUS_CHECK_DIR;
                break;
            default:
                game->mc.focus = FOCUS_ERR_SYNC;
                break;
            }
            break;
        case FOCUS_CHECK_DIR:
            ret = MemCardSystemSeq(5);
            m = Memcard_GetMode();
            switch (ret) {
            case 5:
                if (m == MC_MODE_SAVE) {
                    Memcard_SetMode(MC_MODE_SYSSAVE);
                    m = Memcard_GetMode();
                    game->mc.cont_save = 1;
                }
                if (m == MC_MODE_SYSSAVE_BOOT || m == MC_MODE_SYSSAVE) {
                    ret = MemCardSystemSeq(43);
                    if (ret == 0) {
                        game->mc.focus = FOCUS_CONFIRM_NEW_SYSFILE;
                    } else if (ret == 3) {
                        if (m == MC_MODE_SYSSAVE_BOOT) {
                            game->mc.focus = FOCUS_ERR_NOCARD_BOOT;
                        } else {
                            game->mc.focus = FOCUS_ERR_NOCARD;
                        }
                    } else {
                        game->mc.focus = FOCUS_ERR_NOSPACE;
                    }
                } else if (m == MC_MODE_LOAD) {
                    game->mc.focus = FOCUS_ERR_NOFILE;
                } else {
                    game->mc.focus = FOCUS_ERR_NOSYSFILE;
                }
                break;
            case 7:
                game->mc.focus = FOCUS_CHECK_ICON;
                break;
            case 3:
                if (m == MC_MODE_SYSSAVE_BOOT || m == MC_MODE_SYSLOAD_BOOT) {
                    game->mc.focus = FOCUS_ERR_NOCARD_BOOT;
                } else {
                    game->mc.focus = FOCUS_ERR_NOCARD;
                }
                break;
            default:
                game->mc.focus = FOCUS_ERR_SYNC;
                break;
            }
            break;
        case FOCUS_CHECK_ICON:
            ret = MemCardSystemSeq(6);
            m = Memcard_GetMode();
            switch (ret) {
            case 6:
                if (m == MC_MODE_SAVE) {
                    Memcard_SetMode(MC_MODE_SYSSAVE);
                    m = Memcard_GetMode();
                    game->mc.cont_save = 1;
                }
                if (m == MC_MODE_SYSSAVE_BOOT || m == MC_MODE_SYSSAVE) {
                    ret = MemCardSystemSeq(43);
                    if (ret == 0) {
                        game->mc.focus = FOCUS_CONFIRM_NEW_SYSFILE;
                    } else if (ret == 3) {
                        if (m == MC_MODE_SYSSAVE_BOOT) {
                            game->mc.focus = FOCUS_ERR_NOCARD_BOOT;
                        } else {
                            game->mc.focus = FOCUS_ERR_NOCARD;
                        }
                    } else {
                        game->mc.focus = FOCUS_ERR_NOSPACE;
                    }
                } else if (m == MC_MODE_LOAD) {
                    game->mc.focus = FOCUS_ERR_NOFILE;
                } else {
                    game->mc.focus = FOCUS_ERR_NOSYSFILE;
                }
                break;
            case 8:
                game->mc.focus = FOCUS_CHECK_FILE;
                break;
            case 3:
                if (m == MC_MODE_SYSSAVE_BOOT || m == MC_MODE_SYSLOAD_BOOT) {
                    game->mc.focus = FOCUS_ERR_NOCARD_BOOT;
                } else {
                    game->mc.focus = FOCUS_ERR_NOCARD;
                }
                break;
            default:
                game->mc.focus = FOCUS_ERR_SYNC;
                break;
            }
            break;
        case FOCUS_CHECK_FILE:
            ret = MemCardSystemSeq(7);
            m = Memcard_GetMode();
            switch (ret) {
            case 0:
                game->mc.focus = FOCUS_SELECT_FILE;
                MemCardPrintFileList();
                game_MakeDataFiles(game);
                if (aft_save_sw) {
                    game->mc.focus = FOCUS_END_SAVE;
                }
                break;
            case 11:
                if (m == MC_MODE_SAVE || m == MC_MODE_LOAD) {
                    game->mc.focus = FOCUS_ERR_NOSPACE_FILE;
                } else {
                    game->mc.focus = FOCUS_ERR_NOSPACE;
                }
                break;
            case 3:
                if (m == MC_MODE_SYSSAVE_BOOT || m == MC_MODE_SYSLOAD_BOOT) {
                    game->mc.focus = FOCUS_ERR_NOCARD_BOOT;
                } else {
                    game->mc.focus = FOCUS_ERR_NOCARD;
                }
                break;
            case 10:
                if (m == MC_MODE_LOAD) {
                    game->mc.focus = FOCUS_ERR_NOFILE;
                } else {
                    game->mc.focus = FOCUS_ERR_NOSYSFILE;
                }
                break;
            default:
                game->mc.focus = FOCUS_ERR_SYNC;
                break;
            }
            break;
        case FOCUS_CHECK_FILE_EXIST:
            ret = MemCardSystemSeq(8);
            m = Memcard_GetMode();
            switch (ret) {
            case 9:
                if (m == MC_MODE_SYSSAVE_BOOT) {
                    Memcard_SetMode(MC_MODE_SYSLOAD_BOOT);
                    game->mc.focus = FOCUS_SELECT_SLOT;
                } else if (m == MC_MODE_SYSSAVE) {
                    if (game->mc.cont_save) {
                        Memcard_SetMode(MC_MODE_SAVE);
                        memcpy(&save_buf.plyr, &game->plyr[0].save, sizeof(save_buf.plyr));
                        memcpy(&save_buf.wt, &game->wt, sizeof(save_buf.wt));
                        MemCardSetAddress(&save_buf);
                        MemCardSetLength(sizeof(save_buf));
                        game->mc.focus = FOCUS_CHECK_FILE;
                        game->mc.cont_save = 0;
                    } else {
                        game->mc.focus = FOCUS_CONFIRM_OVERWRITE_SYSFILE;
                    }
                } else if (m == MC_MODE_SAVE) {
                    game->mc.focus = FOCUS_CONFIRM_OVERWRITE;
                } else {
                    game->mc.focus = FOCUS_CONFIRM_LOAD;
                }
                break;
            case 10:
                if (m == MC_MODE_SAVE) {
                    game->mc.focus = FOCUS_CONFIRM_NEWFILE;
                } else if (m == MC_MODE_SYSSAVE_BOOT || m == MC_MODE_SYSSAVE) {
                    game->mc.focus = FOCUS_CONFIRM_NEW_SYSFILE;
                } else if (m == MC_MODE_SYSLOAD_BOOT || m == MC_MODE_SYSLOAD) {
                    game->mc.focus = FOCUS_ERR_CANNOT_SYSLOAD;
                } else {
                    game->mc.focus = FOCUS_ERR_CANNOT_LOAD;
                }
                break;
            case 11:
                if (m == MC_MODE_SAVE || m == MC_MODE_LOAD) {
                    game->mc.focus = FOCUS_ERR_NOSPACE_FILE;
                } else {
                    game->mc.focus = FOCUS_ERR_NOSPACE;
                }
                break;
            case 3:
                if (m == MC_MODE_SYSSAVE_BOOT || m == MC_MODE_SYSLOAD_BOOT) {
                    game->mc.focus = FOCUS_ERR_NOCARD_BOOT;
                } else {
                    game->mc.focus = FOCUS_ERR_NOCARD;
                }
                break;
            default:
                game->mc.focus = FOCUS_ERR_SYNC;
                break;
            }
            break;
        case FOCUS_SELECT_FILE:
            m = Memcard_GetMode();
            if (m == MC_MODE_SYSSAVE_BOOT || m == MC_MODE_SYSSAVE || m == MC_MODE_SYSLOAD_BOOT || m == MC_MODE_SYSLOAD) {
                game->mc.sel = 0;
                game->mc.file = game->mc.sel;
                game->mc.disp_top = 0;
                game->mc.focus = FOCUS_CHECK_FILE_EXIST;
                break;
            } else if (m == 4) {
                // nothing under this test in the release; 2001, line 1019: the same
            }
            game_CsrSe(game, 0x35850);
            game_WakuSelect(game, 0, game->mc.sel, game->mc.entry);
            if (IPT_menu_pad->btn_e & 0x840) {
                game_SelectPanel(game);
                game->mc.file = game->mc.sel;

                last_data = GlobalDate[game->mc.file];
                last_data_num = game->mc.file;

                MemCardSetSelect(game->mc.sel + 1);
                game->mc.focus = FOCUS_CHECK_FILE_EXIST;
                break;
            }
            if (IPT_menu_pad->btn_e & 0x10) {
                game_KillDateFiles(game);

                if (Memcard_GetMode() == MC_MODE_SAVE) {
                    game->mc.focus = FOCUS_CONFIRM_EXIT_SAVE;
                } else {
                    game->mc.focus = FOCUS_CONFIRM_EXIT_LOAD;
                }
                break;
            }
            if (IPT_menu_pad->btn_e & 0x35000) {
                if (IPT_menu_pad->btn_e & 0x11000) {
                    if (game->mc.sel > 0) {
                        game->mc.sel--;
                    }
                }
                if (IPT_menu_pad->btn_e & 0x24000) {
                    if (game->mc.sel < game->mc.entry - 1) {
                        game->mc.sel++;
                    }
                }
                game->mc.file = game->mc.sel;
                break;
            }
            game->mc.file = game->mc.sel;
            game_MemCardCheckInSlot(game);
            break;
        case FOCUS_CONFIRM_OVERWRITE_SYSFILE:
            game_CsrSe(game, 0xCA840);
            game_CsrSlct(game->mc.sel);
            if (IPT_menu_pad->btn_e & 0x840) {
                game_CsrDelete();
                if (game->mc.sel == 0) {
                    game->mc.focus = FOCUS_IN_SAVE;
                    game->mc.cnt[0] = 0;
                } else {
                    game->mc.focus = FOCUS_CONFIRM_EXIT_SAVE;
                }
                break;
            }
            if (IPT_menu_pad->btn_e & 0x48000) {
                if (game->mc.sel > 0) {
                    game->mc.sel--;
                }
                printf("はい\n");
                break;
            }
            if (IPT_menu_pad->btn_e & 0x82000) {
                if (game->mc.sel <= 0) {
                    game->mc.sel++;
                }
                printf("いいえ\n");
                break;
            }
            game_MemCardCheckInSlot(game);
            break;
        case FOCUS_CONFIRM_OVERWRITE:
            game_CsrSe(game, 0xCA840);
            game_CsrSlct(game->mc.sel);
            if (IPT_menu_pad->btn_e & 0x840) {
                game_CsrDelete();
                if (game->mc.sel == 0) {
                    game->mc.focus = FOCUS_IN_SAVE;
                    game->mc.cnt[0] = 0;
                } else {
                    game->mc.focus = FOCUS_SELECT_FILE;
                }
                break;
            }
            if (IPT_menu_pad->btn_e & 0x48000) {
                if (game->mc.sel > 0) {
                    game->mc.sel--;
                }
                printf("はい\n");
                break;
            }
            if (IPT_menu_pad->btn_e & 0x82000) {
                if (game->mc.sel <= 0) {
                    game->mc.sel++;
                }
                printf("いいえ\n");
                break;
            }
            game_MemCardCheckInSlot(game);
            break;
        case FOCUS_CONFIRM_NEWFILE:
            game_CsrSe(game, 0xCA840);
            game_CsrSlct(game->mc.sel);
            if (IPT_menu_pad->btn_e & 0x840) {
                game_CsrDelete();
                if (game->mc.sel == 0) {
                    game->mc.focus = FOCUS_IN_SAVE;
                    game->mc.cnt[0] = 0;
                } else {
                    game->mc.focus = FOCUS_SELECT_FILE;
                }
                break;
            }
            if (IPT_menu_pad->btn_e & 0x48000) {
                if (game->mc.sel > 0) {
                    game->mc.sel--;
                }
                printf("はい\n");
                break;
            }
            if (IPT_menu_pad->btn_e & 0x82000) {
                if (game->mc.sel <= 0) {
                    game->mc.sel++;
                }
                printf("いいえ\n");
                break;
            }
            game_MemCardCheckInSlot(game);
            break;
        case FOCUS_CONFIRM_NEW_SYSFILE:
            game_CsrSe(game, 0xCA840);
            game_CsrSlct(game->mc.sel);
            if (IPT_menu_pad->btn_e & 0x840) {
                game_CsrDelete();
                m = Memcard_GetMode();
                if (game->mc.sel == 0) {
                    if (m == MC_MODE_SAVE) {
                        Memcard_SetMode(MC_MODE_SYSSAVE);
                        game->mc.cont_save = 1;
                    }
                    memcpy(&save_bufs.option, &game->option, sizeof(save_bufs.option));
                    memcpy(&save_bufs.msc_ranking, &game->msc_ranking, sizeof(save_bufs.msc_ranking));
                    memcpy(&save_bufs.shooting_ranking, &game->shooting_ranking,
                            sizeof(save_bufs.shooting_ranking));
                    MemCardSetAddress(&save_bufs);
                    MemCardSetLength(sizeof(save_bufs));

                    game->mc.focus = FOCUS_IN_MAKENEWDATA;
                    game->mc.cnt[0] = 0;
                } else {
                    game->mc.focus = FOCUS_CONFIRM_EXIT_SAVE;
                }
                break;
            }
            if (IPT_menu_pad->btn_e & 0x48000) {
                if (game->mc.sel > 0) {
                    game->mc.sel--;
                }
                printf("はい\n");
                break;
            }
            if (IPT_menu_pad->btn_e & 0x82000) {
                if (game->mc.sel <= 0) {
                    game->mc.sel++;
                }
                printf("いいえ\n");
                break;
            }
            game_MemCardCheckInSlot(game);
            break;
        case FOCUS_CONFIRM_LOAD:
            m = Memcard_GetMode();
            if (m == MC_MODE_SYSLOAD_BOOT || m == MC_MODE_SYSLOAD) {
                game->mc.focus = FOCUS_IN_LOAD;
                game->mc.cnt[0] = 0;
                break;
            }
            game_CsrSe(game, 0xCA840);
            game_CsrSlct(game->mc.sel);
            if (IPT_menu_pad->btn_e & 0x840) {
                game_CsrDelete();
                if (game->mc.sel == 0) {
                    game->mc.focus = FOCUS_IN_LOAD;
                    game->mc.cnt[0] = 0;
                } else {
                    game->mc.focus = FOCUS_SELECT_FILE;
                }
                break;
            }
            if (IPT_menu_pad->btn_e & 0xCA000) {
                if (IPT_menu_pad->btn_e & 0x48000) {
                    if (game->mc.sel > 0) {
                        game->mc.sel--;
                    }
                }
                if (IPT_menu_pad->btn_e & 0x82000) {
                    if (game->mc.sel <= 0) {
                        game->mc.sel++;
                    }
                }
                printf("%s\n", game->mc.sel == 0 ? "はい" : "いいえ");
                break;
            }
            game_MemCardCheckInSlot(game);
            break;
        case FOCUS_CONFIRM_EXIT_SAVE:
            game_CsrSe(game, 0xCA840);
            game_CsrSlct(game->mc.sel);
            if (IPT_menu_pad->btn_e & 0x840) {
                game_CsrDelete();
                if (game->mc.sel == 0) {
                    game->mc.focus = FOCUS_FINISH;

                    game->mc.reply_dat = 1;
                } else {
                    aft_save_sw = 0;
                    m = Memcard_GetMode();
                    if (m == MC_MODE_SYSSAVE_BOOT || m == MC_MODE_SYSLOAD_BOOT) {
                        game->mc.focus = FOCUS_CHECK_NOCARD_BOOT;
                    } else if (m == MC_MODE_SYSSAVE && game->mc.cont_save) {
                        Memcard_SetMode(MC_MODE_SAVE);
                        memcpy(&save_buf.plyr, &game->plyr[0].save, sizeof(save_buf.plyr));
                        memcpy(&save_buf.wt, &game->wt, sizeof(save_buf.wt));
                        MemCardSetAddress(&save_buf);
                        MemCardSetLength(sizeof(save_buf));
                        game->mc.cont_save = 0;
                        game->mc.focus = FOCUS_SELECT_SLOT;
                    } else {
                        game->mc.focus = FOCUS_SELECT_SLOT;
                    }
                }
                break;
            }
            if (IPT_menu_pad->btn_e & 0xCA000) {
                if (IPT_menu_pad->btn_e & 0x48000) {
                    if (game->mc.sel > 0) {
                        game->mc.sel--;
                    }
                }
                if (IPT_menu_pad->btn_e & 0x82000) {
                    if (game->mc.sel <= 0) {
                        game->mc.sel++;
                    }
                }
                printf("%s\n", game->mc.sel == 0 ? "はい" : "いいえ");
                break;
            }
            break;
        case FOCUS_CONFIRM_EXIT_LOAD:
            game_CsrSe(game, 0xCA840);
            game_CsrSlct(game->mc.sel);
            if (IPT_menu_pad->btn_e & 0x840) {
                game_CsrDelete();
                if (game->mc.sel == 0) {
                    game->mc.focus = FOCUS_FINISH;
                    if (game->mc.rno[1] == 1) {
                        game->mc.reply_dat = 1;
                    } else {
                        game->mc.reply_dat = -1;
                    }
                } else {
                    aft_save_sw = 0;
                    game->mc.focus = FOCUS_SELECT_SLOT;
                }
                break;
            }
            if (IPT_menu_pad->btn_e & 0xCA000) {
                if (IPT_menu_pad->btn_e & 0x48000) {
                    if (game->mc.sel > 0) {
                        game->mc.sel--;
                    }
                }
                if (IPT_menu_pad->btn_e & 0x82000) {
                    if (game->mc.sel <= 0) {
                        game->mc.sel++;
                    }
                }
                printf("%s\n", game->mc.sel == 0 ? "はい" : "いいえ");
                break;
            }
            break;
        case FOCUS_CONFIRM_FORMAT:
            game_CsrSe(game, 0xCA840);
            game_CsrSlct(game->mc.sel);
            m = Memcard_GetMode();
            if (IPT_menu_pad->btn_e & 0x840) {
                game_CsrDelete();
                if (game->mc.sel == 0) {
                    game->mc.focus = FOCUS_IN_FORMAT;
                    game->mc.cnt[0] = 0;
                } else {
                    if (m == MC_MODE_SYSLOAD_BOOT || m == MC_MODE_SYSSAVE_BOOT) {
                        game->mc.focus = FOCUS_CONFIRM_INVALID_CARD_BOOT;
                    } else if (m == MC_MODE_SYSSAVE || m == MC_MODE_SAVE) {
                        game->mc.focus = FOCUS_CONFIRM_EXIT_SAVE;
                    } else {
                        game->mc.focus = FOCUS_SELECT_SLOT;
                    }
                }
                break;
            }
            if (IPT_menu_pad->btn_e & 0x48000) {
                if (game->mc.sel > 0) {
                    game->mc.sel--;
                }
                printf("はい\n");
                break;
            }
            if (IPT_menu_pad->btn_e & 0x82000) {
                if (game->mc.sel <= 0) {
                    game->mc.sel++;
                }
                printf("いいえ\n");
                break;
            }
            game_MemCardCheckInSlot(game);
            break;
        case FOCUS_ERR_NOCARD:
            game_CsrSe(game, 0x840);
            ret = MemCardSystemSeq(4);
            m = Memcard_GetMode();
            if (ret != 3) {
                if (m == MC_MODE_SYSLOAD_BOOT || m == MC_MODE_SYSSAVE_BOOT) {
                    game->mc.focus = FOCUS_CHECK_NOCARD_BOOT;
                } else {
                    game->mc.focus = FOCUS_CHECK_SLOT;
                }
            } else if (IPT_menu_pad->btn_e & 0x840) {
                if (m == MC_MODE_SYSLOAD_BOOT || m == MC_MODE_SYSSAVE_BOOT) {
                    Memcard_SetMode(MC_MODE_SYSSAVE_BOOT);
                    game->mc.focus = FOCUS_CONFIRM_NOCARD_BOOT;
                } else if (m == MC_MODE_LOAD || m == MC_MODE_SYSLOAD) {
                    game->mc.focus = FOCUS_CONFIRM_EXIT_LOAD;
                } else if (m == MC_MODE_SAVE || m == MC_MODE_SYSSAVE) {
                    game->mc.focus = FOCUS_CONFIRM_EXIT_SAVE;
                } else {
                    game->mc.focus = FOCUS_SELECT_SLOT;
                }
            }
            break;
        case FOCUS_ERR_NOSPACE:
            game_CsrSe(game, 0x840);
            if (IPT_menu_pad->btn_e & 0x840) {
                m = Memcard_GetMode();
                if (m == MC_MODE_SAVE || m == MC_MODE_SYSSAVE_BOOT || m == MC_MODE_SYSSAVE) {
                    game->mc.focus = FOCUS_CONFIRM_EXIT_SAVE;
                } else if (m == MC_MODE_SYSLOAD_BOOT) {
                    Memcard_SetMode(MC_MODE_SYSSAVE_BOOT);
                    game->mc.focus = FOCUS_SELECT_SLOT;
                } else if (m == MC_MODE_LOAD || m == MC_MODE_SYSLOAD) {
                    game->mc.focus = FOCUS_CONFIRM_EXIT_LOAD;
                } else {
                    game->mc.focus = FOCUS_SELECT_SLOT;
                }
            }

            game_MemCardCheckInSlot(game);
            break;
        case FOCUS_ERR_NOSPACE_FILE:
            game_CsrSe(game, 0x840);
            if (IPT_menu_pad->btn_e & 0x840) {
                m = Memcard_GetMode();
                if (m == MC_MODE_SAVE || m == MC_MODE_SYSSAVE_BOOT || m == MC_MODE_SYSSAVE) {
                    game->mc.focus = FOCUS_CONFIRM_EXIT_SAVE;
                } else if (m == MC_MODE_SYSLOAD_BOOT) {
                    Memcard_SetMode(MC_MODE_SYSSAVE_BOOT);
                    game->mc.focus = FOCUS_SELECT_SLOT;
                } else if (m == MC_MODE_LOAD || m == MC_MODE_SYSLOAD) {
                    game->mc.focus = FOCUS_CONFIRM_EXIT_LOAD;
                } else {
                    game->mc.focus = FOCUS_SELECT_SLOT;
                }
            }

            game_MemCardCheckInSlot(game);
            break;
        case FOCUS_ERR_BADCARD:
            game_CsrSe(game, 0x840);
            if (IPT_menu_pad->btn_e & 0x840) {
                m = Memcard_GetMode();
                if (m == MC_MODE_SYSSAVE_BOOT) {
                    game->mc.focus = FOCUS_CONFIRM_INVALID_CARD_BOOT;
                } else if (m == MC_MODE_SAVE || m == MC_MODE_SYSSAVE) {
                    game->mc.focus = FOCUS_CONFIRM_EXIT_SAVE;
                } else if (m == MC_MODE_SYSLOAD_BOOT) {
                    Memcard_SetMode(MC_MODE_SYSSAVE_BOOT);
                    game->mc.focus = FOCUS_SELECT_SLOT;
                } else if (m == MC_MODE_LOAD || m == MC_MODE_SYSLOAD) {
                    game->mc.focus = FOCUS_CONFIRM_EXIT_LOAD;
                } else {
                    game->mc.focus = FOCUS_SELECT_SLOT;
                }
            }

            game_MemCardCheckInSlot(game);
            break;
        case FOCUS_ERR_NOFORMAT:
            game_CsrSe(game, 0x840);
            if (IPT_menu_pad->btn_e & 0x840) {
                m = Memcard_GetMode();
                if (m == MC_MODE_SAVE || m == MC_MODE_SYSSAVE_BOOT || m == MC_MODE_SYSSAVE) {
                    game->mc.focus = FOCUS_CONFIRM_FORMAT;
                } else if (m == MC_MODE_SYSLOAD_BOOT) {
                    Memcard_SetMode(MC_MODE_SYSSAVE_BOOT);
                    game->mc.focus = FOCUS_SELECT_SLOT;
                } else if (m == MC_MODE_LOAD || m == MC_MODE_SYSLOAD) {
                    game->mc.focus = FOCUS_CONFIRM_EXIT_LOAD;
                } else {
                    game->mc.focus = FOCUS_SELECT_SLOT;
                }
            }
            game_MemCardCheckInSlot(game);
            break;
        case FOCUS_ERR_FORMAT:
            game_CsrSe(game, 0x840);
            if (IPT_menu_pad->btn_e & 0x840) {
                m = Memcard_GetMode();
                if (m == MC_MODE_SYSLOAD_BOOT || m == MC_MODE_SYSSAVE_BOOT) {
                    game->mc.focus = FOCUS_CHECK_NOCARD_BOOT;
                } else {
                    game->mc.focus = FOCUS_SELECT_SLOT;
                }
            }
            break;
        case FOCUS_ERR_SYNC:
            game_CsrSe(game, 0x840);
            if (IPT_menu_pad->btn_e & 0x840) {
                game->mc.focus = FOCUS_SELECT_SLOT;
            }
            break;
        case FOCUS_ERR_CANNOT_SYSLOAD:
            game_CsrSe(game, 0x840);
            if (IPT_menu_pad->btn_e & 0x840) {
                m = Memcard_GetMode();
                if (m == MC_MODE_SYSLOAD_BOOT) {
                    Memcard_SetMode(MC_MODE_SYSSAVE_BOOT);
                    game->mc.focus = FOCUS_CONFIRM_NEW_SYSFILE;
                } else if (m == MC_MODE_SYSLOAD) {
                    game->mc.focus = FOCUS_CONFIRM_EXIT_LOAD;
                } else {
                    game->mc.focus = FOCUS_SELECT_FILE;
                }
            }
            game_MemCardCheckInSlot(game);
            break;
        case FOCUS_ERR_CANNOT_LOAD:
            game_CsrSe(game, 0x840);
            if (IPT_menu_pad->btn_e & 0x840) {
                m = Memcard_GetMode();
                if (m == MC_MODE_SYSLOAD_BOOT) {
                    game->mc.focus = FOCUS_CONFIRM_INVALID_CARD_BOOT;
                } else if (m == MC_MODE_SYSLOAD) {
                    game->mc.focus = FOCUS_CONFIRM_EXIT_LOAD;
                } else {
                    game->mc.focus = FOCUS_SELECT_FILE;
                }
            }
            game_MemCardCheckInSlot(game);
            break;
        case FOCUS_IN_MAKENEWDATA:
            if (game->mc.cnt[0]++ > 0) {
                ret = MemCardSystemSeq(34);
                m = Memcard_GetMode();
                switch (ret) {
                case 0:
                    game->mc.focus = FOCUS_END_MAKENEWDATA;
                    break;
                case 11:
                    if (m == MC_MODE_SAVE || m == MC_MODE_LOAD) {
                        game->mc.focus = FOCUS_ERR_NOSPACE_FILE;
                    } else {
                        game->mc.focus = FOCUS_ERR_NOSPACE;
                    }
                    break;
                case 1:
                    game->mc.focus = FOCUS_ERR_MAKENEWDATA;
                    break;
                case 3:
                    game->mc.focus = FOCUS_ERR_MAKENEWDATA;
                    break;
                default:
                    game->mc.focus = FOCUS_ERR_SYNC;
                    break;
                }
            }
            break;
        case FOCUS_IN_FORMAT:
            if (game->mc.cnt[0]++ > 0) {
                ret = MemCardSystemSeq(31);
                m = Memcard_GetMode();
                switch (ret) {
                case 0:
                    game->mc.focus = FOCUS_END_FORMAT;
                    break;
                case 1:
                    game->mc.focus = FOCUS_ERR_FORMAT;
                    break;
                case 3:
                    if (m == MC_MODE_SYSSAVE_BOOT || m == MC_MODE_SYSLOAD_BOOT) {
                        game->mc.focus = FOCUS_ERR_NOCARD_BOOT;
                    } else {
                        game->mc.focus = FOCUS_ERR_NOCARD;
                    }
                    break;
                default:
                    game->mc.focus = FOCUS_ERR_SYNC;
                    break;
                }
            }
            break;
        case FOCUS_END_FORMAT:
            game_CsrSe(game, 0x840);
            if (IPT_menu_pad->btn_e & 0x840) {
                game->mc.focus = FOCUS_CHECK_SLOT;
            }
            game_MemCardCheckInSlot(game);
            break;
        case FOCUS_END_MAKENEWDATA:
            game_CsrSe(game, 0x840);
            if (IPT_menu_pad->btn_e & 0x840) {
                if (game->mc.cont_save) {
                    Memcard_SetMode(MC_MODE_SAVE);
                    memcpy(&save_buf.plyr, &game->plyr[0].save, sizeof(save_buf.plyr));
                    memcpy(&save_buf.wt, &game->wt, sizeof(save_buf.wt));
                    MemCardSetAddress(&save_buf);
                    MemCardSetLength(sizeof(save_buf));
                    game->mc.focus = FOCUS_CHECK_SLOT;
                    game->mc.cont_save = 0;
                } else {
                    game->mc.reply_dat = 1;
                    game->mc.focus = FOCUS_FINISH;
                }
            }
            if (game->mc.cont_save) {
                game_MemCardCheckInSlot(game);
            }
            break;
        case FOCUS_END_LOAD:
            m = Memcard_GetMode();
            if (m == MC_MODE_SYSLOAD_BOOT && timer++ > 30) {
                game_MessAllDelete(game);
                game->mc.focus = FOCUS_FINISH;
                game->mc.reply_dat = 1;
                game->mc.cnt[0] = 0;
                break;
            }
            game_CsrSe(game, 0x840);
            if (IPT_menu_pad->btn_e & 0x840) {
                game_MessAllDelete(game);
                game->mc.focus = FOCUS_FINISH;
                game->mc.reply_dat = 1;
                game->mc.cnt[0] = 0;
            }
            break;
        case FOCUS_ERR_MAKENEWDATA:
            game_CsrSe(game, 0x840);
            if (IPT_menu_pad->btn_e & 0x840) {
                m = Memcard_GetMode();
                if (m == MC_MODE_SYSSAVE_BOOT) {
                    game->mc.focus = FOCUS_CHECK_NOCARD_BOOT;
                } else if (m == MC_MODE_SYSSAVE) {
                    if (game->mc.cont_save) {
                        game->mc.focus = FOCUS_SELECT_SLOT;
                    } else {
                        game->mc.focus = FOCUS_CONFIRM_EXIT_SAVE;
                    }
                } else if (m == MC_MODE_SAVE) {
                    game->mc.focus = FOCUS_CONFIRM_EXIT_SAVE;
                } else if (m == MC_MODE_LOAD || m == MC_MODE_SYSLOAD_BOOT || m == MC_MODE_SYSLOAD) {
                    game->mc.focus = FOCUS_CONFIRM_EXIT_LOAD;
                } else {
                    game->mc.focus = FOCUS_SELECT_SLOT;
                }
            }
            break;
        case FOCUS_ERR_SAVE:
            game_CsrSe(game, 0x840);
            if (IPT_menu_pad->btn_e & 0x840) {
                m = Memcard_GetMode();
                if (m == MC_MODE_SAVE || m == MC_MODE_SYSSAVE_BOOT || m == MC_MODE_SYSSAVE) {
                    game->mc.focus = FOCUS_CONFIRM_EXIT_SAVE;
                } else if (m == MC_MODE_LOAD || m == MC_MODE_SYSLOAD_BOOT || m == MC_MODE_SYSLOAD) {
                    game->mc.focus = FOCUS_CONFIRM_EXIT_LOAD;
                } else {
                    game->mc.focus = FOCUS_SELECT_SLOT;
                }
            }
            break;
        case FOCUS_ERR_LOAD:
            game_CsrSe(game, 0x840);
            if (IPT_menu_pad->btn_e & 0x840) {
                m = Memcard_GetMode();
                if (m == MC_MODE_SAVE || m == MC_MODE_SYSSAVE_BOOT || m == MC_MODE_SYSSAVE) {
                    game->mc.focus = FOCUS_CONFIRM_EXIT_SAVE;
                } else if (m == MC_MODE_SYSLOAD_BOOT) {
                    Memcard_SetMode(MC_MODE_SYSSAVE_BOOT);
                    game->mc.focus = FOCUS_SELECT_SLOT;
                } else if (m == MC_MODE_LOAD || m == MC_MODE_SYSLOAD) {
                    game->mc.focus = FOCUS_CONFIRM_EXIT_LOAD;
                } else {
                    game->mc.focus = FOCUS_SELECT_SLOT;
                }
            }
            break;
        case FOCUS_ERR_NOFILE:
        case FOCUS_ERR_NOSYSFILE:
            game_CsrSe(game, 0x840);
            if (IPT_menu_pad->btn_e & 0x840) {
                m = Memcard_GetMode();
                if (m == MC_MODE_SAVE || m == MC_MODE_SYSSAVE_BOOT || m == MC_MODE_SYSSAVE) {
                    game->mc.focus = FOCUS_CONFIRM_EXIT_SAVE;
                } else if (m == MC_MODE_SYSLOAD_BOOT) {
                    Memcard_SetMode(MC_MODE_SYSSAVE_BOOT);
                    game->mc.focus = FOCUS_SELECT_SLOT;
                } else if (m == MC_MODE_LOAD || m == MC_MODE_SYSLOAD) {
                    game->mc.focus = FOCUS_CONFIRM_EXIT_LOAD;
                } else {
                    game->mc.focus = FOCUS_SELECT_SLOT;
                }
            }
            game_MemCardCheckInSlot(game);
            break;
        case FOCUS_CHECK_END_SAVE:
            if (game->mc.cnt[0]++ > 0) {
                ret = MemCardSystemSeq(9);
                m = Memcard_GetMode();
                switch (ret) {
                case 0:
                    game->mc.focus = FOCUS_END_SAVE;
                    MemCardPrintFileList();
                    game_MakeDataFiles(game);
                    aft_save_sw = 1;
                    break;
                case 3:
                    if (m == MC_MODE_SYSSAVE_BOOT || m == MC_MODE_SYSLOAD_BOOT) {
                        game->mc.focus = FOCUS_ERR_NOCARD_BOOT;
                    } else {
                        game->mc.focus = FOCUS_ERR_NOCARD;
                    }
                    break;
                default:
                    game->mc.focus = FOCUS_ERR_SYNC;
                    break;
                }
            }
            break;
        case FOCUS_END_SAVE:
            game_CsrSe(game, 0x840);
            if (IPT_menu_pad->btn_e & 0x840) {
                game_MessAllDelete(game);

                game->mc.focus = FOCUS_FINISH;

                game->mc.reply_dat = 1;
                game->mc.rno[1] = 1;
            }
            break;
        case FOCUS_IN_SAVE:
            if (game->mc.cnt[0]++ > 0) {
                ret = MemCardSystemSeq(32);
                m = Memcard_GetMode();
                switch (ret) {
                case 0:
                    game->mc.focus = FOCUS_CHECK_END_SAVE;
                    game->mc.cnt[0] = 0;
                    break;
                case 1:
                    game->mc.focus = FOCUS_ERR_SAVE;
                    break;
                case 11:
                    if (m == MC_MODE_SAVE || m == MC_MODE_LOAD) {
                        game->mc.focus = FOCUS_ERR_NOSPACE_FILE;
                    } else {
                        game->mc.focus = FOCUS_ERR_NOSPACE;
                    }
                    break;
                case 3:
                    game->mc.focus = FOCUS_ERR_SAVE;
                    break;
                default:
                    game->mc.focus = FOCUS_ERR_SYNC;
                    break;
                }
            }
            break;
        case FOCUS_IN_LOAD:
            if (game->mc.cnt[0]++ > 0) {
                ret = MemCardSystemSeq(33);
                m = Memcard_GetMode();
                switch (ret) {
                case 0:
                    timer = 0;
                    game->mc.focus = FOCUS_END_LOAD;
                    break;
                case 1:
                    game->mc.focus = FOCUS_ERR_LOAD;
                    break;
                case 12:
                    game->mc.focus = FOCUS_ERR_LOAD;
                    break;
                case 3:
                    game->mc.focus = FOCUS_ERR_LOAD;
                    break;
                default:
                    game->mc.focus = FOCUS_ERR_SYNC;
                    break;
                }
            }
            break;
        case FOCUS_CHECK_NOCARD_BOOT:
            ret = MemCardSystemSeq(40);
            switch (ret) {
            case 0:
                game->mc.focus = FOCUS_CHECK_NOSPACE_BOOT;
                break;
            case 2:
                game->mc.focus = FOCUS_ERR_BADCARD;
                break;
            default:
                if (++game->mc.retry >= 15) {
                    game->mc.focus = FOCUS_ERR_NOCARD_BOOT;
                    game->mc.cnt[0] = 0;
                }
                break;
            }
            break;
        case FOCUS_ERR_NOCARD_BOOT:
            game_CsrSe(game, 0x840);
            ret = MemCardSystemSeq(4);
            m = Memcard_GetMode();
            if (ret != 3) {
                if (m == MC_MODE_SYSLOAD_BOOT || m == MC_MODE_SYSSAVE_BOOT) {
                    game->mc.focus = FOCUS_CHECK_NOCARD_BOOT;
                } else {
                    game->mc.focus = FOCUS_CHECK_SLOT;
                }
            } else if (IPT_menu_pad->btn_e & 0x840) {
                m = Memcard_GetMode();
                if (m == MC_MODE_SYSSAVE_BOOT || m == MC_MODE_SYSLOAD_BOOT) {
                    game->mc.focus = FOCUS_CONFIRM_NOCARD_BOOT;
                } else {
                    game->mc.focus = FOCUS_CONFIRM_NOCARD;
                }
            }
            break;
        case FOCUS_CONFIRM_NOCARD_BOOT:
        case FOCUS_CONFIRM_NOCARD:
            ret = MemCardSystemSeq(4);
            m = Memcard_GetMode();
            if (ret != 3) {
                if (m == MC_MODE_SYSLOAD_BOOT || m == MC_MODE_SYSSAVE_BOOT) {
                    game->mc.focus = FOCUS_CHECK_NOCARD_BOOT;
                } else {
                    game->mc.focus = FOCUS_CHECK_SLOT;
                }
                break;
            }
            game_CsrSe(game, 0xCA840);
            game_CsrSlct(game->mc.sel);
            if (IPT_menu_pad->btn_e & 0x840) {
                game_CsrDelete();
                if (game->mc.sel == 0) {
                    game->mc.focus = FOCUS_FINISH;
                    game->mc.cnt[0] = 0;
                    game->mc.reply_dat = 1;
                    game->mc.cnt[0] = 0;
                } else {
                    game->mc.retry = 0;
                    game->mc.focus = FOCUS_CHECK_NOCARD_BOOT;
                }
                break;
            }
            if (IPT_menu_pad->btn_e & 0x48000) {
                if (game->mc.sel > 0) {
                    game->mc.sel--;
                }
                printf("はい\n");
                break;
            }
            if (IPT_menu_pad->btn_e & 0x82000) {
                if (game->mc.sel <= 0) {
                    game->mc.sel++;
                }
                printf("いいえ\n");
                break;
            }
            break;
        case FOCUS_CHECK_NOSPACE_BOOT:
            ret = MemCardSystemSeq(43);

            switch (ret) {
            case 0:
                game->mc.focus = FOCUS_FINISH;
                game->mc.reply_dat = -1;
                game->mc.cnt[0] = 0;
                break;
            case 3:
                game->mc.focus = FOCUS_ERR_NOCARD_BOOT;
                break;
            default:
                game->mc.focus = FOCUS_ERR_NOSPACE_BOOT;
                break;
            }
            break;
        case FOCUS_ERR_NOSPACE_BOOT:
            if (MemCardSystemSeq(10)) {
                game_CsrDelete();
                game->mc.retry = 0;
                game->mc.focus = FOCUS_CHECK_NOCARD_BOOT;
            } else {
                game_CsrSe(game, 0x840);
                m = Memcard_GetMode();
                if (IPT_menu_pad->btn_e & 0x840) {
                    if (m == MC_MODE_SYSSAVE_BOOT || m == MC_MODE_SYSLOAD_BOOT) {
                        game->mc.focus = FOCUS_CONFIRM_INVALID_CARD_BOOT;
                    } else {
                        game->mc.focus = FOCUS_CONFIRM_NOSPACE;
                    }
                }
            }
            game_MemCardCheckInSlot(game);
            break;
        case FOCUS_CONFIRM_NOSPACE_BOOT:
        case FOCUS_CONFIRM_NOSPACE:
        case FOCUS_CONFIRM_INVALID_CARD_BOOT:
            if (MemCardSystemSeq(10)) {
                game_CsrDelete();
                game->mc.retry = 0;
                game->mc.focus = FOCUS_CHECK_NOCARD_BOOT;
            } else {
                game_CsrSe(game, 0xCA840);
                game_CsrSlct(game->mc.sel);
                if (IPT_menu_pad->btn_e & 0x840) {
                    game_CsrDelete();
                    if (game->mc.sel == 0) {
                        game->mc.focus = FOCUS_FINISH;
                        game->mc.reply_dat = 1;
                        game->mc.cnt[0] = 0;
                    } else {
                        game->mc.retry = 0;
                        game->mc.focus = FOCUS_CHECK_NOCARD_BOOT;
                    }
                    break;
                }

                if (IPT_menu_pad->btn_e & 0x48000) {
                    if (game->mc.sel > 0) {
                        game->mc.sel--;
                    }
                    printf("はい\n");
                    break;
                }

                if (IPT_menu_pad->btn_e & 0x82000) {
                    if (game->mc.sel <= 0) {
                        game->mc.sel++;
                    }
                    printf("いいえ\n");
                    break;
                }
            }

            game_MemCardCheckInSlot(game);
            break;
        case FOCUS_FINISH:
            if (game->mc.cnt[0]++ > 0) {
                reply = game->mc.reply_dat;
            }
            break;
        default:
            printf("err unknown seq!!\n");
            game->mc.focus = FOCUS_SELECT_SLOT;
        }
        break;
    case 2:
        printf("=== MemCard end phase ===\n");
    }
    return reply;
}

/*
================
MemCardSetEntry

Tells how many files there are. When a player is saved or loaded, the system data doesn't count
================
*/
void MemCardSetEntry(int n)
{
    int m;

    m = Memcard_GetMode();
    lw_entry = n;
    if (m == MC_MODE_SAVE || m == MC_MODE_LOAD) {
        lw_entry--;
    }
    if (lw_entry > 11) {
        lw_entry = 11;
    }
    printf("ファイル総数：%d\n", n);
    printf("有効選択肢数：%d\n", lw_entry);
}

/*
================
game_McDispFile

The list of the files, four at a time. A player's panel has the name, the face, the date and how far the world tour is
================
*/
void game_McDispFile(Game *game)
{
    int i;
    int ii;
    int j;
    int alpha;
    int ofy;
    int m;
    DateStruct *gd;
    LayObj *parent;
    LayObj *obj;
    char str[128];

    m = Memcard_GetMode();
    game->mc.entry = lw_entry;
    if (game->mc.file >= game->mc.disp_top + 4) {
        game->mc.disp_top = game->mc.file - 3;
    } else if (game->mc.file < game->mc.disp_top) {
        game->mc.disp_top = game->mc.file;
    }

    ofy = (int) (spr_parts_p[0].y - spr_parts_p[game->mc.disp_top].y);
    for (i = 0; i < 4; i++) {
        ii = game->mc.disp_top + i;
        if (ii >= game->mc.entry) {
            break;
        }
        if (ii == game->mc.file) {
            alpha = game_CalcBlink(game);
        } else {
            alpha = 96;
        }

        parent = Layout_GetLayObj("sl_lay0", i + 1);
        Layout_SetUndispLayout_Parts(parent);
        parent->disp = 1;

        obj = Layout_GetLayObj_P(parent, 0);
        obj->disp = 1;
        if (m == MC_MODE_SAVE || m == MC_MODE_LOAD) {
            if (!strcmp(spr_parts[ii]->name, "parts")) {
                Layout_ChangeLayout_Parts(obj, "parts");
            } else if (!strcmp(spr_parts[ii]->name, "broken")) {
                Layout_ChangeLayout_Parts(obj, "broken");
            } else if (!strcmp(spr_parts[ii]->name, "newdata")) {
                Layout_ChangeLayout_Parts(obj, "newdata");
            }
        } else {
            Layout_ChangeLayout_Parts(obj, "sysdata");
        }
        obj->col.red = obj->col.blue = obj->col.green = alpha;

        if (ii == game->mc.file) {
            alpha = 255;
        } else {
            alpha = 96;
        }
        gd = &GlobalDate[ii];
        if (m == MC_MODE_SAVE || m == MC_MODE_LOAD) {
            gd++;
        }

        m = Memcard_GetMode();
        if (m == MC_MODE_SAVE || m == MC_MODE_LOAD) {
            sprintf(str, "suji0_%d", ii);
            obj = Layout_GetLayObj_P(parent, 1);
            Layout_ChangeLayout_Parts(obj, str);
            obj->disp = 1;
        }

        if (gd->stat) {
            continue;
        }

        for (j = 0; j < 10; j++) {
            obj = Layout_GetLayObj_P(parent, j + 26);
            sprintf(str, "suji0_%d", spr_date_dat[ii][j]);
            Layout_ChangeLayout_Parts(obj, str);
            obj->disp = 1;
            obj->col.alpha = alpha;
        }
        if (m != MC_MODE_SAVE && m != MC_MODE_LOAD) {
            continue;
        }

        for (j = 0; j < 15; j++) {
            if (spr_name_dat[ii][j] == '\0') {
                break;
            }
            obj = Layout_GetLayObj_P(parent, j + 3);
            if (spr_name_dat[ii][j] == '.') {
                sprintf(str, "moji0_con");
            } else if (spr_name_dat[ii][j] == '-') {
                sprintf(str, "moji0_hai");
            } else {
                sprintf(str, "moji0_%c", spr_name_dat[ii][j]);
            }
            Layout_ChangeLayout_Parts(obj, str);
            obj->disp = 1;
            obj->col.alpha = alpha;
        }

        sprintf(str, "sl_ch%02d", spr_face_dat[ii] + 1);

        obj = Layout_GetLayObj_P(parent, 2);
        Layout_ChangeLayout_Parts(obj, str);
        obj->disp = 1;
        obj->col.alpha = alpha;

        if (gd->growing) {
            obj = Layout_GetLayObj_P(parent, 22);
            Layout_ChangeLayout_Parts(obj, "sp_co");
            obj->disp = 1;
        } else {
            static char *month_str[12] = {
                "sp_jan", "sp_feb", "sp_mar", "sp_apr", "sp_may", "sp_jun", "sp_jul", "sp_aug", "sp_sep", "sp_oct",
                "sp_nov", "sp_dec"
            };

            obj = Layout_GetLayObj_P(parent, 21);
            Layout_ChangeLayout_Parts(obj, "sp_wo");
            obj->disp = 1;
            obj = Layout_GetLayObj_P(parent, 23);
            Layout_ChangeLayout_Parts(obj, month_str[gd->month]);
            obj->disp = 1;
            obj = Layout_GetLayObj_P(parent, 24);
            Layout_ChangeLayout_Parts(obj, "sp_hi");
            obj->disp = 1;
            obj = Layout_GetLayObj_P(parent, 25);
            sprintf(str, "sp_%dw", gd->week + 1);
            Layout_ChangeLayout_Parts(obj, str);
            obj->disp = 1;
        }
    }
}

/*
================
game_McDisp

Shows the current step: its picture, with "yes" and "no" where there is a choice, and the files
================
*/
void game_McDisp(Game *game)
{
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int j;
    int x;    // unused as well
    int y;    // unused as well
    int m;
    int disp;
    LayObj *parent;
    LayObj *obj;
    // the steps that show nothing
    static int hide_item[14] = {
        FOCUS_CHECK_NOCARD_BOOT, FOCUS_CHECK_NOSPACE_BOOT, FOCUS_CHECK_CARDCHANGE, FOCUS_CHECK_INCARD,
        FOCUS_CHECK_SLOT, FOCUS_CHECK_DIR, FOCUS_CHECK_ICON, FOCUS_CHECK_FILE, FOCUS_CHECK_FILE_EXIST,
        FOCUS_CHECK_END_SAVE, FOCUS_SELECT_SLOT, FOCUS_INIT, FOCUS_FINISH, -1
    };

    Spr_SetDefaultRenderState();
    Spr_DrawBoxFill(0.0f, 0.0f, 0.0f, 640.0f, 512.0f, 0, 0, 0, 200);

    m = Memcard_GetMode();
    disp = 1;

    for (j = 0;; j++) {
        if (hide_item[j] < 0) {
            break;
        }
        if (game->mc.focus == hide_item[j]) {
            disp = 0;
            break;
        }
    }

    if (game->mc.focus == FOCUS_SELECT_FILE && (m == MC_MODE_SYSSAVE_BOOT || m == MC_MODE_SYSSAVE
            || m == MC_MODE_SYSLOAD_BOOT || m == MC_MODE_SYSLOAD)) {
        disp = 0;
    }
    if (game->mc.focus == FOCUS_CONFIRM_LOAD && (m == MC_MODE_SYSLOAD_BOOT || m == MC_MODE_SYSLOAD)) {
        disp = 0;
    }

    switch (game->mc.focus) {
    case FOCUS_SELECT_FILE:
    case FOCUS_CONFIRM_NEWFILE:
    case FOCUS_CONFIRM_OVERWRITE_SYSFILE:
    case FOCUS_CONFIRM_OVERWRITE:
    case FOCUS_CONFIRM_LOAD:
    case FOCUS_ERR_SAVE:
    case FOCUS_ERR_LOAD:
    case FOCUS_ERR_CANNOT_SYSLOAD:
    case FOCUS_IN_SAVE:
    case FOCUS_IN_LOAD:
    case FOCUS_END_SAVE:
    case FOCUS_END_LOAD:
        if (disp) {
            parent = Layout_GetLayObj_NN("sl_lay0", "sl_lay1", 0);
            obj = Layout_GetLayObj_P(parent, 0);
            if (m == MC_MODE_SAVE || m == MC_MODE_SYSSAVE_BOOT || m == MC_MODE_SYSSAVE) {
                Layout_ChangeLayout_Parts(obj, "mc_save");
                obj->disp = 1;
            } else {
                Layout_ChangeLayout_Parts(obj, "mc_load");
                obj->disp = 1;
            }
        }
        break;
    default:
        break;
    }

    switch (game->mc.focus) {
    case FOCUS_SELECT_FILE:
    case FOCUS_CONFIRM_NEWFILE:
    case FOCUS_CONFIRM_OVERWRITE_SYSFILE:
    case FOCUS_CONFIRM_OVERWRITE:
    case FOCUS_CONFIRM_LOAD:
    case FOCUS_ERR_SAVE:
    case FOCUS_ERR_LOAD:
    case FOCUS_ERR_CANNOT_SYSLOAD:
    case FOCUS_IN_SAVE:
    case FOCUS_IN_LOAD:
    case FOCUS_END_SAVE:
    case FOCUS_END_LOAD:
        if (disp) {
            game_McDispFile(game);
        }
        break;
    default:
        break;
    }

    if (disp) {
        switch (game->mc.focus) {
        case FOCUS_CONFIRM_EXIT_SAVE:
        case FOCUS_CONFIRM_EXIT_LOAD:
        case FOCUS_CONFIRM_FORMAT:
        case FOCUS_CONFIRM_NEW_SYSFILE:
        case FOCUS_CONFIRM_NEWFILE:
        case FOCUS_CONFIRM_OVERWRITE_SYSFILE:
        case FOCUS_CONFIRM_OVERWRITE:
        case FOCUS_CONFIRM_LOAD:
        case FOCUS_ERR_NOCARD:
        case FOCUS_CONFIRM_NOCARD_BOOT:
        case FOCUS_CONFIRM_NOSPACE_BOOT:
        case FOCUS_CONFIRM_NOCARD:
        case FOCUS_CONFIRM_NOSPACE:
        case FOCUS_ERR_CANNOT_LOAD:
        case FOCUS_CONFIRM_INVALID_CARD_BOOT:
            obj = Layout_GetLayObj("sl_lay0", 5);
            obj->disp = 0;
            parent = Layout_GetLayObj_NN("sl_lay0", "sl_lay5", 0);
            obj = Layout_GetLayObj_P(parent, 0);
            Layout_ChangeLayout_Parts(obj, game->mc.spr[game->mc.focus]->name);
            obj->disp = 1;

            if (game->mc.sel >= 0 && disp && (m != MC_MODE_SYSLOAD_BOOT || game->mc.focus != FOCUS_CONFIRM_LOAD)) {
                parent = Layout_GetLayObj_NN("sl_lay0", "sl_lay5", 0);
                obj = Layout_GetLayObj_P(parent, 3);
                Layout_ChangeLayout_Parts(obj, "yes");
                obj->disp = 1;
                if (game->mc.sel == 0) {
                    obj->col.alpha = game_CalcBlink(game);
                } else {
                    obj->col.alpha = 64;
                }
                obj = Layout_GetLayObj_P(parent, 4);
                Layout_ChangeLayout_Parts(obj, "no");
                obj->disp = 1;
                if (game->mc.sel == 1) {
                    obj->col.alpha = game_CalcBlink(game);
                } else {
                    obj->col.alpha = 64;
                }
            } else {
                parent = Layout_GetLayObj_NN("sl_lay0", "sl_lay5", 0);
                obj = Layout_GetLayObj_P(parent, 3);
                obj->disp = 0;
                obj = Layout_GetLayObj_P(parent, 4);
                obj->disp = 0;
            }
            break;
        case FOCUS_CHECK_INCARD:
        case FOCUS_CHECK_SLOT:
        case FOCUS_CHECK_DIR:
        case FOCUS_CHECK_ICON:
        case FOCUS_CHECK_FILE:
        case FOCUS_CHECK_FILE_EXIST:
        case FOCUS_CHECK_END_SAVE:
        case FOCUS_ERR_NOFORMAT:
        case FOCUS_ERR_NOSPACE_FILE:
        case FOCUS_ERR_NOSPACE:
        case FOCUS_ERR_NOFILE:
        case FOCUS_ERR_BADCARD:
        case FOCUS_ERR_FORMAT:
        case FOCUS_ERR_SAVE:
        case FOCUS_ERR_LOAD:
        case FOCUS_ERR_CANNOT_SYSLOAD:
        case FOCUS_IN_FORMAT:
        case FOCUS_IN_SAVE:
        case FOCUS_IN_LOAD:
        case FOCUS_IN_MAKENEWDATA:
        case FOCUS_END_FORMAT:
        case FOCUS_ERR_NOCARD_BOOT:
        case FOCUS_CHECK_NOSPACE_BOOT:
        case FOCUS_ERR_NOSPACE_BOOT:
            obj = Layout_GetLayObj("sl_lay0", 5);
            obj->disp = 0;
            parent = Layout_GetLayObj_NN("sl_lay0", "sl_lay5", 0);
            obj = Layout_GetLayObj_P(parent, 0);
            Layout_ChangeLayout_Parts(obj, game->mc.spr[game->mc.focus]->name);
            obj->disp = 1;

            parent = Layout_GetLayObj_NN("sl_lay0", "sl_lay5", 0);
            obj = Layout_GetLayObj_P(parent, 3);
            obj->disp = 0;
            obj = Layout_GetLayObj_P(parent, 4);
            obj->disp = 0;
            break;
        default:
            obj = Layout_GetLayObj("sl_lay0", 5);
            Layout_ChangeLayout_Parts(obj, game->mc.spr[game->mc.focus]->name);
            obj->disp = 1;
            parent = Layout_GetLayObj_NN("sl_lay0", "sl_lay5", 0);
            obj = Layout_GetLayObj_P(parent, 0);
            obj->disp = 0;

            parent = Layout_GetLayObj_NN("sl_lay0", "sl_lay5", 0);
            obj = Layout_GetLayObj_P(parent, 3);
            obj->disp = 0;
            obj = Layout_GetLayObj_P(parent, 4);
            obj->disp = 0;
            break;
        }
    }
}

/*
================
game_McUndisp
================
*/
void game_McUndisp(void)
{
    Layout_SetUndispLayout_Parts(Layout_GetLayObj("sl_lay0", -1));
}
