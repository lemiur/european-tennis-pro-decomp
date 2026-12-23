// game_spr.c -- the 2D displays of a match: the score, the players' boxes, the umpire's calls, the pause menu, the effects
//
// Most of them are tasks (tsk.c). Their places come from layouts: on_lay0 for play, sc1_lay0 and sc2_lay0 for the score,
// res_lay0 for the result, vc_lay0 for the presentation, rep_lay0 for the replay and ad_lay0 for the advice.

#include "common.h"

// not used
static int plyr_col[][3] = {
    { 0, 160, 255 },
    { 255, 200, 0 },
    { 0, 255, 87 },
    { 255, 0, 142 }
};
// not used
static int chrslct_csr_obj_no[2][2][4] = {
    {
        { 8, 9 },
        { 8, 39, 9, 41 }
    },
    {
        { 11, 13 },
        { 11, 38, 13, 40 }
    }
};
static char *ptype_str[] = { "typ_net", "typ_all", "typ_hard", "typ_strk" };    // not used
static char *point_str[] = { "n2_0", "n2_15", "n2_30", "n2_40", "n2_adv", "n2_deu" };

// by the number from game_GetWhoSprIdx
static char *who_str2[] = {
    "sp_res01", "sp_res02", "sp_res03", "sp_res04", "sp_res05", "sp_res06", "sp_res07", "sp_res08", "sp_res09"
};
static char *who_str3[] = { "1p", "2p", "3p", "4p", "com_s", "com_1_s", "com_2_s", "com_3_s", "com_4_s" };    // not used
static char *on_ct_str[] = {
    "on_ct01", "on_ct02", "on_ct03", "on_ct04", "on_ct05", "on_ct06", "on_ct07", "on_ct08", "on_ct09"
};
// not used
static char *who_str5[] = { "1p_s", "2p_s", "3p_s", "4p_s", "com_s", "com_1_s", "com_2_s", "com_3_s", "com_4_s" };

static char *ending_tex_tbl[] = {
    "staff", "director", "program", "designer", "sound", "voice", "special", "executive", "copylght", "present",
    NULL
};

// the sprites of the players' boxes, looked up at the start of each point
static struct {
    SprInfo *gauge01[4];                            // 0x0
    SprInfo *on_ramp;                               // 0x10
    SprInfo *on_ct[4];                              // 0x14
    SprInfo *lv_bg;                                 // 0x24
    SprInfo *charge;                                // 0x28
    SprInfo *bar;                                   // 0x2C
    SprInfo *on_s01;                                // 0x30
    SprInfo *on_s02;                                // 0x34
    SprInfo *on_s03;                                // 0x38
    SprInfo *on_s04;                                // 0x3C
    SprInfo *sp_ment;                               // 0x40
    SprInfo *sp_char;                               // 0x44
    SprInfo *sp_miss;                               // 0x48
} on_game_spr;

// and where they stand, for each player
static struct {
    MagVec gauge;                                   // 0x0
    MagVec on_ramp[3];                              // 0xC
    MagVec on_ct;                                   // 0x30
    MagVec lv_bg;                                   // 0x3C
    MagVec num_l;                                   // 0x48
    MagVec charge;                                  // 0x54
    MagVec bar;                                     // 0x60
    MagVec on_s01;                                  // 0x6C
    MagVec on_s03;                                  // 0x78
    MagVec on_s04;                                  // 0x84
    MagVec n1_100;                                  // 0x90
    MagVec n1_10;                                   // 0x9C
    MagVec n1_1;                                    // 0xA8
    MagVec sp_ment;                                 // 0xB4
    MagVec sp_char;                                 // 0xC0
} plyr_spr_p[4];

/*
================
game_GetWhoSprIdx

Returns which label a player gets: 0 to 3 for the pads, 4 to 7 for the computer's players, 8 if there is only one of those
================
*/
int game_GetWhoSprIdx(Game *game, int idx)
{
    int who;

    if (game->plyr[idx].is_cpu) {
        if (game->cpu_num >= 2) {
            who = game->plyr[idx].cpu_no + 4;
        } else {
            who = 8;
        }
    } else if (game->plyr_ptn == 5 && idx == 2) {
        who = 1;
    } else {
        who = idx;
    }
    return who;
}

/*
================
game_GetApos

Gives the place of the no-th object called name under parent
================
*/
void game_GetApos(LayObj *parent, char *name, MagVec *p, int no)
{
    Layout_GetLayObj_APos(Layout_GetLayObj_PN(parent, name, no), (float *) p, &p->y);
}

/*
================
game_NormSprV
================
*/
void game_NormSprV(SprInfo *spr, MagVec *p, int alpha)
{
    Spr_NormSpr(spr, p->x, p->y, p->z, alpha);
}

/*
================
game_SprTskDispServiceSpeed

The speed of the service, beside the server's box
================
*/
void game_SprTskDispServiceSpeed(Tsk *tsk)
{
    Game *game;
    PLYR *plyr;
    SprInfo *spr;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int spd;
    int i;
    static char str[16] = "n1_0";

    if (tsk->stat == -2 || tsk->stat == -1) {
        TSK_DelSelf(tsk);
        return;
    }

    game = tsk->ptr;
    plyr = &game->plyr[game->score.server];

    if (game->game_mode != 1 && game->game_mode != 2 && game->game_mode != 0) {
        TSK_DelSelf(tsk);
        return;
    }

    if (game->phase != 31) {
        TSK_DelSelf(tsk);
        return;
    }

    if (game->pause_mode) {
        return;
    }
    if (game->hide_mentality_flag) {
        return;
    }
    if (tsk->timer < 20) {
        return;
    }
    if (tsk->timer >= 151) {
        TSK_DelSelf(tsk);
        return;
    }

    spd = (int) tsk->work[0];
    i = game->score.server;
    game_NormSprV(on_game_spr.on_s04, &plyr_spr_p[i].on_s04, 255);
    str[3] = spd % 10 + '0';
    game_NormSprV(Spr_GetSprInfoByName(str), &plyr_spr_p[i].n1_1, 255);
    spd /= 10;
    if (spd > 0) {
        str[3] = spd % 10 + '0';
        game_NormSprV(Spr_GetSprInfoByName(str), &plyr_spr_p[i].n1_10, 255);
        spd /= 10;
        if (spd > 0) {
            str[3] = spd % 10 + '0';
            game_NormSprV(Spr_GetSprInfoByName(str), &plyr_spr_p[i].n1_100, 255);
        }
    }
}

/*
================
game_SetDispServiceTsk

Starts the display of the speed, in km/h. Each press of the button L3 during the toss has made it 1 km/h higher
================
*/
void game_SetDispServiceTsk(Game *game)
{
    Tsk *tsk;

    TSK_FuncDel(game_SprTskDispServiceSpeed);
    tsk = TSK_Set(1, game_SprTskDispServiceSpeed);
    if (!tsk) {
        return;
    }
    tsk->ptr = game;
    tsk->work[0] = Magvec_GetSizeVector(&game->ball.v) * 50.0f * 60.0f * 60.0f / 1000.0f;
    tsk->work[0] += game->sv_spdup_cnt;
    tsk->work[0] = MIN(999.0f, MAX(0.0f, tsk->work[0]));
}

/*
================
game_SetOnGameSprPtr

Looks up the sprites of the players' boxes and their places, which depend on where the players stand
================
*/
void game_SetOnGameSprPtr(Game *game)
{
    PLYR *plyr;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    LayObj *parent;
    LayObj *obj;    // unused as well
    SprInfo *spr;    // unused as well
    static char str[16];
    int i;
    int j;
    int ii;

    on_game_spr.on_ramp = Spr_GetSprInfoByName("on_ramp");
    on_game_spr.charge = Spr_GetSprInfoByName("charge");
    on_game_spr.bar = Spr_GetSprInfoByName("bar");
    on_game_spr.on_s01 = Spr_GetSprInfoByName("on_s01");
    on_game_spr.on_s02 = Spr_GetSprInfoByName("on_s02");
    on_game_spr.on_s03 = Spr_GetSprInfoByName("on_s03");
    on_game_spr.on_s04 = Spr_GetSprInfoByName("on_s04");
    on_game_spr.sp_ment = Spr_GetSprInfoByName("sp_ment");
    on_game_spr.sp_char = Spr_GetSprInfoByName("sp_char");
    on_game_spr.sp_miss = Spr_GetSprInfoByName("sp_miss");
    on_game_spr.lv_bg = Spr_GetSprInfoByName("lv_bg");
    for (i = 0; i < game->plyr_num; i++) {
        strcpy(str, "gauge01");
        str[6] = i + '1';
        on_game_spr.gauge01[i] = Spr_GetSprInfoByName(str);
        ii = game->plyr[i].position;

        j = game_GetWhoSprIdx(game, i);
        on_game_spr.on_ct[i] = Spr_GetSprInfoByName(on_ct_str[j]);

        strcpy(str, "on_lay1");
        str[6] = ii + '1';
        parent = Layout_GetLayObj_NN("on_lay0", str, 0);
        Layout_GetLayObj_APos(Layout_GetLayObj_P(parent, 0), &plyr_spr_p[i].gauge.x, &plyr_spr_p[i].gauge.y);
        for (j = 0; j < 3; j++) {
            Layout_GetLayObj_APos(Layout_GetLayObj_P(parent, j + 1), &plyr_spr_p[i].on_ramp[j].x,
                    &plyr_spr_p[i].on_ramp[j].y);
        }
        game_GetApos(parent, "on_ct", &plyr_spr_p[i].on_ct, 0);
        game_GetApos(parent, "charge", &plyr_spr_p[i].charge, 0);
        game_GetApos(parent, "bar", &plyr_spr_p[i].bar, 0);
        game_GetApos(parent, "sp_ment", &plyr_spr_p[i].sp_ment, 0);
        game_GetApos(parent, "sp_char", &plyr_spr_p[i].sp_char, 0);

        parent = Layout_GetLayObj_NN("on_lay0", "on_lay5", ii);
        game_GetApos(parent, "on_s01", &plyr_spr_p[i].on_s01, 0);
        game_GetApos(parent, "on_s03", &plyr_spr_p[i].on_s03, 0);
        game_GetApos(parent, "on_s04", &plyr_spr_p[i].on_s04, 0);
        game_GetApos(parent, "n1_100", &plyr_spr_p[i].n1_100, 0);
        game_GetApos(parent, "n1_10", &plyr_spr_p[i].n1_10, 0);
        game_GetApos(parent, "n1_1", &plyr_spr_p[i].n1_1, 0);
        if ((!game->option.disp_charge_sw || game->plyr[i].is_cpu) && ii >= 2) {
            // no bar for the charge: the service moves up into its place
            plyr_spr_p[i].on_s01.y += -18.0f;
            plyr_spr_p[i].on_s03.y += -18.0f;
            plyr_spr_p[i].on_s04.y += -18.0f;
            plyr_spr_p[i].n1_100.y += -18.0f;
            plyr_spr_p[i].n1_10.y += -18.0f;
            plyr_spr_p[i].n1_1.y += -18.0f;
        }
        parent = Layout_GetLayObj_NN("on_lay0", "on_lay13", ii);
        game_GetApos(parent, "lv_bg", &plyr_spr_p[i].lv_bg, 0);
        game_GetApos(parent, "num_l1", &plyr_spr_p[i].num_l, 0);
    }
}

/*
================
game_DrwChargeBox

The players' boxes: the name, the concentration (one to three lamps), the charge, the service, the computer's level
================
*/
void game_DrwChargeBox(Game *game)
{
    SprInfo *spr;
    int disp_charge;
    int lv;
    int alpha;
    int alpha2;
    int t;
    int i;
    int j;
    float pow;
    float ofx;
    MagVec p;
    Tsk *tsk;
    static char str[16];

    if (game->game_mode != 1 && game->game_mode != 2 && game->game_mode != 0) {
        return;
    }
    if (game->game_mode == 0) {
        if (game->trng_level && game->trng_level != 6 && game->ball.stat != 4) {
            return;
        }
        if (*game->kwin.string) {
            return;
        }
    }
    if (game->phase != 29 && game->phase != 31) {
        return;
    }
    if (game->pause_mode) {
        return;
    }
    if (game->hide_mentality_flag) {
        return;
    }
    alpha = 255;
    if (game->game_mode == 1 || game->game_mode == 2 || game->game_mode == 4) {
        if (game->plyr[game->score.server].stat == 4) {
            alpha = 96;
        }
    }
    for (i = 0; i < game->plyr_num; i++) {
        if (game->game_mode == 0 && i) {
            continue;
        }
        game_NormSprV(on_game_spr.gauge01[i], &plyr_spr_p[i].gauge, alpha);

        lv = MAX(0, MIN(2, (int) (game->plyr[i].concentration * 2.5f)));
        spr = on_game_spr.on_ramp;
        for (j = 0; j <= lv; j++) {
            game_NormSprV(spr, &plyr_spr_p[i].on_ramp[j], alpha);
        }

        disp_charge = game->option.disp_charge_sw && !game->plyr[i].is_cpu;
        if (disp_charge) {
            game_NormSprV(on_game_spr.charge, &plyr_spr_p[i].charge, alpha);
            if (!game->plyr[i].is_turn) {
                pow = 0.0f;
            } else if (game->plyr[i].charge_cnt <= 0) {
                pow = game->plyr[i].charge_cnt_rec;
            } else {
                pow = game->plyr[i].charge_cnt;
            }
            pow = MIN(1.0f, pow / 20.0f);
            pow *= 7.0f;
            if (pow > 0.0f) {
                Spr_ScaleSpr(on_game_spr.bar, plyr_spr_p[i].bar.x, plyr_spr_p[i].bar.y, 0.0f, 0.0f, 0.0f, pow, 1.0f, 0,
                        alpha);
            }
        }

        if (game->plyr[i].is_server) {
            if (plyr_spr_p[i].on_s01.x < 256.0f) {
                ofx = 0.0f;
            } else {
                tsk = TSK_FuncSearch(game_SprTskDispServiceSpeed, 0);
                if (tsk) {
                    t = 20;
                    if (tsk->timer > t) {
                        ofx = 0.0f;
                    } else {
                        ofx = 80 - tsk->timer * 80 / t;
                    }
                } else {
                    ofx = 80.0f;
                }
            }
            spr = game->score.second_service ? on_game_spr.on_s02 : on_game_spr.on_s01;
            p = plyr_spr_p[i].on_s01;
            p.x += ofx;
            game_NormSprV(spr, &p, alpha);
            p = plyr_spr_p[i].on_s03;
            p.x += ofx;
            game_NormSprV(on_game_spr.on_s03, &p, alpha);
        }
        t = 25;
        if (game->timer < t * 2) {
            if (game->timer < t) {
                alpha2 = 255;
            } else {
                alpha2 = 255 - (game->timer - t) * 255 / t;
            }
            game_NormSprV(on_game_spr.sp_ment, &plyr_spr_p[i].sp_ment, alpha2);
            game_NormSprV(on_game_spr.sp_char, &plyr_spr_p[i].sp_char, alpha2);
        }

        game_NormSprV(on_game_spr.on_ct[i], &plyr_spr_p[i].on_ct, alpha);

        if (game->game_mode != 2 && game->game_mode != 1) {
            continue;
        }
        if (game->plyr[i].is_cpu && alpha >= 251) {
            game_NormSprV(on_game_spr.lv_bg, &plyr_spr_p[i].lv_bg, 255);
            j = game->ai_info[i].level;
            strcpy(str, "num_l1");
            str[5] = j + '1';
            spr = Spr_GetSprInfoByName(str);
            game_NormSprV(spr, &plyr_spr_p[i].num_l, 255);
        }
    }
}

/*
================
game_NormSprName

Draws the sprite called name at the place of the no-th layout object of that name
================
*/
void game_NormSprName(LayObj *obj, char *name, int no, int alpha)
{
    static float x;
    static float y;

    Layout_GetLayObj_APos(Layout_GetLayObj_PN(obj, name, no), &x, &y);
    Spr_NormSpr(Spr_GetSprInfoByName(name), x, y, 0.0f, alpha);
}

/*
================
game_NormSprNameOfst

The same, moved by ofx and ofy
================
*/
void game_NormSprNameOfst(LayObj *obj, char *name, int no, int alpha, float ofx, float ofy)
{
    static float x;
    static float y;

    Layout_GetLayObj_APos(Layout_GetLayObj_PN(obj, name, no), &x, &y);
    Spr_NormSpr(Spr_GetSprInfoByName(name), x + ofx, y + ofy, 0.0f, alpha);
}

/*
================
game_DispPointOne

Draws one side's points: the number in a tie-break, otherwise the picture with that index of point_str. With waku it stands in
a frame
================
*/
void game_DispPointOne(int point, int tie_break, int waku, float x, float y, int alpha)
{
    static char *num_str = "n3_0";
    SprInfo *spr;
    int j;

    if (point < 0) {
        return;
    }
    if (waku) {
        x += 5.0f;
        y += 5.0f;
    }
    j = point % 100;
    if (tie_break) {
        if (j >= 10) {
            num_str[3] = j / 10 + '0';
            spr = Spr_GetSprInfoByName(num_str);
            Spr_NormSpr(spr, x, y, 0.0f, alpha);
            num_str[3] = j % 10 + '0';
            spr = Spr_GetSprInfoByName(num_str);
            Spr_NormSpr(spr, x + 19.0f, y, 0.0f, alpha);
        } else {
            if (waku) {
                x -= 1.0f;
            }
            num_str[3] = j + '0';
            spr = Spr_GetSprInfoByName(num_str);
            Spr_NormSpr(spr, x + 10.0f, y, 0.0f, alpha);
        }
    } else {
        spr = Spr_GetSprInfoByName(point_str[j]);
        Spr_NormSpr(spr, x, y, 0.0f, alpha);
    }
}

/*
================
game_SprTskDispPoint

The score after a point. work[0] is 1 if work[2] and work[3] are games, and 0 if they are points
================
*/
void game_SprTskDispPoint(Tsk *tsk)
{
    Game *game;
    SprInfo *spr;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int pnt[2];
    LayObj *obj;
    static float x;
    static float y;
    int i;
    int j;    // unused as well

    if (tsk->stat == -2 || tsk->stat == -1) {
        TSK_DelSelf(tsk);
        return;
    }

    if (tsk->timer < 5) {
        return;
    }
    if (tsk->timer >= 166) {
        TSK_DelSelf(tsk);
        return;
    }

    game = tsk->ptr;
    obj = Layout_GetLayObj_NN("sc1_lay0", "sc1_lay1", 0);

    pnt[0] = (int) tsk->work[2];
    pnt[1] = (int) tsk->work[3];

    game_NormSprName(obj, "n3_h", 0, 255);
    Layout_GetLayObj_APos(Layout_GetLayObj_PN(obj, "sp_sc", 0), &x, &y);
    Spr_NormSpr(Spr_GetSprInfoByName("sp_sc03"), x, y, 0.0f, 255);

    for (i = 0; i < 2; i++) {
        Layout_GetLayObj_APos(Layout_GetLayObj_PN(obj, "on_sc02", i), &x, &y);
        if (game->game_mode == 4) {
            if (i == 0) {
                Spr_NormSpr(on_game_spr.on_ct[2], x + 3.0f, y + 24.0f, 0.0f, 255);
                Spr_NormSpr(on_game_spr.on_ct[1], x + 3.0f, y + 16.0f, 0.0f, 255);
                Spr_NormSpr(on_game_spr.on_ct[0], x + 3.0f, y + 4.0f, 0.0f, 255);
            } else {
                Spr_NormSpr(on_game_spr.on_ct[3], x + 3.0f, y + 16.0f, 0.0f, 255);
            }
        } else {
            if (game->is_singles) {
                Spr_NormSpr(on_game_spr.on_ct[i], x + 3.0f, y + 14.0f, 0.0f, 255);
            } else {
                Spr_NormSpr(on_game_spr.on_ct[i * 2], x + 3.0f, y + 4.0f, 0.0f, 255);
                Spr_NormSpr(on_game_spr.on_ct[i * 2 + 1], x + 3.0f, y + 24.0f, 0.0f, 255);
            }
        }
    }
    if (!game->score.tie_break && (int) tsk->work[0] != 1) {
        if (pnt[0] == pnt[1] && pnt[0] >= 3) {
            Layout_GetLayObj_APos(Layout_GetLayObj_PN(obj, "s_l", 0), &x, &y);
            Spr_NormSpr(Spr_GetSprInfoByName(point_str[5]), x, y, 0.0f, 255);
            Layout_GetLayObj_APos(Layout_GetLayObj_PN(obj, "s_r", 0), &x, &y);
            Spr_NormSpr(Spr_GetSprInfoByName(point_str[5]), x, y, 0.0f, 255);
        } else {
            while (pnt[0] >= 4 && pnt[1] >= 4) {
                pnt[0]--;
                pnt[1]--;
            }
            Layout_GetLayObj_APos(Layout_GetLayObj_PN(obj, "s_l", 0), &x, &y);
            Spr_NormSpr(Spr_GetSprInfoByName(point_str[pnt[0]]), x, y, 0.0f, 255);
            Layout_GetLayObj_APos(Layout_GetLayObj_PN(obj, "s_r", 0), &x, &y);
            Spr_NormSpr(Spr_GetSprInfoByName(point_str[pnt[1]]), x, y, 0.0f, 255);
        }
    } else {
        Layout_GetLayObj_APos(Layout_GetLayObj_PN(obj, "s_l", 0), &x, &y);
        game_DispPointOne(pnt[0], 1, 0, x, y, 255);
        Layout_GetLayObj_APos(Layout_GetLayObj_PN(obj, "s_r", 0), &x, &y);
        game_DispPointOne(pnt[1], 1, 0, x, y, 255);
    }
}

/*
================
game_SprTskDispJudge

Shows the sprite ptr at work[0] and work[1], for work[3] frames or, with 0, until somebody ends the task
================
*/
void game_SprTskDispJudge(Tsk *tsk)
{
    int t;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    float x;    // unused as well
    float y;    // unused as well
    SprInfo *spr;

    if (tsk->stat == -2 || tsk->stat == -1) {
        TSK_DelSelf(tsk);
        return;
    }

    if (tsk->timer < 5) {
        return;
    }
    if ((int) tsk->work[3] > 0) {
        if (tsk->timer > (int) tsk->work[3]) {
            TSK_DelSelf(tsk);
            return;
        }
    }

    spr = tsk->ptr;
    Spr_NormSpr(spr, tsk->work[0], tsk->work[1], 1.0f, 255);
}

/*
================
game_SprTskDispSituation
================
*/
void game_SprTskDispSituation(Tsk *tsk)
{
    int type;
    static MagVec p;
    LayObj *obj;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    if (tsk->stat == -2 || tsk->stat == -1) {
        TSK_DelSelf(tsk);
        return;
    }

    if (tsk->timer < 5) {
        return;
    }
    type = (int) tsk->work[2];
    if (type == 0 || type == 1) {
        if (tsk->timer >= 156) {
            TSK_DelSelf(tsk);
            return;
        }
    }

    Spr_NormSpr(tsk->ptr, tsk->work[0], tsk->work[1], 1.0f, 255);
}

/*
================
game_SetDispSituationTsk

Shows what is special: 0 break point, 1 match point, 2 change of ends, 4 tie-break, 5 replay, 6 demo. 3 has the picture of
2 and isn't used
================
*/
void game_SetDispSituationTsk(Game *game, int type)
{
    Tsk *tsk;
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    LayObj *obj;
    static MagVec p;
    static char *sprname[7] = { "on_i03", "on_i02", "on_i01", "on_i01", "on_i04", "on_rep", "on_dem" };

    if (type < 0) {
        return;
    }
    if (TSK_FuncSearch(game_SprTskDispSituation, 2)) {
        TSK_FuncDel(game_SprTskDispSituation);
    }
    switch (type) {
    case 2:
    case 3:
    case 4:
        tsk = TSK_Set(1, game_SprTskDispJudge);
        break;
    default:
        tsk = TSK_Set(1, game_SprTskDispSituation);
    }
    if (!tsk) {
        return;
    }
    tsk->ptr = Spr_GetSprInfoByName(sprname[type]);
    switch (type) {
    case 0:
    case 1:
        obj = Layout_GetLayObj_NN("sc1_lay0", "sc1_lay1", 0);
        game_GetApos(obj, "on_i01", &p, 0);
        break;
    case 2:
    case 3:
    case 4:
        Layout_GetLayObj_APos(Layout_GetLayObj_NN("on_lay0", "on_ca01", 0), &p.x, &p.y);
        break;
    case 5:
    case 6:
        Layout_GetLayObj_APos(Layout_GetLayObj_NN("rep_lay0", "on_rep", 0), &p.x, &p.y);
        break;
    }
    tsk->work[0] = p.x;
    tsk->work[1] = p.y;
    tsk->work[2] = type;
    tsk->work[3] = 0.0f;
}

/*
================
game_SprTskDispMark

The marks above and below the players before a service
================
*/
void game_SprTskDispMark(Tsk *tsk)
{
    Game *game;
    PLYR *plyr;
    MagVec v;
    float cy;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    float w;    // unused as well
    float k;    // unused as well
    float ky;    // unused as well
    float ang;    // unused as well
    int i;
    int j;
    static char *tex = "1p";    // not used
    static char *com_tex = "com_1";    // not used
    LayObj *obj_dw;
    LayObj *obj_up;
    SprInfo *spr;
    static float x;
    static float y;

    if (tsk->stat == -2 || tsk->stat == -1) {
        TSK_DelSelf(tsk);
        return;
    }

    game = tsk->ptr;
    if (game->game_mode == 5 || game->game_mode == 3) {
        return;
    }
    if (game->plyr[game->score.server].stat != 0) {
        TSK_DelSelf(tsk);
        return;
    }
    if (game->pause_mode != 0 || game->phase == 30 || game->phase == 32 || game->phase == 33) {
        return;
    }

    if (game->game_mode == 0) {
        if (game->timer >= 101) {
            return;
        }
    }

    obj_dw = Layout_GetLayObj_NN("on_lay0", "on_lay10", 0);
    obj_up = Layout_GetLayObj_NN("on_lay0", "on_lay11", 0);

    for (i = j = 0; i < game->plyr_num; i++) {
        plyr = &game->plyr[i];
        if (plyr->end == 0) {
            if (game->cur_calg->alg_no == 7 || game->cur_calg->alg_no == 11) {
                continue;
            }
        }

        v = plyr->p;
        if (fabsf(v.x) > game->cort.width * 2.0f || fabsf(v.z) > game->cort.length || fabsf(v.y) > 2.0f) {
            continue;
        }
        if (plyr->end) {
            v.y += 0.0f;
        } else {
            v.y += plyr->save.height * 1.15f;
        }
        v.z += -0.25f * END_SIGN(plyr);
        UTL_TransRWCoord(&v, &v);
        if (v.z < 0.1f) {
            continue;
        }
        UTL_Trans2D(&v, &v);
        if (fabsf(v.x) > 352.0f || fabsf(v.y) > 256.0f) {
            continue;
        }
        v.x += 320.0f;
        v.y += 256.0f;
        spr = Spr_GetSprInfoByName("pl");
        v.x -= spr->w / 2.0f;
        v.x = (int) (v.x + 0.5f);
        v.y = (int) (v.y + 0.5f);
        if (plyr->end == 0) {
            v.y -= 48.0f;
            Spr_NormSpr(spr, v.x, v.y, 0.0f, 255);
        } else {
            Spr_ScaleSpr(spr, v.x, spr->h / 2.0f + v.y, 0.0f, 0.0f, spr->h / 2.0f, 1.0f, -1.0f, 0, 255);
        }
        Layout_GetLayObj_APos(Layout_GetLayObj_PN(plyr->end ? obj_up : obj_dw, "on_ct", 0), &x, &y);
        Spr_NormSpr(on_game_spr.on_ct[i], v.x + x, v.y + y, 0.0f, 255);
        if (game->game_mode == 0) {
            break;
        }
    }
}

/*
================
game_SprTskDispWinLose

Who has won. If the computer beats a user, it says instead that the user has lost. In the team mode it always speaks of the
computer
================
*/
void game_SprTskDispWinLose(Tsk *tsk)
{
    Game *game;
    int team;
    int winlose;
    int i;
    int who1;
    int who2;
    static float x;
    static float y;
    SprInfo *spr_who1;
    SprInfo *spr_who2;
    SprInfo *spr;
    static char *str[] = { "sp_res11", "sp_res10" };
    LayObj *obj;

    if (tsk->stat == -2 || tsk->stat == -1) {
        TSK_DelSelf(tsk);
        return;
    }

    if (tsk->timer < 5) {
        return;
    }
    game = tsk->ptr;

    team = game->get_team;
    winlose = 0;

    if (game->game_mode == 4) {
        if (team == 0) {
            winlose = 1;
        }
        who1 = game_GetWhoSprIdx(game, 3);
        who2 = -1;
    } else if (game->is_singles) {
        if (game->plyr_num - game->cpu_num > 0 && game->plyr[team].is_cpu) {
            who1 = game_GetWhoSprIdx(game, team ^ 1);
            winlose = 1;
        } else {
            who1 = game_GetWhoSprIdx(game, team);
        }
        who2 = -1;
    } else {
        if (game->plyr_num - game->cpu_num > 0 && game->get_team == 1 && game->plyr[2].is_cpu && game->plyr[3].is_cpu) {
            who1 = game_GetWhoSprIdx(game, 0);
            who2 = game_GetWhoSprIdx(game, 1);
            winlose = 1;
        } else {
            i = team * 2;
            who1 = game_GetWhoSprIdx(game, i);
            who2 = game_GetWhoSprIdx(game, i + 1);
        }
    }

    obj = Layout_GetLayObj_NN("res_lay0", "res_lay1", 0);
    game_NormSprName(obj, "on_res", 0, 255);

    spr = Spr_GetSprInfoByName(str[winlose]);
    Layout_GetLayObj_APos(Layout_GetLayObj_PN(obj, "sp_res3", 0), &x, &y);
    Spr_NormSpr(spr, x, y, 0.0f, 255);

    spr_who1 = Spr_GetSprInfoByName(who_str2[who1]);
    if (who2 >= 0) {
        spr_who2 = Spr_GetSprInfoByName(who_str2[who2]);
    } else {
        spr_who2 = NULL;
    }
    if (!spr_who2) {
        Layout_GetLayObj_APos(Layout_GetLayObj_PN(obj, "sp_res2", 0), &x, &y);
        Spr_NormSpr(spr_who1, x, y, 0.0f, 255);
    } else {
        Layout_GetLayObj_APos(Layout_GetLayObj_PN(obj, "sp_res1", 0), &x, &y);
        Spr_NormSpr(spr_who1, x, y, 0.0f, 255);
        Layout_GetLayObj_APos(Layout_GetLayObj_PN(obj, "sp_res2", 0), &x, &y);
        Spr_NormSpr(spr_who2, x, y, 0.0f, 255);
    }
}

/*
================
game_SetPointIdx

Turns the points into indexes of point_str: 0, 15, 30, 40, advantage, deuce. In a tie-break they stay as they are
================
*/
void game_SetPointIdx(Game *game, int *pnt)
{
    int i;

    for (i = 0; i < 2; i++) {
        pnt[i] = game->score.point[i];
    }
    if (!game->score.tie_break && pnt[0] >= 3 && pnt[1] >= 3) {
        if (pnt[0] == pnt[1]) {
            pnt[0] = pnt[1] = 5;
        } else if (pnt[0] > pnt[1]) {
            pnt[0] = 4;
            pnt[1] = 3;
        } else {
            pnt[0] = 3;
            pnt[1] = 4;
        }
    }
}

/*
================
game_SprDispPauseMenu

The pause menu with the score of all sets, or the help
================
*/
void game_SprDispPauseMenu(Game *game)
{
    LayObj *obj;
    SprInfo *spr;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    static char str[16];
    static float x;
    static float y;
    static float ofy;
    int i;
    int j;
    int flg;
    int p_point_num;
    static int pnt[2];

    Spr_SetDefaultRenderState();

    Spr_DrawBoxFill(0.0f, 0.0f, 0.0f, 640.0f, 512.0f, 0, 0, 0, 96);
    if (game->disp_help) {
        Spr_NormSpr(Spr_GetSprInfoByName("help"), 64.0f, 32.0f, 0.0f, 255);
        return;
    }

    obj = Layout_GetLayObj_NN("on_lay0", "on_lay9", 0);
    game_NormSprName(obj, "on_pa", 0, 255);
    Layout_GetLayObj_APos(Layout_GetLayObj_PN(obj, "on_ct", 0), &x, &y);
    Spr_NormSpr(on_game_spr.on_ct[game->pause_pad_no], x, y, 0.0f, 255);
    game_NormSprName(obj, "on_ct", 0, 255);

    Layout_GetLayObj_APos(Layout_GetLayObj_PN(obj, "on_ps01", 0), &x, &y);
    strcpy(str, "on_ps01a");
    str[7] = game->pause_csr ? 'a' : 'b';
    Spr_NormSpr(Spr_GetSprInfoByName(str), x, y, 0.0f, 255);

    Layout_GetLayObj_APos(Layout_GetLayObj_PN(obj, "on_ps02", 0), &x, &y);
    strcpy(str, "on_ps02a");
    str[7] = game->pause_csr != 1 ? 'a' : 'b';
    Spr_NormSpr(Spr_GetSprInfoByName(str), x, y, 0.0f, 255);

    Layout_GetLayObj_APos(Layout_GetLayObj_PN(obj, "on_ps03", 0), &x, &y);
    strcpy(str, "on_ps03a");
    str[7] = game->pause_csr != 2 ? 'a' : 'b';
    Spr_NormSpr(Spr_GetSprInfoByName(str), x, y, 0.0f, 255);

    if (game->disp_quit_yn) {
        ofy = 0.0f;

        Spr_NormSpr(Spr_GetSprInfoByName("q_yn_bg"), 200.0f, 200.0f - ofy, 0.0f, 255);

        Spr_NormSpr(Spr_GetSprInfoByName("q_yn_csr"), game->quit_yn_csr * 112 + 240, 269.0f - ofy, 0.0f, 255);
    }

    if (game->game_mode != 1 && game->game_mode != 2 && game->game_mode != 4) {
        return;
    }
    flg = game->score.set_compo == 0;

    strcpy(str, "sc2_lay1");
    str[7] = (game->score.total_set - 1) / 2 + '1';
    obj = Layout_GetLayObj_NN("sc2_lay0", str, 0);

    for (i = 0; i < 8; i++) {
        game_NormSprName(obj, "on_sc03", i, 255);
    }
    game_NormSprName(obj, "sp_sc01", 0, 255);
    p_point_num = (game->score.total_set + 1) * 2;
    if (flg) {
        p_point_num -= 2;
    } else {
        game_NormSprName(obj, "sp_sc03", 0, 255);
    }
    for (i = 0; i < p_point_num; i++) {
        game_NormSprName(obj, "p_point", i, 255);
    }

    for (i = 0; i < 2; i++) {
        Layout_GetLayObj_APos(Layout_GetLayObj_PN(obj, "on_sc02", i), &x, &y);
        if (game->game_mode == 4) {
            if (i == 0) {
                Spr_NormSpr(on_game_spr.on_ct[2], x + 3.0f, y + 24.0f, 0.0f, 255);
                Spr_NormSpr(on_game_spr.on_ct[1], x + 3.0f, y + 14.0f, 0.0f, 255);
                Spr_NormSpr(on_game_spr.on_ct[0], x + 3.0f, y + 4.0f, 0.0f, 255);
            } else {
                Spr_NormSpr(on_game_spr.on_ct[3], x + 3.0f, y + 16.0f, 0.0f, 255);
            }
        } else {
            if (game->is_singles) {
                Spr_NormSpr(on_game_spr.on_ct[i], x + 3.0f, y + 14.0f, 0.0f, 255);
            } else {
                Spr_NormSpr(on_game_spr.on_ct[i * 2], x + 3.0f, y + 4.0f, 0.0f, 255);
                Spr_NormSpr(on_game_spr.on_ct[i * 2 + 1], x + 3.0f, y + 24.0f, 0.0f, 255);
            }
        }
    }

    strcpy(str, "n2_sc2_lay1");
    game_SetPointIdx(game, pnt);
    for (i = 0; i < 2; i++) {
        if (!flg) {
            Layout_GetLayObj_APos(Layout_GetLayObj_PN(obj, "p_point", p_point_num + (i - 2)), &x, &y);
            game_DispPointOne(pnt[i], game->score.tie_break, 1, x, y, 255);
        }
        // guess: a macro for the current set, which took &game->score; also in game_SetDispPointTsk
        for (j = 0; j <= CURRENT_SET(&game->score); j++) {
            Layout_GetLayObj_APos(Layout_GetLayObj_PN(obj, "p_point", j * 2 + i), &x, &y);
            game_DispPointOne(game->score.game_cnt[j][i], 1, 1, x, y, 255);
        }
    }
}

/*
================
game_SprDrwCharaName

Writes a name with the sprites of game->alphabet: a to z, the full stop, the hyphen. Not called in this release
================
*/
void game_SprDrwCharaName(Game *game, float x, float y, char *name, int col, int alpha)
{
    SprInfo *spr;
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    while (*name) {
        if (*name != ' ') {
            if (*name == '.') {
                spr = game->alphabet[26];
            } else if (*name == '-') {
                spr = game->alphabet[27];
            } else {
                spr = game->alphabet[tolower(*name) - 'a'];
            }
            SET_COLOR(&spr->col, col, col, col, 255);
            Spr_NormSpr(spr, x, y, 0.0f, alpha);
        }
        x += 13.0f;
        name++;
    }
}

/*
================
game_SprTskDispIntroVs

The presentation before a match. In the world tour the round comes first, for zoom_t frames. Then the length of the match, the
court and the players slide in
================
*/
void game_SprTskDispIntroVs(Tsk *tsk)
{
    Game *game;
    PLYR *plyr;
    int t0;
    int t;
    int t2;
    int cn;
    int alpha;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int i;
    int j;
    int k;
    static char str[16];
    SprInfo *spr;
    SprInfo tmp_spr;
    LayObj *obj;
    static float x;
    static float y;
    static float cx;
    static float cy;
    static int zoom_t = PAL_FRAMES(90);
    static int slide_t = 14;
    static int slide_t2 = 14;
    float ofx;
    float ofx2;
    float scl;
    char *p;
    GameTournament *trnmnt;

    if (tsk->stat == -2 || tsk->stat == -1) {
        TSK_DelSelf(tsk);
        return;
    }

    t0 = tsk->timer - 60;
    if (t0 < 0) {
        return;
    }
    if (t0 >= 301) {
        TSK_DelSelf(tsk);
        return;
    }

    game = tsk->ptr;
    Spr_DrawBoxFill(0.0f, 0.0f, 0.0f, 640.0f, 512.0f, 0, 0, 0, 96);
    t = t0 - zoom_t;
    if (t > 0) {
        if (game->is_singles) {
            Layout_GetLayObj_APos(Layout_GetLayObj_NN("vc_lay0", "co_vs_s", 0), &x, &y);
        } else {
            Layout_GetLayObj_APos(Layout_GetLayObj_NN("vc_lay0", "co_vs_d", 0), &x, &y);
        }
        Spr_NormSpr(Spr_GetSprInfoByName("cm_co_vs"), x, y, 0.0f, 255);

        t2 = t;
        if (t < slide_t) {
            ofx = (slide_t - t) * -320 / slide_t;
        } else {
            ofx = 0.0f;
        }
        if (t2 < 0) {
            ofx2 = -640.0f;
        } else if (t2 < slide_t2) {
            ofx2 = (slide_t2 - t2) * -640 / slide_t2;
        } else {
            ofx2 = 0.0f;
        }
        obj = Layout_GetLayObj_NN("vc_lay0", "vc_lay1", 0);
        game_NormSprNameOfst(obj, "cm_p_c01", 0, 255, ofx2, 0.0f);
        game_NormSprNameOfst(obj, "cm_p_c02", 0, 255, ofx2, 0.0f);
        game_NormSprNameOfst(obj, "cm_s_c07", 0, 255, ofx2, 0.0f);
        game_NormSprNameOfst(obj, "cm_s_c13", 0, 255, ofx2, 0.0f);

        Layout_GetLayObj_APos(Layout_GetLayObj_PN(obj, "sp_co_1", 0), &x, &y);
        strcpy(str, "cm_s_c01");
        str[7] = game->score.set_compo + '1';
        Spr_NormSpr(Spr_GetSprInfoByName(str), x + ofx2, y, 0.0f, 255);

        Layout_GetLayObj_APos(Layout_GetLayObj_PN(obj, "sp_co_2", 0), &x, &y);
        strcpy(str, "cm_s_c04");
        str[7] = (game->score.total_set - 1) / 2 + '4';
        Spr_NormSpr(Spr_GetSprInfoByName(str), x + ofx2, y, 0.0f, 255);

        Layout_GetLayObj_APos(Layout_GetLayObj_PN(obj, "sp_co_3", 0), &x, &y);
        sprintf(str, "cm_s_c%02d", game->cort.surface + 8);
        Spr_NormSpr(Spr_GetSprInfoByName(str), x + ofx2, y, 0.0f, 255);

        tmp_spr.raster = game->menu_com_tex[1]->raster;
        SET_COLOR(&tmp_spr.col, 255, 255, 255, 255);
        tmp_spr.u = tmp_spr.v = 0.0f;
        tmp_spr.w = tmp_spr.h = 512.0f;

        for (i = 0; i < game->plyr_num; i++) {
            plyr = &game->plyr[i];
            obj = Layout_GetLayObj_NN("vc_lay0", "vc_lay2", i + (!game->is_singles ? 2 : 0));
            game_NormSprNameOfst(obj, "cm_p_ci", 0, 255, ofx, 0.0f);

            Layout_GetLayObj_APos(Layout_GetLayObj_PN(obj, "ch", 0), &x, &y);
            cn = game->plyr[i].save.face;

            sprintf(str, "cm_ch%02d", cn + 1);
            spr = Spr_GetSprInfoByName(str);
            Spr_NormSpr(spr, x + ofx, y, 0.0f, 255);

            j = plyr->save.nationality;
            Layout_GetLayObj_APos(Layout_GetLayObj_PN(obj, "flag", 0), &x, &y);
            tmp_spr.w = 58.0f;
            tmp_spr.h = 38.0f;
            tmp_spr.u = j % 4 * 58;
            tmp_spr.v = j / 4 * 38;
            Spr_NormSpr(&tmp_spr, x + ofx, y, 0.0f, 255);

            j = (j >= 12) + j % 12 * 2;
            Layout_GetLayObj_APos(Layout_GetLayObj_PN(obj, "nation", 0), &x, &y);
            tmp_spr.w = 60.0f;
            tmp_spr.h = 16.0f;
            tmp_spr.u = j % 2 * 60 + 232;
            tmp_spr.v = j / 2 * 16;
            Spr_NormSpr(&tmp_spr, x + ofx, y, 0.0f, 255);

            Layout_GetLayObj_APos(Layout_GetLayObj_PN(obj, "pr", 0), &x, &y);
            tmp_spr.w = 108.0f;
            tmp_spr.h = 16.0f;
            tmp_spr.u = 232.0f;
            tmp_spr.v = plyr->save.type * 16 + 192;
            Spr_NormSpr(&tmp_spr, x + ofx, y, 0.0f, 255);

            j = plyr->save.lefty != 0;
            Layout_GetLayObj_APos(Layout_GetLayObj_PN(obj, "co_lr", 0), &x, &y);
            tmp_spr.w = 120.0f;
            tmp_spr.h = 16.0f;
            tmp_spr.u = 352.0f;
            tmp_spr.v = j * 16;
            Spr_NormSpr(&tmp_spr, x + ofx, y, 0.0f, 255);

            j = game_GetWhoSprIdx(game, i);
            Layout_GetLayObj_APos(Layout_GetLayObj_PN(obj, "co_ct", 0), &x, &y);
            switch (j) {
            case 0:
            case 1:
            case 2:
            case 3:
                tmp_spr.w = 64.0f;
                tmp_spr.h = 32.0f;
                tmp_spr.u = j % 2 * 64 + 352;
                tmp_spr.v = j / 2 * 32 + 96;
                break;
            case 4:
            case 5:
            case 6:
            case 7:
                tmp_spr.w = 80.0f;
                tmp_spr.h = 32.0f;
                tmp_spr.u = (j - 4) % 2 * 80 + 352;
                tmp_spr.v = (j - 4) / 2 * 32 + 160;
                break;
            case 8:
                tmp_spr.w = 80.0f;
                tmp_spr.h = 32.0f;
                tmp_spr.u = 352.0f;
                tmp_spr.v = j * 32 - 32;
                break;
            }
            Spr_NormSpr(&tmp_spr, x + ofx, y, 0.0f, 255);

            Layout_GetLayObj_APos(Layout_GetLayObj_PN(obj, "al_1", 0), &x, &y);
            p = plyr->save.name;
            for (k = 0; *p; k++, p++) {
                j = tolower(*p);
                if (j == '.') {
                    j = 26;
                } else if (j == '-') {
                    j = 27;
                } else {
                    j -= 'a';
                }
                tmp_spr.w = 14.0f;
                tmp_spr.h = 16.0f;
                tmp_spr.u = j % 8 * 14 + 392;
                tmp_spr.v = j / 8 * 16 + 32;
                Spr_NormSpr(&tmp_spr, x + ofx, y, 0.0f, 255);
                x += 14.0f;
            }
            if (i + 1 == game->plyr_num / 2) {
                ofx *= -1.0f;
            }
        }
    } else if (game->game_mode == 1) {
        Layout_GetLayObj_APos(Layout_GetLayObj_NN("vc_lay0", "sp_r01", 0), &x, &y);
        strcpy(str, "cm_s_r01");
        trnmnt = game_GetPlyrEntryTournament(game);
        j = trnmnt->total_round - trnmnt->round;
        if (j < 2) {
            j = 5 - j;
        } else {
            j = trnmnt->round;
        }
        str[7] = j + '1';
        spr = Spr_GetSprInfoByName(str);
        cx = spr->w / 2.0f;
        cy = spr->h / 2.0f;
        scl = MIN(1.0f, (float) t0 / (zoom_t / 2));
        scl = 1.0f;    // no zoom after all
        Spr_ScaleSpr(spr, x + cx, y + cy, 0.0f, cx, cy, scl, scl, 0, 255);
    }
}

/*
================
game_SprDispPoint

The small score during play, faint while the ball is in play
================
*/
void game_SprDispPoint(Game *game)
{
    LayObj *obj;
    SprInfo *spr;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int j;
    int k;
    int alpha;
    static float x;
    static float y;
    static int pnt[2];
    static char *str[4] = { "n2_l", "n2_r", "n3_l10", "n3_r10" };

    if (game->game_mode == 0) {
        return;
    }
    if (game->game_mode == 5) {
        return;
    }
    if (game->game_mode == 3) {
        return;
    }

    alpha = 255;
    if (game->game_mode == 1 || game->game_mode == 2 || game->game_mode == 4) {
        if (game->plyr[game->score.server].stat == 4) {
            alpha = 96;
        }
    }
    if (game->score.tie_break) {
        obj = Layout_GetLayObj_NN("on_lay0", "on_lay7", 0);
    } else {
        obj = Layout_GetLayObj_NN("on_lay0", "on_lay6", 0);
    }
    game_NormSprName(obj, "p_point", 0, alpha);
    game_NormSprName(obj, "p_point", 1, alpha);
    game_NormSprName(obj, "i_point", 0, alpha);
    game_SetPointIdx(game, pnt);
    k = game->score.tie_break != 0;
    for (j = 0; j < 2; j++) {
        Layout_GetLayObj_APos(Layout_GetLayObj_PN(obj, str[k * 2 + j], 0), &x, &y);
        game_DispPointOne(pnt[j], k, 0, x, y, alpha);
    }
}

/*
================
game_SprCalcWhiteInColor

The colour of one corner of the screen: from black to white in 64 frames, then transparent in 64 more. Each corner starts 10
frames after the one before
================
*/
void game_SprCalcWhiteInColor(RwIm2DVertex *v2d, int index, int cnt)
{
    int r;
    int g;
    int b;
    int alpha;

    cnt -= index * 10;
    if (cnt < 0) {
        r = g = b = 0;
        alpha = 255;
    } else if (cnt < 64) {
        r = g = b = cnt * 4;
        alpha = 255;
    } else {
        cnt -= 64;
        if (cnt >= 64) {
            r = g = b = alpha = 0;
        } else {
            r = g = b = 255;
            alpha = (64 - cnt) * 4;
        }
    }
    RwIm2DVertexSetIntRGBA(&v2d[index], r, g, b, alpha);
}

/*
================
game_SprWhiteIn

Fades the picture in over white
================
*/
void game_SprWhiteIn(Game *game, int cnt)
{
    int k;
    int alpha;
    RwIm2DVertex v2d[4];
    static char *str = "c_1_l";    // not used
    static MagCol col;
    SprInfo *spr;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
    for (k = 0; k < 4; k++) {
        game_SprCalcWhiteInColor(v2d, k, cnt);
    }
    Spr_SetBoxVert(v2d, 0.0f, 0.0f, 1.0f, 640.0f, 512.0f, 4);
    RwIm2DRenderPrimitive(rwPRIMTYPETRIFAN, v2d, 4);
    if (cnt > 0 && game->game_mode == 1) {
        // neither the color nor alpha is used: what they were for is gone
        k = MAX(0, 255 - cnt * 4);
        SET_COLOR(&col, k, k, k, 255);
        alpha = cnt < 60 ? 255 : MAX(0, 255 - (cnt - 60) * 4);
    }
}

/*
================
game_SetDispJudgeTsk

Shows the umpire's call for 60 frames: 0 let, 1 fault, 2 double fault, 3 out
================
*/
void game_SetDispJudgeTsk(Game *game, int type)
{
    Tsk *tsk;
    SprInfo *spr;
    static MagVec p;
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    static char *texname[4] = { "on_ca03", "on_ca02", "on_ca01", "on_ca04" };

    spr = Spr_GetSprInfoByName(texname[type]);
    if (spr) {
        TSK_FuncDel(game_SprTskDispJudge);
        tsk = TSK_Set(1, game_SprTskDispJudge);
        if (tsk) {
            tsk->ptr = spr;
            Layout_GetLayObj_APos(Layout_GetLayObj_NN("on_lay0", "on_ca01", 0), &p.x, &p.y);
            tsk->work[0] = p.x;
            tsk->work[1] = p.y;
            tsk->work[2] = type;
            tsk->work[3] = 60.0f;
        }
    }
}

/*
================
game_SetDispPointTsk

Shows the score after a point: 0 the points, 1 the games of the set, which may just have ended
================
*/
void game_SetDispPointTsk(Game *game, int type)
{
    Tsk *tsk;
    int cur_set;

    if (type < 0) {
        return;
    }
    switch (type) {
    case 0:
        TSK_FuncDel(game_SprTskDispPoint);
        tsk = TSK_Set(1, game_SprTskDispPoint);
        if (!tsk) {
            return;
        }
        tsk->work[0] = type;
        tsk->work[2] = game->score.point[0];
        tsk->work[3] = game->score.point[1];
        break;
    case 1:
        TSK_FuncDel(game_SprTskDispPoint);
        tsk = TSK_Set(1, game_SprTskDispPoint);
        if (!tsk) {
            return;
        }
        tsk->work[0] = type;
        cur_set = CURRENT_SET(&game->score);
        if (cur_set > 0 && game->score.game_cnt[cur_set][0] + game->score.game_cnt[cur_set][1] == 0) {
            cur_set--;
        }
        tsk->work[2] = game->score.game_cnt[cur_set][0];
        tsk->work[3] = game->score.game_cnt[cur_set][1];
        break;
    case 2:
        return;
    }

    tsk->ptr = game;
}

/*
================
game_SetDispWinLoseTsk
================
*/
void game_SetDispWinLoseTsk(Game *game)
{
    Tsk *tsk;

    if (game->score_result == 3) {
        TSK_FuncDel(game_SprTskDispWinLose);
        tsk = TSK_Set(1, game_SprTskDispWinLose);
        if (tsk) {
            tsk->ptr = game;
        }
    }
}

/*
================
game_SetDispMarkTsk
================
*/
void game_SetDispMarkTsk(Game *game)
{
    Tsk *tsk;

    TSK_FuncDel(game_SprTskDispMark);
    tsk = TSK_Set(1, game_SprTskDispMark);
    if (tsk) {
        tsk->ptr = game;
    }
}

/*
================
game_SprTskHitEffect

The flash when a racket hits the ball: 8 pictures, one a frame, on a square that faces the camera. ptr is its place, work[0]
its size
================
*/
void game_SprTskHitEffect(Tsk *tsk)
{
    static RwIm3DVertex v3d[4];
    static MagVec ov = { 0.0f, 0.0f, 0.0f };
    static MagVec vert[4] = {
        { 0.15f, 0.15f, 0.0f },
        { 0.15f, -0.15f, 0.0f },
        { -0.15f, 0.15f, 0.0f },
        { -0.15f, -0.15f, 0.0f }
    };
    static char name[16];
    MagMtx *mtx;
    MagVec v;
    MagVec v2;
    SprInfo *spr;
    int i;
    int ptn;

    if (tsk->stat == -2 || tsk->stat == -1) {
        TSK_DelSelf(tsk);
        return;
    }

    ptn = tsk->timer;
    if (ptn >= 8) {
        TSK_DelSelf(tsk);
        return;
    }

    if (tsk->stat == 0) {
        tsk->stat++;
    }
    mtx = tsk->ptr;
    Magmtx_Transform(mtx, &v, &ov);
    for (i = 0; i < 4; i++) {
        RwV3dScale(&v2, &vert[i], tsk->work[0] * -1.0f);
        CAM_DirectToCam(CAM_GetCurrent(), &v2, &v2);
        RwV3dAdd(&v2, &v2, &v);
        RwIm3DVertexSetPos(&v3d[i], v2.x, v2.y, v2.z);
        RwIm3DVertexSetU(&v3d[i], i < 2 ? 0.0f : 1.0f);
        RwIm3DVertexSetV(&v3d[i], i & 1 ? 1.0f : 0.0f);
        RwIm3DVertexSetRGBA(&v3d[i], 255, 255, 255, 255);
    }
    strcpy(name, "hit1");
    name[3] = ptn + '1';
    spr = Spr_GetSprInfoByName(name);
    if (!spr) {
        TSK_DelSelf(tsk);
        return;
    }

    RwRenderStateSet(rwRENDERSTATESHADEMODE, (void *) rwSHADEMODEGOURAUD);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *) rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDINVSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *) FALSE);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *) FALSE);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, spr->raster);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *) FALSE);
    if (RwIm3DTransform(v3d, 4, NULL, rwIM3D_VERTEXUV)) {
        RwIm3DRenderPrimitive(rwPRIMTYPETRISTRIP);
    }
    RwIm3DEnd();
}

/*
================
game_SetHitEffectTsk
================
*/
void game_SetHitEffectTsk(Game *game, int plyr_no)
{
    // In the release of 2001 mtx_idx and frame belong to a second way that never runs: at the frame 8 of the player's
    // skin, with mtx[0] and mtx[1] in turn
    static int mtx_idx = 0;    // not used
    static MagMtx mtx[4];
    RwFrame *frame;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    Tsk *tsk;
    MagVec tmp;
    MagVec tmp2;
    PANM *panm;

    panm = &game->panm[plyr_no];

    tsk = TSK_Set(2, game_SprTskHitEffect);
    if (tsk) {
        MagMtx tmp_mtx;    // unused as well

        tmp2 = game->ball.p;
        Rwutl_WorldTransform(&tmp, &tmp2);
        tsk->ptr = &mtx[plyr_no];
        Magmtx_InitMatrix(&mtx[plyr_no]);
        Magmtx_Translate(&mtx[plyr_no], &tmp);
        tsk->ptr = &mtx[plyr_no];
    }

    if (tsk) {
        if (game->ball.powerful) {
            tsk->work[0] = 3.0f;
        } else {
            tsk->work[0] = game->plyr[plyr_no].charge_cnt_rec / 30.0f + 1.0f;
        }
    }
}

/*
================
game_SprTskDispMiss

Shows at the ball that a shot was hit badly. work[1] is miss_type and chooses the colour, work[2] to work[4] are the place
================
*/
void game_SprTskDispMiss(Tsk *tsk)
{
    static MagCol col_tbl[8] = {
        { 0, 0, 0, 0 },
        { 255, 255, 0, 255 },
        { 255, 0, 0, 255 },
        { 0, 0, 255, 255 },
        { 0, 255, 255, 255 },
        { 0, 255, 0, 255 },
        { 255, 255, 255, 255 },
        { 255, 255, 255, 255 }
    };
    Game *game;
    SprInfo *spr;
    MagVec p;

    if (tsk->stat == -2 || tsk->stat == -1) {
        TSK_DelSelf(tsk);
        return;
    }

    if (tsk->timer > 25.0) {
        TSK_DelSelf(tsk);
        return;
    }

    game = tsk->ptr;
    spr = on_game_spr.sp_miss;
    spr->col = col_tbl[(int) tsk->work[1]];
    SET_VECTOR(&p, tsk->work[2], tsk->work[3], tsk->work[4]);
    CAM_TransRWCoord(game->cur_cam, &p, &p);
    CAM_Trans2D(game->cur_cam, &p, &p);
    Spr_NormSpr(spr, p.x + 320.0f, p.y + 256.0f, 0.0f, 255);
    SET_COLOR(&spr->col, 255, 255, 255, 255);
}

/*
================
game_SetDispMissTsk
================
*/
void game_SetDispMissTsk(Game *game, int plyr_no)
{
    PLYR *plyr;
    Tsk *tsk;
    int i;

    if (game->game_mode != 1 && game->game_mode != 2) {
        return;
    }
    plyr = &game->plyr[plyr_no];
    if (plyr->is_cpu) {
        return;
    }
    if (plyr->miss_type == 0) {
        return;
    }
    if (!game->option.advice_sw) {
        return;
    }

    for (i = 0;; i++) {
        tsk = TSK_FuncSearch(game_SprTskDispMiss, i);
        if (!tsk) {
            break;
        }
        if ((int) tsk->work[0] == plyr_no) {
            TSK_Del(tsk);
        }
    }
    tsk = TSK_Set(2, game_SprTskDispMiss);
    if (!tsk) {
        return;
    }
    tsk->ptr = game;
    tsk->work[0] = plyr_no;
    tsk->work[1] = plyr->miss_type;
    tsk->work[2] = game->ball.p.x + (game->ball.p.x - plyr->p.x < 0.0f ? -1.0f : 0.1f);
    tsk->work[3] = game->ball.p.y;
    tsk->work[4] = game->ball.p.z;
}

/*
================
game_SprImpact

The displays for the moment when a player hits the ball
================
*/
void game_SprImpact(Game *game, int plyr_no)
{
    if (game->plyr[plyr_no].shot_type == 3) {
        game_SetDispServiceTsk(game);
    }
    game_SetHitEffectTsk(game, plyr_no);
    game_SetDispMissTsk(game, plyr_no);
}

/*
================
game_SetOrDeleteTitleSpr

Not called in this release
================
*/
void game_SetOrDeleteTitleSpr(Game *game, int sw)
{
    static char *tex_name[] = { "ttl_bg", "ttl_bg2" };
    int i;

    if (sw) {
        Cdrom_SetMrgFileAdr(game->menu_mrg_file[4]);
        for (i = 0; i < 2; i++) {
            game_PreLoadAndSetSpriteTim2Tex(tex_name[i], 1);
        }
        Cdrom_ReleaseMrgFile2();
    } else {
        for (i = 0; i < 2; i++) {
            Spr_Delete(Spr_GetSprInfoByName(tex_name[i]));
            UTL_ReleasePreLoadTexOne(tex_name[i]);
        }
    }
}

/*
================
game_SetOrDeleteCourtSlctSpr

Not called in this release
================
*/
void game_SetOrDeleteCourtSlctSpr(Game *game, int sw)
{
    static char *co_name[4] = { "co_hrd2", "co_cly2", "co_lwn2", "co_indr2" };
    int i;

    if (sw) {
        Cdrom_SetMrgFileAdr(game->menu_mrg_file[3]);
        for (i = 0; i < 4; i++) {
            game_PreLoadAndSetSpriteTim2Tex(co_name[i], 1);
        }
        Cdrom_ReleaseMrgFile2();
    } else {
        for (i = 0; i < 4; i++) {
            Spr_Delete(Spr_GetSprInfoByName(co_name[i]));
            UTL_ReleasePreLoadTexOne(co_name[i]);
        }
    }
}

/*
================
gamen_SprNowLoading

Draws the loading screen at once, outside the normal frame
================
*/
void gamen_SprNowLoading(Game *game)
{
    RwTexture *tex;
    SprInfo *spr;

    CAM_SetCurrent(game->cam);
    CAM_Clear();
    CAM_Begin();
    tex = UTL_LoadTim2Tex(game_GetDirFileName2(""), "nowload", 0, 0.0f, 0);
    spr = Spr_SetSprite(tex->raster, "nowload");
    Spr_NormSpr(spr, 400.0f, 412.0f, 1.0f, 255);
    CAM_End();
    CAM_ShowRaster();
    RwTextureDestroy(tex);
    Spr_Delete(spr);
}

/*
================
game_InitEndingSpr
================
*/
void game_InitEndingSpr(Game *game)
{
    RwTexture *tex;
    int i;

    for (i = 0;; i++) {
        if (!ending_tex_tbl[i]) {
            break;
        }
        tex = UTL_PreLoadTim2Tex("", ending_tex_tbl[i], 0, 0.0f, 1);
        Spr_SetSprite(tex->raster, ending_tex_tbl[i]);
    }
}

/*
================
game_TermEndingSpr
================
*/
void game_TermEndingSpr(Game *game)
{
    int i;

    for (i = 0;; i++) {
        if (!ending_tex_tbl[i]) {
            break;
        }
        UTL_ReleasePreLoadTexOne(ending_tex_tbl[i]);
        Spr_Delete(Spr_GetSprInfoByName(ending_tex_tbl[i]));
    }
}

/*
================
game_SprDispEnding

The ending: a picture that fades in and out in 120 frames each, and its text, which comes after it and goes before it
================
*/
void game_SprDispEnding(Game *game)
{
    int a1;
    int a2;
    int t;
    static int x = 200;    // not used
    static int y = 200;    // not used
    SprInfo *spr;
    float w;
    float h;

    t = game->enter_timer - 1;
    if (t < 0) {
        return;
    }
    if (t < 100) {
        a1 = t * 255 / 100;
    } else if (t < 750 && game->round_no < 10) {
        t = 750 - t;
        a1 = MIN(255, t * 255 / 100);
    }
    t = game->enter_timer - 1;
    a2 = 0;
    if (t < 100) {
        // nothing under this test in the release
    } else if (t < 200) {
        a2 = (t - 100) * 255 / 100;
    } else if (t < 650 && game->round_no < 10) {
        t = 650 - t;
        a2 = MIN(255, t * 255 / 100);
    }
    a2 = MAX(0, a2);
    Spr_SetDefaultRenderState();

    Spr_ScaleSpr(game->end_bg_spr[0], 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 512.0f / 448.0f, 0, a1);
    Spr_ScaleSpr(game->end_bg_spr[1], 512.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 512.0f / 448.0f, 0, a1);

    spr = Spr_GetSprInfoByName(ending_tex_tbl[game->round_no]);
    w = spr->raster->originalWidth;
    h = spr->raster->originalHeight;

    Spr_NormSpr(spr, (640.0f - w) / 2.0f, (512.0f - h) / 2.0f, 1.0f, a2);
}

/*
================
game_SprAdviceTsk

The advice, in the middle of the match. It stays for 31 to 91 frames; after the first 31 a button ends it
================
*/
void game_SprAdviceTsk(Tsk *tsk)
{
    SprInfo *spr;
    float x;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    float y;    // unused as well
    float a;    // unused as well
    int pushed;
    int i;
    int j;

    if (tsk->stat == -1 || tsk->stat == -2) {
        TSK_DelSelf(tsk);
        return;
    }

    spr = Spr_GetSprInfoByName("ad_waku");
    Spr_NormSpr(spr, tsk->work[2], tsk->work[3], 0.0f, 255);

    Spr_NormSpr(tsk->ptr, tsk->work[4], tsk->work[5], 0.0f, 255);
    j = (int) tsk->work[1];
    pushed = 0;
    for (i = 0; i < j; i++) {
        if (IPT_pad[i].btn_e & 0x840) {
            pushed = 1;
            break;
        }
    }

    if (tsk->timer >= 91 || (tsk->timer >= 31 && pushed)) {
        tsk->stat = -2;
    }
}

/*
================
game_SprSetAdviceTsk
================
*/
void game_SprSetAdviceTsk(Game *game, int no)
{
    static char str[9] = "ad_ms_00";
    SprInfo *spr;
    Tsk *tsk;
    LayObj *obj;

    if (!game->option.advice_sw) {
        return;
    }

    str[7] = no + '0';    // BUG: 10 gives ':' (guess: without a sprite of that name)
    spr = Spr_GetSprInfoByName(str);
    if (spr) {
        TSK_FuncDel(game_SprAdviceTsk);
        tsk = TSK_Set(3, game_SprAdviceTsk);
        if (tsk) {
            tsk->work[0] = no;
            tsk->work[1] = MAX(1, game->plyr_num - game->cpu_num);
            obj = Layout_GetLayObj_NN("ad_lay0", "ad_lay1", 0);
            Layout_GetLayObj_APos(Layout_GetLayObj_PN(obj, "ad_waku", 0), &tsk->work[2], &tsk->work[3]);
            Layout_GetLayObj_APos(Layout_GetLayObj_PN(obj, "ad_ms_00", 0), &tsk->work[4], &tsk->work[5]);
            tsk->ptr = spr;
            // BUG: when game_MovePlayer asks for number 2, advice.no can be -1, and this counts up enable_sw
            game->advice.disp_cnt[game->advice.no]++;
        }
    }
}

/*
================
game_SprIsAdviceDisp

Not called in this release
================
*/
int game_SprIsAdviceDisp(void)
{
    if (TSK_FuncSearch(game_SprAdviceTsk, 0)) {
        return 1;
    } else {
        return 0;
    }
}

/*
================
game_CalcBlink

Returns an alpha that goes up and down between 127 and 255, 64 frames for both ways
================
*/
int game_CalcBlink(Game *game)
{
    int alpha;

    alpha = game->timer * 4 % 256;
    if (alpha >= 129) {
        alpha = 256 - alpha;
    }
    alpha += 127;

    return alpha;
}

/*
================
game_LoadGrowthBg

Not called in this release
================
*/
void game_LoadGrowthBg(Game *game)
{
    int face;
    int i;
    int j;
    char name[64];

    face = game->plyr[0].save.face;
    i = game->round_no;
    sprintf(name, "cdrom0:/new/chr%02d%c.mrg", face, "ab"[game->round_no / 3]);
    Cdrom_ReadMrgFile(name, 0x100000);
    for (j = 0; j < 2; j++) {
        sprintf(name, "chr%02d_%d%d", face, i, j + 1);
        game->growth_bg_tex[j] = UTL_LoadTim2Tex("", name, 0, 0.0f, 1);
        sprintf(name, "grw_bg%d", j + 1);
        game->growth_spr[j] = Spr_SetSprite(game->growth_bg_tex[j]->raster, name);
    }
    Cdrom_ReleaseMrgFile();
}

/*
================
game_DestroyGrowthBg

Not called in this release
================
*/
void game_DestroyGrowthBg(Game *game)
{
    int j;

    for (j = 0; j < 2; j++) {
        Spr_Delete(game->growth_spr[j]);
        game->growth_spr[j] = NULL;
        RwRasterDestroy(game->growth_bg_tex[j]->raster);
        RwTextureDestroy(game->growth_bg_tex[j]);
        game->growth_bg_tex[j] = NULL;
    }
}

/*
================
game_InitCommonSpr
================
*/
void game_InitCommonSpr(Game *game)
{
    int i;

    Cdrom_ReadMrgFile(game_GetDirFileName2("common.mrg"), 0x100000);
    game->menu_com_tex[0] = UTL_PreLoadTim2Tex("cdrom0:/", "common", 0, 0.0f, 1);
    game->menu_com_tex[1] = UTL_PreLoadTim2Tex("cdrom0:/", "co_merge", 0, 0.0f, 1);
    game->menu_com_tex[2] = UTL_PreLoadTim2Tex("cdrom0:/", "co_mrg2", 0, 0.0f, 1);
    game->menu_com_tex[3] = UTL_PreLoadTim2Tex("cdrom0:/", "common2", 0, 0.0f, 1);
    Spr_SetMergeSprite(game->menu_com_tex[0]->raster, Cdrom_GetMrgFileAdr("common.map"), NULL);
    Spr_SetMergeSprite(game->menu_com_tex[2]->raster, Cdrom_GetMrgFileAdr("co_mrg2.map"), NULL);
    Spr_SetMergeSprite(game->menu_com_tex[3]->raster, Cdrom_GetMrgFileAdr("common2.map"), NULL);
    i = Layout_InitData(Cdrom_GetMrgFileAdr("vc_lay0.lbn"), "vc_lay0");
    Layout_SetUndisp(i);
    Cdrom_ReleaseMrgFile();
}

/*
================
game_TermCommonSpr
================
*/
void game_TermCommonSpr(Game *game)
{
    int i;

    for (i = 0; i < 4; i++) {
        Spr_DeleteMergeSprite(game->menu_com_tex[i]->raster, NULL);
        game->menu_com_tex[i] = NULL;
    }
    UTL_ReleasePreLoadTexOne("common");
    UTL_ReleasePreLoadTexOne("co_merge");
    UTL_ReleasePreLoadTexOne("co_mrg2");
    UTL_ReleasePreLoadTexOne("common2");
}

/*
================
game_LoadOnGameSpr
================
*/
void game_LoadOnGameSpr(Game *game)
{
    static char *tbl[6] = { "on_lay0", "rep_lay0", "res_lay0", "sc1_lay0", "sc2_lay0", NULL };
    static char str[64];
    RwTexture *tex;
    SprInfo *spr;
    int i;
    int j;

    Layout_Init();

    game_InitCommonSpr(game);

    Cdrom_ReadMrgFile(game_GetDirFileName2("ongame.mrg"), 0xC8000);
    game->on_game_tex = UTL_PreLoadTim2Tex("cdrom0:/", "ongame", 0, 0.0f, 1);
    Spr_SetMergeSprite(game->on_game_tex->raster, Cdrom_GetMrgFileAdr("ongame.map"), NULL);
    game->on_game_tex2 = UTL_PreLoadTim2Tex("cdrom0:/", "ongame2", 0, 0.0f, 1);
    Spr_SetMergeSprite(game->on_game_tex2->raster, Cdrom_GetMrgFileAdr("ongame2.map"), NULL);
    game->on_game_tex3 = UTL_PreLoadTim2Tex("cdrom0:/", "ongame3", 0, 0.0f, 1);
    Spr_SetMergeSprite(game->on_game_tex3->raster, Cdrom_GetMrgFileAdr("ongame3.map"), NULL);

    tex = UTL_PreLoadTim2Tex("cdrom0:/", "help", 0, 0.0f, 1);
    if (tex) {
        Spr_SetSprite(tex->raster, "help");
    }

    for (i = 0;; i++) {
        if (!tbl[i]) {
            break;
        }
        strcpy(str, tbl[i]);
        strcat(str, ".lbn");
        j = Layout_InitData(Cdrom_GetMrgFileAdr(str), tbl[i]);
        Layout_SetUndisp(j);
    }
    Cdrom_ReleaseMrgFile();

    Cdrom_ReadMrgFile(game_GetDirFileName2("advice.mrg"), 0x84800);
    game->advice_tex = UTL_PreLoadTim2Tex("cdrom0:/", "advice", 0, 0.0f, 1);
    Spr_SetMergeSprite(game->advice_tex->raster, Cdrom_GetMrgFileAdr("advice.map"), NULL);
    j = Layout_InitData(Cdrom_GetMrgFileAdr("ad_lay0.lbn"), "ad_lay0");
    Layout_SetUndisp(j);
    Cdrom_ReleaseMrgFile();
    spr = Spr_GetSprInfoByName("pl");
    spr->h -= 1.0f;
}

/*
================
game_EraseOnGameSpr
================
*/
void game_EraseOnGameSpr(Game *game)
{
    Spr_Delete(Spr_GetSprInfoByName("help"));
    UTL_ReleasePreLoadTexOne("help");

    Spr_DeleteMergeSprite(game->on_game_tex->raster, NULL);
    UTL_ReleasePreLoadTexOne("ongame");
    game->on_game_tex = NULL;
    Spr_DeleteMergeSprite(game->on_game_tex2->raster, NULL);
    UTL_ReleasePreLoadTexOne("ongame2");
    game->on_game_tex2 = NULL;
    Spr_DeleteMergeSprite(game->on_game_tex3->raster, NULL);
    UTL_ReleasePreLoadTexOne("ongame3");
    game->on_game_tex3 = NULL;

    Spr_DeleteMergeSprite(game->advice_tex->raster, NULL);
    UTL_ReleasePreLoadTexOne("advice");
    game->advice_tex = NULL;

    game_TermCommonSpr(game);
}

/*
================
game_LoadOnGameLayout

Loads only the layouts of a match. Not called in this release
================
*/
void game_LoadOnGameLayout(Game *game)
{
    static char *tbl[6] = { "on_lay0", "rep_lay0", "res_lay0", "sc1_lay0", "sc2_lay0", NULL };
    static char str[32];
    int i;
    int j;

    Layout_Init();

    Cdrom_ReadMrgFile(game_GetDirFileName2("ongame.mrg"), 0x80000);

    for (i = 0;; i++) {
        if (!tbl[i]) {
            break;
        }
        strcpy(str, tbl[i]);
        strcat(str, ".lbn");
        j = Layout_InitData(Cdrom_GetMrgFileAdr(str), tbl[i]);
        Layout_SetUndisp(j);
    }
    Cdrom_ReleaseMrgFile();

    Cdrom_ReadMrgFile(game_GetDirFileName2("common.mrg"), 0x80000);
    i = Layout_InitData(Cdrom_GetMrgFileAdr("vc_lay0.lbn"), "vc_lay0");
    Layout_SetUndisp(i);
    Cdrom_ReleaseMrgFile();

    Cdrom_ReadMrgFile(game_GetDirFileName2("advice.mrg"), 0x40000);
    j = Layout_InitData(Cdrom_GetMrgFileAdr("ad_lay0.lbn"), "ad_lay0");
    Layout_SetUndisp(j);
    Cdrom_ReleaseMrgFile();
}

/*
================
game_SprSlctLanguage

Draws the choice of the language. Each language has a picture for "not chosen" and one for "chosen". Nothing leads
to this screen in this release: game_PhaseSlctLanguage is empty
================
*/
void game_SprSlctLanguage(Game *game)
{
    static char *tbl[6] = { "lng_en0", "lng_en1", "lng_fr0", "lng_fr1", "lng_ge0", "lng_ge1" };
    SprInfo *spr;
    int i;
    int j;

    Spr_NormSpr(Spr_GetSprInfoByName("la_bg"), 0.0f, 0.0f, 1.0f, 255);
    Spr_NormSpr(Spr_GetSprInfoByName("la_title"), 24.0f, 24.0f, 1.0f, 255);
    for (i = 0; i < 3; i++) {
        j = i == game->language - 1;
        spr = Spr_GetSprInfoByName(tbl[i * 2 + j]);
        Spr_NormSpr(spr, 208.0f, i * 64 + 152, 1.0f, 255);
    }
}
