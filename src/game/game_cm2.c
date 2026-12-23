// game_cm2.c -- more of the game's cameras: replays of the last shots in one go (23 to 31), and the demo's (67 to 69)
//
// game_SetReplayCalg (game_rpl.c) chooses among 23 to 26 and 28 by the number of recorded shots. Unlike those of
// game_cam.c, these cameras go through several views by themselves, one per mode, and wind the recording back where a
// moment is shown again: t frames are added to timer, rally_time and the place in the recording, and rewind_flag has
// the animations set anew.
//
// wk[0] to wk[2] are the place of the camera and wk[3] to wk[5] the point it looks at, unless a comment says otherwise.
// As in game_cam.c, z + n * END_SIGN(plyr) is n metres behind the player and z - n * END_SIGN(plyr) in front, and a
// zoom of 4.5 is 1.
//
// Locals marked "unused" are unused in the original as well: the debug info lists them.

#include "common.h"

/*
================
game_CalgReplay1

23, for a single shot: the player close up from the net, opening while the ball is hit, then the hitter again from
behind the bounce. A ball close to a line is shown once more from above, at half speed. wk[6] is the zoom
================
*/
void game_CalgReplay1(Calg *calg)
{
    Game *game;
    BALL *ball;
    PLYR *plyr;
    RwInt32 num;
    RwInt32 last_event;
    RwInt32 t;
    RwInt32 cntEnd;    // unused
    RwInt32 nearLine;
    RwInt32 pl;    // unused

    num = 0;
    last_event = 7;

    nearLine = 0;

    game = calg->ptr[0];

    game_GetRplyLastIndx(game, &last_event, &num);

    ball = &game->ball;
    plyr = &game->plyr[game->last_hitter];

    switch (calg->mode) {
    case 0:
        calg->mode = 0;
        CALG_SetDefaultFocus(calg);

        calg->wk[6] = 5.0f;
        calg->wk[7] = game->last_hit_time - game->rply_event[last_event].start;

        calg->wk[0] = plyr->p.x;
        calg->wk[1] = 1.6f;
        calg->wk[2] = 0.8f * END_SIGN(plyr);
        calg->wk[3] = ball->p.x;
        calg->wk[4] = ball->p.y;
        calg->wk[5] = ball->p.z;

        calg->timer = 0;
        calg->mode++;
        break;
    case 1:
        calg->wk[3] = plyr->p.x;
        calg->wk[4] = plyr->p.y + 1.8f;
        calg->wk[5] = plyr->p.z;
        SET_VECTOR(&calg->watch.p, calg->wk[0], calg->wk[1], calg->wk[2]);
        SET_VECTOR(&calg->watch.t, calg->wk[3], calg->wk[4], calg->wk[5]);
        SET_VECTOR(&calg->watch.yd, 0.0f, 1.0f, 0.0f);
        CALG_SetFocus(calg, calg->wk[6] * 4.5f);
        CALG_SetCamByView(calg);
        if (game->rally_time >= 20) {
            calg->wk[7] = game->last_hit_time + 30.0f - game->rally_time;

            calg->mode++;
        }
        break;
    case 2:
        SET_VECTOR(&calg->watch.p, calg->wk[0], calg->wk[1], calg->wk[2]);
        SET_VECTOR(&calg->watch.t, calg->wk[3], calg->wk[4], calg->wk[5]);
        SET_VECTOR(&calg->watch.yd, 0.0f, 1.0f, 0.0f);
        CALG_SetFocus(calg, calg->wk[6] * 4.5f);
        CALG_SetCamByView(calg);

        game_GetUpPos(&calg->wk[6], 1.0f, 0.07f);
        game_GetUpPos(&calg->wk[4], plyr->p.y + 2.0f, 0.01f);

        if (game->last_hit_time + 30 <= game->rally_time) {
            t = -30;
            game->timer += t;
            game_ReplayMoveCur(game, t);
            game->rally_time += t;
            game->rewind_flag = 1;

            calg->wk[0] = game->last_drop_p.x;
            calg->wk[1] = 0.7f;
            calg->wk[2] = game->last_drop_p.z - 3.0f * END_SIGN(plyr);

            CALG_SetFocus(calg, 0.5f * 4.5f);

            calg->mode++;
        }
        break;
    case 3:
        game_GetUpPos(&calg->wk[1], 0.4f, 0.005f);

        SET_VECTOR(&calg->watch.p, calg->wk[0], calg->wk[1], calg->wk[2]);
        SET_VECTOR(&calg->watch.t, calg->wk[3], calg->wk[4], calg->wk[5]);
        SET_VECTOR(&calg->watch.yd, 0.0f, 1.0f, 0.0f);
        CALG_SetCamByView(calg);

        nearLine = CORT_IsGiriGiriIn(game->last_drop_p.x, game->last_drop_p.z, 0.2f) & 3;
        if (nearLine && game->last_drop_time + 20 <= game->rally_time) {
            t = -25;
            game->timer += t;
            game_ReplayMoveCur(game, t);
            game->rally_time += t;
            game->rewind_flag = 1;

            if (ball->p.x < 0.0f) {
                calg->wk[0] = game->last_drop_p.x - 2.0f;
            } else {
                calg->wk[0] = game->last_drop_p.x + 2.0f;
            }
            calg->wk[1] = game->last_drop_p.y + 2.0f;

            calg->wk[2] = game->last_drop_p.z - 1.0f * END_SIGN(plyr);
            calg->wk[3] = game->last_drop_p.x;
            calg->wk[4] = game->last_drop_p.y;
            calg->wk[5] = game->last_drop_p.z;

            MAIN_SetFPS(12);

            calg->mode++;
        }
        break;
    case 4:
        SET_VECTOR(&calg->watch.p, calg->wk[0], calg->wk[1], calg->wk[2]);
        SET_VECTOR(&calg->watch.t, calg->wk[3], calg->wk[4], calg->wk[5]);
        SET_VECTOR(&calg->watch.yd, 0.0f, 1.0f, 0.0f);
        CALG_SetCamByView(calg);
        break;
    }
}

/*
================
game_CalgReplay2

24, for two shots: from the side, then the last hit from in front, from the side and from behind, one after the other,
and the bounce from the ground and from above. A ball close to a line comes down at half speed. wk[6] is how many frames
before the hit the views begin
================
*/
void game_CalgReplay2(Calg *calg)
{
    Game *game;
    BALL *ball;
    PLYR *plyr;
    RwInt32 num;
    RwInt32 last_event;
    RwInt32 nearLine;
    RwInt32 air_shot;
    float c;    // unused
    float s;    // unused
    float x;    // unused
    float z;    // unused
    float xw;    // unused
    float zw;    // unused
    RwInt32 t;

    num = 0;
    last_event = 7;

    game = calg->ptr[0];

    air_shot = game_GetRplyLastIndx(game, &last_event, &num);

    ball = &game->ball;
    plyr = &game->plyr[game->last_hitter];

    switch (calg->mode) {
    case 0:
        calg->mode = 0;
        CALG_SetDefaultFocus(calg);
        calg->timer = 0;

        calg->wk[0] = 23.0f;
        calg->wk[1] = 9.0f;
        calg->wk[2] = 0.0f;

        calg->mode++;
        break;
    case 1:
        calg->wk[3] = ball->p.x;
        calg->wk[4] = ball->p.y;
        calg->wk[5] = ball->p.z;
        SET_VECTOR(&calg->watch.p, calg->wk[0], calg->wk[1], calg->wk[2]);
        SET_VECTOR(&calg->watch.t, calg->wk[3], calg->wk[4], calg->wk[5]);
        SET_VECTOR(&calg->watch.yd, 0.0f, 1.0f, 0.0f);
        CALG_SetCamByView(calg);

        t = 10;
        calg->wk[6] = t;
        if (game->last_hit_time < t) {
            t = game->last_hit_time;
            calg->wk[6] = t;
        }
        if (game->last_hit_time - t <= game->rally_time) {
            calg->mode++;
        } else {
            break;
        }
        // fall through
    case 2:
        calg->wk[3] = (ball->p.x + plyr->p.x) / 2.0f;
        calg->wk[4] = (ball->p.y + plyr->p.y + 1.8f) / 2.0f;
        calg->wk[5] = (ball->p.z + plyr->p.z) / 2.0f;
        calg->wk[0] = plyr->p.x;
        calg->wk[1] = plyr->p.y + 3.8f;
        calg->wk[2] = plyr->p.z - 8.0f * END_SIGN(plyr);

        SET_VECTOR(&calg->watch.p, calg->wk[0], calg->wk[1], calg->wk[2]);
        SET_VECTOR(&calg->watch.t, calg->wk[3], calg->wk[4], calg->wk[5]);
        SET_VECTOR(&calg->watch.yd, 0.0f, 1.0f, 0.0f);
        CALG_SetCamByView(calg);

        if (game->last_hit_time + 5 <= game->rally_time) {
            t = (int) -(calg->wk[6] + 5.0f);
            game->timer += t;
            game_ReplayMoveCur(game, t);
            game->rally_time += t;
            game->rewind_flag = 1;

            calg->wk[3] = plyr->p.x;
            calg->wk[4] = plyr->p.y + 1.8f;
            calg->wk[5] = plyr->p.z;

            calg->mode++;
        } else {
            break;
        }
        // fall through
    case 3:
        if (plyr->p.x < 0.0f) {
            calg->wk[0] = plyr->p.x + 8.0f;
        } else {
            calg->wk[0] = plyr->p.x - 8.0f;
        }
        calg->wk[1] = plyr->p.y + 1.8f;
        calg->wk[2] = plyr->p.z - 5.0f * END_SIGN(plyr);

        SET_VECTOR(&calg->watch.p, calg->wk[0], calg->wk[1], calg->wk[2]);
        SET_VECTOR(&calg->watch.t, calg->wk[3], calg->wk[4], calg->wk[5]);
        SET_VECTOR(&calg->watch.yd, 0.0f, 1.0f, 0.0f);
        CALG_SetCamByView(calg);

        if (game->last_hit_time + 5 <= game->rally_time) {
            t = (int) -(calg->wk[6] + 5.0f);
            game->timer += t;
            game_ReplayMoveCur(game, t);
            game->rally_time += t;
            game->rewind_flag = 1;

            calg->wk[3] = (ball->p.x + plyr->p.x) / 2.0f;
            calg->wk[4] = (ball->p.y + plyr->p.y + 1.8f) / 2.0f;
            calg->wk[5] = (ball->p.z + plyr->p.z) / 2.0f;

            calg->mode++;
        } else {
            break;
        }
        // fall through
    case 4:
        if (fabsf(plyr->p.z) <= 11.885f + 1.0f) {
            calg->wk[0] = plyr->p.x;
            calg->wk[1] = plyr->p.y + 0.8f;
            calg->wk[2] = plyr->p.z + 6.0f * END_SIGN(plyr);
        } else {
            if (plyr->p.x < 0.0f) {
                calg->wk[0] = plyr->p.x + 2.0f;
            } else {
                calg->wk[0] = plyr->p.x - 2.0f;
            }
            calg->wk[1] = plyr->p.y + 8.0f;
            calg->wk[2] = plyr->p.z - 6.0f * END_SIGN(plyr);
        }

        SET_VECTOR(&calg->watch.p, calg->wk[0], calg->wk[1], calg->wk[2]);
        SET_VECTOR(&calg->watch.t, calg->wk[3], calg->wk[4], calg->wk[5]);
        SET_VECTOR(&calg->watch.yd, 0.0f, 1.0f, 0.0f);
        CALG_SetCamByView(calg);

        if (game->last_hit_time + 10 <= game->rally_time) {
            calg->mode++;
        } else {
            break;
        }
        // fall through
    case 5:
        calg->wk[3] = ball->p.x;
        calg->wk[4] = ball->p.y;
        calg->wk[5] = ball->p.z;
        calg->wk[0] = game->last_drop_p.x;
        calg->wk[1] = game->last_drop_p.y + 0.5f;
        calg->wk[2] = game->last_drop_p.z;

        SET_VECTOR(&calg->watch.p, calg->wk[0], calg->wk[1], calg->wk[2]);
        SET_VECTOR(&calg->watch.t, calg->wk[3], calg->wk[4], calg->wk[5]);
        SET_VECTOR(&calg->watch.yd, 0.0f, 1.0f, 0.0f);
        CALG_SetCamByView(calg);

        if (game->last_drop_time - 5 <= game->rally_time || fabs(ball->p.z - game->last_drop_p.z) < 2.5) {
            calg->mode++;
        } else {
            break;
        }
        // fall through
    case 6:
        nearLine = CORT_IsGiriGiriIn(game->last_drop_p.x, game->last_drop_p.z, 0.2f) & 3;
        calg->wk[0] = game->last_drop_p.x;
        if (nearLine) {
            MAIN_SetFPS(12);
            calg->wk[1] = game->last_drop_p.y + 5.5f;
            calg->wk[2] = game->last_drop_p.z + 5.0f * END_SIGN(plyr);
            calg->wk[3] = game->last_drop_p.x;
            calg->wk[4] = game->last_drop_p.y;
            calg->wk[5] = game->last_drop_p.z;
        } else {
            calg->wk[1] = game->last_drop_p.y + 15.0f;
            calg->wk[2] = game->last_drop_p.z + 18.0f * END_SIGN(plyr);
            calg->wk[3] = ball->p.x;
            calg->wk[4] = ball->p.y;
            calg->wk[5] = ball->p.z;
        }
        SET_VECTOR(&calg->watch.p, calg->wk[0], calg->wk[1], calg->wk[2]);
        SET_VECTOR(&calg->watch.t, calg->wk[3], calg->wk[4], calg->wk[5]);
        SET_VECTOR(&calg->watch.yd, 0.0f, 1.0f, 0.0f);
        CALG_SetCamByView(calg);
    }
}

/*
================
game_CalgReplay3

25: from the side, then the last hitter from in front. At the hit everything stands still while the camera turns half
round the player; then the bounce, from high up behind it and again from the hitter's side. wk[6] and wk[7] are the
angle and its step
================
*/
void game_CalgReplay3(Calg *calg)
{
    Game *game;
    BALL *ball;
    PLYR *plyr;
    RwInt32 num;
    RwInt32 last_event;
    float c;
    float s;
    float x;
    float z;
    float xw;
    float zw;
    float angle;
    float add;
    RwInt32 t;

    num = 0;
    last_event = 7;

    angle = 0.0f;
    add = -7.5f;

    game = calg->ptr[0];

    game_GetRplyLastIndx(game, &last_event, &num);

    ball = &game->ball;
    plyr = &game->plyr[game->last_hitter];

    switch (calg->mode) {
    case 0:
        calg->mode = 0;
        CALG_SetDefaultFocus(calg);
        calg->mode++;
        calg->timer = 0;

        calg->wk[0] = 20.0f;
        calg->wk[1] = 5.0f;
        calg->wk[2] = 0.0f;
        break;
    case 1:
        calg->wk[3] = ball->p.x;
        calg->wk[4] = ball->p.y;
        calg->wk[5] = ball->p.z;
        SET_VECTOR(&calg->watch.p, calg->wk[0], calg->wk[1], calg->wk[2]);
        SET_VECTOR(&calg->watch.t, calg->wk[3], calg->wk[4], calg->wk[5]);
        SET_VECTOR(&calg->watch.yd, 0.0f, 1.0f, 0.0f);
        CALG_SetCamByView(calg);

        if (game->rply_event[last_event - 1].start <= game->rally_time) {
            calg->mode++;
        } else {
            break;
        }
        // fall through
    case 2:
        calg->wk[3] = (ball->p.x + plyr->p.x) / 2.0f;
        calg->wk[4] = (ball->p.y + plyr->p.y + 1.8f) / 2.0f;
        calg->wk[5] = (ball->p.z + plyr->p.z) / 2.0f;
        calg->wk[0] = ball->p.x;
        if (fabs(plyr->p.x) < 3.0) {
            calg->wk[1] = ball->p.y + 3.8f;
        } else {
            calg->wk[1] = ball->p.y + 0.8f;
        }
        calg->wk[2] = ball->p.z - 6.0f * END_SIGN(plyr);

        SET_VECTOR(&calg->watch.p, calg->wk[0], calg->wk[1], calg->wk[2]);
        SET_VECTOR(&calg->watch.t, calg->wk[3], calg->wk[4], calg->wk[5]);
        SET_VECTOR(&calg->watch.yd, 0.0f, 1.0f, 0.0f);
        CALG_SetCamByView(calg);

        if (game->last_hit_time - 2 <= game->rally_time) {
            game->still_flag = 1;
            calg->wk[6] = 0.0f;

            calg->wk[7] = add;
            switch (END_SIGN(plyr)) {
            case 1:
                if (plyr->p.x < 0.0f) {
                    calg->wk[7] *= -1.0f;
                }
                break;
            case -1:
                if (plyr->p.x > 0.0f) {
                    calg->wk[7] *= -1.0f;
                }
            }

            calg->mode++;
        } else {
            break;
        }
        // fall through
    case 3:
        c = cos(calg->wk[6] * 3.14159f / 180.0f);
        s = sin(calg->wk[6] * 3.14159f / 180.0f);

        z = calg->wk[2] - plyr->p.z;
        x = calg->wk[0] - plyr->p.x;

        zw = z * c - x * s;
        xw = z * s + x * c;

        zw += plyr->p.z;
        xw += plyr->p.x;

        SET_VECTOR(&calg->watch.p, xw, calg->wk[1], zw);
        SET_VECTOR(&calg->watch.t, calg->wk[3], calg->wk[4], calg->wk[5]);
        SET_VECTOR(&calg->watch.yd, 0.0f, 1.0f, 0.0f);
        CALG_SetCamByView(calg);

        calg->wk[6] += calg->wk[7];

        angle = calg->wk[6];

        if (angle < 0.0f) {
            angle *= -1.0f;
        }
        if (angle >= 180.0f) {
            if (game->last_drop_p.x < 0.0f) {
                calg->wk[0] = game->last_drop_p.x - 2.0f;
            } else {
                calg->wk[0] = game->last_drop_p.x + 2.0f;
            }
            calg->wk[1] = game->last_drop_p.y + 5.0f;
            calg->wk[2] = game->last_drop_p.z - 10.0f * END_SIGN(plyr);

            calg->mode++;
        } else if (angle >= 120.0f) {
            game->still_flag = 0;
        }
        break;
    case 4:
        calg->wk[3] = (game->last_drop_p.x + plyr->p.x) / 2.0f;
        calg->wk[4] = (game->last_drop_p.y + plyr->p.y) / 2.0f;
        calg->wk[5] = (game->last_drop_p.z + plyr->p.z) / 2.0f;

        SET_VECTOR(&calg->watch.p, calg->wk[0], calg->wk[1], calg->wk[2]);
        SET_VECTOR(&calg->watch.t, calg->wk[3], calg->wk[4], calg->wk[5]);
        SET_VECTOR(&calg->watch.yd, 0.0f, 1.0f, 0.0f);
        CALG_SetCamByView(calg);

        if (game->last_drop_time <= game->rally_time) {
            t = -5;
            game->timer += t;
            game_ReplayMoveCur(game, t);
            game->rally_time += t;
            game->rewind_flag = 1;

            calg->wk[3] = game->last_drop_p.x;
            calg->wk[4] = game->last_drop_p.y;
            calg->wk[5] = game->last_drop_p.z;

            calg->wk[1] = 2.0f;
            calg->wk[2] = game->last_drop_p.z + 10.0f * END_SIGN(plyr);
            calg->wk[0] = 0.0f;

            calg->mode++;
        }
        break;
    case 5:
        SET_VECTOR(&calg->watch.p, calg->wk[0], calg->wk[1], calg->wk[2]);
        SET_VECTOR(&calg->watch.t, calg->wk[3], calg->wk[4], calg->wk[5]);
        SET_VECTOR(&calg->watch.yd, 0.0f, 1.0f, 0.0f);
        CALG_SetCamByView(calg);
    }
}

/*
================
game_CalgReplay4

26, for four shots: each hitter in turn from behind, at last moving with the ball. Halfway through the last shot but one
it changes to the last hitter, from in front, and shows the hit again from high up behind the other end. wk[7] counts
the shots
================
*/
void game_CalgReplay4(Calg *calg)
{
    Game *game;
    BALL *ball;
    PLYR *plyr;
    PLYR *plyr2;
    PLYR *now_plyr;
    RwInt32 num;
    RwInt32 last_event;
    RwInt32 t;
    RwInt32 numEv;
    RwInt32 subEv;

    plyr2 = NULL;
    now_plyr = NULL;
    num = 0;
    last_event = 7;

    game = calg->ptr[0];

    game_GetRplyLastIndx(game, &last_event, &num);

    ball = &game->ball;
    plyr = &game->plyr[game->last_hitter];

    switch (calg->mode) {
    case 0:
        calg->mode = 0;
        CALG_SetDefaultFocus(calg);

        calg->timer = 0;

        calg->wk[0] = 0.0f;
        calg->wk[1] = 5.0f;
        calg->wk[3] = ball->p.x;
        calg->wk[4] = ball->p.y;
        calg->wk[5] = ball->p.z;

        calg->wk[7] = num - 1;

        calg->mode++;
        // fall through
    case 1:
        numEv = last_event - (int) calg->wk[7];
        if (numEv < 0) {
            break;
        }
        now_plyr = &game->plyr[game->rply_event[numEv].plyr_no];

        calg->wk[3] = now_plyr->p.x + (ball->p.x - now_plyr->p.x) / 2.0f;
        calg->wk[4] = (now_plyr->p.y + 1.8f + ball->p.y) / 2.0f;
        calg->wk[5] = (now_plyr->p.z + ball->p.z) / 2.0f;

        calg->wk[2] = now_plyr->p.z + 8.0f * END_SIGN(now_plyr);

        SET_VECTOR(&calg->watch.p, calg->wk[0], calg->wk[1], calg->wk[2]);
        SET_VECTOR(&calg->watch.t, calg->wk[3], calg->wk[4], calg->wk[5]);
        SET_VECTOR(&calg->watch.yd, 0.0f, 1.0f, 0.0f);
        CALG_SetCamByView(calg);

        if (calg->wk[7] <= 2.0f) {
            if (fabs(now_plyr->p.z - ball->p.z) > 2.0) {
                break;
            }
            calg->wk_v0.x = calg->wk[3] - ball->p.x;
            calg->wk_v0.y = calg->wk[4] - ball->p.y;
            calg->wk_v0.z = calg->wk[5] - ball->p.z;
            calg->wk_v1.x = calg->wk[0] - ball->p.x;
            calg->wk_v1.y = calg->wk[1] - ball->p.y;
            calg->wk_v1.z = calg->wk[2] - ball->p.z;

            calg->mode++;
        } else if (game->rply_event[numEv].end <= game->rally_time
                || game->rply_event[numEv + 1].start <= game->rally_time) {
            calg->wk[7]--;
        }
        break;
    case 2:
        calg->wk[0] = ball->p.x + calg->wk_v1.x;

        calg->wk[2] = ball->p.z + calg->wk_v1.z;

        calg->wk[3] = ball->p.x + calg->wk_v0.x;
        calg->wk[4] = ball->p.y + calg->wk_v0.y;
        if (calg->wk[4] < 1.0f) {
            calg->wk[4] = 1.0f;
        }
        calg->wk[5] = ball->p.z + calg->wk_v0.z;

        subEv = (game->rply_event[last_event - 1].end - game->rply_event[last_event - 1].start) / 2;

        if (game->rply_event[last_event - 1].end - subEv <= game->rally_time) {
            t = -10;
            game->timer += t;
            game_ReplayMoveCur(game, t);
            game->rally_time += t;
            game->rewind_flag = 1;

            calg->wk[3] = 0.0f;
            calg->wk[4] = 0.0f;
            calg->wk[5] = 0.0f;

            calg->mode++;
            break;
        }
        SET_VECTOR(&calg->watch.p, calg->wk[0], calg->wk[1], calg->wk[2]);
        SET_VECTOR(&calg->watch.t, calg->wk[3], calg->wk[4], calg->wk[5]);
        SET_VECTOR(&calg->watch.yd, 0.0f, 1.0f, 0.0f);
        CALG_SetCamByView(calg);
        break;
    case 3:
        calg->mode++;
        // fall through
    case 4:
        if (game->last_hit_time + 20 <= game->rally_time) {
            t = -15;
            game->timer += t;
            game_ReplayMoveCur(game, t);
            game->rally_time += t;
            game->rewind_flag = 1;

            calg->wk[0] = 0.0f;
            calg->wk[1] = 9.1f;
            calg->wk[2] = -25.2f * END_SIGN(plyr);

            SET_VECTOR(&calg->wk_v0, 0.0f, 0.0f, 0.0f);
            SET_VECTOR(&calg->watch.t, ball->p.x, ball->p.y, ball->p.z);

            calg->mode++;
            break;
        }
        calg->wk[0] = plyr->p.x;
        calg->wk[1] = plyr->p.y + 1.0f;
        calg->wk[2] = plyr->p.z - 9.0f * END_SIGN(plyr);

        calg->wk[3] = ball->p.x - (ball->p.x - plyr->p.x) / 2.0f;
        calg->wk[4] = (ball->p.y + plyr->p.y + 1.8f) / 2.0f;
        calg->wk[5] = plyr->p.z;

        SET_VECTOR(&calg->watch.p, calg->wk[0], calg->wk[1], calg->wk[2]);
        SET_VECTOR(&calg->watch.t, calg->wk[3], calg->wk[4], calg->wk[5]);
        SET_VECTOR(&calg->watch.yd, 0.0f, 1.0f, 0.0f);
        CALG_SetCamByView(calg);
        break;
    case 5:
        RwV3dSub(&calg->wk_v1, &ball->p, &calg->wk_v0);
        RwV3dScale(&calg->wk_v1, &calg->wk_v1, 0.3f);
        RwV3dAdd(&calg->wk_v0, &calg->wk_v0, &calg->wk_v1);

        SET_VECTOR(&calg->watch.p, calg->wk[0], calg->wk[1], calg->wk[2]);
        calg->watch.t = calg->wk_v0;
        SET_VECTOR(&calg->watch.yd, 0.0f, 1.0f, 0.0f);
        CALG_SetCamByView(calg);
    }
}

/*
================
game_CalgReplay5

27, not chosen by game_SetReplayCalg: turns slowly round the last hitter, high up, then drifts after the ball. wk[6] is
the angle
================
*/
void game_CalgReplay5(Calg *calg)
{
    Game *game;
    BALL *ball;
    PLYR *plyr;
    RwInt32 num;
    RwInt32 last_event;
    RwInt32 cntEnd;
    float c;
    float s;
    float x;
    float z;
    float xw;
    float zw;

    num = 0;
    last_event = 7;
    cntEnd = 0;

    game = calg->ptr[0];

    game_GetRplyLastIndx(game, &last_event, &num);

    ball = &game->ball;
    plyr = &game->plyr[game->last_hitter];

    switch (calg->mode) {
    case 0:
        CALG_SetDefaultFocus(calg);
        calg->mode++;
        calg->timer = 0;
        break;
    case 1:
        SET_VECTOR(&calg->watch.p, plyr->p.x + 5.0f, 3.0f, plyr->p.z + 5.0f * END_SIGN(plyr));
        SET_VECTOR(&calg->watch.t, calg->wk[3], calg->wk[4], calg->wk[5]);
        SET_VECTOR(&calg->watch.yd, 0.0f, 1.0f, 0.0f);
        CALG_SetCamByView(calg);

        calg->wk[3] = ball->p.x;
        calg->wk[4] = ball->p.y;
        calg->wk[5] = ball->p.z;

        if (game->rply_event[last_event].start - 10 <= game->rally_time) {
            calg->wk[6] = 0.0f;

            calg->wk[1] = 10.0f;

            calg->mode++;
        }
        break;
    case 2:
        c = cos(calg->wk[6] * 3.14159f / 180.0f);
        s = sin(calg->wk[6] * 3.14159f / 180.0f);

        switch (END_SIGN(plyr)) {
        case 1:
            z = cos(225.0f * 3.14159f / 180.0f) * 10.0f;
            x = sin(225.0f * 3.14159f / 180.0f) * 10.0f;
            break;
        case -1:
            z = cos(45.0f * 3.14159f / 180.0f) * 10.0f;
            x = sin(45.0f * 3.14159f / 180.0f) * 10.0f;
        }

        zw = z * c - x * s;
        xw = z * s + x * c;

        zw += plyr->p.z;
        xw += plyr->p.x;

        calg->wk[3] = ball->p.x;
        calg->wk[4] = ball->p.y;
        calg->wk[5] = ball->p.z;

        SET_VECTOR(&calg->watch.p, xw, calg->wk[1], zw);

        SET_VECTOR(&calg->watch.t, calg->wk[3], calg->wk[4], calg->wk[5]);
        SET_VECTOR(&calg->watch.yd, 0.0f, 1.0f, 0.0f);
        CALG_SetCamByView(calg);

        calg->wk[6] += 1.0f;

        if (game->last_hit_time <= game->rally_time) {
            calg->wk[0] = xw;
            calg->wk[2] = zw;

            calg->mode++;
        }
        break;
    case 3:
        calg->wk[3] = ball->p.x;
        calg->wk[4] = ball->p.y;
        calg->wk[5] = ball->p.z;

        SET_VECTOR(&calg->watch.p, calg->wk[0], calg->wk[1], calg->wk[2]);
        SET_VECTOR(&calg->watch.t, calg->wk[3], calg->wk[4], calg->wk[5]);
        SET_VECTOR(&calg->watch.yd, 0.0f, 1.0f, 0.0f);
        CALG_SetCamByView(calg);

        game_GetUpPos(&calg->wk[0], ball->p.x, 0.1f);
        game_GetUpPos(&calg->wk[1], ball->p.y, 0.1f);
        game_GetUpPos(&calg->wk[2], ball->p.z, 0.1f);
        break;
    }
}

/*
================
game_CalgReplay6

28, for long rallies and balls close to a line: each hitter from behind and low, mode going from shot to shot, then the
last ball from beside its bounce, once more from above if it was close to a line. Mode 255, when nobody reached the last
ball: from the net. wk[6] is how many shots are left, and wk[7] the zoom
================
*/
void game_CalgReplay6(Calg *calg)
{
    Game *game;
    BALL *ball;
    PLYR *plyr;
    PLYR *plyr2;    // unused
    RwInt32 air_shot;
    RwInt32 num;
    RwInt32 last_event;
    RwInt32 t;
    RwInt32 cntEnd;    // unused
    RwInt32 subMotion;
    int plno;
    int plnum;

    num = 0;
    last_event = 7;

    plno = 0;
    plnum = 0;

    game = calg->ptr[0];

    air_shot = game_GetRplyLastIndx(game, &last_event, &num);

    ball = &game->ball;

    calg->wk[6] = num - calg->mode;

    plnum = last_event - (int) calg->wk[6];

    if (calg->wk[6] > 0.0f && calg->wk[6] <= last_event) {
        plno = game->rply_event[last_event - (int) calg->wk[6]].plyr_no;

        plyr = &game->plyr[game->rply_event[last_event - (int) calg->wk[6]].plyr_no];
    } else {
        plyr = &game->plyr[game->last_hitter];
    }

    if (air_shot > 0) {
        calg->mode = 255;
    }

    switch (calg->mode) {
    case 0:
        calg->mode = 0;
        CALG_SetDefaultFocus(calg);

        calg->wk[7] = 1.0f;

        calg->wk[1] = 0.3f;

        calg->timer = 0;
        calg->mode++;
        break;
    case 1:
        calg->wk[0] = plyr->p.x;
        calg->wk[2] = plyr->p.z + 3.2f * END_SIGN(plyr);
        calg->wk[1] = 3.0f - ball->p.y;
        if (calg->wk[1] < 0.2f) {
            calg->wk[1] = 0.2f;
        }
        calg->wk[3] = ball->p.x - (ball->p.x - plyr->p.x) / 2.0f;
        calg->wk[4] = (ball->p.y + plyr->p.y + 1.8f) / 2.0f;
        if (calg->wk[4] < 0.2f) {
            calg->wk[4] = 0.2f;
        }
        calg->wk[5] = ball->p.z - (ball->p.z - plyr->p.z) / 2.0f;

        if (fabs(plyr->p.z) > 11.885f) {
            calg->wk[7] = fabs(plyr->p.z) - 11.885f + 0.3f;
            if (calg->wk[7] > 1.5f) {
                calg->wk[7] = 1.5f;
            }
        } else {
            calg->wk[7] = 0.3f;
        }
        SET_VECTOR(&calg->watch.p, calg->wk[0], calg->wk[1], calg->wk[2]);
        SET_VECTOR(&calg->watch.t, calg->wk[3], calg->wk[4], calg->wk[5]);
        SET_VECTOR(&calg->watch.yd, 0.0f, 1.0f, 0.0f);
        CALG_SetFocus(calg, calg->wk[7] * 4.5f);
        CALG_SetCamByView(calg);

        if (num < 3) {
            calg->mode = 255;
        } else if (game->rply_event[last_event - 2].start <= game->rally_time) {
            calg->wk[0] = 0.0f;
            calg->wk[1] = 2.4f;
            calg->wk[2] = 14.8f * END_SIGN(plyr);

            calg->wk_v0.x = calg->wk[0] - ball->p.x;
            calg->wk_v0.y = calg->wk[1] - ball->p.y;
            calg->wk_v0.z = calg->wk[2] - ball->p.z;

            calg->mode++;
        } else {
            break;
        }
        // fall through
    case 2:
        calg->wk[0] = plyr->p.x;
        calg->wk[1] = plyr->p.y + 3.8f;
        calg->wk[2] = plyr->p.z + 3.0f * END_SIGN(plyr);
        calg->wk[3] = ball->p.x;
        calg->wk[4] = ball->p.y;
        calg->wk[5] = ball->p.z;

        SET_VECTOR(&calg->watch.p, calg->wk[0], calg->wk[1], calg->wk[2]);
        SET_VECTOR(&calg->watch.t, calg->wk[3], calg->wk[4], calg->wk[5]);
        SET_VECTOR(&calg->watch.yd, 0.0f, 1.0f, 0.0f);
        CALG_SetFocus(calg, 0.3f * 4.5f);
        CALG_SetCamByView(calg);

        if (num == 1 || game->rply_event[last_event - 1].start <= game->rally_time) {
            if (game->last_drop_p.x < 0.0f) {
                calg->wk[0] = game->last_drop_p.x - 3.0f;
            } else {
                calg->wk[0] = game->last_drop_p.x + 3.0f;
            }
            calg->wk[1] = game->last_drop_p.y + 3.0f;
            calg->wk[2] = game->last_drop_p.z - 2.0f * END_SIGN(plyr);

            calg->wk[7] = 0.35f;

            calg->mode++;
        } else {
            break;
        }
        // fall through
    case 3:
        calg->wk[3] = ball->p.x;
        calg->wk[4] = ball->p.y;
        calg->wk[5] = ball->p.z;

        SET_VECTOR(&calg->watch.p, calg->wk[0], calg->wk[1], calg->wk[2]);
        SET_VECTOR(&calg->watch.t, calg->wk[3], calg->wk[4], calg->wk[5]);
        SET_VECTOR(&calg->watch.yd, 0.0f, 1.0f, 0.0f);
        CALG_SetFocus(calg, calg->wk[7] * 4.5f);
        CALG_SetCamByView(calg);

        if (game->rply_event[last_event].start <= game->rally_time) {
            subMotion = game->last_hit_time - game->rply_event[last_event].start;
            game_GetUpPos(&calg->wk[7], 2.0f, 0.02f);
        }

        if (!CORT_IsGiriGiriIn(game->last_drop_p.x, game->last_drop_p.z, 0.2f)) {
            break;
        }
        if (game->last_drop_time <= game->rally_time) {
            t = -10;
            game->timer += t;
            game_ReplayMoveCur(game, t);
            game->rally_time += t;
            game->rewind_flag = 1;

            calg->wk[1] = game->last_drop_p.y + 4.0f;
            calg->wk[2] = game->last_drop_p.z;

            calg->mode++;
        } else {
            break;
        }
        // fall through
    case 4:
        calg->wk[3] = game->last_drop_p.x;
        calg->wk[4] = game->last_drop_p.y;
        calg->wk[5] = game->last_drop_p.z;

        SET_VECTOR(&calg->watch.p, calg->wk[0], calg->wk[1], calg->wk[2]);
        SET_VECTOR(&calg->watch.t, calg->wk[3], calg->wk[4], calg->wk[5]);
        SET_VECTOR(&calg->watch.yd, 0.0f, 1.0f, 0.0f);
        CALG_SetFocus(calg, 4.5f);
        CALG_SetCamByView(calg);

        game_GetUpPos(&calg->wk[1], 1.0f, 0.03f);
        break;
    case 255:
        plyr = &game->plyr[game->last_hitter];

        calg->wk[0] = 0.0f;
        calg->wk[1] = 2.6f;
        calg->wk[2] = 0.0f;

        calg->wk[3] = ball->p.x;
        calg->wk[4] = ball->p.y;
        calg->wk[5] = ball->p.z;

        SET_VECTOR(&calg->watch.p, calg->wk[0], calg->wk[1], calg->wk[2]);
        SET_VECTOR(&calg->watch.t, calg->wk[3], calg->wk[4], calg->wk[5]);
        SET_VECTOR(&calg->watch.yd, 0.0f, 1.0f, 0.0f);
        CALG_SetFocus(calg, 4.5f);
        CALG_SetCamByView(calg);

        game_GetUpPos(&calg->wk[1], 1.0f, 0.03f);
        break;
    }
}

/*
================
game_CalgReplay7

29, not chosen by game_SetReplayCalg: from 64 m above the court down to the last hitter, turning upright on the way, and
on to the bounce. wk[6] is how many frames a move takes, and wk[7] how much the picture still lies on its side
================
*/
void game_CalgReplay7(Calg *calg)
{
    Game *game;
    BALL *ball;
    PLYR *plyr;
    RwInt32 num;
    RwInt32 last_event;
    RwInt32 cntEnd;
    float subFrame;

    num = 0;
    last_event = 7;
    cntEnd = 0;
    subFrame = 0.0f;

    game = calg->ptr[0];
    ball = &game->ball;
    plyr = &game->plyr[game->last_hitter];

    game_GetRplyLastIndx(game, &last_event, &num);

    switch (calg->mode) {
    case 0:
        CALG_SetDefaultFocus(calg);
        calg->mode++;
        calg->timer = 0;
        calg->wk[0] = 0.0f;
        calg->wk[1] = 64.0f;
        calg->wk[2] = 0.0f;

        calg->wk[3] = 0.0f;
        calg->wk[4] = 0.0f;
        calg->wk[5] = 0.0f;

        calg->wk[7] = 1.0f;
        break;
    case 1:
        SET_VECTOR(&calg->watch.p, calg->wk[0], calg->wk[1], calg->wk[2]);
        SET_VECTOR(&calg->watch.t, calg->wk[3], calg->wk[4], calg->wk[5]);
        SET_VECTOR(&calg->watch.yd, calg->wk[7], 0.0f, 0.0f);
        CALG_SetCamByView(calg);

        if (num == 1 || game->rply_event[last_event - 1].start <= game->rally_time) {
            subFrame = game->last_hit_time - game->rply_event[last_event].start;
            calg->wk[6] = game->last_hit_time - subFrame / 2.0f - game->rally_time;

            if (calg->wk[6] <= 0.0f) {
                calg->wk[6] = 1.0f;
            }
            calg->mode++;
        }
        break;
    case 2:
        cntEnd += game_GetUpPos(&calg->wk[1], 2.0f, 62.0f / calg->wk[6]);

        if (calg->wk[7] < 0.5f) {
            cntEnd += game_GetUpPos(&calg->wk[7], 0.0f, 1.0f / calg->wk[6]);
        } else {
            calg->wk[7] -= 0.02f;
        }

        cntEnd += game_GetUpPos(&calg->wk[3], plyr->p.x, plyr->p.x / calg->wk[6]);
        cntEnd += game_GetUpPos(&calg->wk[4], plyr->p.y + 1.8f, (plyr->p.y + 1.8f) / calg->wk[6]);
        cntEnd += game_GetUpPos(&calg->wk[5], plyr->p.z, plyr->p.z / calg->wk[6]);

        SET_VECTOR(&calg->watch.p, 0.0f, calg->wk[1], calg->wk[2]);
        SET_VECTOR(&calg->watch.t, calg->wk[3], calg->wk[4], calg->wk[5]);
        // the next line overwrites this one
        SET_VECTOR(&calg->watch.yd, 0.0f, calg->wk[7] * END_SIGN(plyr),
                (1.0f - calg->wk[7]) * END_SIGN(plyr));
        SET_VECTOR(&calg->watch.yd, calg->wk[7], 1.0f - calg->wk[7], 0.0f);
        CALG_SetCamByView(calg);

        subFrame = game->last_hit_time - game->rply_event[last_event].start;
        if (game->last_hit_time - subFrame / 2.0f <= game->rally_time) {
            calg->wk[6] = game->last_hit_time - game->rally_time;
            if (calg->wk[6] <= 0.0f) {
                calg->wk[6] = 1.0f;
            }
            calg->mode++;
        }
        break;
    case 3:
        SET_VECTOR(&calg->watch.p, calg->wk[0], calg->wk[1], calg->wk[2]);
        SET_VECTOR(&calg->watch.t, calg->wk[3], calg->wk[4], calg->wk[5]);
        SET_VECTOR(&calg->watch.yd, 0.0f, 1.0f, 0.0f);
        CALG_SetCamByView(calg);

        game_GetUpPos(&calg->wk[3], ball->p.x, (calg->wk[3] - ball->p.x) / calg->wk[6]);
        game_GetUpPos(&calg->wk[4], ball->p.y, (calg->wk[4] - ball->p.y) / calg->wk[6]);
        game_GetUpPos(&calg->wk[5], ball->p.z, (calg->wk[5] - ball->p.z) / calg->wk[6]);

        game_GetUpPos(&calg->wk[0], game->last_drop_p.x, (calg->wk[0] - game->last_drop_p.x) / calg->wk[6]);
        game_GetUpPos(&calg->wk[1], 2.0f, (calg->wk[1] - 2.0f) / calg->wk[6]);
        game_GetUpPos(&calg->wk[2], game->last_drop_p.z - 5.0f * END_SIGN(plyr),
                (calg->wk[2] - (game->last_drop_p.z - 5.0f * END_SIGN(plyr))) / calg->wk[6]);

        if (game->last_hit_time <= game->rally_time) {
            calg->wk[6] = game->last_drop_time - game->rally_time;
            if (calg->wk[6] <= 0.0f) {
                calg->wk[6] = 1.0f;
            }
            calg->mode++;
        }
        break;
    case 4:
        calg->wk[3] = ball->p.x;
        calg->wk[4] = ball->p.y;
        calg->wk[5] = ball->p.z;

        SET_VECTOR(&calg->watch.p, calg->wk[0], calg->wk[1], calg->wk[2]);
        SET_VECTOR(&calg->watch.t, calg->wk[3], calg->wk[4], calg->wk[5]);
        SET_VECTOR(&calg->watch.yd, 0.0f, 1.0f, 0.0f);
        CALG_SetCamByView(calg);

        game_GetUpPos(&calg->wk[0], game->last_drop_p.x, (calg->wk[0] - game->last_drop_p.x) / calg->wk[6]);
        game_GetUpPos(&calg->wk[1], 1.8f, (calg->wk[1] - 1.8f) / calg->wk[6]);
        game_GetUpPos(&calg->wk[2], game->last_drop_p.z - 5.0f * END_SIGN(plyr),
                (calg->wk[2] - (game->last_drop_p.z - 5.0f * END_SIGN(plyr))) / calg->wk[6]);

        if (game->last_drop_time <= game->rally_time) {
            calg->mode++;
        }
        break;
    case 5:
        SET_VECTOR(&calg->watch.p, calg->wk[0], calg->wk[1], calg->wk[2]);
        SET_VECTOR(&calg->watch.t, game->last_drop_p.x, game->last_drop_p.y, game->last_drop_p.z);
        SET_VECTOR(&calg->watch.yd, 0.0f, 1.0f, 0.0f);
        CALG_SetCamByView(calg);
    }
}

/*
================
game_CalgReplay8_C1

The last hitter from in front, near the ground and tilted, then the ball from behind its bounce, where the view opens
from 74 to 89 degrees. wk[1] is the zoom there
================
*/
void game_CalgReplay8_C1(RwInt32 last_event, Calg *calg, Game *game)
{
    RwInt32 y;
    BALL *ball = &game->ball;
    PLYR *plyr = &game->plyr[game->last_hitter];
    float angle;

    switch (calg->mode & 0xFFFF) {
    case 2:
        calg->watch.p = ball->p;
        if (plyr->p.x < 0.0f) {
            SET_VECTOR(&calg->watch.p, plyr->p.x + 8.2f, 0.5f, plyr->p.z - 8.2f * END_SIGN(plyr));
            SET_VECTOR(&calg->watch.yd, cosf(DEG2RAD(110.0f)), sinf(DEG2RAD(110.0f)), 0.0f);
        } else {
            SET_VECTOR(&calg->watch.p, plyr->p.x - 8.2f, 0.5f, plyr->p.z - 8.2f * END_SIGN(plyr));
            SET_VECTOR(&calg->watch.yd, cosf(DEG2RAD(70.0f)), sinf(DEG2RAD(70.0f)), 0.0f);
        }
        calg->mode++;
        // fall through
    case 3:
        y = 1;
        SET_VECTOR(&calg->watch.t, plyr->p.x, y, plyr->p.z);
        CALG_SetFocus(calg, FOV2FOCUS(74.0f) * 4.5f);
        CALG_SetCamByView(calg);
        if (game->last_hit_time <= game->rally_time) {
            RwV3dSub(&calg->wk_v0, &game->last_drop_p, &plyr->p);
            angle = RAD2DEG(atan2f(calg->wk_v0.x, calg->wk_v0.z));
            calg->wk_v1.x = game->last_drop_p.x + sinf(DEG2RAD(angle)) * 5.0f;
            calg->wk_v1.z = game->last_drop_p.z + cosf(DEG2RAD(angle)) * 5.0f;
            calg->wk_v1.y = 0.5f;
            calg->watch.p = calg->wk_v1;

            calg->wk[0] = 74.0f;
            calg->mode++;
        }
        break;
    case 4:
        CALG_SetFocus(calg, FOV2FOCUS(74.0f) * 4.5f);
        CALG_SetCamByView(calg);
        if (game->last_drop_time <= game->rally_time) {
            calg->wk[1] = FOV2FOCUS(74.0f);
            calg->mode++;
        }
        break;
    case 5:
        CALG_SetFocus(calg, calg->wk[1] * 4.5f);
        CALG_SetCamByView(calg);
        game_GetUpPos(&calg->wk[1], FOV2FOCUS(89.0f), 0.03f);
        break;
    }
}

/*
================
game_CalgReplay8_C2

A second version of it that was never written
================
*/
void game_CalgReplay8_C2(RwInt32 last_event, Calg *calg, Game *game)
{
    BALL *ball = &game->ball;
    PLYR *plyr = &game->plyr[game->last_hitter];

    switch (calg->mode & 0xFFFF) {
    case 2:
        calg->mode++;
        break;
    }
}

/*
================
game_CalgReplay8

30, not chosen by game_SetReplayCalg: the lower half of mode is the step, and the upper half says which function of
LpCalgReplay8 shows the shot
================
*/
void game_CalgReplay8(Calg *calg)
{
    RwInt32 t;
    RwInt32 num;
    RwInt32 last_event = 7;
    void (*LpCalgReplay8[2])() = { game_CalgReplay8_C1, game_CalgReplay8_C2 };
    static RwInt32 stop;    // unused
    static RwInt32 btn;    // unused
    static RwInt32 btn2;    // unused
    static BOOL debug = 0;    // unused
    static RwInt32 timer = -1;    // unused
    static RwInt32 rtimer = -1;    // unused
    static float add[2];    // unused
    Game *game;
    union { RwInt32 _32; RwInt16 _16[2]; } mode;

    game = calg->ptr[0];

    game_GetRplyLastIndx(game, &last_event, &num);

    switch (calg->mode & 0xFFFF) {
    case 0:
        CALG_SetDefaultFocus(calg);

        calg->mode++;
        break;
    case 1:
        // t is not used
        if (game->last_drop_time < 1000 || num < 2) {
            t = last_event;
        } else {
            t = last_event - 1;
        }

        calg->mode++;
        calg->mode = calg->mode;    // guess: entry 0 of LpCalgReplay8 was put into the upper half here
        // fall through
    default:
        mode._32 = calg->mode;
        if (mode._16[1] >= 2) {
            break;
        }
        LpCalgReplay8[mode._16[1]](last_event, calg, game);
    }
}

/*
================
game_CalgReplay9

31, not chosen by game_SetReplayCalg: the whole court from behind the near end. Does not move
================
*/
void game_CalgReplay9(Calg *calg)
{
    Game *game;

    game = calg->ptr[0];
    if (calg->mode == 0) {
        CALG_SetDefaultFocus(calg);
        SET_VECTOR(&calg->cam->p, 0.0f, 9.0f, 17.0f);
        SET_VECTOR(&calg->cam->r, 23.0f, 180.0f, 0.0f);
        calg->mode++;
    }
}

/*
================
game_CalgDemoReplay00

67: the first demo. cc lists the scenes for game_CalgControl, up to a frame of -1, and snd_tbl the sounds and when to
play them; -1 is none. wk[0] is the scene, wk[1] its frame and wk[2] the next sound. cc is filled anew in every frame,
so game_CalgControl may change it
================
*/
void game_CalgDemoReplay00(Calg *calg)
{
    RwInt32 idx;
    RwInt32 i;    // unused
    Game *game = calg->ptr[0];
    BALL *ball;    // unused
    PLYR *plyr[2];    // unused
    CALG_CONTROL cc[] = {
        { { 245, 300 }, 0x10, 1, 0, 0x14, 0, { { 1.7f, 1.9f, 15.1f } }, { { 0.4f, 0.2f } }, { 0.3f, 0.8f } },
        { { 310, 350 }, 0x10, 1, 0, 4, 0, { { -0.7f, 2.8f, 9.4f } }, { { 0.6f, 1.7f, 12.1f } }, { 2.0f, 1.0f } },
        { { 185, 199 }, 0x10, 1, 0, 4, 0, { { -4.7f, 2.4f, -10.6f } }, { { -3.3f, 1.8f, -11.6f } }, { 1.0f, 2.0f },
            1.0f },
        { { 200, 210 }, 0, 1, 0, 4, 0, { { -4.7f, 2.4f, -10.6f } }, { { -3.3f, 1.8f, -11.6f } }, { 2.0f }, 1.0f },
        { { 350, 408 }, 1, 1, 0x12, 0x14, 0, { { 0.8f, 0.5f, 3.0f }, { 0, 0, -2.0f } }, { 0 }, { 0.3f } },
        { { 413, 442 }, 0x10, 1, 0, 4, 0, { { 2.7f, 2.3f, 9.7f } }, { { 0.9f, 1.7f, 10.6f } }, { 0.5f, 2.0f }, 2.0f },
        { { 443, 452 }, 0, 1, 0, 4, 0, { { 2.7f, 2.3f, 9.7f } }, { { 0.9f, 1.7f, 10.6f } }, { 2.0f }, 2.0f },
        { { 400, 430 }, 0, 1, 0, 0x1004, 0, { { -0.9f, 3.1f, 15.4f } }, { 0 }, { 0.4f }, 1.0f },
        { { 430, 460 }, 0, 1, 0, 0x24, 0, { { -11.8f, 2.3f, -13.1f } }, { { 0, -1.0f, 1.0f } } },
        { { 461, 920 }, 4, 0x100001, 2, 0x1004, 0, { { 0 }, { 8.0f, 4.0f, 0.0f } }, { { 0 } }, { 0.3f }, 1.0f, 1.5f,
            { 0 } },
        { { 921, 936 }, 0, 1, 2, 0x24, 0, { { -2.8f, 2.0f, -1.7f }, { 0 } }, { { 0.0f, -0.5f, 0.0f }, { 0 } }, { 1.0f },
            0.0f, 0.0f, { 0 } },
        { { 937, 967 }, 0x10, 1, 2, 0x24, 0, { { -2.8f, 2.0f, -1.7f }, { 0 } }, { { 0.0f, -0.5f, 0.0f }, { 0 } },
            { 1.0f, 0.3f }, 0.0f, 0.0f, { 0 } },
        { { 945, 977 }, 0, 0x11, 0, 0x14, 0, { { 2.5f, -1.2f, -2.0f }, { 0 } }, { { 0.0f, -0.4f, 0.0f }, { 0 } }, { 0 },
            0.0f, 0.0f, { 0 } },
        { { 980, 1010 }, 0, 1, 0, 0x14, 0, { { 4.9f, 2.3f, 10.3f }, { 0 } }, { { 0.0f, -0.5f, -1.0f }, { 0 } },
            { 0.3f }, 0.0f, 0.0f, { 0 } },
        { { 1008, 1049 }, 1, 1, 2, 4, 0, { { 4.6f, 1.8f, 9.8f }, { 3.8f, 1.5f, 0.5f } },
            { { 3.3f, 1.1f, -2.3f }, { 0 } }, { 0.3f }, 0.0f, 0.0f, { 0 } },
        { { 1050, 1060 }, 0, 1, 0, 4, 0, { { 3.8f, 1.5f, 0.5f }, { 0 } }, { { 3.3f, 1.1f, -2.3f }, { 0 } },
            { 0.3f, 1.2f }, 0.0f, 0.0f, { 0 } },
        { { 1135, 1182 }, 0x20, 1, 0, 0x14, 0, { { -11.4f, 8.1f, 8.4f }, { 0 } }, { { 0 } }, { 0.3f }, 0.0f, 0.0f,
            { cosf(DEG2RAD(60.0f)), sinf(DEG2RAD(60.0f)), 0.0f } },
        { { 1171, 1419 }, 0, 1, 0, 0x1004, 0, { { 5.4f, 2.4f, 1.0f }, { 0 } }, { { 0 } }, { 0.3f }, 1.0f, 0.0f, { 0 } },
        { { 1420, 1450 }, 0x20, 0x21, 0, 0x24, 0, { { 0.0f, 0.0f, -2.0f }, { 0 } }, { { 0.0f, -0.5f, 0.0f }, { 0 } },
            { 0.3f }, 0.0f, 0.0f, { cosf(DEG2RAD(60.0f)), sinf(DEG2RAD(60.0f)), 0.0f } },
        { { 1460, 1485 }, 1, 1, 2, 0x14, 0, { { -2.9f, 0.6f, 11.4f }, { -5.1f, 0.1f, 19.8f } }, { { 0 } }, { 0 }, 2.0f,
            0.0f, { 0 } },
        { { 1500, 1520 }, 0, 1, 0, 0x14, 0, { { -1.9f, 1.8f, 5.2f }, { 0 } }, { { 0 } }, { 1.5f }, 0.0f, 0.0f, { 0 } },
        { { 1500, 1520 }, 0x30, 1, 0, 0x24, 0, { { 1.1f, 0.5f, -9.7f }, { 0 } }, { { 0 } }, { 1.0f, 1.2f }, 2.0f, 0.0f,
            { cosf(DEG2RAD(55.0f)), sinf(DEG2RAD(55.0f)), 0.0f } },
        { { 1630, 1660 }, 0, 1, 0, 0x1004, 0, { { 0.8f, 1.7f, -0.3f }, { 0 } }, { { 0 } }, { 0 }, 0.0f, 0.0f, { 0 } },
        { { 1640, 1669 }, 1, 1, 2, 0x24, 0, { { 2.4f, 1.7f, -6.3f }, { 2.4f, 2.7f, -6.3f } },
            { { 0.0f, 0.5f, 0.0f }, { 0 } }, { 1.0f }, 0.0f, 0.0f, { 0 } },
        { { 1669, 1680 }, 0x10, 1, 0, 0x24, 0, { { 2.4f, 2.7f, -6.3f }, { 0 } }, { { 0.0f, 0.5f, 0.0f }, { 0 } },
            { 1.0f, 0.5f }, 0.0f, 0.0f, { 0 } },
        { { 1755, 1770 }, 0x10, 1, 0, 4, 0, { { 13.6f, 6.7f, 4.0f }, { 0 } }, { { 3.8f, 0.9f, 9.5f }, { 0 } },
            { 1.0f, 1.5f }, 0.0f, 0.0f, { 0 } },
        { { 1813, 1850 }, 0x10, 1, 0, 0x24, 0, { { 13.6f, 6.7f, 4.0f }, { 0 } }, { { 0 } }, { 1.0f, 2.0f }, 0.0f, 0.0f,
            { 0 } },
        { { 1851, 1870 }, 1, 1, 2, 0x24, 0, { { 3.1f, 2.4f, -8.5f }, { 3.1f, 3.4f, -8.5f } },
            { { 0.0f, -0.2f, 0.0f }, { 0 } }, { 0 }, 0.0f, 0.0f, { 0 } },
        { { 3000, 3039 }, 0x20, 1, 0, 0x20004, 0, { { -4.3f, 1.2f, -11.6f }, { 0 } }, { { 0 } }, { 0.5f }, 0.0f, 0.0f,
            { cosf(DEG2RAD(55.0f)), sinf(DEG2RAD(55.0f)), 0.0f } },
        { { 3040, 3069 }, 0, 1, 0, 0x24, 0, { { 0.2f, 4.0f, -10.7f }, { 0 } }, { { 0 } }, { 0.3f }, 0.0f, 0.0f, { 0 } },
        { { 3070, 3115 }, 0, 1, 0, 0x14, 0, { { -0.9f, 5.8f, 6.0f }, { 0 } }, { { 0.0f, 0.0f, -1.0f }, { 0 } }, { 0 },
            0.0f, 0.0f, { 0 } },
        { { 3180, 3210 }, 0, 1, 0, 0x24, 0, { { 4.1f, 1.5f, -14.4f }, { 0 } }, { { 0.0f, -0.8f, 0.0f }, { 0 } },
            { 0.5f }, 0.0f, 0.0f, { 0 } },
        { { 3240, 3270 }, 0, 1, 0, 0x14, 0, { { 7.0f, 0.4f, 8.7f }, { 0 } }, { { 0.0f, -0.8f, 0.0f }, { 0 } }, { 0 },
            0.0f, 0.0f, { 0 } },
        { { 3367, 3400 }, 0, 1, 0, 0x24, 0, { { -2.7f, 0.6f, -1.1f }, { 0 } }, { { 0.0f, -1.0f, 0.0f }, { 0 } },
            { 0.8f }, 0.0f, 0.0f, { 0 } },
        { { 2750, 2777 }, 0, 1, 0, 0x14, 0, { { -4.4f, 7.1f, -5.4f }, { 0 } }, { { 0 } }, { 0 }, 0.0f, 0.0f, { 0 } },
        { { 2778, 2792 }, 0x10, 1, 0, 0x14, 0, { { -4.4f, 7.1f, -5.4f }, { 0 } }, { { 0 } }, { 1.0f, 2.0f }, 0.0f, 0.0f,
            { 0 } },
        { { 2770, 2792 }, 0, 1, 0, 0x14, 0, { { 8.2f, 5.9f, 4.4f }, { 0 } }, { { 0.0f, -0.4f, 0.0f }, { 0 } }, { 0 },
            0.0f, 0.0f, { 0 } },
        { { 2770, 2792 }, 0, 1, 0, 0x14, 0, { { 8.0f, 1.6f, 19.0f }, { 0 } }, { { 0 } }, { 0 }, 0.0f, 0.0f, { 0 } },
        { { 2820, 2852 }, 0, 1, 0, 0x24, 0, { { 9.5f, 1.1f, -12.0f }, { 0 } }, { { 0.0f, -0.6f, 0.0f }, { 0 } }, { 0 },
            0.0f, 0.0f, { 0 } },
        { { 2810, 2866 }, 0x11, 1, 2, 0x14, 0, { { 1.4f, 1.8f, 10.2f }, { 1.4f, 1.8f, 9.5f } },
            { { -0.2f, 0.0f, -0.5f }, { 0 } }, { 1.0f, 1.3f }, 2.0f, 0.0f, { 0 } },
        { { 3654, 3684 }, 0x21, 1, 2, 0x14, 0, { { -4.3f, 18.2f, 15.8f }, { -4.3f, 21.2f, 15.8f } }, { { 0 } },
            { 1.0f }, 0.0f, 0.0f, { 0 } },
        { { -1 } }
    };
    RwInt32 snd_index;
    static struct { RwInt32 time; RwInt32 snd; } snd_tbl[] = {
        { 401, 9 },
        { 441, -1 },
        { 441, 1 },
        { 517, 1 },
        { 580, 0 },
        { 675, 0 },
        { 752, 0 },
        { 827, 0 },
        { 937, 0 },
        { 997, 1 },
        { 1050, 0 },
        { 1151, 1 },
        { 1204, 0 },
        { 1286, 0 },
        { 1431, 0 },
        { 1668, 9 },
        { 1763, 0 },
        { 3060, 9 },
        { 3094, 0 },
        { 3189, 1 },
        { 3242, 1 },
        { 3382, 0 },
        { 2782, 9 },
        { 2782, 9 },
        { 2782, 9 },
        { -1, 0 }
    };

    if (game->rally_time == 1) {
        calg->wk[1] = 0.0f;
        calg->wk[0] = 0.0f;
        calg->wk[2] = 0.0f;
        game->rally_time = 0;
        game->timer = 0;
        game->rply_anm_cur = 0;
    }
    switch (calg->mode) {
    case 0:
        CALG_SetDefaultFocus(calg);
        MAIN_SetFPS(50);
        calg->wk[1] = 0.0f;
        calg->wk[0] = 0.0f;
        calg->wk[2] = 0.0f;
        SET_VECTOR(&calg->watch.p, 0.0f, 14.0f, 39.4f);
        SET_VECTOR(&calg->watch.t, 0.0f, 0.0f, 0.0f);
        SET_VECTOR(&calg->watch.yd, 0.0f, 1.0f, 0.0f);
        CALG_SetCamByView(calg);
        calg->mode++;
        break;
    }

    idx = (int) calg->wk[0];

    if (cc[idx].frame[0] == -1) {
        calg->next_alg_no = -2;
    } else {
        if (game_CalgControl(calg, &cc[idx], &calg->wk[1])) {
            calg->wk[1] = 0.0f;
            calg->wk[0]++;
        }

        snd_index = (int) calg->wk[2];

        if (snd_tbl[snd_index].time == game->rally_time && snd_tbl[snd_index].time > 0) {
            if (snd_tbl[snd_index].snd != -1) {
                Sound_PlaySeParam(snd_tbl[snd_index].snd, 100, 60, 64);
            }

            calg->wk[2]++;
        }
    }
}

/*
================
game_CalgDemoReplay01

68: the second demo, in the same way
================
*/
void game_CalgDemoReplay01(Calg *calg)
{
    RwInt32 idx;
    RwInt32 i;    // unused
    Game *game = calg->ptr[0];
    BALL *ball;    // unused
    PLYR *plyr[2];    // unused
    CALG_CONTROL cc[] = {
        { { 70, 100 }, 0x10, 1, 0, 0x10004, 0, { { -0.4f, 2.2f, 5.4f } }, { { 0.0f } }, { 0.3f, 1.0f } },
        { { 101, 150 }, 1, 1, 2, 0x10004, 0, { { -0.4f, 2.2f, 5.4f }, { 7.0f, 6.0f, 6.5f } } },
        { { 151, 190 }, 3, 1, 2, 0x10004, 0x1008, { { 7.0f, 6.0f, 6.5f }, { 5.6f, 6.0f, 18.7f } } },
        { { 191, 210 }, 0x10, 1, 0, 0x1004, 0, { { 5.6f, 6.0f, 18.7f } }, { { 0.0f } }, { 1.0f, 2.0f } },
        { { 211, 250 }, 1, 1, 2, 0x24, 0, { { -1.4f, 0.2f, -1.6f }, { 11.0f, 6.7f, -3.9f } } },
        { { 280, 320 }, 0, 1, 0, 0x1004, 0, { { -4.3f, 1.9f, -8.8f } }, { { 0.0f } }, { 1.0f, 3.0f } },
        { { 320, 599 }, 1, 1, 2, 0x1004, 0, { { 10.0f, 13.6f, -28.7f }, { -10.0f, 13.6f, -28.7f } } },
        { { 600, 630 }, 0, 1, 0, 0x24, 0, { { -7.4f, 2.6f, 0.0f } } },
        { { 621, 679 }, 0, 1, 0, 0x1004, 0, { { -4.6f, 1.1f, -3.9f } }, { { 0.0f } }, { 0.3f } },
        { { 680, 784 }, 1, 1, 2, 0x1004, 0, { { -4.6f, 1.1f, -3.9f }, { 2.0f, 1.5f, -3.9f } }, { { 0.0f } }, { 0.3f } },
        { { 785, 839 }, 0, 1, 0, 0x1004, 0, { { 2.7f, 2.1f, -0.6f } } },
        { { 867, 906 }, 0, 0x40001, 0, 0x24, 0, { { 4.0f, 1.8f, -15.8f } } },
        { { 1110, 1140 }, 1, 1, 0, 0x14, 0, { { 0.0f, 2.8f, 0.2f }, { 0.0f, 2.8f, 8.2f } } },
        { { 1135, 1150 }, 0, 1, 0, 0x1004, 0, { { 3.0f, 1.3f, 19.7f } } },
        { { 1793, 1800 }, 0, 1, 0, 0x1004, 0, { { 8.6f, 1.1f, 1.5f } } },
        { { 1800, 1830 }, 0x10, 1, 0, 0x1004, 0, { { 8.6f, 1.1f, 1.5f } }, { { 0.0f } }, { 1.0f, 2.0f } },
        { { 2002, 2030 }, 0x10, 1, 0, 0x14, 0, { { -4.4f, 1.5f, 0.0f } }, { { 1.5f, 0.0f, 0.0f } }, { 0.3f, 0.8f } },
        { { 2173, 2320 }, 0x10, 1, 0, 0x1004, 0, { { -1.2f, 3.6f, 7.1f } }, { { 0.0f } }, { 1.0f, 1.5f } },
        { { 3188, 3249 }, 0, 1, 0, 0x1004, 0, { { -5.8f, 1.0f, -2.8f } }, { { 0.0f } }, { 0.3f } },
        { { 3250, 3322 }, 1, 1, 2, 0x1004, 0, { { -5.8f, 1.0f, -2.8f }, { 0.2f, 1.0f, -2.8f } }, { { 0.0f } },
            { 0.3f } },
        { { 3322, 3349 }, 1, 1, 2, 0x1004, 0, { { 0.2f, 1.0f, -2.8f }, { 3.2f, 1.8f, -2.4f } }, { { 0.0f } },
            { 0.3f } },
        { { 3350, 3399 }, 0, 1, 0, 0x1004, 8, { { 3.2f, 1.8f, -2.4f } }, { { 0.0f } }, { 0.3f } },
        { { 3400, 3440 }, 0x10, 1, 0, 0, 0, { { 3.2f, 1.8f, -2.4f } }, { { 0.0f } }, { 0.3f, 1.0f } },
        { { 3934, 3949 }, 0x12, 1, 0, 0x1004, 0x28, { { 3.7f, 2.0f, -2.8f } }, { { 0.0f } }, { 0.3f, 0.5f } },
        { { 3950, 3980 }, 0, 1, 0, 0x24, 0, { { 3.7f, 2.0f, -2.8f } }, { { 0.0f } }, { 0.5f, 0.3f } },
        { { 4136, 4158 }, 0x10, 1, 0, 0x10004, 0, { { -8.2f, 1.8f, 0.6f } }, { { 0.0f } }, { 1.0f, 2.0f } },
        { { 4250, 4279 }, 0, 1, 0, 0x24, 0, { { 6.6f, 1.5f, -14.5f } }, { { 0.0f, 0.5f, 0.0f } } },
        { { 4500, 4515 }, 0, 1, 0, 0x1004, 0, { { -1.2f, 1.8f, 2.6f } } },
        { { 4515, 4530 }, 0x12, 1, 0, 0x1004, 0x18, { { -1.2f, 1.8f, 2.6f } }, { { 0.0f } }, { 1.0f, 2.0f } },
        { { 4517, 4535 }, 0, 1, 0, 0x14, 0, { { 12.4f, 1.8f, 8.0f } }, { { 0.0f } }, { 1.0f } },
        { { 4517, 4568 }, 0, 1, 0, 0x14, 0, { { 2.6f, 2.3f, 18.0f } }, { { 0.0f } }, { 1.0f } },
        { { -1 } }
    };
    RwInt32 snd_index;
    static struct { RwInt32 time; RwInt32 snd; } snd_tbl[] = {
        { 189, 9 },
        { 230, 0 },
        { 304, 0 },
        { 358, 0 },
        { 435, 0 },
        { 498, 0 },
        { 555, 0 },
        { 609, 0 },
        { 685, 0 },
        { 737, 0 },
        { 818, 0 },
        { 890, 0 },
        { 1133, 0 },
        { 1810, 0 },
        { 2013, 0 },
        { 2187, 0 },
        { 3188, 0 },
        { 3221, 0 },
        { 3294, 0 },
        { 3348, 0 },
        { 3424, 0 },
        { 3953, 9 },
        { 4146, 9 },
        { 4269, 9 },
        { 4518, 9 },
        { 4518, 9 },
        { 4518, 9 },
        { -1, 0 }
    };

    if (game->rally_time == 1) {
        calg->wk[1] = 0.0f;
        calg->wk[0] = 0.0f;
        calg->wk[2] = 0.0f;
        game->rally_time = 0;
        game->timer = 0;
        game->rply_anm_cur = 0;
    }
    switch (calg->mode) {
    case 0:
        CALG_SetDefaultFocus(calg);
        MAIN_SetFPS(50);
        calg->wk[1] = 0.0f;
        calg->wk[0] = 0.0f;
        calg->wk[2] = 0.0f;
        SET_VECTOR(&calg->watch.p, 0.0f, 14.0f, 39.4f);
        SET_VECTOR(&calg->watch.t, 0.0f, 0.0f, 0.0f);
        SET_VECTOR(&calg->watch.yd, 0.0f, 1.0f, 0.0f);
        CALG_SetCamByView(calg);
        calg->mode++;
        break;
    }

    idx = (int) calg->wk[0];

    if (cc[idx].frame[0] == -1) {
        calg->next_alg_no = -2;
        return;
    }

    if (game_CalgControl(calg, &cc[idx], &calg->wk[1])) {
        calg->wk[1] = 0.0f;
        calg->wk[0]++;
    }

    snd_index = (int) calg->wk[2];

    if (snd_tbl[snd_index].time == game->rally_time && snd_tbl[snd_index].time > 0) {
        Sound_PlaySeParam(snd_tbl[snd_index].snd, 100, 60, 64);

        calg->wk[2]++;
    }
}

/*
================
game_CalgDemoReplay02

69: the third demo, in the same way
================
*/
void game_CalgDemoReplay02(Calg *calg)
{
    RwInt32 idx;
    RwInt32 i;    // unused
    Game *game = calg->ptr[0];
    BALL *ball;    // unused
    PLYR *plyr[2];    // unused
    CALG_CONTROL cc[] = {
        { { 52, 70 }, 0x10, 1, 0, 0x24, 0, { { -0.1f, 1.4f, -11.6f } }, { { 0, -0.2f, 0.5f } }, { 1.0f, 2.5f }, 2.0f },
        { { 70, 80 }, 0, 1, 0, 0x24, 0, { { -0.1f, 1.4f, -11.6f } }, { { 0, -0.2f, 0.5f } }, { 2.5f } },
        { { 2273, 2373 }, 1, 1, 2, 0x100004, 0, { { 3.0f, 2.2f, 19.3f }, { 3.0f, 1.2f, 19.3f } }, { 0 }, { 1.5f } },
        { { 200, 255 }, 0x10, 1, 0, 0x14, 0, { { 1.1f, 3.2f, 9.1f } }, { 0 }, { 1.0f, 0.4f } },
        { { 260, 280 }, 0, 1, 0, 0x14, 0, { { 1.1f, 1.8f, 9.3f }, { -3.0f, 0.5f, -3.0f } }, { 0 }, { 1.5f }, 2.0f },
        { { 260, 290 }, 1, 1, 2, 0x24, 0, { { 3.5f, 3.2f, 19.4f }, { -1.5f, 1.4f, -2.7f } }, { { 0 } }, { 0 }, 0.0f,
            0.0f, { cosf(DEG2RAD(45.0f)), sinf(DEG2RAD(45.0f)), 0.0f } },
        { { 291, 310 }, 0x10, 1, 0, 0x24, 0, { { -1.5f, 1.4f, -2.7f } }, { 0 }, { 1.0f, 2.0f } },
        { { 293, 530 }, 4, 0x100001, 2, 0x1004, 0, { { 0 }, { 8.0f, 4.0f, 0.0f } }, { { 0 } }, { 0.3f }, 0.0f, 1.5f,
            { 0 } },
        { { 650, 700 }, 0x20, 1, 0, 0x14, 0, { { -8.8f, 1.4f, 9.5f }, { 0 } }, { { 0.0f, -0.7f, 0.0f }, { 0 } }, { 0 },
            0.0f, 0.0f, { cosf(DEG2RAD(60.0f)), sinf(DEG2RAD(60.0f)), 0.0f } },
        { { 701, 739 }, 4, 0x100001, 2, 0x1004, 0, { { 0 }, { 8.0f, 4.0f, 0.0f } }, { { 0 } }, { 0.3f }, 0.0f, 1.5f,
            { 0 } },
        { { 260, 310 }, 0, 1, 2, 0x24, 0, { { -6.2f, 0.8f, -9.3f }, { -2.3f, 2.1f, -12.3f } }, { { 0 } }, { 0.3f },
            1.2f, 0.0f, { 0 } },
        { { 800, 949 }, 0x1000, 1, 0, 0x1004, 0, { { -4.7f, 1.9f, 0.0f }, { 0 } }, { { 0 } }, { 0.4f }, 0.0f, 0.0f,
            { 0 } },
        { { 950, 960 }, 0, 1, 0, 0x14, 0, { { -7.7f, 1.8f, 7.0f }, { 0 } }, { { 0.0f, -0.5f, 0.0f }, { 0 } }, { 1.5f },
            0.0f, 0.0f, { 0 } },
        { { 961, 980 }, 0x10, 1, 0, 0x14, 0, { { -7.7f, 1.8f, 7.0f }, { 0 } }, { { 0.0f, -0.5f, 0.0f }, { 0 } },
            { 1.5f, 0.5f }, 0.0f, 0.0f, { 0 } },
        { { 1017, 1045 }, 4, 0x100001, 2, 0x1004, 0, { { 0 }, { 8.0f, 4.0f, 0.0f } }, { { 0 } }, { 0.3f }, 0.0f, 1.5f,
            { 0 } },
        { { 1060, 1110 }, 0x10, 0x100001, 2, 0x24, 0, { { -0.2f, 1.1f, -2.5f }, { 0 } },
            { { 1.0f, -0.5f, 0.0f }, { 0 } }, { 1.5f, 0.5f }, 0.0f, 1.5f, { 0 } },
        { { 1111, 1120 }, 4, 0x100001, 2, 0x1004, 0, { { 0 }, { 8.0f, 4.0f, 0.0f } }, { { 0 } }, { 0.3f }, 0.0f, 1.5f,
            { 0 } },
        { { 1400, 1428 }, 0, 0x11, 0, 0x14, 0, { { -0.2f, -0.7f, -3.0f }, { 0 } }, { { -0.2f, -0.2f, 0.0f }, { 0 } },
            { 1.5f }, 0.0f, 0.0f, { 0 } },
        { { 1171, 1208 }, 0x30, 1, 0, 0x14, 0, { { -0.1f, 3.1f, 4.5f }, { 0 } }, { { 0.0f, -0.2f, 0.0f }, { 0 } },
            { 0.5f, 1.0f }, 0.0f, 0.0f, { cosf(DEG2RAD(55.0f)), sinf(DEG2RAD(55.0f)), 0.0f } },
        { { 1209, 1216 }, 0x20, 1, 0, 0x14, 0, { { -0.1f, 3.1f, 4.5f }, { 0 } }, { { 0.0f, -0.2f, 0.0f }, { 0 } },
            { 1.0f }, 0.0f, 0.0f, { cosf(DEG2RAD(55.0f)), sinf(DEG2RAD(55.0f)), 0.0f } },
        { { 1207, 1230 }, 0, 0x21, 0, 0x24, 0, { { -6.0f, -0.6f, 0.0f }, { 0 } }, { { 0.0f, -0.3f, 0.0f }, { 0 } },
            { 1.0f }, 0.0f, 0.0f, { 0 } },
        { { 1240, 1246 }, 0, 1, 0, 0x20004, 0, { { -0.4f, 1.7f, -4.9f }, { 0 } }, { { 0 } }, { 1.5f }, 2.0f, 0.0f,
            { 0 } },
        { { 1247, 1277 }, 0x10, 1, 0, 0, 0, { { -0.4f, 1.7f, -4.9f }, { 0 } }, { { 0 } }, { 1.5f, 0.5f }, 0.0f, 0.0f,
            { 0 } },
        { { 2074, 2100 }, 0x10, 1, 0, 0x1004, 0, { { 0.1f, 1.2f, 10.1f }, { 0 } }, { { 0 } }, { 1.0f, 2.0f }, 2.0f,
            0.0f, { 0 } },
        { { 2074, 2100 }, 0, 1, 0, 0x1004, 0, { { 0.2f, 16.9f, -3.3f }, { 0 } }, { { 0 } }, { 1.0f }, 2.0f, 0.0f,
            { 0 } },
        { { 2140, 2150 }, 0x10, 1, 0, 0x24, 0, { { -4.4f, 0.8f, -9.9f }, { 0 } }, { { 0.0f, 0.0f, 0.2f }, { 0 } },
            { 1.0f, 2.0f }, 0.0f, 0.0f, { 0 } },
        { { 2151, 2155 }, 0, 1, 0, 0x24, 0, { { -4.4f, 0.8f, -9.9f }, { 0 } }, { { 0.0f, 0.0f, 0.2f }, { 0 } },
            { 2.0f }, 0.0f, 0.0f, { 0 } },
        { { 2106, 2130 }, 0x10, 1, 0, 0x14, 0, { { 1.7f, 6.5f, 6.3f }, { 0 } }, { { 0 } }, { 1.0f, 3.0f }, 2.0f, 0.0f,
            { 0 } },
        { { 2120, 2130 }, 0x20, 1, 0, 0x14, 0, { { 5.1f, 2.0f, 11.1f }, { 0 } }, { { 0 } }, { 0 }, 2.0f, 0.0f,
            { cosf(DEG2RAD(60.0f)), sinf(DEG2RAD(60.0f)), 0.0f } },
        { { 2138, 2157 }, 0, 1, 0, 0x14, 0, { { 1.7f, 7.6f, 12.8f }, { 0 } }, { { 0 } }, { 1.0f, 2.0f }, 0.0f, 0.0f,
            { 0 } },
        { { 2145, 2150 }, 0, 1, 0, 0x14, 0, { { 1.5f, 1.7f, 8.5f }, { 0 } }, { { 0 } }, { 1.0f }, 0.0f, 0.0f, { 0 } },
        { { 2151, 2160 }, 0x10, 1, 0, 0x14, 0, { { 1.5f, 1.7f, 8.5f }, { 0 } }, { { 0 } }, { 1.0f, 0.3f }, 0.0f, 0.0f,
            { 0 } },
        { { 2161, 2180 }, 0, 1, 0, 0x14, 0, { { 1.5f, 1.7f, 8.5f }, { 0 } }, { { 0 } }, { 0.3f }, 0.0f, 0.0f, { 0 } },
        { { 2010, 2050 }, 0, 1, 0, 0x20004, 0, { { -1.8f, 1.4f, -0.4f }, { 0 } }, { { 0 } }, { 0 }, 2.0f, 0.0f, { 0 } },
        { { 2020, 2068 }, 0x10, 1, 0, 0x1004, 0, { { 8.8f, 0.7f, -14.2f }, { 0 } }, { { 0 } }, { 0.3f, 1.0f }, 0.0f,
            0.0f, { 0 } },
        { { 350, 380 }, 0x10, 1, 0, 0x14, 0, { { 1.9f, 1.3f, 5.9f }, { 0 } }, { { 0 } }, { 1.0f, 2.0f }, 2.0f, 0.0f,
            { 0 } },
        { { 381, 389 }, 0, 1, 0, 0x14, 0, { { 1.9f, 1.3f, 5.9f }, { 0 } }, { { 0 } }, { 2.0f }, 2.0f, 0.0f, { 0 } },
        { { 2570, 2590 }, 0x10, 1, 0, 0x14, 0, { { -15.5f, 8.4f, 15.5f }, { 0 } }, { { 0 } }, { 1.5f, 1.0f }, 0.0f,
            0.0f, { 0 } },
        { { -1 } }
    };
    RwInt32 snd_index;
    static struct { RwInt32 time; RwInt32 snd; } snd_tbl[] = {
        { 246, 9 },
        { 292, 0 },
        { 331, 0 },
        { 453, 0 },
        { 665, 0 },
        { 292, 0 },
        { 849, 0 },
        { 912, 0 },
        { 953, 0 },
        { 1090, 0 },
        { 1193, 0 },
        { 1254, 0 },
        { 2148, -1 },
        { 2148, 9 },
        { 2148, 9 },
        { -1, 0 }
    };

    if (game->rally_time == 1) {
        calg->wk[1] = 0.0f;
        calg->wk[0] = 0.0f;
        calg->wk[2] = 0.0f;
        game->rally_time = 0;
        game->timer = 0;
        game->rply_anm_cur = 0;
    }
    switch (calg->mode) {
    case 0:
        CALG_SetDefaultFocus(calg);
        MAIN_SetFPS(50);
        calg->wk[1] = 0.0f;
        calg->wk[0] = 0.0f;
        calg->wk[2] = 0.0f;
        calg->wk[3] = cc[0].fps;
        SET_VECTOR(&calg->watch.p, 0.0f, 14.0f, 39.4f);
        SET_VECTOR(&calg->watch.t, 0.0f, 0.0f, 0.0f);
        SET_VECTOR(&calg->watch.yd, 0.0f, 1.0f, 0.0f);
        CALG_SetCamByView(calg);
        calg->mode++;
        break;
    }

    idx = (int) calg->wk[0];

    if (cc[idx].frame[0] == -1) {
        calg->next_alg_no = -2;
        return;
    }

    if (game_CalgControl(calg, &cc[idx], &calg->wk[1])) {
        calg->wk[1] = 0.0f;
        calg->wk[0]++;
    }

    snd_index = (int) calg->wk[2];

    if (snd_tbl[snd_index].time == game->rally_time && snd_tbl[snd_index].time > 0) {
        if (snd_tbl[snd_index].snd != -1) {
            Sound_PlaySeParam(snd_tbl[snd_index].snd, 100, 60, 64);
        }

        calg->wk[2]++;
    }
}

/*
================
game_CalgControl

One frame of a scene from frame[0] to frame[1] of the recording. cnt counts its frames. Returns 1 at its end. The first
call only winds the recording to its start.

The camera is at p[0] and looks at t[0], each with its flags for game_SetVec. In flag: 1 moves from p[0] to p[1] and 2
from t[0] to t[1], more quickly towards the end; 4 circles round p[0] at the offset p[1], angle degrees a frame; 0x10
zooms from focus[0] to focus[1], else focus[0] is the zoom, 0 for 1; 0x20 tilts the picture so that yd is up; 0x1000
moves against the ball. fps is how many times slower the scene is played, 0 for no change
================
*/
BOOL game_CalgControl(Calg *calg, CALG_CONTROL *cc, float *cnt)
{
    MagVec mvWork;
    RwInt32 frame;
    RwInt32 t;
    RwInt32 fps;
    float focus;
    Game *game;
    BALL *ball;

    focus = 0.0f;
    game = calg->ptr[0];
    ball = &game->ball;
    if (!cc || !calg) {
        return 0;
    }

    frame = cc->frame[1] - cc->frame[0] + 1;

    if (game->rally_time != cc->frame[0] + *cnt && *cnt == 0.0f) {
        t = (int) (cc->frame[0] + *cnt - game->rally_time);
        if (cc->focus[0] == 0.0f) {
            cc->focus[0] = 1.0f;
        }
        game->timer += t;
        game_ReplayMoveCur(game, t);
        game->rally_time += t;
        game->rewind_flag = 1;

        *cnt = 1.0f;
        return 0;
    }

    if (*cnt == 0.0f) {
        CALG_SetFocus(calg, 4.5f);
        MAIN_SetFPS(50);
    }

    game_SetVec(calg, cc->pt0_flag, &cc->p[0]);
    game_SetVec(calg, cc->pt1_flag, &cc->p[1]);

    game_SetVec(calg, cc->tg0_flag, &cc->t[0]);
    game_SetVec(calg, cc->tg1_flag, &cc->t[1]);

    if ((cc->flag & 1) && frame > 0) {
        RwV3dSub(&mvWork, &cc->p[1], &cc->p[0]);
        RwV3dScale(&mvWork, &mvWork, *cnt / frame);
        RwV3dAdd(&cc->p[0], &cc->p[0], &mvWork);
    }

    if ((cc->flag & 2) && frame > 0) {
        RwV3dSub(&mvWork, &cc->t[1], &cc->t[0]);
        RwV3dScale(&mvWork, &mvWork, *cnt / frame);
        RwV3dAdd(&cc->t[0], &cc->t[0], &mvWork);
    }

    if ((cc->flag & 0x10) && cc->focus[0] > 0.0f) {
        focus = cc->focus[1] - cc->focus[0];
        focus = focus / frame * *cnt;
        CALG_SetFocus(calg, (cc->focus[0] + focus) * 4.5f);
    } else {
        if (cc->focus[0] == 0.0f) {
            cc->focus[0] = 1.0f;
        }
        CALG_SetFocus(calg, cc->focus[0] * 4.5f);
    }

    if (cc->flag & 4) {
        mvWork = cc->p[1];
        Magvec_RotateY(&mvWork, &mvWork, cc->angle * *cnt);
        RwV3dAdd(&cc->p[0], &cc->p[0], &mvWork);
    }

    if ((cc->flag & 0x1000) && frame > 0) {
        cc->p[0].z = ball->p.z / 3.0f * -1.0f;
    }

    if (cc->fps > 0.0f) {
        fps = (int) (50.0f / cc->fps);

        MAIN_SetFPS(fps);
    }

    if (cc->pt0_flag) {
        calg->watch.p = cc->p[0];
    }
    if (cc->tg0_flag) {
        calg->watch.t = cc->t[0];
    }
    if (cc->flag & 0x20) {
        SET_VECTOR(&calg->watch.yd, cc->yd.x, cc->yd.y, cc->yd.z);
    } else {
        SET_VECTOR(&calg->watch.yd, 0.0f, 1.0f, 0.0f);
    }
    CALG_SetCamByView(calg);

    (*cnt)++;

    if (*cnt >= frame) {
        return 1;
    } else {
        return 0;
    }
}

/*
================
game_SetVec

Adds to mv what it is relative to. In flag:
  0x10, 0x20      the head of player 0, or 1
  0x1000          the ball
  0x10000, 0x20000  between the ball and the head of player 0, or 1
  0x100000        x: instead of its own, between the players
  0x40000, 0x80000  x: instead of its own, between the ball and player 0, or 1
  0x40, 0x100     x: from player 0, or 1, as that player sees it
  0x80, 0x200     z: the same
================
*/
void game_SetVec(Calg *calg, DWORD flag, MagVec *mv)
{
    Game *game = calg->ptr[0];
    BALL *ball = &game->ball;
    PLYR *plyr[2] = { &game->plyr[0], &game->plyr[1] };
    MagVec mvWork = { 0 };

    if (flag & 0x10) {
        mvWork = plyr[0]->p;
        mvWork.y += 1.6f;
    } else if (flag & 0x20) {
        mvWork = plyr[1]->p;
        mvWork.y += 1.6f;
    } else if (flag & 0x1000) {
        mvWork = ball->p;
    } else if (flag & 0x10000) {
        RwV3dAdd(&mvWork, &plyr[0]->p, &ball->p);
        mvWork.y += 1.6f;
        RwV3dScale(&mvWork, &mvWork, 0.5f);
    } else if (flag & 0x20000) {
        RwV3dAdd(&mvWork, &plyr[1]->p, &ball->p);
        mvWork.y += 1.6f;
        RwV3dScale(&mvWork, &mvWork, 0.5f);
    }

    if (flag & 0x100000) {
        mv->x = (plyr[0]->p.x + plyr[1]->p.x) / 2.0f;
    }

    if (flag & 0x40000) {
        mv->x = (plyr[0]->p.x + ball->p.x) / 2.0f;
    } else if (flag & 0x80000) {
        mv->x = (plyr[1]->p.x + ball->p.x) / 2.0f;
    }

    if (flag & 0x80) {
        mv->z = mv->z * END_SIGN(plyr[0]) + plyr[0]->p.z;
    } else if (flag & 0x200) {
        mv->z = mv->z * END_SIGN(plyr[1]) + plyr[1]->p.z;
    }

    if (flag & 0x40) {
        mv->x = mv->x * END_SIGN(plyr[0]) + plyr[0]->p.x;
    } else if (flag & 0x100) {
        mv->x = mv->x * END_SIGN(plyr[1]) + plyr[1]->p.x;
    }

    RwV3dAdd(mv, mv, &mvWork);
}

/*
================
game_GetUpVec

Not used: moves start towards end by add in each direction. Returns 1 when it has arrived
================
*/
BOOL game_GetUpVec(MagVec *start, MagVec *end, RwReal *add)
{
    RwInt32 cntEnd = 0;

    cntEnd += game_GetUpPos(&start->x, end->x, *add);
    cntEnd += game_GetUpPos(&start->y, end->y, *add);
    cntEnd += game_GetUpPos(&start->z, end->z, *add);

    if (cntEnd >= 3) {
        return 1;
    }
    return 0;
}

/*
================
game_GetUpPos

Moves mpos towards tpos by add, whatever its sign. Returns 1 when it has arrived
================
*/
RwInt32 game_GetUpPos(float *mpos, float tpos, float add)
{
    float pos;    // unused
    float sub;

    sub = tpos - *mpos;

    if (sub < 0.0f) {
        if (add > 0.0f) {
            add *= -1.0f;
        }
        if (*mpos + add > tpos) {
            *mpos += add;
        } else {
            *mpos = tpos;
            return 1;
        }
    } else if (sub > 0.0f) {
        if (add < 0.0f) {
            add *= -1.0f;
        }
        if (*mpos + add < tpos) {
            *mpos += add;
        } else {
            *mpos = tpos;
            return 1;
        }
    } else {
        return 1;
    }

    return 0;
}

/*
================
game_GetRplyLastIndx

Finds the last shot that was hit: sets last_event to its place in rply_event and event_num to the number of shots up to
it. Returns how many events after it have no hit
================
*/
RwInt32 game_GetRplyLastIndx(Game *game, RwInt32 *last_event, RwInt32 *event_num)
{
    RwInt32 num;
    RwInt32 i;
    RwInt32 air_shot;
    RwInt32 rply_max;

    air_shot = 0;
    rply_max = 7;

    *event_num = game->rply_event_num;

    for (i = 0; i < *event_num; i++) {
        if (game->rply_event[rply_max - i].hit_t < 0) {
            air_shot++;
        } else {
            break;
        }
    }

    for (i = 0; i < 3 && *event_num; i++) {
        num = rply_max - i;
        if (num < 0) {
            break;
        }
        if (game->rply_event[num].hit_t < 0) {
            (*last_event)--;
            (*event_num)--;
        }
    }

    return air_shot;
}
