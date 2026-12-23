// game_rpl.c -- replays: records every frame of a rally, chooses scenes and cameras, and plays them
//
// rply_anm[plyr_no] and rply_ball are rings of 4800 frames in singles and 2400 in doubles (96 and 48 seconds); a file
// holds the demo's. rply_event has the last eight shots, the newest at 7: when it was hit and came down (hit_t,
// drop_t), and the frame of the ring where its swing starts (rply_top). For a replay with one camera per scene
// (rply_event_mode 2 to 9), game_PrepareRplyEvent writes the scenes over the events, from rply_event_idx on, and
// game_RplSlctCalgA to E choose the cameras: groups A to E of game_cam.c, whose head says what part of the shot each
// group shows. With mode 1 one of the cameras 23 to 28 (game_cm2.c) shows the last shots in one go.
//
// Locals marked "unused" are unused in the original as well: the debug info lists them.

// RULE-EXCEPTION: R25, the original called game_RotateLeftHand without a prototype, and with one argument of the two
// (see game_ReplayAnim). functions.h has one, so the function gets another name while the headers are read
#define game_RotateLeftHand game_RotateLeftHand_with_prototype
#include "common.h"
#undef game_RotateLeftHand

// 0 to 99 by chance: from 31 on, singles have cameras of the groups A to E
int rply_rand = 0;

/*
================
game_SetReplayCalg

Chooses the camera that shows the last shots in one go. Newest events in which nobody hit the ball are left out
================
*/
void game_SetReplayCalg(Game *game)
{
    static RwInt32 rep[2] = { 25, 24 };
    Cam *cam;
    Calg *calg;
    RwInt32 i;
    RwInt32 j;
    RwInt32 num;    // unused
    RwInt32 event_num;
    RwInt32 last_event;
    RwInt32 rply_max;
    RwInt32 nearLine;
    RwInt32 air_shot;
    RwInt32 rnd;
    PLYR *plyr;    // unused
    float x;    // unused
    float z;    // unused

    last_event = 7;
    rply_max = 7;

    air_shot = 0;
    rnd = 0;

    game_CamSetCurIdx(game, 4);
    calg = game->cur_calg;
    cam = calg->cam;
    CAM_SetDefaultFocus(cam);
    CAM_SetNearClip(cam, 1.0f);

    rply_rand = RANDOM() % 100;

    event_num = game->rply_event_num;

    for (i = j = 0; i < 3; i++) {
        if (game->rply_event[last_event - i].hit_t < 0) {
            j++;
        } else {
            break;
        }
    }

    if (event_num - j <= 0) {
        j = event_num - 1;
    }

    if (game->is_singles && rply_rand > 30) {
        if (j > 0) {
            for (i = last_event; i - j >= 0; i--) {
                game->rply_event[i] = game->rply_event[i - j];
            }
            event_num -= j;
            game->rply_event_num = event_num;
        }
    } else {
        air_shot = MAX(0, j);

        for (i = 0; i < 3 && last_event; i++) {
            if (game->rply_event[rply_max - i].hit_t < 0) {
                last_event--;
                event_num--;
            }
        }
        if (last_event < 0) {
            last_event = 0;
        }
        if (event_num < 0) {
            event_num = 0;
        }
    }

    if (air_shot >= 3) {
        calg->next_alg_no = 28;
    } else {
        switch (event_num) {
        case 1:
            calg->next_alg_no = 23;
            break;
        case 2:
            if (game->rply_event_num >= 3) {
                calg->next_alg_no = 28;
            } else {
                calg->next_alg_no = 24;
            }
            break;
        case 4:
            calg->next_alg_no = 26;
            break;
        default:
            nearLine = CORT_IsGiriGiriIn(game->last_drop_p.x, game->last_drop_p.z, 0.2f);
            if (nearLine || air_shot >= 2) {
                calg->next_alg_no = 28;
            } else {
                rnd = rand() % 2;
                calg->next_alg_no = rep[rnd];
            }
            break;
        }
    }

    game->rply_event_mode = 1;
}

/*
================
game_RotateRplyEventBuf

Makes room for a new event at 7
================
*/
void game_RotateRplyEventBuf(Game *game)
{
    int i;

    for (i = 0; i < 7; i++) {
        game->rply_event[i] = game->rply_event[i + 1];
    }
    game->rply_event[i].start = game->rply_event[i].end = 0;
}

/*
================
game_RecordReplayAnim

Records this frame: for each player the animations, the place and the angles, and the ball. Also keeps rply_event: an
event begins with a swing (game_AnmCheckShot returns 1) or the toss, and ends with the swing (2) or the next event
================
*/
void game_RecordReplayAnim(Game *game)
{
    int plyr_no;
    int i;
    int j;
    int cur;
    int buf_num;
    int overwrite;
    GameRplyAnim *rply;
    RhSkinAnimSkin *animskin;
    RHSKINANIMDATA *skinanimdata;
    MagMtx *mtx;    // unused
    MagVec p;    // unused
    unsigned int rx;
    unsigned int ry;
    unsigned int rz;
    short *p16;

    if (game->game_mode == 4) {
        return;
    }
    cur = game->rply_anm_rec_cur;
    for (plyr_no = 0; plyr_no < game->plyr_num; plyr_no++) {
        rply = &game->rply_anm[plyr_no][cur];
        animskin = game->panm[plyr_no].skin[0];
        skinanimdata = animskin->skinanimdata;
        if (!skinanimdata) {
            // nothing under this test in the release; 2001, line 223: the same
        }

        for (i = 0; i < 4; i++) {
            if (!skinanimdata || *skinanimdata->name == '\0') {
                rply->anm_no[i] = -1;
                continue;
            }

            for (j = 0;; j++) {
                if (!PANM_GetAnimName(j)) {
                    j = -1;
                    break;
                } else if (!strcmp(PANM_GetAnimName(j), skinanimdata->name)) {
                    break;
                }
            }
            if (j < 0) {
                rply->anm_no[i] = -1;
            } else {
                rply->anm_no[i] = j;
                rply->time[i] = skinanimdata->skeleton->currentTime;
                rply->weight[i] = skinanimdata->weight;
                rply->speed[i] = skinanimdata->speed;
            }
            skinanimdata = skinanimdata->next;
        }
        rply->p = game->plyr[plyr_no].p;
        rply->rot = game->panm[plyr_no].rot.cur;
        rply->shoulder_rot = game->panm[plyr_no].shot.gap_angle.cur;
        p16 = (short *) &rply->p.y;    // the height is always 0, so its place holds two other numbers
        p16[0] = (int) (game->panm[plyr_no].arm_k * 10000.0f);
        p16[1] = (int) (game->panm[plyr_no].arm_k2 * 10000.0f);
        if (game->rally_time >= 2) {
            if (game->plyr[plyr_no].stat == 1) {
                i = game->toss_up_timer == 1 && game->ball.stat == 0;
            } else {
                i = game_AnmCheckShot(game, plyr_no);
            }
            j = 7;
            if (i == 1) {
                overwrite = 0;
                if (game->rply_event[j].plyr_no == plyr_no) {
                    overwrite = 1;
                } else if (!game->is_singles) {
                    if (game->rply_event[j].plyr_no == game->plyr[plyr_no].pair->no
                            && game->rply_event[j - 1].plyr_no == plyr_no) {
                        overwrite = 1;
                    }
                }
                if (overwrite == 0) {
                    if (game->rply_event[j].end == -1) {
                        game->rply_event[j].end = game->rally_time;
                        game->rply_event_num = MIN(8, game->rply_event_num + 1);
                    }
                    game_RotateRplyEventBuf(game);
                }
                game->rply_event[j].plyr_no = plyr_no;
                game->rply_event[j].start = game->rally_time;
                game->rply_event[j].end = -1;
                game->rply_event[j].rply_top = cur;
                game->rply_event[j].hit_t = -1;
                game->rply_event[j].drop_t = -1;
                game->rply_event[j].calg_no = -1;
                SET_VECTOR(&game->rply_event[j].hit_p, 0.0f, 0.0f, 0.0f);
                SET_VECTOR(&game->rply_event[j].drop_p, 0.0f, 0.0f, 0.0f);
                if (game->rally_time == 0) {
                    // nothing under this test in the release; 2001, line 291: "rally time is 0!!\n"
                }
            } else if (i == 2) {
                if (game->rply_event[j].end == -1) {
                    game->rply_event[j].end = game->rally_time;
                    game->rply_event_num = MIN(8, game->rply_event_num + 1);
                    if (game->rally_time == 1) {
                        // nothing under this test in the release; 2001, line 298: "rally time is 1!!\n"
                    }
                }
            }

            if (game->ball.time == 0) {
                game->rply_event[j].hit_t = game->rally_time;
                game->rply_event[j].hit_p = game->ball.p;
                game->rply_event[j].drop_t = game->rally_time + game->ball.drop_time;
                game->rply_event[j].drop_p = game->ball.drop_p;
            }
        }
    }

    game->rply_ball[cur].p = game->ball.p;

    rx = (int) (game->ball.r.x * 2.0f + 720.0f) % 720;
    ry = (int) (game->ball.r.y * 2.0f + 720.0f) % 720;
    rz = (int) (game->ball.r.z * 2.0f + 720.0f) % 720;
    game->rply_ball[cur].r = (rx << 20) | (ry << 10) | rz;

    buf_num = game->is_singles ? 4800 : 2400;
    game->rply_anm_rec_cur = (cur + 1) % buf_num;
    game->rply_anm_num = MIN(game->rply_anm_num + 1, buf_num);
}

/*
================
game_ReplayAnim

Shows the frame rply_anm_cur and goes on by add_time frames. Animations that run already are only moved on, unless they
are other ones than in the recording
================
*/
void game_ReplayAnim(Game *game, int add_time)
{
    int plyr_no;
    int i;
    int j;
    int cur;
    int lod;
    int same;
    int size;
    int loop;
    int buf_num;
    PANM *panm;
    GameRplyAnim *rply;
    RhSkinAnimSkin *animskin;
    RHSKINANIMDATA *skinanimdata;
    RpSkinSkeleton *ske0;
    RpSkinSkeleton *ske1;
    RpSkinSkeleton *ske2;    // unused
    BOOL first;
    unsigned int rx;
    unsigned int ry;
    unsigned int rz;
    short *p16;
    float t;
    Calg *calg;

    calg = game->cur_calg;

    if (game->timer >= game->rply_anm_num) {
        return;
    }
    first = 0;
    if (game->rewind_flag) {
        game->rewind_flag = 0;
        first = 1;
    } else if (game->demo_flag) {
        if (game->rally_time == 1) {
            first = 1;
        }
    } else if (game->rally_time == game->rply_event[game->rply_event_idx].start + 1) {
        first = 1;
    }
    cur = game->rply_anm_cur;
    for (plyr_no = 0; plyr_no < game->plyr_num; plyr_no++) {
        rply = &game->rply_anm[plyr_no][cur];
        panm = &game->panm[plyr_no];

        lod = 0;
        animskin = panm->skin[lod];

        skinanimdata = animskin->skinanimdata;
        if (first) {
            same = 0;
        } else {
            same = 1;
            for (i = 0; i < 4; i++) {
                j = rply->anm_no[i];

                if (!skinanimdata || *skinanimdata->name == '\0') {
                    if (j >= 0) {
                        same = 0;
                    } else {
                        // nothing under this test in the release; 2001, line 395: the same
                    }
                    break;
                } else if (j < 0) {
                    same = 0;
                    break;
                }

                if (strcmp(skinanimdata->name, PANM_GetAnimName(j))) {
                    same = 0;
                    break;
                }

                skinanimdata = skinanimdata->next;
            }
        }
        if (same) {
            skinanimdata = animskin->skinanimdata;
            for (i = 0; i < 4; i++) {
                if (!skinanimdata || *skinanimdata->name == '\0') {
                    break;
                }

                skinanimdata->weight = rply->weight[i];
                skinanimdata->speed = rply->speed[i];
                skinanimdata = skinanimdata->next;
            }
            if (game->demo_flag) {    // the demo was recorded at 60 Hz
                t = 60.0f;
            } else {
                t = 50.0f;
            }
            RhSkinAnimAddTime(animskin, 1000.0f / t);
        } else {
            skinanimdata = animskin->skinanimdata;

            RhSkinAnimStopAllAnims(animskin);
            for (i = 0; i < 4; i++) {
                j = rply->anm_no[i];
                if (j < 0) {
                    break;
                }

                if (j >= 0 && j < 14) {
                    loop = 1;
                } else {
                    loop = 0;
                }
                RhSkinAnimDirectStartAnim(animskin, PANM_GetAnimName(j), rply->time[i], 1000.0f, rply->speed[i],
                        rply->weight[i], loop, 0);
            }

            skinanimdata = animskin->skinanimdata;
            for (i = 0; i < 4; i++) {
                if (!skinanimdata || *skinanimdata->name == '\0') {
                    break;
                }

                skinanimdata->flag |= 8;
                skinanimdata = skinanimdata->next;
            }
            RhSkinAnimAddTime(animskin, 0.0f);
        }
        if (rply->anm_no[0] < 233 || rply->anm_no[0] >= 242) {
            game_WatchBall(game, &game->plyr[plyr_no], animskin);
        }
        game_MoveHair(game, &game->plyr[plyr_no], animskin);
        game_AnmRplyRotShoulder(game, plyr_no, animskin);
        game_StretchArms(game, plyr_no);
        if ((panm->index >= 112 && panm->index < 120) || (panm->index >= 131 && panm->index < 139)
                || (panm->index >= 150 && panm->index < 154) || (panm->index >= 203 && panm->index < 210)) {
            game_RotateLeftHand(animskin);    // BUG: without its second argument, the sign of the hand
        }

        // the model for the distance gets the same pose
        ske0 = panm->skin[0]->skin->pCurrentSkeleton;
        ske1 = panm->skin[1]->skin->pCurrentSkeleton;
        size = (int) &((RpSkinFrame *) (ske0 + 1))[ske0->numBones] - (int) (ske0 + 1);
        memcpy(ske1 + 1, ske0 + 1, size);
        RpSkinUpdateMatrices(panm->skin[1]->skin);

        game->plyr[plyr_no].pp = game->plyr[plyr_no].p;
        game->plyr[plyr_no].p = rply->p;
        game->plyr[plyr_no].p.y = 0.0f;
        RwV3dSub(&game->plyr[plyr_no].v, &game->plyr[plyr_no].p, &game->plyr[plyr_no].pp);
        panm->rot.cur = rply->rot;
        PANM_SetRotation(panm, panm->rot.cur, 1);
        PANM_SetPosition(panm);
        if (game->demo_flag) {
            game->plyr[plyr_no].end = rply->p.z < 0.0f;
        }
        p16 = (short *) &rply->p.y;
        panm->arm_k = p16[0] / 10000.0f;
        panm->arm_k2 = p16[1] / 10000.0f;
    }
    game->ball.pp = game->ball.p;

    game->ball.p = game->rply_ball[cur].p;

    rz = game->rply_ball[cur].r;
    rx = (rz >> 20) & 0x3FF;
    ry = (rz >> 10) & 0x3FF;
    rz &= 0x3FF;
    game->ball.r.x = UTL_Adj180(rx * 0.5f);
    game->ball.r.y = UTL_Adj180(ry * 0.5f);
    game->ball.r.z = UTL_Adj180(rz * 0.5f);

    RwV3dSub(&game->ball.v, &game->ball.p, &game->ball.pp);
    buf_num = game->is_singles ? 4800 : 2400;
    game->rply_anm_cur = (cur + add_time) % buf_num;
}

/*
================
game_StopReplayAnim

Stops the animations of all players
================
*/
void game_StopReplayAnim(Game *game)
{
    int plyr_no;
    int i;    // unused
    int j;    // unused
    int cur;    // unused
    int lod;    // unused
    PANM *panm;    // unused
    RHSKINANIMDATA *skinanimdata;    // unused

    for (plyr_no = 0; plyr_no < game->plyr_num; plyr_no++) {
        game_AnmStopAtOnce(game, plyr_no);
        game->anm_stop[plyr_no] = 0;
    }
}

/*
================
game_GetAdjRplyIdx

Returns idx brought into the ring
================
*/
int game_GetAdjRplyIdx(Game *game, int idx)
{
    int n;

    n = game->is_singles ? 4800 : 2400;
    if (idx > -999999 && idx < 999999) {
        while (idx < 0) {
            idx += n;
        }
    } else {
        idx = 0;
    }
    return idx % n;
}

/*
================
game_InitRplyEvent

Forgets the recording, at the start of a rally
================
*/
void game_InitRplyEvent(Game *game)
{
    int i;

    game->rply_anm_rec_cur = game->rply_anm_num = 0;
    game->rply_event_idx = 0;
    game->rply_event_num = 0;
    for (i = 0; i < 8; i++) {
        game->rply_event[i].start = game->rply_event[i].end = 0;
        game->rply_event[i].calg_no = -1;
    }
    for (i = 0; i < game->plyr_num; i++) {
        game->anm_stop[i] = 0;
    }
}

/*
================
game_RplSlctCalgA

Makes event idx a scene of src_ev by a camera of group A, from 1 second before the hit
================
*/
void game_RplSlctCalgA(Game *game, int idx, GameEvent *src_ev)
{
    GameEvent *ev;
    static int tbl[6] = { 34, 36, 44, 53, 52, 51 };

    ev = &game->rply_event[idx];
    *ev = *src_ev;
    ev->calg_no = tbl[RANDOM() % 1000 % 6];
    ev->start = ev->hit_t - MAIN_GetFPS();
    ev->end = 99999;    // the camera ends the scene
    ev->rply_top = game_GetAdjRplyIdx(game, src_ev->rply_top + ev->start - src_ev->start);
}

/*
================
game_RplSlctCalgB

The same with group B, from half a second after the hit
================
*/
void game_RplSlctCalgB(Game *game, int idx, GameEvent *src_ev)
{
    GameEvent *ev;
    static int tbl[6] = { 35, 37, 42, 43, 48, 50 };

    ev = &game->rply_event[idx];
    *ev = *src_ev;
    ev->calg_no = tbl[RANDOM() % 1000 % 6];
    ev->start = ev->hit_t + MAIN_GetFPS() / 2;
    ev->end = 99999;    // the camera ends the scene
    ev->rply_top = game_GetAdjRplyIdx(game, src_ev->rply_top + ev->start - src_ev->start);
}

/*
================
game_RplSlctCalgC

The same with group C, from 2 seconds before the hit
================
*/
void game_RplSlctCalgC(Game *game, int idx, GameEvent *src_ev)
{
    GameEvent *ev;
    static int tbl[6] = { 32, 33, 32, 33, 32, 33 };

    ev = &game->rply_event[idx];
    *ev = *src_ev;
    ev->calg_no = tbl[RANDOM() % 1000 % 6];
    ev->start = ev->hit_t - MAIN_GetFPS() * 2;
    ev->end = 99999;    // the camera ends the scene
    ev->rply_top = game_GetAdjRplyIdx(game, src_ev->rply_top + ev->start - src_ev->start);
}

/*
================
game_RplSlctCalgD

The same with group D, from 1 second before the hit
================
*/
void game_RplSlctCalgD(Game *game, int idx, GameEvent *src_ev)
{
    GameEvent *ev;
    static int tbl[5] = { 39, 40, 41, 47, 46 };

    ev = &game->rply_event[idx];
    *ev = *src_ev;
    ev->calg_no = tbl[RANDOM() % 1000 % 5];
    ev->start = ev->hit_t - MAIN_GetFPS();
    ev->end = 99999;    // the camera ends the scene
    ev->rply_top = game_GetAdjRplyIdx(game, src_ev->rply_top + ev->start - src_ev->start);
}

/*
================
game_RplSlctCalgE

The same with group E, from 2 seconds before the hit
================
*/
void game_RplSlctCalgE(Game *game, int idx, GameEvent *src_ev)
{
    GameEvent *ev;
    static int tbl[6] = { 55, 56, 57, 55, 56, 57 };

    ev = &game->rply_event[idx];
    *ev = *src_ev;
    ev->calg_no = tbl[RANDOM() % 1000 % 6];
    ev->start = ev->hit_t - MAIN_GetFPS() * 2;
    ev->end = 99999;    // the camera ends the scene
    ev->rply_top = game_GetAdjRplyIdx(game, src_ev->rply_top + ev->start - src_ev->start);
}

/*
================
game_PrepareRplyEvent

Chooses what the replay shows and by which cameras. Returns -1 if there is nothing to show
================
*/
int game_PrepareRplyEvent(Game *game)
{
    int i;
    int last;
    GameEvent *ev;
    GameEvent tmp_ev;
    GameEvent tmp_ev2;

    last = 7;
    if (game->rply_event[last].end == -1) {
        game->rply_event[last].end = game->rally_time_rec - 30;
        game->rply_event_num = MIN(8, game->rply_event_num + 1);
    }
    if (game->rply_event_num == 0) {
        return -1;
    }
    if (game->rply_event[last].end < game->last_drop_time + 30) {
        game->rply_event[last].end = game->last_drop_time + 30;
    }
    game_SetReplayCalg(game);

    game->rply_event_idx = 8 - game->rply_event_num;

    if (game->rply_event_mode == 1) {
        game->rply_event_idx = 8 - MIN(2, game->rply_event_num);
        game->rply_plyr_no = game->rply_event[last].plyr_no;
    } else {
        game->rply_plyr_no = game->rply_event[game->rply_event_idx].plyr_no;
    }

    if (game->is_singles && rply_rand > 30) {
        if (game->rply_event_num < 3 && game->get_team == game->plyr[game->score.server].team) {
            game->rply_event_mode = 6;
        } else if (game->score_result == 0) {
            game->rply_event_mode = RANDOM() % 1000 > 500 ? 5 : 7;
        } else if (game->score_result == 3) {
            game->rply_event_mode = 2;
        } else {
            game->rply_event_mode = RANDOM() % 2 + 8;
        }
        tmp_ev = game->rply_event[last];
        tmp_ev2 = game->rply_event[last - 1];
        if (game->rply_event_num >= 3) {
            if (tmp_ev.plyr_no == tmp_ev2.plyr_no || tmp_ev.start > tmp_ev2.start) {
                // nothing under this test in the release
            }
        }

        if (tmp_ev.end == 0) {
            // nothing under this test in the release; 2001, line 715: "???\n"
        }
        i = 4;
        switch (game->rply_event_mode) {
        case 2:
            game->rply_event_idx = i;
            game->rply_event_num = 4;
            game_RplSlctCalgA(game, i++, &tmp_ev);
            game_RplSlctCalgA(game, i++, &tmp_ev);
            game_RplSlctCalgA(game, i++, &tmp_ev);
            game_RplSlctCalgB(game, i++, &tmp_ev);
            break;
        case 3:
            game->rply_event_idx = i;
            game->rply_event_num = 4;
            game_RplSlctCalgA(game, i++, &tmp_ev);
            game_RplSlctCalgB(game, i++, &tmp_ev);
            game_RplSlctCalgB(game, i++, &tmp_ev);
            game_RplSlctCalgB(game, i++, &tmp_ev);
            break;
        case 4:
            game->rply_event_idx = i;
            game->rply_event_num = 4;
            game_RplSlctCalgA(game, i++, &tmp_ev);
            game_RplSlctCalgA(game, i++, &tmp_ev);
            game_RplSlctCalgB(game, i++, &tmp_ev);
            game_RplSlctCalgB(game, i++, &tmp_ev);
            break;
        case 5:
            i = last - 1;
            game->rply_event_idx = i;
            game->rply_event_num = 2;
            game_RplSlctCalgA(game, i++, &tmp_ev);
            game_RplSlctCalgB(game, i++, &tmp_ev);
            break;
        case 6:
            game->rply_event_idx = last;
            game->rply_event_num = 1;
            game_RplSlctCalgC(game, last, &tmp_ev);
            break;
        case 7:
            game->rply_event_idx = last;
            game->rply_event_num = 1;
            game_RplSlctCalgD(game, last, &tmp_ev);
            break;
        case 8:
            i = last - 2;
            game->rply_event_idx = i;
            game->rply_event_num = 3;
            game_RplSlctCalgE(game, i++, &tmp_ev2);
            game_RplSlctCalgA(game, i++, &tmp_ev);
            game_RplSlctCalgB(game, i++, &tmp_ev);
            break;
        case 9:
            i = last - 1;
            game->rply_event_idx = i;
            game->rply_event_num = 2;
            game_RplSlctCalgE(game, i++, &tmp_ev);
            game_RplSlctCalgD(game, i++, &tmp_ev);
            break;
        }

        ev = &game->rply_event[game->rply_event_idx];
        game->rply_anm_cur = ev->rply_top;
        game->rally_time = ev->start;
        if (ev->calg_no >= 0) {
            game->calg[4].next_alg_no = ev->calg_no;
        }
    } else {
        ev = &game->rply_event[game->rply_event_idx];
        game->rply_anm_cur = ev->rply_top;
        game->rally_time = ev->start;
    }

    return 0;
}

/*
================
game_ChkRplyCancelByBtn

Returns 1 when a player skips the replay, or the emotions after it, with cross. The emotions can't be skipped for 60
frames after a game or a set, and for 1000 after the match. In mode 10 L1 or R1 must be held as well
================
*/
BOOL game_ChkRplyCancelByBtn(Game *game)
{
    int pad_disable_time;
    int i;
    int j;

    if (game_IsSkipSceneOk()) {
        pad_disable_time = 0;
        if (game->phase == 33) {
            if (game->score_result == 3) {
                pad_disable_time = 1000;
            } else if (game->score_result) {
                pad_disable_time = 60;
            }
        }
        if (game->rply_event_mode == 10) {
            pad_disable_time = 0;
        }
        if (game->timer > pad_disable_time) {
            game_SetGamePad(game);
            j = MAX(1, game->plyr_num - game->cpu_num);
            for (i = 0; i < j; i++) {
                if (IPT_pad[i].btn_e & 0x40) {
                    if (game->rply_event_mode == 10) {
                        if (IPT_pad[i].btn & 0xC) {
                            return 1;
                        }
                    } else {
                        return 1;
                    }
                }
            }
        }
    }
    return 0;
}

/*
================
game_ReplaySaveFile

For the developers: with L1, R1 and cross on the debug pad, writes the rest of the recording to a file on their PC. Only
the first two players are saved
================
*/
int game_ReplaySaveFile(Game *game)
{
    int fd;
    int sz;
    int err;
    void *p;
    static int n;
    static char str[32];

    if (IPT_dbg_pad->btn != 0x4C) {
        return 0;
    }
    if (!(IPT_dbg_pad->btn_e & 0x40)) {
        return 0;
    }
    n = game->rply_anm_num - game->rply_anm_cur;
    if (n <= 0) {
        return -1;
    }
    sprintf(str, "host0:rply%02d.dat", game->rply_file_no);
    if ((fd = sceOpen(str, 0x602)) >= 0) {    // for writing, as a new file
        sz = n * sizeof(GameRplyAnim);
        err = sceWrite(fd, &n, sizeof(n));
        if (err < 0) {
            printf("Replay Save Err (errno = %d)\n", -err);
            return -1;
        }
        p = &game->rply_anm[0][game->rply_anm_cur];
        err = sceWrite(fd, p, sz);
        if (err < 0) {
            printf("Replay Save Err (errno = %d)\n", -err);
            return -1;
        }
        p = &game->rply_anm[1][game->rply_anm_cur];
        err = sceWrite(fd, p, sz);
        if (err < 0) {
            printf("Replay Save Err (errno = %d)\n", -err);
            return -1;
        }
        sz = n * sizeof(GameRplyBall);
        p = &game->rply_ball[game->rply_anm_cur];
        err = sceWrite(fd, p, sz);
        if (err < 0) {
            printf("Replay Save Err (errno = %d)\n", -err);
            return -1;
        }
        sceClose(fd);
        printf("Replay Save (%02d) End...\n", game->rply_file_no);
        game->rply_file_no++;
    } else {
        printf("Save Failed\n");
        return -1;
    }
    return 0;
}

/*
================
game_ReplayLoadFile

Reads such a file into the recording: the demo. Returns 0, or -1 if it failed
================
*/
int game_ReplayLoadFile(Game *game, char *path)
{
    int sz;
    int sz2;
    int buf_num;
    void *p;
    void *fp;
    static int n;
    static char str[32];
    MagVec *pp;    // unused
    int i;    // unused
    unsigned int rx;    // unused
    unsigned int ry;    // unused
    unsigned int rz;    // unused

    if (game->demo_flag) {
        game->rply_file_no = demo_num;
    }

    sprintf(str, "%srply%02d.dat", path, game->rply_file_no);
    Cdrom_SetFixedBufEnableSw(0);
    fp = Cdrom_Fopen(str, "r");
    Cdrom_SetFixedBufEnableSw(1);
    if (fp) {
        sz = sizeof(n);
        sz2 = Cdrom_Fread(&n, sz, 1, fp);
        if (sz2 < sz) {
            printf("Replay Load Err (errno = %d)\n", sz2);
            return -1;
        }
        if (n <= 0) {
            return 0;
        }
        buf_num = game->is_singles ? 4800 : 2400;
        if (game->rply_anm_rec_cur + n > buf_num) {
            return -1;
        }
        sz = n * sizeof(GameRplyAnim);
        p = &game->rply_anm[0][game->rply_anm_rec_cur];
        sz2 = Cdrom_Fread(p, sz, 1, fp);
        if (sz2 < sz) {
            printf("Replay Load Err (errno = %d)\n", sz2);
            return -1;
        }
        p = &game->rply_anm[1][game->rply_anm_rec_cur];
        sz2 = Cdrom_Fread(p, sz, 1, fp);
        if (sz2 < sz) {
            printf("Replay Load Err (errno = %d)\n", sz2);
            return -1;
        }

        sz = n * sizeof(GameRplyBall);
        p = &game->rply_ball[game->rply_anm_rec_cur];
        sz2 = Cdrom_Fread(p, sz, 1, fp);
        if (sz2 < sz) {
            printf("Replay Load Err (errno = %d)\n", sz2);
            return -1;
        }
        Cdrom_Fclose(fp);
        printf("Replay Load (%02d) End...\n", game->rply_file_no);
        game->rply_anm_rec_cur += n;
        game->rply_file_no++;
    } else {
        printf("Load Failed\n");
        return -1;
    }
    return 0;
}

/*
================
game_ReplayMoveCur

Moves the replay by add frames and returns the new place
================
*/
int game_ReplayMoveCur(Game *game, int add)
{
    int n;    // unused

    game->rply_anm_cur = game_GetAdjRplyIdx(game, game->rply_anm_cur + add);
    return game->rply_anm_cur;
}
