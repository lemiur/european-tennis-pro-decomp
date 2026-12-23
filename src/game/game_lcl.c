// game_lcl.c -- the play itself: charging, moving, hitting, where the ball goes, faults and points
//
// Lengths are in metres and times in frames, 50 a second. docs/numbers.md has the numbers that all of game/ shares.
//
// A shot begins with a button: charge_btn 0x80 square flat, 0x40 cross slice, 0x20 circle topspin, 0x10 triangle lob.
// charge_cnt counts while it is held; 20 is a full charge, or 10 for a volley or a lob. Letting go moves the count to
// charge_cnt_rec. lock is set when the player can get to the ball and the animation takes over. swing_cnt then counts
// up from 1, and the ball is hit when it reaches impact_cnt.

#include "common.h"

static float game_GetMinPow(PLYR *plyr, float d, float *ang_dst);

// not used
float kk1 = 0.95f;
float kk2 = 0.025f;
float kk3 = 0.0f;
float _ofx = 0.0f;
float _ofy = 0.0f;
float _ofz = 0.0f;

// spin, vertical angle and speed: [stroke, volley, smash, service, drop shot, lob] [flat, slice, topspin]
static SHOT_PARAM game_shot_param[][3] = {
    {
        { PAL_SPEED(300.0f), 10.0f, PAL_SPEED(0.6f) },
        { PAL_SPEED(300.0f), 4.0f, PAL_SPEED(0.45f) },
        { PAL_SPEED(1600.0f), 20.0f, PAL_SPEED(0.5f) }
    },
    {
        { 0.0f, 10.0f, PAL_SPEED(0.55f) },
        { PAL_SPEED(250.0f), 4.0f, PAL_SPEED(0.45f) },
        { 0.0f, 0.0f, PAL_SPEED(0.4f) }
    },
    {
        { PAL_SPEED(50.0f), 10.0f, PAL_SPEED(1.1f) },
        { PAL_SPEED(1700.0f), 4.0f, PAL_SPEED(0.7f) }
    },
    {
        { PAL_SPEED(50.0f), 0.0f, PAL_SPEED(0.78f) },
        { PAL_SPEED(1700.0f), 4.0f, PAL_SPEED(0.7f) },
        { PAL_SPEED(1400.0f), 20.0f, PAL_SPEED(0.65f) }
    },
    {
        { 0.0f, 20.0f, PAL_SPEED(0.4f) },
        { PAL_SPEED(500.0f), 10.0f, PAL_SPEED(0.4f) },
        { PAL_SPEED(700.0f), 10.0f, PAL_SPEED(0.2f) }
    },
    { { PAL_SPEED(700.0f), 50.0f, PAL_SPEED(0.7f) } }
};

// by service form, and last the underhand service: frames before the ball leaves the hand, frames from there to the
// hit, and the ball's speed
static GameTossUpInfo game_toss_up_info[] = {
    { PAL_FRAMES(128), PAL_FRAMES(50), { PAL_SPEED(-0.004f), PAL_SPEED(0.088f), PAL_SPEED(-0.007f) } },
    { PAL_FRAMES(145), PAL_FRAMES(45), { PAL_SPEED(-0.013f), PAL_SPEED(0.087f), PAL_SPEED(-0.004f) } },
    { PAL_FRAMES(84), PAL_FRAMES(65), { -0.0f, PAL_SPEED(0.109f), PAL_SPEED(-0.006f) } },
    { PAL_FRAMES(99), PAL_FRAMES(41), { PAL_SPEED(-0.013f), PAL_SPEED(0.082f), PAL_SPEED(-0.003f) } },
    { PAL_FRAMES(249), PAL_FRAMES(50), { PAL_SPEED(-0.006f), PAL_SPEED(0.091f), PAL_SPEED(-0.012f) } },
    { PAL_FRAMES(19), PAL_FRAMES(29), { PAL_SPEED(-0.009f), PAL_SPEED(0.072f), PAL_SPEED(-0.017f) } },
    { PAL_FRAMES(89), PAL_FRAMES(43), { PAL_SPEED(0.001f), PAL_SPEED(0.087f), PAL_SPEED(-0.007f) } },
    { PAL_FRAMES(159), PAL_FRAMES(47), { PAL_SPEED(0.006f), PAL_SPEED(0.083f), PAL_SPEED(-0.01f) } },
    { PAL_FRAMES(98), PAL_FRAMES(27), { PAL_SPEED(0.016f), PAL_SPEED(0.019f), PAL_SPEED(0.002f) } }
};

// the file of game_CdFopen and game_CdFread
static sceCdlFILE game_fp;
static sceCdRMode game_fp_mode;

/*
================
game_InitWork

Sets up what lasts for the whole run: the options, the capture buffer, the buffers for replays, the characters
================
*/
void game_InitWork(Game *game)
{
    PLYR *plyr;
    int i;
    int j;
    int k;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int sz;
    void *p;
    void *tmp1;
    void *tmp2;
    static int conv_tbl[4] = { 0, 2, 1, 3 };

    game->phase = 0;

    Mem_SetType2(12);    // CAPTURE, see game_DispMemInfo
    game->boot = 1;

    game->movie_no = 0;

    Mem_BackwardSearchSw(0);
    tmp1 = Mem_Alloc(640);
    tmp2 = Mem_Alloc(1024);
    Mem_Free(tmp1);

    game->cap_raster = RwRasterCreate(1024, 256, 16, rwRASTERTYPETEXTURE);
    // the raster is a texture of 1024 by 256, but its pixels are to hold a whole picture
    p = Mem_ReAlloc(game->cap_raster->cpPixels, 640 * 512 * 3);
    if (p != game->cap_raster->cpPixels) {
        DBG_FatalErr("capture realloc error.", p, game->cap_raster->cpPixels, NULL);
    }
    Mem_Free(tmp2);
    game->cap_raster->cpPixels = p;
    game->cap_buf = game->cap_raster->cpPixels;
    game->cap_tex = RwTextureCreate(game->cap_raster);
    RwTextureSetFilterMode(game->cap_tex, rwFILTERLINEAR);
    Mem_BackwardSearchSw(1);
    Mem_SetType2(10);

    PANM_LoadDataStart();

    game->memcard_init = 0;
    game->is_singles = 1;
    game->plyr_num = 2;
    CORT_Init(&game->cort, 5, game->is_singles);

    game->option.change_end_sw = FALSE;
    game->option.stereo_mode = TRUE;
    game->option.advice_sw = TRUE;
    game->option.disp_charge_sw = TRUE;
    game->option.aim_free = TRUE;
    game->option.disp_scope_sw = FALSE;
    game->option.bgm_vol = 3;
    for (i = 0; i < 13; i++) {    // the courts that can be chosen from the start
        game->option.court_sw[i] = 0;
    }
    game->option.court_sw[1] = 1;
    game->option.court_sw[2] = 1;
    game->option.court_sw[5] = 1;
    game->option.court_sw[3] = 1;
    game->option.court_sw[9] = 1;
    // and those that Hard Hitter 2 opens in the world tour
    game->option.court_sw[0] = 1;
    game->option.court_sw[6] = 1;
    game->option.court_sw[7] = 1;
    game->option.court_sw[4] = 1;
    game->option.court_sw[8] = 1;

    game->still_flag = FALSE;
    game->to_modeslct = 0;
    game->demo_flag = 0;
    game->drw_init_stat = 0;
    game->disp = 0;
    game->inchiki_specular = 0;
    game->frame_blur_sw = 0;
    game->rply_watch_ball = 0;
    game->trng_level = 0;
    game->hide_mentality_flag = 0;
    game->disp_help = 0;
    game->disp_quit_yn = 0;
    game->make_pow_tbl_sw = 0;
    game->mc_init = FALSE;
    game->discon = -1;
    game_InitEmotionAnmRecord();
    Score_InitMatch(&game->score);

    Mem_SetType2(11);
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 40; j++) {
            game->bone_frame_ary[i][j] = RwFrameCreate();
        }
    }
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 40; j++) {
            game->boy_bone_frame_ary[i][j] = RwFrameCreate();
        }
    }

    // the fixed buffer: the ball's flight ahead, then the players' replay
    p = Cdrom_GetFixedBufAdr();
    Mem_SetType2(7);
    sz = sizeof(BALL) * 500;
    if (sz > 0x120000) {
        DBG_FatalErr("antcp ball buff too large!!\n", (void *) sz, (void *) 0x120000, NULL);
    }
    game->antcp_ball = p;
    p = (void *) ((int) p + ((sz + 1023) & 0xFFC00));

    Mem_SetType2(8);
    game->plyr_save_buf = Mem_Alloc(sizeof(PLYR_SAVE) * 4);
    for (i = 0; i < 4; i++) {
        game->plyr_save_buf[i].type = -1;
        game->save_seq_no_rec[i] = -1;
    }
    game->save_seq_no = 0;
    Mem_SetType2(9);

    for (i = 0; i < 4; i++) {
        plyr = &game->plyr[i];
        plyr->chara_no = plyr->save.face = i;
        plyr->save.type = 1;
        plyr->save.wear = 10;
        plyr->save.name[0] = '\0';
        plyr->save.lefty = i == 4 || i == 5;    // never: i stops at 3
        plyr->save.fore_type = plyr->save.back_type = plyr->save.weak_side_sgn = 0;
        plyr->cort = &game->cort;
        plyr->score = &game->score;
        plyr->ball = &game->ball;
        plyr->antcp_ball = game->antcp_ball;
        game->chara_lod[i] = game->prev_lod[i] = 0;
        game->anm_stop[i] = 0;
        game->cpu_level[i] = 0;

        j = conv_tbl[i];
        game->rply_anm[j] = p;
        sz = sizeof(GameRplyAnim) * 2400;
        p = (void *) ((int) p + ((sz + 1023) & 0xFFC00));
    }
    sz = (int) p - (int) Cdrom_GetFixedBufAdr();
    if (sz > 0x120000) {
        DBG_FatalErr("fixed buff over!!\n", (void *) sz, (void *) 0x120000, NULL);
    }
    Mem_ReturnType2();
    for (i = 0; i < 4; i++) {
        game->cpu_level_rec[i] = 2;
    }
    game->dbg_csr1 = game->dbg_csr2 = game->dbg_csr3 = 0;
    game->pause_mode = 0;

    MrpKwanInit(2);
    MrpKwanWinCreate(&game->kwin, 770);

    MrpKwanSetWindow(&game->kwin, 580, 150);

    Mem_BackwardSearchSw(0);

    for (i = 0; i < 5; i++) {
        game->msc_ranking.score[i] = (6 - i) * 500;
        game->shooting_ranking.score[i] = (6 - i) * 500;
    }
    game->cam_idx_in_game = 0;
    game_CamSetCurIdx(game, game->cam_idx_in_game);
}

/*
================
game_InitPlyr

Sets up the players for a match, with their partners, opponents, AI and animation
================
*/
void game_InitPlyr(Game *game)
{
    int i;
    int j;
    PLYR *plyr;

    Cdrom_ReadMrgFile("cdrom0:/shotpara.mrg", 0xC800);
    for (i = 0; i < game->plyr_num; i++) {
        plyr = &game->plyr[i];

        switch (game->game_mode) {
        case 4:    // team
            switch (i) {
            case 0:
            case 1:
            case 2:
                PLYR_Init(plyr, i);
                plyr->save.height *= 0.75;    // three small ones against one
                plyr->end = 0;
                break;
            case 3:
                PLYR_Init(plyr, i);
                plyr->end = 1;
                break;
            }
            game->plyr[0].pair = &game->plyr[1];
            game->plyr[1].pair = &game->plyr[2];
            game->plyr[2].pair = &game->plyr[0];
            game->plyr[3].pair = NULL;

            game->plyr[0].opp_plyr = &game->plyr[3];
            game->plyr[1].opp_plyr = &game->plyr[3];
            game->plyr[2].opp_plyr = &game->plyr[3];
            game->plyr[3].opp_plyr = &game->plyr[0];
            break;
        case 3:    // the colour mode
        case 5:    // music
        default:
            PLYR_Init(plyr, i);

            if (game->is_singles) {
                plyr->pair = NULL;
                plyr->opp_plyr = &game->plyr[i ^ 1];
            } else {
                plyr->pair = &game->plyr[i ^ 1];
                plyr->opp_plyr = &game->plyr[(i ^ 2) & 2];
            }
            break;
        }
        if (plyr->is_cpu) {
            if (game->game_mode == 4) {
                plyr->footwork = 1.8f;
            } else {
                plyr->footwork = game->cpu_level[i] * 0.06f + 0.7f;
            }
        }
        game_MakePowDistTbl(game, plyr);

        memset(&game->ai_info[i], 0, sizeof(game->ai_info[i]));
        for (j = 0; j < 4; j++) {
            game->ai_info[i].other_ai[j] = &game->ai_info[j];
        }
        Ai_Init(&game->ai_info[i], plyr);
        game->ai_info[i].panm = &game->panm[i];
        game->ai_info[i].level = game->cpu_level[i];

        PANM_Init(&game->panm[i], plyr, &game->ball, &game->score);
        PANM_SetPosition(&game->panm[i]);

        if (game->game_mode == 1) {
            if (game_GetPlyrEntryTournament(game)->round > 0) {
                continue;
            }
        }
        game_WtClearShotCnt(game, i);
    }
    Cdrom_ReleaseMrgFile();
}

/*
================
game_InitArcadeModeWork

The world tour: one player against the computer. A match is a single tie-break
================
*/
void game_InitArcadeModeWork(Game *game)
{
    game->score.plyr_num = game->plyr_num = 2;
    game->plyr[0].team = 0;
    game->plyr[1].team = 1;
    game->plyr[0].is_cpu = 0;
    game->plyr[1].is_cpu = 1;
    game->cpu_num = 1;
    game->plyr_ptn = 0;
    game->is_singles = 1;
    game->score.total_set = 1;
    game->score.set_compo = 0;
}

/*
================
game_InitTeamModeWork

Three people, who take turns with one player, against the computer. Not called in this release
================
*/
void game_InitTeamModeWork(Game *game)
{
    int i;

    game->score.plyr_num = game->plyr_num = 4;

    game->plyr[0].team = 0;
    game->plyr[1].team = 0;
    game->plyr[2].team = 0;
    game->plyr[3].team = 1;

    game->plyr[0].is_cpu = 0;
    game->plyr[1].is_cpu = 0;
    game->plyr[2].is_cpu = 0;
    game->plyr[3].is_cpu = 1;

    game->plyr[0].cpu_no = 0;
    game->plyr[1].cpu_no = 0;
    game->plyr[2].cpu_no = 0;
    game->plyr[3].cpu_no = 0;

    game->cpu_level[0] = 0;
    game->cpu_level[1] = 0;
    game->cpu_level[2] = 0;
    game->cpu_level[3] = 4;

    game->cpu_num = 1;
    game->plyr_ptn = 6;

    game->is_singles = 0;
    game->score.total_set = 1;
    game->score.set_compo = 0;

    game->plyr[0].chara_no = 11;
    game->plyr[1].chara_no = 14;
    game->plyr[2].chara_no = 12;
    game->plyr[3].chara_no = 3;

    game->plyr[0].save.face = game->plyr[0].chara_no;
    game->plyr[1].save.face = game->plyr[1].chara_no;
    game->plyr[2].save.face = game->plyr[2].chara_no;
    game->plyr[3].save.face = game->plyr[3].chara_no;

    game->cort.type = 2;
    for (i = 0; i < 4; i++) {
        game->plyr[i].save.face = game->plyr[i].chara_no;
    }
}

/*
================
game_InitTeamPlyrPos

PLYR_Init2 for the team mode, where two players wait at the net
================
*/
void game_InitTeamPlyrPos(Game *game)
{
    int i;
    int c;
    float w;
    float h;

    w = game->cort.half_width;
    h = game->cort.length / 2.0f;

    c = 0;
    for (i = 0; i < game->plyr_num; i++) {
        PLYR *plyr;

        plyr = &game->plyr[i];

        if (plyr->is_server) {
            plyr->p.x = plyr->score->plyr_num >= 3 ? w / 2.0f : 0.5f;
            plyr->p.z = h + 0.6f;
            plyr->stat = 0;    // server
        } else if (plyr->is_returner) {
            plyr->p.x = w / 1.5f;
            plyr->p.z = h + 0.5f;

            plyr->stat = 2;    // returner
        } else {
            plyr->p.x = -4.115f / 2.0f - 1.0f + c * 2.0f;
            plyr->p.z = 5.9f;

            plyr->stat = 3;    // at the net
            c++;
        }

        if (ADVANTAGE_COURT(plyr->score)) {
            plyr->p.x *= -1.0f;
        }
        if (plyr->end) {
            plyr->p.x *= -1.0f;
            plyr->p.z *= -1.0f;
        }
        plyr->pp = plyr->p;
    }
}

/*
================
game_GetSpinType

Returns 0 flat, 1 slice or 2 topspin for a button. A smash has no topspin
================
*/
int game_GetSpinType(int btn, int shot_type)
{
    int spin_type;

    if (btn & 0x80) {    // square
        spin_type = 0;
    } else if (btn & 0x40) {    // cross
        spin_type = 1;
    } else {
        spin_type = 2;
    }
    if (shot_type == 2 && spin_type == 2) {
        spin_type = 0;
    }
    return spin_type;
}

/*
================
game_SetServiceTgtBase

The middle of the box that the service has to go into. The left stick only turns the ball's direction later on
================
*/
void game_SetServiceTgtBase(Game *game, PLYR *plyr, MagVec *dst)
{
    float x;
    float z;

    x = 4.115f / 2.0f;
    if (!plyr->drop_shot) {
        if (plyr->spin_type == 2) {
            z = 4.4f;
        } else {
            z = 4.8f;
        }
    } else {    // underhand
        z = 6.4f * 0.7f;
    }
    if (!((game->score.point[0] + game->score.point[1] + plyr->end) & 1)) {
        x *= -1.0f;
    }
    z *= -END_SIGN(plyr);
    dst->x = x;
    dst->y = 0.0f;
    dst->z = z;
}

/*
================
game_SetTgtPos

Turns the left stick into the place where a person's shot should come down: left and right across the court, up and down
from just behind the net to just inside the baseline. How near the net it may be depends on the shot. A slice that is
aimed in front of the service line becomes a drop shot.

In the release of 2001 the block is the else of an `if (0)`. The code switched off there chose between a few fixed places by the
direction of the stick, and used aax, width and len. Nothing here shows whether it is still there
================
*/
void game_SetTgtPos(Game *game, PLYR *plyr)
{
    Ipt *ipt;
    int aax;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int ax;
    int ay;
    float ang;
    float r;
    float width;
    float len;

    if (plyr->is_cpu) {
        return;
    }
    plyr->tgt.y = 0.0f;
    ipt = &game->pad[plyr->no];
    if (plyr->stat == 1) {    // serving
        game_SetServiceTgtBase(game, plyr, &plyr->tgt);
        game->service_ax = ipt->ax;
        game->service_ay = ipt->ay;
        return;
    }

    plyr->drop_shot = 0;

    width = game->cort.width / 2.0f;
    len = 11.885f;
    ax = ipt->ax;
    ay = ipt->ay * -END_SIGN(plyr);
    ang = RAD2DEG(atan2f(ax, ay));
    r = sqrtf(ax * ax + ay * ay);

    {
        float w;
        float h;
        float min;

        ang += 90.0f;
        r = MIN(1.0f, r / 125.0f);
        w = game->cort.half_width;
        plyr->tgt.x = MIN(w - 0.3f, MAX(-(w - 0.3f), -cosf(DEG2RAD(ang)) * r * w * 1.3f));
        h = 5.1925f;    // guess: (11.885 - 0.3 - 1.2) / 2, half the depth that can be aimed at

        plyr->tgt.z = MIN(h - 0.3f, MAX(-(h - 0.3f), sinf(DEG2RAD(ang)) * r * h * 1.3f));
        plyr->tgt.z = plyr->tgt.z + 1.2f + h;
        if (plyr->shot_type == 2) {
            min = 5.0f;
        } else if (plyr->spin_type == 2) {
            min = MAX(1.0f, fabsf(plyr->p.z)) / 8.0f + 2.0f;
        } else if (plyr->spin_type == 0) {
            min = 5.0f;
        } else {
            min = MAX(1.5f, fabsf(plyr->p.z)) / 8.0f + 0.8f;
            if (plyr->tgt.z < 6.4f) {
                plyr->drop_shot = 1;
            }
        }
        plyr->tgt.z = MAX(min, plyr->tgt.z);
    }
    plyr->tgt.z *= -END_SIGN(plyr);
}

/*
================
game_GetCrossIdx

Returns 0 for a straight shot, 1 for one across the court and 2 for one the other way (strg, crss, rvcr)
================
*/
int game_GetCrossIdx(float r, float k)
{
    if (r > k) {
        return 1;
    } else if (-k > r) {
        return 2;
    } else {
        return 0;
    }
}

/*
================
game_GetSkill

Finds the player's record for the shot that is coming, by the angle to the target, and copies it to limit_skill. For the
character that the user has made, the copy is held below the values of the character it plays like, by its level.
The string tables name the four indexes. Nothing prints them any more
================
*/
PLYR_SHOT_PARAM *game_GetSkill(Game *game, PLYR *plyr, PLYR_SHOT_PARAM *limit_skill)
{
    PLYR_SHOT_PARAM *skill;
    PLYR_SHOT_PARAM *src_skill;
    PLYR_SKILL_PARAM *src_skill_tbl;
    BALL *ball;
    float k;
    float ang;
    int a1;
    int a2;
    int a3;
    int a4;
    int a5;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int point_idx;
    MagVec v;
    static char *shot1[] = { "fore", "back" };
    static char *strk2[] = { "rtrn", "rlly" };
    static char *shot3[3] = { "strg", "crss", "rvcr" };
    static char *strk4[5] = { "flat", "slic", "spin", "drop", "lobs" };
    static char *vlly2[] = { "frst", "othr" };
    static char *vlly4[3] = { "nrml", "drop", "lobs" };
    static float lvl_k[5] = { 0.6f, 0.7f, 0.9f, 1.0f, 1.2f };

    ball = &game->ball;
    skill = NULL;
    src_skill_tbl = PLYR_GetSrcSkillTbl(plyr);

    RwV3dSub(&v, &plyr->tgt, &ball->p);
    if (plyr->end) {
        v.x *= -1.0f;
        v.z *= -1.0f;
    }
    ang = RAD2DEG(atan2f(-v.x, -v.z)) * plyr->fore_sgn * HAND_SIGN(plyr);
    a1 = plyr->fore_sgn > 0 ? 0 : 1;

    switch (plyr->shot_type) {
    case 0:
    case 1:
        if (plyr->shot_type == 0) {
            a2 = game->shot_cnt == 1 ? 0 : 1;
        } else {
            if (game->plyr_1st_volley_flag[plyr->no]) {
                a2 = 1;
            } else {
                a2 = 0;
            }
        }
        k = plyr->shot_type == 0 ? 10.0f : 15.0f;
        a3 = game_GetCrossIdx(ang, k);
        a4 = plyr->spin_type;
        if (plyr->shot_type == 0) {
            if (plyr->drop_shot) {
                a4 = 3;
            } else if (plyr->lob_shot) {
                a4 = 4;
            }

            skill = &plyr->save.skill.stroke[a1][a2][a3][a4];
            src_skill = &src_skill_tbl->stroke[a1][a2][a3][a4];
            point_idx = a1 + 1;    // 1 forehand, 2 backhand
        } else {
            if (plyr->drop_shot) {
                a4 = 1;
            } else if (plyr->lob_shot) {
                a4 = 2;
            } else {
                a4 = 0;
            }

            skill = &plyr->save.skill.volley[a1][a2][a3][a4];
            src_skill = &src_skill_tbl->volley[a1][a2][a3][a4];
            point_idx = 3;    // volley
        }
        break;
    case 2:
        a2 = game_GetCrossIdx(ang, 30.0f);
        skill = &plyr->save.skill.smash[a1][a2];
        src_skill = &src_skill_tbl->smash[a1][a2];
        point_idx = 4;    // smash
        break;
    case 3:
        a1 = ang < 0.0f ? 0 : 1;
        a2 = game->score.second_service ? 1 : 0;
        ang = game->service_ax;
        if (plyr->end) {
            ang *= -1.0f;
        }
        a3 = game_GetCrossIdx(ang, 16.0f);
        a4 = plyr->spin_type;
        skill = &plyr->save.skill.serve[a1][a2][a3][a4];
        src_skill = &src_skill_tbl->serve[a1][a2][a3][a4];
        point_idx = 0;    // service
        break;
    }

    if (skill) {
        *limit_skill = *skill;
        if (plyr->chara_no == 16) {    // the one that the user has made
            k = lvl_k[MIN(4, game_GetLevel(plyr->save.skill._point[point_idx]))];
            if (!plyr->lob_shot && !plyr->drop_shot) {
                if (plyr->shot_type == 1) {
                    k = sqrtf(sqrtf(k));
                }
                limit_skill->speed = MIN(k * src_skill->speed, limit_skill->speed);
                limit_skill->spin = MIN(k * src_skill->spin, limit_skill->spin);
            }
            limit_skill->accuracy = MIN(k, limit_skill->accuracy);
        }
    }

    return skill;
}

/*
================
game_SetImpact

The ball is hit. Decides where it is meant to go, how fast, with which spin and how badly it goes wrong, and then
works out its whole flight into game->antcp_ball, one BALL for each frame.

miss says what made the shot harder: 1 a volley from far back, 2 a ball that has only just bounced, 3 little time
since the opponent's shot, 4 a fast ball, 5 a ball that was hard to reach. miss_d, 0 to 1, says how much, and takes
power away. miss_rx and miss_ry are the angles by which the ball leaves its course
================
*/
void game_SetImpact(Game *game, PLYR *plyr)
{
    static PLYR_SHOT_PARAM under_sv_skill_param = { 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0, 0 };
    static float cpu_miss_k_tbl[9] = { 2.0f, 1.7f, 1.4f, 1.2f, 1.0f, 0.8f, 0.6f, 0.5f, 0.4f };
    MagVec v;
    MagVec v2;
    MagVec a;
    MagVec min_v;
    MagVec min_p;
    MagVec tgt;
    MagVec tgt0;
    float r;
    float r2;
    float rx;
    float rx2;
    float rx3;
    float ry;
    float d;
    float d1;
    float d2;
    float d3;
    float d4;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    float min_d;
    float max_cnt;
    float pow_rate;
    float k;
    float k2;
    float t;
    float t2;
    float f;
    float f2;
    float f3;
    float max;
    float pow_base;
    float spd;
    float h;
    float h2;    // unused as well
    float x;
    float y;
    float z;
    float chk_net_ofst;
    float miss_d;
    float miss_rx;
    float miss_ry;
    float accu;
    float conc_k;
    float xz_spd;    // unused as well
    float cmp_z;
    int try_cnt;
    int try_cnt_max;
    int i;
    int pre_bound;    // unused as well
    int miss;
    int shot_dist;
    int passing;
    int handi;
    int cpu_level;
    int far_shot;
    int old_powerful_shot;
    int in_flag;
    int out_flag;
    BOOL limitter;
    BOOL chain_volley;
    BOOL force_single_hand;
    BOOL change_volley;
    BOOL powerful_ok;
    BOOL powerful;
    BOOL mucha;
    BALL *ball;
    BALL *ball0;
    BALL *ball1;
    BALL *old_ball;
    SHOT_PARAM *base_param;
    PLYR_SHOT_PARAM *skill_param;
    PLYR_SHOT_PARAM limit_skill;
    static PLYR_SHOT_PARAM tmp_skill_param = { 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0, 0 };
    PANM *panm;

    panm = &game->panm[plyr->no];

    if (plyr->is_cpu) {
        cpu_level = game->ai_info[plyr->no].level;
    } else {
        cpu_level = 0;
    }
    ball = &game->ball;
    old_ball = &game->old_ball;
    if (old_ball->bound_cnt == 0) {
        old_powerful_shot = old_ball->powerful;
    } else {
        old_powerful_shot = 0;
    }
    if (plyr->shot_type != 3) {
        if (Magvec_GetDistance(&ball->p, &plyr->hit_p) < 1.0f) {
            ball->p = plyr->hit_p;
        }
    }
    plyr->pre_bound_cnt = old_ball->bound_cnt;
    spd = Magvec_GetSizeVectorXZ(&old_ball->v);
    if (plyr->charge_cnt > 0) {
        plyr->charge_cnt_rec = plyr->charge_cnt;
        plyr->charge_cnt = 0;
    }
    if (panm->index == 189) {    // m152
        plyr->fore_sgn = -1;
    }
    change_volley = FALSE;
    mucha = FALSE;
    far_shot = 0;
    force_single_hand = FALSE;
    shot_dist = 1;    // how far the player had to reach, 1 to 4

    // a stroke may have become a half volley, and a far reach costs power
    if (plyr->shot_type == 1 || plyr->shot_type == 0) {
        if (plyr->shot_type == 0 && panm->shot.pickup) {
            if (plyr->spin_type != 1) {
                change_volley = TRUE;
            }
        }
        if (panm->shot.change_volley) {
            if (game->shot_cnt == 1) {    // both arms are the same in the original
                if (plyr->spin_type != 1) {
                    change_volley = TRUE;
                }
            } else {
                if (plyr->spin_type != 1) {
                    change_volley = TRUE;
                }
            }
        } else if (plyr->shot_type == 2) {    // never: this is about strokes and volleys
            if (plyr->spin_type == 2 || (plyr->spin_type == 1 && plyr->fore_sgn < 0)) {
                plyr->spin_type = 0;
            }
        } else if (panm->shot.special) {
            plyr->spin_type = 0;
        }
        if (change_volley) {
            plyr->shot_type = 1;
            if (game->game_mode) {
                plyr->spin_type = 1;
            }
        }
        if (plyr->shot_type == 1 && plyr->spin_type == 2) {
            chain_volley = TRUE;
        } else {
            chain_volley = FALSE;
        }

        shot_dist = panm->shot.level;
        if (shot_dist >= 4) {
            if (plyr->spin_type == 1) {
                far_shot = 1;
            } else {
                far_shot = 2;
            }
        } else if (shot_dist >= 3) {
            if (plyr->spin_type == 2) {
                far_shot = 1;
            }
        }
        if (shot_dist >= 4 && plyr->fore_sgn < 0 && plyr->spin_type != 1 && plyr->save.back_type == 0) {
            force_single_hand = TRUE;
        }
        if (plyr->is_cpu) {
            if (fabsf(game->ai_info[plyr->no].tgt_z) < 3.0f && plyr->spin_type == 1) {
                plyr->drop_shot = 1;
            }
        }
    } else {
        plyr->lob_shot = plyr->drop_shot = 0;
    }
    plyr->change_volley = change_volley;

    // the fewer lamps of concentration are lit, the greater the error. i is their number less one
    i = MAX(0, MIN(2, (int) (plyr->concentration * 2.5f)));
    if (plyr->shot_type == 3) {
        if (i == 0) {
            conc_k = 2.0f;
        } else if (i == 1) {
            conc_k = 1.0f;
        } else {
            conc_k = 0.5f;
        }
    } else {
        if (i == 0) {
            conc_k = 3.0f;
        } else if (i == 1) {
            conc_k = 1.0f;
        } else {
            conc_k = 0.25f;
        }
    }

    miss_rx = miss_ry = 0.0f;
    miss = 0;
    miss_d = 0.0f;
    if (plyr->shot_type != 3 && plyr->shot_type != 2) {
        if (old_ball->bound_cnt == 0) {    // a volley
            f = 6.9f;
            h = plyr->save.height * 1.15f * 0.7f;
            if (fabsf(plyr->p.z) > f && ball->p.y <= h) {
                miss_d = MIN(1.0f, (fabsf(plyr->p.z) - f) * 2.0f / 11.885f);
                f = MIN(1.0f, spd / 0.4f);
                miss_d *= f;
                miss = 1;
            }
        } else if (!plyr->lob_shot) {
            t = old_ball->time - old_ball->drop_time;
            if (change_volley) {
                f = plyr->save.skill.half_volley;
            } else {
                f = plyr->save.skill.rising_shot;
            }
            if (old_ball->shot_type == 3) {
                t2 = 30.0f - f * 5.0f;
                y = plyr->save.height * (0.7f - f * 0.3f);
                f = old_ball->v.y - 0.015f;
            } else {
                t2 = 15.0f - f * 5.0f;
                y = plyr->save.height * (0.7f - f * 0.3f);
                f = old_ball->v.y - 0.03f;
            }
            rx = RAD2DEG(atan2f(MAX(0.0f, f), MAX(0.0001f, spd)));

            if (old_ball->p.y < y && t >= 0.0f && t < t2 && rx > 10.0f) {
                f = MIN(20.0f, rx) / 60.0f;
                d = (f + 0.5f) * (t2 + 5.0f - t) / t2;
                miss = 2;
            }
            if (miss) {
                if (change_volley) {
                    d /= plyr->save.skill.half_volley * 2.0f;
                } else {
                    d /= plyr->save.skill.rising_shot * 2.0f;
                }
                if (plyr->spin_type == 1) {
                    miss_d *= 0.5f;    // BUG: lost in the next line. Probably d
                }
                miss_d = MIN(1.0f, d);
            }
        }

        // how much sooner than usual the ball has come
        if (old_ball->shot_type == 3) {
            t = 30 - old_ball->time;
        } else {
            t = 40 - old_ball->time;
        }
        if ((old_powerful_shot || old_ball->shot_type == 2) && fabsf(plyr->p.z) < 7.4f && game->game_mode != 4) {
            t += 5.0f;
        }
        if (plyr->is_cpu) {
            t -= cpu_level / 2;
        }

        if (t > 5.0f) {
            t = MIN(20.0f, t - 5.0f) / 20.0f;
            if (old_ball->bound_cnt == 0) {    // both arms are the same in the original
                miss_rx = RANDOM() % 200 * 0.1f;
            } else {
                miss_rx = RANDOM() % 200 * 0.1f;
            }
            miss_rx *= -t;
            miss_ry = (RANDOM() % 100 - 50) * 0.2f * t;
            if (miss == 0) {
                miss_d = t;
                miss = 3;
            }
        }

        // how much faster than usual the ball is
        f = Magvec_GetSizeVectorXZ(&old_ball->v);
        if (plyr->shot_type == 0) {
            if (plyr->spin_type == 1 || plyr->charge_cnt_rec < 10.0f) {
                f -= 0.8f;
            } else {
                f -= 0.4f;
            }
        } else {
            f -= 0.4f;
        }
        if (f > 0.0f) {
            max = 0.8f;
            f = MIN(f, max) / max;
            if (miss == 3) {
                miss_rx *= f + 1.0f;
                miss_ry *= f + 1.0f;
                miss_d = MAX(miss_d, f);
            } else {
                miss_rx = (RANDOM() % 200 - 100) * 0.01f * f * 4.0f;
                miss_ry = (RANDOM() % 200 - 100) * 0.01f * f * 4.0f;
                if (miss == 0) {
                    miss_d = f;
                    miss = 4;
                }
            }
        } else if (far_shot) {
            if (miss == 3) {
                miss_rx *= far_shot;
                miss_ry *= far_shot;
            } else {
                miss_ry = (RANDOM() % 200 - 100) * 0.03f;
                if (miss == 0) {
                    miss_d = far_shot * 0.1f;
                    miss = 5;
                }
            }
        }
    }
    if (!plyr->drop_shot) {    // a shot that is hardly charged is safer
        k = plyr->shot_type == 1 || plyr->lob_shot ? 0.5f : 1.0f;
        k = plyr->charge_cnt_rec / (k * 20.0f);
        k = MAX(0.2f, MIN(1.0f, k));
        miss_d *= k;
    }

    if (plyr->is_cpu) {
        miss_d *= cpu_miss_k_tbl[cpu_level];
    }

    // the target
    if (plyr->shot_type == 3) {
        if (plyr->is_cpu) {
            tgt.x = game->ai_info[plyr->no].tgt_x * END_SIGN(plyr);
            tgt.z = -fabsf(game->ai_info[plyr->no].tgt_z) * END_SIGN(plyr);
            if (!game->is_singles) {
                if (fabsf(tgt.x) > 4.115f * 0.7f) {
                    tgt.x *= 0.8f;
                }
                if (fabsf(tgt.z) > 6.4f * 0.7f) {
                    tgt.z *= 0.8f;
                }
            }
        } else {
            game_SetServiceTgtBase(game, plyr, &tgt);
        }
    } else {
        if (plyr->is_cpu) {
            tgt.x = game->ai_info[plyr->no].tgt_x * END_SIGN(plyr);
            tgt.z = -fabsf(game->ai_info[plyr->no].tgt_z) * END_SIGN(plyr);
            if (game->game_mode == 0) {
                tgt.x *= 0.8f;
            }
        } else {
            tgt = plyr->tgt;
        }
        if (plyr->lob_shot) {
            tgt.z = (11.885f - 0.3f) * -END_SIGN(plyr);
        }
    }
    tgt.y = 0.0f;
    if (miss) {
        if (plyr->lob_shot) {
            if (old_ball->bound_cnt == 0) {
                miss_d *= 0.9f;
            } else {
                miss_d *= 0.7f;
            }
        } else {
            f = 1.2f;
            d = plyr->drop_shot ? 4.4f : 6.4f - 3.0f;
            f = (fabsf(tgt.z) - d) * (f - MIN(1.0f, miss_d * 5.0f * conc_k)) / f + d;
            tgt.z = f * SIGN(tgt.z);
        }
    }
    if (change_volley && !plyr->lob_shot && fabsf(tgt.z) > 11.885f - 3.0f) {
        tgt.z *= 0.8f;
    }

    // the axis of the spin, as seen by a right-handed player
    if (plyr->spin_type == 1) {
        if (plyr->shot_type == 2 || plyr->shot_type == 3) {
            SET_VECTOR(&a, 0.0f, 1.0f, 0.0f);
        } else {
            SET_VECTOR(&a, 1.0f, 0.0f, 0.0f);
        }
    } else {
        if (plyr->shot_type == 3 && plyr->spin_type == 2) {
            if (plyr->drop_shot) {
                SET_VECTOR(&a, 0.3f, -1.0f, 0.0f);
            } else {
                SET_VECTOR(&a, -1.0f, 0.3f, -0.2f);
            }
            Magvec_NormalVector(&a, &a);
        } else {
            SET_VECTOR(&a, -1.0f, 0.0f, 0.0f);
        }
    }
    a.y *= HAND_SIGN(plyr);
    a.z *= HAND_SIGN(plyr);
    if (plyr->lob_shot) {
        base_param = game_shot_param[5];
    } else if (plyr->drop_shot && (plyr->shot_type == 0 || plyr->shot_type == 3)) {
        base_param = &game_shot_param[4][plyr->spin_type];
    } else {
        base_param = &game_shot_param[plyr->shot_type][plyr->spin_type];
    }
    rx = base_param->rx;
    if (plyr->drop_shot && plyr->shot_type == 3) {
        skill_param = &under_sv_skill_param;
        limit_skill = *skill_param;
    } else {
        if (game->game_mode == 0 && plyr->no == 0) {    // the pupil in the training
            skill_param = &tmp_skill_param;
            limit_skill.speed = 0.8f;
            limit_skill.spin = 1.0f;
            limit_skill.accuracy = 0.5f;
        } else {
            skill_param = game_GetSkill(game, plyr, &limit_skill);
        }
    }
    accu = limit_skill.accuracy;
    ball->rs = base_param->rs * limit_skill.spin;
    if (plyr->lob_shot && plyr->shot_type == 1) {
        ball->rs = 0.0f;
    }
    if (ball->rs == 0.0f) {
        ball->rs = (RANDOM() % 500 + 500) / 100.0f;
    }

    // topspin is hard to give to a ball that slides, or to one that is hit with one hand from far away
    k = 1.0f;
    if (plyr->spin_type == 2 && old_ball->slip && old_ball->time - old_ball->drop_time < 20) {
        k *= 0.5f;
    }

    if (plyr->spin_type == 2 && plyr->fore_sgn < 0 && (shot_dist >= 4 || force_single_hand)) {
        k *= 0.3f;
    }

    if (k < 1.0f) {
        ball->rs *= k;
        if (plyr->is_cpu) {
            if (fabsf(tgt.z) < 11.885f - 2.0f) {
                tgt.z = SIGN(tgt.z) * (11.885f - 1.0f);
            }
        }
    }
    if (game->game_mode == 0 && plyr->no == 1) {    // the coach
        if (game->trng_level >= 10) {
            plyr->save.skill.rising_shot = 0.2f;
        }
        if (game->trng_level == 5) {
            miss = 0;
        }
    }

    // the power, and whether the shot becomes a powerful one: fully charged, without trouble, from a good position
    k = plyr->shot_type == 1 || plyr->lob_shot ? 0.5f : 1.0f;
    if (plyr->is_cpu) {
        plyr->charge_cnt_rec = (int) (plyr->charge_cnt_rec * k);
    }
    max_cnt = k * 20.0f;
    powerful = FALSE;
    f = 1.0f;
    if (miss) {
        f = (1.0f - miss_d) * 0.8f + 0.2f;
    } else if (!change_volley && !force_single_hand && plyr->charge_cnt_rec >= max_cnt) {
        if (plyr->shot_type == 0) {
            h = plyr->save.height * 1.15f * 0.4f;
        } else {
            h = plyr->save.height * 1.15f * 0.7f;
        }
        powerful_ok = FALSE;
        if (shot_dist < 2 && plyr->shot_type == 0) {
            if (plyr->spin_type == 0 || plyr->spin_type == 2) {
                if (fabsf(ball->p.z) < 6.4f) {
                    powerful_ok = TRUE;
                } else if (panm->shot.start_time < 0.01f && panm->shot.speed <= 1.0f && !panm->shot.pass_by_lob) {
                    powerful_ok = TRUE;
                }
            }
        } else if (shot_dist < 4 && plyr->shot_type == 1) {
            powerful_ok = TRUE;
        }
        if (game->game_mode == 0) {
            if (game->trng_level == 5 && plyr->no == 0) {
                powerful_ok = FALSE;
            } else if (game->trng_level == 11 && plyr->no == 1) {
                powerful_ok = FALSE;
            }
        }
        if (plyr->is_cpu && cpu_level < 3) {
            powerful_ok = FALSE;
        }
        if (plyr->lob_shot) {
            powerful_ok = FALSE;
        }
        if (game->game_mode == 1 && plyr->chara_no == 16) {    // has to be learned in the world tour
            if (plyr->fore_sgn > 0) {
                i = 1;
            } else {
                i = 2;
            }
            i = game_GetLevel(plyr->save.skill._point[i]);
            if (i <= 0) {
                powerful_ok = FALSE;
            } else if (i < 2 && plyr->spin_type == 2) {
                powerful_ok = FALSE;
            }
        }
        if (powerful_ok) {
            if (plyr->spin_type == 0 && ball->p.y > h) {    // a flat shot at a high ball
                if (fabsf(plyr->p.z) < 8.4f) {
                    f *= 2.0f;
                    ball->rs += 600.0f;
                } else {
                    if (ball->shot_type == 3) {
                        f *= 1.3f;
                    } else if (ball->p.y > h * 1.3f) {
                        f *= 1.7f;
                    } else {
                        f *= 1.5f;
                    }
                    ball->rs += 250.0f;
                }
                if (!game->is_singles || fabsf(plyr->opp_plyr->p.z) < 8.4f) {
                    f *= 1.5f;
                    ball->rs += 250.0f;
                }
                powerful = TRUE;
            } else if ((plyr->spin_type == 0 || plyr->spin_type == 2) && plyr->shot_type == 0 && !plyr->lob_shot) {
                cmp_z = 8.4f;
                if (fabsf(ball->p.z) < cmp_z) {    // more spin brings a hard shot from near the net down in time
                    if (plyr->spin_type == 0) {
                        f *= 1.2f;
                    } else {
                        f *= 1.3f;
                    }
                    k = MAX(0.0f, (11.885f - fabsf(tgt.z)) / 11.885f);
                    ball->rs += k * 500.0f;

                    k = MAX(0.0f, (cmp_z - fabsf(ball->p.z)) / cmp_z);
                    ball->rs += k * 1000.0f;

                    k = MAX(0.0f, (1.067f - ball->p.y) / 1.067f);
                    k *= plyr->spin_type == 0 ? 1000.0f : 500.0f;
                    ball->rs += k;
                    powerful = TRUE;
                } else if ((!game->is_singles || fabsf(plyr->opp_plyr->p.z) < 8.4f) && plyr->spin_type == 2
                        && fabsf(tgt.z) < 7.4f && (panm->shot.speed <= 0.3f
                        || (!ball->slip && panm->shot.speed <= 0.5f))) {
                    f *= 1.3f;
                    powerful = TRUE;

                    k = MAX(0.0f, (11.885f - fabsf(tgt.z)) / 11.885f);
                    ball->rs += k * 700.0f;

                    k = MAX(0.0f, (6.4f - fabsf(ball->p.z)) / 6.4f);
                    ball->rs += k * 1000.0f;

                    k = MAX(0.0f, (1.067f - ball->p.y) / 1.067f);
                    k *= plyr->spin_type == 0 ? 1000.0f : 700.0f;
                    ball->rs += k;
                }
            }

            if (powerful) {
                tgt.x *= 0.9f;
            }
        }
    }
    if (plyr->lob_shot) {
        f = 1.0f;
    }

    plyr->charge_cnt_rec = MIN((int) (f * max_cnt), plyr->charge_cnt_rec);
    switch (plyr->lob_shot) {
    case 0:
        if (shot_dist >= 4 && plyr->shot_type == 1) {
            if (!plyr->is_cpu || cpu_level < 8) {
                plyr->charge_cnt_rec = (int) (max_cnt * 0.3f);
            }
        } else if (plyr->shot_type == 3) {
            if (plyr->drop_shot) {
                plyr->charge_cnt_rec = (int) max_cnt;
            }
        } else if (plyr->drop_shot) {
            plyr->charge_cnt_rec = MAX(4, plyr->charge_cnt_rec);
            if (miss == 4) {
                f = plyr->charge_cnt_rec + miss_d * max_cnt * 0.5f;
                plyr->charge_cnt_rec = (int) MIN(max_cnt, f);
            }

            tgt.z += accu * 1.5f * END_SIGN(plyr);
            if (tgt.z * END_SIGN(plyr) > -0.5f) {
                tgt.z = -0.5f * END_SIGN(plyr);
            }
        } else {
            if (plyr->spin_type == 1 && plyr->shot_type == 0) {    // both arms are the same in the original
                plyr->charge_cnt_rec = MAX(3, plyr->charge_cnt_rec);
            } else {
                plyr->charge_cnt_rec = MAX(3, plyr->charge_cnt_rec);
            }
            if (plyr->shot_type == 0) {
                h = plyr->save.height * 1.15f;
                if (plyr->fore_sgn < 0 && plyr->spin_type == 0 && plyr->save.back_type == 1) {
                    h *= 0.7f;
                }
                if (ball->p.y > h) {
                    plyr->charge_cnt_rec = MIN((int) (max_cnt * 0.7f), plyr->charge_cnt_rec);
                }

                if (far_shot > 0 && plyr->spin_type != 1) {
                    plyr->charge_cnt_rec = MIN((int) (max_cnt * (far_shot < 2 ? 0.8f : 0.6f)), plyr->charge_cnt_rec);
                }
                if (panm->shot.special) {
                    plyr->charge_cnt_rec = MIN((int) (max_cnt * 0.7f), plyr->charge_cnt_rec);
                }
            }
            if (!(shot_dist < 2 && panm->shot.start_time < 0.01f && panm->shot.speed <= 1.0f)) {
                if (fabsf(tgt.z) > 11.885f - 2.0f) {
                    tgt.z = (11.885f - 2.0f + RANDOM() % 185 / 100.0f) * SIGN(tgt.z);
                }
            }
        }
        break;
    }

    // from inside the court a hard shot at a low ball can't come down in time, so it loses power
    limitter = FALSE;
    if (fabsf(plyr->p.z) < 9.4f) {
        limitter = TRUE;
    }

    if (powerful || plyr->lob_shot || plyr->drop_shot || game->game_mode == 5 || game->game_mode == 3) {
        limitter = FALSE;
    }

    if (limitter) {
        h = CORT_GetNetHeight(&game->cort, ball->p.x) - ball->p.y;

        if (plyr->shot_type == 1) {
            f = plyr->spin_type == 0 ? 0.1f : 0.15f;
        } else {
            f = 0.1f;
        }
        k2 = plyr->charge_cnt_rec / max_cnt;
        if (k2 > f) {
            rx3 = RAD2DEG(atan2f(h, fabsf(ball->p.z))) + 1.0f;
            if (rx3 > 0.0f) {
                rx2 = MIN(17.0f, rx3) / 17.0f;
                if (fabsf(tgt.z) > 8.4f) {
                    tgt.z += rx2 * 2.0f * END_SIGN(plyr);
                }
                rx2 = 1.0f - rx2;
                f2 = rx2 * 0.6f + 0.1f;
                f3 = f2 + (k2 - f2) * 0.25f;
                plyr->charge_cnt_rec = (int) MIN(plyr->charge_cnt_rec, max_cnt * f3);
                tgt.x *= f3 * 0.4f + 0.6f;
                mucha = TRUE;
            }
        }
    }

    if (change_volley) {
        if (old_ball->shot_type == 3) {
            plyr->charge_cnt_rec = (int) MIN(max_cnt * 0.6f, plyr->charge_cnt_rec);
        } else {
            plyr->charge_cnt_rec = (int) MIN(max_cnt * 0.5f, plyr->charge_cnt_rec);
        }
    } else if (force_single_hand) {
        plyr->charge_cnt_rec = (int) MIN(max_cnt * 0.5f, plyr->charge_cnt_rec);
    }

    // speed, spin and direction of a shot without errors
    plyr->tgt = tgt;
    RwV3dSub(&v, &tgt, &ball->p);
    d = Magvec_GetSizeVectorXZ(&v);

    Magvec_NormalVector(&v, &v);
    r = RAD2DEG(atan2f(-v.x, -v.z));
    Magvec_RotateY(&ball->axis, &a, r);
    Magvec_NormalVector(&ball->axis, &ball->axis);
    d2 = d / 23.77f;
    pow_rate = plyr->charge_cnt_rec / max_cnt;
    if (!powerful) {
        if (old_powerful_shot || old_ball->shot_type == 2) {
            pow_rate = 0.4f;
        }
    }
    ball->rs *= pow_rate;
    if (plyr->shot_type == 2) {
        z = MIN(0.1f, sqrtf(d2) * 0.1f) + 0.9f;
        plyr->power = MIN(1.0f, z * 0.7f + pow_rate * 0.3f);
    } else if (plyr->shot_type == 3) {
        plyr->power = pow_rate * 0.6f + 0.6f - RANDOM() % 300 / 10000.0f
                + MAX(0, MIN(2, (int) (plyr->concentration * 2.5f))) / 20.0f;
    } else {
        pow_base = game_GetMinPow(plyr, d, &rx);
        if (plyr->drop_shot) {
            plyr->power = MIN(1.0f, pow_base * (pow_rate * 0.2f + 0.9f));
        } else if (plyr->lob_shot) {
            plyr->power = pow_base * (MIN(0.15f, pow_rate * 0.15f) + 0.88f);
            rx = 40.0f;
        } else {
            if (plyr->shot_type == 0) {
                plyr->power = MIN(2.0f, pow_base + (1.0f - pow_base) * pow_rate);
            } else {
                plyr->power = MIN(2.0f, pow_base * (pow_rate + 0.9f));
            }
            if (!powerful) {
                plyr->power = MIN(1.0f, plyr->power);
            }
        }
        if (game->is_singles && !plyr->drop_shot && !plyr->is_cpu && (plyr->shot_type == 1 || plyr->shot_type == 0)) {
            // counts for game_CheckAdvice
            passing = 0;
            if (fabsf(plyr->p.z) > 6.4f && fabsf(plyr->opp_plyr->p.z) < 6.4f) {
                if (!plyr->lob_shot) {
                    passing = 1;
                }
            }

            if (plyr->lob_shot) {
                game->advice.lob_shot_cnt++;
            } else if (passing) {
                game->advice.passing_shot_cnt++;
            } else {
                if (plyr->charge_cnt_rec < max_cnt / 3.0f) {
                    if (change_volley) {
                        game->advice.late_shot_cnt++;
                        game->advice.enable_sw |= 2;
                    } else {
                        game->advice.weak_shot_cnt++;
                        game->advice.enable_sw |= 0x40;
                    }
                }
                if (tgt.x == 0.0f) {
                    game->advice.center_shot_cnt++;
                    game->advice.enable_sw |= 0x200;
                }
                if (miss == 4 && plyr->charge_cnt_rec > max_cnt / 2.0f && miss_d > 0.0f) {
                    game->advice.fast_hardhit_cnt++;
                    game->advice.enable_sw |= 0x10;
                } else if (miss == 2 && miss_d > 0.6f) {
                    game->advice.rising_shot_cnt++;
                    game->advice.enable_sw |= 0x20;
                } else if (miss == 1 && miss_d > 0.2f) {
                    game->advice.long_volley_cnt++;
                    game->advice.enable_sw |= 0x80;
                }
                if (plyr->shot_type == 1) {
                    game->advice.volley_cnt++;
                } else if (plyr->shot_type == 0) {
                    game->advice.stroke_cnt++;
                }
            }
        }
    }
    f = sqrtf(limit_skill.speed);
    if (plyr->shot_type == 0 && plyr->spin_type) {
        f = sqrtf(f);
    }
    spd = plyr->power * base_param->pow * f;
    Magvec_ResizeVector(&v, &v, spd);

    Magvec_RotateY(&v, &v, -r);
    Magvec_VectorRotateX(&v, &v, rx);
    Magvec_RotateY(&ball->v, &v, r);
    ball->grav_k = plyr->lob_shot ? 1.1f : 1.0f;
    ball->spin_type = plyr->spin_type;
    ball->shot_type = plyr->shot_type;
    BALL_InitShot(&game->ball);
    SET_VECTOR(&ball->top_p, 0.0f, 0.0f, 0.0f);
    if (ball->stat == 2) {
        ball->stat = 3;
    } else {
        ball->stat = 4;
    }

    // tries out the vertical angle until the ball comes down at the target and clears the net by chk_net_ofst. k says
    // how many metres a degree makes; for a lob a greater angle makes it shorter
    if (plyr->lob_shot) {
        k = -1.0f;
    } else {
        k = 2.0f;
    }
    rx = 0.0f;
    min_d = -1.0f;

    if (plyr->shot_type == 3) {
        chk_net_ofst = 0.05f;
    } else if (powerful) {
        chk_net_ofst = 0.045f;
    } else if (miss == 1) {
        f = fabsf(plyr->p.z) - 7.9f;
        f = MAX(0.0f, MIN(0.7f, f * 0.4f));
        chk_net_ofst = f + 0.7f - accu * 0.7f;
    } else if (plyr->drop_shot) {
        if (fabsf(plyr->p.z) > 6.4f || plyr->shot_type == 0) {
            chk_net_ofst = 0.7f;
        } else {
            chk_net_ofst = 0.5f;
        }
        if (plyr->is_cpu) {
            chk_net_ofst = 1.0f;
        }
        chk_net_ofst -= accu * 0.2f;
    } else if (plyr->shot_type == 0 && fabsf(plyr->p.z) < 6.4f) {
        chk_net_ofst = 0.05f;
    } else if (plyr->lob_shot) {
        chk_net_ofst = fabsf(plyr->p.z - 0.5f) / 5.0f;
    } else if (plyr->shot_type == 0 && plyr->spin_type == 0) {
        f = limit_skill.speed;
        chk_net_ofst = 0.2f - MIN(0.1f, f * 0.1f);
    } else if (plyr->shot_type == 1) {
        chk_net_ofst = 0.25f - accu * 0.2f;
    } else {
        chk_net_ofst = 0.05f;
    }
    if (mucha) {
        chk_net_ofst += 0.3f;
    }
    if (plyr->is_cpu && game->game_mode == 0 && plyr->shot_type == 0) {
        chk_net_ofst += miss_d * 2.0f;
        if (game->trng_level == 11) {
            chk_net_ofst += 0.5f;
            RwV3dScale(&ball->v, &ball->v, 0.8f);
        }
    } else if (miss) {
        chk_net_ofst += MIN(1.0f, fabsf(plyr->p.z) * 0.9f / 11.885f + 0.1f) * miss_d;
    }
    if (plyr->is_cpu && !plyr->drop_shot) {
        chk_net_ofst *= (9 - cpu_level) / 8.0f;
    }
    if (old_ball->p.y < 1.067f + 0.3f && fabsf(old_ball->p.z) < 1.0f && !plyr->drop_shot) {
        chk_net_ofst = MIN(chk_net_ofst, 0.05f);
    }
    if (old_powerful_shot) {
        chk_net_ofst = MAX(0.3f, chk_net_ofst);
    } else if (old_ball->shot_type == 2) {
        chk_net_ofst = MAX(0.5f, chk_net_ofst);
    } else {
        chk_net_ofst = MAX(0.055f, chk_net_ofst);
    }

    if (plyr->is_cpu && fabsf(tgt.z) > 11.885f - 1.0f) {
        tgt.z -= -chk_net_ofst * END_SIGN(plyr) * 3.0f;
    }

    ball1 = (BALL *) 0x70000000;    // both in the scratchpad, the fast memory
    ball0 = (BALL *) 0x70000800;
    *ball0 = *ball;

    d2 = 0.0f;
    spd = Magvec_GetSizeVector(&ball->v);
    BALL_InitShot(ball0);
    try_cnt_max = plyr->lob_shot ? 40 : 20;
    out_flag = 1;

    for (try_cnt = 0; try_cnt < try_cnt_max; try_cnt++) {
        *ball1 = *ball0;
        BALL_MoveFastChkNet(ball1, chk_net_ofst, 500, &game->cort);
        handi = 0;
        in_flag = 1;
        if (ball1->let) {
            d1 = fabsf(CORT_GetNetHeight(&game->cort, ball1->p.x) + 0.13f - ball1->p.y) * 10.0f + 100.0f;
            in_flag = 0;
        } else if (ball1->p.z * tgt.z <= 0.0f) {
            d1 = Magvec_GetDistanceXZ(&ball1->p, &tgt) * 30.0f + 200.0f;
            in_flag = 0;
        } else {
            d1 = Magvec_GetDistanceXZ(&ball1->p, &tgt);

            if (plyr->shot_type == 3) {
                // BUG: ball is still where it is hit. ball1 is the one that has come down
                if (fabsf(ball->p.x) > 4.115f || fabsf(ball->p.z) > 6.4f) {
                    handi = 2;
                    in_flag = 0;
                }
            } else if (CORT_IsOut(ball1->p.x, ball1->p.z * -END_SIGN(plyr))) {
                handi = 2;
                in_flag = 0;
            }
        }
        if (d1 < 0.1f && in_flag) {
            break;
        }
        if (in_flag) {
            out_flag = 0;
        }
        if (min_d < 0.0f || handi + d1 < min_d) {
            min_d = d1 + handi;
            min_v = ball0->v;
            min_p = ball1->p;
        }
        RwV3dSub(&v, &ball1->p, &ball0->p);
        r2 = RAD2DEG(atan2f(-v.x, -v.z));
        d3 = d2;
        d2 = Magvec_GetSizeVectorXZ(&v);
        Magvec_RotateY(&v2, &ball0->v, -r);

        rx2 = rx;
        if (ball1->let) {
            rx = 2.0f;
            d2 = -1.0f;
        } else if (ball1->p.z * tgt.z <= 0.0f) {
            rx = 5.0f;
        } else {
            if (d3 == -1.0f && d2 > d && !plyr->lob_shot && plyr->shot_type != 3 && (pow_rate < 0.5f || powerful)) {
                spd *= 0.8f;
            }
            rx = MIN(5.0f, MAX(-5.0f, (d - d2) / k));
        }

        Magvec_VectorRotateX(&v2, &v2, rx);
        Magvec_RotateY(&ball0->v, &v2, r);
        ball0->pv = ball0->v;
        if (d2 / d > 0.7f && fabsf(r2 - r) > 1.0f) {
            Magvec_RotateY(&ball0->v, &ball0->v, r - r2);
        }
        Magvec_ResizeVector(&ball0->v, &ball0->v, spd);
        if (rx * rx2 < 0.0f) {
            k *= 2.0f;
        }
    }

    if (try_cnt >= try_cnt_max && min_d >= 0.0f) {    // none was good enough: the best one
        d = Magvec_GetSizeVectorXZ(&min_v);
        ball0->v = min_v;
    }

    *ball = *ball0;

    // now the errors
    rx = ry = 0.0f;
    plyr->miss_type = 0;
    if (plyr->shot_type == 3) {
        if (!plyr->is_cpu) {    // a person aims a service with the stick
            ry = game->service_ax * -END_SIGN(plyr) / 12.0f;
            rx = -game->service_ay / 64.0f;
        }
        if (plyr->spin_type != 2) {
            k = conc_k * pow_rate;

            r = (RANDOM() % 101 - 50) / 50.0f;
            if (plyr->spin_type == 1) {
                r *= 0.3f;
            }
            miss_rx += r * k;

            r = (RANDOM() % 101 - 50) / 50.0f;
            miss_ry += r * 2.0f * k;
        }
        if (game->game_mode == 0) {
            miss_rx = miss_ry = 0.0f;
        }
    } else if (miss) {
        if (miss == 1 || miss == 2) {
            if (fabsf(tgt.x) < 1.0f) {
                miss_ry = 0.0f;
            } else {
                tgt0 = tgt;
                tgt0.x = 0.0f;
                miss_ry = Magvec_GetAngle(&tgt, &tgt0, &old_ball->p);
                f = (RANDOM() % 10 + 5) / 15.0f * miss_d * conc_k;
                miss_ry *= MIN(1.0f, f);
                if (tgt.x * END_SIGN(plyr) < 0.0f) {
                    miss_ry *= -1.0f;
                }
            }
        }
        if (plyr->lob_shot) {
            if (old_ball->bound_cnt == 0) {
                miss_rx *= -1.5f;
            } else {
                miss_rx = 0.5f;
            }
        }
        plyr->miss_type = miss;
    }

    miss_rx /= accu * 2.0f;
    miss_ry /= accu * 2.0f;

    if (plyr->is_cpu) {
        miss_rx *= cpu_miss_k_tbl[cpu_level];
        miss_ry *= cpu_miss_k_tbl[cpu_level];
    }
    miss_rx = MAX(-20.0f, MIN(40.0f, miss_rx));
    miss_ry = MAX(-30.0f, MIN(30.0f, miss_ry));

    Magvec_VectorRotateX(&ball->v, &ball->v, rx + miss_rx * END_SIGN(plyr));
    Magvec_RotateY(&ball->v, &ball->v, ry + miss_ry);
    ball->powerful = powerful;

    if (game->game_mode == 3) {    // in the colour mode the stick turns the ball freely
        float tmp;
        Ipt *ipt;

        ipt = &game->pad[plyr->no];
        ball->v.x = 0.0f;
        Magvec_VectorRotateX(&ball->v, &ball->v, 5.0f);

        tmp = ipt->ax;
        tmp = -(tmp / 6.0f);
        Magvec_RotateY(&ball->v, &ball->v, tmp);

        plyr->lock = 0;
    }

    // the flight: until the second bounce, at most 498 frames. When the ball would come down more than 2 m behind the
    // baseline or less than 1 m behind the net, again with another speed
    do {
        ball->pv = ball->v;
        game->antcp_ball[0] = *ball;

        for (i = 1; i < 499; i++) {
            game->antcp_ball[i] = game->antcp_ball[i - 1];
            BALL_Move(&game->antcp_ball[i], 0.0f, 1, &game->cort);
            if (game->antcp_ball[i].pre_bound_cnt == 0 && game->antcp_ball[i].bound_cnt > 0) {
                d = -game->antcp_ball[i].drop_p.z * END_SIGN(plyr);
                if (d > 11.885f + 2.0) {
                    i = -1;
                    break;
                } else if (d > 0.0f && d < 1.0f) {
                    i = -2;
                    break;
                }

                ball->drop_p = game->antcp_ball[i].p;
                ball->drop_time = i;
            } else if (game->antcp_ball[i].bound_cnt >= 2) {
                ball->drop2_p = game->antcp_ball[i].p;
                ball->drop2_time = i;
                break;
            }
        }

        if (i == -1) {
            RwV3dScale(&ball->v, &ball->v, 0.9f);
        } else if (i == -2) {
            RwV3dScale(&ball->v, &ball->v, 1.03f);
        }
    } while (i < 0);

    game->antcp_ball[i].stat = 5;
    game->antcp_time = i;
    if (ball->drop_time < 0) {
        ball->drop_time = i - 3;
        ball->drop_p = game->antcp_ball[i - 3].p;
    }
    if (ball->drop2_time < 0) {
        ball->drop2_time = i - 1;
        ball->drop2_p = game->antcp_ball[i - 1].p;
    }
    ball->top_p = game->antcp_ball[i - 1].top_p;
    game->last_hitter = plyr->no;
    game->last_hit_time = game->timer;
    plyr->hit_time_valid = 0;
    if (game->is_singles && !plyr->drop_shot && !plyr->is_cpu && plyr->shot_type == 0) {
        if (CORT_IsOut(game->ball.drop_p.x, game->ball.drop_p.z * -END_SIGN(plyr))) {
            if (plyr->spin_type == 0 && !change_volley && game->ball.p.y < plyr->save.height * 0.5f) {
                game->advice.flat_out_cnt++;
                game->advice.enable_sw |= 8;
            } else if (plyr->spin_type == 2 && fabsf(tgt.z) < 6.4f && fabsf(tgt.x) > game->cort.half_width - 2.0f
                    && pow_rate > 0.5f) {
                game->advice.short_cross_out_cnt++;
                game->advice.enable_sw |= 0x400;
            }
        }
    }

    // the record of the shot: how many there were and how many went in
    skill_param->cur_shot_cnt++;
    z = ball->drop_p.z * -END_SIGN(plyr);
    if (game->score.point[0] < 8) {
        i = 0;
        if (plyr->shot_type == 3) {
            x = ball->drop_p.x;
            if (!ADVANTAGE_COURT(&game->score)) {
                x *= -1.0f;
            }
            x *= END_SIGN(plyr);
            if (!CORT_IsFault(x, z)) {
                i = 1;
            }
        } else {
            if (!CORT_IsOut(ball->drop_p.x, z) && game->shot_cnt < 11) {
                i = 1;
            }
        }
        if (i) {
            skill_param->cur_success_cnt++;
            game->last_shot_param = skill_param;
        }

        if (shot_dist >= 4) {
            plyr->save.skill.cur_girigiri_count++;
        }
        if (miss == 2) {
            if (change_volley) {
                plyr->save.skill.cur_half_volley_count++;
            } else {
                plyr->save.skill.cur_rising_shot_count++;
            }
        }
    }

    PLYR_SetShotRecord(plyr, game->shot_cnt);
    game->panm[plyr->no].shot.change_volley = 0;
    if (plyr->shot_type == 1 && game->plyr_1st_volley_flag[plyr->no] == 0) {
        game->plyr_1st_volley_flag[plyr->no] = 1;
    }
}

/*
================
game_IsTurn

Returns 1 if the player may hit the ball: it is their side's turn and the ball hasn't bounced twice, nor once outside
================
*/
int game_IsTurn(Game *game, PLYR *plyr)
{
    int is_turn;

    is_turn = 0;
    if (plyr->stat == 2) {
        if (game->ball.let) {
            return 0;
        }
    }
    if (game->ball.pre_bound_cnt == 0 || (game->ball.pre_bound_cnt == 1 && game->ball.bound_in)) {
        if (game->is_singles) {
            if (game->turn == plyr->no) {
                is_turn = 1;
            }
        } else {
            if (game->game_mode != 4) {
                if (plyr->stat != 3 && game->turn == plyr->no / 2) {
                    is_turn = 1;
                }
            } else {
                if (plyr->stat != 3) {
                    switch (game->turn) {
                    case 0:
                        if (plyr->no == 0 || plyr->no == 1 || plyr->no == 2) {
                            is_turn = 1;
                        }
                        break;
                    case 1:
                        if (plyr->no == 3) {
                            is_turn = 1;
                        }
                        break;
                    default:
                        break;
                    }
                }
            }
        }
    }

    return is_turn;
}

/*
================
game_ChkLock

Decides whether the player gets to the ball: when it will pass within reach, or the stick is held towards it, the lock
starts and the animation takes the player to the place where they hit it. A lock ends when the ball turns out not to
be theirs
================
*/
void game_ChkLock(Game *game, int plyr_no)
{
    PLYR *plyr;
    Ipt *ipt;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    float d;    // unused as well
    float ang;    // unused as well
    float r;    // unused as well
    float dist;
    float dx;
    float k;
    MagVec bp;    // unused as well
    MagVec v;    // unused as well
    MagVec p;    // unused as well
    MagVec pp;    // unused as well
    BALL *ball;
    int direct;

    plyr = &game->plyr[plyr_no];
    if (!game_IsTurn(game, plyr)) {
        plyr->lock = 0;
        return;
    }

    ball = &game->ball;

    if (ball->wall_reflect) {
        if (plyr->lock) {
            plyr->lock = 0;
        }
        return;
    }

    if (fabsf(plyr->p.z) - 5.0f > fabsf(ball->drop2_p.z)) {
        if (plyr->lock) {
            plyr->lock = 0;
        }
        return;
    }

    if (fabsf(plyr->p.z) > 11.885f && fabsf(ball->drop_p.z) > 11.885f + 0.5f) {
        if (plyr->lock) {
            plyr->lock = 0;
        }
        return;
    }

    if (game->antcp_ball[game->antcp_time - 1].drop_p.z * END_SIGN(plyr) <= 0.0f) {
        if (plyr->lock) {
            plyr->lock = 0;
        }
        return;
    }

    if (plyr->lock) {
        return;
    }
    if (!PLYR_SearchHitPos(plyr, 5.0f)) {
        return;
    }

    if (game->panm[plyr_no].status == 4) {
        return;
    }

    dx = plyr->hit_p.x - plyr->p.x;
    dx -= game->ball.v.x;
    dx *= END_SIGN(plyr);
    dist = fabsf(dx);
    if (plyr->stat == 2) {
        k = 1.0f;
    } else if (fabsf(plyr->p.z) < 6.4f) {
        k = 1.5f;
    } else {
        k = 2.0f;
    }
    direct = game_AnimGetDirect(game, plyr_no, 8, game->pad[plyr_no].ax / 640.0f, game->pad[plyr_no].ay / 640.0f);

    if ((direct == 0 || direct == 4 || direct == 5) && dx > 0.0f) {
        // nothing under this test in the release
    } else if ((direct == 1 || direct == 6 || direct == 7) && dx < 0.0f) {
        // nothing under this test in the release
    } else if (dist <= k) {
        // nothing under this test in the release; 2001, line 2135: the same
    } else if ((direct == 2 || direct == 3) && dist <= k * 2.1f) {
        // nothing under this test in the release
    } else if (plyr->is_cpu) {
        // nothing under this test in the release
    } else {
        return;
    }
    if (fabsf(plyr->p.x - plyr->hit_p.x) <= 1.5f) {
        plyr->lock_ready = 1;
    }
    if (plyr->charge_cnt <= 0 && plyr->charge_cnt_rec <= 0) {
        return;
    }

    if (game->game_mode != 4) {
        if (!game->is_singles) {
            if (!plyr->lock && !plyr->pair->lock) {
                game->ai_info[plyr->pair->no].alg_no = -1;
            }
        }
    }

    plyr->spin_type = game_GetSpinType(plyr->charge_btn, plyr->shot_type);
    plyr->lock = 1;
    plyr->lock_ready = 0;
    game->panm[plyr_no].shot.retry_ok = 1;
    if (plyr->no == 0) {
        // nothing under this test in the release; 2001, line 2162: "/// direct = %d / dx = %7.3f\n", direct, dx
    }

    game_SetLockAnim(game, plyr_no);
}

/*
================
game_LockAdjust

Nothing is left of it. In the release of 2001 the code still stands behind a `return;`: it moved a player who is locked on the
ball step by step to a place beside the line on which the ball flies
================
*/
void game_LockAdjust(Game *game, int idx)
{
    float r;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    float d;    // unused as well
    MagVec v;    // unused as well
    PLYR *plyr;    // unused as well
}

/*
================
game_MovePlayer

Counts how a player runs for the growth of the footwork, and calls up two pieces of advice at the start of a match: 2
when somebody presses the direction buttons, 0 when a shot button is pressed while the tossed ball falls. The moving
itself is done by the animations, in game_anm.c
================
*/
void game_MovePlayer(Game *game, int idx, Ipt *ipt)
{
    PLYR *plyr;
    float d;
    float ang;
    float r;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    float sx;    // unused as well
    float ex;    // unused as well
    float k;
    float x;
    float z;
    float acc;    // unused as well
    int gcnt;
    int pcnt;
    int add;

    plyr = &game->plyr[idx];

    if (CURRENT_SET(&game->score) > 0) {
        gcnt = pcnt = 99;
    } else {
        gcnt = game->score.game_cnt[0][0] + game->score.game_cnt[1][0];    // BUG: [0][1]. The set is the first index
        pcnt = game->score.point[0] + game->score.point[1];
    }
    if (ipt->btn_e & 0xF000) {    // the direction buttons
        if (gcnt == 0 && pcnt < 4) {
            game_SprSetAdviceTsk(game, 2);
            return;
        }
    }

    if (plyr->stat == 1 && game->ball.stat == 2 && (ipt->btn_e & 0xE0)) {
        if (gcnt < 2 && pcnt < 2 && game->ball.v.y < 0.0f) {
            game->advice.no = 0;
        }
    }

    if (plyr->lock || plyr->swing_cnt > 0) {
        return;
    }
    if (plyr->stat) {
        d = ipt->ax * ipt->ax + ipt->ay * ipt->ay;
        d = sqrtf(d);
        x = z = 0.0f;
        if (d > 64.0f) {
            ang = RAD2DEG(atan2f(ipt->ay, ipt->ax)) + 360.0f;
            ang = (ang + 22.5f) / 45.0f;
            ang = ((int) ang - 8) * 45.0f;
            k = fabsf(ang - 90.0f * END_SIGN(plyr)) < 30.0f ? 0.08f : 0.12f;
            x = cosf(DEG2RAD(ang)) * k;
            z = sinf(DEG2RAD(ang)) * k;
        }

        if (game->shot_cnt > 0 && game->shot_cnt < 11 && d > 64.0f) {
            if (x != 0.0f) {
                add = z != 0.0f ? 1 : 2;
                plyr->save.skill.footwork[2].run_count += add;
                if (plyr->is_turn && plyr->fore_sgn * x > 0.0f && plyr->ball->time < 10 && (ipt->btn_e & 0xC0000)) {
                    plyr->save.skill.cur_quick_response_count++;
                }
            }
            if (z != 0.0f) {
                add = x != 0.0f ? 1 : 2;
                if (z * END_SIGN(plyr) < 0.0f) {
                    plyr->save.skill.footwork[0].run_count += add;
                } else {
                    plyr->save.skill.footwork[1].run_count += add;
                }
            }
        }
    }
}

/*
================
game_SetChargeBtn

Starts charging a shot with the button
================
*/
void game_SetChargeBtn(PLYR *plyr, int btn)
{
    if (btn & 0x20) {
        plyr->charge_btn = 0x20;
    } else if (btn & 0x10) {
        plyr->charge_btn = 0x10;
    } else if (btn & 0x40) {
        plyr->charge_btn = 0x40;
    } else {
        plyr->charge_btn = 0x80;
    }
    plyr->charge_cnt_rec = 0;
    plyr->charge_cnt = 1;
    plyr->lob_shot = (btn >> 4) & 1;
    plyr->drop_shot = 0;
    plyr->spin_type = game_GetSpinType(plyr->charge_btn, plyr->shot_type);
}

/*
================
game_AddChargeCnt

Another frame of charging. With a pad that feels the pressure, a firm press counts up to five times
================
*/
void game_AddChargeCnt(Ipt *ipt, PLYR *plyr)
{
    int i;

    if (ipt->prssr_mode) {
        switch (plyr->charge_btn) {
        case 0x20:
            i = 5;
            break;
        case 0x80:
            i = 7;
            break;
        case 0x40:
            i = 6;
            break;
        case 0x10:
            i = 4;
            break;
        }
        plyr->charge_cnt += MAX(1, ipt->prssr[i] / 50);
    } else {
        plyr->charge_cnt++;
    }
}

/*
================
game_ChkCharge

The shot buttons of a person: starts, goes on with and ends the charging. Before the service a button also starts the
toss, and R3 (0x400) an underhand one. During a stroke's swing another button can still change the shot, up to 30
frames before the hit
================
*/
void game_ChkCharge(Game *game, int idx, Ipt *ipt)
{
    PLYR *plyr;
    MagVec bp;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    MagVec v;    // unused as well
    int btn;
    int i;    // unused as well

    plyr = &game->plyr[idx];

    if (plyr->charge_cnt < 0) {
        plyr->charge_cnt++;
        return;
    }

    if (plyr->is_cpu || !game_IsTurn(game, plyr)) {
        return;
    }

    if (game->panm[idx].index == 260 || game->panm[idx].index == 241) {
        return;
    }

    if (game->pause_mode) {
        btn = ipt->btn;
    } else {
        btn = ipt->btn_e;
    }
    if (plyr->stat == 0 || plyr->stat == 1) {
        btn &= ~0x10;    // no lob for a service
    }
    if (plyr->swing_cnt > 0 || plyr->lock) {
        if (plyr->charge_cnt <= 0) {
            if (btn & 0xF0) {
                if (btn & plyr->charge_btn) {
                    btn &= plyr->charge_btn;
                } else if (plyr->shot_type == 0 || (plyr->shot_type == 2 && (btn & 0x10))) {
                    if (plyr->swing_cnt > plyr->impact_cnt - 25) {
                        return;
                    }
                    plyr->lock = 0;
                    plyr->lock_ready = 0;
                    plyr->swing_cnt = 0;
                    plyr->lob_shot = plyr->drop_shot = 0;
                    game_InitPanmShot(&game->panm[idx]);
                    game->panm[idx].flg_trans = 1;
                }
                game_SetChargeBtn(plyr, btn);
            }
        } else {
            if (ipt->btn & plyr->charge_btn) {
                game_AddChargeCnt(ipt, plyr);
            } else {
                plyr->charge_cnt_rec = plyr->charge_cnt;
                plyr->charge_cnt = 0;
            }
        }
        return;
    }

    if (plyr->stat == 0 && (btn & 0x400)) {
        plyr->charge_btn = 0x40;
        plyr->charge_cnt_rec = 1;
        plyr->charge_cnt = 0;
        plyr->lob_shot = 0;
        plyr->drop_shot = 1;
        plyr->shot_type = 3;
        plyr->spin_type = 2;
        plyr->stat = 1;
        plyr->lock = 1;
        game->toss_up_timer = game_toss_up_info[8].start;
    } else if (plyr->charge_cnt <= 0 && (btn & 0xF0)) {
        game_SetChargeBtn(plyr, btn);
        if (plyr->stat == 0) {
            plyr->stat = 1;
            plyr->shot_type = 3;
            plyr->lock = 1;
            game->toss_up_timer = game_toss_up_info[plyr->save.service_form].start;
        } else {
            plyr->shot_type = 1;
        }
    } else if (plyr->charge_cnt > 0) {
        if (ipt->btn & plyr->charge_btn) {
            game_AddChargeCnt(ipt, plyr);
        } else {
            plyr->charge_cnt_rec = plyr->charge_cnt;
            plyr->charge_cnt = 0;
        }
    }
}

/*
================
game_CpuExec

Carries out what the AI has decided for a player of the computer: its movement as the left stick, and its shot as a
button that has been charged
================
*/
void game_CpuExec(Game *game, int idx)
{
    static int spin2btn[3] = { 0x80, 0x40, 0x20 };
    PLYR *plyr;
    AI *ai;
    float x;
    float y;
    float d;
    float sgn;
    int btn;

    plyr = &game->plyr[idx];
    ai = &game->ai_info[idx];
    if (plyr->stat == 0) {
        if (ai->tossup_sw) {
            plyr->charge_btn = spin2btn[ai->spin];
            plyr->charge_cnt = (int) (ai->power * 20.0f);
            plyr->lob_shot = 0;
            plyr->drop_shot = 0;
            plyr->stat = 1;
            plyr->lock = 1;
            game->toss_up_timer = game_toss_up_info[plyr->save.service_form].start;
        } else {
            x = ai->move_x * END_SIGN(plyr);
            if (x < 0.0f) {
                game->pad[idx].btn |= 0x40000;
            } else if (x > 0.0f) {
                game->pad[idx].btn |= 0x80000;
            }
        }
    } else {
        x = ai->move_x * END_SIGN(plyr);
        y = ai->move_z * END_SIGN(plyr);
        d = sqrtf(x * x + y * y);
        if (d > 0.0f) {
            game->pad[idx].ax = (int) (x * 127.0f / d);
            game->pad[idx].ay = (int) (y * 127.0f / d);
        }
        if (ai->power > 0.0f) {
            sgn = END_SIGN(plyr);
            // not when the swing has begun, nor when the shot is prepared and the ball is behind the player already
            if (plyr->swing_cnt > 0 || game->panm[idx].status == 4) {
                // nothing under this test in the release; 2001, line 2491: "--- 既にスイング開始状態\n"
            } else if (plyr->lock && game->ball.p.z * sgn > plyr->p.z * sgn - 1.0f) {
                // nothing under this test in the release; 2001, line 2494: "--- 既にロック状態で後ろにボールがある\n"
            } else {
                if (plyr->charge_cnt_rec <= 0) {
                    plyr->charge_btn = 0;
                }
                if (ai->lob_sw) {
                    btn = 0x10;
                } else {
                    btn = spin2btn[ai->spin];
                }
                plyr->charge_cnt = plyr->charge_cnt_rec = (int) (ai->power * 20.0f);
                if (btn != plyr->charge_btn) {
                    plyr->charge_btn = btn;
                    plyr->lob_shot = ai->lob_sw;
                    plyr->drop_shot = ai->drop_sw;
                    plyr->shot_type = 0;
                    plyr->spin_type = game_GetSpinType(plyr->charge_btn, plyr->shot_type);
                    if (plyr->lock) {
                        plyr->lock = 0;
                        plyr->lock_ready = 0;
                        plyr->swing_cnt = 0;
                        game_InitPanmShot(&game->panm[idx]);
                        game->panm[idx].flg_trans = 1;
                    }
                }
            }
        }
    }
}

/*
================
game_ChkAndPlayGrunting

A groan at the shot, when it is fully charged, and always at a smash or a service. 3078 is DSOUND_SE_VOICE_M01 and
3082 _F01; the third of each is the louder one (guess), for a powerful shot
================
*/
void game_ChkAndPlayGrunting(Game *game, PLYR *plyr)
{
    int i;
    int j;
    int ofst;

    if (plyr->shot_type != 1 || game->panm[plyr->no].shot.level >= 3) {
        j = MAX(plyr->shot_charge_cnt_rec, plyr->shot_charge_cnt);
        ofst = 0;
        i = -1;
        if (plyr->shot_type == 3 || plyr->shot_type == 2) {
            i = 0;
            if (j >= 20) {
                i += 2;
            }
        } else if (j >= 20) {
            i = 0;
            if (game->ball.powerful) {
                i += 2;
            }
        }
        if (i >= 0) {
            i += PLYR_IsMale(plyr) ? 3078 : 3082;
            game_SndGrunting(game, plyr, i, ofst);
        }
    }
}

/*
================
game_Shot

One frame of a player's shot: lets go of a ball that goes out, starts the swing when the racket will reach the ball,
and hits it at the right frame. Returns 1 when the ball is hit
================
*/
int game_Shot(Game *game, int plyr_no)
{
    PLYR *plyr;
    PANM *panm;
    int shot;
    int i;
    int j;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int ofst;    // unused as well
    int watch;
    float k;

    shot = 0;
    panm = &game->panm[plyr_no];
    plyr = panm->plyr;
    if (plyr->swing_cnt == 0) {
        if (game_IsTurn(game, plyr)) {
            if (plyr->stat == 1) {
                if (game->ball.stat == 2) {
                    plyr->shot_type = 3;
                    if (--game->toss_up_timer <= 0) {
                        plyr->swing_cnt = plyr->impact_cnt = 1;
                    }

                    if (game->toss_up_timer == 1) {
                        // nothing under this test in the release
                    }
                }
            } else {
                if (plyr->charge_cnt_rec > 0 || plyr->charge_cnt > 0) {
                    // the computer judges by its level whether the ball goes out. If it is far out, everybody leaves it
                    watch = 0;
                    if (plyr->is_cpu) {
                        k = 1.0f - (8 - game->ai_info[plyr->no].level) * 0.05f;
                        if (CORT_IsOut(game->ball.drop_p.x * k, game->ball.drop_p.z * k * END_SIGN(plyr))) {
                            if (fabsf(game->ball.drop_p.z) > fabsf(plyr->p.z)) {
                                watch = 1;
                            }
                        }
                    }

                    if (watch == 0) {
                        if (CORT_IsOut(game->ball.drop_p.x * 0.8f, game->ball.drop_p.z * 0.5f * END_SIGN(plyr))) {
                            if (fabsf(game->ball.drop_p.z) > fabsf(plyr->p.z)) {
                                watch = 1;
                            }
                        }
                    }
                    if (watch == 0) {
                        if (game_AnimCheckRacketHit(game, plyr_no)) {
                            plyr->swing_cnt = 1;
                            if (plyr->hit_time - game->ball.time <= 0) {
                                plyr->impact_cnt = 1;
                            } else {
                                plyr->impact_cnt = plyr->hit_time - game->ball.time;
                            }
                        }
                        if (plyr->swing_cnt == 0 && !plyr->is_cpu) {
                            if (game->pad[plyr->no].btn_e & 2) {    // R2 calls the shot off
                                plyr->charge_cnt = plyr->charge_cnt_rec = 0;
                                plyr->lock = 0;
                                plyr->lock_ready = 0;
                                plyr->swing_cnt = 0;
                                plyr->lob_shot = plyr->drop_shot = 0;
                            }
                        }
                    } else {
                        panm->shot.watch = 1;
                    }
                }
                game_SetTgtPos(game, plyr);
            }

            if (plyr->swing_cnt > 0) {
                if (plyr->shot_type == 3) {
                    plyr->spin_type = game_GetSpinType(plyr->charge_btn, plyr->shot_type);
                }
                if (plyr->shot_type == 2) {
                    if (plyr->spin_type == 2) {
                        plyr->spin_type = 0;
                    }
                    plyr->lob_shot = 0;
                }
                if (plyr->shot_type == 3 && plyr->drop_shot) {
                    plyr->spin_type = 2;
                }
            } else if (panm->status == 4 && !panm->shot.hit_simulate && !panm->shot.unable && !panm->shot.grunting
                    && (int) panm->cur >= panm->shot.impact_frame && panm->shot.level >= 3) {
                i = PLYR_IsMale(plyr) ? 3078 : 3082;
                game_SndGrunting(game, plyr, i, 1);
                panm->shot.grunting = 1;
            }
        }
    } else if (plyr->swing_cnt > 0) {
        if (plyr->swing_cnt > plyr->impact_cnt) {
            if (plyr->swing_cnt == plyr->impact_cnt + 1) {
                game_ChkAndPlayGrunting(game, plyr);
            }
            if (plyr->swing_cnt >= 6) {
                plyr->swing_cnt = 0;
                plyr->charge_cnt = plyr->charge_cnt_rec = 0;
                plyr->lock = 0;
            }
        } else if (plyr->swing_cnt == plyr->impact_cnt) {
            if (game_IsTurn(game, plyr) && (plyr->stat != 2 || game->ball.bound_cnt > 0)) {
                plyr->shot_charge_cnt = plyr->charge_cnt;
                plyr->shot_charge_cnt_rec = plyr->charge_cnt_rec;
                game_SetTgtPos(game, plyr);
                game_SetImpact(game, plyr);
                game_NrtSetInfo(game, plyr_no);
                game_SndPlayShot(game);
                game_SprImpact(game, plyr_no);
                plyr->stat = 4;
                plyr->charge_cnt = plyr->charge_cnt_rec = 0;
                if (plyr->pair) {
                    plyr->pair->stat = 4;
                    plyr->pair->charge_cnt = plyr->pair->charge_cnt_rec = 0;
                    plyr->pair->lock = 0;
                    plyr->pair->lock_ready = 0;
                    plyr->pair->swing_cnt = 0;

                    if (game->game_mode == 4) {
                        plyr->pair->pair->stat = 4;
                        plyr->pair->pair->charge_cnt = plyr->pair->charge_cnt_rec = 0;    // BUG: pair->pair for both
                        plyr->pair->pair->lock = 0;
                        plyr->pair->pair->lock_ready = 0;
                        plyr->pair->pair->swing_cnt = 0;
                    }
                }
                if (game->game_mode == 1) {
                    if (plyr->save.growing || (plyr->opp_plyr->save.growing && plyr->shot_type == 3)) {
                        for (i = 0; i < 12; i++) {
                            game->plyr_conc_stat_rec[i] = game->plyr_conc_stat[0][i];
                        }
                    }
                }
                game->turn ^= 1;
                shot = 1;
            }
        } else {
            game_SetTgtPos(game, plyr);
        }
        if (plyr->swing_cnt > 0) {
            plyr->swing_cnt++;
        }
    }
    if (!game->is_singles && !plyr->is_cpu && game_IsTurn(game, plyr)) {
        if (plyr->pair->lock && (game->pad[plyr->no].btn_e & 8)) {    // R1 calls the partner off
            plyr->pair->charge_cnt = plyr->pair->charge_cnt_rec = 0;
            plyr->pair->lock = 0;
            plyr->pair->lock_ready = 0;
            plyr->pair->swing_cnt = 0;
            plyr->pair->lob_shot = plyr->pair->drop_shot = 0;
            game->panm[plyr->pair->no].flg_trans = 1;
        }
    }
    return shot;
}

/*
================
game_GetPointStat

Returns the situation before a point, as an index of concentration_skill: 3 own match point, 4 the other side's, 5 and
6 the same for the set, 7 the first point of a game, serving, 8 returning, 9 tie-break, 10 ahead at 30-15 (5-4 in a
match of one tie-break), 11 behind, 12 to 15 game points, 16 ahead in games, 17 behind, 18 level
================
*/
int game_GetPointStat(Game *game, PLYR *plyr)
{
    int i;
    int j;
    int pnt;
    int cur_set;

    if (game->score.total_set >= 2 || game->score.set_compo) {
        i = Score_WhoseMatchPoint(&game->score);
        if (i == plyr->team) {
            return 3;
        } else if (i >= 0) {
            return 4;
        }
    }
    if (game->score.total_set >= 2) {
        i = Score_WhoseSetPoint(&game->score);
        if (i == plyr->team) {
            return 5;
        } else if (i >= 0) {
            return 6;
        }
    }
    if (game->score.point[0] + game->score.point[1] == 0) {
        if (game->plyr[game->score.server].team == plyr->team) {
            return 7;
        } else {
            return 8;
        }
    }

    if (game->score.tie_break && game->score.set_compo) {
        return 9;
    }
    if (game->score.set_compo) {
        pnt = 2;
    } else {
        pnt = 5;
    }
    if (game->score.point[plyr->team] == pnt && game->score.point[plyr->opp_plyr->team] == pnt - 1) {
        return 10;
    } else if (game->score.point[plyr->team] == pnt - 1 && game->score.point[plyr->opp_plyr->team] == pnt) {
        return 11;
    }
    i = Score_WhoseGamePoint(&game->score);
    if (i >= 0) {
        if (game->score.point[plyr->opp_plyr->team] == 0) {
            return 12;    // the other side has no point
        } else if (game->score.point[plyr->team] == 0) {
            return 13;    // the player has none
        }
        if (i == plyr->team) {
            return 14;
        } else {
            return 15;
        }
    }

    cur_set = CURRENT_SET(&game->score);
    i = game->score.game_cnt[cur_set][plyr->team];
    j = game->score.game_cnt[cur_set][plyr->opp_plyr->team];
    if (i > j) {
        return 16;
    } else if (i < j) {
        return 17;
    }
    return 18;
}

/*
================
game_GetRallyStat

The same for the situation in a rally. There can be several at once: each call returns the next one after pre_no, or
-1. 19 at the back, 20 at the net, 21 and 22 the same for the opponent, 23 serving, 24 a second service, 25 returning,
26 a second service, 27 a rally of 11 shots or more
================
*/
int game_GetRallyStat(Game *game, PLYR *plyr, int pre_no)
{
    if (pre_no < 19) {
        if (fabsf(plyr->p.z) > 7.9f) {
            return 19;
        }
    }
    if (pre_no < 21) {
        if (game->is_singles && fabsf(plyr->opp_plyr->p.z) > 7.9f) {
            return 21;
        }
    }
    if (pre_no < 20) {
        if (fabsf(plyr->p.z) <= 7.9f) {
            return 20;
        }
    }
    if (pre_no < 22) {
        if (game->is_singles && fabsf(plyr->opp_plyr->p.z) <= 7.9f) {
            return 22;
        }
    }
    if (plyr->stat == 0 || plyr->stat == 1) {
        if (pre_no < 23) {
            if (!game->score.second_service) {
                return 23;
            }
        }
        if (pre_no < 24) {
            if (game->score.second_service) {
                return 24;
            }
        }
    } else if (plyr->stat == 2) {
        if (pre_no < 25) {
            if (!game->score.second_service) {
                return 25;
            }
        }
        if (pre_no < 26) {
            if (game->score.second_service) {
                return 26;
            }
        }
    }
    if (pre_no < 27) {
        if (game->shot_cnt >= 11) {
            return 27;
        }
    }
    return -1;
}

/*
================
game_SetPointConcentration

The part of the concentration that stays the same for the whole point
================
*/
void game_SetPointConcentration(Game *game, int plyr_no)
{
    PLYR *plyr;
    int stat1;
    int stat2;
    int i;

    for (i = 0; i < 12; i++) {
        game->plyr_conc_stat[plyr_no][i] = -1;
        if (plyr_no == 0) {
            game->plyr_conc_stat_rec[i] = -1;
        }
    }
    plyr = &game->plyr[plyr_no];
    if (game->game_mode == 0) {    // training
        plyr->concentration = 1.0f;
        return;
    }

    stat1 = Score_GetPhase(&game->score);
    stat2 = game_GetPointStat(game, plyr);
    plyr->point_concentration = plyr->save.concentration_skill[stat1];
    game->plyr_conc_stat[plyr_no][0] = stat1;
    if (stat2 >= 0) {
        plyr->point_concentration += plyr->save.concentration_skill[stat2];
        plyr->point_concentration *= 0.5f;
        game->plyr_conc_stat[plyr_no][1] = stat2;
    }
}

/*
================
game_SetConcentration

The concentration in this frame, 0 to 1: by the situation in the rally, the point, and how the last points went
================
*/
void game_SetConcentration(Game *game, int plyr_no)
{
    PLYR *plyr;
    int j;
    int cnt;
    float conc;

    plyr = &game->plyr[plyr_no];
    if (game->game_mode == 0) {
        if (game->trng_level == 0 || game->trng_level == 6) {
            plyr->concentration = 1.0f;
        } else {
            plyr->concentration = 0.5f;
        }
        return;
    }

    for (cnt = 2; cnt < 12; cnt++) {
        game->plyr_conc_stat[plyr_no][cnt] = -1;
    }

    j = 0;
    cnt = 2;
    conc = 0.5f;

    while (1) {
        j = game_GetRallyStat(game, plyr, j);
        if (j < 0) {
            break;
        }
        conc *= plyr->save.concentration_skill[j] / 0.5f;
        if (j == 24) {
            conc *= 0.8f;
        }
        game->plyr_conc_stat[plyr_no][cnt++] = j;
    }
    conc = (conc - 0.5f) * 2.0f;
    conc += plyr->point_concentration + plyr->bonus_concentration * plyr->save.concentration_k * 0.7f;
    if (plyr->is_cpu) {
        j = game->cpu_level[plyr_no] - 4;
        conc += j * 0.1f;
    }
    plyr->concentration = MIN(1.0f, MAX(0.0f, conc));
}

/*
================
game_CalcBonusConcentration

A point won gives self-confidence, a point lost takes some away
================
*/
void game_CalcBonusConcentration(Game *game)
{
    int i;
    int j;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    PLYR *plyr;

    for (i = 0; i < game->plyr_num; i++) {
        plyr = &game->plyr[i];
        if (game->get_team == plyr->team) {
            plyr->bonus_concentration += 0.2f;
        } else {
            plyr->bonus_concentration -= 0.2f;
        }
        plyr->bonus_concentration = MIN(1.0f, MAX(-1.0f, plyr->bonus_concentration));
    }
}

/*
================
game_ConcentrationBalance

Brings the self-confidence back towards 0: by half before a set, by a fifth before a game
================
*/
void game_ConcentrationBalance(Game *game, float k)
{
    PLYR *plyr;
    int i;

    for (i = 0; i < game->plyr_num; i++) {
        plyr = &game->plyr[i];
        plyr->bonus_concentration = MIN(1.0f, MAX(-1.0f, plyr->bonus_concentration * k));
    }
}

/*
================
game_AddConcentrationExp

Counts for the player who grows in which situations points were played and won
================
*/
void game_AddConcentrationExp(Game *game)
{
    int i;
    int j;
    PLYR *plyr;
    BOOL won;

    plyr = game->plyr;
    if (!plyr->save.growing) {
        return;
    }
    won = plyr->team == game->get_team;

    for (i = 0; i < 12; i++) {
        j = game->plyr_conc_stat_rec[i];
        if (j < 0) {
            continue;
        }
        plyr->concentration_total_point[j]++;
        if (won) {
            plyr->concentration_won_point[j]++;
        }
    }
}

/*
================
game_AddPoint

Gives the point: to the side that hit last when their ball was good, or else to the other. Returns what Score_AddPoint
says: 0 a point, 1 the game, 2 the set, 3 the match
================
*/
int game_AddPoint(Game *game)
{
    BALL *ball;
    int cur_set;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    ball = &game->ball;
    if (!ball->bound_in) {
        game->get_team = game->turn;
    } else {
        game->get_team = game->turn ^ 1;
    }
    game_CalcBonusConcentration(game);
    game_AddConcentrationExp(game);
    if (game->get_team == game->plyr[game->last_hitter].team) {
        if (game->shot_cnt == 1) {
            game->record[game->get_team].aces++;
        } else {
            game->record[game->get_team].winners++;
        }
    } else {
        game->record[game->get_team ^ 1].unforced_errs++;
    }

    return Score_AddPoint(&game->score, game->get_team);
}

/*
================
game_SetBallInHand

Puts the ball in the hand of the server, before the toss
================
*/
void game_SetBallInHand(Game *game)
{
    MagVec v;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    MagVec p;
    RwFrame *frame;
    RwMatrix *mtx;
    int t;    // unused as well

    if (game->ball.stat && game->ball.stat != 1) {
        return;
    }
    frame = RhSkinFrameGetFrame(game->panm[game->score.server].skin[0], 15);    // the left hand, as in game_RotateLeftHand

    if (frame) {
        mtx = RwFrameGetMatrix(frame);

        SET_VECTOR(&p, 0.1f, 0.0f, -0.02f);
        RwV3dScale(&p, &p, game->plyr[game->score.server].save.height / 1.85f);

        RwV3dTransformPoints(&p, &p, 1, mtx);
        RwV3dSub(&game->ball.p, &p, RpWorldGetOrigin(Rwutl_GetWorld()));

        game->antcp_ball[0] = game->ball;
    }
}

/*
================
game_SetBallInHandBoy

Puts the ball in the hand of a ball boy
================
*/
void game_SetBallInHandBoy(Game *game, int boy_no)
{
    MagVec v;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    MagVec p;
    RwFrame *frame;
    RwMatrix *mtx;
    int t;    // unused as well

    frame = RhSkinFrameGetFrame(game->boy_skin[boy_no], 7);
    if (frame) {
        mtx = RwFrameGetMatrix(frame);

        SET_VECTOR(&p, 0.08f, 0.0f, -0.01f);
        RwV3dTransformPoints(&p, &p, 1, mtx);
        RwV3dSub(&game->ball.p, &p, RpWorldGetOrigin(Rwutl_GetWorld()));
    }
}

/*
================
game_CheckAdvice

After a point, looks for a habit that deserves advice, and shows it: 8 always passing shots and never a lob, 1 shots
hit late, 6 weak shots, 9 always to the middle, 4 hard shots at fast balls, 3 low flat shots that go out, 10 short
crosses that go out, 5 rising shots, 7 volleys from far back. enable_sw has a bit for each that happened in the point
================
*/
void game_CheckAdvice(Game *game)
{
    int total;

    if (game->advice.no < 0) {
        if (game->advice.passing_shot_cnt >= 11 && game->advice.lob_shot_cnt == 0) {
            game->advice.no = 8;
            game->advice.passing_shot_cnt = 0;
            game->advice.lob_shot_cnt = 0;
        } else {
            total = game->advice.stroke_cnt + game->advice.volley_cnt;
            if (total >= 3 && game->advice.late_shot_cnt > total * 0.2f && (game->advice.enable_sw & 2)) {
                game->advice.no = 1;
                game->advice.late_shot_cnt = 0;
            } else if (total >= 6 && game->advice.weak_shot_cnt > total * 0.5f && (game->advice.enable_sw & 0x40)) {
                game->advice.no = 6;
                game->advice.weak_shot_cnt = 0;
            } else if (total >= 6 && game->advice.center_shot_cnt > total * 0.5f && (game->advice.enable_sw & 0x200)) {
                game->advice.no = 9;
                game->advice.center_shot_cnt = 0;
            } else if (game->advice.fast_hardhit_cnt > 0 && (game->advice.enable_sw & 0x10)) {
                game->advice.no = 4;
                game->advice.fast_hardhit_cnt = 0;
            } else if (game->advice.flat_out_cnt > 0 && (game->advice.enable_sw & 8)) {
                game->advice.no = 3;
                game->advice.flat_out_cnt = 0;
            } else if (game->advice.flat_out_cnt > 0 && (game->advice.enable_sw & 0x400)) {
                // BUG: that should be short_cross_out_cnt. Without a flat shot that went out, this advice never comes
                game->advice.no = 10;
                game->advice.short_cross_out_cnt = 0;
            } else if (game->advice.rising_shot_cnt > 0 && (game->advice.enable_sw & 0x20)) {
                game->advice.no = 5;
                game->advice.rising_shot_cnt = 0;
            } else if (game->advice.long_volley_cnt > 0 && (game->advice.enable_sw & 0x80)) {
                game->advice.no = 7;
                game->advice.long_volley_cnt = 0;
            }
        }
    }
    if (game->advice.no < 0) {
        return;
    }
    game_SprSetAdviceTsk(game, game->advice.no);
}

/*
================
game_GetCarry

How far a shot flies from the ground to the ground, with that speed, angle and spin
================
*/
float game_GetCarry(BALL *ball, float spd, float ang, int spin, float rs)
{
    SET_VECTOR(&ball->p, 0.0f, 0.0f, 0.0f);
    SET_VECTOR(&ball->v, 0.0f, 0.0f, spd);
    Magvec_VectorRotateX(&ball->v, &ball->v, -ang);
    if (spin == 1) {
        SET_VECTOR(&ball->axis, 1.0f, 0.0f, 0.0f);
    } else {
        SET_VECTOR(&ball->axis, -1.0f, 0.0f, 0.0f);
    }
    ball->rs = rs;
    ball->grav_k = spin == 4 ? 1.1f : 1.0f;    // lob
    BALL_MoveFast(ball);

    return ball->drop_p.z;
}

/*
================
game_MakePowDistTbl

Works out for a player how far each shot flies at 20 steps of power, and at which angle it flies farthest, for
game_GetMinPow. h: forehand, backhand. spin: 0 to 4 are strokes, flat, slice, topspin, drop shot and lob, and 5 is a
volley
================
*/
void game_MakePowDistTbl(Game *game, PLYR *plyr)
{
    register float dist;
    register float d;
    register float ang;
    register float ang_d;
    register float f;
    int spin;
    int n;
    int i;
    int h;
    float pow;
    float spd;
    float rs;
    PLYR_SHOT_PARAM *skill_param;
    SHOT_PARAM *shot_param;
    // in the scratchpad, the fast memory. A register with a constant value leaves no debug record: the name is that of December 2001
    register BALL *ball = (BALL *) 0x70000000;
    u_int fd;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    static char fname[64];

    ball->type = 0;
    n = 20;
    for (h = 0; h < 2; h++) {
        for (spin = 0; spin < 6; spin++) {
            if (spin < 5) {
                skill_param = &plyr->save.skill.stroke[h][1][0][spin];
                if (spin == 3) {
                    shot_param = game_shot_param[4];
                } else if (spin == 4) {
                    shot_param = game_shot_param[5];
                } else {
                    shot_param = &game_shot_param[0][spin];
                }
            } else {
                skill_param = plyr->save.skill.volley[h][1][0];
                shot_param = game_shot_param[1];
            }
            for (i = 0; i < n; i++) {
                if (spin == 4) {
                    pow = (i + 21) * 0.0175f;
                } else {
                    pow = (i + 1) * 0.05f;
                }
                f = sqrtf(skill_param->speed);
                if (spin < 3) {
                    f = sqrtf(f);
                }
                spd = pow * shot_param->pow * f;
                rs = shot_param->rs * skill_param->spin;
                if (spin == 4) {
                    dist = game_GetCarry(ball, spd, 35.0f, spin, rs);
                } else {
                    ang = 35.0f;
                    ang_d = 10.0f;
                    dist = game_GetCarry(ball, spd, ang, spin, rs);

                    do {
                        ang += ang_d;
                        d = game_GetCarry(ball, spd, ang, spin, rs);
                        if (d < dist) {
                            ang_d *= -0.5f;
                        }
                        dist = d;
                    } while (fabsf(ang_d) > 1.0f);
                }
                plyr->save.dist_ang_tbl[h][spin][i].dist = dist;
                plyr->save.dist_ang_tbl[h][spin][i].ang = ang;

                if (dist > 35.0f) {
                    break;
                }
            }
        }
    }
}

/*
================
game_GetMinPow

Returns the least power that carries the player's shot d metres, between two steps of the table, and in ang_dst its
angle. If no step is enough, a3 ends up behind the table
================
*/
static float game_GetMinPow(PLYR *plyr, float d, float *ang_dst)
{
    float pow;
    float d1;
    float d2;
    float ang1;
    float ang2;
    float k;
    int a1;
    int a2;
    int a3;

    if (d >= 30.0f) {
        d = 29.9f;
    }
    a1 = plyr->fore_sgn > 0 ? 0 : 1;
    if (plyr->lob_shot) {
        a2 = 4;
    } else if (plyr->shot_type == 0) {
        if (plyr->drop_shot) {
            a2 = 3;
        } else {
            a2 = plyr->spin_type;
        }
    } else {
        a2 = 5;
    }
    d2 = 0.0f;
    for (a3 = 0; a3 < 21; a3++) {
        d1 = d2;
        d2 = plyr->save.dist_ang_tbl[a1][a2][a3].dist;
        if (d2 > d) {
            break;
        }
    }

    k = (d - d1) / (d2 - d1);

    if (plyr->lob_shot) {
        pow = (a3 + 21 + k) * 0.05f * 0.35f;
    } else {
        pow = (a3 + 1 + k) * 0.05f;
    }
    ang2 = plyr->save.dist_ang_tbl[a1][a2][a3].ang;
    if (a3 > 0) {
        ang1 = plyr->save.dist_ang_tbl[a1][a2][a3 - 1].ang;
    } else {
        ang1 = ang2;
    }
    *ang_dst = ang1 + (ang2 - ang1) * k;

    return pow;
}

/*
================
game_SetServerAndReturner

Marks who serves and who returns. In doubles that depends on the side that the point is played from
================
*/
void game_SetServerAndReturner(Game *game)
{
    int i;

    for (i = 0; i < game->plyr_num; i++) {
        game->plyr[i].is_server = game->plyr[i].is_returner = 0;
    }
    if (game->plyr_num == 1) {    // the mini games
        game->plyr[0].is_returner = 1;
        return;
    }

    game->plyr[game->score.server].is_server = 1;

    if (game->game_mode == 4) {
        switch (game->score.server) {
        case 0:
            game->plyr[3].is_returner = 1;
            break;
        case 1:
            game->plyr[3].is_returner = 1;
            break;
        case 2:
            game->plyr[3].is_returner = 1;
            break;
        case 3:
            game->plyr[0].is_returner = game->plyr[1].is_returner = game->plyr[2].is_returner = 1;
            break;
        }
    } else {
        if (game->is_singles) {
            game->plyr[game->score.server ^ 1].is_returner = 1;
        } else {
            if ((game->score.point[0] + game->score.point[1]) & 1) {    // ADVANTAGE_COURT gives other code here
                game->plyr[(game->score.server | 1) ^ 2].is_returner = 1;
            } else {
                game->plyr[(game->score.server & 2) ^ 2].is_returner = 1;
            }
        }
    }
}

/*
================
game_DispMemInfo

Goes through the memory by type and by use, for a listing that is no longer printed. tbl names the uses, the numbers
that Mem_SetType2 takes
================
*/
void game_DispMemInfo(void)
{
    int i;
    static char *tbl[49] = {
        "DEFAULT", "INIT_BALL", "ON_GAME", "INTRO_VS", "INIT_PLYR", "CHARA_LGT", "INIT_COURT", "ANTCP_BALL",
        "PLYR_LOAD_BUF", "PLYR_REPLAY_BUF", "SKADATA", "SKINFRAME", "CAPTURE", "ANIMATION", "MC_SPR",
        "MC_SAVE_UVTEX", "DRW_INIT", "TITLE", "MODE_SLCT", "GAME_FORM", "VS_SLCT", "SET_SLCT", "COURT_SLCT",
        "CHARA_SLCT", "OPTION", "NAME_ENTRY", "PLTP_DMS", "Q_AND_A", "PLYRTYPESLCT", "STYLE_SLCT", "NTNLTY_SLCT",
        "FORM_SLCT", "RESULT", "GROWTH", "GAMEOVER", "ENDING", "TEX_DIC", "MOVIE", "MUSIC", "MATCH", "WSTART",
        "TRAINING", "MINIGAME", "PHYSICAL", "WIN", "LOSE", "RANKING", "SHOOTING", "??????????????????"
    };

    Mem_GetFree();

    for (i = -15; i <= 0; i++) {
        Mem_DispInfo(i, -99, 0, 0, NULL, NULL);
    }
    Mem_GetFree();

    for (i = 0; i < 48; i++) {
        Mem_DispInfo(-99, i, 0, 0, NULL, tbl);
    }
    Mem_GetFree();

    for (i = -15; i <= 0; i++) {
        Mem_DispInfo(i, 0, 0, 0, NULL, NULL);
    }
    Mem_GetFree();
    Mem_GetMaxFree();

    Mem_DispSeparateInfo(0);
}

/*
================
game_DispProcTime

Reads the timers. Nothing is printed any more
================
*/
void game_DispProcTime(void)
{
    int i;

    for (i = 0; i < 16; i++) {
        Timer_Get(i);
    }
}

/*
================
game_TossUp

Counts down to the toss and throws the ball up. When camera 8 shows the service, it sees a false ball first
("inchiki"), antcp_ball[0], and the play stands still until inchiki_ball_timer runs out: see game_ServiceExecution
================
*/
void game_TossUp(Game *game, PLYR *plyr)
{
    float ang;
    GameTossUpInfo *info;
    MagVec v;
    static int tbl[8] = { 39, 29, 39, 26, 36, 17, 30, 30 };

    if (--game->toss_up_timer <= 0) {
        ang = plyr->end == 0 ? 0.0f : 180.0f;
        if (game->panm[plyr->no].index == 241) {
            info = &game_toss_up_info[8];
        } else {
            info = &game_toss_up_info[plyr->save.service_form];
        }
        v = info->v;
        if (plyr->save.lefty) {
            v.x *= -1.0f;
        }
        Magvec_RotateY(&game->ball.v, &v, ang);
        game->ball.pv = game->ball.v;
        game->ball.stat = 2;
        game->toss_up_timer = info->impact;

        if (game->cur_calg->alg_no == 8) {
            game->antcp_ball[0] = game->ball;
            SET_VECTOR(&game->antcp_ball[0].v, 0.05f * HAND_SIGN(plyr), 0.15f, -0.04f);
            SET_VECTOR(&game->antcp_ball[0].axis, -1.0f, 1.0f, 0.0f);
            Magvec_NormalVector(&game->antcp_ball[0].axis, &game->antcp_ball[0].axis);
            game->antcp_ball[0].rs = 8.0f;
            game->inchiki_ball_timer = tbl[game->plyr[game->score.server].save.service_form] / (60.0f / 50.0f);
            game->server_stop_p = game->plyr[game->score.server].p;
            game->server_stop_anim_t = game->panm[game->score.server].cur;
            game->server_stop_timer = game->timer;
        }
    }
}

/*
================
game_PauseMenuExec

One frame of the pause menu. Returns whether the play stands still. Cross takes an entry: 0 go on, 1 leave the match,
after a question, 2 help
================
*/
BOOL game_PauseMenuExec(Game *game)
{
    unsigned int btn;

    if (game->phase != 31 || game->timer < 3) {
        return FALSE;
    }

    if (game->pause_mode == 0) {
        return FALSE;
    }
    if (game->pause_mode == 2) {
        game->pause_mode = 3;
    }
    btn = IPT_pad[game->pause_pad_no].btn_e;
    if (game->disp_quit_yn) {
        if (((btn & 0x40) && game->quit_yn_csr == 1) || (btn & 0x10)) {
            game->disp_quit_yn = 0;
            game_SndPlaySystem(game, 2);
        } else if (btn & 0x40) {
            game->disp_quit_yn = 0;
            game->next_phase = 41;
            game_SndPlaySystem(game, 0);
            return FALSE;
        } else if (btn & 0x48000) {
            game_SndPlaySystem(game, 1);
            game->quit_yn_csr = 0;
        } else if (btn & 0x82000) {
            game_SndPlaySystem(game, 1);
            game->quit_yn_csr = 1;
        }
    } else if (btn & 0x40) {
        game_SndPlaySystem(game, 0);
        if (game->disp_help) {
            game->disp_help = 0;
        } else if (game->pause_csr == 0) {
            game->hide_game2d_flag = 0;

            game->pause_mode = 4;

            IPT_pad[game->pause_pad_no].btn = IPT_pad[game->pause_pad_no].btn_e = 0;
            return FALSE;
        } else if (game->pause_csr == 1 && !game->hide_game2d_flag && game->pause_mode != 3) {
            game->disp_quit_yn = 1;
            game->quit_yn_csr = 1;
        } else if (game->pause_csr == 2) {
            game->disp_help = 1;
        }
    } else if (!game->disp_help) {
        if (!game->hide_game2d_flag) {
            if (btn & 0x11000) {
                game_SndPlaySystem(game, 1);
                if (--game->pause_csr < 0) {
                    game->pause_csr = 0;
                }
            } else if (btn & 0x24000) {
                game_SndPlaySystem(game, 1);
                if (++game->pause_csr >= 3) {
                    game->pause_csr = 2;
                }
            }
        } else if (IPT_pad[game->pause_pad_no].btn_r & 0x4000) {
            // nothing under this test in the release; 2001, line 3546: the same
        }
    }

    game->pause_timer++;
    return TRUE;
}

/*
================
game_SetGamePad

Gives each player their pad. The right stick works as the shot buttons: up a lob, down a slice, right topspin, left
flat. shot_mask takes buttons away
================
*/
void game_SetGamePad(Game *game)
{
    int i;
    int j;
    int ci;
    int cj;
    PLYR *plyr;
    static int tbl[5][2] = {
        { 0x100000, 0x10 },
        { 0x200000, 0x40 },
        { 0x800000, 0x20 },
        { 0x400000, 0x80 }
    };

    for (i = 0; i < game->plyr_num; i++) {
        plyr = &game->plyr[i];
        if (plyr->is_cpu || (game->game_mode == 0 && game->kwin.string[0])) {
            game->pad[i].btn = game->pad[i].btn_e = 0;
            game->pad[i].ax = game->pad[i].ay = 0;
        } else {
            if (game->plyr_ptn == 5) {    // doubles, a person on each side: 0 and 2
                j = i != 0;
            } else {
                j = i;
            }
            game->pad[i] = IPT_pad[j];
            if (game->cur_calg->alg_no != -3) {
                for (ci = 0;; ci++) {
                    cj = tbl[ci][0];
                    if (cj == 0) {
                        break;
                    }
                    if (game->pad[i].btn & cj) {
                        game->pad[i].btn |= tbl[ci][1];
                    }
                    if (game->pad[i].btn_e & cj) {
                        game->pad[i].btn_e |= tbl[ci][1];
                    }
                }
            }
            game->pad[i].btn_e &= ~game->shot_mask;
            game->pad[i].btn &= ~game->shot_mask;
        }
    }
}

/*
================
game_ChkForeSgn

Decides whether the player takes the ball with the forehand (1) or the backhand (-1), by the side on which it passes
================
*/
void game_ChkForeSgn(Game *game, int plyr_no)
{
    PLYR *plyr;
    BALL *ball;
    MagVec v1;
    MagVec v2;
    MagVec otr;

    plyr = &game->plyr[plyr_no];
    if (plyr->lock) {
        return;
    }
    ball = &game->ball;
    if (ball->stat == 0 || ball->stat == 2 || game->antcp_time <= 0) {
        plyr->fore_sgn = HAND_SIGN(plyr);
        return;
    }

    v1 = ball->v;
    if (Magvec_GetSizeVectorXZ(&v1) == 0.0f) {
        RwV3dSub(&v1, &ball->drop_p, &ball->p0);
        if (Magvec_GetSizeVectorXZ(&v1) == 0.0f) {
            plyr->fore_sgn = HAND_SIGN(plyr);
            return;
        }
    }

    RwV3dSub(&v2, &plyr->p, &ball->p);
    v1.y = v2.y = 0.0f;
    RwV3dCrossProduct(&otr, &v1, &v2);
    plyr->fore_sgn = (otr.y < 0.0f ? 1 : -1) * HAND_SIGN(plyr);
}

/*
================
game_AnmStopAtOnce

Ends a player's animation in this frame, where it stands
================
*/
void game_AnmStopAtOnce(Game *game, int plyr_no)
{
    PANM *panm;

    panm = &game->panm[plyr_no];
    PANM_CorrectPosition(panm);
    if (RhSkinAnimIsPlaying(panm->skin[0])) {
        RhSkinAnimStopAllAnims(panm->skin[0]);
    }
    panm->blend.prev_index = panm->blend_index;
    panm->prev_index = panm->index;
    panm->index = panm->blend_index = -1;
    panm->play.wait = 0;
}

/*
================
game_DbgProc

The developers' keys: select on the second debug pad looks through the memory. Their own camera (5) gets the position
of the one in use
================
*/
void game_DbgProc(Game *game)
{
    if (IPT_dbg_pad2->btn_e & 0x100) {
        // nothing under this test in the release; 2001, line 3665: the same
    }
    if (IPT_dbg_pad2->btn_e & 0x100) {
        game_DispMemInfo();
    }

    if (game->cam_idx == 5 && game->cur_calg) {
        game->cur_calg->wk_v0 = game->cam[game->cam_idx_in_game].p;
        game->cur_calg->wk_v1 = game->cam[game->cam_idx_in_game].r;
        CALG_SetFocus(game->cur_calg, game->calg[game->cam_idx_in_game].focus_x);
    }
}

/*
================
game_CheckPause

Start (0x800) pauses the match. Any of the people playing can do it, and has the menu then
================
*/
void game_CheckPause(Game *game)
{
    int i;
    int j;

    if (game->next_phase >= 0 || game->pause_mode) {
        return;
    }
    if (TSK_FuncSearch(game_MusicDispGetReadyTsk, 0) || game_IsMissDisp(game)) {
        return;
    }

    if (game->phase != 31 || game->timer < 3) {
        return;
    } else if (!game_IsSkipSceneOk()) {
        return;
    }

    if (game->discon >= 0) {
        game->pause_mode = 1;
        game->pause_pad_no = game->discon;
        game->pause_csr = 0;
        game->pause_timer = 0;
        return;
    }

    j = MAX(1, game->plyr_num - game->cpu_num);
    for (i = 0; i < j; i++) {
        if (IPT_pad[i].btn_e & 0x800) {
            game->pause_mode = 1;
            game->pause_pad_no = i;
            game->pause_csr = 0;
            game->pause_timer = 0;

            game_SndPlaySystem(game, 2);
        }
    }
}

/*
================
game_ManipulateDbgLight

Changed the lights of the court with the second debug pad: dbg_csr1 is the light, dbg_csr2 the part of its colour. The
return at the top turns it off

What follows the return leaves no instructions, only the stack of the six locals (144 bytes) and the length in lines. It
is taken from the Japanese Hard Hitter 2 (SLPS-20173, December 2001), whose compiler kept such code. There the function
has the same return, on line 3730, and the same number of lines. guess: the numbers and the statements are still those of that release
================
*/
void game_ManipulateDbgLight(Game *game)
{
    return;

    if (IPT_dbg_pad2->btn & 0x40) {
        MagVec v;
        MagVec yv;
        MagVec rv;
        MagCol *col_p;
        MagMtx mtx;
        unsigned char *p8;

        col_p = &game->court_lgt[game->dbg_csr1]->col;
        if (game->dbg_csr2 == 0) {
            p8 = &col_p->red;
        } else if (game->dbg_csr2 == 1) {
            p8 = &col_p->green;
        } else {
            p8 = &col_p->blue;
        }
        if (IPT_dbg_pad2->btn & 0x1000) {
            *p8 = MAX(0, *p8 - 2);
        } else if (IPT_dbg_pad2->btn & 0x4000) {
            *p8 = MIN(255, *p8 + 2);
        }
        LGT_ReflectColor(game->court_lgt[game->dbg_csr1]);
        if (IPT_dbg_pad2->btn_r & 0x8000) {
            game->dbg_csr2 = MAX(0, game->dbg_csr2 - 1);
        } else if (IPT_dbg_pad2->btn_r & 0x2000) {
            game->dbg_csr2 = MIN(2, game->dbg_csr2 + 1);
        }
        if (game->dbg_csr1 > 0) {    // 0 is the ambient light, which has no direction
            if (IPT_dbg_pad2->btn & 0xF0000) {
                v = game->court_lgt[game->dbg_csr1]->v;
                if (IPT_dbg_pad2->btn & 0x40000) {
                    Magvec_RotateY(&v, &v, 4.0f);
                } else if (IPT_dbg_pad2->btn & 0x80000) {
                    Magvec_RotateY(&v, &v, -4.0f);
                }
                if (IPT_dbg_pad2->btn & 0x30000) {
                    SET_VECTOR(&yv, 0.0f, 1.0f, 0.0f);
                    RwV3dCrossProduct(&rv, &yv, &v);
                    Magmtx_InitMatrix(&mtx);
                    if (IPT_dbg_pad2->btn & 0x10000) {
                        Magmtx_Rotate(&mtx, &rv, 4.0f);
                    } else {
                        Magmtx_Rotate(&mtx, &rv, -4.0f);
                    }
                    Magmtx_Transform(&mtx, &v, &v);
                }
                LGT_SetDirPos(game->court_lgt[game->dbg_csr1], &v, NULL);
                game->court_lgt[game->dbg_csr1]->v = v;
            }
        }
        if (IPT_dbg_pad2->btn_e & 0x80) {
            game_SetLightTestParam(game, game->court_lgt);
        }
    } else {
        if (IPT_dbg_pad2->btn_r & 0x1000) {
            game->dbg_csr1 = MAX(0, game->dbg_csr1 - 1);
        } else if (IPT_dbg_pad2->btn_r & 0x4000) {
            game->dbg_csr1 = MIN(4, game->dbg_csr1 + 1);
        }
        if (IPT_dbg_pad2->btn_r & 0x8000) {
            game->dbg_csr2 = MAX(0, game->dbg_csr2 - 1);
        } else if (IPT_dbg_pad2->btn_r & 0x2000) {
            game->dbg_csr2 = MIN(2, game->dbg_csr2 + 1);
        }
    }
}

/*
================
game_ChgCamera

Left and right change the camera during a match: 0 to 3 in singles, 0 to 2 in doubles. Not while the ball is being
tossed up for a service that has a camera of its own
================
*/
void game_ChgCamera(Game *game)
{
    int idx;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int max;

    if (game->cur_calg->alg_no == -3 && (IPT_menu_pad->btn & 2)) {    // the developers' camera, by pad
        return;
    }
    if (IPT_menu_pad->btn_e & 0xA000) {
        if (game->phase == 31 && !game->disp_quit_yn && (game->game_mode == 2 || game->game_mode == 1)) {
            // 0, 10, 12 and 11 are what the cameras 0 to 3 start with
            if (game->plyr[game->score.server].stat == 1 && game->cur_calg->alg_no && game->cur_calg->alg_no != 10
                    && game->cur_calg->alg_no != 12 && game->cur_calg->alg_no != 11) {
                return;
            }

            max = game->is_singles ? 3 : 2;
            if (IPT_menu_pad->btn_e & 0x2000) {
                if (++game->cam_idx_in_game > max) {
                    game->cam_idx_in_game = 0;
                }
            } else {
                if (--game->cam_idx_in_game < 0) {
                    game->cam_idx_in_game = max;
                }
            }
            game_CamSetCurIdx(game, game->cam_idx_in_game);
        }
    }
}

/*
================
game_StopAllPlyrAnim

Has all players' animations ended after this frame
================
*/
void game_StopAllPlyrAnim(Game *game)
{
    int j;

    for (j = 0; j < game->plyr_num; j++) {
        game->anm_stop[j] = 1;
    }
}

/*
================
game_InitRecord
================
*/
void game_InitRecord(Game *game)
{
    int i;

    for (i = 0; i < 2; i++) {
        memset(&game->record[i], 0, sizeof(game->record[i]));
    }
}

/*
================
game_IsOtherCsrExist

While characters are chosen: returns whether player plyr_no can't take character cn, because someone else has it, or
because it is an empty place of the saved ones (15 to 18). Players who are still choosing (0x40) and whose turn hasn't
come don't count
================
*/
BOOL game_IsOtherCsrExist(Game *game, int pad, int plyr_no, int cn)
{
    int cn2;
    int i;
    int slcting;
    BOOL active_cpu = TRUE;

    cn &= 0x3F;

    if (pad && cn >= 16 && cn < 20) {
        i = cn - 16;
        if (game->plyr_save_buf[i].type < 0) {
            return TRUE;
        }
    }

    slcting = 0xC0;
    for (i = 0; i < game->plyr_num; i++) {
        cn2 = game->plyr[i].chara_no;
        if (cn2 & slcting) {
            if (i == 0 && game->plyr_ptn != 6) {
                active_cpu = FALSE;
            } else if (i == 2 && game->plyr_ptn == 6) {
                active_cpu = FALSE;
            } else if (game->plyr[i].is_cpu) {
                if (active_cpu) {
                    active_cpu = FALSE;
                } else if (game->plyr_ptn == 5) {
                    if (i == 1 && (game->plyr[0].chara_no & slcting)) {
                        continue;
                    } else if (i == 3 && (game->plyr[2].chara_no & slcting)) {
                        continue;
                    }
                } else {
                    continue;
                }
            }
        }

        if (i != plyr_no) {
            cn2 &= 0x3F;
            if (cn == cn2) {
                return TRUE;
            }
        }
    }
    return FALSE;
}

/*
================
game_GetCharaSlctActiveCpu

Returns the first player of the computer whose character isn't chosen yet, or -1
================
*/
int game_GetCharaSlctActiveCpu(Game *game)
{
    int i;

    for (i = 0; i < game->plyr_num; i++) {
        if (game->plyr[i].is_cpu && (game->plyr[i].chara_no & 0x40)) {
            break;
        }
    }
    if (i >= game->plyr_num) {
        i = -1;
    }
    return i;
}

/*
================
game_AvoidCharaBatting

Moves a player who is about to choose to a character that nobody has: their own if it is free, or else the first free
one ("batting": a clash)
================
*/
void game_AvoidCharaBatting(Game *game, int plyr_idx)
{
    int i;
    int j;
    int cn;
    int cn2;
    BOOL first;

    i = plyr_idx;
    if (i < 0) {
        return;
    }
    cn = game->plyr[i].chara_no & 0x3F;
    first = TRUE;

    while (1) {
        for (j = 0; j < game->plyr_num; j++) {
            if (i == j) {
                continue;
            }
            cn2 = game->plyr[j].chara_no;
            if (game->plyr_ptn == 5) {
                if (j == 1 && (game->plyr[0].chara_no & 0x40)) {
                    continue;
                } else if (j == 3 && (game->plyr[2].chara_no & 0x40)) {
                    continue;
                }
            } else {
                if (game->plyr[j].is_cpu && (cn2 & 0x40)) {
                    continue;
                }
            }
            cn2 &= 0x3F;
            if (cn2 != cn) {
                continue;
            }
            break;
        }

        if (j < game->plyr_num) {
            if (first) {
                cn = 0;
                first = FALSE;
            } else {
                cn++;
            }
        } else {
            break;
        }
    }

    game->plyr[i].chara_no = cn | 0x40;
}

/*
================
game_ChrSlctGetName

The name of the character that a player has chosen or stands on, "" for an empty place
================
*/
char *game_ChrSlctGetName(Game *game, int plyr_no)
{
    static char *empty = "";
    PLYR_SAVE *save;
    int cn;

    cn = game->plyr[plyr_no].chara_no & 0x3F;
    if (cn < 16) {
        return PLYR_GetName(cn);
    } else if (cn < 20) {
        save = &game->plyr_save_buf[cn - 16];
        if (save->type < 0) {
            return empty;
        } else {
            return save->name;
        }
    } else {
        return empty;
    }
}

/*
================
game_BallBounce

The server's trick before the service: bounces the ball on the ground twice. The rest of the time the ball is in the
hand
================
*/
void game_BallBounce(Game *game)
{
    static int tt1 = 27;
    static int tt2 = 45;
    static int tt3 = 57;
    static int tt4 = 70;
    static MagVec fsv1 = { 0.005f, -0.1f, 0.0f };
    static MagVec fsv2 = { 0.0f, -0.1f, 0.0f };
    BALL *ball;
    PLYR *plyr;
    float y;
    MagVec v;
    int t;

    ball = &game->ball;
    plyr = &game->plyr[game->score.server];
    t = ball->time;
    if (t < tt1 || (t >= tt2 && t < tt3) || t >= tt4) {
        if (t >= tt4) {
            ball->stat = 0;
            ball->time = 0;
            return;
        }

        game->set_ball_in_hand = TRUE;
    } else if (ball->time == tt1 || ball->time == tt3) {
        if (ball->time == tt1) {
            ball->v = fsv1;
        } else {
            ball->v = fsv2;
        }
        ball->v.x *= HAND_SIGN(plyr) * END_SIGN(plyr);
        ball->pv = ball->v;
    } else {
        ball->ppv = ball->pv;
        ball->pv = ball->v;
        RwV3dAdd(&v, &ball->pv, &ball->ppv);
        RwV3dScale(&v, &v, 0.5f);
        RwV3dAdd(&ball->p, &ball->p, &v);
        ball->v.y -= 9.8f / 50.0f / 50.0f;

        y = 0.0325f - 0.01f;
        if (ball->p.y < y && v.y < 0.0f) {
            ball->v.y *= -0.8f;
            ball->pv = ball->v;
            ball->p.y = y;
        }
    }
    ball->time++;
}

/*
================
game_FirstBoundProc

The ball bounces for the first time: in, out, fault or let. x and z are turned to the half where it should come down.
Calls and the crowd's reaction follow at once; the point is given later, in game_PointProc
================
*/
void game_FirstBoundProc(Game *game)
{
    float x;
    float z;
    int i;

    if (game->plyr_num < 2) {    // the mini games
        x = game->ball.p.x;
        z = game->ball.p.z;
        if (game->shot_cnt >= 2) {
            z *= -1.0f;
        }
    } else {
        // i is a player of the side that has hit the ball
        if (game->is_singles) {
            i = game->turn ^ 1;
        } else {
            if (game->game_mode == 4) {
                i = game->turn == 0 ? 3 : 0;
            } else {
                i = game->turn == 0 ? 2 : 0;
            }
        }
        x = game->ball.p.x;
        z = game->ball.p.z * -END_SIGN(&game->plyr[i]);
    }
    if (game->ball.stat == 3) {
        if (!ADVANTAGE_COURT(&game->score)) {
            x *= -1.0f;
        }
        x *= END_SIGN(&game->plyr[game->score.server]);
        if (CORT_IsFault(x, z)) {
            game_SetDispJudgeTsk(game, game->score.second_service ? 2 : 1);
            if (z > 0.0f) {
                game_SndPlayJudge(game, 2);
            }
            if (game->score.second_service) {
                game->record[game->plyr[game->score.server].team].dbl_faults++;
            }
            game_NrtSetInfoOut(game, 0, 0, 0, 1);
            game_SndPlayEnv(game, 0);
            if (fabsf(z) > 6.4f && fabsf(x) <= 4.115f) {
                game_PlaySeParam(1015, 80, 60, 64);    // DSOUND_SE_ETC_HOISTLE
            }
        } else {
            if (game->ball.let) {
                game_SetDispJudgeTsk(game, 0);
            } else {
                if (!game->score.second_service) {
                    game->record[game->plyr[game->score.server].team].sv1st_success++;
                }
            }
            game->ball.bound_in = 1;
        }
        if (!game->score.second_service) {
            game->record[game->plyr[game->score.server].team].sv1st_total++;
        }
    } else {
        if (game->game_mode == 3) {
            game->ball.bound_in = 1;
        } else {
            if (CORT_IsOut(x, z)) {
                game_NrtSetInfoOut(game, 0, 1, 1, 0);

                if (z > 0.0f) {
                    game_SetDispJudgeTsk(game, 3);

                    game_SndPlayJudge(game, 0);
                    game_NrtSetInfoOut(game, 0, 1, 0, 0);
                }
                game_SndPlayEnv(game, 0);
            } else {
                game->ball.bound_in = 1;
            }
        }
    }
    game->mark_p = game->ball.p;
    game->mark_wait = 30;
    game->last_drop_time = game->rally_time;
    game->last_drop_p = game->ball.p;
    game_SetBallAto(game);
}

/*
================
game_PointProc

The ball is dead. After a fault or a let the service is repeated (phase 29). Otherwise someone gets the point, and
phase_after_replay says where the match goes from here: 28 the next point, 27 the next game, 26 the next set, 34 the end
================
*/
void game_PointProc(Game *game)
{
    int cg;
    int ptype;
    int stype;
    int mtype;
    int chg_end;
    int cur_set;
    int i;

    cg = ptype = stype = mtype = chg_end = -1;
    if (game->ball.stat == 3) {
        if (!game->ball.bound_in) {
            if (!game->score.second_service) {
                for (i = 0; i < game->plyr_num; i++) {
                    game->anm_stop[i] = 1;
                }
                game->is_1st_service_fault = TRUE;
                game->scene_change = 1;
                game->next_phase = 29;
            }
        } else if (game->ball.let) {
            for (i = 0; i < game->plyr_num; i++) {
                game->anm_stop[i] = 1;
            }
            game->scene_change = 1;
            game->next_phase = 29;
        }
    }
    if (game->next_phase < 0) {
        game->phase_after_replay = -1;

        game->score_result = game_AddPoint(game);
        game_AddSkillShotCnt(game);

        switch (game->score_result) {
        case 0:
            ptype = 0;
            if (game->score.tie_break) {
                i = game->score.point[0] + game->score.point[1];
                if (i > 0 && i % 6 == 0) {    // in a tie-break they change ends after every six points
                    if (game->game_mode != 4) {
                        if (!game->vs_com_flag || game->option.change_end_sw) {
                            game->change_end = TRUE;
                        }
                    }
                }
            }
            if (game->score.set_compo == 0) {    // in a match of one tie-break, each point against the service counts
                if (game->get_team != game->plyr[game->score.server].team) {
                    game->record[game->get_team].break_pnt_won++;
                }
            }
            if (Score_WhoseMatchPoint(&game->score) >= 0) {
                stype = 1;    // match point
            } else if (game->score.set_compo) {
                if (Score_WhoseGamePoint(&game->score) == (game->plyr[game->score.server].team ^ 1)) {
                    stype = 0;    // break point
                }
            }
            game->phase_after_replay = 28;
            break;
        case 1:
            cur_set = game->score.set_cnt[0] + game->score.set_cnt[1];    // CURRENT_SET gives other code here
            if ((game->score.game_cnt[cur_set][0] + game->score.game_cnt[cur_set][1]) & 1) {
                if (game->game_mode != 4) {
                    if (!game->vs_com_flag || game->option.change_end_sw) {
                        game->change_end = TRUE;
                    }
                }
            } else if (game->score.game_cnt[cur_set][0] == 6 && game->score.game_cnt[cur_set][1] == 6) {
                game->score.tie_break = TRUE;
                stype = 4;    // tie-break
            }
            ptype = 1;
            game->phase_after_replay = 27;
            break;
        case 2:
            ptype = 1;
            game->phase_after_replay = 26;
            break;
        case 3:
            if (game->score.set_compo == 0) {    // in a match of one tie-break, each point against the service counts
                if (game->get_team != game->plyr[game->score.server].team) {
                    game->record[game->get_team].break_pnt_won++;
                }
            }
            game->phase_after_replay = 34;
            break;
        }
        if (game->score_result == 1 || game->score_result == 2 || game->score_result == 3) {
            if (game->get_team != game->plyr[game->score.server].team) {
                if (game->score.set_compo) {
                    game->record[game->get_team].break_pnt_won++;
                }
            }
        }
        if (game->change_end) {
            chg_end = 2;    // change of ends
        }

        if (game->phase_after_replay >= 0) {
            game->next_phase = 32;    // replay
            game_StopAllPlyrAnim(game);
            game->scene_change = 1;
        }
        game_NrtPoint(game, 1);
        game_SndPlayCount(game);
        game_SetDispPointTsk(game, ptype);
        game_SetDispSituationTsk(game, stype);
        game_SetDispSituationTsk(game, chg_end);
        game_SetDispWinLoseTsk(game);
    }
    game_CheckAdvice(game);
    game->ball.stat = 5;
}

/*
================
game_InitAdvice
================
*/
void game_InitAdvice(Game *game)
{
    memset(&game->advice, 0, sizeof(game->advice));
    game->advice.no = -1;
}

/*
================
game_MakeIcon

Writes the model of the memory card icon as text for the developers' converter, from logo1.dff to logo4.dff into logo.mdl.
The return at the top turns it off

What follows the return leaves no instructions, but all its texts are in the executable, and the debug info has the lines
of its six loops. The statements are those of December 2001, which has the same return, on line 4335, and the same number of
lines. guess: they are unchanged
================
*/
static void game_MakeIcon(int no)
{
    RpClump *clump[4];
    RpAtomic *atom[4];
    RpGeometry *geo[4];
    RpMorphTarget *mrp[4];
    RwTexCoords *txc[4];
    RpMaterial **mat[4];
    int tri_num[4];
    RwV3d *v;
    RwRGBA *col;
    int i;
    int j;
    int k;
    int mi;
    int n;
    int ic;
    int fd;
    int len;
    int num;
    static char str[256];

    return;

    num = 4;
    for (ic = 0; ic < num; ic++) {
        sprintf(str, "host0:../graph_conv/icon/logo%d.dff", ic + 1);
        clump[ic] = UTL_ReadClump(str);
        if (!clump[ic]) {
            DBG_FatalErr("can not open file\n", str, NULL, NULL);
        }
        atom[ic] = UTL_GetFirstAtomic(clump[ic]);
        geo[ic] = atom[ic]->geometry;
        mrp[ic] = geo[ic]->morphTarget;
        txc[ic] = geo[ic]->vertexTexCoords;
        mat[ic] = geo[ic]->matList.materials;
        tri_num[ic] = geo[ic]->numTriangles;
    }
    strcpy(str, "host0:../graph_conv/icon/logo.mdl");
    if ((fd = sceOpen(str, 0x602)) < 0) {
        return;
    }

    len = sprintf(str, ";----------- MODEL SECTION -----------\n");
    sceWrite(fd, str, len);
    len = sprintf(str, "%d \t;[nb of vertices]\n\n", tri_num[0] * 3);
    sceWrite(fd, str, len);
    n = 0;
    for (i = 0; i < tri_num[0]; i++) {
        for (j = 0; j < 3; j++) {
            k = geo[0]->triangles[i].vertIndex[j];
            v = &mrp[0]->verts[k];
            len = sprintf(str, "%f, %f, %f \t;[position %d]\n", v->x, -v->y, -v->z, n);
            sceWrite(fd, str, len);

            for (ic = 1; ic < num; ic++) {
                k = geo[ic]->triangles[i].vertIndex[j];
                v = &mrp[ic]->verts[k];
                len = sprintf(str, "%f, %f, %f\n", v->x, -v->y, -v->z, n);
                sceWrite(fd, str, len);
            }

            v = &mrp[0]->normals[k];
            len = sprintf(str, "%f, %f, %f \t;[normal %d]\n", v->x, -v->y, -v->z, n);
            sceWrite(fd, str, len);
            mi = geo[0]->triangles[i].matIndex;
            if (!mat[0][mi]->texture) {
                len = sprintf(str, "%f, %f \t\t;[st %d]\n", 0, 0, n);
            } else {
                len = sprintf(str, "%f, %f \t\t;[st %d]\n", txc[0][k].u, txc[0][k].v, n);
            }
            sceWrite(fd, str, len);
            col = &mat[0][mi]->color;
            len = sprintf(str, "%d, %d, %d, %d \t\t;[rgba %d]\n\n", col->red / 2, col->green / 2, col->blue / 2, 128, n);
            sceWrite(fd, str, len);
            n++;
        }
        MAIN_WaitVSync(1);
    }
    sceClose(fd);
    printf("complete.\n\n");

    for (i = 0; i < 2; i++) {
        MAIN_WaitVSync(300);
        printf("\n");
    }
    for (ic = 0; ic < num; ic++) {
        RpClumpDestroy(clump[ic]);
    }

    for (;;) {
    }
}

/*
================
game_InitAto

No marks on the ground
================
*/
void game_InitAto(Game *game)
{
    int i;

    for (i = 0; i < 64; i++) {
        game->ato[i].type = -1;
    }
    game->ato_idx = 0;
}

/*
================
game_SetAto

Now and then a player who runs leaves a mark on the ground, for 15 seconds. Only in singles, and on all surfaces but
grass only inside the court
================
*/
void game_SetAto(Game *game)
{
    GameAto *ato;
    int i;

    if (!game->is_singles) {
        return;
    }
    for (i = 0; i < game->plyr_num; i++) {
        if (game->plyr[i].stat != 4) {
            continue;
        }
        if (Magvec_GetSizeVectorXZ(&game->plyr[i].v) < 0.05f) {
            break;    // BUG: when the first player stands still, the second leaves no marks either
        }

        if (RANDOM() % 30 != 10) {
            continue;
        }
        if (game->cort.surface != 1) {    // 1: grass
            if (fabsf(game->plyr[i].p.x) > game->cort.width * 0.5f - 1.0f
                    || fabsf(game->plyr[i].p.z) > game->cort.length * 0.5f - 1.0f) {
                continue;
            }
        }

        ato = &game->ato[game->ato_idx];
        ato->type = RANDOM() % 4 + 1;
        ato->x = game->plyr[i].p.x;
        ato->z = game->plyr[i].p.z;
        ato->r = RANDOM() % 360;
        ato->timer = 750;
        if (++game->ato_idx >= 64) {
            game->ato_idx = 0;
        }
    }
}

/*
================
game_SetBallAto

The mark of the ball where it bounces: a long one if it comes in flat
================
*/
void game_SetBallAto(Game *game)
{
    GameAto *ato;
    BALL *ball;
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    ball = &game->ball;
    if (game->cort.surface != 1) {    // 1: grass
        if (fabsf(ball->p.x) > game->cort.width * 0.5f - 0.1f || fabsf(ball->p.z) > game->cort.length * 0.5f - 0.1f) {
            return;
        }
    }

    ato = &game->ato[game->ato_idx];
    if (fabsf(ball->v.y) / MAX(0.0001f, fabsf(ball->v.z)) < 0.3f) {
        ato->type = 5;
    } else {
        ato->type = 0;
    }
    ato->x = ball->p.x;
    ato->z = ball->p.z;
    if (ball->v.z > 0.0f) {
        ato->r = 0.0f;
    } else {
        ato->r = 180.0f;
    }
    ato->timer = 750;
    if (++game->ato_idx >= 64) {
        game->ato_idx = 0;
    }
}

/*
================
game_CdFopen

Looks for a file on the disc, for game_CdFread
================
*/
void game_CdFopen(char *fname)
{
    int ret;

    while (Sound_IsCdReading()) {
    }

    do {
        ret = sceCdDiskReady(0);
    } while (ret != 2);    // 2: the drive is ready

    ret = sceCdSearchFile(&game_fp, fname);    // 0: not found. Only the release of 2001 has a message for that
}

/*
================
game_CdFread

Reads the next sectors of the file. The last byte is set to 0x99 first; if it is still that afterwards, they are read
again
================
*/
void game_CdFread(void *dst, int sectors)
{
    int ret;
    int err;
    int rpt;

    while (Sound_IsCdReading()) {
    }

    ((u_char *) dst)[sectors * 2048 - 1] = 0x99;

    do {
        rpt = 0;

        do {
            do {
                do {
                    ret = sceCdDiskReady(0);
                } while (ret != 2);    // 2: the drive is ready
                ret = sceCdRead(game_fp.lsn, sectors, dst, &game_fp_mode);
            } while (!ret);
            ret = sceCdSync(0);
            err = sceCdGetError();
        } while (err);
        if (((u_char *) dst)[sectors * 2048 - 1] == 0x99) {
            sceCdBreak();
            rpt = 1;
        }
    } while (rpt);
    game_fp.lsn += sectors;
}

/*
================
game_InitBallStat

The ball before a service
================
*/
void game_InitBallStat(Game *game)
{
    game->ball.stat = 0;
    game->ball.pre_bound_cnt = 0;
    game->ball.bound_cnt = 0;
    game->ball.time = 0;
    game->ball.let = 0;
    game->ball.grav_k = 1.0f;
    game->ball.slip = 0;
    game->ball.wall_reflect = 0;
    game->ball.powerful = 0;
    game->ball.shot_type = -1;
}

/*
================
game_ServiceExecution

One frame of the service seen from close by, in place of the play: moves the ball that game_TossUp has set up. After
the last one, puts the server back to where the play has stopped
================
*/
void game_ServiceExecution(Game *game)
{
    PLYR *plyr;
    PANM *panm;

    BALL_Move(game->antcp_ball, 0.0f, 1, &game->cort);
    if (!--game->inchiki_ball_timer) {
        plyr = &game->plyr[game->score.server];
        panm = &game->panm[game->score.server];
        plyr->p = game->server_stop_p;
        RhSkinAnimStopAllAnims(panm->skin[0]);
        RhSkinAnimDirectStartAnim(panm->skin[0], PANM_GetAnimName(panm->index), game->server_stop_anim_t / 50.0f,
                panm->play.end, panm->play.speed, panm->play.weight, 0, 1);

        PANM_SetPosition(panm);
        game_DrwPlayerPreProc(game, game->score.server);
        game->timer = game->server_stop_timer;
    }
}

/*
================
game_ChkChargeDispSw

L1 and R1 together show and hide the concentration and the charge
================
*/
void game_ChkChargeDispSw(Game *game)
{
    int i;
    int j;

    j = MAX(1, game->plyr_num - game->cpu_num);
    for (i = 0; i < j; i++) {
        if ((IPT_pad[i].btn & 0xC) == 0xC && (IPT_pad[i].btn_e & 0xC)) {
            game->hide_mentality_flag ^= 1;
            break;
        }
    }
}

/*
================
game_AddEfctTimer

The timers of the mark where the ball came down and of the shaking net
================
*/
void game_AddEfctTimer(Game *game)
{
    game->rally_time_inc = TRUE;
    if (game->mark_wait > 0) {
        game->mark_wait--;
    }
    if (game->net_vibraion) {
        if (--game->net_vib_timer <= 0) {
            game->net_vibraion = game->net_vib_timer = 0;
        }
    }
}

/*
================
game_InitEmotion

Sets up the scene after a point or a game: who is seen, which animation and camera, and where the players stand. Those
who aren't to be in the picture are put 1000 m away. The numbers of the cameras are at game_calg_tbl (game_cam.c)
================
*/
void game_InitEmotion(Game *game)
{
    PLYR *plyr;
    MagVec v;
    int i;

    MAIN_SetFPS(25);
    game_SetEmotionPlyrNo(game);
    for (i = 0; i < game->plyr_num; i++) {
        PANM_StopAll(&game->panm[i]);
        game_SetEmotionAnim(game, i);
        game->anm_stop[i] = 0;
    }

    game_SetEmotionCalg(game);

    if (game->cur_calg->next_alg_no == 5) {
        for (i = 0; i < game->plyr_num; i++) {
            game->plyr[i].p.x = END_SIGN(&game->plyr[i]);
            game->plyr[i].p.z = 7.0f * END_SIGN(&game->plyr[i]);
        }
    } else if (game->cur_calg->next_alg_no == 85 || game->cur_calg->next_alg_no == 92) {
        plyr = &game->plyr[game->rply_plyr_no];
        PLYR_Init2(plyr);

        plyr = plyr->opp_plyr;
        plyr->p.z = 1000.0f;
    } else if (game->cur_calg->next_alg_no == 86 || game->cur_calg->next_alg_no == 91) {
        plyr = &game->plyr[game->rply_plyr_no];
        plyr->p.x = -(game->cort.half_width + 1.0f);
        plyr->p.z = -4.0f;
        if (plyr->end) {
            plyr->p.x *= -1.0f;
            plyr->p.z *= -1.0f;
        }

        plyr = plyr->opp_plyr;
        plyr->p.z = 1000.0f;
    } else {
        for (i = 0; i < game->plyr_num; i++) {
            game->plyr[i].p.x = MIN(5.0f, MAX(-5.0f, game->plyr[i].p.x));
            if (fabsf(game->plyr[i].p.z) < 3.0f) {
                game->plyr[i].p.z = 3.0f * END_SIGN(&game->plyr[i]);
            } else if (fabsf(game->plyr[i].p.z) > 12.0f) {
                game->plyr[i].p.z = 12.0f * END_SIGN(&game->plyr[i]);
            }
        }
    }

    if (!game->is_singles) {
        plyr = &game->plyr[game->rply_plyr_no];
        for (i = 0; i < 2; i++) {
            if (plyr->pair) {
                if (Magvec_GetDistanceXZ(&plyr->p, &plyr->pair->p) < 2.0f) {
                    RwV3dSub(&v, &plyr->pair->p, &plyr->p);
                    Magvec_ResizeVector(&v, &v, 2.0f);
                    RwV3dSub(&plyr->pair->p, &plyr->p, &v);
                }
                plyr = &game->plyr[(plyr->team ^ 1) * 2];
            }
        }
    }
    for (i = 0; i < game->plyr_num; i++) {
        game->plyr[i].pp = game->plyr[i].p;
        PANM_ReInit(&game->panm[i]);
        if (game->emotion_anm_no[i] == 281) {
            MagVec v;

            RwV3dSub(&v, &game->plyr[i].opp_plyr->p, &game->plyr[i].p);
            if (game->plyr[i].end) {
                Magvec_RotateY(&v, &v, 180.0f);
            }
            PANM_SetRotationImm(&game->panm[i], -RAD2DEG(atan2f(v.x, -v.z)));
        }
        game_DrwPlayerPreProc(game, i);
    }
    game_CalgExec(game);
    game->chara_lgt_tbl = game_GetCharaLightTbl(game);

    if (game_IsEmtUseBall(game)) {
        game->emotion_ball_stat = 1;
    } else {
        game->emotion_ball_stat = 0;
    }
    game->after_play = 1;
}
