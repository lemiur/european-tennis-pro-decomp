// game_trn.c -- training mode: the coach's twelve lessons
//
// In this release no menu leads here any more.
//
// game->trng_level is the lesson, 0 to 11, and game->trng_stat its step. Player 0 learns, player 1 is the coach. Each
// lesson goes the same way: the coach explains, game_TrngTamadashi feeds a ball (in lessons 0 and 6 the player serves),
// and when the ball is dead the coach names the first fault that is found. The numbers given to game_SetTrngMsg are
// places in the lesson's list of messages, j_trn01 to j_trn12 in msg.c, where the texts are. Once everything has been
// right, trng_skip_ok is set: from then on triangle leads to the next lesson, and the practice repeats until it is
// pressed.
//
// What the lessons look at, of the player's last shot: pre_bound_cnt, how often the ball had bounced before it (0 is a
// volley); shot_charge_cnt and shot_charge_cnt_rec, how long the button was held; change_volley, that a stroke became a
// volley because the button came too late; miss_type, 1 a volley from too far back and 2 a stroke at a rising ball.
// drop_p is where the shot came down, and bound_in that it was in.
//
// Locals marked "unused" are unused in the original as well: the debug info lists them.

#include "common.h"

/*
================
game_TrngReflectPlyrPosition

Makes a player's model stand still where the player is now
================
*/
void game_TrngReflectPlyrPosition(Game *game, int idx)
{
    PANM *panm;

    panm = &game->panm[idx];
    panm->correct_pos = game->plyr[idx].pp = game->plyr[idx].p;
    game_AnmStopAtOnce(game, idx);
    PANM_SetPosition(panm);
    panm->rot.end = panm->rot.cur;
    panm->rot.delta = 0.0f;
    panm->rot.total_frame = 0;
    panm->rot.cur_frame = 0;
    game_DrwPlayerPreProc(game, idx);
    panm->status = 0;
}

/*
================
game_TrngSetPlyrPosition

Puts both players in their places for the lesson: mode 0 while the coach talks, 1 for the practice
================
*/
void game_TrngSetPlyrPosition(Game *game, int mode)
{
    // by lesson: player and coach for mode 0, then for mode 1. y is the direction they face
    static MagVec pos_tbl[12][4] = {
        {
            { 0.0f, 120.0f, 12.0f },
            { -1.0f, 120.0f, 13.0f },
            { 0.0f, 120.0f, 12.0f },
            { -1.0f, 0.0f, 13.0f }
        },
        {
            { 0.0f, 0.0f, 1.0f },
            { 0.0f, 0.0f, -1.0f },
            { 0.0f, 0.0f, 13.0f },
            { 0.0f, 0.0f, -12.0f }
        },
        {
            { 0.0f, 0.0f, 1.0f },
            { 0.0f, 0.0f, -1.0f },
            { 0.0f, 0.0f, 5.0f },
            { 0.0f, 0.0f, -12.0f }
        },
        {
            { 0.0f, 0.0f, 1.0f },
            { 0.0f, 0.0f, -1.0f },
            { 0.0f, 0.0f, 5.0f },
            { 0.0f, 0.0f, -12.0f }
        },
        {
            { 0.0f, 0.0f, 1.0f },
            { 0.0f, 0.0f, -1.0f },
            { 0.0f, 0.0f, 13.0f },
            { 0.0f, 0.0f, -12.0f }
        },
        {
            { 0.0f, 0.0f, 1.0f },
            { 0.0f, 0.0f, -1.0f },
            { 0.0f, 0.0f, 13.0f },
            { 0.0f, 0.0f, -2.5f }
        },
        {
            { 0.0f, 120.0f, 12.0f },
            { -1.0f, 120.0f, 13.0f },
            { 0.0f, 120.0f, 12.0f },
            { -1.0f, 0.0f, 13.0f }
        },
        {
            { 0.0f, 0.0f, 1.0f },
            { 0.0f, 0.0f, -1.0f },
            { 0.0f, 0.0f, 11.0f },
            { 0.0f, 0.0f, -11.0f }
        },
        {
            { 0.0f, 0.0f, 1.0f },
            { 0.0f, 0.0f, -1.0f },
            { 0.0f, 0.0f, 5.0f },
            { 0.0f, 0.0f, -12.0f }
        },
        {
            { 0.0f, 0.0f, 1.0f },
            { 0.0f, 0.0f, -1.0f },
            { 0.0f, 0.0f, 5.0f },
            { 0.0f, 0.0f, -12.0f }
        },
        {
            { 0.0f, 0.0f, 1.0f },
            { 0.0f, 0.0f, -1.0f },
            { 0.0f, 0.0f, 12.0f },
            { 0.0f, 0.0f, -13.0f }
        },
        {
            { 0.0f, 0.0f, 1.0f },
            { 0.0f, 0.0f, -1.0f },
            { 0.0f, 0.0f, 12.0f },
            { 0.0f, 0.0f, -13.0f }
        }
    };
    int i;
    int j;

    for (i = 0; i < game->plyr_num; i++) {
        PLYR_Init2(&game->plyr[i]);
        PANM_Init(&game->panm[i], &game->plyr[i], &game->ball, &game->score);
        j = mode * 2 + i;
        game->plyr[i].p.x = pos_tbl[game->trng_level][j].x;
        game->plyr[i].p.y = 0.0f;
        game->plyr[i].p.z = pos_tbl[game->trng_level][j].z;
        game->panm[i].rot.cur = pos_tbl[game->trng_level][j].y;
        game_TrngReflectPlyrPosition(game, i);
    }
}

/*
================
game_TrngTamadashi

Feeds a ball: a second after the last one the coach hits one to the player. Its path is worked out in advance
================
*/
void game_TrngTamadashi(Game *game)
{
    PLYR *plyr;
    MagVec tmp;
    BALL *ball;
    float scale;
    int i;
    static MagVec spd_tbl[12] = {
        { 0.0f, 0.0f, 0.0f },
        { 0.01f, 0.155f, 0.35f },
        { 0.01f, 0.075f, 0.3f },
        { 0.01f, 0.255f, 0.25f },
        { 0.01f, 0.16f, 0.4f },
        { 0.01f, 0.065f, 0.22f },
        { -0.0f, 0.0f, 0.0f },
        { 0.03f, 0.14f, 0.3f },
        { -0.01f, 0.145f, 0.24f },
        { -0.01f, 0.135f, 0.3f },
        { -0.01f, 0.065f, 0.35f },
        { -0.01f, 0.065f, 0.35f }
    };
    static float rs_tbl[12] = { 0.0f, 2500.0f, 0.0f, 0.0f, 2500.0f, 0.0f, 0.0f, 1500.0f, 1500.0f, 1500.0f };

    ball = &game->ball;
    plyr = game->plyr;

    if (ball->stat) {
        return;
    }
    if (game->trng_ball_wait < 0.56f * 50.0f) {
        game->trng_ball_wait++;
        if (game->trng_ball_wait == 1) {
            game_AnmChangeStatus(game, 1, 4);
        }
        return;
    }

    scale = game->plyr[1].save.height / 1.85f;
    game_AnmChangeStatus(game, 1, 0);
    game->plyr[1].power = 0.2f;
    game->ball.shot_type = 1;
    game->ball.spin_type = 1;
    game_SndPlayShot(game);
    SET_VECTOR(&tmp, game->plyr[1].p.x - 0.9f, game->plyr[1].p.y + 1.2f, game->plyr[1].p.z + 0.25f);
    RwV3dScale(&ball->p, &tmp, scale);    // guess: a BUG, only the offsets from the player were meant to be scaled
    ball->v = spd_tbl[game->trng_level];
    RwV3dScale(&ball->v, &ball->v, 60.0f / 50.0f);
    SET_VECTOR(&ball->axis, 1.0f, 0.0f, 0.0f);
    ball->rs = rs_tbl[game->trng_level] * 60.0f / 50.0f;
    if (ball->rs < 0.0f) {
        ball->axis.x *= -1.0f;
        ball->rs *= -1.0f;
    }
    BALL_InitShot(&game->ball);
    if (ball->v.y > 0.2f) {
        ball->grav_k = 1.1f;
    } else {
        ball->grav_k = 1.0f;
    }
    ball->time = 0;
    ball->bound_in = 0;
    ball->let = 0;
    ball->slip = 0;
    ball->spin_type = 0;
    ball->shot_type = 0;
    SET_VECTOR(&ball->top_p, 0.0f, 0.0f, 0.0f);
    ball->stat = 4;

    ball->pv = ball->v;
    *game->antcp_ball = *ball;
    BALL_Move(game->antcp_ball, 0.0f, 1, &game->cort);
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
    game->trng_ball_wait = -25;
    plyr->charge_cnt = game->plyr[0].charge_cnt_rec = 0;
    plyr->lock = 0;
    plyr->swing_cnt = 0;
    plyr->pre_bound_cnt = game->plyr[0].pre_bound_cnt = 0;
    game->nrt.info.net = 0;
}

/*
================
game_TskTrainingDispSvBox

Flashes a service box of the far side for 80 frames: for work[0] 0 the one to serve into from the right, for 1 the other
================
*/
void game_TskTrainingDispSvBox(Tsk *tsk)
{
    Game *game;
    int i;    // unused
    int no;    // unused
    MagVec p;
    MagVec s;

    if (tsk->stat == -2 || tsk->stat == -1) {
        TSK_DelSelf(tsk);
        return;
    }

    game = tsk->ptr;
    if (tsk->timer * 60 / 50 > 80) {
        TSK_DelSelf(tsk);
    } else if (tsk->timer & 8) {
        return;
    }
    if (tsk->work[0] == 0.0f) {
        SET_VECTOR(&p, -4.115f / 2.0f, 0.0f, -6.4f / 2.0f);
    } else {
        SET_VECTOR(&p, 4.115f / 2.0f, 0.0f, -6.4f / 2.0f);
    }
    SET_VECTOR(&s, fabsf(p.x * 2.0f), 1.0f, fabsf(p.z * 2.0f));
    LGT_DisableAll();
    LGT_SetColor(game->mini_game_lgt[0], 1.0f, 1.0f, 0.0f);
    LGT_Enable(game->mini_game_lgt[0]);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *) rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDINVSRCALPHA);
    UTL_DrwClumpSclV(game->sv_box_clump, &p, NULL, &s, NULL);
    LGT_DisableAll();
}

/*
================
game_TskTrainingNarration

Plays the voice recordings work[0] to work[2]
================
*/
void game_TskTrainingNarration(Tsk *tsk)
{
    Game *game;
    int i;
    int no;

    if (tsk->stat == -2 || tsk->stat == -1) {
        TSK_DelSelf(tsk);
        return;
    }

    game = tsk->ptr;
    if (tsk->stat == 0) {
        Sound_ClearVagRequest();
        for (i = 0; i < 3; i++) {
            no = (int) tsk->work[i];
            if (no <= 0) {
                break;
            }
            game_NrtPlay(game, 0, no);
        }
        tsk->stat++;
    }
}

/*
================
game_SetTrngMsg

Shows message idx of the lesson
================
*/
void game_SetTrngMsg(Game *game, int idx)
{
    static MsgData msg_data;
    static char msg_str[1024];
    char *p;
    Tsk *tsk;
    int i;

    msg_data.str = msg_str;
    if (Msg_GetTrngMsg(&msg_data, LANG_Get(), game->trng_level, idx) < 0) {
        printf("メッセージ設定失敗（%d, %d, %d）\n", LANG_Get(), game->trng_level, idx);
    } else {
        p = msg_data.str;
        MrpKwanSetString(&game->kwin, p);
        MrpKwanRender(&game->kwin);
        TSK_FuncDel(game_TskTrainingNarration);
        game->coach_nrt_timer = 0;
        tsk = TSK_Set(8, game_TskTrainingNarration);
        if (tsk) {
            tsk->ptr = game;
            for (i = 0; i < 3; i++) {
                tsk->work[i] = msg_data.nrt[i];
                if (msg_data.nrt[i] > 0) {
                    game->coach_nrt_timer += game_NrtGetVoiceSize(game, 0, msg_data.nrt[i]) * MAIN_GetFPS() / 11000;
                }
            }

            game->coach_nrt_timer += 5;
        }
    }
}

/*
================
game_ClearTrngMsg
================
*/
void game_ClearTrngMsg(Game *game)
{
    *game->kwin.string = '\0';
}

/*
================
game_SetTrngAnim

Gives a player one of the animations for talking and listening: m291 to m294 are the coach's, m295 to m297 the player's
================
*/
void game_SetTrngAnim(Game *game, int idx, int mode)
{
    int anm_no;

    PANM_StopAll(&game->panm[idx]);
    game_AnmChangeStatus(game, idx, 6);
    anm_no = mode + (idx == 0 ? 295 : 291);
    game->emotion_anm_no[idx] = anm_no;
}

/*
================
game_SetCoachCamSub
================
*/
void game_SetCoachCamSub(Game *game, int idx)
{
    MAIN_SetFPS(25);
    game_SetTrngAnim(game, 0, RANDOM() % 2 + 1);
    game_SetTrngAnim(game, 1, RANDOM() % 3 + 1);
    game->rply_fixed_cam_idx = idx;
    if (game->cam_idx != 5) {
        game_CamSetCurIdx(game, 4);
    }
}

/*
================
game_SetCoachCam

Cuts to camera idx of game_calg_trng_pr (game_cam.c), which shows the coach
================
*/
void game_SetCoachCam(Game *game, int idx)
{
    game_SetCoachCamSub(game, idx);
    game->calg[4].next_alg_no = 19;
    if (game->trng_stat > 0) {
        game_SetChangeSceneTsk(game);
    }
}

/*
================
game_GetCoachCam
================
*/
int game_GetCoachCam(Game *game)
{
    return game->rply_fixed_cam_idx;
}

/*
================
game_SetCoachCam2

The same, but the camera moves there
================
*/
void game_SetCoachCam2(Game *game, int idx)
{
    game_SetCoachCamSub(game, idx);
    game->calg[4].next_alg_no = 20;
}

/*
================
game_SetTrainingDefaultCam

Cuts back to the player's view
================
*/
void game_SetTrainingDefaultCam(Game *game)
{
    if (game->calg[0].alg_no != 18) {
        game->calg[0].next_alg_no = 18;
    }
    if (game->cam_idx != 5) {
        game_CamSetCurIdx(game, 0);
        game_SetChangeSceneTsk(game);
    }
}

/*
================
game_TrngInitService

The player serves next
================
*/
void game_TrngInitService(Game *game)
{
    MAIN_SetFPS(50);
    game_SetTrainingDefaultCam(game);
    PLYR_Init2(game->plyr);
    game_TrngReflectPlyrPosition(game, 0);
    game->turn = 0;
    game_InitBallStat(game);
}

/*
================
game_TrngInitService2

The same, but keeps the camera
================
*/
void game_TrngInitService2(Game *game)
{
    MAIN_SetFPS(50);
    PLYR_Init2(game->plyr);
    game_TrngReflectPlyrPosition(game, 0);
    game->turn = 0;
    game_InitBallStat(game);
}

/*
================
game_TrngInitShot

The coach feeds the next ball
================
*/
void game_TrngInitShot(Game *game)
{
    MAIN_SetFPS(50);
    game_SetTrainingDefaultCam(game);
    game->score.server = 1;
    game_TrngSetPlyrPosition(game, 1);
    if (game->plyr[0].stat == 2) {
        game->plyr[0].stat = 4;
    }
    game->turn = 0;
    game->trng_ball_wait = -25;
    game->trng_tamadashi = 1;
    game_InitBallStat(game);
    game_ClearTrngMsg(game);
}

/*
================
game_ChkTrngSkip

Returns 1 when the coach has finished. Cross cuts the coach short, but only after the lesson has been passed once, or in
recording 238, "What's wrong with you!!"
================
*/
int game_ChkTrngSkip(Game *game)
{
    BOOL skip_ok;
    Tsk *tsk;

    skip_ok = game->trng_skip_ok;
    tsk = TSK_FuncSearch(game_TskTrainingNarration, 0);
    if (tsk && (int) tsk->work[0] == 238) {
        skip_ok = 1;
    } else if (game->coach_nrt_timer <= 0) {
        return 1;
    }
    if (skip_ok) {
        if (IPT_pad[0].btn_e & 0x40) {
            TSK_FuncDel(game_TskTrainingNarration);
            Sound_ClearVagRequest();
            game->emotion_anm_no[1] = 291;
            return 1;
        }
    }
    return 0;
}

// Cameras for game_SetCoachCam. Most are chosen by chance; the last three places are 0 as well
int cam_num[10] = { 0, 1, 2, 4, 5, 8, 9 };

/*
================
game_Training01

0. The serve (circle, topspin): hold the button long enough, then aim to the left
================
*/
void game_Training01(Game *game)
{
    Tsk *tsk;

    switch (game->trng_stat) {
    case 0:
        if (game->timer == 0) {
            game->shot_mask |= 0xE0;
            game->score.server = 0;
            game_SetServerAndReturner(game);
            game_TrngSetPlyrPosition(game, 0);
            game_TrngInitService(game);
            game_SetTrngAnim(game, 0, 0);
            game_SetTrngAnim(game, 1, 0);
            game->turn = 0;
        }
        game->trng_stat++;
        break;
    case 1:
        if (game->timer < 50) {
            break;
        }
        game_SetCoachCam(game, 1);
        game_SetTrngMsg(game, 0);
        game->trng_stat++;
        break;
    case 2:
        if (game_ChkTrngSkip(game)) {
            game_SetTrngMsg(game, 13);
            game_SetCoachCam2(game, 6);
            game->trng_stat++;
        }
        break;
    case 3:
        game_SetCoachCam2(game, 5);
        game->trng_stat++;
        break;
    case 4:
        if (game_ChkTrngSkip(game)) {
            game_SetCoachCam(game, 3);
            game_SetTrngMsg(game, 1);
            game->trng_stat++;
        }
        break;
    case 5:
        if (game_ChkTrngSkip(game)) {
            game_SetTrainingDefaultCam(game);
            game_SetTrngMsg(game, 2);
            tsk = TSK_Set(7, game_TskTrainingDispSvBox);
            tsk->ptr = game;
            tsk->work[0] = 0.0f;
            game->trng_stat++;
        }
        break;
    case 6:
        if (game_ChkTrngSkip(game)) {
            game_SetTrngMsg(game, 3);
            tsk = TSK_Set(7, game_TskTrainingDispSvBox);
            tsk->ptr = game;
            tsk->work[0] = 1.0f;
            game->trng_stat++;
        }
        break;
    case 7:
        if (game_ChkTrngSkip(game)) {
            game_TrngInitService(game);
            game_SetTrngMsg(game, 4);
            game->shot_mask &= ~0x20;
            game->trng_stat++;
        }
        break;
    case 8:
        if (game_ChkTrngSkip(game)) {
            game_ClearTrngMsg(game);
            game->trng_stat++;
        }
        break;
    case 9:
        if (BALL_DEAD(game)) {
            game_TrngInitService(game);
            if (game->ball.bound_in && !game->ball.let) {
                if (MAX(game->plyr[0].shot_charge_cnt, game->plyr[0].shot_charge_cnt_rec) < 20) {
                    game_SetCoachCam(game, 0);
                    game_SetTrngMsg(game, 5);
                    game->trng_stat++;
                } else {
                    game_SetCoachCam(game, 8);
                    game_SetTrngMsg(game, 9);
                    game->trng_stat += 2;
                }
            } else {
                game_SetCoachCam(game, 5);
                game_SetTrngMsg(game, 4);
                game->trng_stat++;
            }
        }
        break;
    case 10:
        if (game_ChkTrngSkip(game)) {
            game_ClearTrngMsg(game);
            game_TrngInitService(game);
            game->trng_stat--;
        }
        break;
    case 11:
        if (game_ChkTrngSkip(game)) {
            game_SetCoachCam2(game, 4);
            game_SetTrngMsg(game, 6);
            game->trng_stat++;
        }
        break;
    case 12:
        if (game_ChkTrngSkip(game)) {
            game_TrngInitService(game);
            game_ClearTrngMsg(game);
            game->trng_stat++;
        }
        break;
    case 13:
        if (BALL_DEAD(game)) {
            game_TrngInitService(game);
            if (game->ball.bound_in && !game->ball.let) {
                if (MAX(game->plyr[0].shot_charge_cnt, game->plyr[0].shot_charge_cnt_rec) < 20) {
                    game_SetCoachCam(game, 6);
                    game_SetTrngMsg(game, 5);
                } else if (fabsf(game->ball.drop_p.x) < 4.115f - 1.0f && fabsf(game->ball.drop_p.x) > 1.0f) {
                    game_SetCoachCam(game, 9);
                    game_SetTrngMsg(game, 7);
                } else {
                    game_SetCoachCam(game, 1);
                    game_SetTrngMsg(game, 10);
                    if (!game->trng_skip_ok) {
                        game->trng_stat += 2;
                        break;
                    }
                }
            } else {
                game_SetCoachCam(game, 5);
                game_SetTrngMsg(game, 8);
            }
            game->trng_stat++;
        }
        break;
    case 14:
        if (game_ChkTrngSkip(game)) {
            game_ClearTrngMsg(game);
            game_TrngInitService(game);
            game->trng_stat--;
        }
        break;
    case 15:
        if (game_ChkTrngSkip(game)) {
            game_SetCoachCam2(game, 8);
            game_SetTrngMsg(game, 11);
            game->trng_skip_ok = 1;
            game->trng_stat--;
        }
        break;
    }
}

/*
================
game_Training02

1. The stroke (circle), then to the right and to the left
================
*/
static void game_Training02(Game *game)
{
    PLYR *plyr;
    static BOOL trng_input;

    switch (game->trng_stat) {
    case 0:
        game->shot_mask |= 0xC0;
        game->score.server = 1;
        game_SetServerAndReturner(game);
        game_TrngSetPlyrPosition(game, 0);
        game->trng_tamadashi = 1;
        game->turn = 1;
        game_SetTrngMsg(game, 0);
        game_SetCoachCam(game, 4);
        game->trng_stat++;
        break;
    case 1:
        game_SetCoachCam2(game, 9);
        game->trng_stat++;
        // fall through
    case 2:
        game->plyr[1].p.z = -1.0f;
        if (game_ChkTrngSkip(game)) {
            game_SetTrainingDefaultCam(game);
            game_TrngInitShot(game);
            game->trng_stat++;
        }
        break;
    case 3:
        game_TrngTamadashi(game);
        if (game->ball.stat) {
            if (game->ball.wall_reflect) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 14);
                game->trng_stat += 2;
            } else if (game->ball.v.z < 0.0f) {
                game->trng_stat++;
            } else if (game->ball.bound_cnt >= 2) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 14);
                game->trng_stat += 2;
            }
        }
        break;
    case 4:
        plyr = game->plyr;
        if (BALL_DEAD(game)) {
            if (game->ball.bound_in) {
                if (plyr->pre_bound_cnt == 0) {
                    game_SetCoachCam(game, cam_num[rand() % 10]);
                    game_SetTrngMsg(game, 4);
                    game->trng_stat++;
                } else if (plyr->shot_charge_cnt == 0 && plyr->shot_charge_cnt_rec < 20) {
                    game_SetCoachCam(game, cam_num[rand() % 10]);
                    game_SetTrngMsg(game, 2);
                    game->trng_stat++;
                } else if (MAX(game->plyr[0].shot_charge_cnt, game->plyr[0].shot_charge_cnt_rec) < 20
                        || plyr->change_volley) {
                    game_SetCoachCam(game, cam_num[rand() % 10]);
                    game_SetTrngMsg(game, 1);
                    game->trng_stat++;
                } else if (plyr->miss_type == 2) {
                    game_SetCoachCam(game, cam_num[rand() % 10]);
                    game_SetTrngMsg(game, 3);
                    game->trng_stat++;
                } else {
                    game_SetCoachCam(game, 2);
                    game_SetTrngMsg(game, 5);
                    game->trng_stat += 2;
                }
            } else {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 4);
                game->trng_stat++;
            }
        }
        break;
    case 5:
        if (game_ChkTrngSkip(game)) {
            game_SetTrainingDefaultCam(game);
            game_TrngInitShot(game);
            game->trng_stat -= 2;
        }
        break;
    case 6:
        if (game_ChkTrngSkip(game)) {
            game_SetCoachCam2(game, 7);
            game_SetCoachCam2(game, cam_num[rand() % 10]);
            game_SetTrngMsg(game, 6);
            game->trng_stat++;
        }
        break;
    case 7:
        if (game_ChkTrngSkip(game)) {
            game_SetTrainingDefaultCam(game);
            game_SetTrainingDefaultCam(game);
            game_TrngInitShot(game);
            trng_input = 0;
            game->trng_stat++;
        }
        break;
    case 8:
        game_TrngTamadashi(game);
        if (game->ball.stat) {
            if (IPT_pad[0].ax >= 65) {
                trng_input = 1;
            }
            if (game->ball.wall_reflect) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 14);
                game->trng_stat += 2;
            } else if (game->ball.v.z < 0.0f) {
                game->trng_stat++;
            } else if (game->ball.bound_cnt >= 2) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 14);
                game->trng_stat += 2;
            }
        }
        break;
    case 9:
        plyr = game->plyr;
        if (BALL_DEAD(game)) {
            if (game->ball.bound_in) {
                if (plyr->pre_bound_cnt == 0) {
                    game_SetCoachCam(game, cam_num[rand() % 10]);
                    game_SetTrngMsg(game, 4);
                    game->trng_stat++;
                } else if (plyr->shot_charge_cnt == 0 && plyr->shot_charge_cnt_rec < 20) {
                    game_SetCoachCam(game, cam_num[rand() % 10]);
                    game_SetTrngMsg(game, 2);
                    game->trng_stat++;
                } else if (MAX(game->plyr[0].shot_charge_cnt, game->plyr[0].shot_charge_cnt_rec) < 20) {
                    game_SetCoachCam(game, cam_num[rand() % 10]);
                    game_SetTrngMsg(game, 1);
                    game->trng_stat++;
                } else if (plyr->change_volley) {
                    game_SetCoachCam(game, cam_num[rand() % 10]);
                    game_SetTrngMsg(game, 13);
                    game->trng_stat++;
                } else if (plyr->miss_type == 2) {
                    game_SetCoachCam(game, cam_num[rand() % 10]);
                    game_SetTrngMsg(game, 3);
                    game->trng_stat++;
                } else if (game->ball.drop_p.x < -4.115f + 3.0f) {
                    game_SetCoachCam(game, cam_num[rand() % 10]);
                    game_SetTrngMsg(game, 9);
                    game->trng_stat++;
                } else if (game->ball.drop_p.x < 4.115f - 1.0f) {
                    game_SetCoachCam(game, cam_num[rand() % 10]);
                    if (trng_input) {
                        game_SetTrngMsg(game, 8);
                    } else {
                        game_SetTrngMsg(game, 7);
                    }
                    game->trng_stat++;
                } else {
                    game_SetCoachCam(game, cam_num[rand() % 10]);
                    game_SetTrngMsg(game, 10);
                    game->trng_stat += 2;
                }
            } else {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 14);
                game->trng_stat++;
            }
        }
        break;
    case 10:
        if (game_ChkTrngSkip(game)) {
            game_SetTrainingDefaultCam(game);
            game_TrngInitShot(game);
            trng_input = 0;
            game->trng_stat -= 2;
        }
        break;
    case 11:
        if (game_ChkTrngSkip(game)) {
            game_SetTrainingDefaultCam(game);
            game_TrngInitShot(game);
            trng_input = 0;
            game->trng_stat++;
        }
        break;
    case 12:
        game_TrngTamadashi(game);
        if (game->ball.stat) {
            if (IPT_pad[0].ax < -64) {
                trng_input = 1;
            }
            if (game->ball.wall_reflect) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 14);
                game->trng_stat += 2;
            } else if (game->ball.v.z < 0.0f) {
                game->trng_stat++;
            } else if (game->ball.bound_cnt >= 2) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 14);
                game->trng_stat += 2;
            }
        }
        break;
    case 13:
        plyr = game->plyr;
        if (BALL_DEAD(game)) {
            if (game->ball.bound_in) {
                if (plyr->pre_bound_cnt == 0) {
                    game_SetCoachCam(game, cam_num[rand() % 10]);
                    game_SetTrngMsg(game, 4);
                    game->trng_stat++;
                } else if (plyr->shot_charge_cnt == 0 && plyr->shot_charge_cnt_rec < 20) {
                    game_SetCoachCam(game, cam_num[rand() % 10]);
                    game_SetTrngMsg(game, 2);
                    game->trng_stat++;
                } else if (MAX(game->plyr[0].shot_charge_cnt, game->plyr[0].shot_charge_cnt_rec) < 20) {
                    game_SetCoachCam(game, cam_num[rand() % 10]);
                    game_SetTrngMsg(game, 1);
                    game->trng_stat++;
                } else if (plyr->change_volley) {
                    game_SetCoachCam(game, cam_num[rand() % 10]);
                    game_SetTrngMsg(game, 13);
                    game->trng_stat++;
                } else if (plyr->miss_type == 2) {
                    game_SetCoachCam(game, cam_num[rand() % 10]);
                    game_SetTrngMsg(game, 3);
                    game->trng_stat++;
                } else if (game->ball.drop_p.x > 4.115f - 3.0f) {
                    game_SetCoachCam(game, cam_num[rand() % 10]);
                    game_SetTrngMsg(game, 11);
                    game->trng_stat++;
                } else if (game->ball.drop_p.x > -4.115f + 1.0f) {
                    game_SetCoachCam(game, cam_num[rand() % 10]);
                    if (trng_input) {
                        game_SetTrngMsg(game, 8);
                    } else {
                        game_SetTrngMsg(game, 17);
                    }
                    game->trng_stat++;
                } else {
                    game_SetCoachCam(game, 1);
                    if (game->trng_skip_ok) {
                        game_SetTrngMsg(game, 12);
                        game->trng_stat -= 6;
                    } else {
                        game->trng_stat += 2;
                        game_SetTrngMsg(game, 5);
                    }
                }
            } else {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 14);
                game->trng_stat++;
            }
        }
        break;
    case 14:
        if (game_ChkTrngSkip(game)) {
            game_SetTrainingDefaultCam(game);
            game_TrngInitShot(game);
            trng_input = 0;
            game->trng_stat -= 2;
        }
        break;
    case 15:
        if (game_ChkTrngSkip(game)) {
            game_SetCoachCam2(game, 4);
            game->trng_skip_ok = 1;
            game_SetTrngMsg(game, 15);
            game->trng_stat++;
        }
        break;
    case 16:
        if (game_ChkTrngSkip(game)) {
            game_SetCoachCam2(game, 4);
            game_SetTrngMsg(game, 16);
            game->trng_stat -= 9;
        }
        break;
    }
}

/*
================
game_Training03

2. The volley (circle), then to the right and to the left
================
*/
void game_Training03(Game *game)
{
    PLYR *plyr;
    static BOOL trng_input;

    switch (game->trng_stat) {
    case 0:
        game->shot_mask |= 0xC0;
        game->score.server = 1;
        game_SetServerAndReturner(game);
        game_TrngSetPlyrPosition(game, 0);
        game->trng_tamadashi = 1;
        game->turn = 1;
        game_SetTrngMsg(game, 0);
        game_SetCoachCam(game, 7);
        game->trng_stat++;
        break;
    case 1:
        game->plyr[1].p.z = -1.0f;
        if (game_ChkTrngSkip(game)) {
            game_SetTrainingDefaultCam(game);
            game_TrngInitShot(game);
            game->trng_stat++;
        }
        break;
    case 2:
        game_TrngTamadashi(game);
        if (game->ball.stat) {
            if (game->ball.wall_reflect) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 14);
                game->trng_stat += 2;
            } else if (game->ball.v.z < 0.0f) {
                game->trng_stat++;
            } else if (game->ball.bound_cnt >= 2) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 14);
                game->trng_stat += 2;
            }
        }
        break;
    case 3:
        plyr = game->plyr;
        if (BALL_DEAD(game)) {
            if (plyr->pre_bound_cnt > 0) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 4);
                game->trng_stat++;
            } else if (plyr->shot_charge_cnt == 0 && plyr->shot_charge_cnt_rec < 10) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 2);
                game->trng_stat++;
            } else if (MAX(game->plyr[0].shot_charge_cnt, game->plyr[0].shot_charge_cnt_rec) < 10 || plyr->change_volley) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 1);
                game->trng_stat++;
            } else if (plyr->miss_type == 1) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 3);
                game->trng_stat++;
            } else if (game->ball.bound_in) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 5);
                game->trng_stat += 2;
            } else {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 15);
                game->trng_stat++;
            }
        }
        break;
    case 4:
        if (game_ChkTrngSkip(game)) {
            game_SetTrainingDefaultCam(game);
            game_TrngInitShot(game);
            game->trng_stat -= 2;
        }
        break;
    case 5:
        if (game_ChkTrngSkip(game)) {
            game_SetCoachCam2(game, 5);
            game_SetTrngMsg(game, 6);
            game->trng_stat++;
        }
        break;
    case 6:
        if (game_ChkTrngSkip(game)) {
            game_SetTrainingDefaultCam(game);
            game_TrngInitShot(game);
            trng_input = 0;
            game->trng_stat++;
        }
        break;
    case 7:
        game_TrngTamadashi(game);
        if (game->ball.stat) {
            if (IPT_pad[0].ax >= 65) {
                trng_input = 1;
            }
            if (game->ball.wall_reflect) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 14);
                game->trng_stat += 2;
            } else if (game->ball.v.z < 0.0f) {
                game->trng_stat++;
            } else if (game->ball.bound_cnt >= 2) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 14);
                game->trng_stat += 2;
            }
        }
        break;
    case 8:
        plyr = game->plyr;
        if (BALL_DEAD(game)) {
            if (plyr->pre_bound_cnt > 0) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 4);
                game->trng_stat++;
            } else if (plyr->shot_charge_cnt == 0 && plyr->shot_charge_cnt_rec < 20) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 2);
                game->trng_stat++;
            } else if (MAX(game->plyr[0].shot_charge_cnt, game->plyr[0].shot_charge_cnt_rec) < 20) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 1);
                game->trng_stat++;
            } else if (plyr->miss_type == 1) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 3);
                game->trng_stat++;
            } else if (game->ball.drop_p.x < -4.115f + 3.0f) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 9);
                game->trng_stat++;
            } else if (game->ball.drop_p.x < 4.115f - 3.5f) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                if (trng_input) {
                    game_SetTrngMsg(game, 8);
                } else {
                    game_SetTrngMsg(game, 7);
                }
                game->trng_stat++;
            } else if (game->ball.bound_in) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 10);
                game->trng_stat += 2;
            } else {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 15);
                game->trng_stat++;
            }
        }
        break;
    case 9:
        if (game_ChkTrngSkip(game)) {
            game_SetTrainingDefaultCam(game);
            game_TrngInitShot(game);
            trng_input = 0;
            game->trng_stat -= 2;
        }
        break;
    case 10:
        if (game_ChkTrngSkip(game)) {
            game_SetTrainingDefaultCam(game);
            game_TrngInitShot(game);
            trng_input = 0;
            game->trng_stat++;
        }
        break;
    case 11:
        game_TrngTamadashi(game);
        if (game->ball.stat) {
            if (IPT_pad[0].ax < -64) {
                trng_input = 1;
            }
            if (game->ball.wall_reflect) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 14);
                game->trng_stat += 2;
            } else if (game->ball.v.z < 0.0f) {
                game->trng_stat++;
            } else if (game->ball.bound_cnt >= 2) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 14);
                game->trng_stat += 2;
            }
        }
        break;
    case 12:
        plyr = game->plyr;
        if (BALL_DEAD(game)) {
            if (plyr->pre_bound_cnt > 0) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 4);
                game->trng_stat++;
            } else if (plyr->shot_charge_cnt == 0 && plyr->shot_charge_cnt_rec < 20) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 2);
                game->trng_stat++;
            } else if (MAX(game->plyr[0].shot_charge_cnt, game->plyr[0].shot_charge_cnt_rec) < 20) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 1);
                game->trng_stat++;
            } else if (plyr->miss_type == 1) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 3);
                game->trng_stat++;
            } else if (game->ball.drop_p.x > 4.115f - 3.0f) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 11);
                game->trng_stat++;
            } else if (game->ball.drop_p.x > -4.115f + 3.5f) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                if (trng_input) {
                    game_SetTrngMsg(game, 8);
                } else {
                    game_SetTrngMsg(game, 18);
                }
                game->trng_stat++;
            } else if (game->ball.bound_in) {
                if (game->trng_skip_ok) {
                    game_SetCoachCam(game, cam_num[rand() % 10]);
                    game_SetTrngMsg(game, 12);
                    game->trng_stat = 6;
                } else {
                    game_SetCoachCam(game, cam_num[9]);
                    game_SetTrngMsg(game, 5);
                    game->trng_stat += 2;
                }
            } else {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 15);
                game->trng_stat++;
            }
        }
        break;
    case 13:
        if (game_ChkTrngSkip(game)) {
            game_SetTrainingDefaultCam(game);
            game_TrngInitShot(game);
            trng_input = 0;
            game->trng_stat -= 2;
        }
        break;
    case 14:
        if (game_ChkTrngSkip(game)) {
            game_SetCoachCam2(game, cam_num[8]);
            game_SetTrngMsg(game, 16);
            game->trng_skip_ok = 1;
            game->trng_stat++;
        }
        break;
    case 15:
        if (game_ChkTrngSkip(game)) {
            game_SetTrngMsg(game, 17);
            game->trng_stat = 6;
        }
        break;
    }
}

/*
================
game_Training04

3. The smash (circle), then to the right or left
================
*/
void game_Training04(Game *game)
{
    PLYR *plyr;
    static BOOL trng_input;

    switch (game->trng_stat) {
    case 0:
        game->shot_mask |= 0xC0;
        game->score.server = 1;
        game_SetServerAndReturner(game);
        game_TrngSetPlyrPosition(game, 0);
        game->trng_tamadashi = 1;
        game->turn = 1;
        game_SetTrngMsg(game, 0);
        game->trng_stat++;
        game_SetCoachCam(game, 4);
        break;
    case 1:
        game->plyr[1].p.z = -1.0f;
        if (game_ChkTrngSkip(game)) {
            game_TrngInitShot(game);
            game->trng_stat++;
        }
        break;
    case 2:
        game_TrngTamadashi(game);
        if (game->ball.stat) {
            if (game->ball.wall_reflect) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 8);
                game->trng_stat += 2;
            } else if (game->ball.v.z < 0.0f) {
                game->trng_stat++;
            } else if (game->ball.bound_cnt >= 2) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 8);
                game->trng_stat += 2;
            }
        }
        break;
    case 3:
        plyr = game->plyr;
        if (BALL_DEAD(game)) {
            if (plyr->pre_bound_cnt > 0) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 3);
                game->trng_stat++;
            } else if (game->ball.shot_type == 1) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 10);
                game->trng_stat++;
            } else if (plyr->shot_charge_cnt == 0 && plyr->shot_charge_cnt_rec < 20) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 11);
                game->trng_stat++;
            } else if (MAX(game->plyr[0].shot_charge_cnt, game->plyr[0].shot_charge_cnt_rec) < 20 || plyr->change_volley) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 10);
                game->trng_stat++;
            } else if (game->ball.bound_in) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetCoachCam(game, 0);
                game_SetTrngMsg(game, 4);
                game->trng_stat += 2;
            } else {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 7);
                game->trng_stat++;
            }
        }
        break;
    case 4:
        if (game_ChkTrngSkip(game)) {
            game_SetTrainingDefaultCam(game);
            game_TrngInitShot(game);
            game->trng_stat -= 2;
        }
        break;
    case 5:
        if (game_ChkTrngSkip(game)) {
            game_SetTrainingDefaultCam(game);
            game_TrngInitShot(game);
            trng_input = 0;
            game->trng_stat++;
        }
        break;
    case 6:
        game_TrngTamadashi(game);
        if (game->ball.stat) {
            if (IPT_pad[0].ax >= 65) {
                trng_input = 1;
            }
            if (game->ball.wall_reflect) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 8);
                game->trng_stat += 2;
            } else if (game->ball.v.z < 0.0f) {
                game->trng_stat++;
            } else if (game->ball.bound_cnt >= 2) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 8);
                game->trng_stat += 2;
            }
        }
        break;
    case 7:
        plyr = game->plyr;
        if (BALL_DEAD(game)) {
            if (plyr->pre_bound_cnt > 0) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 3);
                game->trng_stat++;
            } else if (game->ball.shot_type == 1) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 10);
                game->trng_stat++;
            } else if (plyr->shot_charge_cnt == 0 && plyr->shot_charge_cnt_rec < 20) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 11);
                game->trng_stat++;
            } else if (MAX(game->plyr[0].shot_charge_cnt, game->plyr[0].shot_charge_cnt_rec) < 20 || plyr->change_volley) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 10);
                game->trng_stat++;
            } else if (fabsf(game->ball.drop_p.x) < 4.115f - 3.0f) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 6);
                game->trng_stat++;
            } else if (game->ball.bound_in) {
                game_SetCoachCam(game, 9);
                game_SetTrngMsg(game, 5);
                if (game->trng_skip_ok) {
                    game->trng_stat++;
                } else {
                    game->trng_stat += 2;
                }
            } else {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 7);
                game->trng_stat++;
            }
        }
        break;
    case 8:
        if (game_ChkTrngSkip(game)) {
            game_SetTrainingDefaultCam(game);
            game_TrngInitShot(game);
            trng_input = 0;
            game->trng_stat -= 2;
        }
        break;
    case 9:
        if (game_ChkTrngSkip(game)) {
            game_SetCoachCam2(game, 1);
            game_SetTrngMsg(game, 9);
            game->trng_skip_ok = 1;
            game->trng_stat--;
        }
        break;
    }
}

/*
================
game_Training05

4. The deep stroke: the ball must land within 1.5 m of the baseline
================
*/
void game_Training05(Game *game)
{
    PLYR *plyr;
    static BOOL trng_input;    // unused

    switch (game->trng_stat) {
    case 0:
        game->shot_mask |= 0xC0;
        game->score.server = 1;
        game_SetServerAndReturner(game);
        game_TrngSetPlyrPosition(game, 0);
        game->trng_tamadashi = 1;
        game->turn = 1;
        game->trng_stat++;
        game_SetCoachCam(game, 5);
        break;
    case 1:
    case 3:
    case 5:
    case 7:
    case 9:
        game->plyr[1].p.z = -1.0f;
        game_SetTrngMsg(game, (game->trng_stat - 1) / 2);
        game->trng_stat++;
        break;
    case 2:
    case 4:
    case 6:
    case 8:
    case 10:
        game->plyr[1].p.z = -1.0f;
        if (game_ChkTrngSkip(game)) {
            if (game->trng_stat == 2) {
                game_SetCoachCam(game, 4);
            } else if (game->trng_stat == 4) {
                game_SetCoachCam(game, 7);
            } else if (game->trng_stat == 6) {
                game_SetCoachCam(game, 9);
            } else if (game->trng_stat == 8) {
                game_SetCoachCam(game, 3);
            }
            if (game->trng_stat == 10) {
                game_SetTrainingDefaultCam(game);
                game_TrngInitShot(game);
            }
            game->trng_stat++;
        }
        break;
    case 11:
        game_TrngTamadashi(game);
        if (game->ball.stat) {
            if (game->ball.wall_reflect) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 13);
                game->trng_stat += 2;
            } else if (game->ball.v.z < 0.0f) {
                game->trng_stat++;
            } else if (game->ball.bound_cnt >= 2) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 13);
                game->trng_stat += 2;
            }
        }
        break;
    case 12:
        plyr = game->plyr;
        if (BALL_DEAD(game)) {
            if (game->ball.bound_in) {
                if (plyr->pre_bound_cnt == 0) {
                    game_SetCoachCam(game, cam_num[rand() % 10]);
                    game_SetTrngMsg(game, 7);
                    game->trng_stat++;
                } else if (plyr->shot_charge_cnt == 0 && plyr->shot_charge_cnt_rec < 20) {
                    game_SetCoachCam(game, cam_num[rand() % 10]);
                    game_SetTrngMsg(game, 12);
                    game->trng_stat++;
                } else if (MAX(game->plyr[0].shot_charge_cnt, game->plyr[0].shot_charge_cnt_rec) < 20) {
                    game_SetCoachCam(game, cam_num[rand() % 10]);
                    game_SetTrngMsg(game, 11);
                    game->trng_stat++;
                } else if (plyr->change_volley) {
                    game_SetCoachCam(game, cam_num[rand() % 10]);
                    game_SetTrngMsg(game, 10);
                    game->trng_stat++;
                } else if (plyr->miss_type == 2) {
                    game_SetCoachCam(game, cam_num[rand() % 10]);
                    game_SetTrngMsg(game, 6);
                    game->trng_stat++;
                } else if (game->ball.drop_p.z > -11.885f + 1.5f) {
                    game_SetCoachCam(game, cam_num[rand() % 10]);
                    game_SetTrngMsg(game, 5);
                    game->trng_stat++;
                } else {
                    game_SetCoachCam(game, 0);
                    game_SetTrngMsg(game, 8);
                    if (game->trng_skip_ok) {
                        game->trng_stat++;
                    } else {
                        game->trng_stat += 2;
                    }
                }
            } else {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 9);
                game->trng_stat++;
            }
        }
        break;
    case 13:
        if (game_ChkTrngSkip(game)) {
            game_SetTrainingDefaultCam(game);
            game_TrngInitShot(game);
            game->trng_stat -= 2;
        }
        break;
    case 14:
        if (game_ChkTrngSkip(game)) {
            game_SetCoachCam2(game, 5);
            game_SetTrngMsg(game, 14);
            game->trng_skip_ok = 1;
            game->trng_stat--;
        }
        break;
    }
}

/*
================
game_Training06

5. The short stroke: at most 5.9 m behind the net, or so low that the coach hits it below 1 m
================
*/
void game_Training06(Game *game)
{
    PLYR *plyr;
    static BOOL trng_input;    // unused
    static int result;

    switch (game->trng_stat) {
    case 0:
        game->shot_mask |= 0xC0;
        game->ai_info[1].level = 8;
        game->score.server = 1;
        game_SetServerAndReturner(game);
        game_TrngSetPlyrPosition(game, 0);
        game->trng_tamadashi = 1;
        game->turn = 1;
        game->trng_stat++;
        game_SetCoachCam(game, 3);
        break;
    case 1:
    case 3:
    case 5:
        game_SetTrngMsg(game, (game->trng_stat - 1) / 2);
        game->trng_stat++;
        break;
    case 2:
    case 4:
    case 6:
        if (game_ChkTrngSkip(game)) {
            if (game->trng_stat == 2) {
                game_SetCoachCam2(game, 8);
            } else if (game->trng_stat == 4) {
                game_SetCoachCam(game, 9);
            }
            if (game->trng_stat == 6) {
                game_SetTrainingDefaultCam(game);
                game_TrngInitShot(game);
            }
            game->trng_stat++;
        }
        break;
    case 7:
        game_TrngTamadashi(game);
        if (game->ball.stat) {
            if (game->ball.wall_reflect) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 11);
                game->trng_stat += 2;
            } else if (game->ball.v.z < 0.0f) {
                Ai_SetAlgNoDirect(&game->ai_info[1], 8, 3);
                game->ai_info[1].hit_time = 999;
                game->plyr[1].hit_time = 9999;
                game->trng_tamadashi = 0;
                game->trng_stat++;
            } else if (game->ball.bound_cnt >= 2) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 11);
                game->trng_stat += 2;
            }
        }
        break;
    case 8:
        plyr = game->plyr;
        if (game->ball.v.z > 0.0f) {
            game->trng_stat += 2;
        } else if (BALL_DEAD(game)) {
            if (game->ball.bound_in) {
                if (plyr->pre_bound_cnt == 0) {
                    game_SetCoachCam(game, cam_num[4]);
                    game_SetTrngMsg(game, 5);
                } else if (plyr->shot_charge_cnt == 0 && plyr->shot_charge_cnt_rec < 10) {
                    game_SetCoachCam(game, cam_num[4]);
                    game_SetTrngMsg(game, 10);
                } else if (MAX(game->plyr[0].shot_charge_cnt, game->plyr[0].shot_charge_cnt_rec) < 10) {
                    game_SetCoachCam(game, cam_num[4]);
                    game_SetTrngMsg(game, 9);
                } else if (plyr->change_volley) {
                    game_SetCoachCam(game, cam_num[4]);
                    game_SetTrngMsg(game, 8);
                } else if (plyr->miss_type == 2) {
                    game_SetCoachCam(game, cam_num[4]);
                    game_SetTrngMsg(game, 4);
                } else if (fabsf(game->ball.drop_p.z) > 5.9f) {
                    game_SetCoachCam(game, cam_num[4]);
                    game_SetTrngMsg(game, 3);
                } else {
                    game_SetCoachCam(game, cam_num[4]);
                    game->trng_skip_ok = 1;
                    game_SetTrngMsg(game, 6);
                }
            } else {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 7);
            }
            game->trng_stat++;
        }
        break;
    case 9:
        if (game_ChkTrngSkip(game)) {
            game_SetTrainingDefaultCam(game);
            game_TrngInitShot(game);
            game->trng_stat -= 2;
        }
        break;
    case 10:
        result = 0;
        plyr = game->plyr;
        if (plyr->pre_bound_cnt == 0) {
            result = 1;
        } else if (plyr->shot_charge_cnt == 0 && plyr->shot_charge_cnt_rec < 10) {
            result = 2;
        } else if (MAX(game->plyr[0].shot_charge_cnt, game->plyr[0].shot_charge_cnt_rec) < 10) {
            result = 3;
        } else if (plyr->change_volley) {
            result = 4;
        } else if (plyr->miss_type == 2) {
            result = 5;
        } else if (fabsf(game->ball.p.y) > 1.0f) {
            result = 6;
        } else {
            result = 7;
        }
        game->plyr[0].stat = 3;
        game->trng_stat++;
        break;
    case 11:
        if (game->ball.bound_cnt >= 2 || game->ball.stat == 5) {
            switch (result) {
            case 1:
                game_SetCoachCam(game, cam_num[4]);
                game_SetTrngMsg(game, 5);
                break;
            case 2:
                game_SetCoachCam(game, cam_num[4]);
                game_SetTrngMsg(game, 10);
                break;
            case 3:
                game_SetCoachCam(game, cam_num[4]);
                game_SetTrngMsg(game, 9);
                break;
            case 4:
                game_SetCoachCam(game, cam_num[4]);
                game_SetTrngMsg(game, 8);
                break;
            case 5:
                game_SetCoachCam(game, cam_num[4]);
                game_SetTrngMsg(game, 4);
                break;
            case 6:
                game_SetCoachCam(game, cam_num[4]);
                game_SetTrngMsg(game, 3);
                break;
            case 7:
                game_SetCoachCam(game, 5);
                game_SetTrngMsg(game, 6);
                if (game->trng_skip_ok) {
                    game->trng_stat -= 2;
                } else {
                    game->trng_stat++;
                }
                break;
            }
            if (result != 7) {
                game->trng_stat -= 2;
            }
        }
        break;
    case 12:
        if (game_ChkTrngSkip(game)) {
            game_SetCoachCam2(game, 0);
            game_SetTrngMsg(game, 12);
            game->trng_skip_ok = 1;
            game->trng_stat -= 3;
        }
        break;
    }
}

/*
================
game_Training07

6. The flat serve (square), the slice serve (cross), then either
================
*/
void game_Training07(Game *game)
{
    switch (game->trng_stat) {
    case 0:
        game->shot_mask |= 0xE0;
        game->score.server = 0;
        game_SetServerAndReturner(game);
        game_TrngSetPlyrPosition(game, 0);
        game->turn = 0;
        game_SetCoachCam(game, 2);
        game_SetTrngMsg(game, 0);
        game->trng_stat++;
        break;
    case 1:
    case 2:
    case 3:
        if (game_ChkTrngSkip(game)) {
            if (game->trng_stat == 1) {
                game_SetCoachCam(game, 1);
            } else if (game->trng_stat == 2) {
                game_SetCoachCam(game, 5);
            }
            if (game->trng_stat == 3) {
                game_ClearTrngMsg(game);
                game_TrngInitService(game);
                game->shot_mask &= ~0xE0;
            } else {
                game_SetTrngMsg(game, game->trng_stat);
            }
            game->trng_stat++;
        }
        break;
    case 4:
        if (BALL_DEAD(game)) {
            game_TrngSetPlyrPosition(game, 0);
            if (game->ball.spin_type) {
                game_SetCoachCam(game, cam_num[2]);
                game_SetTrngMsg(game, 3);
                game->trng_stat++;
            } else if (game->ball.bound_in && !game->ball.let) {
                if (MAX(game->plyr[0].shot_charge_cnt, game->plyr[0].shot_charge_cnt_rec) < 20) {
                    game_SetCoachCam(game, cam_num[0]);
                    game_SetTrngMsg(game, 5);
                    game->trng_stat++;
                } else {
                    game_SetCoachCam(game, cam_num[1]);
                    game_SetTrngMsg(game, 6);
                    game->trng_stat += 8;
                }
            } else {
                game_SetCoachCam(game, cam_num[9]);
                game_SetTrngMsg(game, 4);
                game->trng_stat++;
            }
        }
        break;
    case 5:
        if (game_ChkTrngSkip(game)) {
            game_TrngInitService2(game);
            game_SetTrainingDefaultCam(game);
            game_ClearTrngMsg(game);
            game_TrngInitService(game);
            game->trng_stat--;
        }
        break;
    case 6:
        if (game_ChkTrngSkip(game)) {
            game_TrngInitService2(game);
            game_SetCoachCam2(game, 5);
            game_SetTrngMsg(game, 7);
            game->trng_stat++;
        }
        break;
    case 7:
        if (game_ChkTrngSkip(game)) {
            game_TrngInitService(game);
            game_ClearTrngMsg(game);
            game->trng_stat++;
        }
        break;
    case 8:
        if (BALL_DEAD(game)) {
            game_TrngSetPlyrPosition(game, 0);
            if (game->ball.spin_type != 1) {
                game_SetCoachCam(game, 9);
                game_SetTrngMsg(game, 8);
                game->trng_stat++;
            } else if (game->ball.bound_in && !game->ball.let) {
                if (MAX(game->plyr[0].shot_charge_cnt, game->plyr[0].shot_charge_cnt_rec) < 20) {
                    game_SetCoachCam(game, 8);
                    game_SetTrngMsg(game, 5);
                    game->trng_stat++;
                } else {
                    game_SetCoachCam(game, 1);
                    game_SetTrngMsg(game, 9);
                    game->trng_stat += 4;
                }
            } else {
                game_SetCoachCam(game, 8);
                game_SetTrngMsg(game, 4);
                game->trng_stat++;
            }
        }
        break;
    case 9:
        if (game_ChkTrngSkip(game)) {
            game_ClearTrngMsg(game);
            game_TrngInitService(game);
            game->trng_stat--;
        }
        break;
    case 10:
        if (BALL_DEAD(game)) {
            if (game->ball.bound_in && !game->ball.let) {
                if (MAX(game->plyr[0].shot_charge_cnt, game->plyr[0].shot_charge_cnt_rec) < 20) {
                    game_SetCoachCam(game, 0);
                    game_SetTrngMsg(game, 5);
                } else {
                    game_SetCoachCam(game, 9);
                    game_SetTrngMsg(game, 10);
                    if (!game->trng_skip_ok) {
                        game->trng_stat += 2;
                        break;
                    }
                }
            } else {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 4);
            }
            game->trng_stat++;
        }
        break;
    case 11:
        if (game_ChkTrngSkip(game)) {
            game_ClearTrngMsg(game);
            game_TrngInitService(game);
            game->trng_stat--;
        }
        break;
    case 12:
        if (game_ChkTrngSkip(game)) {
            game_SetCoachCam(game, 9);
            game_SetTrngMsg(game, 11);
            game->trng_skip_ok = 1;
            game->trng_stat--;
        }
        break;
    }
}

/*
================
game_Training08

7. The flat stroke (square), with full power
================
*/
void game_Training08(Game *game)
{
    PLYR *plyr;
    static BOOL trng_input;    // unused
    int msg;

    switch (game->trng_stat) {
    case 0:
        game->score.server = 1;
        game_SetServerAndReturner(game);
        game_TrngSetPlyrPosition(game, 0);
        game->trng_tamadashi = 1;
        game->turn = 1;
        game_SetTrngMsg(game, 0);
        game->trng_stat++;
        game_SetCoachCam(game, 0);
        break;
    case 1:
        if (game_ChkTrngSkip(game)) {
            game_SetCoachCam2(game, 9);
            game_SetTrngMsg(game, 1);
            game->trng_stat++;
        }
        break;
    case 2:
        if (game_ChkTrngSkip(game)) {
            game_SetTrainingDefaultCam(game);
            game_TrngInitShot(game);
            game->trng_stat++;
        }
        break;
    case 3:
        game_TrngTamadashi(game);
        if (game->ball.stat) {
            if (game->ball.wall_reflect) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 2);
                game->trng_stat += 2;
            } else if (game->ball.v.z < 0.0f) {
                game->trng_stat++;
            } else if (game->ball.bound_cnt >= 2) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 2);
                game->trng_stat += 2;
            }
        }
        break;
    case 4:
        plyr = game->plyr;
        if (BALL_DEAD(game)) {
            if (game->ball.spin_type) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                msg = 5;
            } else if (game->ball.bound_in) {
                if (plyr->pre_bound_cnt == 0) {
                    game_SetCoachCam(game, cam_num[rand() % 10]);
                    msg = 7;
                } else if (plyr->change_volley) {
                    game_SetCoachCam(game, cam_num[rand() % 10]);
                    msg = 8;
                } else if (MAX(game->plyr[0].shot_charge_cnt, game->plyr[0].shot_charge_cnt_rec) < 20
                        || plyr->change_volley) {
                    game_SetCoachCam(game, cam_num[rand() % 10]);
                    msg = 4;
                } else if (plyr->miss_type == 2) {
                    game_SetCoachCam(game, cam_num[rand() % 10]);
                    msg = 9;
                } else if (!game->ball.powerful) {
                    if (plyr->hit_p.y <= plyr->save.height * 1.15f * 0.4f) {
                        msg = 3;
                    } else {
                        msg = 8;
                    }
                    game_SetCoachCam(game, cam_num[rand() % 10]);
                } else {
                    game_SetCoachCam(game, 9);
                    if (!game->trng_skip_ok) {
                        game->trng_stat++;
                    }
                    msg = 6;
                }
            } else {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                if (fabsf(game->ball.drop_p.x) > 4.115f) {
                    msg = 11;
                } else {
                    msg = 3;
                }
            }
            game_SetTrngMsg(game, msg);
            game->trng_stat++;
        }
        break;
    case 5:
        if (game_ChkTrngSkip(game)) {
            game_SetTrainingDefaultCam(game);
            game_TrngInitShot(game);
            game->trng_stat -= 2;
        }
        break;
    case 6:
        if (game_ChkTrngSkip(game)) {
            game_SetCoachCam2(game, 8);
            game_SetTrngMsg(game, 10);
            game->trng_skip_ok = 1;
            game->trng_stat--;
        }
        break;
    }
}

/*
================
game_Training09

8. The flat volley (square), with full power
================
*/
void game_Training09(Game *game)
{
    PLYR *plyr;
    static BOOL trng_input;    // unused
    int msg;

    switch (game->trng_stat) {
    case 0:
        game->score.server = 1;
        game_SetServerAndReturner(game);
        game_TrngSetPlyrPosition(game, 0);
        game->trng_tamadashi = 1;
        game->turn = 1;
        game_SetTrngMsg(game, 0);
        game->trng_stat++;
        game_SetCoachCam(game, 6);
        break;
    case 1:
        if (game_ChkTrngSkip(game)) {
            game_SetCoachCam2(game, 5);
            game_SetTrngMsg(game, 1);
            game->trng_stat++;
        }
        break;
    case 2:
        if (game_ChkTrngSkip(game)) {
            game_SetTrainingDefaultCam(game);
            game_TrngInitShot(game);
            game->trng_stat++;
        }
        break;
    case 3:
        game_TrngTamadashi(game);
        if (game->ball.stat) {
            if (game->ball.wall_reflect) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 2);
                game->trng_stat += 2;
            } else if (game->ball.v.z < 0.0f) {
                game->trng_stat++;
            } else if (game->ball.bound_cnt >= 2) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 2);
                game->trng_stat += 2;
            }
        }
        break;
    case 4:
        plyr = game->plyr;
        if (BALL_DEAD(game)) {
            if (game->ball.spin_type) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                msg = 5;
            } else if (plyr->pre_bound_cnt > 0) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                msg = 7;
            } else if (plyr->shot_charge_cnt == 0 && plyr->shot_charge_cnt_rec < 10) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                msg = 4;
            } else if (MAX(game->plyr[0].shot_charge_cnt, game->plyr[0].shot_charge_cnt_rec) < 10 || plyr->change_volley) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                msg = 8;
            } else if (plyr->miss_type == 1) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                msg = 9;
            } else if (!game->ball.powerful) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                msg = 3;
            } else if (game->ball.bound_in) {
                game_SetCoachCam(game, 1);
                if (!game->trng_skip_ok) {
                    game->trng_stat++;
                    msg = 6;
                } else {
                    msg = 11;
                }
            } else {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                if (fabsf(game->ball.drop_p.x) > 4.115f) {
                    msg = 2;
                } else {
                    msg = 3;
                }
            }
            game_SetTrngMsg(game, msg);
            game->trng_stat++;
        }
        break;
    case 5:
        if (game_ChkTrngSkip(game)) {
            game_SetTrainingDefaultCam(game);
            game_TrngInitShot(game);
            game->trng_stat -= 2;
        }
        break;
    case 6:
        if (game_ChkTrngSkip(game)) {
            game_SetCoachCam2(game, 9);
            game_SetTrngMsg(game, 10);
            game->trng_skip_ok = 1;
            game->trng_stat--;
        }
        break;
    }
}

/*
================
game_Training10

9. The drop shot from a volley (cross), with little power
================
*/
void game_Training10(Game *game)
{
    PLYR *plyr;
    static BOOL trng_input;    // unused
    int msg;

    switch (game->trng_stat) {
    case 0:
        game->score.server = 1;
        game_SetServerAndReturner(game);
        game_TrngSetPlyrPosition(game, 0);
        game->trng_tamadashi = 1;
        game->turn = 1;
        game_SetTrngMsg(game, 0);
        game->trng_stat++;
        game_SetCoachCam(game, 4);
        break;
    case 1:
        if (game_ChkTrngSkip(game)) {
            game_SetCoachCam2(game, 8);
            game_SetTrngMsg(game, 1);
            game->trng_stat++;
        }
        break;
    case 2:
        if (game_ChkTrngSkip(game)) {
            game_SetTrainingDefaultCam(game);
            game_TrngInitShot(game);
            game->trng_stat++;
        }
        break;
    case 3:
        game_TrngTamadashi(game);
        if (game->ball.stat) {
            if (game->ball.wall_reflect) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 2);
                game->trng_stat += 2;
            } else if (game->ball.v.z < 0.0f) {
                game->trng_stat++;
            } else if (game->ball.bound_cnt >= 2) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 2);
                game->trng_stat += 2;
            }
        }
        break;
    case 4:
        plyr = game->plyr;
        if (BALL_DEAD(game)) {
            if (game->ball.spin_type != 1) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                if (plyr->change_volley) {
                    msg = 7;
                } else {
                    msg = 4;
                }
            } else if (plyr->pre_bound_cnt > 0) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                msg = 6;
            } else if (MAX(game->plyr[0].shot_charge_cnt, game->plyr[0].shot_charge_cnt_rec) >= 11) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                msg = 3;
            } else if (plyr->miss_type == 1) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                msg = 8;
            } else if (fabsf(game->ball.drop_p.z) > 5.4f) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                msg = 10;
            } else if (game->ball.bound_in) {
                game_SetCoachCam(game, 0);
                if (!game->trng_skip_ok) {
                    game->trng_stat++;
                    msg = 5;
                } else {
                    msg = 12;
                }
            } else {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                if (fabsf(game->ball.drop_p.x) > 4.115f) {
                    msg = 9;
                } else {
                    msg = 2;
                }
            }
            game_SetTrngMsg(game, msg);
            game->trng_stat++;
        }
        break;
    case 5:
        if (game_ChkTrngSkip(game)) {
            game_SetTrainingDefaultCam(game);
            game_TrngInitShot(game);
            game->trng_stat -= 2;
        }
        break;
    case 6:
        if (game_ChkTrngSkip(game)) {
            game_SetCoachCam2(game, 1);
            game_SetTrngMsg(game, 11);
            game->trng_skip_ok = 1;
            game->trng_stat--;
        }
        break;
    }
}

/*
================
game_Training11

10. First strategy: a deep topspin stroke, then a flat shot at the soft return
================
*/
void game_Training11(Game *game)
{
    PLYR *plyr;
    static BOOL trng_input;    // unused
    static int res_msg;
    static int wait;
    int msg;    // unused

    switch (game->trng_stat) {
    case 0:
        game->ai_info[1].level = 1;
        game->score.server = 1;
        game_SetServerAndReturner(game);
        game_TrngSetPlyrPosition(game, 0);
        game->trng_tamadashi = 1;
        game->turn = 1;
        game_SetTrngMsg(game, 0);
        game->trng_stat++;
        game_SetCoachCam(game, 3);
        break;
    case 1:
    case 2:
        if (game_ChkTrngSkip(game)) {
            game_SetCoachCam2(game, 6);
            game_SetTrngMsg(game, game->trng_stat);
            game->trng_stat++;
        }
        break;
    case 3:
        if (game_ChkTrngSkip(game)) {
            game_SetTrainingDefaultCam(game);
            game_TrngInitShot(game);
            game->trng_stat++;
        }
        break;
    case 4:
        game_TrngTamadashi(game);
        if (game->ball.stat) {
            if (game->ball.wall_reflect) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 10);
                game->trng_stat += 2;
            } else if (game->ball.v.z < 0.0f) {
                Ai_SetAlgNoDirect(&game->ai_info[1], 6, 8);
                game->ai_info[1].hit_time = 999;
                game->plyr[1].hit_time = 9999;
                game->trng_tamadashi = 0;
                game->trng_stat++;
            } else if (game->ball.bound_cnt >= 2) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 10);
                game->trng_stat += 2;
            }
        }
        break;
    case 5:
        plyr = game->plyr;
        if (game->ball.v.z < 0.0f) {
            if (plyr->pre_bound_cnt == 0) {
                res_msg = 11;
                wait = 30;
                game->trng_tamadashi = 1;
                game->trng_stat = 245;
                break;
            }
        }
        if (game->ball.bound_cnt > 0 || BALL_DEAD(game)) {
            if (game->ball.spin_type != 2) {
                res_msg = 3;
                wait = 60;
            } else if (game->ball.bound_in) {
                if (plyr->shot_charge_cnt == 0 && plyr->shot_charge_cnt_rec < 20) {
                    res_msg = 8;
                    wait = 60;
                } else if (MAX(game->plyr[0].shot_charge_cnt, game->plyr[0].shot_charge_cnt_rec) < 20
                        || plyr->change_volley) {
                    res_msg = 12;
                    wait = 60;
                    game->trng_tamadashi = 1;
                } else if (plyr->miss_type == 2) {
                    res_msg = 6;
                    wait = 60;
                } else if (fabsf(game->ball.drop_p.z) < 11.885f - 1.5f) {
                    res_msg = 5;
                    wait = 60;
                } else {
                    res_msg = -1;
                    wait = 0;
                }
            } else {
                res_msg = 10;
                wait = 30;
            }
            game->trng_stat = 245;
        }
        break;
    case 245:
        if (--wait < 0) {
            if (res_msg > 0) {
                game_SetCoachCam(game, 9);
                game_SetTrngMsg(game, res_msg);
                game->trng_stat = 6;
            } else {
                game->trng_stat = 7;
            }
        }
        break;
    case 6:
        if (game_ChkTrngSkip(game)) {
            game_TrngInitShot(game);
            game->trng_tamadashi = 1;
            Ai_ClearSwitch(&game->ai_info[1]);
            game->trng_stat -= 2;
        }
        break;
    case 7:
        if (game->ball.wall_reflect) {
            game_SetCoachCam(game, cam_num[rand() % 10]);
            game_SetTrngMsg(game, 10);
            game->trng_stat += 2;
        } else if (game->ball.v.z > 0.0f) {
            game->trng_stat++;
        } else if (game->ball.bound_cnt >= 2) {
            game_SetCoachCam(game, cam_num[rand() % 10]);
            game_SetTrngMsg(game, 10);
            game->trng_stat += 2;
        }
        break;
    case 8:
        if (game->ball.wall_reflect) {
            printf(" Utanakatta1 \n");
            game_SetCoachCam(game, cam_num[rand() % 10]);
            game_SetTrngMsg(game, 10);
            game->trng_stat++;
        } else if (game->ball.v.z < 0.0f) {
            game->trng_stat += 2;
        } else if (game->ball.bound_cnt >= 2) {
            printf(" Utanakatta2 \n");
            game_SetCoachCam(game, cam_num[rand() % 10]);
            game_SetTrngMsg(game, 10);
            game->trng_stat++;
        }
        break;
    case 9:
        if (game_ChkTrngSkip(game)) {
            game_TrngInitShot(game);
            game->trng_tamadashi = 1;
            game->trng_stat -= 5;
        }
        break;
    case 10:
        plyr = game->plyr;
        if (game->ball.v.z < 0.0f) {
            if (plyr->pre_bound_cnt == 0) {
                res_msg = 11;
                wait = 30;
                game->trng_stat = 250;
                break;
            }
        }
        if (game->ball.bound_cnt > 0 || BALL_DEAD(game)) {
            if (game->ball.spin_type) {
                res_msg = 4;
                wait = 30;
            } else if (game->ball.bound_in) {
                if (plyr->shot_charge_cnt == 0 && plyr->shot_charge_cnt_rec < 20) {
                    res_msg = 8;
                    wait = 60;
                } else if (MAX(game->plyr[0].shot_charge_cnt, game->plyr[0].shot_charge_cnt_rec) < 20
                        || plyr->change_volley) {
                    res_msg = 12;
                    wait = 60;
                } else if (plyr->miss_type == 2) {
                    res_msg = 6;
                    wait = 60;
                } else {
                    if (!game->trng_skip_ok) {
                        game->trng_stat++;
                    }
                    res_msg = 9;
                    wait = 60;
                }
            } else {
                res_msg = 10;
                wait = 30;
            }
            game->trng_stat = 250;
        }
        break;
    case 250:
        if (--wait < 0) {
            if (res_msg == 9) {
                game_SetCoachCam(game, cam_num[8]);
            } else {
                game_SetCoachCam(game, cam_num[rand() % 10]);
            }
            game_SetTrngMsg(game, res_msg);
            if (res_msg == 9 && !game->trng_skip_ok) {
                game->trng_stat = 12;
            } else {
                game->trng_stat = 11;
            }
        }
        break;
    case 11:
        if (game_ChkTrngSkip(game)) {
            game_SetTrainingDefaultCam(game);
            game_TrngInitShot(game);
            game->trng_tamadashi = 1;
            game->trng_stat -= 7;
        }
        break;
    case 12:
        if (game_ChkTrngSkip(game)) {
            game_SetCoachCam2(game, 2);
            game_SetTrngMsg(game, 13);
            game->trng_skip_ok = 1;
            game->trng_stat--;
        }
        break;
    }
}

int wait = 0;

/*
================
game_Training12

11. Second strategy: a deep slice as the approach shot, then a flat volley
================
*/
void game_Training12(Game *game)
{
    PLYR *plyr;
    static BOOL trng_input;    // unused
    static int res_msg;
    int msg;    // unused

    switch (game->trng_stat) {
    case 0:
        game->ai_info[1].level = 2;
        game->score.server = 1;
        game_SetServerAndReturner(game);
        game_TrngSetPlyrPosition(game, 0);
        game->trng_tamadashi = 1;
        game->turn = 1;
        game_SetTrngMsg(game, 0);
        game->trng_stat++;
        game_SetCoachCam(game, 8);
        break;
    case 1:
        if (game_ChkTrngSkip(game)) {
            game_SetCoachCam2(game, 2);
            game_SetTrngMsg(game, game->trng_stat);
            game->trng_stat++;
        }
        break;
    case 2:
        if (game_ChkTrngSkip(game)) {
            game_SetCoachCam(game, 3);
            game_SetTrngMsg(game, game->trng_stat);
            game->trng_stat++;
        }
        break;
    case 3:
        if (game_ChkTrngSkip(game)) {
            game_SetTrainingDefaultCam(game);
            game_TrngInitShot(game);
            game->trng_stat++;
        }
        break;
    case 4:
        game_TrngTamadashi(game);
        if (game->ball.stat) {
            if (game->ball.wall_reflect) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 12);
                game->trng_stat += 2;
            } else if (game->ball.v.z < 0.0f) {
                Ai_SetAlgNoDirect(&game->ai_info[1], 6, 8);
                game->ai_info[1].hit_time = 999;
                game->plyr[1].hit_time = 9999;
                game->trng_tamadashi = 0;
                game->trng_stat++;
            } else if (game->ball.bound_cnt >= 2) {
                game_SetCoachCam(game, cam_num[rand() % 10]);
                game_SetTrngMsg(game, 12);
                game->trng_stat += 2;
            }
        }
        break;
    case 5:
        plyr = game->plyr;
        if (game->ball.v.z < 0.0f) {
            if (plyr->pre_bound_cnt == 0) {
                res_msg = 13;
                wait = 30;
                game->trng_tamadashi = 1;
                game->trng_stat = 245;
                break;
            }
        }
        if (game->ball.bound_cnt > 0 || BALL_DEAD(game)) {
            if (game->ball.spin_type != 1) {
                res_msg = 3;
                wait = 15;
            } else if (game->ball.bound_in) {
                if (plyr->shot_charge_cnt == 0 && plyr->shot_charge_cnt_rec < 20) {
                    res_msg = 8;
                    wait = 60;
                } else if (MAX(game->plyr[0].shot_charge_cnt, game->plyr[0].shot_charge_cnt_rec) < 20
                        || plyr->change_volley) {
                    res_msg = 12;
                    wait = 60;
                } else if (fabsf(game->ball.drop_p.z) < 11.885f - 1.5f) {
                    res_msg = 5;
                    wait = 60;
                } else {
                    res_msg = -1;
                    wait = 0;
                }
            } else {
                res_msg = 12;
                wait = 30;
            }
            game->trng_stat = 245;
        }
        break;
    case 245:
        if (--wait < 0) {
            if (res_msg == -1) {
                game->trng_stat = 7;
                break;
            } else {
                game_SetCoachCam(game, 0);
                game_SetTrngMsg(game, res_msg);
                game->trng_stat = 6;
            }
        }
        break;
    case 6:
        if (game_ChkTrngSkip(game)) {
            game_TrngInitShot(game);
            game->trng_tamadashi = 1;
            Ai_ClearSwitch(&game->ai_info[1]);
            game->trng_stat -= 2;
        }
        break;
    case 7:
        if (game->ball.wall_reflect) {
            game_SetCoachCam(game, cam_num[rand() % 10]);
            game_SetTrngMsg(game, 12);
            game->trng_stat += 2;
        } else if (game->ball.v.z > 0.0f) {
            game->trng_stat++;
        } else if (game->ball.bound_cnt >= 2) {
            game_SetCoachCam(game, cam_num[rand() % 10]);
            game_SetTrngMsg(game, 12);
            game->trng_stat += 2;
        }
        break;
    case 8:
        if (game->ball.wall_reflect) {
            game_SetCoachCam(game, cam_num[rand() % 10]);
            game_SetTrngMsg(game, 12);
            game->trng_stat++;
        } else if (game->ball.v.z < 0.0f) {
            game->trng_stat += 2;
        } else if (game->ball.bound_cnt >= 2) {
            game_SetCoachCam(game, cam_num[rand() % 10]);
            game_SetTrngMsg(game, 12);
            game->trng_stat++;
        }
        break;
    case 9:
        if (game_ChkTrngSkip(game)) {
            game_SetTrainingDefaultCam(game);
            game_TrngInitShot(game);
            game->trng_tamadashi = 1;
            game->trng_stat -= 5;
        }
        break;
    case 10:
        plyr = game->plyr;
        if (game->ball.bound_cnt > 0 || BALL_DEAD(game)) {
            if (game->ball.spin_type) {
                res_msg = 4;
                wait = 60;
            } else if (game->ball.bound_in) {
                if (plyr->pre_bound_cnt > 0) {
                    res_msg = 9;
                    wait = 60;
                } else if (plyr->shot_charge_cnt == 0 && plyr->shot_charge_cnt_rec < 10) {
                    res_msg = 8;
                    wait = 60;
                } else if (MAX(game->plyr[0].shot_charge_cnt, game->plyr[0].shot_charge_cnt_rec) < 10
                        || plyr->change_volley) {
                    res_msg = 11;
                    wait = 60;
                } else if (plyr->miss_type == 1) {
                    res_msg = 6;
                    wait = 60;
                } else {
                    res_msg = 10;
                    wait = 60;
                }
            } else {
                res_msg = 12;
                wait = 30;
            }
            game->trng_stat = 250;
        }
        break;
    case 250:
        if (--wait < 0) {
            if (res_msg == 10) {
                game_SetCoachCam(game, 4);
                if (!game->trng_skip_ok) {
                    game->trng_stat = 12;
                } else {
                    game->trng_stat = 11;
                }
            } else {
                game_SetCoachCam(game, 0);
                game->trng_stat = 11;
            }
            game_SetTrngMsg(game, res_msg);
        }
        break;
    case 11:
        if (game_ChkTrngSkip(game)) {
            game_SetTrainingDefaultCam(game);
            game_TrngInitShot(game);
            game->trng_tamadashi = 1;
            game->trng_stat -= 7;
        }
        break;
    case 12:
        if (game_ChkTrngSkip(game)) {
            game_SetCoachCam(game, 8);
            game_SetTrngMsg(game, 14);
            game->trng_skip_ok = 1;
            game->trng_stat--;
        }
        break;
    }
}

/*
================
game_TrainingAi

Runs the coach as a computer player, in the lessons that need a return and only while one is needed
================
*/
void game_TrainingAi(Game *game, int idx)
{
    if (game->trng_tamadashi) {
        return;
    }
    if (game->trng_level == 5) {
        if (game->trng_stat == 8) {
            if (game->plyr[idx].stat != 4) {
                game->plyr[idx].stat = 4;
            }
            Ai_Exec(&game->ai_info[idx]);
        }
    } else if (game->trng_level == 10 || game->trng_level == 11) {
        if (game->trng_stat >= 5) {
            if (game->plyr[idx].stat != 4) {
                game->plyr[idx].stat = 4;
            }
            Ai_Exec(&game->ai_info[idx]);
        }
    }
}

/*
================
game_InitTrainingModeWork

Sets up a singles match of player 9 against the coach, player 7
================
*/
void game_InitTrainingModeWork(Game *game)
{
    int i;

    game->score.plyr_num = game->plyr_num = 2;
    for (i = 0; i < 2; i++) {
        game->plyr[i].team = i;
        game->plyr[i].is_cpu = i;
    }
    game->cpu_num = 1;
    game->plyr_ptn = 0;
    game->is_singles = 1;
    game->score.total_set = 1;
    game->score.set_compo = 0;
    game->plyr[0].chara_no = 9;
    game->plyr[1].chara_no = 7;
    game->cort.type = 10;
    for (i = 0; i < 2; i++) {
        game->plyr[i].save.face = game->plyr[i].chara_no;
    }
    game->trng_stat = 0;
    game->trng_tamadashi = 0;
    game->trng_skip_ok = 0;
    Sound_SetVagParam(1, 21, 2128, 0x3FFF, 0x3FFF);
}

/*
================
game_InitTrainingPlyrPos
================
*/
void game_InitTrainingPlyrPos(Game *game)
{
    SET_VECTOR(&game->plyr[0].p, 0.0f, 0.0f, 11.885f + 1.0f);
    SET_VECTOR(&game->plyr[1].p, 2.0f, 0.0f, -11.885f + 1.0f);
}

/*
================
game_TrainingExec

One frame of training mode
================
*/
void game_TrainingExec(Game *game)
{
    static GameTrngFunc *trng_func_tbl[12] = {
        game_Training01, game_Training02, game_Training03, game_Training04, game_Training05, game_Training06,
        game_Training07, game_Training08, game_Training09, game_Training10, game_Training11, game_Training12
    };

    if (game->trng_stat == 0) {
        MAIN_SetFPS(25);
        game_CamSetCurIdx(game, 4);
        game_ClearTrngMsg(game);
        game->score.point[0] = game->score.point[1] = 0;
        game->shot_mask = 0x610;
        game->plyr[1].footwork = 1.5f;
        game->timer = 0;
    }
    if (game->ball.stat == 3 || game->ball.stat == 4) {
        if (fabsf(game->ball.p.x) > 8.23f * 1.5f || fabsf(game->ball.v.z) + fabsf(game->ball.v.y) < 0.005f) {
            game->ball.stat = 5;
        }
    }
    trng_func_tbl[game->trng_level](game);
    TSK_Exec(8, 1);

    if (game->trng_level == 11 && game->trng_stat == 99) {
        if (game->coach_nrt_timer <= 0 && (IPT_pad[0].btn_e & 0x40)) {
            game_ClearTrngMsg(game);
            game->next_phase = 41;
        }
    } else if (game->trng_skip_ok && (IPT_pad[0].btn_e & 0x10)) {
        Sound_ClearVagRequest();
        game_ClearTrngMsg(game);
        MAIN_SetFPS(50);
        if (game->trng_level == 11) {
            game_SetCoachCam2(game, 1);
            game_SetTrngMsg(game, 15);
            game->trng_stat = 99;
            game->trng_skip_ok = 0;
        } else {
            game->trng_level++;
            game->trng_stat = 0;
            game->trng_skip_ok = 0;
            game->intro_vs_mode = 0;
            game->next_phase = 28;
        }
    }

    if (game->coach_nrt_timer > 0) {
        if (!--game->coach_nrt_timer) {
            game->emotion_anm_no[1] = 291;
        }
    }
}
