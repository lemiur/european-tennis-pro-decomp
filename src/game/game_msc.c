// game_msc.c -- the music mode: letters stand on the far court, and the player spells a word by hitting them in order
//
// Fifteen stages. msc_q_str is the word and msc_a_str what has been spelt of it. A target is a letter in msc_tgt: a small one
// while it stands, a capital from the hit until it has flown away (msc_tgt_del_timer), 0 when it is gone. msc_rslt is 1 when
// the word is done, 2 after a wrong letter, which starts the stage again, and 3 when no balls are left. The lobster is the
// ball machine; the colour mode has it too.
//
// In this release no menu leads here any more.
//
// The displays are tasks of type 1, on the layouts mg_lay0 to mg_lay5 for play and mr_lay0 for the ranking.

#include "common.h"

// what the targets turn around in some stages
static MagVec rot_cent = { 0.0f, 0.0f, -7.0f };
// By stage: where the targets stand, first those with the letters of the word. The places are numbered from left to right,
// five in a row, from the nearest row on. -1 ends the list
static int panel_tbl[][16] = {
    { 7, 5, 9, -1 },
    { 2, 5, 9, 12, -1 },
    { 5, 9, 12, 2, -1 },
    { 5, 9, 2, 12, -1 },
    { 2, 5, 9, 12, 7, -1 },
    { 0, 4, 10, 14, 7, -1 },
    { 0, 2, 4, 5, 9, 10, 12, 14, -1 },
    { 7, 10, 2, 5, 9, 12, -1 },
    { 0, 2, 4, 5, 9, 10, 12, 14, -1 },
    { 0, 2, 4, 5, 7, 9, 10, 12, 14, -1 },
    { 0, 1, 2, 3, 4, 10, 11, 12, 13, 14, -1 },
    { 10, 12, 14, 6, 8, 0, 2, 4, -1 },
    { 0, 1, 2, 3, 4, 5, 7, 9, 10, 11, 12, 13, 14, -1 },
    { 6, 8, 0, 2, 4, 5, 9, 10, 12, 14, -1 },
    { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, -1 }
};
// the words, four for each stage
static char *question_tbl[] = {
    "ace", "net", "gut", "hit", "let", "lob", "win", "get", "ball", "clay", "game", "lawn", "line", "miss", "draw",
    "shot", "court", "fault", "grass", "poach", "shoes", "slice", "smash", "deuce", "player", "racket", "stroke",
    "tennis", "indoor", "volley", "winner", "impact", "tension", "grommet", "passing", "topspin", "service",
    "western", "doubles", "singles", "approach", "backhand", "baseline", "forehand", "judgment", "linesman",
    "moonball", "overhead", "dropshot", "setpoint", "tiebreak", "chipshot", "worldtour", "advantage", "sweetspot",
    "angleshot", "hardhitter", "hardhitter", "hardhitter", "hardhitter"
};
GameMenuSpriteData msc_sprdata[] = {
    { 0, "bg01", NULL, 1 },
    { 0, "bg02", NULL, 1 },
    { 0, "bg03", NULL, 1 },
    { 0, "bg04", NULL, 1 },
    { 3, "msc_sp", NULL, 1 },
    { -1, "", NULL, 0 }
};
static void *mrgf_address;
static int gid_title;
static int gid_parts;
static int gid_ranking;
static int gid_allclear;

/*
================
game_ReadMscMrgFile
================
*/
void game_ReadMscMrgFile(void)
{
    Cdrom_ReadMrgFile(game_GetDirFileName2("msc.mrg"), 0x100000);
    mrgf_address = Cdrom_GetMrgFileTopAdr();
}

/*
================
game_SetMscSprite
================
*/
void game_SetMscSprite(Game *game)
{
    game_SetupSprite(msc_sprdata);

    gid_title = Layout_InitData(Cdrom_GetMrgFileAdr("mt_lay.lbn"), "mt_lay0");
    Layout_SetDispGroup(gid_title);
    gid_parts = Layout_InitData(Cdrom_GetMrgFileAdr("mg_lay.lbn"), "mg_lay0");
    Layout_SetDispGroup(gid_parts);
    gid_ranking = Layout_InitData(Cdrom_GetMrgFileAdr("mr_lay.lbn"), "mr_lay0");
    Layout_SetDispGroup(gid_ranking);
    gid_allclear = Layout_InitData(Cdrom_GetMrgFileAdr("ma_lay.lbn"), "ma_lay0");
    Layout_SetDispGroup(gid_allclear);

    Layout_UndispAll();
    Layout_SetDispLayout(Layout_GetLayObj("mt_lay0", -1));

    Cdrom_ReleaseMrgFile();
}

/*
================
game_DeleteMscSprite
================
*/
void game_DeleteMscSprite(void)
{
    game_EraseSprite(msc_sprdata);
}

/*
================
game_InitLobster

Loads the ball machine: 0 is the lobster, 1 a part that lobster_r turns, 2 is drawn as a glow
================
*/
void game_InitLobster(Game *game)
{
    static char str[64];
    int i;

    Cdrom_ReadMrgFile("cdrom0:/lobster.mrg", 0x40000);
    UTL_PreLoadTim2Tex("", "lobster", 0, 0.0f, 1);
    for (i = 0; i < 3; i++) {
        sprintf(str, "lobster%d.dff", i);
        game->lobster_clump[i] = UTL_ReadClump(str);
    }
    Cdrom_ReleaseMrgFile();
    SET_VECTOR(&game->lobster_p, 2.0f, 0.0f, -12.8f);
    SET_VECTOR(&game->lobster_r, 60.0f, -5.0f, 0.0f);
}

/*
================
game_TermLobster
================
*/
void game_TermLobster(Game *game)
{
    int i;

    for (i = 0; i < 3; i++) {
        Rwutl_ClumpDestroy(game->lobster_clump[i]);
        game->lobster_clump[i] = NULL;
    }
    UTL_ReleasePreLoadTexOne("lobster");
}

/*
================
game_MusicSetLobsterLight
================
*/
void game_MusicSetLobsterLight(Game *game)
{
    LGT_SetDir(game->mini_game_lgt[1], 0.0f, 0.0f, -1.0f);
    LGT_SetDir(game->mini_game_lgt[2], 2.5f, -4.0f, -6.0f);
    LGT_SetColor(game->mini_game_lgt[0], 0.2f, 0.2f, 0.2f);
    LGT_SetColor(game->mini_game_lgt[1], 0.7f, 0.7f, 0.7f);
    LGT_SetColor(game->mini_game_lgt[2], 1.0f, 1.0f, 1.0f);
    LGT_DisableAll();
    LGT_Enable(game->mini_game_lgt[0]);
    LGT_Enable(game->mini_game_lgt[1]);
    LGT_Enable(game->mini_game_lgt[2]);
}

/*
================
game_DispLobster

Draws the ball machine. It flashes for 15 frames before each ball
================
*/
void game_DispLobster(Game *game)
{
    static float k = 1.0f;
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int alpha;
    MagVec p;
    MagVec p2;
    MagVec r;
    MagVec r2;
    float lgt_k;    // unused as well
    float k2;

    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *) TRUE);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *) TRUE);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *) rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDINVSRCALPHA);
    game_MusicSetLobsterLight(game);
    SET_VECTOR(&p, 0.0f, 0.4f, 0.0f);
    RwV3dAdd(&p, &p, &game->lobster_p);
    SET_VECTOR(&r, 0.0f, 0.0f, 0.0f);
    UTL_DrwClumpK(game->lobster_clump[0], &p, &r, k);

    LGT_SetColor(game->mini_game_lgt[0], 0.25f, 0.0f, 0.25f);
    LGT_DisableAll();
    LGT_Enable(game->mini_game_lgt[0]);
    UTL_ChangeAlpha(game->lobster_clump[2], 230);
    UTL_DrwClumpK(game->lobster_clump[2], &p, &r, k * 1.2f);

    game_MusicSetLobsterLight(game);
    RwV3dAdd(&r2, &r, &game->lobster_r);
    UTL_DrwClumpK(game->lobster_clump[1], &p, &r2, k);

    if (game->trng_ball_wait > 15) {
        alpha = 0;
    } else if (game->trng_ball_wait > 7) {
        alpha = (15 - game->trng_ball_wait) * 15;
    } else {
        alpha = game->trng_ball_wait * 15;
    }
    LGT_SetColor(game->mini_game_lgt[0], 1.0f, 0.5f, 1.0f);
    LGT_DisableAll();
    LGT_Enable(game->mini_game_lgt[0]);
    UTL_ChangeAlpha(game->lobster_clump[2], alpha);
    k2 = k * 1.5f;
    SET_VECTOR(&p2, -0.05f, 0.27f, 0.1f);
    RwV3dAdd(&p2, &p2, &game->lobster_p);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDONE);
    UTL_DrwClumpK(game->lobster_clump[2], &p2, &r, k2);

    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDINVSRCALPHA);
}

/*
================
game_MusicInitDrw

Loads the 26 letters, the can that a letter becomes after a hit (number 26), and the pictures
================
*/
void game_MusicInitDrw(Game *game)
{
    int i;
    static char str[64];
    RwTexture *tex;

    Mem_SetType2(38);
    game_InitLobster(game);

    Cdrom_ReadMrgFile("cdrom0:/msc_tgt.mrg", 0x100000);
    tex = UTL_PreLoadTim2Tex("", "msc_can", 0, 0.0f, 1);
    for (i = 0; i < 26; i++) {
        sprintf(str, "msc_t%02d", i);
        tex = UTL_PreLoadTim2Tex("", str, 0, 0.0f, 1);
        if (tex) {
            RwTextureSetFilterMode(tex, rwFILTERLINEAR);
        }
        sprintf(str, "msc_t%02d.dff", i);
        game->msc_tgt_clump[i] = UTL_ReadClump(str);
        UTL_ChangeAlpha(game->msc_tgt_clump[i], 255);
    }
    game->msc_tgt_clump[i] = UTL_ReadClump("msc_can2.dff");
    Cdrom_ReleaseMrgFile();

    game_ReadMscMrgFile();
    game_SetMscSprite(game);
    Mem_ReturnType2();
}

/*
================
game_MusicTermDrw
================
*/
void game_MusicTermDrw(Game *game)
{
    static char str[64];
    int i;

    TSK_TypeDel(1);
    TSK_TypeDel(6);
    TSK_Exec(1, 0);
    TSK_Exec(6, 0);
    game_DeleteMscSprite();
    for (i = 0; i < 26; i++) {
        Rwutl_ClumpDestroy(game->msc_tgt_clump[i]);
        sprintf(str, "msc_t%02d", i);
        UTL_ReleasePreLoadTexOne(str);
    }
    Rwutl_ClumpDestroy(game->msc_tgt_clump[i]);
    UTL_ReleasePreLoadTexOne("msc_can");
    game_TermLobster(game);
    RwResourcesEmptyArena();
}

/*
================
game_MusicDrwHitEfctTsk

A flat ring that grows and fades where a ball has bounced: work[1] and work[2] are x and z
================
*/
void game_MusicDrwHitEfctTsk(Tsk *tsk)
{
    Game *game;
    MagVec p;
    int alpha;
    float k;
    MagVec s;

    if (tsk->stat == -1 || tsk->stat == -2) {
        TSK_DelSelf(tsk);
        return;
    }

    Mem_SetType2(38);
    game = tsk->ptr;
    SET_VECTOR(&p, tsk->work[1], 0.0f, tsk->work[2]);

    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *) TRUE);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *) TRUE);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *) rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDINVSRCALPHA);
    alpha = MIN(255, 200 - tsk->timer * 20);
    if (alpha < 0) {
        TSK_DelSelf(tsk);
        return;    // BUG: without Mem_ReturnType2
    }

    UTL_ChangeAlpha(game->ball_clump[0], alpha);
    k = tsk->timer * 3.0f;
    SET_VECTOR(&s, k, 1.0f, k);
    UTL_DrwClumpSclV(game->ball_clump[0], &p, NULL, &s, NULL);
    UTL_ChangeAlpha(game->ball_clump[0], 255);
    Mem_ReturnType2();
}

/*
================
game_MusicGenHitEfct
================
*/
void game_MusicGenHitEfct(Game *game, BALL *ball)
{
    Tsk *tsk;
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int j;    // unused as well

    tsk = TSK_Set(6, game_MusicDrwHitEfctTsk);
    if (tsk) {
        tsk->ptr = game;
        tsk->work[0] = 0.0f;
        tsk->work[1] = ball->p.x;
        tsk->work[2] = ball->p.z;
    }
}

/*
================
game_MusicDispRankingTsk

The five best scores, and the player's own as a sixth line if it isn't one of them. work[0] is its place, or -1; a place
blinks
================
*/
void game_MusicDispRankingTsk(Tsk *tsk)
{
    Game *game;
    static char str[16];
    static char numstr[16];
    int s;
    int i;
    int j;
    int n;
    int my_rank;
    int alpha;
    GameMGRanking *p;
    LayObj *obj;
    LayObj *obj2;
    LayObj *parent;

    game = tsk->ptr;
    if (game->game_mode == 5) {
        parent = Layout_GetLayObj("mr_lay0", -1);
    } else {
        parent = Layout_GetLayObj("mr_lay0", -1);    // the same: the colour mode has a task of its own
    }
    if (tsk->stat == -1 || tsk->stat == -2) {
        parent->disp = 0;
        TSK_DelSelf(tsk);
        return;
    }

    Mem_SetType2(38);
    my_rank = (int) tsk->work[0];
    if (tsk->stat == 0) {
        Layout_UndispAll();
        Layout_SetDispLayout(parent);
        p = game->game_mode == 5 ? &game->msc_ranking : &game->shooting_ranking;
        strcpy(numstr, "sc_0");
        if (my_rank < 0) {
            n = 6;
        } else {
            Layout_GetLayObj_NN("mr_lay0", "mr_lay7", 0)->disp = 0;
            n = 5;
        }
        for (i = 0; i < n; i++) {
            if (i < 5) {
                s = MAX(0, p->score[i]);
            } else {
                s = game->mini_score;
            }
            strcpy(str, "mr_lay2");
            str[6] = '2' + i;
            obj = Layout_GetLayObj_NN("mr_lay0", str, 0);
            j = 4;

            do {
                numstr[3] = '0' + s % 10;
                obj2 = Layout_GetLayObj_PN(obj, "sc", j);
                strcpy(obj2->name, numstr);
                obj2->disp = 1;
                s /= 10;
                j--;
            } while (s > 0 && j >= 0);
        }
        tsk->stat++;
    } else {
        if (my_rank >= 0) {
            strcpy(str, "mr_lay2");
            str[6] = '2' + my_rank;
            obj = Layout_GetLayObj_NN("mr_lay0", str, 0);
            alpha = game_CalcBlink(game);
            for (j = 0; j < 7; j++) {
                Layout_GetLayObj_P(obj, j)->col.alpha = MIN(255, (alpha - 127) * 2);
            }
        }
    }
    Mem_ReturnType2();
}

/*
================
game_MusicDispAllClearTsk
================
*/
void game_MusicDispAllClearTsk(Tsk *tsk)
{
    Game *game;
    static char str[16];    // unused in the original as well: the debug info lists it
    int n;    // unused as well: the stack frame has room for it

    if (tsk->stat == -1 || tsk->stat == -2) {
        Layout_SetUndispGroup(gid_allclear);
        TSK_DelSelf(tsk);
        return;
    }

    Mem_SetType2(38);
    game = tsk->ptr;
    if (tsk->stat == 0) {
        Layout_UndispAll();
        Layout_SetDispLayout(Layout_GetLayObj("ma_lay0", -1));
        tsk->stat++;
    }
    Mem_ReturnType2();
}

/*
================
game_MusicDispGetReadyTsk

"Get ready" and the number of the stage, for a second. Nothing else happens until it is gone
================
*/
void game_MusicDispGetReadyTsk(Tsk *tsk)
{
    Game *game;
    static char str[16];
    int n;

    if (tsk->stat == -1 || tsk->stat == -2) {
        TSK_DelSelf(tsk);
        return;
    }

    Mem_SetType2(38);
    game = tsk->ptr;
    if (tsk->stat == 0) {
        Layout_UndispAll();
        Layout_SetDispLayout(Layout_GetLayObj("mg_lay0", -1));

        Layout_GetLayObj("mg_lay0", 0)->disp = 1;
        Layout_GetLayObj("mg_lay0", 3)->disp = 0;
        Layout_GetLayObj("mg_lay0", 4)->disp = 0;
        n = MIN(99, MAX(1, game->msc_stage + 1));
        strcpy(str, "s_0");
        str[2] = '0' + n / 10;
        strcpy(Layout_GetLayObj("mg_lay1", 1)->name, str);
        Layout_GetLayObj("mg_lay1", 1)->disp = 1;
        str[2] = '0' + n % 10;
        strcpy(Layout_GetLayObj("mg_lay1", 2)->name, str);
        Layout_GetLayObj("mg_lay1", 2)->disp = 1;
        tsk->stat++;
    } else if (tsk->timer > 50) {
        Layout_GetLayObj("mg_lay0", 0)->disp = 0;
        TSK_DelSelf(tsk);
    }
    Mem_ReturnType2();
}

/*
================
game_MusicDispStrTsk

The word, dark at first. Each letter lights up when it has been hit. work[0] is how many are lit
================
*/
void game_MusicDispStrTsk(Tsk *tsk)
{
    Game *game;
    static char str[16];
    int n;
    int i;

    if (tsk->stat == -1 || tsk->stat == -2) {
        Layout_GetLayObj("mg_lay0", 1)->disp = 0;
        TSK_DelSelf(tsk);
        return;
    }

    Mem_SetType2(38);
    game = tsk->ptr;
    if (tsk->stat == 0) {
        Layout_GetLayObj("mg_lay0", 1)->disp = 1;
        n = strlen(game->msc_q_str);
        strcpy(str, "al_a");
        for (i = 0; i < n; i++) {
            str[3] = game->msc_q_str[i];
            strcpy(Layout_GetLayObj("mg_lay2", i)->name, str);
            Layout_GetLayObj("mg_lay2", i)->col.red = 128;
            Layout_GetLayObj("mg_lay2", i)->col.green = 128;
            Layout_GetLayObj("mg_lay2", i)->col.blue = 128;
            Layout_GetLayObj("mg_lay2", i)->col.alpha = 128;
            Layout_GetLayObj("mg_lay2", i)->disp = 1;
        }
        for (; i < 10; i++) {
            Layout_GetLayObj("mg_lay2", i)->disp = 0;
        }
        tsk->work[0] = 0.0f;
        tsk->stat++;
    }
    n = strlen(game->msc_a_str);
    if ((int) tsk->work[0] != n) {
        for (i = 0; i < n; i++) {
            Layout_GetLayObj("mg_lay2", i)->col.red = 255;
            Layout_GetLayObj("mg_lay2", i)->col.green = 255;
            Layout_GetLayObj("mg_lay2", i)->col.blue = 255;
            Layout_GetLayObj("mg_lay2", i)->col.alpha = 255;
        }
        tsk->work[0] = n;
    }
    Mem_ReturnType2();
}

/*
================
game_MusicDispBallLeftNumTsk

The balls left, the score and the stage. work[] holds what is shown, so that only changes are written
================
*/
void game_MusicDispBallLeftNumTsk(Tsk *tsk)
{
    Game *game;
    static char str[16];
    int n;
    int i;

    if (tsk->stat == -1 || tsk->stat == -2) {
        Layout_GetLayObj("mg_lay0", 1)->disp = 0;
        Layout_GetLayObj("mg_lay0", 2)->disp = 0;
        Layout_GetLayObj("mg_lay0", 5)->disp = 0;
        TSK_DelSelf(tsk);
        return;
    }

    Mem_SetType2(38);
    game = tsk->ptr;
    if (tsk->stat == 0) {
        Layout_GetLayObj("mg_lay0", 1)->disp = 1;
        Layout_GetLayObj("mg_lay0", 2)->disp = 1;
        Layout_GetLayObj("mg_lay0", 5)->disp = 1;
        tsk->work[0] = -1.0f;
        tsk->work[1] = -1.0f;
        tsk->work[2] = -1.0f;
        tsk->stat++;
    }

    if ((int) tsk->work[0] != game->msc_ball_leftnum) {
        n = MIN(99, MAX(0, game->msc_ball_leftnum));
        strcpy(str, "r_0");
        str[2] = '0' + n / 10;
        strcpy(Layout_GetLayObj("mg_lay3", 1)->name, str);
        Layout_GetLayObj("mg_lay3", 1)->disp = 1;
        str[2] = '0' + n % 10;
        strcpy(Layout_GetLayObj("mg_lay3", 2)->name, str);
        Layout_GetLayObj("mg_lay3", 2)->disp = 1;
        tsk->work[0] = game->msc_ball_leftnum;
    }

    if ((int) tsk->work[1] != game->mini_score) {
        n = MIN(99990, MAX(0, game->mini_score));
        strcpy(str, "ssc_0");
        i = 5;

        do {
            str[4] = '0' + n % 10;
            strcpy(Layout_GetLayObj("mg_lay4", i)->name, str);
            Layout_GetLayObj("mg_lay4", i)->disp = 1;
            n /= 10;
            i--;
        } while (n > 0);
        for (; i > 0; i--) {
            Layout_GetLayObj("mg_lay4", i)->disp = 0;
        }
        tsk->work[1] = game->mini_score;
    }

    if ((int) tsk->work[2] != game->msc_stage) {
        n = MIN(99990, MAX(1, game->msc_stage + 1));
        strcpy(str, "s_num0");
        str[5] = '0' + n % 10;
        strcpy(Layout_GetLayObj("mg_lay5", 2)->name, str);
        Layout_GetLayObj("mg_lay5", 2)->disp = 1;
        str[5] = '0' + n / 10;
        strcpy(Layout_GetLayObj("mg_lay5", 1)->name, str);
        Layout_GetLayObj("mg_lay5", 1)->disp = 1;
        tsk->work[2] = game->msc_stage;
    }
    Mem_ReturnType2();
}

/*
================
game_MusicDispGameOverTsk
================
*/
void game_MusicDispGameOverTsk(Tsk *tsk)
{
    Game *game;
    int t;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    if (tsk->stat == -1 || tsk->stat == -2) {
        TSK_DelSelf(tsk);
        return;
    }

    Mem_SetType2(38);
    game = tsk->ptr;
    if (tsk->stat == 0) {
        Layout_GetLayObj("mg_lay0", 4)->disp = 1;
        tsk->stat++;
    } else if (tsk->timer > 150) {
        Layout_GetLayObj("mg_lay0", 4)->disp = 0;
        TSK_DelSelf(tsk);
    }
    Mem_ReturnType2();
}

/*
================
game_MusicDispMissTsk

"Clear" if work[0] is 0, with 50 points for each ball left, counted one by one (work[1]), else "miss" for a second
================
*/
void game_MusicDispMissTsk(Tsk *tsk)
{
    Game *game;
    int t;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    Mem_SetType2(38);
    game = tsk->ptr;
    if (tsk->stat == -1 || tsk->stat == -2) {
        if (tsk->work[0] == 0.0f && tsk->work[1] > 0.0f) {
            game->mini_score += (int) (tsk->work[1] * 50.0f);
        }
        TSK_DelSelf(tsk);
        return;    // BUG: without Mem_ReturnType2
    }

    if (tsk->stat == 0) {
        if (tsk->work[0] == 0.0f) {
            strcpy(Layout_GetLayObj("mg_lay0", 3)->name, "sp_clear");
        } else {
            strcpy(Layout_GetLayObj("mg_lay0", 3)->name, "sp_miss2");
        }
        Layout_GetLayObj("mg_lay0", 3)->disp = 1;
        tsk->work[1] = game->msc_ball_leftnum;
        tsk->stat++;
    } else {
        if (tsk->work[0] == 0.0f) {
            if (((tsk->timer * 50 / MAIN_GetFPS()) & 3) == 0) {
                if (tsk->work[1] > 0.0f) {
                    game->mini_score += 50;
                    tsk->work[1] = (int) tsk->work[1] - 1;
                }
            }
            if (tsk->work[1] <= 0.0f) {
                Layout_GetLayObj("mg_lay0", 3)->disp = 0;
                TSK_DelSelf(tsk);
            }
        } else {
            if (tsk->timer > 50) {
                Layout_GetLayObj("mg_lay0", 3)->disp = 0;
                TSK_DelSelf(tsk);
            }
        }
    }
    Mem_ReturnType2();
}

/*
================
game_IsMissDisp

Returns TRUE as long as "miss" is on the screen
================
*/
BOOL game_IsMissDisp(Game *game)
{
    Tsk *tsk;

    tsk = TSK_FuncSearch(game_MusicDispMissTsk, 0);
    if (tsk) {
        if (tsk->work[0] != 0.0f) {
            return TRUE;
        }
    }
    return FALSE;
}

/*
================
game_MusicInitLight
================
*/
void game_MusicInitLight(Game *game)
{
    LGT_SetDir(game->mini_game_lgt[1], -0.0f, -0.5f, -1.0f);
    LGT_SetDir(game->mini_game_lgt[2], -1.0f, -0.2f, 0.1f);
    LGT_SetColor(game->mini_game_lgt[0], 0.2f, 0.2f, 0.2f);
    LGT_SetColor(game->mini_game_lgt[1], 0.5f, 0.5f, 0.5f);
    LGT_SetColor(game->mini_game_lgt[2], 1.0f, 1.0f, 1.0f);
}

/*
================
game_MusicDrwTgt

Draws the letters that stand, and a flying can for each one that was hit
================
*/
void game_MusicDrwTgt(Game *game)
{
    MagVec p;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    MagVec r;    // unused as well
    MagVec s;
    int i;
    int t;
    char c;
    float k;
    float k2;
    RpClump *cp;
    RpAtomic *at;

    Mem_SetType2(38);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *) rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDINVSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *) TRUE);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *) TRUE);
    LGT_DisableAll();

    game_MusicInitLight(game);
    LGT_Enable(game->mini_game_lgt[0]);
    LGT_Enable(game->mini_game_lgt[1]);
    LGT_Enable(game->mini_game_lgt[2]);

    for (i = 0; i < 15; i++) {
        c = game->msc_tgt[i];
        if (c == '\0') {
            continue;
        }
        k = game->msc_tgt_scl[i];
        if (c >= 'a') {
            c -= 'a';
            cp = game->msc_tgt_clump[c];
            at = Rwutl_GetFirstAtomic(cp);
            SET_VECTOR(&s, k, k * 0.7f, k);
            UTL_DrwClumpSclV(cp, &game->msc_tgt_p[i], &game->msc_tgt_r[i], &s, NULL);
        } else {
            t = game->msc_tgt_del_timer[i];
            k2 = MIN(1.0f, t / 20.0f);    // not used, like c after the next line
            c -= 'A';
            cp = game->msc_tgt_clump[26];
            SET_VECTOR(&s, k, k * 0.7f, k);

            UTL_DrwClumpSclV(cp, &game->msc_tgt_p[i], &game->msc_tgt_r[i], &s, NULL);

            if (!(game->pause_mode & 1)) {
                RwV3dAdd(&game->msc_tgt_p[i], &game->msc_tgt_p[i], &game->msc_tgt_v[i]);
                game->msc_tgt_v[i].y -= 9.8f / 50.0f / 60.0f;
                game->msc_tgt_r[i].x = UTL_Adj180(game->msc_tgt_r[i].x + 15.0f);
                game->msc_tgt_r[i].y = UTL_Adj180(game->msc_tgt_r[i].y + 2.0f);
                if (--game->msc_tgt_del_timer[i] == 0) {
                    game->msc_tgt[i] = '\0';
                }
            }
        }
    }
    game_DispLobster(game);
    LGT_DisableAll();
    Mem_ReturnType2();
}

/*
================
game_MusicDrwTgtShadow
================
*/
void game_MusicDrwTgtShadow(Game *game)
{
    MagVec p;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    MagVec r;    // unused as well
    MagVec s;
    int i;
    int t;
    char c;
    float k;
    float k2;
    RpClump *cp;
    MagMtx sdw_mtx;
    int alpha;
    int pre_alpha;

    Mem_SetType2(38);
    LGT_DisableAll();
    LGT_Enable(game->mini_game_lgt[0]);
    Magmtx_InitMatrix(&sdw_mtx);
    sdw_mtx.up.x = -1.0f;
    sdw_mtx.up.y = 0.0f;
    sdw_mtx.up.z = 0.5f;
    cp = game->msc_tgt_clump[0];
    alpha = 255;
    for (i = 0; i < 15; i++) {
        c = game->msc_tgt[i];
        if (c == '\0') {
            continue;
        }
        pre_alpha = alpha;
        k = game->msc_tgt_scl[i];
        if (c >= 'a') {
            SET_VECTOR(&s, k, k * 0.7f, k);
            alpha = 128;
        } else {
            t = game->msc_tgt_del_timer[i];
            k2 = MIN(1.0f, t / 20.0f);
            SET_VECTOR(&s, k + 1.0f - k2, k * 0.7f * k2, k + 1.0f - k2);
            alpha = (int) (k2 * 100.0f);
        }
        if (pre_alpha != alpha) {
            UTL_ChangeAlpha(cp, alpha);
        }
        UTL_DrwClumpSclV(cp, &game->msc_tgt_p[i], &game->msc_tgt_r[i], &s, &sdw_mtx);
    }
    UTL_ChangeAlpha(cp, 255);
    Mem_ReturnType2();
}

/*
================
game_MusicShot

The player has hit the ball: it goes on in hit_ball, of which there are eight, and the ball itself is free for the next one
================
*/
void game_MusicShot(Game *game)
{
    BALL *ball;
    int i;

    Mem_SetType2(38);
    ball = &game->ball;
    for (i = 0; i < 8; i++) {
        if (game->hit_ball[i].time < 0) {
            game->hit_ball[i] = *ball;
            game->hit_ball[i].stat = 3;
            break;
        }
    }

    ball->stat = 5;
    ball->time = -1;
    ball->p.z = -100.0f;
    ball->pre_bound_cnt = ball->bound_cnt = 0;
    Mem_ReturnType2();
}

/*
================
game_MusicMoveTgt

Moves the targets, each stage in its own way
================
*/
void game_MusicMoveTgt(Game *game)
{
    int i;
    int j;
    int st;
    int ed;
    MagVec *v;
    MagVec *p;
    MagVec *p2;
    MagVec *r;
    MagVec tmp_p;
    MagVec tmp_v;
    float w;
    float k;
    float k2;
    char c;

    st = -1;
    switch (game->msc_stage) {
    case 2:    // the fourth goes from side to side
        if (game->msc_tgt_del_timer[3]) {
            break;
        }
        p = &game->msc_tgt_p[3];
        v = &game->msc_tgt_v[3];
        w = game->cort.half_width;
        if (v->x == 0.0f) {
            v->x = -0.05f * 60.0f / 50.0f;
        }
        if (v->x > 0.0f) {
            if (p->x > w) {
                v->x *= -1.0f;
            }
        } else {
            if (p->x < -w) {
                v->x *= -1.0f;
            }
        }
        break;
    case 3:    // the first two go away and back
        for (i = 0; i < 2; i++) {
            if (game->msc_tgt_del_timer[i]) {
                continue;
            }
            p = &game->msc_tgt_p[i];
            v = &game->msc_tgt_v[i];
            if (v->z == 0.0f) {
                v->z = -0.05f * 60.0f / 50.0f;
            }
            if (v->z > 0.0f) {
                if (p->z > -3.5f) {
                    v->z *= -1.0f;
                }
            } else {
                if (p->z < -11.5f) {
                    v->z *= -1.0f;
                }
            }
        }
        break;
    case 7:    // two cross the court
        if (game->msc_tgt_del_timer[0] == 0) {
            p = game->msc_tgt_p;
            v = game->msc_tgt_v;
            w = game->cort.half_width;
            if (v->x == 0.0f) {
                v->x = -0.02f * 60.0f / 50.0f;
                v->z = 0.02f * 60.0f / 50.0f;
            }
            if (v->x > 0.0f) {
                if (p->x > w) {
                    v->x *= -1.0f;
                    v->z *= -1.0f;
                }
            } else {
                if (p->x < -w) {
                    v->x *= -1.0f;
                    v->z *= -1.0f;
                }
            }
        }
        if (game->msc_tgt_del_timer[1] == 0) {
            p = &game->msc_tgt_p[1];
            v = &game->msc_tgt_v[1];
            if (v->x == 0.0f) {
                v->x = 0.02f * 60.0f / 50.0f;
                v->z = 0.02f * 60.0f / 50.0f;
            }
            if (v->x > 0.0f) {
                if (p->x > w) {
                    v->x *= -1.0f;
                    v->z *= -1.0f;
                }
            } else {
                if (p->x < -w) {
                    v->x *= -1.0f;
                    v->z *= -1.0f;
                }
            }
        }
        break;
    case 8:    // all go halfway to the centre and back again, in six seconds
        w = 150.0f;
        game->msc_timer %= (int) (w * 2.0f);
        k = game->msc_timer > w ? w * 2.0f - game->msc_timer : game->msc_timer;
        k = 1.0f - k / w * 0.5f;
        for (i = 0; i < 15; i++) {
            if (game->msc_tgt[i] == '\0') {
                continue;
            }
            if (game->msc_tgt_del_timer[i]) {
                continue;
            }
            p = &game->msc_tgt_p[i];
            RwV3dSub(&tmp_p, p, &rot_cent);
            Magvec_ResizeVector(&tmp_p, &tmp_p, game->msc_tgt_d[i] * k);
            RwV3dAdd(p, &tmp_p, &rot_cent);
        }
        game->msc_timer++;
        break;
    case 10:    // every other one goes away and back, the first six against the rest
        w = 150.0f;
        game->msc_timer %= (int) (w * 2.0f);
        k = game->msc_timer > w ? w * 2.0f - game->msc_timer : game->msc_timer;
        k = k / w * 6.0f;
        for (i = 0; i < 15; i++) {
            if (i == 6) {
                k *= -1.0f;
            }
            if (game->msc_tgt_del_timer[i]) {
                continue;
            }
            if (game->msc_tgt[i] == '\0') {
                continue;
            }
            if (i & 1) {
                continue;
            }
            p = &game->msc_tgt_p[i];
            p->z = game->msc_tgt_d[i] - k;
        }
        game->msc_timer++;
        break;
    case 4:    // the targets st to ed go round the centre
        st = 0;
        ed = 3;
        break;
    case 5:
        st = 0;
        ed = 3;
        break;
    case 13:
        st = 0;
        ed = 13;
        break;
    case 14:    // all drift about, and bounce off each other and the edges
        for (i = 0; i < 15; i++) {
            if (game->msc_tgt[i] == '\0') {
                continue;
            }
            c = game->msc_tgt[i];
            if (c < 'a') {
                continue;
            }
            if (game->msc_tgt_del_timer[i]) {
                continue;
            }
            p = &game->msc_tgt_p[i];
            v = &game->msc_tgt_v[i];
            if (fabsf(v->y) > 0.0f) {
                continue;
            }

            for (j = i + 1; j < 15; j++) {
                if (game->msc_tgt_del_timer[j]) {
                    continue;
                }
                if (fabsf(game->msc_tgt_v[j].y) > 0.0f) {
                    continue;
                }

                c = game->msc_tgt[j];
                if (c < 'a') {
                    continue;
                }
                p2 = &game->msc_tgt_p[j];
                if (Magvec_GetDistanceXZ(p, p2) < 1.0f) {
                    RwV3dSub(&tmp_v, p, p2);
                    if (RwV3dDotProduct(v, &tmp_v) <= 0.0f || RwV3dDotProduct(&game->msc_tgt_v[j], &tmp_v) >= 0.0f) {
                        // they come closer: each goes away from the other, with the other's speed
                        k = Magvec_GetSizeVectorXZ(v);
                        k2 = Magvec_GetSizeVectorXZ(&game->msc_tgt_v[j]);
                        RwV3dSub(&tmp_p, p, p2);
                        Magvec_ResizeVector(v, &tmp_p, k2);
                        RwV3dScale(&tmp_p, &tmp_p, -1.0f);
                        Magvec_ResizeVector(&game->msc_tgt_v[j], &tmp_p, k);
                    }
                }
            }
            if (fabsf(p->x) > game->cort.half_width + 0.0f) {
                if (p->x * v->x > 0.0f) {
                    v->x *= -1.0f;
                }
            }
            if (p->z < -11.885f && v->z < 0.0f) {
                v->z *= -1.0f;
            } else if (p->z > -3.0f && v->z > 0.0f) {
                v->z *= -1.0f;
            }
        }
        break;
    }
    if (st >= 0) {
        for (i = st; i <= ed; i++) {
            if (game->msc_tgt_del_timer[i]) {
                continue;
            }
            p = &game->msc_tgt_p[i];
            RwV3dSub(&tmp_p, p, &rot_cent);
            if (game->msc_stage == 13) {
                w = i < st + 2 ? 0.75f : -0.75f;
            } else if (game->msc_stage == 5) {
                w = -0.3f;
            } else {
                w = 0.2f;
            }
            Magvec_RotateY(&tmp_p, &tmp_p, w * 60.0f / 50.0f);
            Magvec_ResizeVector(&tmp_p, &tmp_p, game->msc_tgt_d[i]);
            RwV3dAdd(p, &tmp_p, &rot_cent);
        }
    }
    for (i = 0; i < 15; i++) {
        if (game->msc_tgt[i] == '\0') {
            continue;
        }
        if (game->msc_tgt_del_timer[i]) {
            continue;
        }
        RwV3dAdd(&game->msc_tgt_p[i], &game->msc_tgt_p[i], &game->msc_tgt_v[i]);

        if (game->msc_stage == 9) {
            r = &game->msc_tgt_r[i];
            r->y += 7.0f;
            if (r->y >= 180.0f) {
                r->y -= 360.0f;
            }
        } else if (game->msc_stage == 12) {
            r = &game->msc_tgt_r[i];
            r->y -= i % 3 + 7;
            if (r->y < -180.0f) {
                r->y += 360.0f;
            }
        }
    }
}

/*
================
game_MusicCollision

Tests the balls that the player has hit against the letters
================
*/
void game_MusicCollision(Game *game)
{
    BALL *b;
    int i;
    int j;
    int len;
    MagVec p;
    MagVec p2;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    float r;
    float h;
    float d;
    float k;

    for (i = 0; i < 8; i++) {
        b = &game->hit_ball[i];
        if (b->time < 0 || b->bound_cnt >= 2) {
            continue;
        }
        for (j = 0; j < 15; j++) {
            if (game->msc_tgt[j] == '\0') {
                continue;
            }
            k = game->msc_tgt_scl[j];
            RwV3dSub(&p, &b->p, &game->msc_tgt_p[j]);
            h = k * 1.05f * 0.7f;
            if (p.y >= h) {
                continue;
            }

            if (b->pre_bound_cnt > 0) {
                continue;
            }
            d = Magvec_GetSizeVectorXZ(&p) - 0.0325f;
            r = k * 0.3f;
            if (d > r) {
                continue;
            }

            len = strlen(game->msc_a_str);
            game->msc_a_str[len] = game->msc_tgt[j];
            game->msc_a_str[len + 1] = '\0';
            if (game->msc_a_str[len] != game->msc_q_str[len]) {
                game->msc_rslt = 2;
            } else {
                game->mini_score += 10;
                if (strlen(game->msc_q_str) == len + 1) {
                    game->msc_rslt = 1;
                }
                game->msc_ball_leftnum++;
            }

            game->msc_tgt_del_timer[j] = 20;
            game->msc_tgt[j] -= 'a' - 'A';
            SET_VECTOR(&game->msc_tgt_v[j], 0.0f, 1.0f, -1.7f);
            RwV3dScale(&game->msc_tgt_v[j], &game->msc_tgt_v[j], 0.3f);

            p.y = 0.0f;
            Magvec_ResizeVector(&p, &p, b->spd * 0.25f);
            b->v.x = p.x;
            if (b->v.y < 0.0f) {
                b->v.y *= -0.5f;
            }
            b->v.z = p.z;
            b->pv = b->v;
            game_PlaySe(4000);
            b->bound_cnt = 2;
        }
    }
}

/*
================
game_MscNextStage
================
*/
void game_MscNextStage(Game *game)
{
    Tsk *tsk;

    game->msc_stage++;
    if (game->msc_stage >= 15) {
        tsk = TSK_Set(1, game_MusicDispAllClearTsk);
        if (tsk) {
            tsk->ptr = game;
        }
        game->score_result = 3;
    } else {
        game->score_result = 0;
    }
}

/*
================
game_InitMusicModeWork

Not called in this release
================
*/
void game_InitMusicModeWork(Game *game)
{
    int i;

    Mem_SetType2(38);
    game->score.plyr_num = game->plyr_num = 1;

    game->plyr[0].team = 0;
    game->plyr[1].team = 1;

    game->plyr[0].is_cpu = 0;
    game->plyr[1].is_cpu = 0;

    game->cpu_num = 0;
    game->plyr_ptn = 1;

    game->is_singles = 1;
    game->score.total_set = 1;
    game->score.set_compo = 0;

    game->plyr[0].chara_no = 9;
    game->plyr[1].chara_no = 5;

    game->cort.type = 12;
    for (i = 0; i < game->plyr_num; i++) {
        game->plyr[i].save.face = game->plyr[i].chara_no;
    }
    game->msc_ball_leftnum = 30;
    game->msc_stage = 0;
    game->msc_rslt = 0;
    game->mini_score = 0;

    Mem_ReturnType2();
}

/*
================
game_InitMusicQuestion

Sets up a stage: a new word unless the last one was missed, the letters in their places and the displays
================
*/
void game_InitMusicQuestion(Game *game)
{
    int ptn;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int i;
    int j;
    int k;
    int len;
    int x;
    int y;
    int n;
    char c;
    char used_letter[16];
    int used_letter_num;
    Tsk *tsk;
    float scl;
    MagVec v;

    if (game->msc_stage >= 15) {
        return;
    }
    if (game->msc_rslt == 1) {
        game->msc_ball_leftnum += 3;
    }
    Mem_SetType2(38);
    SET_VECTOR(&game->plyr[0].p, 0.0f, 0.0f, 3.0f);
    game->plyr[0].stat = 4;
    game->trng_ball_wait = 50;
    if (game->msc_rslt != 2) {
        strcpy(game->msc_q_str, question_tbl[game->msc_stage * 4 + RANDOM() % 4]);
    }
    game->msc_a_str[0] = '\0';
    game->msc_rslt = 0;
    game->msc_timer = 0;

    for (i = 0; i < 15; i++) {
        game->msc_tgt[i] = '\0';
    }
    len = strlen(game->msc_q_str);
    used_letter_num = 0;
    if (game->msc_stage < 5) {
        scl = 4.0f;
    } else if (game->msc_stage < 10) {
        scl = 2.5f;
    } else if (game->msc_stage == 13) {
        scl = 2.3f;
    } else {
        scl = 1.5f;
    }

    for (i = 0;; i++) {
        c = '\0';
        if (i < len) {
            c = game->msc_q_str[i];
        } else {
            for (k = 0; k < 1000; k++) {
                c = RANDOM() % 26 + 'a';    // a letter that isn't there yet
                for (j = 0; j < used_letter_num && c != used_letter[j]; j++) {
                    ;
                }
                if (j >= used_letter_num) {
                    break;
                }
            }
        }
        j = panel_tbl[game->msc_stage][i];
        if (j < 0) {
            break;
        }
        game->msc_tgt[i] = c;
        used_letter[used_letter_num++] = c;

        x = j % 5;
        y = j / 5;
        game->msc_tgt_p[i].x = (x - 2) * 2.0f;
        game->msc_tgt_p[i].y = 0.0f;
        game->msc_tgt_p[i].z = -y * 3.9f - 3.5f;
        if (game->msc_stage == 5) {
            game->msc_tgt_p[i].x *= 0.8f;
        }
        SET_VECTOR(&game->msc_tgt_r[i], 0.0f, 0.0f, 0.0f);
        SET_VECTOR(&game->msc_tgt_v[i], 0.0f, 0.0f, 0.0f);
        game->msc_tgt_scl[i] = scl;
        if (game->msc_stage != 10) {
            game->msc_tgt_d[i] = Magvec_GetDistanceXZ(&game->msc_tgt_p[i], &rot_cent);
        } else {
            game->msc_tgt_d[i] = game->msc_tgt_p[i].z;
        }
        game->msc_tgt_del_timer[i] = 0;

        switch (game->msc_stage) {
        case 2:
            if (j == 2) {
                game->msc_tgt_scl[i] = 5.0f;
            }
            break;
        case 4:
            if (j == 7) {
                game->msc_tgt_scl[i] = 2.5f;
            }
            break;
        case 5:
            if (j == 7) {
                game->msc_tgt_scl[i] = 4.4f;
            } else {
                game->msc_tgt_scl[i] = 3.7f;
            }
            break;
        case 11:
            if (j == 2) {
                game->msc_tgt_scl[i] = 3.0f;
            } else if (j < 5) {
                game->msc_tgt_scl[i] = 4.0f;
            } else if (j < 10) {
                game->msc_tgt_scl[i] = 4.0f;
            } else if (j == 12) {
                game->msc_tgt_scl[i] = 7.0f;
            } else {
                game->msc_tgt_scl[i] = 4.0f;
            }
            break;
        }
    }
    if (game->msc_stage != 11) {
        n = i;
    } else {
        n = 3;
    }
    if (game->msc_stage >= 3 && game->msc_stage != 13) {    // the letters change places
        for (i = 0; i < 1000; i++) {
            j = RANDOM() % n;
            k = RANDOM() % n;
            if (j != k) {
                c = game->msc_tgt[j];
                game->msc_tgt[j] = game->msc_tgt[k];
                game->msc_tgt[k] = c;
            }
        }
    }
    if (game->msc_stage == 14) {
        for (i = 0; i < 15; i++) {
            SET_VECTOR(&v, RANDOM() % 100 / 10000.0f + 0.02f, 0.0f, 0.0f);
            Magvec_RotateY(&game->msc_tgt_v[i], &v, RANDOM() % 360);
        }
    }
    TSK_FuncDel(game_MusicDrwHitEfctTsk);
    TSK_FuncDel(game_MusicDispGetReadyTsk);
    TSK_FuncDel(game_MusicDispStrTsk);
    TSK_FuncDel(game_MusicDispBallLeftNumTsk);
    TSK_FuncDel(game_MusicDispMissTsk);
    TSK_FuncDel(game_MusicDispGameOverTsk);

    tsk = TSK_Set(1, game_MusicDispGetReadyTsk);
    if (tsk) {
        tsk->ptr = game;
    }

    tsk = TSK_Set(1, game_MusicDispStrTsk);
    if (tsk) {
        tsk->ptr = game;
    }

    tsk = TSK_Set(1, game_MusicDispBallLeftNumTsk);
    if (tsk) {
        tsk->ptr = game;
    }
    Mem_ReturnType2();
}

/*
================
game_MusicExec

One frame of the game. trng_ball_wait counts down to the next ball, and the path of that is worked out in advance
================
*/
void game_MusicExec(Game *game)
{
    static MagVec fv = { PAL_SPEED(-0.02f), PAL_SPEED(0.106f), PAL_SPEED(0.2f) };
    static MagVec fp = { 1.95f, 0.88f, -12.0f };
    BALL *ball;
    BALL *hb;
    PLYR *plyr;
    int i;
    int cnt;
    int cnt2;
    Tsk *tsk;

    if (game->msc_stage >= 15) {
        return;
    }
    Mem_SetType2(38);

    for (i = cnt = cnt2 = 0; i < 8; i++) {
        hb = &game->hit_ball[i];
        if (hb->time >= 0) {
            if (hb->stat == 5) {
                game_MusicGenHitEfct(game, hb);
                hb->time = -1;
            } else if (hb->stat == 3) {
                hb->stat = 4;
            } else {
                BALL_Move(hb, 0.0f, 1, &game->cort);
                if (hb->bound_cnt > hb->pre_bound_cnt) {
                    game_SndPlayBound(game, hb);
                    hb->stat = 5;
                } else if (hb->bound_cnt > 0) {
                    cnt2++;
                }
            }
            cnt++;
        }
    }

    if (game->msc_rslt) {
        switch (game->msc_rslt) {
        case 1:
            if (++game->timer > 50) {
                game->next_phase = 33;
                if (game->msc_stage + 1 < 15) {
                    game->phase_after_replay = 29;
                } else {
                    game->phase_after_replay = 37;
                }
            }
            break;
        case 2:
            if (++game->timer > 100) {
                game->next_phase = 29;
            }
            break;
        case 3:
            if (++game->timer > 25) {
                game->next_phase = 33;
                game->phase_after_replay = 39;
            }
            break;
        }
        Mem_ReturnType2();
        return;
    }

    game_MusicMoveTgt(game);
    if (TSK_FuncSearch(game_MusicDispGetReadyTsk, 0) || game_IsMissDisp(game)) {
        return;    // BUG: without Mem_ReturnType2
    }

    game_MusicCollision(game);
    if (game->msc_rslt) {
        game->timer = 0;

        tsk = TSK_Set(1, game_MusicDispMissTsk);
        if (tsk) {
            tsk->ptr = game;
            if (game->msc_rslt == 1) {
                if (cnt2 >= 2) {
                    game->msc_ball_leftnum += cnt2 - 1;
                }
                tsk->work[0] = 0.0f;
            } else {
                tsk->work[0] = 1.0f;
            }
        }
        Mem_ReturnType2();
        return;
    }

    ball = &game->ball;
    plyr = game->plyr;
    if (game->msc_ball_leftnum <= 0) {
        if (cnt == 0 && game->ball.stat != 4) {
            tsk = TSK_Set(1, game_MusicDispGameOverTsk);
            if (tsk) {
                tsk->ptr = game;
            }
            game->msc_rslt = 3;
        }
    } else if (--game->trng_ball_wait <= 0) {
        ball->p = fp;
        ball->pp = ball->p;
        ball->v = fv;
        SET_VECTOR(&ball->axis, 1.0f, 0.0f, 0.0f);
        ball->rs = 0.0f;
        BALL_InitShot(ball);
        ball->grav_k = 1.0f;
        ball->spin_type = 0;
        ball->shot_type = 0;
        SET_VECTOR(&ball->top_p, 0.0f, 0.0f, 0.0f);
        ball->stat = 4;

        ball->pv = ball->v;
        *game->antcp_ball = *ball;

        for (i = 1; i < 499; i++) {
            game->antcp_ball[i] = game->antcp_ball[i - 1];
            BALL_Move(&game->antcp_ball[i], 0.0f, 1, &game->cort);
            if (game->antcp_ball[i].pre_bound_cnt == 0 && game->antcp_ball[i].bound_cnt > 0) {
                ball->drop_p = game->antcp_ball[i].p;
                ball->drop_time = i;
            } else if (game->antcp_ball[i].bound_cnt >= 2) {
                ball->drop2_p = game->antcp_ball[i].p;
                ball->drop2_time = i;
                ball->top_p = game->antcp_ball[i].top_p;
                break;
            }
        }

        game->antcp_ball[i].stat = 5;
        game->antcp_time = i;
        game->turn = 0;
        game->shot_cnt = 1;
        game->trng_ball_wait = 0;
        plyr->charge_cnt = game->plyr[0].charge_cnt_rec = 0;
        plyr->lock = 0;
        plyr->swing_cnt = 0;
        plyr->pre_bound_cnt = game->plyr[0].pre_bound_cnt = 0;
        plyr->stat = 4;
        game_NrtSetInfoOut(game, 0, 0, 0, 0);
        game->msc_ball_leftnum--;
        game->trng_ball_wait = 100;
        game_PlaySe(4002);
    } else if (game->trng_ball_wait == 15) {
        Sound_PlaySeParam(4001, 100, 60, 64);
    }
    Mem_ReturnType2();
}
