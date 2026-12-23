// game_mnu.c -- menus: title, options, a new player, the settings of a single match, the tournaments of the world tour
//
// Every screen has the set of functions that game_mn2.c describes. Here most of them keep the merge file in memory until
// Delete..Sprite; only Fm and Mt free it in Set..Sprite. The short names of the screens:
//
// Ptype   the style of a new player      Title   title
// Na      nationality                    Court   court of a single match
// Pl      face, clothes and so on        Ex1     singles or doubles
// Fm      strokes                        Ex2     who plays whom
// Name    name                           Se      number of sets
//                                        Mt      tournament of the week in the world tour
//
// A new player goes through Name, Ptype, Pl, Na and Fm. In this release no menu leads there: the world tour starts with one of
// the 16 characters (game_MnuCharaSlct). The choice itself is in the Mnu.. functions here, or in the phases of
// game.c. Their stat counts the steps: load, show, choose, leave. The last is mostly 100.

#include "common.h"

static void *mrgf_address;

static char *nation_name[] = {
    "ARG", "AUS", "AUT", "BEL", "CAN", "CHI", "CHN", "COL", "CRO", "DEN", "ESP", "FRA", "GBR", "GER", "HUN", "INA",
    "IND", "ITA", "JPN", "LUX", "MEX", "MON", "MOR", "NZL", "POL", "POR", "QAT", "ROM", "RUS", "SUI", "SVK", "SWE",
    "THA", "UAE", "USA", "UZB", "NED"
};
static char *nation2_name[] = {
    "ARG", "AUS", "BEL", "BRA", "CAN", "CHN", "CZE", "ESP", "FRA", "GBR", "GER", "IND", "ITA", "JPN", "KOR", "NZL",
    "ROM", "RSA", "RUS", "SUI", "SWE", "THA", "USA", "ZIM"
};

/*
================
game_IsMaleFaceChara

Returns 1 for the men's faces: 0 to 7
================
*/
int game_IsMaleFaceChara(int face)
{
    switch (face) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
        return 1;
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
        break;
    }

    return 0;
}

/*
================
game_GetMenuNationName
================
*/
char *game_GetMenuNationName(int nno)
{
    return nation_name[nno];
}

/*
================
game_GetMenuNation2Name
================
*/
char *game_GetMenuNation2Name(int nno)
{
    return nation2_name[nno];
}

/*
================
game_SetSurface
================
*/
void game_SetSurface(RpAtomic *atomic, float ambient, float diffuse, float specular)
{
    RpGeometry *geometry;
    RwSurfaceProperties sp;

    geometry = atomic->geometry;
    sp = *_rpGeometryGetSurfaceProperties(geometry);

    sp.ambient = ambient;
    sp.diffuse = diffuse;
    sp.specular = specular;

    _rpGeometrySetSurfaceProperties(geometry, &sp);
}

/*
================
game_TestEarthParam

Points the three lights of the menus: ang has their direction and their height in degrees
================
*/
void game_TestEarthParam(Game *game)
{
    int i;
    float x;
    float y;
    float z;
    float angle;
    float elev;
    static MagVec ang[3] = {
        { 55.0f, -25.0f, 0.0f },
        { -485.0f, 15.0f, 0.0f },
        { 180.0f, -25.0f, 0.0f }
    };
    int lgt_no;

    lgt_no = 0;    // not used

    for (i = 0; i < 3; i++) {
        angle = DEG2RAD(ang[i].x);
        elev = DEG2RAD(ang[i].y);
        x = cos(elev) * sin(angle);
        y = sin(elev);
        z = cos(elev) * cos(angle);

        LGT_SetDir(game->menu_lgt[i], x, y, z);
    }
}

/*
================
game_strlower

BUG: dest gets no '\0'. The callers in game_mn3.c clear some of their names first (not checked for all)
================
*/
void game_strlower(char *dest, char *sou)
{
    int ans;

    while ((ans = *sou++) != 0) {
        if (ans >= 'A' && ans <= 'Z') {
            ans += 'a' - 'A';
        }
        *dest++ = ans;
    }
}

/*
================
game_SetMrgfileAddress
================
*/
void game_SetMrgfileAddress(void *p)
{
    mrgf_address = p;
}

/*
================
game_SetupSprite

Makes the sprites of a screen from its merge file, which has to be loaded. Types 0 and 1 are one picture; 3 and 4 have
several in one texture, and a .map with their places. -1 ends the table
================
*/
void game_SetupSprite(GameMenuSpriteData *td)
{
    int i;
    char fname[256];

    i = 0;
    while (td[i].type != -1) {
        switch (td[i].type) {
        case 0:
        case 1:
            td[i].tex = UTL_PreLoadTim2Tex("", td[i].name, 0, 0.0f, td[i].sw_alpha);
            Spr_SetSprite(td[i].tex->raster, td[i].name);
            break;
        case 3:
        case 4:
            td[i].tex = UTL_PreLoadTim2Tex("", td[i].name, 0, 0.0f, td[i].sw_alpha);
            strcpy(fname, td[i].name);
            strcat(fname, ".map");
            Spr_SetMergeSprite(td[i].tex->raster, Cdrom_GetMrgFileAdr(fname), NULL);
            break;
        case 2:
            break;
        }

        i++;
    }
}

/*
================
game_EraseSprite

Frees what game_SetupSprite has made
================
*/
void game_EraseSprite(GameMenuSpriteData *td)
{
    int i;
    char fname[256];

    i = 0;
    while (td[i].type != -1) {
        switch (td[i].type) {
        case 0:
        case 1:
            Spr_Delete(Spr_GetSprInfoByName(td[i].name));
            UTL_ReleasePreLoadTexOne(td[i].name);
            break;
        case 3:
        case 4:
            strcpy(fname, td[i].name);
            strcat(fname, ".map");
            Spr_DeleteMergeSprite(td[i].tex->raster, NULL);
            UTL_ReleasePreLoadTexOne(td[i].name);
            break;
        case 2:
            break;
        }

        i++;
    }
}

/*
================
game_PreLoadAndSetSpriteTim2Tex
================
*/
SprInfo *game_PreLoadAndSetSpriteTim2Tex(char *name, BOOL half_alpha)
{
    RwTexture *tex;

    tex = UTL_PreLoadTim2Tex("cdrom0:/", name, 0, 0.0f, half_alpha);
    return Spr_SetSprite(tex->raster, name);
}

/*
================
game_ChangeFormAnim

Starts the movement that fits the cursor on both models: forehand, backhand or serve in the chosen form. On OK, where
game_DrwExec draws neither, they stand still
================
*/
void game_ChangeFormAnim(Game *game)
{
    static char *name[13] =
            { "m036", "m043", "m078", "m087", "m161", "m159", "m162", "m164", "m160", "m166", "m165", "m163", "m181" };
    RhSkinAnimSkin *animskin;
    int sex;
    int anm_no;
    int i;
    float spd;

    sex = !PLYR_IsMaleFace(game->plyr->save.face);
    animskin = game->panm[sex].skin[0];
    RhSkinAnimStopAllAnims(animskin);
    spd = 1.0f;
    if (game->menu_csr == 0) {
        anm_no = game->menu_csr_ary[0];
    } else if (game->menu_csr == 1) {
        anm_no = game->menu_csr_ary[1] + 2;
    } else if (game->menu_csr == 2) {
        anm_no = game->menu_csr_ary[2] + 4;
        spd = 1.3f;
    } else {
        anm_no = 12;
        spd = 0.0f;
    }
    RhSkinAnimDirectStartAnim(animskin, name[anm_no], 0.0f, 100.0f, spd, 1.0f, 1, 0);

    for (i = 0; i < 2; i++) {
        RhSkinAnimAddTime(game->panm[i].skin[0], 1000.0f / 50.0f);
    }
}

/*
================
game_InitFormPlayer

Loads a man and a woman who show the forms
================
*/
void game_InitFormPlayer(Game *game)
{
    int i;

    game->panm[0].skin[0] = RhSkinAnimSkinLoad("cdrom0:/chara/agassi0.dff");
    game->panm[1].skin[0] = RhSkinAnimSkinLoad("cdrom0:/chara/hingis0.dff");
    for (i = 0; i < 2; i++) {
        RhSkinAnimFrameInitialize(game->panm[i].skin[0], game->bone_frame_ary[i]);
        UTL_DisablePreLit(game->panm[i].skin[0]->atomic, NULL);
        game_MaterialWhite(game->panm[i].skin[0]->atomic, NULL);
    }
    game_ChangeFormAnim(game);

    game_CamSetCurIdx(game, 0);
    game->cur_calg->next_alg_no = -2;
    SET_VECTOR(&game->cur_cam->p, 0.0f, 0.0f, 0.0f);
    SET_VECTOR(&game->cur_cam->r, 0.0f, 0.0f, 0.0f);

    game->chara_lgt[0] = LGT_CreateAmbient(Rwutl_GetWorld());
}

/*
================
game_TermFormPlayer
================
*/
void game_TermFormPlayer(Game *game)
{
    int i;

    LGT_Destroy(game->chara_lgt[0]);
    game->chara_lgt[0] = NULL;
    for (i = 0; i < 2; i++) {
        RhSkinAnimSkinDestroy(game->panm[i].skin[0]);
    }
}

/*
================
game_DispFormPlayer

Draws the one of the two that fits the player's face, and the racket at frame 8 of the skeleton
================
*/
void game_DispFormPlayer(Game *game)
{
    RpClump *cp;
    RwFrame *frame;
    MagMtx *mtx;
    MagVec v;
    int i;
    int lod;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int t;    // unused as well
    int alpha;    // unused as well
    void *tmp_p;    // unused as well
    RhSkinAnimSkin *skin;
    static float lgt_ang = 0.0f;    // not used
    static MagVec col[4] = {
        { 11.0f, 174.0f, 232.0f },
        { 255.0f, 128.0f, 0.0f },
        { 0.0f, 169.0f, 53.0f }
    };
    static MagVec fv[4] = {
        { 1.0f, -0.9f, 10.0f },
        { 0.9f, -0.9f, 10.0f },
        { 0.9f, -0.9f, 10.0f },
        { 0.9f, -0.9f, 10.0f }
    };

    if (game->stat < 2 || game->stat >= 100) {
        return;
    }
    Mem_SetType(-13);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDINVSRCALPHA);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *) rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *) FALSE);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *) TRUE);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *) TRUE);

    i = game->menu_csr;
    LGT_SetColor(game->chara_lgt[0], col[i].x / 255.0f, col[i].y / 255.0f, col[i].z / 255.0f);
    LGT_DisableAll();
    LGT_Enable(game->chara_lgt[0]);

    if (game_IsMaleFaceChara(game->plyr[0].save.face)) {
        i = 0;
    } else {
        i = 1;
    }
    skin = game->panm[i].skin[0];
    frame = RpAtomicGetFrame(skin->atomic);
    if (frame) {
        mtx = RwFrameGetMatrix(frame);
        if (mtx) {
            Magmtx_InitMatrix(mtx);
            Magmtx_Translate(mtx, &fv[game->menu_csr]);
            Magmtx_RotateY(mtx, -180.0f);
            RpAtomicRender(skin->atomic);
        }
    }

    cp = game->form_clump;
    frame = RpClumpGetFrame(cp);
    mtx = RwFrameGetMatrix(frame);

    *mtx = *RwFrameGetMatrix(RhSkinFrameGetFrame(skin, 8));
    SET_VECTOR(&v, 1.0f, 1.0f, 1.0f);
    RwMatrixScale(mtx, &v, rwCOMBINEPRECONCAT);
    Magmtx_RotateX(mtx, 0.0f);
    RwMatrixUpdate(mtx);
    RwFrameUpdateObjects(frame);
    RpClumpRender(cp);

    LGT_DisableAll();
    Mem_ReturnType();
}

/*
================
game_MnuCsrV

Moves menu_csr up or down between min and max, with loop from one end to the other. Returns 1 if it has moved
================
*/
int game_MnuCsrV(Game *game, int min, int max, int loop)
{
    if (IPT_menu_pad->btn_r & 0x24000) {
        if (!loop) {
            if (game->menu_csr + 1 > max) {
                return 0;
            }
        }
        if (++game->menu_csr > max) {
            game->menu_csr = min;
        }
    } else if (IPT_menu_pad->btn_r & 0x11000) {
        if (!loop) {
            if (game->menu_csr - 1 < min) {
                return 0;
            }
        }
        if (--game->menu_csr < min) {
            game->menu_csr = max;
        }
    } else {
        return 0;
    }
    game_SndPlaySystem(game, 1);
    return 1;
}

/*
================
game_MnuOption

The options. menu_csr is the line, menu_csr_ary the settings:

0  volume of the music, 0 to 5
1  0 stereo, 1 mono
2  advice, 3 change of ends, 4 power gauge, 5 scope: 0 on, 1 off
6  loads the options

Volume and sound change at once; start takes over everything and saves it

stat 0  copies the options into menu_csr_ary
     1  loads the pictures
     3  the choice
     4  sets up loading from the memory card, 5 loads
     6  sets up saving, 7 saves
     100  leaves for phase_after_exit
================
*/
void game_MnuOption(Game *game)
{
    int old;
    int old2;
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int ret;
    int d;
    int max;

    Mem_SetType2(24);

    switch (game->stat) {
    case 0:
        game->menu_csr = 0;
        game->menu_csr_ary[0] = game->option.bgm_vol;
        game->menu_csr_ary[1] = game->option.stereo_mode != 1;
        game->menu_csr_ary[2] = !game->option.advice_sw;
        game->menu_csr_ary[3] = !game->option.change_end_sw;
        game->menu_csr_ary[4] = !game->option.disp_charge_sw;
        game->menu_csr_ary[5] = !game->option.disp_scope_sw;
        game->stat++;
        // fall through
    case 1:
        game_ReadOpMrgFile();
        game_SetOpSprite(game);

        game_McInitDisp(game);

        game->disp = 1;
        game->stat++;
        // fall through
    case 2:
        game->menu_slct_ok = 1;
        game->stat++;
        // fall through
    case 3:
        old = game->menu_csr;
        if (game_MnuCsrV(game, 0, 6, 0)) {
            // nothing under this test in the release; 2001, line 662: the same
        } else if ((IPT_menu_pad->btn_e & 0xCA000) && game->menu_csr != 6) {
            d = IPT_menu_pad->btn_e & 0x48000 ? -1 : 1;
            max = game->menu_csr == 0 ? 5 : 1;
            old2 = game->menu_csr_ary[game->menu_csr];
            game->menu_csr_ary[game->menu_csr] += d;
            if (game->menu_csr_ary[game->menu_csr] < 0) {
                game->menu_csr_ary[game->menu_csr] = max;
            }
            if (game->menu_csr_ary[game->menu_csr] > max) {
                game->menu_csr_ary[game->menu_csr] = 0;
            }
            if (game->menu_csr_ary[game->menu_csr] != old2) {
                game_SndPlaySystem(game, 1);
                if (game->menu_csr == 0) {
                    game_SndSetBgmVolume(game->menu_csr_ary[game->menu_csr]);
                } else if (game->menu_csr == 1) {
                    Sound_ChangeMode(game->menu_csr_ary[1] == 0);
                }
            }
        } else if (IPT_menu_pad->btn_e & 0x40) {
            if (game->menu_csr == 6) {
                game_SndPlaySystem(game, 0);

                game->stat = 4;
            }
        } else if (IPT_menu_pad->btn_e & 0x800) {
            game_SndPlaySystem(game, 0);
            game->option.bgm_vol = game->menu_csr_ary[0];
            game->option.stereo_mode = !game->menu_csr_ary[1];
            game->option.advice_sw = !game->menu_csr_ary[2];
            game->option.change_end_sw = !game->menu_csr_ary[3];
            game->option.disp_charge_sw = !game->menu_csr_ary[4];
            game->option.disp_scope_sw = !game->menu_csr_ary[5];

            game_McInitDisp(game);

            game->stat = 6;
        } else if (IPT_menu_pad->btn_e & 0x10) {
            game_SndSetBgmVolume(game->option.bgm_vol);
            Sound_ChangeMode(game->option.stereo_mode);
            game_SndPlaySystem(game, 2);
            game->phase_after_exit = 6;
        }
        break;
    case 4:
        MemCardSetAddress(&save_bufs);
        MemCardSetLength(sizeof(save_bufs));

        game->mc.focus = FOCUS_INIT;
        game->mc.rno[0] = 0;
        Memcard_SetMode(MC_MODE_SYSLOAD);
        game->stat++;
        break;
    case 5:
        ret = game_MemCardMain(game, 1);
        FlushCache(0);
        if (ret) {
            if (ret > 0) {
                memcpy(&game->option, &save_bufs.option, sizeof(game->option));
                memcpy(&game->msc_ranking, &save_bufs.msc_ranking, sizeof(game->msc_ranking));
                memcpy(&game->shooting_ranking, &save_bufs.shooting_ranking, sizeof(game->shooting_ranking));

                game->menu_csr_ary[0] = game->option.bgm_vol;
                game->menu_csr_ary[1] = game->option.stereo_mode != 1;
                game->menu_csr_ary[2] = !game->option.advice_sw;
                game->menu_csr_ary[3] = !game->option.change_end_sw;
                game->menu_csr_ary[4] = !game->option.disp_charge_sw;
                game->menu_csr_ary[5] = !game->option.disp_scope_sw;
                game_SndSetBgmVolume(game->option.bgm_vol);
                Sound_ChangeMode(game->option.stereo_mode);
            }
            game_McUndisp();
            game->stat = 3;
        }
        break;
    case 6:
        MemCardSetAddress(&save_bufs);
        MemCardSetLength(sizeof(save_bufs));

        memcpy(&save_bufs.option, &game->option, sizeof(save_bufs.option));
        memcpy(&save_bufs.msc_ranking, &game->msc_ranking, sizeof(save_bufs.msc_ranking));
        memcpy(&save_bufs.shooting_ranking, &game->shooting_ranking, sizeof(save_bufs.shooting_ranking));

        game->mc.focus = FOCUS_INIT;
        game->mc.rno[0] = 0;
        Memcard_SetMode(MC_MODE_SYSSAVE);
        game->stat++;
        break;
    case 7:
        ret = game_MemCardMain(game, 0);
        FlushCache(0);
        if (ret > 0) {
            game->phase_after_exit = 6;
        } else if (ret == -2) {
            game->phase_after_exit = 6;
        } else if (ret < 0) {
            game->stat = 6;
        }
        break;
    case 100:
        game_McTermDisp(game);

        game_DeleteOpSprite();
        game->next_phase = game->phase_after_exit;
    }
    if (game->phase_after_exit >= 0 && game->stat < 100) {
        game->stat = 100;
        game->disp = 0;
    }

    if (game->disp) {
        game_DispOpSprite(game);
    }
    Mem_ReturnType2();
}

static Ptype_LocalWork ptlocalwork;
static Ptype_LocalWork *ptlw = &ptlocalwork;    // not used

GameMenuSpriteData ptype_sprdata[] = {
    { 4, "pt_sp01", NULL, 1 },
    { 4, "pt_sp02", NULL, 1 },
    { 4, "pt_sp03", NULL, 1 },
    { -1, "", NULL, 1 }
};

/*
================
game_ReadPtypeMrgFile
================
*/
void game_ReadPtypeMrgFile(void)
{
    int i;
    char filename[255];

    for (i = 0; i < 10000; i++) {
        if (!Sound_IsCdReading()) {
            break;
        }
    }
    strcpy(filename, GAME_menu_dir);
    strcat(filename, "ptype.mrg");
    Cdrom_ReadMrgFile(filename, 0x100000);
    mrgf_address = Cdrom_GetMrgFileTopAdr();

    memset(&ptlocalwork, 0, sizeof(ptlocalwork));
}

/*
================
game_SetPtypeSprite
================
*/
void game_SetPtypeSprite(Game *game)
{
    int gid;

    game_SetupSprite(ptype_sprdata);

    Layout_Init();
    gid = Layout_SetData(Cdrom_GetMrgFileAdr("pt_lay.lbn"), "pt_lay0");
    Layout_SetDisp(gid);
}

/*
================
game_DeletePtypeSprite
================
*/
void game_DeletePtypeSprite(void)
{
    game_EraseSprite(ptype_sprdata);
    Layout_TermData();

    Cdrom_ReleaseMrgFile();
}

/*
================
game_MnuPltpSlct

How a new player gets their style: line 0 goes to the test (phase 17), 1 to 4 choose save.type directly
================
*/
void game_MnuPltpSlct(Game *game)
{
    int old;
    int i;
    PLYR_SAVE *save;
    char name[128];
    LayObj *lay;
    static int fid;    // not used
    static int pno[5] = { 5, 1, 2, 3, 4 };

    Mem_SetType2(28);
    save = &game->plyr[0].save;

    switch (game->stat) {
    case 0:
        game->menu_csr_ary[0] = 0;

        game_ReadPtypeMrgFile();

        game->stat++;
        // fall through
    case 1:
        game_SetPtypeSprite(game);
        game->disp = 1;
        game->menu_slct_ok = 1;
        game->stat++;
        break;
    case 2:
        old = game->menu_csr_ary[0];
        if (IPT_menu_pad->btn_e & 0x11000) {
            game->menu_csr_ary[0] = MAX(0, game->menu_csr_ary[0] - 1);
        } else if (IPT_menu_pad->btn_e & 0x24000) {
            game->menu_csr_ary[0] = MIN(4, game->menu_csr_ary[0] + 1);
        } else if (IPT_menu_pad->btn_e & 0x840) {
            game_SndPlaySystem(game, 0);

            if (game->menu_csr_ary[0]) {
                save->type = game->menu_csr_ary[0] - 1;
                game->phase_after_exit = 20;
            } else {
                game->phase_after_exit = 17;
            }
        } else if (IPT_menu_pad->btn_e & 0x10) {
            game_SndPlaySystem(game, 2);
            game->phase_after_exit = 16;
        }

        if (old != game->menu_csr_ary[0]) {
            game_SndPlaySystem(game, 1);
        }

        for (i = 0; i < 5; i++) {
            lay = Layout_GetLayObj("pt_lay2", i);
            sprintf(name, "m%02da", pno[i]);
            Layout_ChangeLayout_Parts(lay, name);
        }
        lay = Layout_GetLayObj("pt_lay2", game->menu_csr_ary[0]);
        sprintf(name, "m%02db", pno[game->menu_csr_ary[0]]);
        Layout_ChangeLayout_Parts(lay, name);

        lay = Layout_GetLayObj("pt_lay3", 2);
        sprintf(name, "hm%02d_1", pno[game->menu_csr_ary[0]]);
        Layout_ChangeLayout_Parts(lay, name);

        if (game->phase_after_exit >= 0) {
            game->stat = 100;
        }
        break;
    case 100:
        if (game->exit_timer++ < 20) {
            break;
        }
        game->disp = 0;

        game_DeletePtypeSprite();
        game->next_phase = game->phase_after_exit;
        break;
    }

    Mem_ReturnType2();
}

/*
================
game_MnuNtnltySlct

A new player's nationality: 24 flags, 8 in a row
================
*/
void game_MnuNtnltySlct(Game *game)
{
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int n;
    int btn_e;
    int btn_r;

    Mem_SetType2(30);

    btn_e = IPT_menu_pad->btn_e;
    btn_r = IPT_menu_pad->btn_r;

    switch (game->stat) {
    case 0:
        game->menu_csr = game->plyr[0].save.nationality;

        game_ReadNaMrgFile();
        game_SetNaSprite(game);
        game->stat++;
        // fall through
    case 1:
        game->stat++;
        // fall through
    case 2:
        if (game->enter_timer++ >= 20) {
            game->menu_slct_ok = 1;
            game->stat++;
            game->disp = 1;
        }
        break;
    case 3:
        if (btn_r & 0xFF000) {
            game_SndPlaySystem(game, 1);
            n = 24;
            if (btn_r & 0x11000) {
                game->menu_csr -= 8;
                if (game->menu_csr < 0) {
                    game->menu_csr += n;
                }
            } else if (btn_r & 0x24000) {
                game->menu_csr += 8;
                if (game->menu_csr >= n) {
                    game->menu_csr -= n;
                }
            } else if (btn_r & 0x48000) {
                if (game->menu_csr % 8 == 0) {
                    game->menu_csr += 7;
                } else {
                    game->menu_csr--;
                }
            } else if (btn_r & 0x82000) {
                if (game->menu_csr % 8 == 7) {
                    game->menu_csr -= 7;
                } else {
                    game->menu_csr++;
                }
            }
        } else if (btn_e & 0x850) {
            if (btn_e & 0x10) {
                game_SndPlaySystem(game, 2);
                game->phase_after_exit = 20;
            } else {
                game_SndPlaySystem(game, 0);
                game->plyr[0].save.nationality = game->menu_csr;
                game->phase_after_exit = 22;
            }
            game->stat = 100;
        }
        break;
    case 100:
        if (game->exit_timer++ < 25) {
            break;
        }

        game_DeleteNaSprite();
        game->disp = 0;
        game->next_phase = game->phase_after_exit;
        break;
    }

    if (game->disp) {
        game_DispNaSprite(game);
    }
    Mem_ReturnType2();
}

/*
================
game_MnuFormSlct

A new player's strokes, and the last step in making them. menu_csr is the line: 0 forehand and 1 backhand with 2 forms each,
2 serve with 8, 3 OK

stat 0  loads the pictures and the models
     3  the choice
     4  sets up the new player and the world tour, and saving
     5  saves. Goes on without, if the user doesn't want to
     100  leaves for phase_after_exit
================
*/
void game_MnuFormSlct(Game *game)
{
    int old;
    int old2;
    int i;
    int num;
    int csr;
    int ret;
    PLYR_SAVE *save;
    static char alpha_str[2] = "a";

    Mem_SetType2(31);

    save = &game->plyr[0].save;
    switch (game->stat) {
    case 0:
        game_ReadFmMrgFile();
        game_SetFmSprite(game);

        game_McInitDisp(game);

        game->menu_csr = 0;
        game->menu_csr_ary[0] = save->fore_type;
        game->menu_csr_ary[1] = save->back_type;
        game->menu_csr_ary[2] = save->service_form;
        game_InitFormPlayer(game);
        game->disp = 1;
        game->stat++;
        // fall through
    case 1:
        game->disp = 1;
        game->stat++;
        // fall through
    case 2:
        if (game->enter_timer++ >= 20) {
            i = game->menu_csr + 8;
            game->menu_slct_ok = 1;
            game->stat++;
        }
        break;
    case 3:
        csr = game->menu_csr;
        old = csr;
        old2 = game->menu_csr_ary[csr];
        num = game->menu_csr == 2 ? 8 : 2;
        if (game->menu_csr == 3) {
            if (IPT_menu_pad->btn_e & 0x840) {
                game_SndPlaySystem(game, 0);
                save->fore_type = game->menu_csr_ary[0];
                save->back_type = game->menu_csr_ary[1];
                save->service_form = game->menu_csr_ary[2];
                game->phase_after_exit = 15;
            }
        } else {
            if (IPT_menu_pad->btn_r & 0x48000) {
                game_SndPlaySystem(game, 1);
                game->menu_csr_ary[csr] = (game->menu_csr_ary[csr] + num - 1) % num;
            } else if (IPT_menu_pad->btn_r & 0x82000) {
                game_SndPlaySystem(game, 1);
                game->menu_csr_ary[csr] = (game->menu_csr_ary[csr] + 1) % num;
            }
            if (IPT_menu_pad->btn_r & 0xCA000) {
                alpha_str[0] = game->menu_csr_ary[game->menu_csr] + 'a';
            }
        }
        if (IPT_menu_pad->btn_e & 0x10) {
            game_SndPlaySystem(game, 2);
            game->phase_after_exit = 21;
            game->stat = 100;
            game->disp = 0;
            break;
        } else if (IPT_menu_pad->btn_r & 0x11000) {
            game->menu_csr = MAX(0, game->menu_csr - 1);
        } else if (IPT_menu_pad->btn_r & 0x24000) {
            game->menu_csr = MIN(3, game->menu_csr + 1);
        } else if ((IPT_menu_pad->btn_e & 0x800) && game->menu_csr < 3) {
            game_SndPlaySystem(game, 1);
            game->menu_csr = 3;
        }
        if (old != game->menu_csr) {
            i = game->menu_csr + 8;
            game_ChangeFormAnim(game);
            game_SndPlaySystem(game, 1);
        } else if (old2 != game->menu_csr_ary[game->menu_csr]) {
            game_ChangeFormAnim(game);
        }
        if (game->phase_after_exit >= 0) {
            game->stat++;
        } else {
            for (i = 0; i < 2; i++) {
                RhSkinAnimAddTime(game->panm[i].skin[0], 1000.0f / 50.0f);
            }
        }
        break;
    case 4:
        game_SetNewCharaParam(game);
        game_InitWorldTour(game);

        Memcard_SetMode(MC_MODE_SAVE);

        memcpy(&save_buf.plyr, &game->plyr[0].save, sizeof(save_buf.plyr));
        memcpy(&save_buf.wt, &game->wt, sizeof(save_buf.wt));
        MemCardSetAddress(&save_buf);
        MemCardSetLength(sizeof(save_buf));

        game->mc.focus = FOCUS_INIT;
        game->mc.rno[0] = 0;
        game->stat++;
        break;
    case 5:
        ret = game_MemCardMain(game, 0);
        FlushCache(0);
        if (ret < 0) {
            game->stat = 100;
            game->disp = 0;
        } else if (ret > 0) {
            game->stat = 100;
            game->disp = 0;
        }
        break;
    case 100:
        game_DeleteFmSprite(game);
        game_TermFormPlayer(game);

        game_McTermDisp(game);

        game->next_phase = game->phase_after_exit;
        break;
    }
    if (game->disp) {
        game_DispFmSprite(game);
    }
    Mem_ReturnType2();
}

static Title_LocalWork tlocalwork;
static Title_LocalWork *tlw = &tlocalwork;

GameMenuSpriteData title_sprdata[] = {
    { 1, "ttl_bg01", NULL, 1 },
    { 1, "ttl_bg02", NULL, 1 },
    { 4, "ttl_sp", NULL, 1 },
    { -1, "", NULL, 1 }
};

/*
================
game_ReadTitleMrgFile
================
*/
void game_ReadTitleMrgFile(void)
{
    int i;
    char filename[255];

    for (i = 0; i < 10000; i++) {
        if (!Sound_IsCdReading()) {
            break;
        }
    }
    strcpy(filename, game_GetDirFileName("ttl.mrg"));
    Cdrom_ReadMrgFile(filename, 0x100000);

    mrgf_address = Cdrom_GetMrgFileTopAdr();
    memset(&tlocalwork, 0, sizeof(tlocalwork));
}

/*
================
game_SetTitleSprite
================
*/
void game_SetTitleSprite(void)
{
    int gid;

    game_SetupSprite(title_sprdata);

    Layout_Init();
    gid = Layout_SetData(Cdrom_GetMrgFileAdr("ttl_lay.lbn"), "ttl_lay0");
    Layout_SetDisp(gid);

    Cdrom_ReleaseMrgFile2();
}

/*
================
game_MoveTitleSprite

Fades the title in (rno[0]) and lets "press start" pulse (rno[1])
================
*/
void game_MoveTitleSprite(Game *game)
{
    static int alpha_up[54] = {
        0, 8, 16, 24, 32, 40, 48, 56, 64, 72, 80, 88, 96, 104, 112, 120, 128, 136, 144, 152, 160, 168, 176, 184,
        192, 200, 208, 216, 224, 232, 240, 244, 248, 252, 255, 255, 255, 240, 224, 208, 192, 176, 160, 144, 128,
        112, 96, 80, 64, 48, 32, 16, 0, -1
    };
    MagCol col;

    switch (tlw->rno[0]) {
    case 0:
        tlw->fade = 0;
        tlw->rno[0]++;
        // fall through
    case 1:
        col.red = col.blue = col.green = 255;
        col.alpha = tlw->fade;
        Layout_ChangeParts_Col(Layout_GetLayObj("ttl_lay1", 0), col);
        Layout_ChangeParts_Col(Layout_GetLayObj("ttl_lay1", 1), col);
        tlw->fade += 9;
        if (tlw->fade >= 256) {
            tlw->rno[0]++;
        }
        break;
    case 2:
        if (game->stat == 100) {
            tlw->fade = 255;
            tlw->rno[0] = 3;
        }
        break;
    case 3:
        break;
    }

    switch (tlw->rno[1]) {
    case 0:
        tlw->rno[2] = 0;
        tlw->rno[1]++;
        // fall through
    case 1:
        tlw->press = alpha_up[tlw->rno[2]++];
        if (alpha_up[tlw->rno[2]] == -1) {
            tlw->rno[2] = 0;
        }
        if (game->stat == 100) {
            tlw->rno[1] = 2;
        }
        break;
    case 2:
        tlw->press = 255;
        break;
    }
    col.red = col.blue = col.green = 255;
    col.alpha = tlw->press;
    Layout_ChangeParts_Col(Layout_GetLayObj_NN("ttl_lay2", "p_start", 0), col);
}

/*
================
game_DeleteTitleSprite
================
*/
void game_DeleteTitleSprite(void)
{
    Cdrom_SetMrgFileAdr(mrgf_address);

    game_EraseSprite(title_sprdata);
    Layout_TermData();

    Cdrom_ReleaseMrgFile();
}

static Name_LocalWork nlocalwork;
static Name_LocalWork *nlw = &nlocalwork;

GameMenuSpriteData name_sprdata[] = {
    { 4, "nam_sp01", NULL, 1 },
    { 4, "alpha_l", NULL, 1 },
    { 4, "alpha_s", NULL, 1 },
    { -1, "", NULL, 1 }
};

static char lmatrix[4][8] = {
    { 0, 1, 2, 3, 4, 5, 6, 7 },
    { 8, 9, 10, 11, 12, 13, 14, 15 },
    { 16, 17, 18, 19, 20, 21, 22, 23 },
    { 24, 25, 26, 27, 28, 29, 29, 29 }
};

static char *sname[] = {
    "s_a", "s_b", "s_c", "s_d", "s_e", "s_f", "s_g", "s_h", "s_i", "s_j", "s_k", "s_l", "s_m", "s_n", "s_o", "s_p",
    "s_q", "s_r", "s_s", "s_t", "s_u", "s_v", "s_w", "s_x", "s_y", "s_z", "s_priod", "s_hyphen"
};

static char *lname[] = {
    "l_a", "l_b", "l_c", "l_d", "l_e", "l_f", "l_g", "l_h", "l_i", "l_j", "l_k", "l_l", "l_m", "l_n", "l_o", "l_p",
    "l_q", "l_r", "l_s", "l_t", "l_u", "l_v", "l_w", "l_x", "l_y", "l_z", "l_priod", "l_hyphen", "l_arrowl",
    "ok_a"
};

/*
================
game_ReadNameMrgFile
================
*/
void game_ReadNameMrgFile(void)
{
    int i;
    char filename[255];

    for (i = 0; i < 10000; i++) {
        if (!Sound_IsCdReading()) {
            break;
        }
    }
    strcpy(filename, GAME_menu_dir);
    strcat(filename, "nam.mrg");
    Cdrom_ReadMrgFile(filename, 0x100000);
    mrgf_address = Cdrom_GetMrgFileTopAdr();

    memset(&nlocalwork, 0, sizeof(nlocalwork));
}

/*
================
game_SetNameSprite
================
*/
void game_SetNameSprite(Game *game)
{
    int gid;

    game_SetupSprite(name_sprdata);

    Layout_Init();
    gid = Layout_SetData(Cdrom_GetMrgFileAdr("nam_lay.lbn"), "na_lay0");
    Layout_SetDisp(gid);
}

/*
================
game_ControlNameSprite

Draws the keyboard with the chosen key lit up, and the name so far with the cursor behind it
================
*/
void game_ControlNameSprite(Game *game)
{
    static MagCol scol;
    MagCol col;
    char pname[256];    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int i;
    int j;
    LayObj *parent;

    col.red = col.blue = col.green = 96;
    col.alpha = 255;
    for (j = 0; j < 4; j++) {
        for (i = 0; i < 8; i++) {
            if (lmatrix[j][i] != 29) {
                Layout_ChangeParts_Col(Layout_GetLayObj_NN("na_lay3", lname[lmatrix[j][i]], 0), col);
            }
        }
    }
    parent = Layout_GetLayObj_NN("na_lay0", "na_lay3", 0);
    Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, 29), "ok_a");

    scol.red = scol.blue = scol.green = 255;
    scol.alpha += 6.0f;    // a byte: it starts again behind 255. 2001 has a test for that which can't hold; it would set 80

    if (lmatrix[nlw->y][nlw->x] != 29) {
        Layout_ChangeParts_Col(Layout_GetLayObj_NN("na_lay3", lname[lmatrix[nlw->y][nlw->x]], 0), scol);
    } else {
        parent = Layout_GetLayObj_NN("na_lay0", "na_lay3", 0);
        Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, 29), "ok_b");
    }

    if (nlw->name_cnt >= 0) {
        for (i = 0; i < nlw->name_cnt; i++) {
            Layout_ChangeLayout_Parts(Layout_GetLayObj("na_lay2", i + 1), sname[nlw->name[i]]);
            Layout_SetDisp_Parts(Layout_GetLayObj("na_lay2", i + 1), 1);
        }

        for (i = nlw->name_cnt; i < 13; i++) {
            Layout_SetDisp_Parts(Layout_GetLayObj("na_lay2", i + 1), 0);
            Layout_SetDisp_Parts(Layout_GetLayObj("na_lay2", i + 14), 0);
        }

        if (nlw->name_cnt < 13) {
            int ans;

            ans = nlw->name_cnt + 14;
            Layout_ChangeLayout_Parts(Layout_GetLayObj("na_lay2", ans), "cur");
            Layout_SetDisp_Parts(Layout_GetLayObj("na_lay2", ans), 1);
        }
    }
}

/*
================
game_DeleteNameSprite
================
*/
void game_DeleteNameSprite(void)
{
    game_EraseSprite(name_sprdata);
    Layout_TermData();

    Cdrom_ReleaseMrgFile();
}

/*
================
game_MnuNameEntry

A new player's name, up to 13 letters from an on-screen keyboard. Keys 0 to 25 are the letters, 26 '.', 27 '-', 28 takes back
the last one, and 29 is OK, three places wide

BUG: the '\0' is written to nlw->name, not to save->name. Who comes back from the next screen and enters a shorter name
keeps the end of the longer one
================
*/
void game_MnuNameEntry(Game *game)
{
    PLYR_SAVE *save;
    int i;
    int btn_r;
    int tmp;

    Mem_SetType2(25);

    save = &game->plyr[0].save;
    switch (game->stat) {
    case 0:
        Layout_Init();
        memset(nlw, 0, sizeof(*nlw));
        nlw->x = nlw->y = 0;

        game_ReadNameMrgFile();

        game_SetNameSprite(game);
        game->disp = 1;
        game->stat++;
        break;
    case 1:
        btn_r = IPT_menu_pad->btn_r;

        if (btn_r & 0x48000) {
            tmp = lmatrix[nlw->y][nlw->x];
            nlw->x--;
            if (nlw->x < 0) {
                nlw->x = 7;
            }
            if (nlw->y == 3) {
                if (tmp == lmatrix[nlw->y][nlw->x]) {
                    nlw->x = 4;
                }
            }
            game_SndPlaySystem(game, 1);
        }
        if (btn_r & 0x82000) {
            tmp = lmatrix[nlw->y][nlw->x];
            nlw->x++;
            if (nlw->x >= 8) {
                nlw->x = 0;
            }
            if (nlw->y == 3) {
                if (tmp == lmatrix[nlw->y][nlw->x]) {
                    nlw->x = 0;
                }
            }
            game_SndPlaySystem(game, 1);
        }
        if (btn_r & 0x11000) {
            nlw->y--;
            if (nlw->y < 0) {
                nlw->y = 3;
            }
            game_SndPlaySystem(game, 1);
        }
        if (btn_r & 0x24000) {
            nlw->y++;
            if (nlw->y >= 4) {
                nlw->y = 0;
            }
            game_SndPlaySystem(game, 1);
        }

        if (btn_r & 0x800) {
            game_SndPlaySystem(game, 1);
            nlw->x = 7;
            nlw->y = 3;
        }

        if (btn_r & 0x40) {
            if (lmatrix[nlw->y][nlw->x] == 29) {
                if (nlw->name_cnt == 0) {
                    game_SndPlaySystem(game, 2);
                } else {
                    game_SndPlaySystem(game, 0);
                    for (i = 0; i < nlw->name_cnt; i++) {
                        if (nlw->name[i] == 26) {
                            save->name[i] = '.';
                            continue;
                        }
                        if (nlw->name[i] == 27) {
                            save->name[i] = '-';
                            continue;
                        }
                        save->name[i] = nlw->name[i] + 65;
                    }
                    nlw->name[i] = '\0';
                    game->phase_after_exit = 19;
                    game->stat++;
                }
            } else {
                tmp = lmatrix[nlw->y][nlw->x];
                switch (tmp) {
                case 28:
                    nlw->name_cnt--;
                    if (nlw->name_cnt < 0) {
                        nlw->name_cnt = 0;
                        game_SndPlaySystem(game, 2);
                    } else {
                        game_SndPlaySystem(game, 0);
                    }
                    break;
                case 29:
                    game_SndPlaySystem(game, 0);
                    break;
                default:
                    game_SndPlaySystem(game, 0);
                    nlw->name[nlw->name_cnt] = tmp;
                    nlw->name_cnt++;
                    if (nlw->name_cnt >= 13) {
                        nlw->name_cnt = 13;
                        nlw->x = 7;
                        nlw->y = 3;
                    }
                    break;
                }
            }
        }

        if (btn_r & 0x10) {
            nlw->name_cnt--;
            if (nlw->name_cnt < 0) {
                game->phase_after_exit = 12;
                game->stat++;
            }
            game_SndPlaySystem(game, 2);
        }
        break;
    case 2:
        if (game->phase_after_exit >= 0) {
            game->stat = 3;
        }
        break;
    case 3:
        game->disp = 0;

        game_DeleteNameSprite();
        game->next_phase = game->phase_after_exit;
        break;
    }

    if (game->disp) {
        game_ControlNameSprite(game);
    }
    Mem_ReturnType2();
}

static GameMenuSpriteData court_sprdata[] = {
    { 4, "co_sp01", NULL, 1 },
    { 4, "co_sp02", NULL, 1 },
    { 4, "co_sp03", NULL, 1 },
    { 4, "co_sp04", NULL, 1 },
    { 4, "co_sp05", NULL, 1 },
    { -1, "", NULL, 1 }
};

static int court_no[] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10 };

/*
================
game_GetCourtSelType

Returns the number of the picture of the chosen court: 11 while it is locked
================
*/
int game_GetCourtSelType(Game *game)
{
    if (!game->option.court_sw[game->cort.type]) {
        return 11;
    }
    return court_no[game->cort.type];
}

/*
================
game_ReadCourtMrgFile
================
*/
void game_ReadCourtMrgFile(void)
{
    int i;
    char filename[255];

    for (i = 0; i < 10000; i++) {
        if (!Sound_IsCdReading()) {
            break;
        }
    }
    strcpy(filename, GAME_menu_dir);
    strcat(filename, "court.mrg");
    Cdrom_ReadMrgFile(filename, 0x100000);
    mrgf_address = Cdrom_GetMrgFileTopAdr();
}

/*
================
game_SetCourtSprite
================
*/
void game_SetCourtSprite(Game *game)
{
    int gid;

    game_SetupSprite(court_sprdata);

    Layout_Init();
    gid = Layout_SetData(Cdrom_GetMrgFileAdr("co_lay.lbn"), "co_lay0");
    Layout_SetDisp(gid);
}

/*
================
game_DispCourtSprite

The chosen court: its picture, surface, indoors or outdoors, time of day and help text, and the arrows, dark at the ends
================
*/
void game_DispCourtSprite(Game *game)
{
    char name[128];
    LayObj *parent;
    LayObj *lay;
    static MagCol col_on = { 255, 255, 255, 255 };
    static MagCol col_off = { 64, 64, 64, 255 };
    int surface;

    lay = Layout_GetLayObj("co_lay2", 1);
    sprintf(name, "i_co%02d", game_GetCourtSelType(game));
    Layout_ChangeLayout_Parts(lay, name);

    parent = Layout_GetLayObj("co_lay3", 2);
    lay = Layout_GetLayObj_P(parent, 0);
    switch (CORT_GetSurface(game->cort.type)) {
    case 0:
        surface = 1;
        break;
    case 1:
        surface = 2;
        break;
    case 2:
        surface = 3;
        break;
    case 3:
        surface = 4;
        break;
    case 4:
        surface = 10;
        break;
    }
    sprintf(name, "sp_t%02d", surface);
    Layout_ChangeLayout_Parts(lay, name);

    parent = Layout_GetLayObj("co_lay3", 3);
    lay = Layout_GetLayObj_P(parent, 0);

    switch (CORT_IsOutdoor(game->cort.type)) {
    case 0:
        sprintf(name, "sp_t05");
        break;
    case 1:
        sprintf(name, "sp_t06");
        break;
    }
    Layout_ChangeLayout_Parts(lay, name);

    parent = Layout_GetLayObj("co_lay3", 4);
    lay = Layout_GetLayObj_P(parent, 0);
    switch (CORT_GetCortTime(game->cort.type)) {
    case 0:
        sprintf(name, "sp_t07");
        break;
    case 1:
        sprintf(name, "sp_t08");
        break;
    case 2:
        sprintf(name, "sp_t09");
        break;
    }
    Layout_ChangeLayout_Parts(lay, name);

    lay = Layout_GetLayObj("co_lay3", 5);
    sprintf(name, "hm%02d", game_GetCourtSelType(game));
    Layout_ChangeLayout_Parts(lay, name);

    lay = Layout_GetLayObj_NN("co_lay2", "ya_l", 0);
    if (game->cort.type == 0) {
        Layout_ChangeParts_Col(lay, col_off);
    } else {
        Layout_ChangeParts_Col(lay, col_on);
    }
    lay = Layout_GetLayObj_NN("co_lay2", "ya_r", 0);
    if (game->cort.type == 9) {
        Layout_ChangeParts_Col(lay, col_off);
    } else {
        Layout_ChangeParts_Col(lay, col_on);
    }
}

/*
================
game_DeleteCourtSprite
================
*/
void game_DeleteCourtSprite(void)
{
    game_EraseSprite(court_sprdata);
    Layout_TermData();

    Cdrom_ReleaseMrgFile();
}

GameMenuSpriteData ex1_sprdata[] = {
    { 1, "e1_bg01", NULL, 1 },
    { 1, "e1_bg02", NULL, 1 },
    { 4, "e1_sp01", NULL, 1 },
    { 4, "e1_sp02", NULL, 1 },
    { -1, "", NULL, 1 }
};

/*
================
game_ReadEx1MrgFile
================
*/
void game_ReadEx1MrgFile(void)
{
    int i;
    char filename[255];

    for (i = 0; i < 10000; i++) {
        if (!Sound_IsCdReading()) {
            break;
        }
    }
    strcpy(filename, GAME_menu_dir);
    strcat(filename, "ex_sel1.mrg");
    Cdrom_ReadMrgFile(filename, 0x100000);
    mrgf_address = Cdrom_GetMrgFileTopAdr();
}

/*
================
game_SetEx1Sprite
================
*/
void game_SetEx1Sprite(Game *game)
{
    int gid;

    game_SetupSprite(ex1_sprdata);

    Layout_Init();
    gid = Layout_SetData(Cdrom_GetMrgFileAdr("e1_lay.lbn"), "e1_lay0");
    Layout_SetDisp(gid);
}

/*
================
game_DispEx1Sprite

Singles or doubles
================
*/
void game_DispEx1Sprite(Game *game)
{
    LayObj *lay;

    switch (game->is_singles) {
    case 1:
        lay = Layout_GetLayObj("e1_lay2", 0);
        Layout_ChangeLayout_Parts(lay, "mn01b");
        lay = Layout_GetLayObj("e1_lay2", 1);
        Layout_ChangeLayout_Parts(lay, "mn02a");

        lay = Layout_GetLayObj("e1_lay3", 2);
        Layout_ChangeLayout_Parts(lay, "hm01_1");
        break;
    case 0:
        lay = Layout_GetLayObj("e1_lay2", 0);
        Layout_ChangeLayout_Parts(lay, "mn01a");
        lay = Layout_GetLayObj("e1_lay2", 1);
        Layout_ChangeLayout_Parts(lay, "mn02b");

        lay = Layout_GetLayObj("e1_lay3", 2);
        Layout_ChangeLayout_Parts(lay, "hm02_1");
        break;
    }
}

/*
================
game_DeleteEx1Sprite
================
*/
void game_DeleteEx1Sprite(void)
{
    game_EraseSprite(ex1_sprdata);
    Layout_TermData();

    Cdrom_ReleaseMrgFile();
}

GameMenuSpriteData ex2_sprdata[] = {
    { 4, "e2_sp01", NULL, 1 },
    { 4, "e2_sp02", NULL, 1 },
    { -1, "", NULL, 1 }
};

/*
================
game_ReadEx2MrgFile
================
*/
void game_ReadEx2MrgFile(void)
{
    int i;
    char filename[255];

    for (i = 0; i < 10000; i++) {
        if (!Sound_IsCdReading()) {
            break;
        }
    }
    strcpy(filename, GAME_menu_dir);
    strcat(filename, "ex_sel2.mrg");
    Cdrom_ReadMrgFile(filename, 0x100000);
    mrgf_address = Cdrom_GetMrgFileTopAdr();
}

/*
================
game_SetEx2Sprite
================
*/
void game_SetEx2Sprite(Game *game)
{
    int gid;

    game_SetupSprite(ex2_sprdata);

    Layout_Init();
    gid = Layout_SetData(Cdrom_GetMrgFileAdr("e2_lay.lbn"), "e2_lay0");
    Layout_SetDisp(gid);
}

/*
================
game_DispEx2Sprite

Who plays whom: the three choices for singles or the six for doubles, by plyr_ptn
================
*/
void game_DispEx2Sprite(Game *game)
{
    LayObj *parent;
    LayObj *lay;
    int i;
    char str[128];

    lay = Layout_GetLayObj("e2_lay0", 1);
    lay->disp = 1;

    switch (game->is_singles) {
    case 1:
        Layout_ChangeLayout_Parts(lay, "mode_s");
        for (i = 5; i < 11; i++) {
            lay = Layout_GetLayObj("e2_lay0", i);
            lay->disp = 0;
        }
        break;
    case 0:
        Layout_ChangeLayout_Parts(lay, "mode_d");
        for (i = 2; i < 5; i++) {
            lay = Layout_GetLayObj("e2_lay0", i);
            lay->disp = 0;
        }
        break;
    }

    for (i = 2; i < 11; i++) {
        parent = Layout_GetLayObj("e2_lay0", i);
        lay = Layout_GetLayObj_P(parent, 0);
        Layout_ChangeLayout_Parts(lay, "mn_a");
    }

    parent = Layout_GetLayObj("e2_lay0", game->plyr_ptn + 2);
    lay = Layout_GetLayObj_P(parent, 0);
    Layout_ChangeLayout_Parts(lay, "mn_b");

    lay = Layout_GetLayObj("e2_lay4", 2);
    sprintf(str, "hm%02d_1", game->plyr_ptn + 1);
    Layout_ChangeLayout_Parts(lay, str);
    lay->disp = 1;
}

/*
================
game_DeleteEx2Sprite
================
*/
void game_DeleteEx2Sprite(void)
{
    game_EraseSprite(ex2_sprdata);
    Layout_TermData();

    Cdrom_ReleaseMrgFile();
}

GameMenuSpriteData se_sprdata[] = {
    { 4, "se_sp01", NULL, 1 },
    { 4, "se_sp02", NULL, 1 },
    { 4, "se_sp03", NULL, 1 },
    { -1, "", NULL, 1 }
};

/*
================
game_ReadSeMrgFile
================
*/
void game_ReadSeMrgFile(void)
{
    int i;
    char filename[255];

    for (i = 0; i < 10000; i++) {
        if (!Sound_IsCdReading()) {
            break;
        }
    }
    strcpy(filename, GAME_menu_dir);
    strcat(filename, "setsel.mrg");
    Cdrom_ReadMrgFile(filename, 0x100000);
    mrgf_address = Cdrom_GetMrgFileTopAdr();
}

/*
================
game_SetSeSprite
================
*/
void game_SetSeSprite(Game *game)
{
    int gid;

    game_SetupSprite(se_sprdata);

    Layout_Init();
    gid = Layout_SetData(Cdrom_GetMrgFileAdr("se_lay.lbn"), "se_lay0");
    Layout_SetDisp(gid);
}

/*
================
game_DispSeSprite

The length of the match: set_compo in stat 1, then the number of sets in stat 2
================
*/
void game_DispSeSprite(Game *game)
{
    LayObj *lay;
    int i;
    int help;
    char str[128];

    switch (game->stat) {
    case 0:
        break;
    case 1:
        for (i = 0; i < 3; i++) {
            lay = Layout_GetLayObj("se_lay2", i + 1);
            sprintf(str, "mn%02da", i + 1);
            Layout_ChangeLayout_Parts(lay, str);
        }

        for (i = 0; i < 3; i++) {
            lay = Layout_GetLayObj("se_lay3", i + 1);
            sprintf(str, "mn%02da", i + 4);
            Layout_ChangeLayout_Parts(lay, str);
        }

        lay = Layout_GetLayObj("se_lay2", game->score.set_compo + 1);
        sprintf(str, "mn%02db", game->score.set_compo + 1);
        Layout_ChangeLayout_Parts(lay, str);

        help = game->score.set_compo + 1;
        break;
    case 2:
        for (i = 0; i < 3; i++) {
            lay = Layout_GetLayObj("se_lay3", i + 1);
            sprintf(str, "mn%02da", i + 4);
            Layout_ChangeLayout_Parts(lay, str);
        }

        switch (game->score.total_set) {
        case 1:
            lay = Layout_GetLayObj("se_lay3", 1);
            Layout_ChangeLayout_Parts(lay, "mn04b");
            help = 4;
            break;
        case 3:
            lay = Layout_GetLayObj("se_lay3", 2);
            Layout_ChangeLayout_Parts(lay, "mn05b");
            help = 5;
            break;
        case 5:
            lay = Layout_GetLayObj("se_lay3", 3);
            Layout_ChangeLayout_Parts(lay, "mn06b");
            help = 6;
            break;
        }
        break;
    case 100:
        break;
    }

    lay = Layout_GetLayObj("se_lay4", 2);
    sprintf(str, "hm%02d_1", help);
    Layout_ChangeLayout_Parts(lay, str);
}

/*
================
game_DeleteSeSprite
================
*/
void game_DeleteSeSprite(void)
{
    game_EraseSprite(se_sprdata);
    Layout_TermData();

    Cdrom_ReleaseMrgFile();
}

GameMenuSpriteData na_sprdata[] = {
    { 4, "nt_sp01", NULL, 1 },
    { 4, "flag", NULL, 1 },
    { 4, "nation", NULL, 1 },
    { -1, "", NULL, 1 }
};

static int nation_tbl[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23 };

/*
================
game_ReadNaMrgFile
================
*/
void game_ReadNaMrgFile(void)
{
    int i;
    char filename[255];

    for (i = 0; i < 10000; i++) {
        if (!Sound_IsCdReading()) {
            break;
        }
    }
    strcpy(filename, GAME_menu_dir);
    strcat(filename, "nation.mrg");
    Cdrom_ReadMrgFile(filename, 0x100000);
    mrgf_address = Cdrom_GetMrgFileTopAdr();
}

/*
================
game_SetNaSprite
================
*/
void game_SetNaSprite(Game *game)
{
    int gid;

    game_SetupSprite(na_sprdata);

    Layout_Init();
    gid = Layout_SetData(Cdrom_GetMrgFileAdr("nt_lay.lbn"), "nt_lay0");
    Layout_SetDisp(gid);
}

/*
================
game_DispNaSprite
================
*/
void game_DispNaSprite(Game *game)
{
    int i;
    int nation_no;
    char str[128];
    LayObj *parent;
    LayObj *flag;
    LayObj *name;
    LayObj *cur;

    for (i = 0; i < 24; i++) {
        parent = Layout_GetLayObj("nt_lay3", i);
        nation_no = nation_tbl[i];

        cur = Layout_GetLayObj_P(parent, 0);
        flag = Layout_GetLayObj_P(parent, 1);
        name = Layout_GetLayObj_P(parent, 2);

        if (game->menu_csr == i) {
            Layout_ChangeLayout_Parts(cur, "cur_b");
        } else {
            Layout_ChangeLayout_Parts(cur, "cur_a");
        }
        sprintf(str, "flag_%s", game_GetMenuNation2Name(nation_no));
        Layout_ChangeLayout_Parts(flag, str);
        sprintf(str, "pr_%s", game_GetMenuNation2Name(nation_no));
        Layout_ChangeLayout_Parts(name, str);

        cur->disp = 1;
        flag->disp = 1;
        name->disp = 1;
    }

    parent = Layout_GetLayObj("nt_lay0", 1);
    nation_no = nation_tbl[game->menu_csr];
    flag = Layout_GetLayObj_P(parent, 1);
    name = Layout_GetLayObj_P(parent, 2);
    sprintf(str, "flag_%s", game_GetMenuNation2Name(nation_no));
    Layout_ChangeLayout_Parts(flag, str);
    sprintf(str, "pr_%s", game_GetMenuNation2Name(nation_no));
    Layout_ChangeLayout_Parts(name, str);

    flag->disp = 1;
    name->disp = 1;
}

/*
================
game_DeleteNaSprite
================
*/
void game_DeleteNaSprite(void)
{
    game_EraseSprite(na_sprdata);
    Layout_TermData();

    Cdrom_ReleaseMrgFile();
}

/*
================
game_MnuStylSlct

The look of a new player. stat is the line as well:

3  face, menu_csr_ary[0]: 0 to 7 men, 8 to 15 women
4  clothes, menu_csr_ary[1]: 0 to 19 for men, 20 to 39 for women
5  racket, menu_csr_ary[4]
6  height, menu_csr_ary[2]: 165 to 195 cm. A secret: 80 cm for who holds left for more than 600 frames
7  menu_csr_ary[3], 1 for a left-hander
8  OK
================
*/
void game_MnuStylSlct(Game *game)
{
    static char alpha_str[2] = "a";
    int old;
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int j;    // unused as well
    int c;    // unused as well
    int btn_e;
    int btn_r;
    static int wear_num;    // not used
    PLYR_SAVE *save;
    int flag;    // unused as well
    int is_male;
    int old_is_male;

    Mem_SetType2(29);
    save = &game->plyr[0].save;
    btn_e = IPT_menu_pad->btn_e;
    btn_r = IPT_menu_pad->btn_r;

    if (game_IsMaleFaceChara(game->menu_csr_ary[0])) {
        is_male = 1;
    } else {
        is_male = 0;
    }
    switch (game->stat) {
    case 0:
        game->menu_csr = 0;
        game->menu_csr_ary[0] = 9;
        game->menu_csr_ary[1] = 20;

        game->menu_csr_ary[2] = save->height * 100.0f + 0.5f;
        game->menu_csr_ary[3] = save->lefty;
        game->menu_csr_ary[4] = 0;

        game_ReadPlMrgFile();
        game_SetPlSprite(game);

        game->stat++;
        // fall through
    case 1:
        game->disp = 1;
        game->stat++;
        // fall through
    case 2:
        if (game->enter_timer++ >= 0) {
            game->menu_slct_ok = 1;
            game->stat++;
        }
        break;
    case 3:
        old = game->menu_csr_ary[0];
        old_is_male = is_male;

        if (btn_r & 0x48000) {
            game->menu_csr_ary[0] -= 1;

            if (game->menu_csr_ary[0] < 0) {
                game->menu_csr_ary[0] = 0;
            }
        } else if (btn_r & 0x82000) {
            game->menu_csr_ary[0] += 1;

            if (game->menu_csr_ary[0] >= 16) {
                game->menu_csr_ary[0] = 15;
            }
        } else if (btn_r & 0x24000) {
            game_SndPlaySystem(game, 1);
            game->stat++;
        } else if (btn_e & 0x800) {
            game_SndPlaySystem(game, 1);
            game->stat = 8;
        }

        if (old != game->menu_csr_ary[0]) {
            game_SndPlaySystem(game, 1);
        }

        is_male = game_IsMaleFaceChara(game->menu_csr_ary[0]);

        if (old_is_male != is_male) {
            if (is_male) {
                game->menu_csr_ary[1] -= 20;
            } else {
                game->menu_csr_ary[1] += 20;
            }
        }
        break;
    case 4:
        old = game->menu_csr_ary[1];
        if (btn_r & 0xFF000) {
            game_SndPlaySystem(game, 1);
        }
        if (btn_r & 0x48000) {
            game->menu_csr_ary[1] -= 1;
            if (is_male) {
                if (game->menu_csr_ary[1] < 0) {
                    game->menu_csr_ary[1] = 0;
                }
            } else {
                if (game->menu_csr_ary[1] < 20) {
                    game->menu_csr_ary[1] = 20;
                }
            }
        } else if (btn_r & 0x82000) {
            game->menu_csr_ary[1] += 1;
            if (is_male) {
                if (game->menu_csr_ary[1] >= 20) {
                    game->menu_csr_ary[1] = 19;
                }
            } else {
                if (game->menu_csr_ary[1] >= 40) {
                    game->menu_csr_ary[1] = 39;
                }
            }
        } else if (btn_r & 0x11000) {
            game->stat--;
        } else if (btn_r & 0x24000) {
            game->stat++;
        } else if (btn_e & 0x800) {
            game_SndPlaySystem(game, 1);
            game->stat = 8;
        }
        break;
    case 5:
        old = game->menu_csr_ary[4];
        if (btn_r & 0xFF000) {
            game_SndPlaySystem(game, 1);
        }
        if (btn_r & 0x48000) {
            game->menu_csr_ary[4]--;
            if (game->menu_csr_ary[4] < 0) {
                game->menu_csr_ary[4] = 0;
            }
        } else if (btn_r & 0x82000) {
            game->menu_csr_ary[4]++;
            if (game->menu_csr_ary[4] >= 20) {
                game->menu_csr_ary[4] = 19;
            }
        } else if (btn_r & 0x11000) {
            game->stat--;
        } else if (btn_r & 0x24000) {
            game->stat++;
        } else if (btn_e & 0x800) {
            game_SndPlaySystem(game, 1);
            game->stat = 8;
        }
        break;
    case 6:
        btn_r = btn_e;
        if (IPT_menu_pad->rpt_timer > 30 && !(IPT_menu_pad->rpt_timer & 3)) {
            btn_r |= IPT_menu_pad->btn;
        }
        btn_r = (btn_r & 0xCA000) | IPT_menu_pad->btn_r;
        old = game->menu_csr_ary[2];
        if (btn_r & 0x48000) {
            game->menu_csr_ary[2] = MAX(165, game->menu_csr_ary[2] - 1);
            if (IPT_menu_pad->rpt_timer > 600 && game->menu_csr_ary[2] == 165) {
                game->menu_csr_ary[2] = 80;
            }
        } else if (btn_r & 0x82000) {
            game->menu_csr_ary[2] = MAX(165, MIN(195, game->menu_csr_ary[2] + 1));
        } else if (btn_e & 0x800) {
            game_SndPlaySystem(game, 1);
            game->stat = 8;
        }
        if (old != game->menu_csr_ary[2]) {
            game_SndPlaySystem(game, 1);
        }
        if (btn_r & 0x11000) {
            game_SndPlaySystem(game, 1);
            game->stat--;
        } else if (btn_r & 0x24000) {
            game_SndPlaySystem(game, 1);
            game->stat++;
        }
        break;
    case 7:
        old = game->menu_csr_ary[3];
        if (btn_r & 0xFF000) {
            game_SndPlaySystem(game, 1);
        }
        if (btn_r & 0xCA000) {
            game->menu_csr_ary[3] ^= 1;
        } else if (btn_r & 0x11000) {
            game->stat--;
        } else if (btn_r & 0x24000) {
            game->stat++;
        } else if (btn_e & 0x800) {
            game_SndPlaySystem(game, 1);
            game->stat = 8;
        }
        break;
    case 8:
        if (btn_e & 0x840) {
            game_SndPlaySystem(game, 0);
            save->face = game->menu_csr_ary[0];
            if (game_IsMaleFaceChara(game->menu_csr_ary[0])) {
                save->wear = game->menu_csr_ary[1] + 20;
            } else {
                save->wear = game->menu_csr_ary[1] + 20;
            }

            save->height = game->menu_csr_ary[2] / 100.0f;
            save->lefty = game->menu_csr_ary[3];
            game->phase_after_exit = 21;
            save->racket = game->menu_csr_ary[4] + 20;
        } else if (btn_e & 0x11000) {
            game_SndPlaySystem(game, 1);
            game->stat--;
        }
        break;
    case 100:
        if (game->exit_timer++ < 20) {
            break;
        }

        game_DeletePlSprite();
        game->disp = 0;
        game->next_phase = game->phase_after_exit;
        break;
    }

    if (game->stat >= 3 && game->next_phase < 0 && game->phase_after_exit < 0) {
        if (btn_e & 0x10) {
            game_SndPlaySystem(game, 2);
            game->phase_after_exit = 19;
        }
    }
    if (game->phase_after_exit >= 0 && game->stat < 100) {
        game->stat = 100;
    }

    if (game->disp) {
        game_DispPlSprite(game);
    }
    Mem_ReturnType2();
}

static Pl_LocalWork pl_localwork;
static Pl_LocalWork *pllw = &pl_localwork;

GameMenuSpriteData pl_sprdata[] = {
    { 4, "pl_sp01", NULL, 1 },
    { 4, "pl_sp02", NULL, 1 },
    { 4, "nm_a", NULL, 1 },
    { 4, "nm_b", NULL, 1 },
    { -1, "", NULL, 1 }
};

static int player_chnum[] = { 1, 2, 3, 4, 5, 6, 7, 999, 8, 9, 10, 11, 12, 13, 14, 15, 16 };

/*
================
game_ReadPlMrgFile
================
*/
void game_ReadPlMrgFile(void)
{
    int i;
    char filename[255];

    for (i = 0; i < 10000; i++) {
        if (!Sound_IsCdReading()) {
            break;
        }
    }
    memset(&pl_localwork, 0, sizeof(pl_localwork));
    pllw->menu = 0;
    pllw->sel[0] = -1;
    pllw->sel[1] = -1;
    pllw->sel[2] = -1;

    strcpy(filename, GAME_menu_dir);
    strcat(filename, "player.mrg");
    Cdrom_ReadMrgFile(filename, 0x100000);
    mrgf_address = Cdrom_GetMrgFileTopAdr();
}

/*
================
game_ReadPlFace
================
*/
void game_ReadPlFace(int no)
{
    RwTexture *tex;
    char str[128];

    sprintf(str, "ch%02d", player_chnum[no]);
    tex = UTL_PreLoadTim2Tex("", str, 0, 0.0f, 1);
    Spr_SetSprite(tex->raster, str);
}

/*
================
game_ErasePlFace
================
*/
void game_ErasePlFace(int no)
{
    char str[128];

    sprintf(str, "ch%02d", player_chnum[no]);
    Spr_Delete(Spr_GetSprInfoByName(str));
    UTL_ReleasePreLoadTexOne(str);
}

/*
================
game_ReadPlWear
================
*/
void game_ReadPlWear(int no)
{
    RwTexture *tex;
    char str[128];

    sprintf(str, "we%02d", no + 1);
    tex = UTL_PreLoadTim2Tex("", str, 0, 0.0f, 1);
    Spr_SetSprite(tex->raster, str);
}

/*
================
game_ErasePlWear
================
*/
void game_ErasePlWear(int no)
{
    char str[128];

    sprintf(str, "we%02d", no + 1);
    Spr_Delete(Spr_GetSprInfoByName(str));
    UTL_ReleasePreLoadTexOne(str);
}

/*
================
game_ReadPlRacket
================
*/
void game_ReadPlRacket(int no)
{
    RwTexture *tex;
    char str[128];

    sprintf(str, "rac%02d", no + 1);
    tex = UTL_PreLoadTim2Tex("", str, 0, 0.0f, 1);
    Spr_SetSprite(tex->raster, str);
}

/*
================
game_ErasePlRacket
================
*/
void game_ErasePlRacket(int no)
{
    char str[128];

    sprintf(str, "rac%02d", no + 1);
    Spr_Delete(Spr_GetSprInfoByName(str));
    UTL_ReleasePreLoadTexOne(str);
}

/*
================
game_SetPlSprite
================
*/
void game_SetPlSprite(Game *game)
{
    int gid;

    game_SetupSprite(pl_sprdata);
    Layout_Init();

    gid = Layout_SetData(Cdrom_GetMrgFileAdr("pl_lay.lbn"), "pl_lay0");
    Layout_SetDisp(gid);
}

/*
================
game_DispPlSprite

Lights up the line that stat says, and changes the pictures of face, clothes and racket when another one is chosen
================
*/
void game_DispPlSprite(Game *game)
{
    RwTexture *tex;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    LayObj *parent;
    LayObj *obj;
    LayObj *obj10;    // unused as well
    LayObj *obj1;    // unused as well
    char str[128];
    char num[8];
    int i;
    int tmp;
    int tmp2;

    for (i = 1; i < 6; i++) {
        parent = Layout_GetLayObj_NN("pl_lay0", "pl_lay2", 0);
        sprintf(str, "pl_lay%d", i + 2);
        obj = Layout_GetLayObj_PN(parent, str, 0);
        sprintf(str, "m%02da", i);
        Layout_ChangeLayout_Parts(Layout_GetLayObj_P(obj, 0), str);
    }
    parent = Layout_GetLayObj_NN("pl_lay0", "pl_lay2", 0);
    obj = Layout_GetLayObj_P(parent, 5);
    Layout_ChangeLayout_Parts(obj, "ok_a");

    num[7] = num[6] = num[5] = num[4] = num[3] = 'a';
    switch (game->stat) {
    case 0:
    case 1:
    case 2:
        pllw->menu = -1;
        break;
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
        num[game->stat] = 'b';
        pllw->menu = game->stat - 2;
        break;
    case 8:
    default:
        parent = Layout_GetLayObj_NN("pl_lay0", "pl_lay2", 0);
        obj = Layout_GetLayObj_P(parent, 5);
        Layout_ChangeLayout_Parts(obj, "ok_b");
        pllw->menu = -1;
        break;
    }

    if (pllw->menu == -1) {
        // nothing under this test in the release
    } else {
        parent = Layout_GetLayObj_NN("pl_lay0", "pl_lay2", 0);
        sprintf(str, "pl_lay%d", pllw->menu + 2);
        obj = Layout_GetLayObj_PN(parent, str, 0);
        sprintf(str, "m%02db", pllw->menu);
        Layout_ChangeLayout_Parts(Layout_GetLayObj_P(obj, 0), str);
    }

    if (pllw->sel[0] != game->menu_csr_ary[0]) {
        game_ErasePlFace(pllw->sel[0]);
        pllw->sel[0] = game->menu_csr_ary[0];
        game_ReadPlFace(pllw->sel[0]);
    }
    sprintf(str, "ch%02d", player_chnum[pllw->sel[0]]);
    obj = Layout_GetLayObj_P(Layout_GetLayObj_NN("pl_lay0", "pl_lay8", 0), 1);
    Layout_ChangeLayout_Parts(obj, str);
    obj->disp = 1;

    tmp = game->menu_csr_ary[0] + 1;
    if (tmp >= 8) {
        tmp--;
    }
    parent = Layout_GetLayObj_NN("pl_lay0", "pl_lay2", 0);
    obj = Layout_GetLayObj_PN(parent, "pl_lay3", 0);
    sprintf(str, "nm_%c%d", num[3], tmp / 10);
    Layout_ChangeLayout_Parts(Layout_GetLayObj_P(obj, 1), str);
    sprintf(str, "nm_%c%d", num[3], tmp % 10);
    Layout_ChangeLayout_Parts(Layout_GetLayObj_P(obj, 2), str);

    if (tmp == 1) {
        Layout_GetLayObj_P(obj, 3)->disp = 0;
    } else {
        Layout_GetLayObj_P(obj, 3)->disp = 1;
    }
    if (tmp == 16) {
        Layout_GetLayObj_P(obj, 4)->disp = 0;
    } else {
        Layout_GetLayObj_P(obj, 4)->disp = 1;
    }

    if (pllw->sel[1] != game->menu_csr_ary[1]) {
        game_ErasePlWear(pllw->sel[1]);
        pllw->sel[1] = game->menu_csr_ary[1];
        game_ReadPlWear(pllw->sel[1]);
    }
    obj = Layout_GetLayObj_P(Layout_GetLayObj_NN("pl_lay0", "pl_lay9", 0), 1);
    sprintf(str, "we%02d", pllw->sel[1] + 1);
    Layout_ChangeLayout_Parts(obj, str);
    obj->disp = 1;

    tmp = game->menu_csr_ary[1] + 1;
    if (tmp > 20) {
        tmp -= 20;
    }
    parent = Layout_GetLayObj_NN("pl_lay0", "pl_lay2", 0);
    obj = Layout_GetLayObj_PN(parent, "pl_lay4", 0);
    sprintf(str, "nm_%c%d", num[4], tmp / 10);
    Layout_ChangeLayout_Parts(Layout_GetLayObj_P(obj, 1), str);
    sprintf(str, "nm_%c%d", num[4], tmp % 10);
    Layout_ChangeLayout_Parts(Layout_GetLayObj_P(obj, 2), str);

    if (tmp == 1) {
        Layout_GetLayObj_P(obj, 3)->disp = 0;
    } else {
        Layout_GetLayObj_P(obj, 3)->disp = 1;
    }
    if (tmp == 20) {
        Layout_GetLayObj_P(obj, 4)->disp = 0;
    } else {
        Layout_GetLayObj_P(obj, 4)->disp = 1;
    }

    if (pllw->sel[2] != game->menu_csr_ary[4]) {
        game_ErasePlRacket(pllw->sel[2]);
        pllw->sel[2] = game->menu_csr_ary[4];
        game_ReadPlRacket(pllw->sel[2]);
    }
    obj = Layout_GetLayObj_P(Layout_GetLayObj_NN("pl_lay0", "pl_lay10", 0), 1);
    sprintf(str, "rac%02d", pllw->sel[2] + 1);
    Layout_ChangeLayout_Parts(obj, str);
    obj->disp = 1;

    tmp = game->menu_csr_ary[4] + 1;
    parent = Layout_GetLayObj_NN("pl_lay0", "pl_lay2", 0);
    obj = Layout_GetLayObj_PN(parent, "pl_lay5", 0);
    sprintf(str, "nm_%c%d", num[5], tmp / 10);
    Layout_ChangeLayout_Parts(Layout_GetLayObj_P(obj, 1), str);
    sprintf(str, "nm_%c%d", num[5], tmp % 10);
    Layout_ChangeLayout_Parts(Layout_GetLayObj_P(obj, 2), str);

    if (tmp == 1) {
        Layout_GetLayObj_P(obj, 3)->disp = 0;
    } else {
        Layout_GetLayObj_P(obj, 3)->disp = 1;
    }
    if (tmp == 20) {
        Layout_GetLayObj_P(obj, 4)->disp = 0;
    } else {
        Layout_GetLayObj_P(obj, 4)->disp = 1;
    }

    tmp2 = tmp = game->menu_csr_ary[2];
    parent = Layout_GetLayObj_NN("pl_lay0", "pl_lay2", 0);
    obj = Layout_GetLayObj_PN(parent, "pl_lay6", 0);

    sprintf(str, "nm_%c%d", num[6], tmp2 / 100);
    tmp2 %= 100;
    Layout_ChangeLayout_Parts(Layout_GetLayObj_P(obj, 1), str);
    sprintf(str, "nm_%c%d", num[6], tmp2 / 10);
    tmp2 %= 10;
    Layout_ChangeLayout_Parts(Layout_GetLayObj_P(obj, 2), str);
    sprintf(str, "nm_%c%d", num[6], tmp2);
    Layout_ChangeLayout_Parts(Layout_GetLayObj_P(obj, 3), str);

    if (tmp == 165) {
        Layout_GetLayObj_P(obj, 4)->disp = 0;
    } else {
        Layout_GetLayObj_P(obj, 4)->disp = 1;
    }
    if (tmp == 195) {
        Layout_GetLayObj_P(obj, 5)->disp = 0;
    } else {
        Layout_GetLayObj_P(obj, 5)->disp = 1;
    }

    tmp = game->menu_csr_ary[3];
    parent = Layout_GetLayObj_NN("pl_lay0", "pl_lay2", 0);
    obj = Layout_GetLayObj_PN(parent, "pl_lay7", 0);
    switch (tmp) {
    case 0:
        sprintf(str, "r_%c", num[7]);
        Layout_ChangeLayout_Parts(Layout_GetLayObj_P(obj, 1), str);
        break;
    case 1:
        sprintf(str, "l_%c", num[7]);
        Layout_ChangeLayout_Parts(Layout_GetLayObj_P(obj, 1), str);
        break;
    }
}

/*
================
game_DeletePlSprite
================
*/
void game_DeletePlSprite(void)
{
    game_ErasePlFace(pllw->sel[0]);
    game_ErasePlWear(pllw->sel[1]);
    game_ErasePlRacket(pllw->sel[2]);

    game_EraseSprite(pl_sprdata);
    Layout_TermData();

    Cdrom_ReleaseMrgFile();
}

static Fm_LocalWork fmlocalwork;
static Fm_LocalWork *fmlw = &fmlocalwork;    // not used

GameMenuSpriteData fm_sprdata[] = {
    { 4, "fm_sp01", NULL, 1 },
    { 4, "nm_a", NULL, 1 },
    { 4, "nm_b", NULL, 1 },
    { -1, "", NULL, 1 }
};

/*
================
game_ReadFmMrgFile
================
*/
void game_ReadFmMrgFile(void)
{
    int i;
    char filename[255];

    for (i = 0; i < 10000; i++) {
        if (!Sound_IsCdReading()) {
            break;
        }
    }
    strcpy(filename, GAME_menu_dir);
    strcat(filename, "form.mrg");
    Cdrom_ReadMrgFile(filename, 0x100000);
    mrgf_address = Cdrom_GetMrgFileTopAdr();
}

/*
================
game_SetFmSprite
================
*/
void game_SetFmSprite(Game *game)
{
    int gid;

    game_SetupSprite(fm_sprdata);
    Layout_Init();
    gid = Layout_SetData(Cdrom_GetMrgFileAdr("fm_lay.lbn"), "fm_lay0");
    Layout_SetDisp(gid);

    game->form_clump = UTL_ReadClump("cdrom0:/menu/racket0.dff");

    Cdrom_ReleaseMrgFile();
}

/*
================
game_DispFmSprite
================
*/
void game_DispFmSprite(Game *game)
{
    LayObj *parent;
    LayObj *parent2;
    LayObj *obj;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    char str[128];
    int i;
    int tmp;

    parent = Layout_GetLayObj_NN("fm_lay0", "fm_lay2", 0);
    for (i = 0; i < 3; i++) {
        sprintf(str, "fm_lay%d", i + 3);
        parent2 = Layout_GetLayObj_PN(parent, str, 0);
        sprintf(str, "m%02da", i + 1);
        Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent2, 0), str);

        tmp = game->menu_csr_ary[i];
        if (game->menu_csr == i) {
            sprintf(str, "nm_b%d", tmp / 10);
        } else {
            sprintf(str, "nm_a%d", tmp / 10);
        }
        Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent2, 1), str);
        if (game->menu_csr == i) {
            sprintf(str, "nm_b%d", tmp % 10);
        } else {
            sprintf(str, "nm_a%d", tmp % 10);
        }
        Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent2, 2), str);
        Layout_GetLayObj_P(parent2, 3)->disp = 1;
        Layout_GetLayObj_P(parent2, 4)->disp = 1;
    }
    Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, 3), "ok_a");

    switch (game->menu_csr) {
    case 0:
    case 1:
    case 2:
        sprintf(str, "fm_lay%d", game->menu_csr + 3);
        parent2 = Layout_GetLayObj_PN(parent, str, 0);
        sprintf(str, "m%02db", game->menu_csr + 1);
        Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent2, 0), str);
        break;
    case 3:
    default:
        Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, 3), "ok_b");
        break;
    }
}

/*
================
game_DeleteFmSprite
================
*/
void game_DeleteFmSprite(Game *game)
{
    game_EraseSprite(fm_sprdata);
    Layout_TermData();
    Rwutl_ClumpDestroy(game->form_clump);
    game->form_clump = NULL;
}

static Mt_LocalWork mt_localwork;
static Mt_LocalWork *mtlw = &mt_localwork;

GameMenuSpriteData mt_sprdata[] = {
    { 4, "mt_sp01", NULL, 1 },
    { 4, "mt_sp02", NULL, 1 },
    { 4, "mt_sp03", NULL, 1 },
    { 4, "num2", NULL, 1 },
    { 4, "flag", NULL, 1 },
    { 4, "nation", NULL, 1 },
    { -1, "", NULL, 1 }
};

/*
================
game_ReadMtMrgFile
================
*/
void game_ReadMtMrgFile(void)
{
    int i;
    char filename[255];

    for (i = 0; i < 10000; i++) {
        if (!Sound_IsCdReading()) {
            break;
        }
    }
    strcpy(filename, GAME_menu_dir);
    strcat(filename, "match.mrg");
    Cdrom_ReadMrgFile(filename, 0x100000);
    mrgf_address = Cdrom_GetMrgFileTopAdr();
}

/*
================
game_ReadMtPanel_x

Loads the two pictures of a tournament
================
*/
void game_ReadMtPanel_x(int no)
{
    RwTexture *tex;
    char str[128];

    sprintf(str, "co%03d", no);
    tex = UTL_PreLoadTim2Tex("", str, 0, 0.0f, 1);
    Spr_SetSprite(tex->raster, str);
}

/*
================
game_EraseMtPanel
================
*/
void game_EraseMtPanel(int no)
{
    char str[128];

    sprintf(str, "co%03d", no);
    Spr_Delete(Spr_GetSprInfoByName(str));
    UTL_ReleasePreLoadTexOne(str);
}

/*
================
game_SetMtSprite
================
*/
void game_SetMtSprite(Game *game)
{
    int gid;

    game_SetupSprite(mt_sprdata);
    Layout_Init();
    gid = Layout_SetData(Cdrom_GetMrgFileAdr("mt_lay.lbn"), "mt_lay0");
    Layout_SetDisp(gid);
    Cdrom_ReleaseMrgFile();
}

/*
================
game_DispMtSprite

The week's tournament: place, week, surface, prize money, and what the winner gets. mtlw->index could have three in the order
of their prize money, the smallest first, but in this release sel stays 0
================
*/
void game_DispMtSprite(Game *game)
{
    static char *month_str[12] = {
        "mo_jan", "mo_feb", "mo_mar", "mo_apr", "mo_may", "mo_june", "mo_jul", "mo_aug", "mo_sep", "mo_oct",
        "mo_nov", "mo_dec"
    };
    static char *court_str[5] = { "hard", "clay", "grass", "carp", "omni" };
    char str[128];
    LayObj *parent;
    LayObj *parent2;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    LayObj *obj;    // unused as well
    int sel;
    int month;
    int week;
    int no;
    int no2;
    int nation;
    int money;
    int court;
    int winprize;
    int i;
    int tmp;
    int tmp2;

    sel = mtlw->index[mtlw->sel];

    month = mtlw->month;
    week = mtlw->week;
    no = mtlw->tour[sel].no;
    no2 = mtlw->tour[sel].no2;
    nation = mtlw->tour[sel].nation;
    money = mtlw->tour[sel].money;
    court = mtlw->tour[sel].court;
    winprize = mtlw->tour[sel].winprize;

    parent = Layout_GetLayObj_NN("mt_lay0", "mt_lay2", 0);

    Layout_GetLayObj_P(parent, 1)->disp = 0;
    Layout_GetLayObj_P(parent, 2)->disp = 0;

    sprintf(str, "co%03d", no2);
    Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, 3), str);
    Layout_GetLayObj_P(parent, 3)->disp = 1;
    sprintf(str, "%dw", week + 1);
    Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, 4), str);
    Layout_GetLayObj_P(parent, 4)->disp = 1;
    Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, 5), month_str[month]);
    Layout_GetLayObj_P(parent, 5)->disp = 1;

    parent = Layout_GetLayObj_NN("mt_lay0", "mt_lay3", 0);
    sprintf(str, "i_%s", court_str[court]);

    Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, 1), str);
    sprintf(str, "c_%s", court_str[court]);
    Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, 2), str);
    tmp = money;
    tmp2 = 1000000;
    for (i = 0; i < 7; i++) {
        sprintf(str, "num2_%d", tmp / tmp2);
        Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, i + 3), str);
        if (money < tmp2) {
            Layout_GetLayObj_P(parent, i + 3)->disp = 0;
        } else {
            Layout_GetLayObj_P(parent, i + 3)->disp = 1;
        }
        tmp %= tmp2;
        tmp2 /= 10;
    }
    if (money < 1000000) {
        Layout_GetLayObj_P(parent, 17)->disp = 0;
    } else {
        Layout_GetLayObj_P(parent, 17)->disp = 1;
    }
    if (money < 1000) {
        Layout_GetLayObj_P(parent, 18)->disp = 0;
    } else {
        Layout_GetLayObj_P(parent, 18)->disp = 1;
    }
    tmp = winprize;
    tmp2 = 1000000;
    for (i = 0; i < 7; i++) {
        sprintf(str, "num2_%d", tmp / tmp2);
        Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, i + 10), str);
        if (winprize < tmp2) {
            Layout_GetLayObj_P(parent, i + 10)->disp = 0;
        } else {
            Layout_GetLayObj_P(parent, i + 10)->disp = 1;
        }
        if (i == 6 && winprize == 0) {
            Layout_GetLayObj_P(parent, i + 10)->disp = 1;
        }
        tmp %= tmp2;
        tmp2 /= 10;
    }
    if (winprize < 1000000) {
        Layout_GetLayObj_P(parent, 19)->disp = 0;
    } else {
        Layout_GetLayObj_P(parent, 19)->disp = 1;
    }
    if (winprize < 1000) {
        Layout_GetLayObj_P(parent, 20)->disp = 0;
    } else {
        Layout_GetLayObj_P(parent, 20)->disp = 1;
    }
}

/*
================
game_DeleteMtSprite
================
*/
void game_DeleteMtSprite(void)
{
    game_EraseSprite(mt_sprdata);
    Layout_TermData();
}

/*
================
game_MtMain

The tournament of the week in the world tour. Always returns 0

stat 0  collects the week's tournaments, sorts them by prize money and loads the pictures. This release has one a week
     1  shows it until start or the cross button is pressed
     3  says that a new court is open for single matches; 4 sets up saving, 5 saves. Nothing leads to these three in this
        release, where those courts are open from the start (game_InitWork)
     6  leaves for phase_after_exit
================
*/
int game_MtMain(Game *game)
{
    GameTournament *gt;    // unused in the original as well: the debug info and the stack frame have it
    GameTourSchedule *sche;    // unused as well
    int i;
    int old;    // unused as well
    int min;
    int ret;
    int save_phase;    // unused as well
    LayObj *parent;
    LayObj *obj;

    Mem_SetType2(39);

    switch (game->stat) {
    case 0:
        game_InitBg(game);
        game_InitTournament(game);

        memset(&mt_localwork, 0, sizeof(mt_localwork));
        mtlw->month = game->wt.month;
        mtlw->week = game->wt.week;
        for (i = 0; i < 3; i++) {
            GameTournament *gt;
            GameTourSchedule *gts;

            if (game->wt.tournament[i].trnmnt_no == -1) {
                break;
            }
            mtlw->tour[i].no = game->wt.tournament[i].trnmnt_no;

            mtlw->tour[i].no2 = game->wt.tournament[i].trnmnt_no;

            gt = &game->wt.tournament[i];
            gts = game_GetTourSchedule(&game->wt.tournament[i]);
            mtlw->tour[i].money = gts->prize_money * 1000;
            mtlw->tour[i].nation = gts->place;
            mtlw->tour[i].court = CORT_GetSurface(gts->cort_type);
            mtlw->tour[i].winprize = game_CalcPrizeMoney(game, gts->prize_money, gt->total_round, gt->total_round)
                    * 1000;
            mtlw->max_tour++;
        }

        for (i = 0; i < 3; i++) {
            mtlw->index[i] = -1;
        }
        switch (mtlw->max_tour) {
        case 1:
            mtlw->index[0] = 0;
            break;
        case 2:
            if (mtlw->tour[0].money < mtlw->tour[1].money) {
                mtlw->index[0] = 0;
                mtlw->index[1] = 1;
            } else {
                mtlw->index[0] = 1;
                mtlw->index[1] = 0;
            }
            break;
        case 3:
            min = 0;
            for (i = 0; i < mtlw->max_tour; i++) {
                if (mtlw->tour[min].money > mtlw->tour[i].money) {
                    min = i;
                }
            }
            mtlw->index[0] = min;

            switch (min) {
            case 0:
                if (mtlw->tour[1].money < mtlw->tour[2].money) {
                    mtlw->index[1] = 1;
                    mtlw->index[2] = 2;
                } else {
                    mtlw->index[1] = 2;
                    mtlw->index[2] = 1;
                }
                break;
            case 1:
                if (mtlw->tour[0].money < mtlw->tour[2].money) {
                    mtlw->index[1] = 0;
                    mtlw->index[2] = 2;
                } else {
                    mtlw->index[1] = 2;
                    mtlw->index[2] = 0;
                }
                break;
            case 2:
                if (mtlw->tour[0].money < mtlw->tour[1].money) {
                    mtlw->index[1] = 0;
                    mtlw->index[2] = 1;
                } else {
                    mtlw->index[1] = 1;
                    mtlw->index[2] = 0;
                }
                break;
            }
            break;
        }
        game_ReadMtMrgFile();
        for (i = 0; i < mtlw->max_tour; i++) {
            game_ReadMtPanel_x(mtlw->tour[i].no2);
        }
        game_SetMtSprite(game);

        game_McInitDisp(game);

        game->disp = 1;
        game->stat++;
        // fall through
    case 1:
    case 2:
        if (IPT_menu_pad->btn_e & 0x840) {
            game_SndPlaySystem(game, 0);
            game->wt.trnmnt_no = mtlw->tour[mtlw->index[mtlw->sel]].no;
            game_MakeTournamentTable(game);

            game->phase_after_exit = 24;
            game->stat = 6;
            game->disp = 0;
        }
        break;
    case 3:
        parent = Layout_GetLayObj_NN("mt_lay0", "mt_lay8", 0);
        obj = Layout_GetLayObj_P(parent, 0);
        Layout_ChangeLayout_Parts(obj, "hm_court");
        obj->disp = 1;
        if (IPT_menu_pad->btn_e & 0x840) {
            obj->disp = 0;
            game->stat++;
        }
        break;
    case 4:
        memcpy(&save_bufs.option, &game->option, sizeof(save_bufs.option));
        memcpy(&save_bufs.msc_ranking, &game->msc_ranking, sizeof(save_bufs.msc_ranking));
        memcpy(&save_bufs.shooting_ranking, &game->shooting_ranking, sizeof(save_bufs.shooting_ranking));
        MemCardSetAddress(&save_bufs);
        MemCardSetLength(sizeof(save_bufs));

        game->mc.focus = FOCUS_INIT;
        game->mc.rno[0] = 0;
        Memcard_SetMode(MC_MODE_SYSSAVE);
        game->stat++;
        break;
    case 5:
        ret = game_MemCardMain(game, 0);
        FlushCache(0);
        if (ret > 0) {
            game->phase_after_exit = 24;
            game->stat = 6;
            game->disp = 0;
        } else if (ret == -2) {
            game->stat = 2;
        } else if (ret < 0) {
            game->stat = 4;
        }
        break;
    case 6:
        game_McTermDisp(game);

        game_TermBg(game);
        game_DeleteMtSprite();
        for (i = 0; i < mtlw->max_tour; i++) {
            game_EraseMtPanel(mtlw->tour[i].no2);
        }
        game->next_phase = game->phase_after_exit;
        break;
    }
    if (game->disp) {
        game_DispMtSprite(game);
    }
    Mem_ReturnType2();

    return 0;
}

/*
================
game_InitEarth

The background of the menus in Hard Hitter 2: a globe that turns, and close around it a second one that only adds light
(earth_sp). Not called in this release, which has game_InitBg
================
*/
void game_InitEarth(Game *game)
{
    char str[128];
    RwTexture *tex;
    int i;

    for (i = 0; i < 10000; i++) {
        if (!Sound_IsCdReading()) {
            break;
        }
    }

    Cdrom_ReadMrgFile(game_GetDirFileName("earth.mrg"), 0x40000);
    strcpy(str, "earth.tm2");
    tex = UTL_PreLoadTim2Tex("", str, 0, 0.0f, 1);
    if (tex) {
        RwTextureSetFilterMode(tex, rwFILTERLINEAR);
    }
    strcpy(str, "earth_sp.tm2");
    tex = UTL_PreLoadTim2Tex("", str, 0, 0.0f, 1);
    if (tex) {
        RwTextureSetFilterMode(tex, rwFILTERLINEAR);
    }

    game->earth_clump = UTL_ReadClump("earth.dff");
    game->earth_sp_clump = UTL_ReadClump("earth_sp.dff");

    Cdrom_ReleaseMrgFile();

    game_CamSetCurIdx(game, 0);
    game->cur_calg->next_alg_no = -2;
    SET_VECTOR(&game->cur_cam->p, 0.0f, 0.0f, 0.0f);
    SET_VECTOR(&game->cur_cam->r, 0.0f, 0.0f, 0.0f);

    game->menu_lgt[0] = LGT_CreateDirectional(Rwutl_GetWorld());
    game->menu_lgt[1] = LGT_CreateDirectional(Rwutl_GetWorld());
    game->menu_lgt[2] = LGT_CreateDirectional(Rwutl_GetWorld());
}

/*
================
game_TermEarth

Not called in this release
================
*/
void game_TermEarth(Game *game)
{
    LGT_Destroy(game->menu_lgt[0]);
    LGT_Destroy(game->menu_lgt[1]);
    LGT_Destroy(game->menu_lgt[2]);
    game->menu_lgt[0] = NULL;
    game->menu_lgt[1] = NULL;
    game->menu_lgt[2] = NULL;

    Rwutl_ClumpDestroy(game->earth_clump);
    game->earth_clump = NULL;

    Rwutl_ClumpDestroy(game->earth_sp_clump);
    game->earth_sp_clump = NULL;

    UTL_ReleasePreLoadTexOne("earth");
    UTL_ReleasePreLoadTexOne("earth_sp");
}

/*
================
game_DrawBackColor

The colours behind the globe
================
*/
void game_DrawBackColor(void)
{
    int i;
    RwIm2DVertex v2d[4];
    static MagCol col[4];

    col[0].red = 0;
    col[0].blue = 16;
    col[0].green = 0;
    col[0].alpha = 255;

    col[1].red = 255;
    col[1].blue = 255;
    col[1].green = 255;
    col[1].alpha = 255;

    col[2].red = 0;
    col[2].blue = 128;
    col[2].green = 0;
    col[2].alpha = 255;

    col[3].red = 0;
    col[3].blue = 16;
    col[3].green = 0;
    col[3].alpha = 255;

    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
    for (i = 0; i < 4; i++) {
        RwIm2DVertexSetIntRGBA(&v2d[i], col[i].red, col[i].green, col[i].blue, col[i].alpha);
    }
    Spr_SetBoxVert(v2d, 0.0f, 0.0f, 0.0f, 640.0f, 512.0f, 4);
    RwIm2DRenderPrimitive(rwPRIMTYPETRIFAN, v2d, 4);
}

/*
================
game_DispEarth

Not called in this release
================
*/
void game_DispEarth(Game *game)
{
    RpAtomic *atomic;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    RwFrame *frame;    // unused as well
    MagMtx *mtx;    // unused as well
    int i;    // unused as well
    int j;    // unused as well
    int lod;    // unused as well
    int t;    // unused as well
    int alpha;    // unused as well
    void *tmp_p;    // unused as well
    static float lgt_ang = 0.0f;    // not used
    static MagVec col0 = { 255.0f, 255.0f, 255.0f };
    static MagVec col1 = { 128.0f, 128.0f, 128.0f };
    static MagVec pos = { 0.0f, 0.0f, 30.5f };
    static MagVec ang = { 0.0f, 0.0f, 0.0f };
    static MagVec ang_sp = { -1.0f, -178.0f, 0.0f };

    if (!game->disp || !game->earth_clump) {
        return;
    }

    game_TestEarthParam(game);

    game_DrawBackColor();

    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDINVSRCALPHA);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *) rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *) FALSE);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *) TRUE);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *) TRUE);

    LGT_SetColor(game->menu_lgt[0], col0.x / 255.0f, col0.y / 255.0f, col0.z / 255.0f);
    LGT_SetColor(game->menu_lgt[1], col1.x / 255.0f, col1.y / 255.0f, col1.z / 255.0f);

    LGT_DisableAll();
    LGT_Enable(game->menu_lgt[0]);
    LGT_Enable(game->menu_lgt[1]);

    ang.y += 0.125f;

    UTL_DrwClump(game->earth_clump, &pos, &ang);

    {
        RpClump *clump;
        static MagCol col = { 255, 255, 255, 255 };

        LGT_DisableAll();

        clump = game->earth_sp_clump;
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDONE);
        UTL_ChangeColor(clump, &col);
        UTL_DrwClumpK(clump, &pos, &ang_sp, 1.01f);

        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDINVSRCALPHA);
    }

    LGT_DisableAll();
}

char GAME_menu_dir[128];

/*
================
game_SetMenuDir

Sets the folder of the menus' files, which depends on the language
================
*/
void game_SetMenuDir(Game *game)
{
    static char *dir_tbl[] = { "cdrom0:/menu/" };

    strcpy(GAME_menu_dir, dir_tbl[0]);
}

/*
================
game_GetDirFileName

The path of a menu file, valid until the next call
================
*/
char *game_GetDirFileName(char *name)
{
    static char s[128];

    strcpy(s, GAME_menu_dir);
    strcat(s, name);
    return s;
}

/*
================
game_GetDirFileName2

The same in the second folder: "cdrom0:/menu2/" for "cdrom0:/menu/"
================
*/
char *game_GetDirFileName2(char *name)
{
    static char s[128];

    strcpy(s, GAME_menu_dir);
    s[strlen(s) - 1] = '\0';
    strcat(s, "2/");
    strcat(s, name);
    return s;
}

/*
================
game_InitBg

The background of most menus, in place of Hard Hitter 2's globe. bg_c01 and bg_c02 are the left and the right part of the
picture, block1 is a tile of the column on the left and block2 stands on the right. bg_c03 is loaded, but never drawn
================
*/
void game_InitBg(Game *game)
{
    char str[128];
    RwTexture *tex;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int i;

    for (i = 0; i < 10000; i++) {
        if (!Sound_IsCdReading()) {
            break;
        }
    }
    Cdrom_ReadMrgFile(game_GetDirFileName("bg.mrg"), 0x40000);

    strcpy(str, "earth.tm2");    // left over from game_InitEarth: nothing reads it
    game->tex_bg[0] = UTL_PreLoadTim2Tex("", "bg_c01.t2c", 0, 0.0f, 1);
    game->tex_bg[1] = UTL_PreLoadTim2Tex("", "bg_c02.t2c", 0, 0.0f, 1);
    game->tex_bg[2] = UTL_PreLoadTim2Tex("", "bg_c03.t2c", 0, 0.0f, 1);
    game->tex_bg[3] = UTL_PreLoadTim2Tex("", "block1.t2c", 0, 0.0f, 1);
    game->tex_bg[4] = UTL_PreLoadTim2Tex("", "block2.t2c", 0, 0.0f, 1);

    game->spr_bg[0] = Spr_SetSprite(game->tex_bg[0]->raster, "bg_c01");
    game->spr_bg[1] = Spr_SetSprite(game->tex_bg[1]->raster, "bg_c02");
    game->spr_bg[2] = Spr_SetSprite(game->tex_bg[2]->raster, "bg_c03");
    game->spr_bg[3] = Spr_SetSprite(game->tex_bg[3]->raster, "block1");
    game->spr_bg[4] = Spr_SetSprite(game->tex_bg[4]->raster, "block2");

    Cdrom_ReleaseMrgFile();

    game->bg_count = 0;
}

/*
================
game_DispBg

Draws the background. Each kind of screen has its own colours: 0 a match, 1 the characters in the world tour, 2 the
tournaments and the results, 3 the ranking
================
*/
void game_DispBg(Game *game)
{
    int i;
    int col;
    MagCol c[4];
    // col1 for the picture, col2 and col3 for the top and the bottom of the blocks
    static MagCol col1[4] = {
        { 107, 164, 255, 0 },
        { 237, 143, 255, 0 },
        { 114, 255, 201, 0 },
        { 255, 165, 119, 0 }
    };
    static MagCol col2[4] = {
        { 1, 252, 253, 0 },
        { 134, 48, 247, 0 },
        { 59, 189, 125, 0 },
        { 255, 168, 66, 0 }
    };
    static MagCol col3[4] = {
        { 30, 42, 99, 0 },
        { 134, 48, 247, 0 },
        { 59, 189, 125, 0 },
        { 255, 58, 153, 0 }
    };

    if (!game->disp || !game->tex_bg[0]) {
        return;
    }

    col = 0;
    switch (game->phase) {
    case 9:
    case 10:
    case 11:
        col = 0;
        break;
    case 15:
    case 34:
        col = 2;
        break;
    case 39:
        col = 3;
        break;
    case 12:
        if (game->game_mode == 1) {
            col = 1;
        } else {
            col = 0;
        }
        break;
    }

    // ten tiles of 56 pixels, which move down by one in each frame
    for (i = 0; i < 10; i++) {
        float d_r;
        float d_g;
        float d_b;

        d_r = (float) (col3[col].red - col2[col].red) * i / 10.0f;
        d_g = (float) (col3[col].green - col2[col].green) * i / 10.0f;
        d_b = (float) (col3[col].blue - col2[col].blue) * i / 10.0f;
        c[0].red = col2[col].red + (int) d_r;
        // BUG: green and blue of col2 are exchanged here
        c[0].green = col2[col].blue + (int) d_g;
        c[0].blue = col2[col].green + (int) d_b;
        c[1] = c[2] = c[3] = c[0];
        Spr_NormSpr_4col(game->spr_bg[3], 8.0f, i * 56 + game->bg_count - 56, 1.0f, 224, c);
    }

    game->bg_count++;
    if (game->bg_count > 56) {
        game->bg_count = 0;
    }
    c[0] = c[1] = col2[col];
    c[2] = c[3] = col3[col];
    Spr_NormSpr_4col(game->spr_bg[4], 464.0f, 0.0f, 1.0f, 128, c);

    c[0] = c[1] = c[2] = c[3] = col1[col];
    Spr_NormSpr_4col(game->spr_bg[0], 0.0f, 0.0f, 1.0f, 160, c);

    c[0] = c[1] = c[2] = c[3] = col1[col];
    Spr_NormSpr_4col(game->spr_bg[1], 512.0f, 0.0f, 1.0f, 160, c);
}

/*
================
game_TermBg

BUG: forgets the last of the five pictures. No harm: game_DispBg only looks at the first one
================
*/
void game_TermBg(Game *game)
{
    int i;

    UTL_ReleasePreLoadTexOne("bg_c01");
    UTL_ReleasePreLoadTexOne("bg_c02");
    UTL_ReleasePreLoadTexOne("bg_c03");
    UTL_ReleasePreLoadTexOne("block1");
    UTL_ReleasePreLoadTexOne("block2");

    Spr_Delete(game->spr_bg[0]);
    Spr_Delete(game->spr_bg[1]);
    Spr_Delete(game->spr_bg[2]);
    Spr_Delete(game->spr_bg[3]);
    Spr_Delete(game->spr_bg[4]);

    for (i = 0; i < 4; i++) {
        game->tex_bg[i] = NULL;
        game->spr_bg[i] = NULL;
    }
}
