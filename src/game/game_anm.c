// game_anm.c -- which animation a player shows, and with it how a shot comes about
//
// From button to racket:
//   1. A button is held while the ball comes: game_lcl.c calls game_SetLockAnim once. The ball's path is known in advance
//      (antcp_ball), so the shot is chosen now: game_SetShotAnim tries the swings from the nearest to the farthest reach and
//      takes the first for which the player can be in place in time (game_AnimCheckMakeShiftMove). A smash is tried first.
//      game_AnimSetShotParam says where to stand. The player then moves there without the stick (plyr->lock).
//   2. Every frame game_GetAnimStatus says what the player should do. It lets the swing begin when the player is in place, or
//      when it is time (game_AnimCheckSwingTime).
//   3. game_AnmStatShot sets the speed of the swing and whether it will hit (shot.hit). A swing that starts late is played
//      faster, up to a limit. Beyond it the racket misses.
//   4. game_AnimCheckRacketHit tells game_lcl.c that the swing counts. The ball leaves in frame hit_time.
// How hard and where the ball goes isn't decided here but by plyr.c, ball.c and the charge in game_lcl.c.
//
// Numbers used throughout:
//   status (first index of game_anm_func_tbl)  0 waiting, 1 moving, 2 on the way to a shot, 3 service, 4 shot, 5 nothing,
//                                              6 emotion
//   direct      0 right, 1 left, 2 forward, 3 back, 4 forward right, 5 back right, 6 forward left, 7 back left
//   move.type   1 step before the service, 2 walk, 3 run, 5 side step or a backward run to a shot
//   shot.type   0 stroke, 1 volley, 2 smash, 3 service
//   shot.hand   0 forehand, 1 backhand
//   shot.level  how far the player has to reach: 0 the ball comes at the body, 1 normal, 2 far, 3 and 4 a lunge
//   shot.height row of the tables, 0 low, then higher. For a smash the kind: 0 dunk, 1 normal, 2 jumping, 3 backhand
// Animations (index of game_anm_param and the tables in game_dat.c):
//   0-13 waiting, 14-15 steps before the service, 16-48 walking, 49-58 running, 59-61 coming to a stop, 62-65, 67 and 68
//   side steps, 66 and 69 running backwards, 70-232 shots (166-195 and 221-230 volleys and smashes), 233-240 services,
//   241 underhand service, 242-243 special shots, 244-245 hit by the ball, 246 and up emotions and others
//   226-230 are the high volleys, 172 and 182 those farthest to the side; 112-119, 131-138, 150-153 and 203-209 the
//   two-handed backhands (guess, from game_RotateLeftHand)
// 1.15 is the scale at which players are drawn, 1.85 the height of the model in metres. Speeds and frames count at 50 Hz.

#include "common.h"

static float sv_mv_ofst[][2] = {
    { 0.0f, 0.05f },
    { 0.0f, 0.05f },
    { 0.0f, 0.05f },
    { 0.0f, 0.05f },
    { 0.5f, 0.1f },
    { 0.0f, 0.05f },
    { 0.0f, -0.05f },
    { 0.0f, 0.0f }
};
static GameAnmFunc *game_anm_func_tbl[8][2] = {
    { game_AnmStatWait, game_AnmIndexWait },
    { game_AnmStatMove, game_AnmIndexMove },
    { game_AnmStatLock, game_AnmIndexLock },
    { game_AnmStatService, game_AnmIndexService },
    { game_AnmStatShot, game_AnmIndexShot },
    { NULL },
    { game_AnmStatEmotion, game_AnmIndexEmotion }
};

/*
================
game_SetPanmPlayInfo

Start, end and speed for the next animation. 0 for start or end takes the animation's own. speed is a factor on its own
speed
================
*/
void game_SetPanmPlayInfo(PANM *panm, int index, float start, float end, float speed)
{
    GameAnimParam *param;

    param = &game_anm_param[index];
    if (start <= 0.0f) {
        start = param->start;
    }
    if (end <= 0.0f) {
        end = param->end;
    }
    speed *= param->speed;

    if (speed <= 0.1f) {
        speed = 0.1f;
    }

    PANM_SetPlayInfo(panm, start, end, speed, 1.0f, 1, 0);
}

/*
================
game_AnmGetRunSpeed

How fast the running animation plays: the root of the player's top speed in that direction. A player that the user has
made is limited by save.skill._point[5]
================
*/
float game_AnmGetRunSpeed(PANM *panm, int direct)
{
    float speed = 1.0f;
    PLYR *plyr;
    float s;
    float f;
    float b;
    float max;

    plyr = panm->plyr;
    s = plyr->footwork * plyr->save.skill.footwork[2].top_speed;
    f = plyr->footwork * plyr->save.skill.footwork[0].top_speed;
    b = plyr->footwork * plyr->save.skill.footwork[1].top_speed * 0.7f;
    if (plyr->chara_no == 16) {
        max = game_GetLevel(plyr->save.skill._point[5]) * 0.1f + 0.7f;
        s = MIN(s, max);
        f = MIN(f, max * 0.9f);
        b = MIN(b, max * 0.8f);
    }
    switch (direct) {
    case 0:
    case 1:
        speed = s;
        break;
    case 2:
        speed = f;
        break;
    case 3:
        speed = b;
        break;
    case 4:
    case 6:
        speed = (s + f) / 2.0f;
        break;
    case 5:
    case 7:
        speed = (s + b) / 2.0f;
        break;
    }

    speed = sqrtf(speed);

    return speed;
}

/*
================
game_AnmCheckShot

1 in the frame in which a shot begins, 2 in the one after it ends, else 0. game_rpl.c cuts the replay there
================
*/
int game_AnmCheckShot(Game *game, int plyr_no)
{
    static int tmp_index[4];
    PANM *panm;
    int value = 0;

    panm = &game->panm[plyr_no];

    if (IS_SHOT_ANIM(panm->index)) {
        if (!IS_SHOT_ANIM(tmp_index[plyr_no])) {
            value = 1;
        }
    } else if (IS_SHOT_ANIM(tmp_index[plyr_no])) {
        value = 2;
    }
    tmp_index[plyr_no] = panm->index;

    return value;
}

/*
================
game_AnmIsKick

1 in the one frame of a running step in which the foot pushes off. game_drw.c lets dust rise there on surface 1
================
*/
int game_AnmIsKick(Game *game, int plyr_no)
{
    PANM *panm;

    panm = &game->panm[plyr_no];

    switch (panm->index) {
    case 49:
        if (panm->cur >= 30.0f) {
            if (panm->move.kick_stat == 0) {
                panm->move.kick_stat = 1;
            } else {
                panm->move.kick_stat = 2;
            }
        } else {
            panm->move.kick_stat = 0;
        }
        break;
    case 51:
    case 52:
        if (panm->cur >= 8.0f) {
            if (panm->move.kick_stat == 0) {
                panm->move.kick_stat = 1;
            } else {
                panm->move.kick_stat = 2;
            }
        } else {
            panm->move.kick_stat = 0;
        }
        break;
    default:
        panm->move.kick_stat = 0;
    }
    if (panm->move.kick_stat == 1) {
        return 1;
    } else {
        return 0;
    }
}

/*
================
game_AnmIsFunbari

1 in the first frame of a shot out of a run, when the player digs in the heels. For dust on surfaces 1 and 2
================
*/
int game_AnmIsFunbari(Game *game, int plyr_no)
{
    PANM *panm;

    panm = &game->panm[plyr_no];

    if (IS_SHOT_ANIM(panm->index)) {
        if (panm->shot.funbari_stat == 0 && panm->move.type == 3) {
            panm->shot.funbari_stat = 1;
        } else {
            panm->shot.funbari_stat = 2;
        }
    } else {
        panm->shot.funbari_stat = 0;
    }

    if (panm->shot.funbari_stat == 1) {
        return 1;
    } else {
        return 0;
    }
}

/*
================
game_AnimIsMove

1 if the stick is pushed far enough to move
================
*/
int game_AnimIsMove(Game *game, int plyr_no)
{
    float x;
    float y;
    float d;

    if (game->plyr[plyr_no].stat == 1 || game->plyr[plyr_no].swing_cnt > 0) {
        // nothing under this test in the release
    }

    x = game->pad[plyr_no].ax;
    y = game->pad[plyr_no].ay;
    d = x * x + y * y;
    d = sqrtf(d);

    if (d > 64.0f) {
        return 1;
    } else {
        return 0;
    }
}

/*
================
game_AnimGetDirect

The direction (x, y) as one of direct_num sectors, seen from the player: y is positive to the back. The result is always
one of the eight at the top of the file, and 2 for a stick at rest
================
*/
int game_AnimGetDirect(Game *game, int plyr_no, int direct_num, float x, float y)
{
    float ang;
    float scale;
    int direct;

    if (fabsf(x) < 0.1f && fabsf(y) < 0.1f) {
        return 2;
    }
    scale = 360.0f / direct_num;
    ang = RAD2DEG(atan2f(y, x)) + 360.0f;
    if (END_SIGN(&game->plyr[plyr_no]) < 0) {
        ang += 180.0f;
    }

    ang = (int) ((scale / 2.0f + ang) / scale) % direct_num;
    ang = ang * 8.0f / direct_num;
    direct = -1;

    if (ang == 0.0f) {
        direct = 0;
    } else if (ang == 1.0f) {
        direct = 5;
    } else if (ang == 2.0f) {
        direct = 3;
    } else if (ang == 3.0f) {
        direct = 7;
    } else if (ang == 4.0f) {
        direct = 1;
    } else if (ang == 5.0f) {
        direct = 6;
    } else if (ang == 6.0f) {
        direct = 2;
    } else if (ang == 7.0f) {
        direct = 4;
    }

    return direct;
}

/*
================
game_AnimGetMoveData

Length of a moving animation and how far it carries this player: turned for the far end, mirrored for a left-hander,
scaled to the player's height
================
*/
GameAnimMoveData game_AnimGetMoveData(PANM *panm, int index)
{
    float scale;
    GameAnimMoveData move_data;

    move_data = game_anm_move_data[index];
    if (panm->plyr->end) {
        Magvec_RotateY(&move_data.moved_pos, &move_data.moved_pos, 180.0f);
    }
    if (panm->plyr->save.lefty) {
        move_data.moved_pos.x = -move_data.moved_pos.x;
    }

    scale = panm->plyr->save.height * 1.15f / 1.85f;
    RwV3dScale(&move_data.moved_pos, &move_data.moved_pos, scale);

    return move_data;
}

/*
================
game_AnimGetShotData

Where shoulder, wrist and racket are at the impact, relative to the player, and the frames of the swing. index is 70 or
more.
Turned, mirrored and scaled like game_AnimGetMoveData
================
*/
GameAnimShotData game_AnimGetShotData(PANM *panm, int index)
{
    float scale;
    GameAnimShotData shot_data;
    MagVec v;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    MagVec dv;    // unused as well
    float len;    // unused as well
    int x_sgn;
    int z_sgn;

    shot_data = game_anm_shot_data[index - 70];

    x_sgn = z_sgn = 1;

    if (panm->plyr->end) {
        x_sgn *= -1;
        z_sgn *= -1;
    }
    if (panm->plyr->save.lefty) {
        x_sgn *= -1;
    }
    shot_data.racket_pos.x *= x_sgn;
    shot_data.racket_pos.z *= z_sgn;
    shot_data.shoulder_pos.x *= x_sgn;
    shot_data.shoulder_pos.z *= z_sgn;
    shot_data.wrist_pos.x *= x_sgn;
    shot_data.wrist_pos.z *= z_sgn;

    scale = panm->plyr->save.height * 1.15f / 1.85f;
    RwV3dScale(&shot_data.impact_pos, &shot_data.impact_pos, scale);
    RwV3dScale(&shot_data.racket_pos, &shot_data.racket_pos, scale);
    RwV3dScale(&shot_data.shoulder_pos, &shot_data.shoulder_pos, scale);
    RwV3dScale(&shot_data.wrist_pos, &shot_data.wrist_pos, scale);

    return shot_data;
}

/*
================
game_AnimGetRotation

The angle from cur to end on the ground, in degrees from -180 to 180
================
*/
float game_AnimGetRotation(Game *game, int plyr_no, MagVec *cur, MagVec *end)
{
    float rot;
    float value;
    MagVec tmp1;
    MagVec tmp2;
    MagVec tmp3;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    MagVec tmp4;    // unused as well
    PLYR *plyr;

    plyr = &game->plyr[plyr_no];

    Magvec_NormalVector(&tmp1, end);
    Magvec_NormalVector(&tmp2, cur);
    rot = RAD2DEG(acosf(tmp1.x * tmp2.x + tmp1.z * tmp2.z));

    value = tmp1.x * tmp2.z - tmp1.z * tmp2.x;

    if (value < 0.0f) {
        rot = -rot;
    }

    return UTL_Adj180(rot);
}

/*
================
game_AnimIsTosUpTime

Always 0. Nothing calls it
================
*/
int game_AnimIsTosUpTime(Game *game, int plyr_no)
{
    return 0;
}

/*
================
game_IsSmash

1 if the ball is high enough for a smash: its top is above one and a half times the player and it drops behind, or it
passes the player above the head. Never for a stroke
================
*/
int game_IsSmash(Game *game, PANM *panm)
{
    PLYR *plyr;
    BALL *ball;
    MagVec bp0;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    float r;    // unused as well
    float h;
    int i;

    plyr = panm->plyr;
    if (panm->shot.type == 0) {
        return 0;
    }
    h = plyr->save.height * 1.15f;
    if (game->ball.top_p.y > h * 1.5f && fabsf(plyr->p.z) < fabsf(game->ball.drop_p.z)) {
        return 1;
    }
    ball = game->antcp_ball;
    for (i = 0; i < game->antcp_time; i++, ball++) {
        if (fabsf(ball->p.z) >= fabsf(panm->plyr->p.z) - 0.3f) {
            break;
        }
    }

    if (ball->p.y >= h) {
        return 1;
    }
    return 0;
}

/*
================
game_AnmChangeStatus

Sets the status from outside. The training modes use it for the player on the other side
================
*/
void game_AnmChangeStatus(Game *game, int plyr_no, int status)
{
    PANM *panm;

    panm = &game->panm[plyr_no];
    panm->status = status;
}

/*
================
game_AnmDummy

Empty. Called when there is no shot although there should be one; probably for a breakpoint
================
*/
void game_AnmDummy(void)
{
    return;
}

/*
================
game_AnimCheckRacketHit

1 once per shot, if the swing will meet the ball. game_lcl.c then starts to count swing_cnt. A swing that began more than
2 frames too late misses
================
*/
int game_AnimCheckRacketHit(Game *game, int plyr_no)
{
    PANM *panm;
    PLYR *plyr;
    int to_hit_time;
    int swing_time;
    int x_ok;
    float k;

    x_ok = 0;

    panm = &game->panm[plyr_no];
    plyr = &game->plyr[plyr_no];
    if (plyr->stat == 3) {
        return 0;
    }
    if (panm->shot.crash) {
        return 0;
    }
    if (panm->shot.hit) {
        if (!IS_SHOT_ANIM(panm->index)) {
            PANM_GetAnimName(panm->index);

            k = 10000.0f;
        } else {
            k = game_anm_param[panm->index].speed * panm->shot.speed;
        }
        to_hit_time = panm->shot.hit_time - game->ball.time;
        swing_time = (int) ((panm->shot.impact_frame - panm->shot.swing_frame) / k);
        swing_time = MAX(3, swing_time);

        if (swing_time - 2 > to_hit_time) {
            panm->shot.hit = 0;
            return 0;
        }

        x_ok = 1;
        panm->shot.hit = 0;
    }
    if (x_ok && panm->status == 4) {
        return 1;
    }

    return 0;
}

/*
================
game_GetForwardIndex

The running animation for a step of PANM_GetMoveStep
================
*/
int game_GetForwardIndex(int step)
{
    int index;

    index = game_anim_index_move_run[2][step];
    return index;
}

/*
================
game_AnimGetMoveStepLock

The running step on the way to a shot. It works out whether another step fits in before the swing, but takes the same one
in every case
================
*/
int game_AnimGetMoveStepLock(Game *game, int plyr_no)
{
    PANM *panm;
    GameAnimMoveData move_data;
    GameAnimShotData shot_data;
    int index;
    int step;
    int tmp_step;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int to_impact_time;

    panm = &game->panm[plyr_no];
    if (panm->shot.index < 70) {
        game_AnmDummy();
        return 0;
    }
    shot_data = game_AnimGetShotData(panm, panm->shot.index);
    step = PANM_GetMoveStep(panm, 2);
    to_impact_time =
            (int) (panm->shot.hit_time - game->ball.time - (shot_data.impact_frame - shot_data.swing_frame)
            / (game_anm_param[panm->shot.index].speed * panm->shot.speed));
    index = game_GetForwardIndex(step);
    move_data = game_AnimGetMoveData(panm, index);

    if (Magvec_GetDistanceXZ(&panm->shot.plyr_pos, &panm->plyr->p) < Magvec_GetSizeVectorXZ(&move_data.moved_pos)) {
        if (move_data.total_frame <= to_impact_time) {
            // nothing under this test in the release
        } else {
            step = PANM_GetMoveStep(panm, 2);
        }
    } else {
        step = PANM_GetMoveStep(panm, 2);
    }
    return step;
}

/*
================
game_AnimCheckSwingTime

Is it time to swing? 0 not yet, 1 now, -n already n frames late. A slowed swing is put back towards normal speed first,
and for a normal shot within reach up to 3 frames are made up by starting later in the animation
================
*/
int game_AnimCheckSwingTime(Game *game, int plyr_no)
{
    int to_hit_time;
    int swing_time;
    float k;
    PANM *panm;
    int d;
    int to_impct;

    panm = &game->panm[plyr_no];
    if (panm->shot.index < 70) {
        game_AnmDummy();
        return 0;
    }
    to_hit_time = panm->shot.hit_time - game->ball.time + 1;
    k = game_anm_param[panm->shot.index].speed * panm->shot.speed;
    to_impct = panm->shot.impact_frame - panm->shot.swing_frame;
    swing_time = (int) (to_impct / k);
    PANM_GetAnimName(panm->shot.index);

    if (to_hit_time <= swing_time || panm->shot.hit_time - game->ball.time < 2) {
        d = swing_time - to_hit_time;
        if (d > 0) {
            if (panm->shot.speed < 1.0f) {
                k = to_hit_time * game_anm_param[panm->shot.index].speed;
                panm->shot.speed = to_impct / k;

                if (panm->shot.speed > 1.0f) {
                    panm->shot.speed = 1.0f;
                }

                k = game_anm_param[panm->shot.index].speed * panm->shot.speed;
                swing_time = (int) (to_impct / k);
                d = swing_time - to_hit_time;
            }
            if (d <= 0) {
                // nothing under this test in the release
            } else if (panm->shot.index != 226 && panm->shot.index != 227 && panm->shot.index != 228
                    && panm->shot.index != 229 && panm->shot.index != 230 && !panm->shot.pickup
                    && panm->shot.level < 2) {
                if (d <= 3.0f / k) {
                    panm->shot.swing_frame = (int) (panm->shot.swing_frame + d * k);

                    d = 0;
                }
            }
        }

        PANM_GetAnimName(panm->shot.index);

        if (d > 0) {
            return -d;
        }
        return 1;
    } else {
        return 0;
    }
}

/*
================
game_CheckStayShot

TRUE if the player can hit without a step: the place for the shot is less than 0.2 m away on the side of the swing, or 0.3
m on the other
================
*/
BOOL game_CheckStayShot(PANM *panm)
{
    float d;
    int to_hit_time;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    d = panm->shot.rest_dist.x * panm->plyr->fore_sgn * HAND_SIGN(panm->plyr)
            * END_SIGN(panm->plyr);
    if (panm->shot.level == 1 && panm->shot.speed < 1.0f) {
        d *= 2.0f;
    }
    if ((d >= 0.0f && d < 0.2f) || (d < 0.0f && d > -0.3f)) {
        if (d > 0.0f) {
            // nothing under this test in the release
        }

        panm->lock.stay = 1;
        return TRUE;
    }
    return FALSE;
}

/*
================
game_AnimCheckShotPos

1 if check_p is close enough to shot_p, the place for the shot, to swing. The tolerance depends on the shot and on how the
player moves: 0.05 to 0.6 m. vec isn't used
================
*/
int game_AnimCheckShotPos(Game *game, int plyr_no, MagVec *check_p, MagVec *shot_p, MagVec *vec)
{
    int value = 0;
    float k;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    float dx;
    float dz;
    PANM *panm;
    float def_spd;
    int to_hit_time;
    int swing_t;
    BOOL at_pos_ok;

    panm = &game->panm[plyr_no];

    at_pos_ok = FALSE;
    def_spd = game_anm_param[panm->shot.index].speed;
    to_hit_time = panm->shot.hit_time - game->ball.time;
    swing_t = (int) ((panm->shot.impact_frame - panm->shot.swing_frame) / (def_spd * panm->shot.speed));

    if (!panm->shot.hit_simulate && panm->shot.hit_time - game->ball.time < 2) {
        dx = 0.5f;
        dz = 0.5f;
    } else if (panm->shot.type == 2) {
        if (panm->shot.index == 186) {
            dx = 0.3f;
            dz = 0.5f;
        } else {
            dx = 0.4f;
            dz = 0.6f;
        }
        at_pos_ok = TRUE;
    } else if (panm->shot.index == 226 || panm->shot.index == 227 || panm->shot.index == 228 || panm->shot.index == 229
            || panm->shot.index == 230) {
        dx = 0.5f;
        dz = 0.5f;
        at_pos_ok = TRUE;
    } else if (panm->shot.pickup) {
        dx = 0.1f;
        dz = 0.3f;
        at_pos_ok = TRUE;
    } else if (panm->status == 2 && panm->index >= 49 && panm->index < 60) {
        dx = 0.4f;
        dz = 0.25f;
        if (panm->shot.level == 1 && panm->shot.speed < 1.0f) {
            dx *= 0.5f;
        }
        at_pos_ok = TRUE;
    } else if (Magvec_GetSizeVectorXZ(&panm->trans.delta) < 0.0001f
            || panm->trans.cur_frame >= panm->trans.total_frame) {
        dx = 0.1f;
        dz = 0.1f;
    } else {
        if (swing_t >= to_hit_time) {
            dx = 0.5f;
            dz = 0.5f;
        } else {
            dx = 0.05f;
            dz = 0.05f;
        }
    }
    if (fabsf(shot_p->z - check_p->z) < dz) {
        if (fabsf(shot_p->x - check_p->x) < dx && fabsf(shot_p->z - check_p->z) < dz) {
            if (at_pos_ok) {
                panm->shot.at_pos = 1;
            }
            return 1;
        } else if (!at_pos_ok) {
            if (game_CheckStayShot(panm)) {
                panm->shot.at_pos = 1;
                return 1;
            }
        }
    }
    return 0;
}

/*
================
game_AnimCheckMakeShiftMoveIndex

Frames to spare if the player goes to the shot with animation index, a side step or a run, and has check_frame frames.
Negative: too late. -1: a side step isn't enough, -9999: it goes the wrong way. 999 works check_frame out here
================
*/
int game_AnimCheckMakeShiftMoveIndex(Game *game, int plyr_no, int index, int check_frame)
{
    int swing_frame;
    int to_impact_frame;
    int move_frame;
    int times;
    int direct;
    float move_v;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    float motion_k;
    float move_dist;
    float rest_dist;
    PANM *panm;
    GameAnimMoveData move_data;
    GameAnimShotData shot_data;
    int i;    // unused as well
    int j;    // unused as well
    float total_s;
    float d;    // unused as well

    total_s = 0.0f;

    panm = &game->panm[plyr_no];
    if (panm->shot.index < 70) {
        game_AnmDummy();
        return 0;
    }
    shot_data = game_AnimGetShotData(panm, panm->shot.index);
    direct = game_AnimGetDirect(game, plyr_no, 8, panm->shot.rest_dist.x, panm->shot.rest_dist.z);
    if (check_frame >= 999.0f) {
        to_impact_frame = panm->shot.hit_time - game->ball.time;
        swing_frame =
                (int) ((shot_data.impact_frame - shot_data.swing_frame)
                / (game_anm_param[panm->shot.index].speed * panm->shot.speed) + 10.0f);
        check_frame = (int) (to_impact_frame - swing_frame / 2.0f);
    }

    move_data = game_AnimGetMoveData(panm, index);

    switch (index) {
    case 69:
        motion_k = 1.5f * 1.2f;
        move_dist = Magvec_GetSizeVector(&move_data.moved_pos);
        rest_dist = Magvec_GetDistanceXZ(&panm->shot.plyr_pos, &panm->plyr->p);
        break;
    case 66:
        motion_k = 1.5f * 1.2f;
        move_dist = Magvec_GetSizeVector(&move_data.moved_pos);
        rest_dist = Magvec_GetDistanceXZ(&panm->shot.plyr_pos, &panm->plyr->p);
        break;
    case 62:
    case 63:
    case 64:
    case 65:
    case 67:
    case 68:
        motion_k = 2.4f;
        move_dist = move_data.moved_pos.x;
        rest_dist = panm->shot.plyr_pos.x - panm->plyr->p.x;
        if (rest_dist * move_dist < 0.0f) {
            return -9999;
        }
        rest_dist = Magvec_GetDistanceXZ(&panm->shot.plyr_pos, &panm->plyr->p);
        break;
    default:
        motion_k = game_AnmGetRunSpeed(panm, direct) * (1.1f * 1.2f);
        move_dist = Magvec_GetSizeVector(&move_data.moved_pos);
        rest_dist = Magvec_GetDistanceXZ(&panm->shot.plyr_pos, &panm->plyr->p);
        break;
    }
    move_dist = Magvec_GetSizeVectorXZ(&move_data.moved_pos);
    PANM_GetAnimName(index);

    if (move_dist + 0.1f < rest_dist) {
        if (index == 62 || index == 63 || index == 64 || index == 65 || index == 67 || index == 68) {
            return -1;
        }
        times = (int) (rest_dist / move_dist);

        move_frame = (int) (move_data.total_frame * times / motion_k);
        rest_dist -= times * move_dist;
        PANM_GetAnimName(index);
    } else {
        move_frame = 0;
    }
    move_frame = (int) (move_frame + move_data.total_frame / motion_k);

    return check_frame - move_frame;
}

/*
================
game_AnimCheckMakeShiftMove

Can the player be in place for the chosen shot in time? Returns the frames to spare, negative if not.
run_mode 0 tries the side steps, 1 runs and adds up the turn and every step. good asks for a reserve of 10 frames, 5 for a
volley.
Also sets the speed of the swing that this assumes
================
*/
int game_AnimCheckMakeShiftMove(Game *game, int plyr_no, int shot_type, int run_mode, int good)
{
    PANM *panm;
    MagVec tmp;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    MagVec tmp3;
    int index;
    int direct;
    int i;
    int j;    // unused as well
    int step;
    int di;
    int to_impact_frame;
    int swing_frame;
    int swing_frame2;
    int check_frame;
    int value;
    int move_frame;
    int prev_index;
    float rest_dist;
    float move_dist;
    float motion_k;
    float d;
    float def_spd;
    float shot_spd;
    float run_def_spd;
    float rot;
    float cmp_z;
    GameAnimMoveData move_data;
    GameAnimShotData shot_data;
    int use_step;

    panm = &game->panm[plyr_no];
    if (panm->shot.index < 70) {
        game_AnmDummy();
        return 0;
    }
    if (run_mode == 0) {
        if (fabsf(panm->shot.rest_dist.z) > 0.3f) {
            return -1;
        }
    }
    shot_data = game_AnimGetShotData(panm, panm->shot.index);
    if (shot_type == 2) {
        run_mode = 1;
    }

    def_spd = game_anm_param[panm->shot.index].speed;
    swing_frame = (int) (shot_data.impact_frame / def_spd);
    to_impact_frame = panm->shot.hit_time - game->ball.time;
    swing_frame2 = 0;
    if (good) {
        shot_spd = shot_type == 0 ? 0.5f : 1.0f;
    } else if (shot_type == 1 && run_mode == 0 && panm->shot.index != 188 && panm->shot.index != 226
            && panm->shot.index != 227 && panm->shot.index != 228 && panm->shot.index != 229 && panm->shot.index != 230
            && panm->shot.level < 2 && !panm->shot.pickup) {
        shot_spd = 1.0f;
    } else if (run_mode) {
        shot_spd = 0.8f;
    } else {
        shot_spd = 1.0f;
    }
    panm->shot.speed = shot_spd;
    if (swing_frame2 == 0.0f) {
        swing_frame2 = (int) ((shot_data.impact_frame - shot_data.swing_frame) / (def_spd * shot_spd) + 0.5f);
    }
    PANM_GetAnimName(panm->shot.index);

    check_frame = to_impact_frame - swing_frame2;
    if (good) {
        check_frame += shot_type == 0 ? -10 : -5;
    }
    direct = game_AnimGetDirect(game, plyr_no, 8, panm->shot.rest_dist.x, panm->shot.rest_dist.z);
    cmp_z = panm->shot.index == 226 || panm->shot.index == 227 || panm->shot.index == 228 || panm->shot.index == 229
            || panm->shot.index == 230 ? 0.3f : 0.1f;
    if (shot_type != 2 && fabsf(panm->shot.rest_dist.z) < cmp_z) {
        if (game_CheckStayShot(panm)) {
            panm->shot.swing_frame2 = to_impact_frame - check_frame;
            return check_frame;
        }
    }
    panm->lock.stay = 0;
    switch (run_mode) {
    case 0:
        rot = fabsf(UTL_Adj180(panm->rot.cur));
        if (rot > 25.0f) {
            check_frame -= (int) (fabsf(rot) / 25.0f);
        }
        move_frame = 0;
        for (i = 0; game_anm_shot_adjust_index[i] != -1; i++) {
            index = game_anm_shot_adjust_index[i];
            move_data = game_AnimGetMoveData(panm, index);
            if (panm->shot.rest_dist.x * move_data.moved_pos.x > 0.0f) {
                value = game_AnimCheckMakeShiftMoveIndex(game, plyr_no, index, check_frame);
                if (value >= 0) {
                    move_frame = check_frame - value;
                    break;
                }
            }
        }
        break;
    case 1:
        check_frame -= 3;
        RwV3dSub(&tmp3, &panm->shot.plyr_pos, &panm->plyr->p);
        rest_dist = Magvec_GetSizeVectorXZ(&tmp3);
        if (panm->index == 49 || panm->index == 50 || panm->index == 51 || panm->index == 52) {
            step = 1;
        } else {
            step = 0;
        }
        move_frame = 0;
        prev_index = panm->index;
        use_step = 0;
        index = 66;

        while (1) {
            cmp_z = fabsf(game->ball.drop_p.z) * 0.5f;
            if (index == 69) {
                index = 66;
            } else if (index != 66) {
                index = game_GetForwardIndex(step);
            }
            move_data = game_AnimGetMoveData(panm, index);
            move_dist = Magvec_GetSizeVectorXZ(&move_data.moved_pos);
            if (panm->shot.type == 2) {
                if (move_frame == 0 && (panm->index < 49 || panm->index >= 53) && fabsf(panm->plyr->p.z) < cmp_z) {
                    index = 69;
                } else if (index == 66 && (tmp3.z * END_SIGN(panm->plyr) < 0.0f
                        || rest_dist >= move_dist)) {
                    index = game_GetForwardIndex(step);
                }
            } else if (index == 66) {
                index = game_GetForwardIndex(step);
            }
            run_def_spd = game_anm_param[index].speed;
            if (index == 66 || index == 69) {
                motion_k = run_def_spd;
            } else {
                motion_k = run_def_spd * game_AnmGetRunSpeed(panm, direct);
            }
            move_data = game_AnimGetMoveData(panm, index);
            move_dist = Magvec_GetSizeVectorXZ(&move_data.moved_pos);
            if ((prev_index == 66 || prev_index == 69) && index != 66 && index != 69) {
                PANM_GetAnimName(index);

                move_frame += 6;
            }
            if (index == 66 || index == 69) {
                use_step = 1;
            }
            if (move_frame == 0) {
                rot = RAD2DEG(atan2f(-tmp3.x, -tmp3.z));
                if (panm->plyr->end) {
                    rot += 180.0f;
                }
                di = (int) (fabsf(UTL_Adj180(rot - panm->rot.cur)) / 25.0f);
                move_frame += di;
                PANM_GetAnimName(index);
            }

            if (rest_dist - 0.2f < move_dist) {
                d = move_data.total_frame / motion_k;
                di = (int) (d + 1.0f);
                di = (int) MAX((float) di, di * MIN(1.0f, rest_dist / move_dist + 1.0f));
                move_frame += di;
                PANM_GetAnimName(index);

                value = check_frame - move_frame;
                if (value < 0) {
                    // nothing under this test in the release
                } else {
                    // nothing under this test in the release; 2001, line 1049: the same
                }
                break;
            } else {
                d = move_data.total_frame / motion_k;
                di = (int) (d + 1.0f);
                move_frame += di;
                PANM_GetAnimName(index);

                rest_dist -= move_dist;
                switch (step) {
                case 0:
                    if (index == 49) {
                        step = 1;
                    } else {
                        step = 2;
                    }
                    break;
                case 1:
                    step = 2;
                    break;
                case 2:
                    step = 1;
                    break;
                case 3:
                case 4:
                    step = 0;
                    break;
                }
            }

            prev_index = index;
        }
    }

    if (value > 0) {
        if (swing_frame - swing_frame2 <= value) {
            value -= swing_frame - swing_frame2;
        } else {
            value = 0;
        }
    }

    if (value >= 0) {
        panm->shot.swing_frame2 = to_impact_frame - check_frame;
        panm->shot.speed = shot_spd;
        panm->lock.front_run = use_step == 0;
    }

    return value;
}

/*
================
game_AnimGetShotIndex

The animation for a shot: by hand, then the special kinds, then type, reach, height, spin and the form that the player has
================
*/
int game_AnimGetShotIndex(PANM *panm, int type, int hand, int height, int level)
{
    int index = -1;
    PLYR *plyr;

    plyr = panm->plyr;

    switch (hand) {
    case 0:
        if (panm->shot.special) {
            index = game_anim_index_shot_special[0];
        } else if (panm->shot.pickup) {
            index = game_anim_index_shot_pickup[0];
        } else if (panm->shot.approach) {
            index = game_anim_index_shot_approach[0][height];
        } else if (panm->shot.lob && type == 0) {
            index = game_anim_index_shot_lob_fore[level][height];
        } else {
            switch (type) {
            case 0:
                switch (level) {
                case 0:
                    index = game_anim_index_shot_fore_0[plyr->save.back_type][plyr->spin_type][height];
                    break;
                case 1:
                    index = game_anim_index_shot_fore_1[plyr->save.fore_type][plyr->spin_type][height];
                    break;
                case 2:
                    index = game_anim_index_shot_fore_2[plyr->save.fore_type][plyr->spin_type][height];
                    break;
                case 3:
                    index = game_anim_index_shot_fore_3[plyr->spin_type][height];
                    break;
                case 4:
                    index = game_anim_index_shot_fore_4[height];
                    break;
                }
                break;
            case 1:
                if (level == 5) {
                    for (;;) {    // stops here: there is no such row
                    }
                }
                index = game_anim_index_shot_volley[0][level][height];
                break;
            case 2:
                index = game_anim_index_shot_smash[height];
                break;
            }
        }
        break;
    case 1:
        if (panm->shot.special) {
            index = game_anim_index_shot_special[1];
        } else if (panm->shot.pickup) {
            index = game_anim_index_shot_pickup[1];
        } else if (panm->shot.approach) {
            index = game_anim_index_shot_approach[1][height];
        } else if (panm->shot.lob && type == 0) {
            index = game_anim_index_shot_lob_back[plyr->save.back_type][level][height];
        } else {
            switch (type) {
            case 0:
                switch (level) {
                case 0:
                    index = game_anim_index_shot_back_0[plyr->save.back_type][plyr->spin_type][height];
                    break;
                case 1:
                    index = game_anim_index_shot_back_1[plyr->save.back_type][plyr->spin_type][height];
                    break;
                case 2:
                    index = game_anim_index_shot_back_2[plyr->save.back_type][plyr->spin_type][height];
                    break;
                case 3:
                    index = game_anim_index_shot_back_3[plyr->save.back_type][plyr->spin_type][height];
                    break;
                case 4:
                    index = game_anim_index_shot_back_4[height];
                    break;
                }
                break;
            case 1:
                index = game_anim_index_shot_volley[1][level][height];
                break;
            case 2:
                index = game_anim_index_shot_smash[height];
                break;
            }
        }
        break;
    case 2:
        for (;;) {    // stops here: "front" has no animations
        }
        break;
    }
    if (index < 0) {
        index = 0;
    }

    return index;
}

/*
================
game_AdjustHitPos

Moves the moment of the hit along the ball's path, so that the ball is as far in front of the player as the racket is in
the animation. Leaves it if that is clearly more than the ball moves in a frame
================
*/
void game_AdjustHitPos(Game *game, PANM *panm, float rct_y, float rct_z, BOOL max_height)
{
    float dz;
    float d;
    float hit_p_z;
    float dy;
    int t;
    MagVec v;
    PLYR *plyr;

    plyr = panm->plyr;
    if (fabsf(plyr->p.z) > fabsf(plyr->ball->drop2_p.z)) {
        return;
    }

    t = panm->shot.hit_time;
    dz = panm->shot.hit_pos.z - plyr->p.z - rct_z;
    if (fabsf(dz) < 0.01f) {
        return;
    }

    if (panm->shot.type == 2) {
        d = 0.1f;
    } else if (panm->shot.special) {
        d = 0.2f;
    } else {
        d = 0.4f;
    }
    if (fabsf(dz) > fabsf(game->antcp_ball[t].v.z) + d) {
        return;
    }

    hit_p_z = panm->shot.hit_pos.z - dz;

    if (fabsf(game->antcp_ball[t].p.z) < fabsf(panm->shot.hit_pos.z)) {
        while (fabsf(game->antcp_ball[t].p.z) < fabsf(hit_p_z)) {
            t++;
        }

        if (t > plyr->ball->drop2_time - 2) {
            return;
        }
    } else {
        while (fabsf(game->antcp_ball[t - 1].p.z) > fabsf(hit_p_z) && t > game->ball.time + 1) {
            t--;
        }

        dy = max_height ? 0.3f : 0.6f;
        if (game->antcp_ball[t].p.y > rct_y + dy) {
            return;
        }
    }

    if (t == panm->shot.hit_time) {
        RwV3dSub(&v, &game->antcp_ball[t].p, &game->antcp_ball[t - 1].p);
    } else {
        RwV3dSub(&v, &game->antcp_ball[t].p, &panm->shot.hit_pos);
    }
    if (fabsf(v.z) > 0.0001f) {
        panm->shot.hit_pos.z -= dz;
        panm->shot.hit_pos.x -= dz * v.x / v.z;
        panm->shot.hit_pos.y -= dz * v.y / v.z;

        panm->shot.hit_time = t;
    }
}

/*
================
game_AnimSetShotParamSub

Takes over a shot and fits it to the ball. arm_k bends the arm and gap_angle turns the shoulder (up to 40 degrees, less
for low and high shots), so that the racket meets the ball. What is left has to be walked: plyr_pos is the place,
rest_dist the way.
adjust_z also moves the moment of the hit
================
*/
void game_AnimSetShotParamSub(Game *game, PANM *panm, int index, int level, int hand, int height, int max_height,
        BOOL adjust_z)
{
    float tmp_angle1;
    float tmp_angle2;
    float tmp_x;
    float tmp_y;
    float tmp_dist;
    GameAnimShotData data;
    PLYR *plyr;
    float min;
    float max;
    float scale;
    float y;
    float sn;
    MagVec hit_p;
    MagVec s2h_v;
    MagVec v;
    MagVec v2;
    MagVec dv;
    MagVec rct;
    float d;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    float k;
    float s2w_len;
    float r;
    float r2;
    float dx;    // unused as well
    float dy;    // unused as well
    float tmp_x_sgn;
    float tmp_y_sgn;
    float gap_angle_sgn;

    plyr = panm->plyr;

    panm->shot.level = level;
    panm->shot.height = height;
    panm->shot.max_height = max_height;
    panm->shot.hand = hand;
    data = game_AnimGetShotData(panm, index);
    if (panm->shot.arm_k != 0.0f) {
        dv = panm->shot.stretch_dv;
        RwV3dAdd(&data.wrist_pos, &data.wrist_pos, &dv);
        RwV3dAdd(&data.racket_pos, &data.racket_pos, &dv);
    }

    panm->shot.index = index;
    panm->shot.swing_frame = data.swing_frame;
    panm->shot.impact_frame = data.impact_frame;

    if (adjust_z) {
        game_AdjustHitPos(game, panm, data.racket_pos.y, data.racket_pos.z, height >= max_height);
    }
    RwV3dSub(&v, &panm->shot.hit_pos, &data.racket_pos);
    RwV3dSub(&dv, &v, &panm->plyr->p);

    RwV3dSub(&s2h_v, &data.wrist_pos, &data.shoulder_pos);

    r2 = Magvec_GetSizeVector(&s2h_v);
    v2.x = v.x + dv.x;
    v2.y = v.y + dv.y;

    r = Magvec_GetSizeVector(&v2);

    if (panm->shot.arm_k == 0.0f) {
        if (fabsf(dv.z) < 0.1f && r2 > 0.1f) {
            // upper arm and forearm of the model in inches, as in game_bne.c
            s2w_len = plyr->save.height * ((10.2068f + 8.3799f) * 0.0254f * 1.15f) / 1.85f;
            k = Magvec_GetSizeVector(&s2h_v) / s2w_len;
            panm->shot.arm_k = k * r / r2;
            panm->shot.arm_k = MIN(1.0f, MAX(0.5f, panm->shot.arm_k));
            RwV3dScale(&v2, &s2h_v, panm->shot.arm_k / k);
            RwV3dSub(&dv, &v2, &s2h_v);
            Magvec_GetDistance(&data.wrist_pos, &data.shoulder_pos);
            Magvec_GetSizeVector(&v2);

            RwV3dAdd(&data.wrist_pos, &data.wrist_pos, &dv);
            RwV3dAdd(&data.racket_pos, &data.racket_pos, &dv);
            panm->shot.stretch_dv = dv;
        } else {
            panm->shot.arm_k = 0.0f;
            SET_VECTOR(&panm->shot.stretch_dv, 0.0f, 0.0f, 0.0f);
        }
    }

    hit_p = panm->shot.hit_pos;
    RwV3dSub(&dv, &data.racket_pos, &data.shoulder_pos);
    tmp_angle1 = -RAD2DEG(atan2f(dv.y, fabsf(dv.x)));
    tmp_angle1 *= SIGN(dv.x);
    tmp_y = hit_p.y - data.shoulder_pos.y;
    tmp_dist = Magvec_GetSizeVectorXY(&dv);
    tmp_dist = MAX(0.001f, tmp_dist);
    sn = MAX(-0.9f, MIN(0.9f, tmp_y / tmp_dist));
    tmp_angle2 = -RAD2DEG(asinf(sn));
    tmp_angle2 *= SIGN(dv.x);
    panm->shot.gap_angle.end = tmp_angle2 - tmp_angle1;

    min = -40.0f;
    max = 40.0f;
    scale = panm->plyr->save.height * 1.15f / 1.85f;
    y = data.racket_pos.y / scale;
    if (index >= 242 && index < 244) {
        min = max = 0.0f;
    } else if (hand == 1) {
        if (y < 0.65f) {
            min = -5.0f;
        } else if (y > 1.4f) {
            max = 10.0f;
        } else if ((index >= 112 && index < 120) || (index >= 131 && index < 139) || (index >= 150 && index < 154)
                || (index >= 203 && index < 210)) {
            min = -15.0f;
            max = 15.0f;
        }
    } else {
        if (y < 0.65f) {
            max = 15.0f;
        } else if (y > 1.4f) {
            min = -15.0f;
        }
    }
    PANM_GetAnimName(index);

    tmp_x_sgn = tmp_y_sgn = gap_angle_sgn = 1.0f;
    if ((data.racket_pos.x - data.shoulder_pos.x) * END_SIGN(plyr) < 0.0f) {
        tmp_x_sgn *= -1.0f;
        tmp_y_sgn *= -1.0f;
    }
    if (plyr->end) {
        tmp_x_sgn *= -1.0f;
        tmp_y_sgn *= -1.0f;
        gap_angle_sgn *= -1.0f;
    }
    if (panm->plyr->save.lefty) {
        gap_angle_sgn *= -1.0f;
    }

    if (gap_angle_sgn > 0.0f) {
        panm->shot.gap_angle.end = MIN(max, MAX(min, panm->shot.gap_angle.end));
    } else {
        panm->shot.gap_angle.end = MIN(-min, MAX(-max, panm->shot.gap_angle.end));
    }
    tmp_angle2 = panm->shot.gap_angle.end + tmp_angle1;
    tmp_x = tmp_dist * cosf(DEG2RAD(tmp_angle2));
    tmp_y = -(sinf(DEG2RAD(tmp_angle2)) * tmp_dist);

    tmp_x *= tmp_x_sgn;
    tmp_y *= tmp_y_sgn;
    panm->shot.gap_angle.end *= gap_angle_sgn;

    panm->shot.gap_angle.cur = 0.0f;
    SET_VECTOR(&rct, data.shoulder_pos.x + tmp_x, data.shoulder_pos.y + tmp_y, data.racket_pos.z);
    if (rct.y - 1.0f > hit_p.y) {
        // nothing under this test in the release
    }

    RwV3dSub(&panm->shot.plyr_pos, &hit_p, &rct);
    panm->shot.plyr_pos.y = 0.0f;
    RwV3dSub(&panm->shot.rest_dist, &panm->shot.plyr_pos, &panm->plyr->p);
}

/*
================
game_AnimSetShotParam

game_AnimSetShotParamSub, and hands the hit to PLYR
================
*/
void game_AnimSetShotParam(Game *game, PANM *panm, int index, int level, int hand, int height, int max_height,
        BOOL adjust_z)
{
    panm->shot.arm_k = 0.0f;
    game_AnimSetShotParamSub(game, panm, index, level, hand, height, max_height, adjust_z);
    if (adjust_z && panm->shot.arm_k != 0.0f && fabsf(panm->shot.rest_dist.z) > 0.01f) {
        // nothing under this test in the release
    }

    panm->plyr->hit_p = panm->shot.hit_pos;
    panm->plyr->hit_time = panm->shot.hit_time;
}

/*
================
game_AnmGetShotHand

Forehand (0) or backhand (1): the one whose racket is closer to the ball's line when it passes. Compares the normal swing
of both
================
*/
int game_AnmGetShotHand(Game *game, int plyr_no, int type)
{
    int i;
    int j;
    int fore;
    int index;
    PLYR *plyr;
    PANM *panm;
    GameAnimShotData data;
    MagVec tmp;
    float tmp_dist;
    float min_dist;

    panm = &game->panm[plyr_no];
    plyr = panm->plyr;

    for (i = 0; i < 2; i++) {
        index = game_AnimGetShotIndex(panm, type, i, 0, 1);
        data = game_AnimGetShotData(panm, index);
        RwV3dAdd(&tmp, &panm->plyr->p, &data.racket_pos);
        for (j = game->ball.time; j < game->antcp_time; j++) {
            if (game->antcp_ball[j].p.z * END_SIGN(panm->plyr) > 0.0f) {
                if (fabs(game->antcp_ball[j].p.z) >= fabs(tmp.z)) {
                    panm->lock.front_run = 0;
                    tmp_dist = fabs(tmp.x - game->antcp_ball[j].p.x);
                    break;
                } else if (fabs(game->ball.drop2_p.z) <= fabs(game->antcp_ball[j + 1].p.z)) {
                    panm->lock.front_run = 1;
                    tmp_dist = fabs(tmp.x - game->antcp_ball[j].p.x);
                    break;
                }
            }
        }

        if (tmp_dist < min_dist || i == 0) {
            min_dist = tmp_dist;
            fore = i;
        }
        if (type != 1 && i == 1) {
            break;
        }
    }

    return fore;
}

/*
================
game_GetMaxHeightLevel

The highest row of the animation tables for this kind of shot and reach
================
*/
int game_GetMaxHeightLevel(PANM *panm, int type, int dist)
{
    int max_height;

    if (type == 1) {
        if (dist == 0) {
            max_height = 4;
        } else if (dist == 1) {
            max_height = 4;
        } else if (dist == 2) {
            max_height = 4;
        } else if (dist == 4) {
            max_height = 0;
        } else {
            max_height = 2;
        }
    } else if (panm->shot.pickup || panm->shot.special) {
        max_height = 0;
    } else if (panm->shot.approach || panm->shot.pass_by_lob) {
        max_height = 1;
    } else if (panm->shot.lob) {
        max_height = 1;
    } else if (dist >= 3) {
        max_height = 1;
    } else {
        max_height = 2;
    }
    return max_height;
}

/*
================
game_AnmGetShotHeight

The height (row of the tables) that fits best when the ball reaches the racket's plane. Sets hit_time and hit_pos
================
*/
int game_AnmGetShotHeight(Game *game, int plyr_no, int type, int fore, int dist_level)
{
    int i;
    int j;
    int index;
    int height;
    int max_height;
    PLYR *plyr;
    PANM *panm;
    GameAnimShotData data;
    MagVec tmp;
    float dy;
    float dy2;
    float min_y;

    panm = &game->panm[plyr_no];
    plyr = panm->plyr;

    max_height = game_GetMaxHeightLevel(panm, type, dist_level);

    for (i = 0; i <= max_height; i++) {
        index = game_AnimGetShotIndex(panm, type, fore, i, dist_level);
        data = game_AnimGetShotData(panm, index);
        RwV3dAdd(&tmp, &panm->plyr->p, &data.racket_pos);
        for (j = game->ball.time; j < game->antcp_time; j++) {
            if (game->antcp_ball[j].p.z * END_SIGN(panm->plyr) <= 0.0f) {
                continue;
            }

            if (fabs(game->antcp_ball[j].p.z) >= fabs(tmp.z)
                    || fabs(game->ball.drop2_p.z) <= fabs(game->antcp_ball[j + 1].p.z)) {
                panm->shot.hit_pos = game->antcp_ball[j].p;
                panm->shot.hit_time = j;
                dy = game->antcp_ball[j].p.y - tmp.y;
                if (i == 1) {
                    dy2 = fabsf(dy < 0.0f ? dy * 1.2f : dy);
                } else {
                    dy2 = fabsf(dy);
                }
                PANM_GetAnimName(index);
                break;
            }
        }

        if (dy2 < min_y || i == 0) {
            min_y = dy2;
            height = i;
        }
    }
    return height;
}

/*
================
game_AnmGetShotHeightY

The other way round: waits for the ball to be at a good height, 0.8 of the player's (0.55 for a backhand of type 1), and
takes that moment. mode 1 to 3 try lower ones. Returns the height, or -1 if the ball is never right
================
*/
int game_AnmGetShotHeightY(Game *game, int plyr_no, int type, int fore, int mode)
{
    int i;
    int j;
    int index;
    int height;
    int max_height;
    int flg_check;
    int level;
    PLYR *plyr;
    PANM *panm;
    GameAnimShotData data;
    MagVec impct;
    MagVec hit_p;
    MagVec *bp;
    MagVec *bv;
    float tmp_y;
    float max_y;
    float min_y;
    float best_height;
    float min_dist_from_net;

    panm = &game->panm[plyr_no];
    plyr = panm->plyr;
    level = 1;

    best_height = panm->plyr->save.height * 1.15f * 0.8f;
    max_height = game_GetMaxHeightLevel(panm, type, 1);
    if (type == 0) {
        if (fore && plyr->save.back_type == 1) {
            best_height = panm->plyr->save.height * 1.15f * 0.55f;
        }
    }
    switch (mode) {
    case 1:
        best_height *= 0.7f;
        break;
    case 2:
        best_height *= 0.3f;
        break;
    case 3:
        best_height *= 0.1f;
        break;
    }
    index = game_AnimGetShotIndex(panm, type, fore, 0, level);
    data = game_AnimGetShotData(panm, index);
    RwV3dAdd(&impct, &panm->plyr->p, &data.racket_pos);

    flg_check = 0;
    max_y = -1.0f;
    min_dist_from_net = type == 1 ? 0.7f : 1.0f;
    for (j = game->ball.time; j < game->antcp_time; j++) {
        bp = &game->antcp_ball[j].p;
        bv = &game->antcp_ball[j].v;
        if (bp->z * END_SIGN(panm->plyr) < min_dist_from_net) {
            continue;
        }

        if (fabsf(bp->z) < fabsf(impct.z) - 5.0f) {
            continue;
        }

        if (type != 1 && fabsf(game->ball.drop_p.z) >= fabsf(bp->z)) {
            continue;
        }
        if (fabsf(bp->z) > fabs(impct.z)) {
            break;
        }
        if (bp->y <= best_height && bp->y + bv->y > best_height) {
            panm->shot.hit_time = j;
            max_y = bp->y;

            flg_check = 1;
        } else if (bv->y < 0.0f && bp->y <= best_height + 0.1f) {
            panm->shot.hit_time = j;

            flg_check = 2;
            break;
        } else if (flg_check != 1 && fabsf(bv->y) < 0.1f && bp->y > max_y && bp->y < best_height) {
            panm->shot.hit_time = j;
            max_y = bp->y;

            flg_check = 3;
        }
    }

    min_y = 9999.0f;
    if (flg_check) {
        hit_p = game->antcp_ball[panm->shot.hit_time].p;
        for (i = 0; i <= max_height; i++) {
            index = game_AnimGetShotIndex(panm, type, fore, i, level);
            data = game_AnimGetShotData(panm, index);
            RwV3dAdd(&impct, &panm->plyr->p, &data.racket_pos);
            tmp_y = fabsf(impct.y - hit_p.y);

            if (tmp_y < min_y && tmp_y < 0.5f) {
                min_y = tmp_y;
                height = i;
            }
        }
    }
    if (min_y == 9999.0f) {
        return -1;
    } else {
        panm->shot.hit_pos = hit_p;
        return height;
    }
}

/*
================
game_CheckSmash

Tries the high shots, best first: dunk (character 3 only), smash, jumping smash, backhand smash and two high volleys.
Returns 0 if the player can be in place for one, and sets the shot
================
*/
int game_CheckSmash(Game *game, PANM *panm, int fore)
{
    int value;
    int dist_min;
    int dist_max;
    int smash_hand;
    int smash_level;
    int flg_break;
    int min_frame;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int index;
    int check_start_time;
    int hit_time;
    int i;
    int j;
    int shot_type;
    int good;
    int tmp_shot_type;
    int tmp_height;
    int tmp_hit_time;
    int tmp_frame;
    int tmp_j;
    GameAnimShotData data;
    MagVec rct;
    MagVec tmp_hit_p;
    MagVec *bp;
    MagVec *bv;
    BALL *ball0;
    BALL *ball;
    BOOL y_ok;
    float k;
    float top_y;
    float min_h;
    float min_dist_from_net;
    PLYR *plyr;
    static char *smash_str[6] = {
        "ダンクスマッシュ", "通常スマッシュ", "ジャンピングスマッシュ",
        "バックハンドスマッシュ", "超々ハイボレー", "超ハイボレー"
    };

    value = 1;
    plyr = panm->plyr;
    if (panm->shot.approach || panm->shot.pickup || panm->shot.special || plyr->lob_shot) {
        return value;
    }
    if (!game_IsSmash(game, panm)) {
        return value;
    }
    tmp_shot_type = panm->shot.type;
    top_y = game->ball.top_p.y;
    min_h = plyr->save.height * 2.5f / 1.85f;
    min_dist_from_net = 0.7f;

    panm->lock.front_run = 1;
    smash_level = 5;

    for (i = 0; i < 6; i++) {
        if (i > smash_level) {
            continue;
        }
        if (i == 0 && panm->plyr->chara_no != 3) {
            continue;
        }

        dist_min = dist_max = 0;
        switch (i) {
        case 0:
            shot_type = 2;
            smash_hand = 0;
            tmp_height = 0;
            break;
        case 1:
            shot_type = 2;
            smash_hand = 0;
            tmp_height = 1;
            break;
        case 2:
            shot_type = 2;
            smash_hand = 0;
            tmp_height = 2;
            break;
        case 3:
            shot_type = 2;
            smash_hand = 0;
            tmp_height = 3;
            break;
        case 4:
            dist_min = 0;
            dist_max = 1;
            shot_type = 1;
            smash_hand = fore;
            tmp_height = 4;
            break;
        case 5:
            dist_min = 0;
            dist_max = 1;
            shot_type = 1;
            smash_hand = fore;
            tmp_height = 3;
            break;
        }

        for (k = dist_min; dist_max >= k; k += 1.0f) {
            index = game_AnimGetShotIndex(panm, shot_type, smash_hand, tmp_height, (int) k);
            data = game_AnimGetShotData(panm, index);
            RwV3dAdd(&rct, &plyr->p, &data.racket_pos);

            hit_time = panm->shot.hit_time;
            check_start_time = 0;
            tmp_j = -1;
            for (j = game->ball.time; j < game->antcp_time; j++) {
                ball = &game->antcp_ball[j];
                bp = &ball->p;
                bv = &ball->v;
                ball0 = &game->antcp_ball[check_start_time];
                if (bp->z * END_SIGN(plyr) < min_dist_from_net) {
                    check_start_time = j;
                } else {
                    if (bv->z * END_SIGN(plyr) < 0.0f) {
                        flg_break = 2;
                        break;
                    }

                    if (ball->bound_cnt >= 2) {
                        flg_break = 2;
                        break;
                    } else if (ball->bound_cnt > 0) {
                        if (!panm->shot.change_volley) {
                            flg_break = 2;
                            break;
                        }
                    }

                    flg_break = 0;

                    switch (i) {
                    case 0:
                    case 1:
                    case 2:
                    case 3:
                        if (ball0->p.y < rct.y && ball0->v.y < 0.0f) {
                            flg_break = 2;
                        } else if (bp->y <= rct.y && (ball - 1)->p.y > rct.y) {
                            flg_break = 1;
                        }
                        break;
                    case 4:
                        if (fabsf((ball - 1)->p.z) < fabsf(rct.z) && fabsf(bp->z) >= fabsf(rct.z)) {
                            if (bp->y - rct.y < 0.3f && bp->y - rct.y > -0.5f) {
                                flg_break = 1;
                            } else {
                                if (bp->y > rct.y) {
                                    panm->shot.pass_by_lob = 1;
                                }
                                flg_break = 2;
                            }
                        }
                        break;
                    case 5:
                        y_ok = FALSE;
                        if (fabs(bp->y - rct.y) < 0.1f) {
                            y_ok = TRUE;
                        } else if ((ball - 1)->p.y > rct.y && bp->y <= rct.y) {
                            y_ok = TRUE;
                        } else if ((ball - 1)->p.y < rct.y && bp->y >= rct.y) {
                            y_ok = TRUE;
                        }
                        if (ball0->bound_cnt == 0 && ball0->v.y > 0.0f) {
                            check_start_time = j;
                        } else if (y_ok) {
                            if (fabsf((ball - 1)->p.z) >= fabsf(rct.z)) {
                                flg_break = 1;
                            } else {
                                tmp_j = j;
                            }
                        }
                        if (!flg_break && fabsf((ball - 1)->p.z) < fabsf(rct.z) && fabsf(bp->z) >= fabsf(rct.z)) {
                            if (bp->y - rct.y < 0.1f && bp->y - rct.y > -0.5f) {
                                flg_break = 1;
                            } else if (tmp_j >= 0) {
                                j = tmp_j;
                                flg_break = 1;
                            }
                            if (flg_break) {
                                // nothing under this test in the release
                            }
                        }
                        break;
                    }

                    if (flg_break) {
                        hit_time = j;
                        if (flg_break == 1) {
                            flg_break = 0;
                        }
                        break;
                    }
                }
            }

            if (flg_break == 2) {
                flg_break = 0;
                continue;
            }
            if (index <= 0) {
                // nothing under this test in the release; 2001, line 1902: "--- 1\n"
            }
            tmp_hit_time = panm->shot.hit_time;
            tmp_hit_p = panm->shot.hit_pos;
            panm->shot.hit_time = hit_time;
            panm->shot.hit_pos = game->antcp_ball[hit_time].p;
            game_AnimSetShotParam(game, panm, index, (int) k, smash_hand, 0, 0, FALSE);
            panm->shot.type = shot_type;

            good = shot_type == 2;
            tmp_frame = game_AnimCheckMakeShiftMove(game, plyr->no, shot_type, 0, good);
            if (tmp_frame >= 0) {
                panm->lock.front_run = 0;
                panm->lock.side_step = 1;
            } else {
                tmp_frame = game_AnimCheckMakeShiftMove(game, plyr->no, shot_type, 1, good);
                if (tmp_frame >= 0) {
                    panm->lock.front_run = 1;
                    panm->lock.side_step = 0;
                }
            }

            panm->shot.hit_pos = tmp_hit_p;
            panm->shot.hit_time = tmp_hit_time;

            if (tmp_frame >= 0) {
                value = 0;
                flg_break = 1;
                break;
            }
        }
        if (flg_break) {
            break;
        }
    }
    if (value == 0) {
        panm->shot.pass_by_lob = 0;
        panm->shot.type = shot_type;
        panm->shot.hit_time = hit_time;
        panm->shot.hit_pos = game->antcp_ball[hit_time].p;
    } else {
        if (!panm->shot.pass_by_lob) {
            // nothing under this test in the release; 2001, line 1950: the same
        }
        panm->shot.type = tmp_shot_type;
    }
    return value;
}

/*
================
game_CheckGood

With 25 frames or more to go: looks for a normal swing with the ball at a good height and time to spare. Returns 0 if
there is one
================
*/
int game_CheckGood(Game *game, PANM *panm, int fore)
{
    PLYR *plyr;
    int i;
    int index;
    int level;
    int value;
    int fore2;
    int height;
    int max_height;
    int tmp_frame;
    GameAnimShotData data;
    MagVec tmp2;

    plyr = panm->plyr;
    if (panm->shot.hit_time < game->ball.time + 25.0f) {
        return 1;
    }
    if (panm->shot.type == 2 || panm->shot.approach || panm->shot.pickup || panm->shot.special) {
        return 1;
    }

    value = 0;
    panm->lock.front_run = 0;
    level = 1;

    fore2 = fore != 2 ? fore : 0;
    for (i = 0; i < 4; i++) {
        value = 0;
        height = game_AnmGetShotHeightY(game, plyr->no, panm->shot.type, fore2, i);
        if (height < 0) {
            value = 1;
            break;
        }

        max_height = game_GetMaxHeightLevel(panm, panm->shot.type, 0);
        index = game_AnimGetShotIndex(panm, panm->shot.type, fore2, height, level);
        data = game_AnimGetShotData(panm, index);
        RwV3dAdd(&tmp2, &panm->plyr->p, &data.racket_pos);

        if (index <= 0) {
            // nothing under this test in the release; 2001, line 1998: "--- 3\n"
        }

        game_AnimSetShotParam(game, panm, index, level, fore2, height, max_height, FALSE);

        tmp_frame = game_AnimCheckMakeShiftMove(game, plyr->no, panm->shot.type, 1, 1);
        if (tmp_frame >= 0) {
            panm->lock.side_step = 0;
            break;
        } else {
            value = 1;
        }
    }

    if (value == 0) {
        plyr->fore_sgn = fore2 == 0 ? 1 : -1;
    }
    return value;
}

/*
================
game_AnmCheckCrash

The ball flies at the player: it gets there within 15 frames of the opponent's hit, without a bounce, lower than the head
and within 0.5 m. Returns 1 and sets the animation of a player who is hit
================
*/
int game_AnmCheckCrash(Game *game, int plyr_no)
{
    PANM *panm;
    PLYR *plyr;
    BALL *ball;
    int j;
    int index;

    panm = &game->panm[plyr_no];
    plyr = panm->plyr;

    ball = &game->antcp_ball[game->ball.time];
    for (j = game->ball.time; j < game->antcp_time; j++, ball++) {
        if (ball->p.z * END_SIGN(panm->plyr) > 0.0f) {
            if (fabs(ball->p.z) >= fabs(plyr->p.z)) {
                break;
            }
        }
    }

    if (j < 15 && ball->bound_cnt == 0 && ball->p.y < plyr->save.height * 1.15f
            && fabsf(plyr->p.x - ball->p.x) < 0.5f) {
        panm->shot.hit_time = j;

        panm->shot.type = 1;
        panm->shot.hit_pos = ball->p;
        if (panm->shot.hit_pos.y > plyr->save.height * 1.15f * 0.7f) {
            index = game_anim_index_crash[0];
        } else {
            index = game_anim_index_crash[1];
        }

        if (index <= 0) {
            // nothing under this test in the release; 2001, line 2054: "--- 12\n"
        }
        game_AnimSetShotParam(game, panm, index, 0, 0, 0, 0, FALSE);
        panm->shot.crash = 1;

        return 1;
    }
    return 0;
}

/*
================
game_SetShotAnim

Chooses the shot of the given type. Returns 0 if the player can reach it.
First a hit on the body, then a smash, then a good swing. After that every reach from near to far, until the player can be
in place in time. If none is, the one with the least delay is set, unless it is 20 frames or more, and the result stays 1
================
*/
int game_SetShotAnim(Game *game, int plyr_no, int type)
{
    int ii;
    int i;
    int j;
    int k;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int smash_hand;    // unused as well
    int tmp_i;
    int tmp_index;
    int tmp_type;    // unused as well
    int tmp_fore;
    int tmp_height;
    int tmp_max_height;
    int value;
    int tmp_frame;
    int min_frame;
    int tmp_hit_time;
    int tmp_flag;    // unused as well
    int tmp_shot_type;
    int org_height;
    int height;
    int max_height;
    int fore;
    int level;    // unused as well
    int dist_level;
    int index;
    int flg_check;    // unused as well
    PLYR *plyr;
    PANM *panm;
    GameAnimShotData data;
    MagVec tmp1;    // unused as well
    MagVec tmp2;
    MagVec tmp_hit_p;
    float best_height;    // unused as well
    float cmp_y;
    float min_dist_from_net;
    BALL *ball;
    static char *fore_str[3] = { "フォア", "バック", "正面" };

    if (game_AnmCheckCrash(game, plyr_no)) {
        return 0;
    }

    panm = &game->panm[plyr_no];
    plyr = panm->plyr;
    panm->shot.type = type;
    tmp_index = -1;
    value = 1;
    panm->lock.front_run = panm->lock.side_step = 0;
    min_dist_from_net = 0.7f;

    tmp_fore = fore = game_AnmGetShotHand(game, plyr_no, type);

    if (panm->shot.pickup || panm->shot.special || panm->shot.pass_by_lob) {
        org_height = 0;
    } else {
        org_height = game_AnmGetShotHeight(game, plyr_no, type, fore, 1);
    }

    if (panm->shot.approach || panm->shot.pickup || panm->shot.special || panm->shot.pass_by_lob) {
        dist_level = 1;
    } else {
        if (!panm->shot.not_back) {
            value = game_CheckSmash(game, panm, fore);
        }
        dist_level = 4;
        if (type == 1) {
            if (fabsf(panm->plyr->p.z) > 6.4f || !game->is_singles) {
                dist_level = 3;
            }
        }
    }

    if (value && !panm->shot.not_back && !panm->shot.pickup && !panm->shot.special && !panm->shot.pass_by_lob) {
        panm->shot.type = type;
        value = game_CheckGood(game, panm, fore);
    }
    if (value) {
        panm->shot.type = type;
        tmp_index = -1;
        min_frame = 9999;
        panm->lock.front_run = 0;

        for (ii = 0; ii <= dist_level; ii++) {
            value = 1;
            i = ii;

            if (i == 1) {
                i = 0;
            } else if (i == 0) {
                i = 1;
            }

            if (panm->shot.pickup || panm->shot.special || panm->shot.pass_by_lob) {
                org_height = 0;
            } else {
                org_height = game_AnmGetShotHeight(game, plyr_no, type, fore, i);
            }
            max_height = game_GetMaxHeightLevel(panm, type, i);
            height = MIN(org_height, max_height);
            index = game_AnimGetShotIndex(panm, type, fore, height, i);
            data = game_AnimGetShotData(panm, index);
            RwV3dAdd(&tmp2, &panm->plyr->p, &data.racket_pos);
            for (j = game->ball.time; j < game->antcp_time; j++) {
                ball = &game->antcp_ball[j];
                if (fabsf(ball->p.z) > panm->plyr->cort->wall.z - 2.5f) {
                    break;
                }

                if (panm->shot.type == 0) {
                    if (ball->bound_cnt == 0) {
                        continue;
                    } else if (panm->shot.pass_by_lob && ball->v.y > 0.0f) {
                        continue;
                    }
                }

                if (ball->p.z * END_SIGN(panm->plyr) > 0.0f
                        && fabsf(ball->p.z - data.racket_pos.z) > min_dist_from_net) {
                    if (fabs(game->ball.drop2_p.z) <= fabs(ball[1].p.z)) {
                        panm->lock.front_run = 1;
                        j--;
                        value = 0;
                        break;
                    }

                    cmp_y = height < max_height ? 0.6f : 0.3f;
                    if (ball->p.y - data.racket_pos.y > cmp_y) {
                        if ((type == 1 && i >= 4) || panm->shot.not_back) {
                            if (fabs(ball->p.z) > fabs(tmp2.z)) {
                                break;
                            }
                        }

                        if (ball->v.y < 0.0f || !ball->bound_cnt) {
                            continue;
                        } else if (fabsf(ball->p.z) > fabsf(tmp2.z)) {
                            for (j--, ball--; j > game->ball.time; j--, ball--) {
                                if (ball->p.y - data.racket_pos.y < cmp_y) {
                                    break;
                                }
                            }

                            value = 0;
                            break;
                        }
                    } else if (fabs(ball->p.z) > fabs(tmp2.z)) {
                        panm->lock.front_run = 0;
                        if ((index == 226 || index == 227 || index == 228 || index == 229 || index == 230)
                                && !panm->shot.not_back) {
                            if (ball->p.y - data.racket_pos.y < -0.2f && ball->v.y < 0.0f) {
                                for (j--, ball--; j > game->ball.time; j--, ball--) {
                                    if (ball->p.y - data.racket_pos.y > -0.2f) {
                                        panm->lock.front_run = 1;
                                        break;
                                    }
                                }
                            }
                        }

                        value = 0;
                        break;
                    }
                } else {
                    panm->lock.front_run = 1;
                }
            }
            panm->shot.hit_pos = game->antcp_ball[j].p;
            panm->shot.hit_time = j;
            if (index <= 0) {
                // nothing under this test in the release; 2001, line 2225: "--- 6\n"
            }

            game_AnimSetShotParam(game, panm, index, i, fore, height, max_height, TRUE);
            tmp_frame = game_AnimCheckMakeShiftMove(game, plyr_no, panm->shot.type, 1, 0);

            if (panm->shot.rest_dist.x * data.racket_pos.x > 0.0f || fabsf(panm->shot.rest_dist.x) < 0.5f
                    || tmp_index < 0) {
                if ((i == dist_level && panm->shot.rest_dist.x * SIGN(data.racket_pos.x) > -1.2f)
                        || tmp_frame > min_frame || tmp_index < 0 || (i == 0 && min_frame == 9999)) {
                    min_frame = tmp_frame;
                    tmp_fore = fore;
                    tmp_index = panm->shot.index;
                    tmp_i = panm->shot.level;
                    tmp_height = panm->shot.height;
                    tmp_max_height = panm->shot.max_height;
                    tmp_hit_time = panm->shot.hit_time;
                    tmp_shot_type = panm->shot.type;
                    tmp_hit_p = panm->shot.hit_pos;
                }
            }
            if (value) {
                continue;
            }
            if (i < dist_level) {
                if (game_AnimCheckMakeShiftMove(game, plyr_no, panm->shot.type, 0, 0) >= 0) {
                    panm->lock.front_run = 0;
                    panm->lock.side_step = 1;
                    break;
                } else if (tmp_frame >= 0) {
                    panm->lock.side_step = 0;
                    break;
                } else if (i < 3) {
                    if (panm->shot.type != 2 && fabsf(panm->shot.rest_dist.z) < 0.1f && game_CheckStayShot(panm)) {
                        SET_VECTOR(&panm->shot.rest_dist, 0.0f, 0.0f, 0.0f);
                        panm->shot.start_time = panm->shot.swing_frame * 0.7f / 50.0f;
                        panm->shot.speed = 1.0f;
                        panm->lock.front_run = 0;
                        panm->lock.side_step = 0;
                        panm->shot.at_pos = 1;
                        break;
                    }

                    value = 1;
                    if (panm->shot.type == 0 && !panm->shot.change_volley) {
                        if (panm->shot.rest_dist.x * SIGN(data.racket_pos.x) < 1.5f
                                && panm->shot.rest_dist.z * END_SIGN(panm->plyr) < 1.0f) {
                            panm->shot.change_volley = 1;
                        }
                    }
                    continue;
                }

                value = 1;
                if (tmp_index <= 0) {
                    // nothing under this test in the release; 2001, line 2293: "--- 9\n"
                }
            } else {
                if (panm->shot.rest_dist.x * data.racket_pos.x > 0.0f || fabsf(panm->shot.rest_dist.x) < 0.5f) {
                    if (game_AnimCheckMakeShiftMove(game, plyr_no, panm->shot.type, 0, 0) >= 0
                            && !panm->lock.front_run) {
                        panm->lock.side_step = 1;
                        break;
                    } else if (tmp_frame >= 0) {
                        panm->lock.side_step = 0;
                        break;
                    } else if (panm->shot.rest_dist.z < 1.0f) {
                        panm->shot.start_time = panm->shot.swing_frame * 0.7f / 50.0f;
                        panm->shot.speed = 1.0f;
                        value = 1;
                    } else {
                        value = 1;
                    }
                } else {
                    value = 1;
                    if (tmp_index <= 0) {
                        // nothing under this test in the release; 2001, line 2320: "--- 10\n"
                    }
                }
            }
        }

        if (value == 0) {
            if (panm->shot.type != 1) {
                panm->shot.change_volley = 0;
            }
        } else if (min_frame >= -19 && tmp_index >= 0) {
            panm->shot.hit_time = tmp_hit_time;
            panm->shot.type = tmp_shot_type;
            panm->shot.hit_pos = tmp_hit_p;
            if (tmp_index <= 0) {
                // nothing under this test in the release; 2001, line 2336: "--- 11\n"
            }
            game_AnimSetShotParam(game, panm, tmp_index, tmp_i, tmp_fore, tmp_height, tmp_max_height, FALSE);
        }
        plyr->fore_sgn = fore == 0 ? 1 : -1;
    }

    return value;
}

/*
================
game_InitPanmShot

Forgets the last shot
================
*/
void game_InitPanmShot(PANM *panm)
{
    panm->lock.wait_time = 0;
    panm->shot.pass_by_lob = 0;
    panm->shot.pickup = 0;
    panm->shot.approach = 0;
    panm->shot.no_replay = 0;
    panm->shot.change_volley = 0;
    panm->shot.speed = 1.0f;
    panm->shot.special = 0;
    panm->shot.crash = 0;
    panm->shot.unable = 0;
    panm->shot.hit = 0;
    panm->shot.hit_simulate = 0;
    panm->shot.at_pos = 0;
    panm->shot.swing_frame2 = 0;
    panm->shot.not_back = 0;
    panm->shot.grunting = 0;
    panm->shot.watch = 0;
}

/*
================
game_SetLockAnim

A player has begun to charge: decides what to do with the ball that comes. game_lcl.c calls it.
A volley if the ball would bounce behind the player, else a stroke. An approach shot with slice and the stick forward,
from more than 2 m behind the bounce. If nothing works: pick up a ball that bounces a second time in front, turn a stroke
into a volley, and for a ball that has passed the special shots. shot.hit_simulate then says that the shot can be reached
================
*/
void game_SetLockAnim(Game *game, int plyr_no)
{
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int j;    // unused as well
    int value;
    int index;    // unused as well
    int direct;
    PLYR *plyr;
    PANM *panm;

    panm = &game->panm[plyr_no];
    plyr = panm->plyr;

    game_InitPanmShot(panm);
    panm->shot.drop = plyr->drop_shot;
    panm->shot.lob = plyr->lob_shot;

    PANM_UpDataPosition(panm);

    direct = game_AnimGetDirect(game, plyr_no, 8, game->pad[plyr_no].ax, game->pad[plyr_no].ay);

    if ((game->ball.p.z - plyr->p.z) * END_SIGN(plyr) > -0.1f) {
        panm->shot.pass_by_lob = 1;
        value = 1;
    } else {
        if (game_AnimIsMove(game, plyr_no) && fabsf(panm->plyr->p.z - game->ball.p.z) > 3.0f
                && fabsf(panm->plyr->p.z) > fabsf(game->ball.drop_p.z) + 2.0f && fabsf(panm->plyr->p.z) < 12.385f
                && (direct == 2 || direct == 4 || direct == 6) && plyr->spin_type == 1) {
            panm->shot.approach = 1;
        }

        if (fabsf(panm->plyr->p.z) < fabsf(game->ball.drop_p.z)) {
            panm->shot.approach = 0;
            value = game_SetShotAnim(game, plyr_no, 1);
            if (value) {
                panm->shot.not_back = 1;

                value = game_SetShotAnim(game, plyr_no, 1);
                panm->shot.not_back = 0;
            }
        } else {
            value = game_SetShotAnim(game, plyr_no, 0);
        }
        if (panm->shot.approach && value) {
            panm->shot.approach = 0;
            value = game_SetShotAnim(game, plyr_no, 0);
        }
    }
    if (value) {
        if (fabsf(panm->plyr->p.z) > fabsf(game->ball.drop2_p.z) - 0.0f && game->game_mode != 5) {
            panm->shot.approach = 0;
            panm->shot.pickup = 1;
            panm->shot.change_volley = 0;
            value = game_SetShotAnim(game, plyr_no, 0);
        } else if (!panm->shot.pass_by_lob) {
            if (panm->shot.type == 0 && panm->shot.change_volley) {
                value = game_SetShotAnim(game, plyr_no, 1);
            }
        } else {
            value = game_SetShotAnim(game, plyr_no, 0);
            if (value) {
                panm->shot.special = 1;
                value = game_SetShotAnim(game, plyr_no, 0);
            }
            panm->shot.change_volley = 0;
        }
    } else if (panm->shot.type == 0) {
        if (fabsf(game->ball.drop_p.z) >= fabsf(panm->shot.hit_pos.z)) {
            game_InitPanmShot(panm);
            value = game_SetShotAnim(game, plyr_no, 1);
        }
    }

    if (value) {
        if (panm->shot.level < 3 && panm->shot.type == 1) {
            panm->shot.speed = 1.2f;
        } else {
            panm->shot.speed = 1.0f;
        }
        panm->shot.start_time = panm->shot.swing_frame * 0.7f / 50.0f;
    } else {
        panm->shot.hit_simulate = 1;
    }
    plyr->shot_type = panm->shot.type;
    plyr->hit_p = panm->shot.hit_pos;
    plyr->hit_time = panm->shot.hit_time;

    panm->flg_trans = 1;
}

/*
================
game_AnmIsPairShot

1 while the partner swings, or in mode 4 one of the other two
================
*/
int game_AnmIsPairShot(Game *game, int plyr_no)
{
    int value;
    PANM *panm;

    panm = &game->panm[plyr_no];

    value = 0;
    if (game->game_mode == 4) {
        if (panm->plyr->no < 3) {
            if (panm->plyr->pair->swing_cnt > 0 || panm->plyr->pair->pair->swing_cnt > 0) {
                value = 1;
            }
        }
    } else if (!game->is_singles) {
        if (panm->plyr->pair) {
            if (panm->plyr->pair->swing_cnt > 0) {
                value = 1;
            }
        }
    }

    return value;
}

/*
================
game_AnmIndexWait

The next animation when the player waits: by the shot that is prepared, else the usual ones. A player who stops running
first slows down
================
*/
int game_AnmIndexWait(Game *game, int plyr_no)
{
    int wait;
    int step;
    int hand;
    int index;
    int direct;
    int set_rot;
    int rot_frame;
    PANM *panm;
    MagVec tmp;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    MagVec tmp1;
    float rot;

    panm = &game->panm[plyr_no];
    hand = panm->plyr->save.lefty;
    set_rot = 0;

    if (game->trng_tamadashi && plyr_no == 1) {
        return 0;
    }

    step = PANM_GetWaitStep(panm, 0);

    switch (panm->plyr->stat) {
    case 0:
        if (game->game_mode && (game->pad[plyr_no].btn_e & 0x200)) {
            index = special_anm[0];
            game->ball.stat = 1;
            game->ball.time = 0;
            return index;
        }
        // fall through
    case 1:
        wait = 7;
        index = game_anim_index_wait[wait][step];
        break;
    case 3:
    case 4:
        if (panm->plyr->lock && panm->status != 3 && !game_AnmIsPairShot(game, plyr_no)) {
            switch (panm->shot.type) {
            case 2:
                if (panm->plyr->fore_sgn == 1) {
                    wait = 5;
                } else {
                    wait = 6;
                }
                break;
            case 1:
                wait = 2;
                break;
            case 0:
                if (panm->plyr->fore_sgn == 1) {
                    wait = 3;
                } else {
                    wait = 4;
                }
                break;
            }
            panm->shot.at_pos = 1;
            if (panm->shot.index >= 0 && panm->shot.hit_simulate) {
                SET_VECTOR(&tmp1, panm->shot.plyr_pos.x, 0.0f, panm->shot.plyr_pos.z);

                PANM_SetTrans(panm, tmp1, 30, 2);
            }
        } else {
            panm->shot.at_pos = 0;
            wait = 0;
        }

        index = game_anim_index_wait[wait][step];
        break;
    case 2:
        if (panm->plyr->lock && panm->status != 3 && !game_AnmIsPairShot(game, plyr_no)) {
            switch (panm->shot.type) {
            case 2:
                if (panm->plyr->fore_sgn == 1) {
                    wait = 5;
                } else {
                    wait = 6;
                }
                break;
            case 1:
                wait = 2;
                break;
            case 0:
                if (panm->plyr->fore_sgn == 1) {
                    wait = 3;
                } else {
                    wait = 4;
                }
                break;
            }
            panm->shot.at_pos = 1;
            index = game_anim_index_wait[wait][step];
        } else {
            panm->shot.at_pos = 0;
            wait = 1;
            index = game_anim_index_wait_return[panm->plyr->save.return_wait_form];
        }
        break;
    }

    if (panm->status == 1 && wait != 7 && panm->plyr->stat != 2 && !panm->move.arrive_net && !panm->move.arrive_wall) {
        if (fabsf(panm->plyr->p.z) > 4.0f
                || (panm->move.direct != 2 && panm->move.direct != 4 && panm->move.direct != 6)) {
            panm->move.step = step = PANM_GetMoveStep(panm, 0);
            switch (panm->move.type) {
            case 2:
                break;
            case 3:
                if (panm->index == 69) {
                    break;
                }
                if ((panm->index >= 104 && panm->index < 112) || (panm->index >= 150 && panm->index < 162)
                        || (panm->index >= 224 && panm->index < 226) || (panm->index >= 242 && panm->index < 244)) {
                    break;
                }

                if (panm->move.direct == 0 || panm->move.direct == 1) {
                    if (panm->plyr->save.lefty) {
                        index = game_anim_index_move_run[(panm->move.direct + 1) % 2][step];
                    } else {
                        index = game_anim_index_move_run[panm->move.direct][step];
                    }
                    PANM_SetBlendTime(panm, 1, 1, 5);
                    set_rot = 1;
                    rot = 0.0f;
                    rot_frame = 5;
                } else {
                    index = game_GetForwardIndex(step);
                    set_rot = 1;
                    rot = game_anim_rotate[panm->move.direct];
                    rot_frame = 10;
                }
                break;
            }
        }
    }
    if (game->game_mode != 3 && game->game_mode != 5) {
        if (panm->status == 1 || panm->status == 2) {
            if (panm->move.type == 3) {
                if (game->ball.bound_cnt >= 2) {
                    if (fabsf(UTL_Adj180(panm->rot.cur - -90.0f)) < 30.0f) {
                        direct = 0;
                        panm->rot.cur = 0.0f;
                    } else if (fabsf(UTL_Adj180(panm->rot.cur - 90.0f)) < 30.0f) {
                        direct = 1;
                        panm->rot.cur = 0.0f;
                    } else {
                        direct = 2;
                    }
                    PANM_SetRotationImm(panm, panm->rot.cur);
                    set_rot = 0;
                    index = game_anim_index_move_run_after[panm->plyr->save.lefty][direct];
                    PANM_GetAnimName(index);

                    PANM_ResetTrans(panm);
                }
            }
        }
    }
    if (set_rot) {
        PANM_SetRotation(panm, rot, rot_frame);
    }
    game_SetPanmPlayInfo(panm, index, 0.0f, 10000.0f, 1.0f);
    PANM_GetAnimName(index);

    return index;
}

/*
================
game_AdjServiceMvRange

Shifts the range for the steps before the service by the form of service (sv_mv_ofst), for either end and hand
================
*/
void game_AdjServiceMvRange(PLYR *plyr, float *sx, float *ex)
{
    float d0;
    float d1;
    float k;

    k = plyr->save.height / 1.95f;
    d0 = sv_mv_ofst[plyr->save.service_form][0] * k;
    d1 = sv_mv_ofst[plyr->save.service_form][1] * k;
    if (plyr->end == 0) {
        if (!plyr->save.lefty) {
            *sx += d0;
            *ex += d1;
        } else {
            *sx -= d1;
            *ex -= d0;
        }
    } else {
        if (!plyr->save.lefty) {
            *sx -= d0;
            *ex -= d1;
        } else {
            *sx += d1;
            *ex += d0;
        }
    }
}

/*
================
game_AnmIndexMove

The next animation when the player moves. The server takes small steps inside the range, the partner at the net walks
until the rally begins, a returner side-steps to the left and right and walks back. In a rally everybody runs
================
*/
int game_AnmIndexMove(Game *game, int plyr_no)
{
    GameAnimMoveData move_data;
    PANM *panm;
    PLYR *plyr;
    int direct;
    int step;
    int index;
    int delta;
    float sx;
    float ex;
    float move_x;
    float width;
    float speed;
    float mac_ofst;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    float d0;    // unused as well
    float d1;    // unused as well

    panm = &game->panm[plyr_no];
    plyr = panm->plyr;

    panm->move.step = step = PANM_GetMoveStep(panm, 1);

    direct = game_AnimGetDirect(game, plyr_no, 8, game->pad[plyr_no].ax, game->pad[plyr_no].ay);

    switch (panm->plyr->stat) {
    case 0:
    case 1:
        width = game->cort.width;
        if ((panm->score->point[0] + panm->score->point[1] + plyr->end) & 1) {
            ex = 0.1f;
            sx = -width / 2.0f + 0.0f;
        } else {
            sx = -0.1f;
            ex = width / 2.0f - 0.0f;
        }
        game_AdjServiceMvRange(plyr, &sx, &ex);

        direct = game_AnimGetDirect(game, plyr_no, 2, game->pad[plyr_no].ax, game->pad[plyr_no].ay);
        if (direct && direct != 1) {
            index = game_AnmIndexWait(game, plyr_no);
        } else {
            index = game_anim_index_move_walk_serve[plyr->save.lefty][direct];

            move_data = game_AnimGetMoveData(panm, index);
            move_x = panm->plyr->p.x + move_data.moved_pos.x;
            if (ex == MIN(ex, move_x) || sx == MAX(sx, move_x)) {
                index = game_AnmIndexWait(game, plyr_no);
            }
        }
        panm->move.type = 1;
        break;
    case 3:
        if (game->plyr[game->score.server].stat == 4) {
            index = game_GetForwardIndex(step);
            PANM_SetRotation(panm, game_anim_rotate[direct], 10);
            panm->move.type = 3;
        } else {
            index = game_anim_index_move_walk[plyr->save.lefty][direct][step];
            panm->move.type = 2;
        }
        break;
    case 2:
        if (panm->plyr->is_cpu) {
            if (game->plyr[game->score.server].stat == 4) {
                index = game_GetForwardIndex(step);
                PANM_SetRotation(panm, game_anim_rotate[direct], 5);
                panm->move.type = 3;
            } else {
                index = game_anim_index_move_walk[plyr->save.lefty][direct][step];
                panm->move.type = 2;
            }
            break;
        } else {
            if (panm->status != 1 || panm->move.type != 3) {
                if (direct == 0 || direct == 1) {
                    index = game_anim_index_move_step[plyr->save.lefty][direct];
                    panm->move.type = 5;
                    break;
                } else if (direct == 3) {
                    index = game_anim_index_move_walk[plyr->save.lefty][direct][step];
                    panm->move.type = 2;
                    break;
                }
            }
        }
        // fall through
    case 4:
        if (direct == 3 && step == 0 && game_IsTurn(game, panm->plyr) && fabsf(panm->plyr->p.z) < 6.4f) {
            index = 69;
        } else {
            index = game_GetForwardIndex(step);
            if (panm->index == 69) {
                PANM_SetRotation(panm, game_anim_rotate[direct], 12);
            } else {
                PANM_SetRotation(panm, game_anim_rotate[direct], 10);
            }
        }
        panm->move.type = 3;
        break;
    }

    switch (step) {
    case 1:
    case 2:
        if (panm->move.direct != direct || panm->move.type == 2) {
            // nothing under this test in the release
        }
        break;
    }

    if (panm->move.type == 2) {
        PANM_SetBlendTime(panm, 20, 20, 5);
    } else if (panm->move.type == 1) {
        PANM_SetBlendTime(panm, 0, 0, 0);
    }
    if (panm->status == 4) {
        PANM_SetBlendTime(panm, 20, 20, 8);
    }

    if (panm->move.type == 3 && index != 66 && index != 69) {
        speed = game_AnmGetRunSpeed(panm, direct);
        delta = abs(game_anim_rotate[direct] - game_anim_rotate[panm->move.direct]);
    } else {
        speed = 1.0f;
    }

    game_SetPanmPlayInfo(panm, index, 0.0f, 10000.0f, speed);
    panm->move.direct = direct;

    return index;
}

/*
================
game_AnmIndexService

The player's own form of service, or the underhand one. It starts in the second frame
================
*/
int game_AnmIndexService(Game *game, int plyr_no)
{
    int index;
    float start;
    PANM *panm;
    PLYR *plyr;

    panm = &game->panm[plyr_no];
    plyr = panm->plyr;

    if (plyr->drop_shot) {
        index = 241;
    } else {
        index = game_anim_index_shot_serve[panm->plyr->save.service_form];
    }
    start = 1.0f / 50.0f;
    game_SetPanmPlayInfo(panm, index, start, 10000.0f, 1.0f);

    return index;
}

/*
================
game_AnmIndexShot

Starts the swing. From here to the impact the player slides to the right place and turns to the net.
A shot that can't hit plays with half the shoulder's turn, or not at all if the ball is too far away: then the player only
comes to a stop
================
*/
int game_AnmIndexShot(Game *game, int plyr_no)
{
    PANM *panm;
    int index;
    int time;
    int flag;
    int direct;
    MagVec tmp1;
    GameAnimShotData shot_data;    // unused in the original as well: the debug info and the stack frame have it
    RpSkinSkeleton *ske;    // unused as well
    RpSkinFrame *frm;    // unused as well
    float rot;
    float d;

    panm = &game->panm[plyr_no];

    if (game->trng_tamadashi && plyr_no == 1) {
        panm->flg_trans = 1;
        return 167;
    }

    if (panm->shot.index < 0) {
        return 0;
    }

    if (!panm->shot.hit) {
        flag = 0;
        if (game->is_singles && game->game_mode != 3 && game->game_mode != 5
                && (fabsf(panm->shot.plyr_pos.x - panm->plyr->p.x) > 1.5f
                || fabsf(panm->shot.plyr_pos.z - panm->plyr->p.z) > 2.0f)) {
            if (fabsf(UTL_Adj180(panm->rot.cur - -90.0f)) < 30.0f) {
                direct = 0;
                panm->rot.cur = 0.0f;
            } else if (fabsf(UTL_Adj180(panm->rot.cur - 90.0f)) < 30.0f) {
                direct = 1;
                panm->rot.cur = 0.0f;
            } else {
                direct = 2;
            }
            PANM_SetRotationImm(panm, panm->rot.cur);
            index = game_anim_index_move_run_after[panm->plyr->save.lefty][direct];
            PANM_GetAnimName(index);

            PANM_ResetTrans(panm);
            panm->shot.unable = 1;
            return index;
        } else if (panm->shot.pickup && fabsf(panm->shot.plyr_pos.x - panm->plyr->p.x) > 0.7f) {
            flag = 1;
        } else if (panm->shot.special && fabsf(panm->shot.plyr_pos.x - panm->plyr->p.x) > 1.5f) {
            flag = 1;
        }
        if (flag) {
            panm->shot.index = panm->shot.hand == 0 ? 192 : 195;
        }
    }
    if (panm->shot.watch && panm->shot.level < 4) {
        panm->shot.speed = MAX(0.3f, panm->shot.speed * 0.3f);
    }
    index = panm->shot.index;
    game_SetPanmPlayInfo(panm, index, panm->shot.start_time, 10000.0f, panm->shot.speed);

    panm->shot.gap_angle.delta = panm->shot.gap_angle.end / (panm->shot.hit_time - game->ball.time);
    panm->shot.gap_angle.cur = 0.0f;

    time = panm->shot.hit_time - game->ball.time;
    time = MAX(0, MIN(30, time - 3));

    if (panm->shot.hit) {
        SET_VECTOR(&tmp1, panm->shot.plyr_pos.x, 0.0f, panm->shot.plyr_pos.z);

        PANM_SetTrans(panm, tmp1, time, 2);
    } else {
        panm->shot.hit_simulate = 0;
        panm->shot.arm_k = 0.0f;
        panm->shot.gap_angle.end *= 0.5f;
        PANM_ResetTrans(panm);

        game->swing_out |= 1 << panm->plyr->no;
    }
    if ((index >= 104 && index < 112) || (index >= 150 && index < 162) || (index >= 224 && index < 226)) {
        rot = UTL_Adj180(panm->rot.cur);
        d = 90.0f * HAND_SIGN(panm->plyr);
        if ((panm->shot.hand == 0 && fabsf(rot + d) < 45.0f) || (panm->shot.hand == 1 && fabsf(rot - d) < 45.0f)) {
            time = 0;
        }
    } else if (index >= 242 && index < 244) {
        rot = 0.0f;
        time = 0;
    } else {
        rot = 0.0f;
    }
    if (time == 0) {
        PANM_SetRotationImm(panm, rot);
    } else {
        PANM_SetRotation(panm, rot, time);
    }
    if (panm->flg_trans) {
        PANM_SetBlendTime(panm, 20, 20, time);
    }

    panm->shot.started_time = panm->shot.start_time;

    panm->shot.index = -1;

    return index;
}

/*
================
game_AnmIndexLock

The next animation on the way to a shot: running backwards for a lob, else a side step if one is enough, else running. The
last step is stretched so that it ends in the right place
================
*/
int game_AnmIndexLock(Game *game, int plyr_no)
{
    PANM *panm;
    int value;
    int index;
    int direct;
    int i;
    int step;
    int check_frame;
    int flg_run;
    int to_impact_frame;
    int rotframe;
    float v;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    float rot;
    float rot2;    // unused as well
    float speed;
    float spd2;
    float tmp_dist;    // unused as well
    float min_dist;    // unused as well
    float move_dist;
    float rest_dist;
    float start;
    float scale;
    GameAnimMoveData move_data;
    MagVec tmp;
    MagVec tmp2;
    MagVec tmp3;
    BOOL flag;
    BOOL no_time;
    float d;
    float cmp_z;
    float moved_z;

    rotframe = 0;

    panm = &game->panm[plyr_no];
    if (panm->shot.index < 70) {
        game_AnmDummy();

        return 0;
    }
    flg_run = 0;
    no_time = FALSE;

    if (panm->shot.hit_simulate) {
        if (fabsf(panm->shot.plyr_pos.z - panm->plyr->p.z) < 0.1f && game_CheckStayShot(panm)) {
            return 0;
        }
        to_impact_frame = panm->shot.hit_time - game->ball.time;
        flag = to_impact_frame < 10;

        game_AnimSetShotParam(game, panm, panm->shot.index, panm->shot.level, panm->shot.hand, panm->shot.height,
                panm->shot.max_height, flag);

        if (game_AnimCheckShotPos(game, plyr_no, &panm->plyr->p, &panm->shot.plyr_pos, &panm->shot.rest_dist)) {
            return 0;
        }
    }
    to_impact_frame = panm->shot.hit_time - game->ball.time;
    check_frame = to_impact_frame - panm->shot.swing_frame;
    if (panm->shot.swing_frame2 > 0) {
        check_frame = to_impact_frame - panm->shot.swing_frame2;
    }

    direct = game_AnimGetDirect(game, plyr_no, 8, panm->shot.rest_dist.x, panm->shot.rest_dist.z);
    panm->move.step = step = game_AnimGetMoveStepLock(game, plyr_no);
    RwV3dSub(&tmp3, &panm->shot.plyr_pos, &panm->plyr->p);
    rest_dist = Magvec_GetSizeVectorXZ(&tmp3);

    if (panm->status != 2 && (panm->index < 49 || panm->index >= 53)
            && (game->ball.top_p.y > 5.0f || panm->shot.type == 2)) {
        index = 69;
        move_data = game_AnimGetMoveData(panm, index);
        moved_z = panm->plyr->p.z + move_data.moved_pos.z;
        cmp_z = fabsf(game->ball.drop_p.z) * 0.5f;
        if (fabsf(moved_z) < fabsf(panm->shot.plyr_pos.z) && fabsf(panm->plyr->p.z) < fabsf(game->ball.p.z)
                && fabsf(panm->plyr->p.z) < cmp_z) {
            game->panm[plyr_no].lock.lob = 1;
            PANM_SetRotationImm(panm, 0.0f);
            rotframe = 0;
            panm->move.type = 5;

            game_SetPanmPlayInfo(panm, index, 0.0f, 0.0f, 1.0f);
            return index;
        }
    }

    if (panm->shot.type == 2) {
        move_data = game_AnimGetMoveData(panm, 66);
        move_dist = Magvec_GetSizeVectorXZ(&move_data.moved_pos);
        Magvec_GetDistanceXZ(&panm->shot.plyr_pos, &panm->plyr->p);

        if (panm->status == 2 || tmp3.z * END_SIGN(panm->plyr) < 0.0f
                || (!panm->lock.side_step && rest_dist >= move_dist)) {
            index = game_GetForwardIndex(step);
            rotframe = 10;
            panm->move.type = 3;
            flg_run = 1;
        } else {
            panm->move.type = 5;
            index = 66;
            PANM_ResetRotation(panm);
            rotframe = 0;
            rot = game_AnimGetRotation(game, plyr_no, &move_data.moved_pos, &tmp3);
            PANM_SetRotationImm(panm, rot);
            if (panm->index == 69 || panm->index == 66) {
                start = 0.6f;
            } else {
                start = 0.0f;
            }
            game_SetPanmPlayInfo(panm, index, start, 0.0f, 1.0f);
            if (rest_dist < move_dist) {
                Magvec_RotateY(&tmp2, &move_data.moved_pos, rot);
                RwV3dAdd(&tmp2, &tmp2, &panm->plyr->p);
                RwV3dSub(&tmp2, &panm->shot.plyr_pos, &tmp2);
                RwV3dAdd(&tmp2, &tmp2, &panm->plyr->p);

                PANM_SetTrans(panm, tmp2, (int) ((move_data.total_frame - panm->play.start) / panm->play.speed), 0);
            }
            return index;
        }
    }
    if (!panm->shot.hit_simulate) {
        no_time = TRUE;
        if ((panm->shot.hit_pos.x - panm->plyr->p.x) * SIGN(tmp3.x) >= 0.5f) {
            flg_run = 1;
        } else if (tmp3.z * END_SIGN(panm->plyr) < -0.5f) {
            flg_run = 1;
        } else if (tmp3.z * END_SIGN(panm->plyr) > 0.1f) {
            flg_run = 1;
        }
    }

    if (fabsf(tmp3.z) > 0.5f) {
        flg_run = 1;
    } else if (!panm->lock.side_step) {
        if (fabsf(tmp3.z) >= fabsf(tmp3.x) * 0.5f) {
            flg_run = 1;
        } else if ((panm->shot.hit_pos.x - panm->plyr->p.x) * SIGN(tmp3.x) >= panm->plyr->save.height * 1.67f / 1.85f) {
            flg_run = 1;
        }
    }
    if (flg_run) {
        index = game_GetForwardIndex(step);
        panm->move.type = 3;
        flg_run = 1;
        rotframe = 10;
        PANM_GetAnimName(index);
    } else {
        rotframe = 0;
        for (i = 0; game_anm_shot_adjust_index[i] != -1; i++) {
            index = game_anm_shot_adjust_index[i];
            move_data = game_AnimGetMoveData(panm, index);
            if (panm->shot.rest_dist.x * move_data.moved_pos.x > 0.0f) {
                if (fabsf(panm->shot.rest_dist.x) <= fabsf(move_data.moved_pos.x)) {
                    break;
                }

                value = game_AnimCheckMakeShiftMoveIndex(game, plyr_no, index, check_frame);
                if (value >= 0) {
                    break;
                }
            }
        }
        panm->move.type = 5;
        PANM_GetAnimName(index);
    }

    if (!flg_run) {
        if (game_AnimCheckMakeShiftMoveIndex(game, plyr_no, index, check_frame) < 0) {
            index = game_GetForwardIndex(step);
            panm->move.type = 3;
            no_time = TRUE;
        } else {
            panm->move.type = 5;
        }
    }

    if (panm->move.type == 3 && index != 66 && index != 69) {
        speed = game_AnmGetRunSpeed(panm, direct);
    } else {
        speed = 1.0f;
    }

    move_data = game_AnimGetMoveData(panm, index);
    if (no_time || rest_dist >= Magvec_GetSizeVectorXZ(&move_data.moved_pos)) {
        rot = game_AnimGetRotation(game, plyr_no, &move_data.moved_pos, &tmp3);
        rotframe = (int) (fabsf(UTL_Adj180(rot - panm->rot.cur)) / 25.0f);
        if (rotframe == 0) {
            PANM_SetRotationImm(panm, rot);
        }
    } else if (index == 62 || index == 63 || index == 64 || index == 65 || index == 67 || index == 68) {
        float spd;    // unused as well

        RwV3dSub(&tmp2, &panm->shot.plyr_pos, &panm->plyr->p);
        RwV3dSub(&tmp2, &tmp2, &move_data.moved_pos);
        rot = UTL_Adj180(panm->rot.cur);
        if (fabsf(rot) <= 30.0f) {
            PANM_SetRotationImm(panm, 0.0f);
            rotframe = 0;
        } else {
            rotframe = (int) (fabsf(rot) / 25.0f);
        }
        rot = 0.0f;
        spd2 = speed * game_anm_param[index].speed;

        d = game_anm_move_data[index].total_frame / spd2;
        d = (int) d;
        spd2 = game_anm_move_data[index].total_frame / d;
        game_anm_param[index].speed = spd2 / speed;
        UTL_Adj180(panm->rot.cur);

        RwV3dAdd(&tmp2, &tmp2, &panm->plyr->p);
        PANM_SetTrans(panm, tmp2, (int) d, 0);
        panm->trans.wait_frame = rotframe;
    } else {
        i = move_data.total_frame;
        move_dist = Magvec_GetSizeVectorXZ(&move_data.moved_pos);

        tmp = game_anm_move_data[index].moved_pos;
        if (panm->plyr->end) {
            Magvec_RotateY(&tmp, &tmp, 180.0f);
        }
        if (panm->plyr->save.lefty) {
            tmp.x = -tmp.x;
        }
        scale = panm->plyr->save.height * 1.15f / 1.85f;
        RwV3dScale(&tmp, &tmp, scale);
        rot = game_AnimGetRotation(game, plyr_no, &move_data.moved_pos, &tmp3);

        rot = game_AnimGetRotation(game, plyr_no, &tmp, &tmp3);
    }
    if (rotframe) {
        PANM_SetRotation(panm, rot, rotframe);
        if (index == 62 || index == 63 || index == 64 || index == 65 || index == 67 || index == 68) {
            index = 0;
        }
    }
    PANM_GetAnimName(index);

    game_SetPanmPlayInfo(panm, index, 0.0f, 10000.0f, speed);

    return index;
}

/*
================
game_AnmIndexEmotion

Joy, anger and so on. game_emt.c has set which
================
*/
int game_AnmIndexEmotion(Game *game, int plyr_no)
{
    int plyr_idx;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int no;
    PLYR *plyr;    // unused as well

    if (game->game_mode) {
        PANM_SetRotation(&game->panm[plyr_no], 0.0f, 1);
    }
    no = game->emotion_anm_no[plyr_no];
    game_SetPanmPlayInfo(&game->panm[plyr_no], no, 0.0f, 10000.0f, 0.95f);

    return no;
}

/*
================
game_AnmCheckMoveEnablePos

Empty. In 2001 it begins with `return;`, and a check at the net stands behind that. The locals are left from it
================
*/
void game_AnmCheckMoveEnablePos(Game *game, int plyr_no)
{
    int direct;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    GameAnimMoveData move_data;    // unused as well
    PLYR *plyr;    // unused as well
    PANM *panm;    // unused as well
}

/*
================
game_AnmCheckMoveEnablePosWall

Empty. In 2001 it begins with `return;`, and a check at the walls stands behind that. The locals are left from it
================
*/
void game_AnmCheckMoveEnablePosWall(Game *game, int plyr_no)
{
    int direct;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    GameAnimMoveData move_data;    // unused as well
    PLYR *plyr;    // unused as well
    PANM *panm;    // unused as well
    float x;    // unused as well
    float z;    // unused as well
}

/*
================
game_AnmStatWait

The player should wait. Like all the game_AnmStat functions: sets flg_trans if the current animation has to give way
================
*/
int game_AnmStatWait(Game *game, int plyr_no)
{
    PANM *panm;
    MagVec p;
    GameAnimMoveData move_data;

    panm = &game->panm[plyr_no];

    switch (panm->status) {
    case 0:
        if (panm->index >= 53 && panm->index < 59) {
            if (panm->cur > game_anm_move_data[panm->index].total_frame - 10 || panm->plyr->lock) {
                panm->flg_trans = 1;
            }
        }
        if (game->trng_tamadashi && plyr_no == 1) {
            if (panm->cur >= MAX(10, game_anm_move_data[167].total_frame - 20)) {
                panm->flg_trans = 1;
            }
        }
        break;
    case 4:
        if (game->trng_tamadashi && plyr_no == 1) {
            if (panm->cur >= MAX(10, game_anm_move_data[167].total_frame - 20)) {
                panm->flg_trans = 1;
            }
        } else if (panm->cur >= MAX(10, game_anm_move_data[panm->index].total_frame - 10)) {
            panm->flg_trans = 1;
        }
        break;
    case 3:
        if (panm->plyr->save.service_form == 4) {
            if (panm->cur >= 310.0f) {
                panm->flg_trans = 1;
            }
        }
        break;
    case 1:
        if (panm->plyr->stat) {
            if (!panm->plyr->is_cpu || panm->cur >= 30.0f || panm->plyr->stat != 2 || panm->plyr->lock) {
                panm->flg_trans = 1;
            }
        }
        if (game->ball.bound_cnt == 2 && game->ball.pre_bound_cnt == 1) {
            panm->flg_trans = 1;
        }
        break;
    default:
        panm->flg_trans = 1;
        break;
    }
    switch (panm->plyr->stat) {
    case 0:
        if ((game->pad[plyr_no].btn_e & 0x200) && panm->index != special_anm[0]) {
            panm->flg_trans = 1;
        }
        break;
    }
    if (fabsf(panm->rot.end) < 1.0f) {
        panm->rot.end = 0.0f;
    }
    if (panm->rot.end != 0.0f) {
        if (panm->index == 53 || panm->index == 54) {
            if (panm->cur >= 27.0f) {
                PANM_SetRotation(panm, 0.0f, 5);
            }
        } else if (panm->index >= 16 && panm->index < 49) {
            if (panm->cur >= game_anm_move_data[panm->index].total_frame / 2) {
                PANM_SetRotation(panm, 0.0f, 5);
            }
        }
    }

    if (panm->index > 0 && panm->index < 4) {
        move_data = game_AnimGetMoveData(panm, panm->index);
        if (panm->cur == 1.0f) {
            SET_VECTOR(&p, panm->plyr->p.x - move_data.moved_pos.x, panm->plyr->p.y, panm->plyr->p.z);

            PANM_SetTrans(panm, p, 10, 2);
        }
    }

    return 0;
}

/*
================
game_AnmStatMove

The player wants to move. A shot must be 12, 20 or 40 frames past the impact before running breaks it off, by reach
================
*/
int game_AnmStatMove(Game *game, int plyr_no)
{
    int direct;
    int enable_move_frame;
    int idx;
    GameAnimShotData shot_data;
    GameAnimMoveData move_data;
    PANM *panm;
    MagVec p;

    panm = &game->panm[plyr_no];
    direct = game_AnimGetDirect(game, plyr_no, 8, game->pad[plyr_no].ax, game->pad[plyr_no].ay);
    move_data = game_AnimGetMoveData(panm, panm->index);

    switch (panm->status) {
    case 1:
        switch (panm->plyr->stat) {
        case 2:
            if (panm->move.type == 5) {
                if (direct && direct != 1 && direct != 3) {
                    panm->flg_trans = 1;
                }
            }
            break;
        default:
            if (panm->move.type == 2) {
                if (direct != panm->move.direct && move_data.total_frame - panm->cur < 3.0f) {
                    panm->flg_trans = 1;
                }
            }
            if (game->ball.bound_cnt == 2 && game->ball.pre_bound_cnt == 1) {
                panm->flg_trans = 1;
            } else {
                if (panm->index == 69 && panm->cur >= game_anm_move_data[69].total_frame - 4) {
                    panm->flg_trans = 1;
                }
            }
        }
        break;
    case 0:
        if (panm->index != 260) {
            panm->flg_trans = 1;
        }
        break;
    case 3:
        if (panm->plyr->drop_shot && panm->shot.type == 3) {
            idx = 8;
        } else {
            idx = panm->plyr->save.service_form;
        }
        if (panm->cur >= game_anim_serve_step_time[idx]) {
            if (direct == 3 && panm->cur == game_anim_serve_step_time[panm->plyr->save.service_form]) {
                SET_VECTOR(&p, panm->plyr->p.x, panm->plyr->p.y,
                        panm->plyr->p.z + 0.9f * END_SIGN(panm->plyr));

                PANM_SetTrans(panm, p, 10, 2);
            } else {
                panm->flg_trans = 1;
            }
        }
        break;
    case 4:
        if (panm->shot.approach) {
            enable_move_frame = 12;
        } else if (panm->shot.level < 2) {
            enable_move_frame = 20;
        } else {
            enable_move_frame = 40;
        }

        shot_data = game_AnimGetShotData(panm, panm->index);
        if (panm->index == 172 || panm->index == 182) {
            if (panm->cur >= game_anm_move_data[panm->index].total_frame - 40) {
                panm->flg_trans = 1;
            }
        } else if (panm->shot.type == 1) {
            if (panm->cur >= shot_data.impact_frame + enable_move_frame
                    && panm->cur >= game_anm_move_data[panm->index].total_frame - 100) {
                panm->flg_trans = 1;
            }
        } else {
            if (panm->cur >= shot_data.impact_frame + enable_move_frame
                    && panm->cur >= game_anm_move_data[panm->index].total_frame - 100) {
                panm->flg_trans = 1;
            }
        }
        break;
    default:
        break;
    }

    return 0;
}

/*
================
game_AnmStatLock

The player goes to a shot. While running, the direction follows the place of the shot
================
*/
int game_AnmStatLock(Game *game, int plyr_no)
{
    PANM *panm;
    MagVec rest;
    float rot;
    int t;

    panm = &game->panm[plyr_no];
    if (panm->status != 2) {
        panm->flg_trans = 1;
        game->panm[plyr_no].lock.lob = 0;
    } else {
        if (panm->index == 69 && panm->cur >= game_anm_move_data[69].total_frame - 4) {
            panm->flg_trans = 1;
        }
    }
    if (panm->index == 0) {
        if (panm->rot.cur == panm->rot.end || panm->rot.cur_frame >= panm->rot.total_frame) {
            panm->flg_trans = 1;
        }
    }
    if (panm->index == 51 || panm->index == 52) {
        if (!panm->flg_trans) {
            RwV3dSub(&rest, &panm->shot.plyr_pos, &panm->plyr->p);
            rot = RAD2DEG(atan2f(-rest.x, -rest.z));
            if (panm->plyr->end) {
                rot += 180.0f;
            }
            rot = UTL_Adj180(rot);
            if (fabsf(UTL_Adj180(rot - panm->rot.end)) > 1.0f) {
                t = (int) fabsf(UTL_Adj180(panm->rot.cur - rot) / 25.0f);

                if (t == 0) {
                    PANM_SetRotationImm(panm, rot);
                } else {
                    PANM_SetRotation(panm, rot, t);
                }
            }
        }
    }
    return 0;
}

/*
================
game_AnmStatService

The player serves
================
*/
int game_AnmStatService(Game *game, int plyr_no)
{
    PANM *panm;

    panm = &game->panm[plyr_no];

    panm->move.arrive_net = 0;
    panm->move.arrive_wall = 0;
    if (panm->status != 3 && panm->index != special_anm[0]) {
        panm->flg_trans = 1;
    }
    return 0;
}

/*
================
game_AnmStatShot

The swing begins: how fast, and will it hit? In place, the speed that the swing would need decides. A lunge or a high
volley hits up to 1.2 times the normal speed, others up to 1.7. A short reach is allowed 4 to 6 times, and beyond 1.7 it
leaves out the wind-up. Not quite in place, a shot that could be reached (hit_simulate) still hits if the speed allows it.
Last the height: a ball more than 0.5 m above the highest swing is missed
================
*/
int game_AnmStatShot(Game *game, int plyr_no)
{
    PANM *panm;
    PLYR *plyr;
    float to_hit_time;
    float def_time;
    float tmp_speed;
    float def_spd;
    float swing_time;
    GameAnimShotData data;
    RpSkinSkeleton *ske;    // unused in the original as well: the debug info and the stack frame have it
    RpSkinFrame *frm;    // unused as well
    int height;    // unused as well
    int i;    // unused as well
    int index;
    int res;
    float x;    // unused as well
    float dx;    // unused as well
    float min_x;    // unused as well
    float k;

    panm = &game->panm[plyr_no];
    plyr = panm->plyr;
    if (panm->shot.index < 70) {
        game_AnmDummy();
        return 0;
    }

    to_hit_time = (float) panm->shot.hit_time - game->ball.time;
    def_spd = game_anm_param[panm->shot.index].speed;
    def_time = (to_hit_time + 1.0f) * def_spd;

    if (panm->status != 4) {
        PANM_ResetTrans(panm);
        if (!panm->shot.hit_simulate
                || !game_AnimCheckShotPos(game, plyr_no, &plyr->p, &panm->shot.plyr_pos, &panm->shot.rest_dist)) {
            game_AnimSetShotParam(game, panm, panm->shot.index, panm->shot.level, panm->shot.hand, panm->shot.height,
                    panm->shot.max_height, TRUE);
        }

        if (to_hit_time == 0.0f) {
            panm->flg_trans = 1;
            panm->shot.at_pos = 0;
            panm->shot.speed = 0.9f;
            panm->shot.hit = 0;
            panm->shot.start_time = panm->shot.swing_frame / 50.0f;
        } else if (game_AnimCheckShotPos(game, plyr_no, &plyr->p, &panm->shot.plyr_pos, &panm->shot.rest_dist)
                || (panm->shot.at_pos && panm->shot.start_time >= 0.0f)) {
            PANM_GetAnimName(panm->shot.index);

            if (game_AnimCheckSwingTime(game, plyr_no)) {
                // nothing under this test in the release; 2001, line 3709: the same
            }

            if (panm->shot.speed < 5.0f && panm->shot.index >= 183 && panm->shot.index < 186) {
                if (panm->shot.speed > 1.7f) {
                    panm->shot.start_time = panm->shot.swing_frame / 50.0f;
                    panm->shot.speed = (panm->shot.impact_frame - panm->shot.swing_frame) / def_time;
                }
                panm->shot.hit = 1;
            } else if (panm->shot.speed < 6.0f && panm->shot.level == 1 && !panm->shot.pickup && panm->shot.type == 1) {
                if (panm->shot.speed > 1.7f) {
                    panm->shot.start_time = panm->shot.swing_frame / 50.0f;
                    panm->shot.speed = (panm->shot.impact_frame - panm->shot.swing_frame) / def_time;
                }
                panm->shot.hit = 1;
            } else if (panm->shot.speed < 4.0f && panm->shot.level < 2 && !panm->shot.pickup && panm->shot.type == 0) {
                if (panm->shot.speed > 1.7f) {
                    panm->shot.start_time = panm->shot.impact_frame - def_time;
                    if (panm->shot.start_time <= panm->shot.swing_frame) {
                        panm->shot.speed = 1.0f;
                    } else {
                        panm->shot.start_time = panm->shot.swing_frame;
                        panm->shot.speed = (panm->shot.impact_frame - panm->shot.swing_frame) / def_time;
                    }
                    panm->shot.start_time /= 50.0f;
                }
                panm->shot.hit = 1;
            } else if (panm->shot.speed > 1.7f) {
                panm->shot.hit = 0;
                panm->shot.speed = 1.0f;
            } else if (panm->shot.speed > 1.2f
                    && ((panm->shot.level >= 3 && panm->shot.type == 0 && !panm->shot.change_volley)
                    || panm->shot.index == 226 || panm->shot.index == 227 || panm->shot.index == 228
                    || panm->shot.index == 229 || panm->shot.index == 230)) {
                panm->shot.hit = 0;
                panm->shot.speed = 0.9f;
            } else {
                k = def_spd * panm->shot.speed;
                swing_time = (panm->shot.impact_frame - panm->shot.swing_frame) / k;
                if (swing_time - 2.0f > to_hit_time) {
                    // nothing under this test in the release; 2001, line 3757: the same
                } else if ((panm->shot.index == 172 || panm->shot.index == 182) && panm->shot.hit_pos.y < 0.6f) {
                    panm->shot.hit = 0;
                    panm->shot.hit_simulate = 0;
                } else {
                    panm->shot.hit = 1;
                }
            }
            panm->flg_trans = 1;
            panm->shot.at_pos = 0;
        } else if (fabsf(panm->shot.plyr_pos.x - plyr->p.x) < 1.0f
                && fabsf(panm->shot.plyr_pos.z - plyr->p.z) < (panm->shot.pass_by_lob ? 0.2f : 1.0f)) {
            res = game_AnimCheckSwingTime(game, plyr_no);
            if (res) {
                if (panm->shot.hit_simulate) {
                    // nothing under this test in the release
                } else {
                    panm->shot.hit_simulate = 1;
                }
                if (res < -5) {
                    index = -1;
                    if (panm->shot.index == 228) {
                        index = 221;
                    } else if (panm->shot.index == 229) {
                        index = 222;
                    } else if (panm->shot.index == 230) {
                        index = 223;
                    }
                    if (index >= 0) {
                        data = game_AnimGetShotData(panm, index);
                        panm->shot.index = index;
                        panm->shot.swing_frame = data.swing_frame;
                        panm->shot.impact_frame = data.impact_frame;
                        panm->shot.speed = 1.0f;
                    }
                }
                panm->shot.speed = MIN(def_spd, MAX(0.9f, panm->shot.speed));
                panm->shot.start_time = panm->shot.swing_frame * 0.7f / 50.0f;

                game_AnimSetShotParam(game, panm, panm->shot.index, panm->shot.level, panm->shot.hand,
                        panm->shot.height, panm->shot.max_height, TRUE);

                panm->flg_trans = 1;
                panm->shot.at_pos = 0;
                panm->shot.hit = 0;
                if (!panm->lock.front_run && panm->shot.type != 2
                        && Magvec_GetDistanceXZ(&panm->shot.plyr_pos, &plyr->p) <= 0.2f) {
                    tmp_speed = (panm->shot.impact_frame - panm->shot.swing_frame) / def_time;

                    if (tmp_speed <= 1.7f) {
                        panm->shot.hit = 1;
                        panm->shot.speed = tmp_speed;
                        panm->shot.no_replay = 1;
                        panm->shot.start_time = panm->shot.swing_frame / 50.0f;
                    } else if (panm->shot.level < 3 && tmp_speed <= 2.0f) {
                        panm->shot.hit = 1;
                        panm->shot.speed = tmp_speed;
                        panm->shot.no_replay = 1;
                        panm->shot.start_time = panm->shot.swing_frame / 50.0f;
                    }
                }
            }
        }

        if (panm->shot.hit_simulate && !panm->shot.hit) {
            tmp_speed = (panm->shot.impact_frame - panm->shot.swing_frame) / def_time;

            if (tmp_speed <= 5.0f * 1.2f) {
                panm->shot.hit = 1;
                panm->shot.speed = tmp_speed;
                panm->shot.start_time = panm->shot.swing_frame / 50.0f;
                if (fabsf(panm->shot.plyr_pos.z - panm->plyr->p.z) <= 0.1f && game_CheckStayShot(panm)) {
                    panm->shot.no_replay = 1;
                } else if (panm->shot.at_pos) {
                    panm->shot.no_replay = 1;
                } else if (fabsf(panm->shot.plyr_pos.x - panm->plyr->p.x) <= 0.2f
                        && fabsf(panm->shot.plyr_pos.z - panm->plyr->p.z) <= 0.2f) {
                    panm->shot.no_replay = 1;
                    panm->shot.start_time = panm->shot.swing_frame / 50.0f;
                } else {
                    panm->shot.hit = 0;
                    panm->shot.speed = 1.0f;
                    panm->shot.start_time = panm->shot.swing_frame / 50.0f;
                }
            }
        }
        if (panm->shot.hit && panm->shot.height >= panm->shot.max_height) {
            data = game_AnimGetShotData(panm, panm->shot.index);
            if (panm->shot.hit_pos.y - data.racket_pos.y > 0.5f) {
                panm->shot.hit = 0;
            }
        }
        if (panm->flg_trans) {
            PANM_GetAnimName(panm->shot.index);
        }
    }

    if (panm->shot.speed <= 0.1f) {
        panm->shot.speed = 0.9f;
    }

    return 0;
}

/*
================
game_AnmStatEmotion

Nothing to do
================
*/
int game_AnmStatEmotion(Game *game, int plyr_no)
{
    return 0;
}

/*
================
game_GetAnimStatus

What should the player do now? See the top for the numbers. During a rally in this order: a shot that has been prepared,
moving, waiting. The shot begins when the player is in place and there is just enough time for the swing, or at the last
moment if the player is within 1.5 m to the side and 2 m in depth
================
*/
int game_GetAnimStatus(Game *game, int plyr_no)
{
    int status;
    int j;
    int tmp_time;
    int direct;
    PANM *panm;
    PLYR *plyr;
    int dt;
    int near;
    float old_spd;
    float def_spd;
    float def_time;
    float start_time;
    float speed;
    float t;
    float shot_min_spd;
    float dx;
    int swing_frame;
    int is_swingtime;

    panm = &game->panm[plyr_no];
    plyr = panm->plyr;
    direct = game_AnimGetDirect(game, plyr_no, 8, game->pad[plyr_no].ax, game->pad[plyr_no].ay);

    if (game->trng_tamadashi && plyr_no == 1) {
        return panm->status;
    }

    if (game->game_mode == 0 && panm->status == 6) {
        status = panm->status;
    } else if (game->phase == 33) {
        status = 6;
    } else if (plyr->stat == 1) {
        panm->shot.change_volley = 0;
        plyr->lock_ready = 0;
        panm->shot.special = 0;
        panm->shot.pass_by_lob = 0;
        status = 3;
    } else if (game->phase < 31) {
        status = 0;
    } else if (plyr->lock && panm->status != 3 && game_IsTurn(game, plyr) && game->ball.bound_cnt < 2
            && !game->nrt.info.net && !game_AnmIsPairShot(game, plyr_no)) {
        if (panm->shot.index < 0) {
            status = 0;
            return status;
        }

        dt = panm->shot.hit_time - game->ball.time + 1;
        def_spd = game_anm_param[panm->shot.index].speed;
        def_time = dt * def_spd;
        tmp_time = (int) MIN((float) panm->shot.swing_frame, dt / (def_spd * panm->shot.speed));
        start_time = ((float) panm->shot.impact_frame - tmp_time) / 50.0f;

        old_spd = panm->shot.speed;
        speed = panm->shot.impact_frame / def_time;
        if (panm->shot.index >= 242 && panm->shot.index < 244) {
            shot_min_spd = 0.2f;
        } else if (plyr->is_cpu) {
            shot_min_spd = 0.8f;
        } else {
            shot_min_spd = 0.3f;
        }
        if (game_AnimCheckShotPos(game, plyr_no, &plyr->p, &panm->shot.plyr_pos, &panm->shot.rest_dist)
                || panm->shot.at_pos) {
            if (start_time >= 0.0f && speed >= shot_min_spd) {
                if (speed <= 1.0f) {
                    swing_frame = 0;
                } else {
                    speed = 1.0f;

                    t = dt * (def_spd * speed);
                    swing_frame = (int) (panm->shot.impact_frame - t);
                    if (swing_frame < 0) {
                        swing_frame = 0;
                        speed = panm->shot.impact_frame / def_time;
                    } else if (swing_frame <= panm->shot.swing_frame) {
                        // nothing under this test in the release
                    } else {
                        // too fast: leave out half of the wind-up, then three quarters, then all of it
                        swing_frame = (int) (panm->shot.swing_frame * 0.5f);
                        speed = (panm->shot.impact_frame - swing_frame) / def_time;
                        if (speed <= 1.0f) {
                            // nothing under this test in the release; 2001, line 3985: the same
                        } else {
                            swing_frame = (int) (panm->shot.swing_frame * 0.75f);
                            speed = (panm->shot.impact_frame - swing_frame) / def_time;
                            if (speed <= 1.0f) {
                                // nothing under this test in the release; 2001, line 3991: the same
                            } else {
                                swing_frame = (int) (panm->shot.swing_frame * 1.0f);
                                speed = (panm->shot.impact_frame - swing_frame) / def_time;
                            }
                        }
                    }
                }

                panm->shot.speed = speed;
                panm->shot.swing_frame = swing_frame;
                panm->shot.start_time = swing_frame / 50.0f;

                if (panm->shot.speed < 0.1f) {
                    panm->shot.speed = 1.0f;
                }
            }
            if (panm->shot.unable) {
                status = 2;
            } else if (start_time >= 0.0f && speed >= shot_min_spd) {
                status = 4;
            } else {
                status = 0;
                panm->lock.wait_time++;
            }
        } else {
            is_swingtime = game_AnimCheckSwingTime(game, plyr_no);
            if (is_swingtime && panm->shot.speed < 1.0f) {
                panm->shot.speed = 1.0f;
                is_swingtime = game_AnimCheckSwingTime(game, plyr_no);
            }
            if (fabsf(panm->shot.plyr_pos.x - plyr->p.x) > 1.5f
                    || fabsf(panm->shot.plyr_pos.z - plyr->p.z) > 2.0f) {
                near = 0;
            } else {
                near = 1;
            }
            if ((is_swingtime && near) || (panm->shot.at_pos && start_time >= 0.0f)) {
                if (panm->lock.front_run && panm->shot.hit_time - game->ball.time < 2
                        && panm->shot.type == 0) {
                    panm->shot.unable = 1;
                    status = 2;
                } else {
                    status = 4;
                }
            } else {
                status = 2;
            }
        }
    } else if (game_AnimIsMove(game, plyr_no) && !panm->move.arrive_net && !panm->move.arrive_wall
            && (game->ball.bound_cnt < 2 || game->trng_tamadashi)) {
        if (plyr->lock_ready && plyr->stat && panm->stat_cnt < 31) {
            status = 1;
            switch (direct) {
            case 0:
            case 4:
            case 5:
                for (j = game->ball.time; j < game->antcp_time; j++) {
                    if (game->antcp_ball[j].p.z * END_SIGN(plyr) > 0.0f) {
                        if (fabs(game->antcp_ball[j].p.z) >= fabs(plyr->p.z)) {
                            panm->lock.front_run = 0;
                            break;
                        }
                    }
                }

                if (!game->is_singles && game->game_mode != 4) {
                    if (plyr->pair->lock) {
                        panm->lock.revers = 0;
                        break;
                    }
                }

                if (j < game->antcp_time) {
                    dx = (game->antcp_ball[j].p.x - plyr->p.x) * END_SIGN(plyr);
                } else {
                    dx = 0.0f;
                }
                if (plyr->is_turn && dx < 0.0f) {
                    if (++panm->lock.revers < 15) {
                        status = 0;
                    }
                } else {
                    panm->lock.revers = 0;
                }
                break;
            case 1:
            case 6:
            case 7:
                for (j = game->ball.time; j < game->antcp_time; j++) {
                    if (game->antcp_ball[j].p.z * END_SIGN(plyr) > 0.0f) {
                        if (fabs(game->antcp_ball[j].p.z) >= fabs(plyr->p.z)) {
                            panm->lock.front_run = 0;
                            break;
                        }
                    }
                }

                if (!game->is_singles && game->game_mode != 4) {
                    if (plyr->pair->lock) {
                        panm->lock.revers = 0;
                        break;
                    }
                }

                if (j < game->antcp_time) {
                    dx = (game->antcp_ball[j].p.x - plyr->p.x) * END_SIGN(plyr);
                } else {
                    dx = 0.0f;
                }
                if (plyr->is_turn && dx > 0.0f) {
                    if (++panm->lock.revers < 15) {
                        status = 0;
                    }
                } else {
                    panm->lock.revers = 0;
                }
                break;
            default:
                panm->lock.revers = 0;
                break;
            }
        } else {
            panm->lock.revers = 0;
            status = 1;
        }
    } else {
        status = 0;
    }
    if (panm->shot.level >= 3) {
        if (panm->shot.speed > 1.2f) {
            panm->shot.speed = 1.2f;
        }
    }

    if (panm->shot.speed <= 0.1f) {
        panm->shot.speed = 0.9f;
    }
    return status;
}

/*
================
game_GetAnimIndex

The animation for a new status
================
*/
int game_GetAnimIndex(Game *game, int plyr_no, int status)
{
    int index;
    PANM *panm;

    panm = &game->panm[plyr_no];

    index = game_anm_func_tbl[status][1](game, plyr_no);

    panm->status = status;

    return index;
}

/*
================
game_GetBlendIndex

The animation to blend with: the one before, else the one that game_anm_param names. -1 for none, as for all shots
================
*/
int game_GetBlendIndex(PANM *panm)
{
    int index;

    if (panm->blend.type == 0) {
        if (panm->blend.prev_index > 0) {
            if (panm->index != panm->blend.prev_index) {
                index = panm->blend.prev_index;
            } else {
                index = -1;
            }
        } else {
            index = game_anm_param[panm->index].correct_index[panm->blend.type];
            if (IS_SHOT_ANIM(panm->index)) {
                index = -1;
            }
        }
    } else {
        index = game_anm_param[panm->index].correct_index[panm->blend.type];
        if (IS_SHOT_ANIM(panm->index)) {
            index = -1;
        }
    }

    return index;
}

/*
================
game_GetAnimTestIndex

Test for the developers: steps through the 319 animations with the second debug pad. Nothing calls it.
BUG: the debug display gets shot_data.swing_frame, and nothing sets shot_data
================
*/
int game_GetAnimTestIndex(Game *game, int plyr_no, int status)
{
    PANM *panm;
    static int flgFirst = 1;
    static int index = 0;
    static int prev_index;
    static int rot = 0;
    static int impact_ofst = 0;
    static float speed;
    GameAnimShotData shot_data;
    RpSkinFrame *p1;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    RpSkinFrame *p2;    // unused as well
    RpSkinFrame *p3;    // unused as well
    RpSkinFrame *p4;    // unused as well
    int size;    // unused as well
    int i;    // unused as well
    static MagVec ov = { 0.465582f, 0.0f, 0.0f };
    static RwMatrix mtx;
    static char str[32];

    panm = &game->panm[plyr_no];

    if (flgFirst) {
        prev_index = -1;
        index = 0;
        flgFirst = 0;
    }

    if (IPT_dbg_pad2->btn_r & 0x1000) {
        if (++index == 319) {
            index = 0;
        }
        impact_ofst = 0;
    } else if (IPT_dbg_pad2->btn_r & 0x4000) {
        if (--index < 0) {
            index = 318;
        }
        impact_ofst = 0;
    }

    if (IPT_dbg_pad2->btn & 0x2000) {
        if (++rot == 360) {
            rot = 0;
        }

        PANM_SetRotation(panm, rot, 1);
        game_DrwPlayerPreProc(game, plyr_no);
    } else if (IPT_dbg_pad2->btn & 0x8000) {
        if (--rot < 0) {
            rot = 359;
        }

        PANM_SetRotation(panm, rot, 1);
        game_DrwPlayerPreProc(game, plyr_no);
    }
    if (game->pause_mode == 2) {
        PANM_DispDebugInfo(&game->panm[plyr_no], shot_data.swing_frame);
    }

    if (prev_index != index) {
        PANM_StopAll(&game->panm[plyr_no]);
        PANM_GetAnimName(index);
    }

    prev_index = index;

    return index;
}

static int plyr_cnt = 0;

/*
================
game_AnmChangeIndex

Empty. Its locals look like those of game_AnimExec: probably an older version
================
*/
void game_AnmChangeIndex(Game *game)
{
    int j;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int index;    // unused as well
    int status;    // unused as well
    int size;    // unused as well
    PANM *panm;    // unused as well
    RwFrame *frame;    // unused as well
    MagVec p;    // unused as well
    GameAnimShotData shot_data;    // unused as well
    RpSkinFrame *p1;    // unused as well
    RpSkinFrame *p2;    // unused as well
    RpSkinFrame *p3;    // unused as well
    RpSkinFrame *p4;    // unused as well
    RpSkinSkeleton *ske;    // unused as well
    RpSkinFrame *frm;    // unused as well
    float d;    // unused as well
    float x;    // unused as well
    float z;    // unused as well
    float ang;    // unused as well
    float acc;    // unused as well
    float k;    // unused as well
    float scale;    // unused as well
    PLYR *plyr;    // unused as well
}

/*
================
game_AnimExec

One frame of all players: status, then the next animation if the current one gives way, blending, time. Then the head,
hair and arms are turned to the ball, and the player is kept inside the area for the mode and away from the partner
================
*/
void game_AnimExec(Game *game)
{
    int i;
    int j;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int index;
    int blend_index;
    int status;
    int size;
    int target_plyr;
    int t;
    int ii;
    PANM *panm;
    MagVec p;    // unused as well
    GameAnimShotData shot_data;
    RpSkinFrame *p1;
    RpSkinFrame *p2;
    RpSkinFrame *p3;
    RpSkinFrame *p4;    // unused as well
    RhSkinAnimSkin *animskin;
    RwFrame *frame;
    RwMatrix *mtx;
    PLYR *plyr;
    BOOL first;

    target_plyr = 0;

    for (i = 0; i < game->plyr_num; i++) {
        if (game->anm_stop[i] == 2) {
            continue;
        }

        panm = &game->panm[i];
        plyr = panm->plyr;
        animskin = panm->skin[0];
        first = FALSE;

        PANM_UpDataPosition(panm);

        game_AnmCheckMoveEnablePos(game, i);
        game_AnmCheckMoveEnablePosWall(game, i);

        status = game_GetAnimStatus(game, i);

        game_anm_func_tbl[status][0](game, i);

        if (status == 0 || status == 1) {
            if (!plyr->lock || status || panm->shot.index == -1) {
                if (panm->blend.time[2] > 0 && panm->blend_index >= 0) {
                    if (panm->flg_trans) {
                        PANM_GetAnimName(panm->index);
                        PANM_GetAnimName(panm->blend_index);

                        panm->flg_trans = 0;
                    }
                }
            }
        }
        if (panm->status != status) {
            panm->stat_cnt = 0;
            switch (status) {
            case 0:
                if ((panm->move.arrive_net || panm->move.arrive_wall) && fabsf(plyr->p.z) < 1.0f) {
                    panm->flg_trans = 1;
                }
                break;
            }
        } else {
            panm->stat_cnt++;
        }

        switch (panm->index) {
        case 4:
        case 6:
        case 8:
        case 10:
        case 12:
            if (panm->cur >= panm->total - 2) {
                rhSkinAnimChangeSpeed(panm->skin[0], PANM_GetAnimName(panm->index), 0.0f);
            }
            break;
        }

        if (IS_SHOT_ANIM(panm->index) && panm->shot.watch == 0) {
            shot_data = game_AnimGetShotData(panm, panm->index);
            if (panm->cur > shot_data.impact_frame + 1.0f) {
                rhSkinAnimChangeSpeed(panm->skin[0], PANM_GetAnimName(panm->index), 1.0f);
                panm->shot.speed = 1.0f;
                PANM_ResetTrans(panm);
            }

            if (panm->index == 172 || panm->index == 182) {
                if (panm->cur >= shot_data.impact_frame + 40) {
                    rhSkinAnimChangeSpeed(panm->skin[0], PANM_GetAnimName(panm->index), 1.8f);
                }
            }
        }

        if (panm->index >= 0) {
            if (panm->flg_trans) {
                if (status != 6) {
                    if (status == 4) {
                        PANM_SetRotationImm(panm, 0.0f);
                    } else if (panm->rot.end != 0.0f && (panm->index < 242 || panm->index >= 244)
                            && (panm->index < 104 || panm->index >= 112) && (panm->index < 150 || panm->index >= 162)
                            && (panm->index < 224 || panm->index >= 226)) {
                        PANM_SetRotation(panm, 0.0f, 20);
                    }
                }
                game_SetPanmPlayInfo(panm, 0, 0.0f, 10000.0f, 1.0f);
                PANM_SetBlendTime(panm, 20, 20, 4);
                index = game_GetAnimIndex(game, i, status);
                if (index == 49) {
                    if (panm->rot.delta < 0.0f) {
                        index = 50;
                    }
                    if ((panm->blend_index >= 0 && panm->blend_index < 14) || (panm->index >= 0 && panm->index < 14)) {
                        PANM_SetBlendTime(panm, 20, 20, 2);
                    }
                }
                t = -1;
                if (status == 4) {
                    if (index >= 242 && index < 244) {
                        PANM_SetRotationImm(panm, 0.0f);
                        t = 1;
                    } else if (UTL_Adj180(panm->rot.cur) < 1.0f && UTL_Adj180(panm->rot.end) < 1.0f) {
                        t = 3;
                    } else {
                        PANM_SetRotationImm(panm, 0.0f);
                        t = 1;
                    }
                } else if (status == 3 || index == 260 || panm->index == 260) {
                    t = 15;
                } else if (status == 0) {
                    if (index == 60 || index == 61) {
                        t = 1;
                    } else {
                        t = 8;
                    }
                }
                if (t >= 0) {
                    PANM_SetBlendTime(panm, 20, 20, t);
                }
                if (status != 1 || index == 67 || index == 68) {
                    // nothing under this test in the release
                }

                PANM_Transform(panm, index);
                panm->flg_trans = 0;
            }
        }

        if (panm->index >= 0) {
            if (panm->blend_index < 0 && PANM_CheckBlendTime(panm)) {
                blend_index = game_GetBlendIndex(panm);
                if (blend_index >= 0) {
                    if (blend_index == 49) {
                        if (panm->rot.delta < 0.0f) {
                            blend_index = 50;
                        }
                    }
                    PANM_PlayBlend(panm, blend_index);
                    game_DrwPlayerPreProc(game, i);
                }
            } else if (panm->blend_index >= 0) {
                PANM_ExecBlend(panm);
            }

            if (first) {
                PANM_AddTime(panm, 1e-07f);
            } else {
                PANM_AddTime(panm, 1000.0f / 50.0f);
            }
        }

        if (panm->index < 0) {
            panm->flg_trans = 0;
            game_SetPanmPlayInfo(panm, 0, 0.0f, 10000.0f, 1.0f);
            PANM_SetBlendTime(panm, 20, 20, -1);

            if (status != 6) {
                if (panm->rot.end != 0.0f) {
                    PANM_SetRotation(panm, 0.0f, 20);
                }
            }

            index = game_GetAnimIndex(game, i, status);

            if (index == 49) {
                if (panm->rot.delta < 0.0f) {
                    index = 50;
                }
            } else if (IS_SHOT_ANIM(index)) {
                PANM_SetRotationImm(panm, 0.0f);
            }
            PANM_Play(panm, index);
            game_DrwPlayerPreProc(game, i);
            PANM_AddTime(panm, 1000.0f / 50.0f);
        }

        game_WatchBall(game, plyr, animskin);
        game_MoveHair(game, plyr, animskin);

        if (panm->index >= 70 && panm->index < 233) {
            game_RotateShoulder(game, i);
            game_StretchArms(game, i);
            if ((panm->index >= 112 && panm->index < 120) || (panm->index >= 131 && panm->index < 139)
                    || (panm->index >= 150 && panm->index < 154) || (panm->index >= 203 && panm->index < 210)) {
                game_RotateLeftHand(animskin, HAND_SIGN(plyr));
            }
        }

        frame = RpAtomicGetFrame(panm->skin[0]->atomic);
        if (frame) {
            mtx = RwFrameGetMatrix(frame);
        } else {
            mtx = NULL;
        }

        if (!game->game_mode && i == 1 && (plyr->p.z > 5.0f || plyr->p.z <= -1.0f || !plyr->lock)) {
            // nothing under this test in the release; 2001, line 4756: the same
        } else {
            if (game->phase == 31) {
                if (mtx) {
                    MagVec v;
                    MagVec v2;
                    float d;
                    float min_x;
                    float max_x;
                    float min_z;
                    float max_z;
                    float x0;
                    float x1;

                    if (game->game_mode == 5 && game->phase != 33) {
                        max_x = plyr->cort->half_width - 1.0f;
                        min_z = 1.0f;
                        max_z = 3.0f;
                        min_x = -max_x;
                    } else if (game->game_mode == 3 && game->phase != 33) {
                        max_x = plyr->cort->half_width;
                        min_z = 1.0f;
                        max_z = 12.0f;
                        min_x = -max_x;
                    } else if (plyr->is_server && plyr->stat == 0) {
                        x0 = 0.4f;
                        x1 = game->cort.half_width - 0.4f;
                        if ((plyr->end && !ADVANTAGE_COURT(plyr->score))
                                || (!plyr->end && ADVANTAGE_COURT(plyr->score))) {
                            min_x = -x1;
                            max_x = -x0;
                        } else {
                            min_x = x0;
                            max_x = x1;
                        }
                        game_AdjServiceMvRange(plyr, &min_x, &max_x);
                        min_z = (game->cort.length / 2.0f + 0.6f) * END_SIGN(plyr);
                        max_z = min_z;
                    } else {
                        max_x = plyr->cort->wall.x - 2.0f;
                        if (plyr->end) {
                            max_z = -1.0f;
                            min_z = -plyr->cort->wall.z + 2.0f;
                        } else {
                            min_z = 1.0f;
                            max_z = plyr->cort->wall.z - 2.0f;
                        }
                        min_x = -max_x;
                    }
                    mtx->pos.x = MAX(min_x, MIN(max_x, mtx->pos.x));
                    mtx->pos.z = MAX(min_z, MIN(max_z, mtx->pos.z));

                    if (game->game_mode == 4) {
                        if (plyr->stat == 3) {
                            for (ii = 0; ii < 3; ii++) {
                                if (ii != i) {
                                    RwV3dSub(&v, &mtx->pos, &game->plyr[ii].p);
                                    d = Magvec_ResizeVector(&v2, &v, 0.7f * 1.02f);
                                    if (d < 0.7f) {
                                        RwV3dAdd(&mtx->pos, &game->plyr[ii].p, &v2);
                                        panm->correct_pos = mtx->pos;
                                    }
                                }
                            }
                        }
                    } else if (!game->is_singles && plyr->stat == 3) {
                        RwV3dSub(&v, &mtx->pos, &plyr->pair->p);
                        d = Magvec_ResizeVector(&v2, &v, 0.7f * 1.02f);
                        if (d < 0.7f) {
                            RwV3dAdd(&mtx->pos, &plyr->pair->p, &v2);
                            panm->correct_pos = mtx->pos;
                        }
                    }
                    RwMatrixUpdate(mtx);
                    RwFrameUpdateObjects(frame);
                }
            }
        }

        panm->skin[1]->skin->pCurrentSkeleton->pCurrentAnim = panm->skin[0]->skin->pCurrentSkeleton->pCurrentAnim;
        p1 = (RpSkinFrame *) (panm->skin[0]->skin->pCurrentSkeleton + 1);
        p2 = (RpSkinFrame *) (panm->skin[0]->skin->pCurrentSkeleton + 1)
                + panm->skin[0]->skin->pCurrentSkeleton->numBones;
        p3 = (RpSkinFrame *) (panm->skin[1]->skin->pCurrentSkeleton + 1);
        size = (int) p2 - (int) p1;
        memcpy(p3, p1, size);
        RpSkinUpdateMatrices(panm->skin[1]->skin);
        if (mtx) {
            plyr->p = mtx->pos;
        }
    }
}

/*
================
game_AnimProc

The players' part of a frame. The animations run between points and in play, and in play they are also recorded for the
replay
================
*/
void game_AnimProc(Game *game)
{
    int j;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    if (game->pause_mode & 1) {
        return;
    }
    if (game->still_flag) {
        return;
    }
    if (game->phase == 30 || game->phase == 29 || game->phase == 31 || game->phase == 33) {
        game_AnimExec(game);
    }

    if (game->phase == 31) {
        if (game->set_ball_in_hand) {
            game_SetBallInHand(game);
        }
        if (game->inchiki_ball_timer == 0) {
            game_RecordReplayAnim(game);
        }
    } else if (game->phase == 32) {
        game_ReplayAnim(game, 1);
    }
}
