// game_cam.c -- the game's cameras: what each of them shows during play, replays and emotions
//
// A camera is known by its number, the place of its function in game_calg_tbl (game_CalgExec). The banners of 0 to 69 give it.
// Setting calg->next_alg_no chooses one, and calg.c starts it with mode 0 and timer 0. game->calg[0] to [3] are the views
// that the player can choose from, [4] is for everything else and [5] for the debug pad.
//
// Replays, at 25 frames a second. The cameras C1 to E12 show one shot, game->rply_event[game->rply_event_idx], and set mode
// to -1 when they are done. game_rpl.c chooses one of a group by chance. In relation to the hit and the bounce of the shot:
//   A   from 1 second before the hit to half a second after it
//   B   from half a second after the hit to 1 second after the bounce
//   C   from 2 seconds before the hit to 1 second after the bounce, when the server's side won within two shots
//   D   from 1 second before the hit to 1 second after the bounce
//   E   from 2 seconds before the hit to 1 second before the next hit
// Until 2001 each of them printed its name: "serve C-1" for C, and "ordinary winner A-1" and so on for the others.
//
// The seconds are those of the 60 Hz release: the cameras of the replays count the same frames here, at 50 Hz.
//
// Emotions, also at 25 frames a second. They keep the times of the 60 Hz release: timer * 60 / 50. game_Calg175 to game_Calg304 have the numbers of the animations they show (m175).
// emotion_anm_tbl in game_emt.c gives the camera and the occasion of each: a winner, an error, the end of the match.
//
// plyr->end is 0 at the near end, where z is positive. A player there has the net at lower z, and higher x is to the right;
// at the other end both are turned round. So END_SIGN(plyr) is the sign of "backwards" and of "to the right", and together
// with HAND_SIGN(plyr) that of "to the racket side". A zoom of 4.5 is the default. guess: save.height * 1.3 / 1.85 is the
// height of the chest.
//
// Locals marked "unused" are unused in the original as well: the debug info lists them and the stack frame has room for them.

#include "common.h"

// not used
float f0 = 0.05f;
float f1 = -0.0f;
float f2 = 0.0f;
float f3 = 0.0f;
float f4 = -0.0f;
float f5 = -0.07f;
float f6 = 1.0f;
int t1 = 0;
int t2 = 60;

// by court: the places and angles of game_CalgRplyFixed. pan_ok 1 lets the camera turn after the ball; a p of -999 ends a list
// BUG: the last three courts have no end, so their list goes on with cameras that are all 0
static GameCalgPr game_calg_pr[13][30] = {
    {
        { { -19.001183f, 4.000294f, 15.9109f }, { 3.787149f, 132.636856f, -0.019782f }, 1 },
        { { -999.0f, -999.0f, -999.0f }, { 0.0f, 0.0f, 0.0f }, 0 }
    },
    {
        { { -25.021963f, 13.145206f, 29.11915f }, { 11.311655f, 148.32854f, 0.910212f }, 0 },
        { { -999.0f, -999.0f, -999.0f }, { 0.0f, 0.0f, 0.0f }, 0 }
    },
    {
        { { -23.810118f, 10.197476f, 21.555147f }, { 9.511616f, 140.450745f, 1.693504f }, 1 },
        { { -999.0f, -999.0f, -999.0f }, { 0.0f, 0.0f, 0.0f }, 0 }
    },
    {
        { { -37.072227f, 14.04254f, 31.177599f }, { 9.087824f, 133.67903f, 1.274875f }, 1 },
        { { -999.0f, -999.0f, -999.0f }, { 0.0f, 0.0f, 0.0f }, 0 }
    },
    {
        { { -19.001183f, 4.000294f, 15.9109f }, { 3.787149f, 132.636856f, -0.019782f }, 1 },
        { { -999.0f, -999.0f, -999.0f }, { 0.0f, 0.0f, 0.0f }, 0 }
    },
    {
        { { -19.001183f, 4.000294f, 15.9109f }, { 3.787149f, 132.636856f, -0.019782f }, 1 },
        { { -999.0f, -999.0f, -999.0f }, { 0.0f, 0.0f, 0.0f }, 0 }
    },
    {
        { { -25.021963f, 13.145206f, 29.11915f }, { 11.311655f, 148.32854f, 0.910212f }, 0 },
        { { -999.0f, -999.0f, -999.0f }, { 0.0f, 0.0f, 0.0f }, 0 }
    },
    {
        { { -23.810118f, 10.197476f, 21.555147f }, { 9.511616f, 140.450745f, 1.693504f }, 1 },
        { { -999.0f, -999.0f, -999.0f }, { 0.0f, 0.0f, 0.0f }, 0 }
    },
    {
        { { -37.072227f, 14.04254f, 31.177599f }, { 9.087824f, 133.67903f, 1.274875f }, 1 },
        { { -999.0f, -999.0f, -999.0f }, { 0.0f, 0.0f, 0.0f }, 0 }
    },
    {
        { { -19.001183f, 4.000294f, 15.9109f }, { 3.787149f, 132.636856f, -0.019782f }, 1 },
        { { -999.0f, -999.0f, -999.0f }, { 0.0f, 0.0f, 0.0f }, 0 }
    },
    { { { -19.001183f, 4.000294f, 15.9109f }, { 3.787149f, 132.636856f, -0.019782f }, 1 } },
    { { { -19.001183f, 4.000294f, 15.9109f }, { 3.787149f, 132.636856f, -0.019782f }, 1 } },
    { { { -19.001183f, 4.000294f, 15.9109f }, { 3.787149f, 132.636856f, -0.019782f }, 1 } }
};

// for game_CalgCoach and game_CalgCoach2: places and angles as the coach, player 1, sees them
static GameCalgPr game_calg_trng_pr[] = {
    { { -0.227f, 0.464f, 1.974f }, { -34.23f, 174.329f, 0.0f }, 0 },
    { { -0.221f, 1.551f, 1.989f }, { -6.286f, 173.023f, 0.0f }, 0 },
    { { -4.042f, 0.964f, 5.346f }, { -0.849f, 141.818f, 0.0f }, 0 },
    { { -2.003f, 0.831f, -5.414f }, { -0.728f, 15.63f, 0.0f }, 0 },
    { { -4.367f, 2.933f, 5.236f }, { 16.569f, 139.442f, 0.0f }, 0 },
    { { 6.174f, 2.925f, 6.393f }, { 12.45f, -130.585f, 0.0f }, 0 },
    { { 4.999f, 3.566f, -3.414f }, { 22.436f, -50.668f, 0.0f }, 0 },
    { { 1.505f, 1.693f, -6.032f }, { 5.964f, -9.343f, 0.0f }, 0 },
    { { -1.211f, 1.571f, 1.489f }, { -6.286f, 143.023f, 0.0f }, 0 },
    { { 4.042f, 0.964f, 5.346f }, { -0.849f, -141.818f, 0.0f }, 0 },
    { { -999.0f, -999.0f, -999.0f }, { 0.0f, 0.0f, 0.0f }, 0 }
};

/*
================
calg_SetFocusInterp

Starts a change of the angle of view from st to ed degrees in time frames. Uses wk[0] to wk[2]
================
*/
void calg_SetFocusInterp(Calg *calg, float st, float ed, int time)
{
    calg->wk[0] = st;
    calg->wk[1] = ed;
    calg->wk[2] = (ed - st) / MAX(1, time);
    CALG_SetFocus(calg, FOV2FOCUS(st));
}

/*
================
calg_ExecFocusInterp

One frame of it. Returns TRUE when the angle ed is reached
================
*/
BOOL calg_ExecFocusInterp(Calg *calg)
{
    calg->wk[0] += calg->wk[2];
    if (calg->wk[2] > 0.0f) {
        calg->wk[0] = MIN(calg->wk[1], calg->wk[0]);
    } else {
        calg->wk[0] = MAX(calg->wk[1], calg->wk[0]);
    }
    CALG_SetFocus(calg, FOV2FOCUS(calg->wk[0]));
    if (calg->wk[0] == calg->wk[1]) {
        return TRUE;
    } else {
        return FALSE;
    }
}

/*
================
calg_SetWatchInterpTime

Starts a move of the camera from wk_v0 to wk_v1 in p_time frames, and of the point it looks at from wk_v2 to wk_v3 in
t_time frames. A t_time of 0 stands for p_time. Uses wk[5] to wk[7]
================
*/
void calg_SetWatchInterpTime(Calg *calg, float p_time, float t_time)
{
    calg->wk[5] = 0.0f;
    p_time = MAX(1.0f, p_time);
    calg->wk[6] = p_time;
    if (t_time <= 0.0f) {
        calg->wk[7] = p_time;
    } else {
        calg->wk[7] = t_time;
    }
}

/*
================
calg_ExecWatchInterp

One frame of it. Returns TRUE when both have arrived
================
*/
BOOL calg_ExecWatchInterp(Calg *calg)
{
    float k;

    k = MIN(1.0f, calg->wk[5] / calg->wk[6]);
    Magvec_Blend(&calg->watch.p, &calg->wk_v1, &calg->wk_v0, k);
    k = MIN(1.0f, calg->wk[5] / calg->wk[7]);
    Magvec_Blend(&calg->watch.t, &calg->wk_v3, &calg->wk_v2, k);
    calg->wk[5] += 1.0f;
    if (calg->wk[5] >= calg->wk[6] && calg->wk[5] >= calg->wk[7]) {
        return TRUE;
    } else {
        return FALSE;
    }
}

/*
================
calg_SetPlyrOfstPos

Sets dst to a place near plyr, as plyr sees it: x to the left with sgn 1 and to the right with -1, z backwards. y is the
height above the ground. With sgn 0, x is away from the racket hand
================
*/
void calg_SetPlyrOfstPos(PLYR *plyr, MagVec *dst, float x, float y, float z, float sgn)
{
    if (sgn == 0.0f) {
        sgn = HAND_SIGN(plyr);
    }
    SET_VECTOR(dst, plyr->p.x - x * END_SIGN(plyr) * sgn, y, plyr->p.z + z * END_SIGN(plyr));
}

/*
================
calg_OfstV

Returns the way to a place dist in front of plyr, turned ang degrees to one side; sgn (1 or -1) says which. y is the height
================
*/
MagVec calg_OfstV(PLYR *plyr, float dist, float ang, float y, float sgn)
{
    MagVec v;

    SET_VECTOR(&v, -dist * sinf(DEG2RAD(ang)) * sgn, y, -dist * cosf(DEG2RAD(ang)) * END_SIGN(plyr));
    return v;
}

/*
================
game_CalgSetRndSgn

Sets wk[4] to 1 or -1 by chance: the side from which a camera looks
================
*/
void game_CalgSetRndSgn(Calg *calg)
{
    calg->wk[4] = RANDOM() % 100 >= 51 ? 1.0f : -1.0f;
}

/*
================
game_GetBonePos

Returns where a bone of a player is, or the player's own position if there is no such bone
================
*/
MagVec game_GetBonePos(Game *game, int plyr_no, int bone_no)
{
    PANM *panm;
    RwFrame *frame;
    RwMatrix *mtx;
    MagVec p;

    p = game->plyr[plyr_no].p;
    panm = &game->panm[plyr_no];
    frame = RhSkinFrameGetFrame(panm->skin[0], bone_no);
    if (!frame) {
        return p;
    }
    mtx = RwFrameGetMatrix(frame);
    if (!frame) {    // BUG: tests frame once more instead of mtx
        return p;
    }
    Rwutl_LocalTransform(&p, &mtx->pos);
    return p;
}

/*
================
game_CamSetCurIdx
================
*/
void game_CamSetCurIdx(Game *game, int idx)
{
    game->cam_idx = idx;
    game->cur_calg = &game->calg[idx];
    game->cur_cam = &game->cam[idx];
}

/*
================
game_GetPlyr2dPos

Sets dst to where a player at src is in the picture: the feet or the head, whichever is further from the middle. The head is
2.5 m up, 5 m for a server at the far end before the serve, and at the feet for game_CalgHighAll
================
*/
void game_GetPlyr2dPos(Calg *calg, PLYR *plyr, MagVec *dst, MagVec *src)
{
    Cam *cam;
    MagVec foot;
    MagVec head;
    MagVec p;
    MagVec p2;

    cam = calg->cam;
    p = *src;
    p.y += 0.0f;
    CAM_TransRWCoord(cam, &p2, &p);
    CAM_Trans2D(cam, &foot, &p2);
    if (calg->alg_no == 12) {
        // nothing under this test in the release
    } else if (plyr->is_server && plyr->end && (plyr->stat == 0 || plyr->stat == 1)) {
        p.y += 5.0f;
    } else {
        p.y += 2.5f;
    }
    CAM_TransRWCoord(cam, &p2, &p);
    CAM_Trans2D(cam, &head, &p2);
    if (fabsf(foot.y) > fabsf(head.y)) {
        *dst = foot;
    } else {
        *dst = head;
    }
}

/*
================
game_CalcAllinView

Moves the camera so that all players and the place where the ball will be stay in the picture. It looks for the corners of
the area that they take up, brings the middle of that area to the middle of the picture, and goes away or comes nearer
when the area is too large or too small
================
*/
void game_CalcAllinView(Calg *calg)
{
    MagMtx mtx;
    float ofz;
    float d;
    float k;
    float w;
    float h;
    static MagVec wk_v[5];
    MagVec max;
    MagVec min;
    MagVec p;
    MagVec q;
    Game *game;
    int i;

    game = calg->ptr[0];
    SET_VECTOR(&max, -1000.0f, -1000.0f, 0.0f);
    SET_VECTOR(&min, 1000.0f, 1000.0f, 0.0f);
    for (i = 0; i < game->plyr_num + 1; i++) {
        if (i < game->plyr_num) {
            p = game->plyr[i].p;
            d = game->plyr_num >= 3 ? 6.5f : 9.0f;
            p.x = MIN(d, MAX(-d, p.x));
            p.z = MIN(17.0f, MAX(-17.0f, p.z));
            d = game->plyr[i].end ? 9.0f : 7.0f;
            if (fabsf(p.z) < d) {
                p.z = d * END_SIGN(&game->plyr[i]);
            }
            game_GetPlyr2dPos(calg, &game->plyr[i], &wk_v[i], &p);
        } else {
            if (game->ball.stat == 5 || game->ball.stat == 0 || game->ball.bound_cnt >= 3) {
                SET_VECTOR(&p, 0.0f, 0.0f, 0.0f);
            } else {
                p = game->ball.p;
                if (game->ball.top_p.y > 5.0f) {
                    k = 30.0f;
                } else {
                    k = 15.0f;
                }
                RwV3dScale(&q, &game->ball.v, k);
                if (q.y < 0.0f) {
                    q.y = 0.0f;
                }
                RwV3dAdd(&p, &p, &q);
                w = game->is_singles ? 7.0f : 9.0f;
                p.x = MIN(w, MAX(-w, p.x));
                p.y = MIN(25.0f, MAX(0.0f, p.y));
                p.z = MIN(14.0f, MAX(-14.0f, p.z));
            }
            CAM_TransRWCoord(calg->cam, &p, &p);
            CAM_Trans2D(calg->cam, &wk_v[i], &p);
        }
        if (wk_v[i].z > 0.0f) {
            if (wk_v[i].x >= -640000.0f && wk_v[i].x <= 640000.0f) {
                // nothing under this test in the release; 2001, line 328: the same
            } else {
                wk_v[i].x = 0.0f;
            }
            if (wk_v[i].y >= -512000.0f && wk_v[i].y <= 512000.0f) {
                // nothing under this test in the release; 2001, line 332: the same
            } else {
                wk_v[i].y = 0.0f;
            }
            max.x = MAX(max.x, wk_v[i].x);
            max.y = MAX(max.y, wk_v[i].y);
            min.x = MIN(min.x, wk_v[i].x);
            min.y = MIN(min.y, wk_v[i].y);
        }
    }
    RwV3dAdd(&p, &min, &max);
    RwV3dScale(&p, &p, 0.5f);
    ofz = 0.0f;
    RwV3dSub(&q, &min, &p);
    w = 272.0f;
    h = 240.0f;
    if (calg->alg_no == 12) {
        h -= 48.0f;
    } else if (calg->alg_no == 11) {
        // nothing under this test in the release; 2001, line 350: the same
    }

    if (fabsf(q.x) > w + 16.0f || fabsf(q.y) > h + 16.0f) {
        ofz = 10.0f;
    } else if (fabsf(q.x) > w - 4.0f || fabsf(q.y) > h - 4.0f) {
        ofz = 1.0f;
    } else if (ofz == 0.0f && fabsf(q.x) < w - 32.0f && fabsf(q.y) < h - 32.0f) {
        ofz = -5.0f;
    } else if (ofz == 0.0f && fabsf(q.x) < w - 20.0f && fabsf(q.y) < h - 20.0f) {
        ofz = -1.0f;
    }
    p.z = ofz;
    Magmtx_InitMatrix(&mtx);
    Magmtx_RotateZXY(&mtx, &calg->cam->r);
    if (p.x < -8.0f) {
        p.x += 8.0f;
    } else if (p.x > 8.0f) {
        p.x -= 8.0f;
    } else {
        p.x = 0.0f;
    }
    if (p.y < -8.0f) {
        p.y += 8.0f;
    } else if (p.y > 8.0f) {
        p.y -= 8.0f;
    } else {
        p.y = 0.0f;
    }
    k = 1.0f;
    p.x *= k * 0.001f;
    p.y *= k * 0.001f;
    p.z *= k * 0.04f;
    if (calg->alg_no == 11) {
        p.y *= 0.01f;
        p.z *= 0.1f;
    } else if (calg->alg_no == 12) {
        p.y *= 2.0f;
        p.z *= 2.0f;
    }
    if (fabsf(p.x) > 0.001f || fabsf(p.y) > 0.001f || fabsf(p.z) > 0.001f) {
        Magmtx_Transform(&mtx, &p, &p);
        RwV3dSub(&calg->cam->p, &calg->cam->p, &p);
    }
}

/*
================
game_CalgAll

0: the normal view, from high up behind the near end. Follows the players and the ball
================
*/
void game_CalgAll(Calg *calg)
{
    Game *game;
    int i;    // unused

    game = calg->ptr[0];
    if (!game->disp) {
        return;
    }
    if (calg->mode == 0) {
        CAM_SetNearClip(calg->cam, 0.5f);
        CAM_SetFarClip(calg->cam, 150.0f);
        SET_VECTOR(&calg->cam->p, 0.0f, 10.0f, 29.0f);
        SET_VECTOR(&calg->cam->r, 21.0f, 180.0f, 0.0f);
        calg->mode++;
    } else {
        game_CalcAllinView(calg);
    }
}

/*
================
game_CalgBustShot

1, not used: the player's upper body, from the front
================
*/
void game_CalgBustShot(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    PANM *panm;
    MagVec v;
    MagVec p;
    MagVec p0;
    RwFrame *frame;
    RwMatrix *mtx;
    float d;    // unused
    static int bone_no = 12;

    game = calg->ptr[0];
    plyr = &game->plyr[game->rply_plyr_no];
    panm = &game->panm[game->rply_plyr_no];
    frame = RhSkinFrameGetFrame(panm->skin[0], bone_no);
    if (frame) {
        mtx = RwFrameGetMatrix(frame);
        Rwutl_LocalTransform(&p, &mtx->pos);
    }
    frame = RhSkinFrameGetFrame(panm->skin[0], 0);
    if (frame) {
        mtx = RwFrameGetMatrix(frame);
        Rwutl_LocalTransform(&p0, &mtx->pos);
    }
    if (calg->mode == 0) {
        CALG_SetFocus(calg, 1.4f * 4.5f);
        SET_VECTOR(&v, 0.0f, 2.0f, -4.5f * END_SIGN(plyr));
        RwV3dAdd(&calg->watch.p, &plyr->p, &v);
        calg->watch.t = p;
        calg->wk_v0 = calg->watch.t;
        CALG_SetCamByView(calg);
        calg->mode++;
    } else {
        calg->watch.t.x = calg->wk_v0.x * 0.7f + p.x * 0.3f;
        calg->watch.t.z = calg->wk_v0.z * 0.7f + p.z * 0.3f;
        calg->watch.t.y = calg->wk_v0.y * 0.7f + p.y * 0.3f;
        calg->watch.p.x += 0.02f * END_SIGN(plyr);
        calg->watch.p.z += 0.02f * END_SIGN(plyr);
        RwV3dSub(&v, &calg->watch.p, &calg->watch.t);
        if (Magvec_GetSizeVector(&v) < 5.0f) {
            Magvec_ResizeVector(&v, &v, 5.0f);
            RwV3dAdd(&calg->watch.p, &v, &calg->watch.t);
        }
        calg->wk_v0 = calg->watch.t;
        CALG_SetCamByView(calg);
    }
}

/*
================
game_CalgMinamitaniA

2, not used: turns around the player, from the front, for 70 frames
================
*/
void game_CalgMinamitaniA(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;
    MagVec p;    // unused
    MagVec p0;    // unused
    RwFrame *frame;    // unused
    RwMatrix *mtx;    // unused
    float d;    // unused

    game = calg->ptr[0];
    plyr = &game->plyr[game->rply_plyr_no];
    if (calg->mode == 0) {
        SET_VECTOR(&v, -1.5f * END_SIGN(plyr), 1.7f, -4.5f * END_SIGN(plyr));
        RwV3dAdd(&calg->watch.p, &plyr->p, &v);
        SET_VECTOR(&calg->watch.t, plyr->p.x, 1.7f, plyr->p.z - 0.5f * END_SIGN(plyr));
        CALG_SetCamByView(calg);
        calg->mode++;
    } else {
        if (calg->timer < 70) {
            RwV3dSub(&v, &calg->watch.t, &calg->watch.p);
            Magvec_RotateY(&v, &v, -0.6f * END_SIGN(plyr));
            RwV3dScale(&v, &v, 0.995f);
            RwV3dSub(&calg->watch.p, &calg->watch.t, &v);
        }
        CALG_SetCamByView(calg);
    }
}

/*
================
game_CalgMinamitaniB

3, not used: turns around the player, from behind, from frame 21 to 79
================
*/
void game_CalgMinamitaniB(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;
    MagVec p;    // unused
    MagVec p0;    // unused
    RwFrame *frame;    // unused
    RwMatrix *mtx;    // unused
    float d;    // unused

    game = calg->ptr[0];
    plyr = &game->plyr[game->rply_plyr_no];
    if (calg->mode == 0) {
        SET_VECTOR(&v, -1.5f * END_SIGN(plyr), 1.7f, 2.5f * END_SIGN(plyr));
        RwV3dAdd(&calg->watch.p, &plyr->p, &v);
        SET_VECTOR(&calg->watch.t, plyr->p.x, 1.7f, plyr->p.z);
        CALG_SetCamByView(calg);
        calg->mode++;
    } else {
        if (calg->timer >= 21 && calg->timer < 80) {
            RwV3dSub(&v, &calg->watch.t, &calg->watch.p);
            Magvec_RotateY(&v, &v, 0.6f * END_SIGN(plyr));
            RwV3dScale(&v, &v, 1.01f);
            RwV3dSub(&calg->watch.p, &calg->watch.t, &v);
        }
        CALG_SetCamByView(calg);
    }
}

/*
================
game_CalgMinamitaniC

4, not used: the player from the front, coming nearer from frame 31 to 44
================
*/
void game_CalgMinamitaniC(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;
    MagVec p;    // unused
    MagVec p0;    // unused
    RwFrame *frame;    // unused
    RwMatrix *mtx;    // unused
    float d;    // unused

    game = calg->ptr[0];
    plyr = &game->plyr[game->rply_plyr_no];
    if (calg->mode == 0) {
        SET_VECTOR(&v, -1.5f * END_SIGN(plyr), 1.8f, -8.5f * END_SIGN(plyr));
        RwV3dAdd(&calg->watch.p, &plyr->p, &v);
        SET_VECTOR(&calg->watch.t, plyr->p.x, 1.8f, plyr->p.z - 0.5f * END_SIGN(plyr));
        CALG_SetCamByView(calg);
        calg->mode++;
    } else {
        if (calg->timer >= 31 && calg->timer < 45) {
            RwV3dSub(&v, &calg->watch.t, &calg->watch.p);
            RwV3dScale(&v, &v, 0.92f);
            RwV3dSub(&calg->watch.p, &calg->watch.t, &v);
        }
        CALG_SetCamByView(calg);
    }
}

/*
================
game_CalgMinamitaniD

5, not used: the player over the opponent's shoulder. From frame 10 to 54 it turns around the player, up and down again
================
*/
void game_CalgMinamitaniD(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    PLYR *opp;
    MagVec v;
    MagVec p;    // unused
    MagVec p0;    // unused
    RwFrame *frame;    // unused
    RwMatrix *mtx;    // unused
    float t;
    float k;    // unused

    game = calg->ptr[0];
    plyr = &game->plyr[game->rply_plyr_no];
    opp = plyr->opp_plyr;
    if (calg->mode == 0) {
        SET_VECTOR(&calg->watch.t, plyr->p.x - 0.5f * END_SIGN(plyr), 1.7f, plyr->p.z);
        RwV3dSub(&v, &opp->p, &calg->watch.t);
        RwV3dScale(&v, &v, 1.2f);
        RwV3dAdd(&calg->watch.p, &opp->p, &v);
        calg->watch.p.y = 1.7f;

        RwV3dSub(&v, &calg->watch.t, &calg->watch.p);
        Magvec_RotateY(&v, &v, -10.0f * END_SIGN(plyr));
        RwV3dSub(&calg->watch.p, &calg->watch.t, &v);
        calg->wk[0] = Magvec_GetSizeVectorXZ(&v);
        CALG_SetCamByView(calg);
        CAM_SetNearClip(calg->cam, 0.5f);
        calg->focus_x = 4.5f;
        calg->mode++;
    } else {
        if (calg->timer >= 10 && calg->timer < 55) {
            RwV3dSub(&v, &calg->watch.t, &calg->watch.p);
            Magvec_RotateY(&v, &v, -4.0f * END_SIGN(plyr));
            v.y = 0.0f;
            t = calg->timer - 10;
            if (t > 22.0f) {
                t = 44.0f - t;
            }
            RwV3dScale(&v, &v, 0.935f);
            v.y = -t / 3.0f;
            RwV3dSub(&calg->watch.p, &calg->watch.t, &v);
            CALG_SetFocus(calg, calg->focus_x * 0.99f);
        }
        CALG_SetCamByView(calg);
    }
}

/*
================
game_CalgWatchPlayer

6, not used: from just beyond the net, looks at a point between the player and the ball
================
*/
void game_CalgWatchPlayer(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    PANM *panm;
    MagVec v;    // unused
    MagVec p;
    MagVec p0;    // unused
    RwFrame *frame;    // unused
    RwMatrix *mtx;    // unused
    float d;

    game = calg->ptr[0];
    plyr = &game->plyr[game->rply_plyr_no];
    panm = &game->panm[game->rply_plyr_no];
    if (calg->mode == 0) {
        SET_VECTOR(&calg->watch.p, 0.0f, 2.5f, -2.0f * END_SIGN(plyr));
        Magvec_Blend(&calg->watch.t, &plyr->p, &game->ball.p, 0.8f);
        calg->watch.t.y = 1.4f;
        calg->wk_v0 = calg->watch.t;
        d = Magvec_GetDistance(&calg->watch.t, &calg->watch.p);
        CALG_SetFocus(calg, d / 6.0f * 4.5f);
        CALG_SetCamByView(calg);
        CAM_SetNearClip(calg->cam, 0.5f);
        calg->mode++;
    } else {
        Magvec_Blend(&p, &plyr->p, &game->ball.p, 0.8f);
        calg->watch.t.x = calg->wk_v0.x * 0.8f + p.x * 0.2f;
        calg->watch.t.z = calg->wk_v0.z * 0.8f + p.z * 0.2f;
        calg->wk_v0 = calg->watch.t;
        d = Magvec_GetDistance(&calg->watch.t, &calg->watch.p);
        CALG_SetFocus(calg, d / 6.0f * 4.5f);
        CALG_SetCamByView(calg);
    }
}

/*
================
game_CalgService

7: from low behind the server, in singles against the computer when the server is at the near end. When the ball is tossed,
the camera goes over to the place of game_CalgAll. A player's own serve is shown by game_CalgService2
================
*/
void game_CalgService(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;
    static float k;

    game = calg->ptr[0];
    plyr = &game->plyr[game->score.server];
    if (calg->mode == 0) {
        SET_VECTOR(&calg->cam->r, 8.1f, 180.0f, 0.0f);
        k = 0.99f;
        calg->mode++;
    }
    if (game->is_singles && game->cpu_num == 1 && !plyr->is_cpu && plyr->end == 0 && game->game_mode) {
        if (plyr->stat == 1 && game->ball.stat == 0 && game->cur_calg == calg && game->toss_up_timer > 0
                && !plyr->drop_shot) {
            calg->next_alg_no = 8;
            return;
        }
    }

    if (plyr->stat == 4) {
        calg->next_alg_no = 0;
    } else if (plyr->stat == 1 && plyr->ball->stat) {
        if (calg->mode == 1) {
            if (calg->cam->r.x < 21.0f) {
                calg->cam->r.x += 0.2f;
                calg->cam->p.y += 0.1f;
                calg->cam->p.z += SIGN(calg->cam->p.z) * 0.1f;
                calg->mode++;
            }
        } else if (calg->mode == 2) {
            SET_VECTOR(&v, 0.0f, 10.0f, 29.0f);
            Magvec_Blend(&calg->cam->p, &calg->cam->p, &v, k);
            SET_VECTOR(&v, 21.0f, 180.0f, 0.0f);
            Magvec_Blend(&calg->cam->r, &calg->cam->r, &v, k);
            k = MAX(0.0f, k - 0.01f);
            if (k < 0.7f) {
                calg->mode++;
            }
        }
        if (calg->mode < 3) {
            game_CalcAllinView(calg);
        }
        if (calg->mode < 2) {
            calg->timer = 0;
        }
    } else {
        SET_VECTOR(&calg->cam->p, plyr->p.x * 0.7f, 2.3f, 20.0f * END_SIGN(plyr));
        calg->timer = 0;
    }
}

/*
================
game_CalgService2

8: a player's serve, from beyond the tossed ball. The ball is a false one, antcp_ball, until inchiki_ball_timer runs out
("inchiki": fake)
================
*/
void game_CalgService2(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;
    MagVec p;    // unused
    MagVec dv;
    MagMtx mtx;    // unused
    float k;    // unused
    float d;    // unused
    float f;    // unused

    game = calg->ptr[0];
    plyr = &game->plyr[game->score.server];
    if (calg->mode == 0) {
        if (game->ball.stat == 0 && game->toss_up_timer >= 26) {
            calg->timer = 0;
            return;
        }

        CAM_SetNearClip(calg->cam, 0.2f);
        CAM_SetFarClip(calg->cam, 100.0f);
        calg->watch.p = calg->cam->p;

        calg->watch.t = plyr->p;
        calg->watch.t.y = plyr->save.height * 0.6f - 0.2f;
        calg->wk[0] = 1.0f;
        calg->mode++;
    }
    CALG_SetFocus(calg, calg->wk[0] * 4.5f);
    calg->wk[0] += 0.01f;
    calg->watch.t.y += 0.01f;
    calg->watch.t.z += -0.01f;
    RwV3dSub(&v, &game->antcp_ball[0].p, &calg->watch.t);
    Magvec_ResizeVector(&dv, &v, 1.1f);
    RwV3dAdd(&v, &v, &calg->watch.t);
    RwV3dAdd(&calg->watch.p, &v, &dv);
    calg->watch.p.x += 0.2f * HAND_SIGN(plyr);
    CALG_SetCamByView(calg);
    if (calg->timer >= 26 && game->inchiki_ball_timer == 1) {
        if (game->cur_calg == calg) {
            game->scene_change = 1;
        }
        calg->next_alg_no = 0;
    }
}

/*
================
game_CalgBirdView

9, not used: the whole court from straight above
================
*/
void game_CalgBirdView(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    PANM *panm;
    MagVec v;    // unused
    MagVec p;    // unused
    MagVec p0;    // unused
    RwFrame *frame;    // unused
    RwMatrix *mtx;    // unused
    float d;    // unused

    game = calg->ptr[0];
    plyr = &game->plyr[game->rply_plyr_no];
    panm = &game->panm[game->rply_plyr_no];
    if (calg->mode == 0) {
        CALG_SetFocus(calg, 0.6f * 4.5f);
        SET_VECTOR(&calg->cam->p, 0.0f, 50.0f, 0.0f);
        SET_VECTOR(&calg->cam->r, 90.0f, 180.0f, 0.0f);
        calg->mode++;
    } else {
        SET_VECTOR(&calg->cam->p, 0.0f, 50.0f, 0.0f);
        SET_VECTOR(&calg->cam->r, 90.0f, 180.0f, 0.0f);
    }
}

/*
================
game_CalgWideAll

10: the second view the player can choose, lower and wider than game_CalgAll
================
*/
void game_CalgWideAll(Calg *calg)
{
    Game *game;
    int i;    // unused

    game = calg->ptr[0];
    if (!game->disp) {
        return;
    }
    if (calg->mode == 0) {
        CALG_SetFocus(calg, 0.8f * 4.5f);
        SET_VECTOR(&calg->cam->p, 0.0f, 6.0f, 24.0f);
        SET_VECTOR(&calg->cam->r, 16.0f, 180.0f, 0.0f);
        CAM_SetNearClip(calg->cam, 1.0f);
        calg->mode++;
    }
    game_CalcAllinView(calg);
}

/*
================
game_CalgLowAll

11: the fourth view the player can choose, from low behind the near end. Only in singles
================
*/
void game_CalgLowAll(Calg *calg)
{
    Game *game;
    int i;    // unused

    game = calg->ptr[0];
    if (!game->disp) {
        return;
    }
    if (calg->mode == 0) {
        CALG_SetFocus(calg, 0.85f * 4.5f);
        SET_VECTOR(&calg->cam->p, 0.0f, 2.5f, 18.0f);

        SET_VECTOR(&calg->cam->r, 10.0f, 180.0f, 0.0f);
        calg->mode++;
    }
    game_CalcAllinView(calg);
}

/*
================
game_CalgHighAll

12: the third view the player can choose, from very high up
================
*/
void game_CalgHighAll(Calg *calg)
{
    Game *game;
    int i;    // unused

    game = calg->ptr[0];
    if (!game->disp) {
        return;
    }
    if (calg->mode == 0) {
        CALG_SetFocus(calg, 0.7f * 4.5f);
        CAM_SetNearClip(calg->cam, 10.0f);
        CAM_SetFarClip(calg->cam, 100.0f);
        SET_VECTOR(&calg->cam->p, 0.0f, 45.0f, 25.0f);
        SET_VECTOR(&calg->cam->r, 60.0f, 180.0f, 0.0f);
        calg->mode++;
    }
    game_CalcAllinView(calg);
}

/*
================
game_CalgChaseBall

13, not used: from beside the last bounce, looks at the ball
================
*/
void game_CalgChaseBall(Calg *calg)
{
    Game *game;
    BALL *ball;
    MagVec v;
    float d;
    float min_y;    // unused
    int i;    // unused
    int t;    // unused

    game = calg->ptr[0];
    ball = &game->ball;
    if (calg->mode == 0) {
        CAM_SetNearClip(calg->cam, 0.1f);

        SET_VECTOR(&v, 0.2f, 0.3f, 0.5f);
        if (game->plyr[game->rply_plyr_no].end) {
            v.z *= -1.0f;
        }
        RwV3dAdd(&calg->watch.p, &game->last_drop_p, &v);

        calg->watch.t = ball->p;
        calg->mode++;
    } else {
        calg->watch.t = ball->p;
    }
    d = Magvec_GetDistance(&calg->watch.t, &calg->watch.p) / 5.0f;
    d = sqrtf(d);
    CALG_SetFocus(calg, d * 4.5f);
    CALG_SetCamByView(calg);
}

/*
================
game_CalgBehindPlayer

14, not used: from behind the player, looks at the middle of the net
================
*/
void game_CalgBehindPlayer(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;    // unused

    game = calg->ptr[0];
    plyr = &game->plyr[game->rply_plyr_no];
    if (calg->mode == 0) {
        CALG_SetFocus(calg, 0.8f * 4.5f);
        SET_VECTOR(&calg->watch.t, 0.0f, 1.0f, 0.0f);
        calg->mode++;
    }
    SET_VECTOR(&calg->watch.p, 0.0f, 2.0f, 20.0f * END_SIGN(plyr));
    calg->watch.p.x = plyr->p.x;
    CALG_SetCamByView(calg);
}

/*
================
game_CalgIntroVs

15: the court from one corner, while the names of the players are shown before a match
================
*/
void game_CalgIntroVs(Calg *calg)
{
    Game *game;
    static MagVec pr[13][2] = {
        {
            { -19.001183f, 4.000294f, 15.9109f },
            { 3.787149f, 132.636856f, -0.019782f }
        },
        {
            { -25.021963f, 13.145206f, 29.11915f },
            { 11.311655f, 148.32854f, 0.910212f }
        },
        {
            { -23.810118f, 10.197476f, 21.555147f },
            { 9.511616f, 140.450745f, 1.693504f }
        },
        {
            { -37.072227f, 14.04254f, 31.177599f },
            { 9.087824f, 133.67903f, 1.274875f }
        },
        {
            { -19.001183f, 4.000294f, 15.9109f },
            { 3.787149f, 132.636856f, -0.019782f }
        },
        {
            { -19.001183f, 4.000294f, 15.9109f },
            { 3.787149f, 132.636856f, -0.019782f }
        },
        {
            { -25.021963f, 13.145206f, 29.11915f },
            { 11.311655f, 148.32854f, 0.910212f }
        },
        {
            { -23.810118f, 10.197476f, 21.555147f },
            { 9.511616f, 140.450745f, 1.693504f }
        },
        {
            { -37.072227f, 14.04254f, 31.177599f },
            { 9.087824f, 133.67903f, 1.274875f }
        },
        {
            { -23.810118f, 10.197476f, 21.555147f },
            { 9.511616f, 140.450745f, 1.693504f }
        },
        {
            { -23.810118f, 10.197476f, 21.555147f },
            { 9.511616f, 140.450745f, 1.693504f }
        },
        {
            { -23.810118f, 10.197476f, 21.555147f },
            { 9.511616f, 140.450745f, 1.693504f }
        },
        {
            { -23.810118f, 10.197476f, 21.555147f },
            { 9.511616f, 140.450745f, 1.693504f }
        }
    };

    game = calg->ptr[0];
    if (calg->mode == 0) {
        calg->cam->p = pr[game->cort.type][0];
        calg->cam->r = pr[game->cort.type][1];
        calg->mode++;
    }
}

/*
================
game_CalgRplyFixed

16, not used: a fixed camera of the court, another one each time
================
*/
void game_CalgRplyFixed(Calg *calg)
{
    Game *game;
    GameCalgPr *pr;

    game = calg->ptr[0];
    if (calg->mode == 0) {
        pr = &game_calg_pr[game->cort.type][game->rply_fixed_cam_idx];
        calg->cam->p = pr->p;
        calg->cam->r = pr->r;

        calg->wk[0] = pr->pan_ok;

        calg->watch.p = calg->cam->p;
        SET_VECTOR(&calg->wk_v0, 0.0f, 1.0f, 0.0f);
        game->rply_fixed_cam_idx++;
        if (pr[1].p.y < -100.0f) {
            game->rply_fixed_cam_idx = 0;
        }
        calg->mode++;
    }
    if (calg->wk[0] != 0.0f) {
        Magvec_Blend(&calg->watch.t, &game->ball.p, &calg->wk_v0, 0.7f);
        CALG_SetCamByView(calg);
    }
}

/*
================
game_CalgLookDown

17, not used: looks at the ball from above the place where it crosses the net
================
*/
void game_CalgLookDown(Calg *calg)
{
    Game *game;
    int i;

    game = calg->ptr[0];
    if (calg->mode == 0) {
        CALG_SetFocus(calg, 0.8f * 4.5f);
        CAM_SetNearClip(calg->cam, 0.5f);
        calg->watch.p = game->ball.top_p;
        for (i = 0; i < game->antcp_time; i++) {
            if (fabsf(game->antcp_ball[i].p.z) < 1.0f) {
                calg->watch.p = game->antcp_ball[i].p;
                break;
            }
        }

        calg->watch.p.y += 0.6f;
        calg->watch.p.x *= 0.9f;
        calg->watch.t = game->ball.p;
        calg->mode++;
    }
    // wk_v0 is not set here: 1% of what another camera left there
    Magvec_Blend(&calg->watch.t, &game->ball.p, &calg->wk_v0, 0.99f);
    CALG_SetCamByView(calg);
}

/*
================
game_CalgTraining

18: the normal view of the training. In levels 2, 3 and 8 to 11 it comes forward with the player
================
*/
void game_CalgTraining(Calg *calg)
{
    Game *game;
    float z;

    game = calg->ptr[0];
    switch (game->trng_level) {
    case 2:
    case 3:
    case 8:
    case 9:
    case 10:
    case 11:
        z = 11.885f - MIN(11.885f, game->plyr[0].p.z);
        break;
    default:
        z = 0.0f;
    }
    SET_VECTOR(&calg->cam->p, 0.0f, 11.0f, 32.0f - z);
    SET_VECTOR(&calg->cam->r, z / 4.0f + 21.0f, 180.0f, 0.0f);
    calg->mode++;
}

/*
================
game_CalgCoach

19: camera rply_fixed_cam_idx of game_calg_trng_pr, which shows the coach
================
*/
void game_CalgCoach(Calg *calg)
{
    Game *game;
    GameCalgPr *pr;
    MagVec v;
    float dry;

    game = calg->ptr[0];
    if (calg->mode == 0) {
        pr = &game_calg_trng_pr[game->rply_fixed_cam_idx];
        dry = game->panm[1].rot.cur;
        Magvec_RotateY(&v, &pr->p, dry);
        RwV3dAdd(&calg->cam->p, &v, &game->plyr[1].p);
        calg->cam->r = pr->r;
        calg->cam->r.y += dry;
        calg->wk[0] = pr->pan_ok;
        calg->mode++;
    }
    if (calg->wk[0] != 0.0f) {
        // nothing under this test in the release
    }
}

/*
================
game_CalgCoach2

20: the same, but the camera moves there from where it is now, in two seconds
================
*/
void game_CalgCoach2(Calg *calg)
{
    Game *game;
    GameCalgPr *pr;
    MagMtx mtx;
    MagVec pl_p;
    MagVec v;
    MagVec r;
    float dry;

    game = calg->ptr[0];
    if (calg->mode == 0) {
        pl_p = game->plyr[1].p;
        pr = &game_calg_trng_pr[game->rply_fixed_cam_idx];
        dry = game->panm[1].rot.cur;
        Magvec_RotateY(&v, &pr->p, dry);

        calg->wk_v0 = calg->cam->p;
        RwV3dAdd(&calg->wk_v1, &v, &game->plyr[1].p);

        Magmtx_InitMatrix(&mtx);
        Magmtx_RotateZXY(&mtx, &calg->cam->r);
        SET_VECTOR(&calg->wk_v2, 0.0f, 0.0f, Magvec_GetDistanceXZ(&pl_p, &calg->cam->p));
        Magmtx_TransformRot(&mtx, &calg->wk_v2, &calg->wk_v2);
        RwV3dAdd(&calg->wk_v2, &calg->wk_v2, &calg->cam->p);

        Magmtx_InitMatrix(&mtx);
        r = pr->r;
        r.y += dry;
        Magmtx_RotateZXY(&mtx, &r);
        SET_VECTOR(&calg->wk_v3, 0.0f, 0.0f, Magvec_GetDistanceXZ(&pl_p, &calg->wk_v1));
        Magmtx_TransformRot(&mtx, &calg->wk_v3, &calg->wk_v3);
        RwV3dAdd(&calg->wk_v3, &calg->wk_v3, &calg->wk_v1);

        calg->wk[0] = 0.0f;
        calg->mode++;
    }
    if (calg->wk[0] < 1.0f) {
        Magvec_Blend(&calg->watch.p, &calg->wk_v1, &calg->wk_v0, calg->wk[0]);
        Magvec_Blend(&calg->watch.t, &calg->wk_v3, &calg->wk_v2, calg->wk[0]);
        calg->wk[0] += 1.0f / (MAIN_GetFPS() * 2);
    } else {
        calg->watch.p = calg->wk_v1;
        calg->watch.t = calg->wk_v3;
    }
    CALG_SetCamByView(calg);
}

/*
================
game_CalgMusic

21: the music game
================
*/
void game_CalgMusic(Calg *calg)
{
    Game *game;

    game = calg->ptr[0];
    if (calg->mode == 0) {
        SET_VECTOR(&calg->cam->p, 0.0f, 9.0f, 17.0f);
        SET_VECTOR(&calg->cam->r, 23.0f, 180.0f, 0.0f);
        calg->mode++;
    }
}

/*
================
game_CalgShooting

22: the colour mode
================
*/
void game_CalgShooting(Calg *calg)
{
    Game *game;

    game = calg->ptr[0];
    if (calg->mode == 0) {
        SET_VECTOR(&calg->cam->p, 0.0f, 10.0f, 29.0f);
        SET_VECTOR(&calg->cam->r, 20.0f, 180.0f, 0.0f);
        calg->mode++;
    }
}

/*
================
_game_CalgReplay1

23: the replay cameras 23 to 31 are in game_cm2.c
================
*/
void _game_CalgReplay1(Calg *calg)
{
    game_CalgReplay1(calg);
}

/*
================
_game_CalgReplay2
================
*/
void _game_CalgReplay2(Calg *calg)
{
    game_CalgReplay2(calg);
}

/*
================
_game_CalgReplay3
================
*/
void _game_CalgReplay3(Calg *calg)
{
    game_CalgReplay3(calg);
}

/*
================
_game_CalgReplay4
================
*/
void _game_CalgReplay4(Calg *calg)
{
    game_CalgReplay4(calg);
}

/*
================
_game_CalgReplay5
================
*/
void _game_CalgReplay5(Calg *calg)
{
    game_CalgReplay5(calg);
}

/*
================
_game_CalgReplay6
================
*/
void _game_CalgReplay6(Calg *calg)
{
    game_CalgReplay6(calg);
}

/*
================
_game_CalgReplay7
================
*/
void _game_CalgReplay7(Calg *calg)
{
    game_CalgReplay7(calg);
}

/*
================
_game_CalgReplay8
================
*/
void _game_CalgReplay8(Calg *calg)
{
    game_CalgReplay8(calg);
}

/*
================
_game_CalgReplay9
================
*/
void _game_CalgReplay9(Calg *calg)
{
    game_CalgReplay9(calg);
}

/*
================
game_CalgReplayC1

32: a tilted picture of the player, first from high up in front, then from the ground beyond the bounce. After the bounce the
view opens
================
*/
void game_CalgReplayC1(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;
    GameEvent *ev;

    game = calg->ptr[0];
    ev = &game->rply_event[game->rply_event_idx];
    plyr = &game->plyr[ev->plyr_no];
    switch (calg->mode) {
    case 0:
        SET_VECTOR(&calg->watch.yd, sinf(DEG2RAD(20.0f)) * HAND_SIGN(plyr), cosf(DEG2RAD(20.0f)), 0.0f);
        calg_SetPlyrOfstPos(plyr, &calg->wk_v0, 10.6f, 5.0f, -10.6f, 0.0f);
        RwV3dSub(&v, &ev->drop_p, &plyr->p);
        Magvec_ResizeVector(&v, &v, 7.5f);
        v.y = 0.2f;
        RwV3dAdd(&calg->wk_v1, &v, &ev->drop_p);
        SET_VECTOR(&calg->wk_v2, 0.0f, 0.0f, 0.0f);
        SET_VECTOR(&calg->wk_v3, 0.0f, 0.0f, 0.0f);
        calg_SetWatchInterpTime(calg, MAIN_GetFPS() * 2, 0.0f);
        calg->wk[0] = 7.0f;
        CALG_SetFocus(calg, FOV2FOCUS(calg->wk[0]));
        calg->mode++;
        // fall through
    case 1:
        calg_ExecWatchInterp(calg);
        calg->watch.t = game_GetBonePos(game, plyr->no, 7);
        if (game->rally_time == ev->hit_t) {
            calg_SetFocusInterp(calg, calg->wk[0], 10.0f, ev->drop_t - game->rally_time);
            calg->mode++;
        }
        break;
    case 2:
        calg_ExecWatchInterp(calg);
        calg->watch.t = game_GetBonePos(game, plyr->no, 7);
        if (game->rally_time == ev->drop_t) {
            CAM_SetNearClip(calg->cam, 0.1f);
            calg_SetFocusInterp(calg, 10.0f, 30.0f, MAIN_GetFPS());
            calg->timer = 0;
            calg->mode++;
        }
        break;
    case 3:
        if (calg_ExecFocusInterp(calg)) {
            calg->mode = -1;
        }
    }
    CALG_SetCamByView(calg);
}

/*
================
game_CalgReplayC2

33: the player from behind, from the ground. After the hit the camera goes up behind the player and follows the ball
================
*/
void game_CalgReplayC2(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;
    GameEvent *ev;

    game = calg->ptr[0];
    ev = &game->rply_event[game->rply_event_idx];
    plyr = &game->plyr[ev->plyr_no];
    switch (calg->mode) {
    case 0:
        CAM_SetNearClip(calg->cam, 0.1f);
        calg_SetPlyrOfstPos(plyr, &calg->watch.p, -3.5f, 0.1f, 3.5f, 0.0f);
        calg->wk[0] = 20.0f;
        CALG_SetFocus(calg, FOV2FOCUS(calg->wk[0]));
        calg->mode++;
        // fall through
    case 1:
        calg->watch.t = game_GetBonePos(game, plyr->no, 7);
        if (game->rally_time == ev->hit_t) {
            calg_SetWatchInterpTime(calg, ev->drop_t - game->rally_time, 0.0f);
            calg->wk_v0 = calg->watch.p;
            RwV3dSub(&v, &plyr->p, &ev->drop_p);
            Magvec_ResizeVector(&v, &v, 3.5f);
            v.y = 2.0f;
            RwV3dAdd(&calg->wk_v1, &v, &plyr->p);
            SET_VECTOR(&calg->wk_v2, 0.0f, 0.0f, 0.0f);
            SET_VECTOR(&calg->wk_v3, 0.0f, 0.0f, 0.0f);
            calg->mode++;
        }
        break;
    case 2:
        calg_ExecWatchInterp(calg);
        calg->watch.t = game->ball.p;
        if (game->rally_time == ev->drop_t) {
            calg_SetFocusInterp(calg, calg->wk[0], 10.0f, MAIN_GetFPS());
            calg->timer = 0;
            calg->mode++;
        }
        break;
    case 3:
        calg->watch.t = game->ball.p;
        if (calg_ExecFocusInterp(calg)) {
            calg->mode = -1;
        }
    }
    CALG_SetCamByView(calg);
}

/*
================
game_CalgReplayA1

34: the player from the front, going away from very near
================
*/
void game_CalgReplayA1(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;
    GameEvent *ev;
    int dt;

    game = calg->ptr[0];
    ev = &game->rply_event[game->rply_event_idx];
    plyr = &game->plyr[ev->plyr_no];
    switch (calg->mode) {
    case 0:
        CAM_SetNearClip(calg->cam, 0.1f);
        dt = ev->hit_t + MAIN_GetFPS() / 2 - game->rally_time;
        calg_SetWatchInterpTime(calg, dt, 0.0f);
        game_CalgSetRndSgn(calg);
        calg->wk_v2 = game->rply_anm[plyr->no][game->rply_anm_cur].p;
        calg->wk_v3 = game->rply_anm[plyr->no][game->rply_anm_cur + dt].p;
        calg->wk_v2.y = calg->wk_v3.y = 0.0f;
        v = calg_OfstV(plyr, 1.4f, 45.0f, 0.1f, calg->wk[4]);
        RwV3dAdd(&calg->wk_v0, &calg->wk_v2, &v);
        v = calg_OfstV(plyr, 5.0f, 45.5f, 0.5f, calg->wk[4]);
        RwV3dAdd(&calg->wk_v1, &calg->wk_v3, &v);
        calg->wk_v2.y = calg->wk_v3.y = plyr->save.height * 1.3f / 1.85f;
        CALG_SetFocus(calg, FOV2FOCUS(30.0f));
        calg->mode++;
        // fall through
    case 1:
        calg_ExecWatchInterp(calg);
        if (game->rally_time == ev->hit_t + MAIN_GetFPS() / 2) {
            calg->mode = -1;
        }
        break;
    }
    CALG_SetCamByView(calg);
}

/*
================
game_CalgReplayB1

35: from the ground beyond the bounce, looks at the ball
================
*/
void game_CalgReplayB1(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;
    GameEvent *ev;

    game = calg->ptr[0];
    ev = &game->rply_event[game->rply_event_idx];
    plyr = &game->plyr[ev->plyr_no];
    switch (calg->mode) {
    case 0:
        CAM_SetNearClip(calg->cam, 0.1f);
        game_CalgSetRndSgn(calg);
        v = calg_OfstV(plyr, 2.0f, 45.5f, 0.2f, calg->wk[4]);
        RwV3dAdd(&calg->watch.p, &v, &ev->drop_p);
        calg_SetFocusInterp(calg, 10.0f, 25.0f, ev->drop_t + MAIN_GetFPS() - game->rally_time);
        calg->mode++;
        // fall through
    case 1:
        calg->watch.t = game->ball.p;
        calg_ExecFocusInterp(calg);
        if (game->rally_time == ev->drop_t + MAIN_GetFPS()) {
            calg->mode = -1;
        }
        break;
    }
    CALG_SetCamByView(calg);
}

/*
================
game_CalgReplayA2

36: the player from the front, coming nearer from far away
================
*/
void game_CalgReplayA2(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;
    GameEvent *ev;
    int dt;

    game = calg->ptr[0];
    ev = &game->rply_event[game->rply_event_idx];
    plyr = &game->plyr[ev->plyr_no];
    switch (calg->mode) {
    case 0:
        CAM_SetNearClip(calg->cam, 0.5f);
        CAM_SetFarClip(calg->cam, 80.0f);
        dt = ev->hit_t + MAIN_GetFPS() / 2 - game->rally_time;
        calg_SetWatchInterpTime(calg, dt, 0.0f);
        game_CalgSetRndSgn(calg);
        calg->wk_v2 = game->rply_anm[plyr->no][game->rply_anm_cur].p;
        calg->wk_v3 = game->rply_anm[plyr->no][game->rply_anm_cur + dt].p;
        calg->wk_v2.y = calg->wk_v3.y = 0.0f;
        v = calg_OfstV(plyr, 15.0f, 30.0f, 2.0f, calg->wk[4]);
        RwV3dAdd(&calg->wk_v0, &calg->wk_v2, &v);
        v = calg_OfstV(plyr, 5.0f, 30.0f, 0.5f, calg->wk[4]);
        RwV3dAdd(&calg->wk_v1, &calg->wk_v3, &v);
        calg->wk_v2.y = calg->wk_v3.y = plyr->save.height * 1.3f / 1.85f;
        CALG_SetFocus(calg, FOV2FOCUS(25.0f));
        calg->mode++;
        // fall through
    case 1:
        calg_ExecWatchInterp(calg);
        if (game->rally_time == ev->hit_t + MAIN_GetFPS() / 2) {
            calg->mode = -1;
        }
        break;
    }
    CALG_SetCamByView(calg);
}

/*
================
game_CalgReplayB2

37: goes past the player, from the front to behind, and looks towards the bounce
================
*/
void game_CalgReplayB2(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;
    GameEvent *ev;

    game = calg->ptr[0];
    ev = &game->rply_event[game->rply_event_idx];
    plyr = &game->plyr[ev->plyr_no];
    switch (calg->mode) {
    case 0:
        CAM_SetNearClip(calg->cam, 0.1f);
        calg_SetWatchInterpTime(calg, ev->drop_t + MAIN_GetFPS() / 2 - game->rally_time,
                ev->drop_t - game->rally_time);
        game_CalgSetRndSgn(calg);
        calg_SetPlyrOfstPos(plyr, &calg->wk_v0, sinf(DEG2RAD(30.0f)) * 3.5f, 0.5f,
                cosf(DEG2RAD(30.0f)) * -3.5f, calg->wk[4]);
        calg_SetPlyrOfstPos(plyr, &calg->wk_v1, sinf(DEG2RAD(30.0f)) * 3.5f, 3.0f,
                cosf(DEG2RAD(30.0f)) * 3.5f, calg->wk[4]);
        v = game_GetBonePos(game, plyr->no, 0);
        Magvec_Blend(&calg->wk_v2, &v, &game->ball.p, 0.5f);
        calg->wk_v3 = ev->drop_p;
        calg_SetFocusInterp(calg, 25.0f, 15.0f, ev->drop_t + MAIN_GetFPS() - game->rally_time);
        calg->mode++;
        // fall through
    case 1:
        calg_ExecWatchInterp(calg);
        calg_ExecFocusInterp(calg);
        if (game->rally_time == ev->drop_t + MAIN_GetFPS()) {
            calg->mode = -1;
        }
        break;
    }
    CALG_SetCamByView(calg);
}

/*
================
game_CalgReplayD2

38, not used: from the ground behind the player, looks at the opponent, then at the bounce
================
*/
void game_CalgReplayD2(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;
    GameEvent *ev;

    game = calg->ptr[0];
    ev = &game->rply_event[game->rply_event_idx];
    plyr = &game->plyr[ev->plyr_no];
    switch (calg->mode) {
    case 0:
        CAM_SetNearClip(calg->cam, 0.1f);
        calg_SetWatchInterpTime(calg, ev->drop_t - game->rally_time, 0.0f);
        game_CalgSetRndSgn(calg);
        RwV3dSub(&v, &plyr->p, &plyr->opp_plyr->p);
        Magvec_RotateY(&v, &v, calg->wk[4] * 10.0f);
        Magvec_ResizeVector(&v, &v, 4.5f);
        RwV3dAdd(&calg->wk_v0, &plyr->p, &v);
        calg->wk_v1 = calg->wk_v0;
        calg->wk_v2 = game_GetBonePos(game, plyr->opp_plyr->no, 0);
        calg->wk_v3 = ev->drop_p;
        calg_SetFocusInterp(calg, 25.0f, 10.0f, ev->drop_t + MAIN_GetFPS() - game->rally_time);
        calg->mode++;
        // fall through
    case 1:
        calg_ExecWatchInterp(calg);
        calg_ExecFocusInterp(calg);
        if (game->rally_time == ev->drop_t + MAIN_GetFPS()) {
            calg->mode = -1;
        }
        break;
    }
    CALG_SetCamByView(calg);
}

/*
================
game_CalgReplayD3

39: flies along beside the ball, 7 m up. After the bounce the view opens
================
*/
void game_CalgReplayD3(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;
    GameEvent *ev;
    int dt;

    game = calg->ptr[0];
    ev = &game->rply_event[game->rply_event_idx];
    plyr = &game->plyr[ev->plyr_no];
    dt = MAIN_GetFPS();
    switch (calg->mode) {
    case 0:
        CAM_SetNearClip(calg->cam, 0.1f);
        game_CalgSetRndSgn(calg);
        calg_SetFocusInterp(calg, 35.0f, 35.0f, ev->drop_t - game->rally_time);
        calg->mode++;
        // fall through
    case 1:
        SET_VECTOR(&v, sinf(DEG2RAD(45.0f)) * 5.0f * calg->wk[4], 0.0f, cosf(DEG2RAD(45.0f)) * 5.0f);
        RwV3dAdd(&calg->watch.p, &game->ball.p, &v);
        calg->watch.t = game->ball.p;
        calg->watch.p.y = 7.0f;
        calg->watch.t.y = 0.0f;
        calg_ExecFocusInterp(calg);
        if (game->rally_time == ev->drop_t) {
            calg_SetFocusInterp(calg, 35.0f, 50.0f, MAIN_GetFPS());

            calg->mode++;
        }
        break;
    case 2:
        calg_ExecFocusInterp(calg);
        if (game->rally_time == ev->drop_t + dt) {
            calg->mode = -1;
        }
        break;
    }
    CALG_SetCamByView(calg);
}

/*
================
game_CalgReplayD4

40: a tilted picture of the ball, from in front of the player
================
*/
void game_CalgReplayD4(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;    // unused
    GameEvent *ev;

    game = calg->ptr[0];
    ev = &game->rply_event[game->rply_event_idx];
    plyr = &game->plyr[ev->plyr_no];
    switch (calg->mode) {
    case 0:
        CAM_SetNearClip(calg->cam, 1.0f);
        CAM_SetFarClip(calg->cam, 80.0f);
        SET_VECTOR(&calg->watch.yd, sinf(DEG2RAD(-15.0f)) * HAND_SIGN(plyr), cosf(DEG2RAD(-15.0f)), 0.0f);
        calg_SetWatchInterpTime(calg, 0.0f, 0.0f);
        game_CalgSetRndSgn(calg);
        calg_SetPlyrOfstPos(plyr, &calg->wk_v0, sinf(DEG2RAD(45.0f)) * 10.0f, 2.0f,
                cosf(DEG2RAD(45.0f)) * -10.0f, calg->wk[4]);
        calg->wk_v1 = calg->wk_v0;
        calg_SetFocusInterp(calg, 35.0f, 20.0f, ev->hit_t - game->rally_time);
        calg->mode++;
        // fall through
    case 1:
        calg_ExecWatchInterp(calg);

        calg->watch.t = game->ball.p;
        calg->watch.t.y = 0.8f;
        calg_ExecFocusInterp(calg);
        if (game->rally_time == ev->hit_t) {
            calg_SetFocusInterp(calg, 20.0f, 35.0f, MAIN_GetFPS());
        } else if (game->rally_time == ev->drop_t + MAIN_GetFPS()) {
            calg->mode = -1;
        }
        break;
    }
    CALG_SetCamByView(calg);
}

/*
================
game_CalgReplayD5

41: comes down in front of the player, looking between player and ball, and stays there after the hit
================
*/
void game_CalgReplayD5(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;
    MagVec v2;
    GameEvent *ev;
    int dt;

    game = calg->ptr[0];
    ev = &game->rply_event[game->rply_event_idx];
    plyr = &game->plyr[ev->plyr_no];
    switch (calg->mode) {
    case 0:
        dt = ev->hit_t - game->rally_time;
        calg_SetFocusInterp(calg, 45.0f, 35.0f, dt);
        game_CalgSetRndSgn(calg);
        calg_SetWatchInterpTime(calg, dt, 0.0f);
        Magvec_Blend(&calg->wk_v2, &plyr->p, &game->ball.p, 0.5f);
        calg->wk_v2.y = 1.0f;
        v = game->rply_anm[plyr->no][game->rply_anm_cur + dt].p;
        v2 = game->rply_ball[game->rply_anm_cur + dt].p;
        Magvec_Blend(&calg->wk_v3, &v, &v2, 0.5f);
        calg->wk_v3.y = 1.0f;
        calg_SetPlyrOfstPos(plyr, &calg->wk_v0, sinf(DEG2RAD(45.0f)) * 6.0f, 8.0f,
                cosf(DEG2RAD(45.0f)) * -6.0f, calg->wk[4]);
        SET_VECTOR(&calg->wk_v1, v.x, 1.0f, calg->wk_v0.z);
        calg->mode++;
        // fall through
    case 1:
        calg_ExecWatchInterp(calg);
        calg_ExecFocusInterp(calg);
        if (game->rally_time == ev->hit_t) {
            dt = ev->drop_t + MAIN_GetFPS() - game->rally_time;
            calg_SetWatchInterpTime(calg, dt, 0.0f);
            calg_SetFocusInterp(calg, 35.0f, 35.0f, dt);
            calg->wk_v0 = calg->wk_v1 = calg->watch.p;
            calg->wk_v2 = calg->watch.t;
            calg->wk_v3 = game->rply_ball[game->rply_anm_cur + dt].p;
            calg->wk_v3.y = 1.0f;
            calg->mode++;
        }
        break;
    case 2:
        calg_ExecWatchInterp(calg);
        calg_ExecFocusInterp(calg);
        if (game->rally_time == ev->drop_t + MAIN_GetFPS()) {
            calg->mode = -1;
        }
        break;
    }
    CALG_SetCamByView(calg);
}

/*
================
game_CalgReplayB3

42: the opponent, from beyond the bounce
================
*/
void game_CalgReplayB3(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;
    GameEvent *ev;
    int dt;

    game = calg->ptr[0];
    ev = &game->rply_event[game->rply_event_idx];
    plyr = &game->plyr[ev->plyr_no];
    switch (calg->mode) {
    case 0:
        dt = ev->drop_t + MAIN_GetFPS() - game->rally_time;
        calg_SetFocusInterp(calg, 20.0f, 10.0f, dt);
        calg_SetWatchInterpTime(calg, dt, 0.0f);
        RwV3dSub(&v, &ev->drop_p, &plyr->opp_plyr->p);
        Magvec_ResizeVector(&v, &v, 8.0f);
        RwV3dAdd(&v, &v, &ev->drop_p);
        v.y = 1.0f;
        calg->wk_v0 = calg->wk_v1 = v;
        v = plyr->opp_plyr->p;
        v.y = 0.0f;
        calg->wk_v2 = v;
        v = game->rply_anm[plyr->opp_plyr->no][game->rply_anm_cur + dt].p;
        v.y = 0.0f;
        calg->wk_v3 = v;
        calg->mode++;
        // fall through
    case 1:
        calg_ExecWatchInterp(calg);
        calg->watch.t.y = 0.5f;
        if (game->rally_time == ev->drop_t + MAIN_GetFPS()) {
            calg->mode = -1;
        }
        break;
    }
    CALG_SetCamByView(calg);
}

/*
================
game_CalgReplayB4

43: a tilted picture of the ball, over the opponent's shoulder
================
*/
void game_CalgReplayB4(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;
    GameEvent *ev;

    game = calg->ptr[0];
    ev = &game->rply_event[game->rply_event_idx];
    plyr = &game->plyr[ev->plyr_no];
    switch (calg->mode) {
    case 0:
        game_CalgSetRndSgn(calg);
        SET_VECTOR(&calg->watch.yd, sinf(DEG2RAD(-15.0f)) * HAND_SIGN(plyr), cosf(DEG2RAD(-15.0f)), 0.0f);
        calg_SetFocusInterp(calg, 35.0f, 15.0f, ev->drop_t - game->rally_time);
        calg->mode++;
        // fall through
    case 1:
        calg_ExecFocusInterp(calg);
        v = calg_OfstV(plyr->opp_plyr, 2.5f, 170.0f, 1.3f, calg->wk[4]);
        RwV3dAdd(&calg->watch.p, &v, &plyr->opp_plyr->p);
        calg->watch.t = game->ball.p;
        if (game->rally_time == ev->drop_t) {
            calg_SetFocusInterp(calg, 15.0f, 35.0f, MAIN_GetFPS());
        } else if (game->rally_time == ev->drop_t + MAIN_GetFPS()) {
            calg->mode = -1;
        }
        break;
    }
    CALG_SetCamByView(calg);
}

/*
================
game_CalgReplayA5

44: the player from the side to which the ball will go, rising. After the hit the camera flies with the ball
================
*/
void game_CalgReplayA5(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;
    GameEvent *ev;
    int dt;

    game = calg->ptr[0];
    ev = &game->rply_event[game->rply_event_idx];
    plyr = &game->plyr[ev->plyr_no];
    switch (calg->mode) {
    case 0:
        dt = ev->hit_t - game->rally_time;
        calg_SetFocusInterp(calg, 40.0f, 40.0f, dt);
        calg_SetWatchInterpTime(calg, dt, 0.0f);
        game_CalgSetRndSgn(calg);

        RwV3dSub(&calg->wk_v4, &ev->drop_p, &ev->hit_p);
        Magvec_ResizeVector(&calg->wk_v4, &calg->wk_v4, 5.0f);

        calg->wk_v2 = plyr->p;
        calg->wk_v3 = game->rply_anm[plyr->no][game->rply_anm_cur + dt].p;
        calg->wk_v2.y = calg->wk_v3.y = 1.0f;
        SET_VECTOR(&calg->wk_v0, 0.0f, 0.9f, 0.0f);
        SET_VECTOR(&calg->wk_v1, 0.0f, 3.0f, 0.0f);
        calg->wk_v1.y = 4.0f;
        calg->mode++;
        // fall through
    case 1:
        calg_ExecWatchInterp(calg);
        RwV3dAdd(&v, &plyr->p, &calg->wk_v4);
        calg->watch.p.x = v.x;
        calg->watch.p.z = v.z;
        dt = MAIN_GetFPS() / 2;
        if (game->rally_time == ev->hit_t) {
            RwV3dSub(&calg->wk_v4, &calg->watch.p, &game->ball.p);
            RwV3dSub(&calg->wk_v5, &calg->watch.t, &game->ball.p);
            calg->mode++;
        }
        break;
    case 2:
        RwV3dAdd(&calg->watch.p, &calg->wk_v4, &game->ball.p);
        RwV3dAdd(&calg->watch.t, &calg->wk_v5, &game->ball.p);
        dt = MAIN_GetFPS() / 2;
        if (game->rally_time == ev->hit_t + dt) {
            calg->mode = -1;
        }
        break;
    }
    CALG_SetCamByView(calg);
}

/*
================
game_CalgReplayB5

45, not used and empty
================
*/
void game_CalgReplayB5(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;    // unused
    GameEvent *ev;

    game = calg->ptr[0];
    ev = &game->rply_event[game->rply_event_idx];
    plyr = &game->plyr[ev->plyr_no];
    switch (calg->mode) {
    case 0:
        ;    // until 2001 a print of the camera's name
    }
    CALG_SetCamByView(calg);
}

/*
================
game_CalgReplayD7

46: from low behind the player: looks between player and ball, then at the bounce
================
*/
void game_CalgReplayD7(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;
    MagVec v2;
    GameEvent *ev;
    int dt;

    game = calg->ptr[0];
    ev = &game->rply_event[game->rply_event_idx];
    plyr = &game->plyr[ev->plyr_no];
    switch (calg->mode) {
    case 0:
        dt = ev->hit_t - game->rally_time;
        calg_SetFocusInterp(calg, 25.0f, 25.0f, dt);
        game_CalgSetRndSgn(calg);
        calg_SetWatchInterpTime(calg, dt, 0.0f);

        v = plyr->p;
        v.y = plyr->save.height * 1.3f / 1.85f;
        Magvec_Blend(&calg->wk_v2, &v, &game->ball.p, 0.5f);
        v = game->rply_anm[plyr->no][game->rply_anm_cur + dt].p;
        v.y = plyr->save.height * 1.3f / 1.85f;
        v2 = game->rply_ball[game->rply_anm_cur + dt].p;
        Magvec_Blend(&calg->wk_v3, &v, &v2, 0.5f);
        calg->mode++;
        // fall through
    case 1:
        calg_ExecWatchInterp(calg);
        calg_ExecFocusInterp(calg);
        calg_SetPlyrOfstPos(plyr, &calg->watch.p, sinf(DEG2RAD(0.0f)) * 4.0f, 0.8f,
                cosf(DEG2RAD(0.0f)) * 4.0f, calg->wk[4]);
        if (game->rally_time == ev->hit_t) {
            dt = ev->drop_t - game->rally_time;
            calg_SetFocusInterp(calg, 25.0f, 10.0f, dt);
            calg_SetWatchInterpTime(calg, dt, 0.0f);
            calg->wk_v2 = calg->watch.t;
            calg->wk_v3 = ev->drop_p;
        } else if (game->rally_time == ev->drop_t) {
            dt = MAIN_GetFPS();
            calg_SetWatchInterpTime(calg, dt, 0.0f);
            calg->wk_v2 = calg->wk_v3 = calg->watch.t;
        } else if (game->rally_time == ev->drop_t + MAIN_GetFPS()) {
            calg->mode = -1;
        }
        break;
    }
    CALG_SetCamByView(calg);
}

/*
================
game_CalgReplayD6

47: the player over the opponent's shoulder, then the bounce
================
*/
void game_CalgReplayD6(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;
    MagVec v2;
    GameEvent *ev;
    int dt;

    game = calg->ptr[0];
    ev = &game->rply_event[game->rply_event_idx];
    plyr = &game->plyr[ev->plyr_no];
    switch (calg->mode) {
    case 0:
        CAM_SetNearClip(calg->cam, 1.0f);
        CAM_SetFarClip(calg->cam, 80.0f);
        dt = ev->hit_t - game->rally_time;
        calg_SetFocusInterp(calg, 35.0f, 10.0f, dt);
        game_CalgSetRndSgn(calg);
        calg_SetWatchInterpTime(calg, dt, 0.0f);

        v = plyr->p;
        v.y = plyr->save.height * 1.3f / 1.85f;
        Magvec_Blend(&calg->wk_v2, &v, &game->ball.p, 0.5f);
        v = game->rply_anm[plyr->no][game->rply_anm_cur + dt].p;
        v.y = plyr->save.height * 1.3f / 1.85f;
        v2 = game->rply_ball[game->rply_anm_cur + dt].p;
        Magvec_Blend(&calg->wk_v3, &v, &v2, 0.5f);
        calg->mode++;
        // fall through
    case 1:
    case 2:
        calg_ExecWatchInterp(calg);
        calg_ExecFocusInterp(calg);
        RwV3dSub(&v, &plyr->opp_plyr->p, &plyr->p);
        Magvec_ResizeVector(&v, &v, 1.5f);
        Magvec_RotateY(&v, &v, calg->wk[4] * 10.0f);
        RwV3dAdd(&calg->watch.p, &v, &plyr->opp_plyr->p);
        calg->watch.p.y = 2.0f;
        if (game->rally_time == ev->hit_t) {
            dt = ev->drop_t - game->rally_time;
            calg_SetWatchInterpTime(calg, dt - 1, 0.0f);
            calg->wk_v0 = calg->wk_v1 = calg->watch.p;
            calg->wk_v2 = calg->watch.t;
            calg->wk_v3 = ev->drop_p;
            calg->mode++;
        } else if (game->rally_time == ev->drop_t) {
            dt = MAIN_GetFPS();
            calg_SetFocusInterp(calg, 10.0f, 35.0f, dt);
            calg->mode++;
        }
        break;
    case 3:
        calg_ExecFocusInterp(calg);
        if (game->rally_time == ev->drop_t + MAIN_GetFPS()) {
            calg->mode = -1;
        }
        break;
    }
    CALG_SetCamByView(calg);
}

/*
================
game_CalgReplayB6

48: the ball, from behind the opponent as seen from the bounce
================
*/
void game_CalgReplayB6(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;
    GameEvent *ev;
    int dt;

    game = calg->ptr[0];
    ev = &game->rply_event[game->rply_event_idx];
    plyr = &game->plyr[ev->plyr_no];
    switch (calg->mode) {
    case 0:
        dt = ev->drop_t - game->rally_time;
        calg_SetFocusInterp(calg, 15.0f, 15.0f, dt);
        calg->mode++;
        // fall through
    case 1:
        calg_ExecFocusInterp(calg);
        RwV3dSub(&v, &plyr->opp_plyr->p, &ev->drop_p);
        Magvec_ResizeVector(&v, &v, 5.0f);
        RwV3dAdd(&v, &v, &plyr->opp_plyr->p);
        v.y = 1.0f;
        calg->watch.p = v;
        calg->watch.t = game->ball.p;
        if (game->rally_time == ev->drop_t) {
            dt = ev->drop_t + MAIN_GetFPS() - game->rally_time;
            calg_SetFocusInterp(calg, 15.0f, 30.0f, dt);
            calg->mode++;
        }
        break;
    case 2:
        calg_ExecFocusInterp(calg);

        if (game->rally_time == ev->drop_t + MAIN_GetFPS()) {
            calg->mode = -1;
        }
        break;
    }
    CALG_SetCamByView(calg);
}

/*
================
game_CalgReplayB7

49, not used and empty
================
*/
void game_CalgReplayB7(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;    // unused
    GameEvent *ev;

    game = calg->ptr[0];
    ev = &game->rply_event[game->rply_event_idx];
    plyr = &game->plyr[ev->plyr_no];
    switch (calg->mode) {
    case 0:
        ;    // until 2001 a print of the camera's name
    }
    CALG_SetCamByView(calg);
}

/*
================
game_CalgReplayB8

50: the ball from above; after the bounce the opponent
================
*/
void game_CalgReplayB8(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;
    GameEvent *ev;
    int dt;

    game = calg->ptr[0];
    ev = &game->rply_event[game->rply_event_idx];
    plyr = &game->plyr[ev->plyr_no];
    dt = MAIN_GetFPS();
    switch (calg->mode) {
    case 0:
        calg_SetFocusInterp(calg, 40.0f, 40.0f, 1);
        calg->mode++;
        // fall through
    case 1:
    case 2:
        calg_ExecFocusInterp(calg);
        if (calg->mode == 1) {
            Magvec_Blend(&calg->watch.t, &game->ball.p, &plyr->opp_plyr->p, 1.0f);
        } else if (calg->mode == 2) {
            calg_ExecWatchInterp(calg);
        }
        v = calg->watch.t;
        v.z += -2.0f * END_SIGN(plyr);
        v.y = 13.0f;
        calg->watch.p = v;
        if (game->rally_time == ev->drop_t) {
            calg->wk_v0 = calg->wk_v1 = calg->watch.p;
            calg->wk_v2 = calg->watch.t;
            calg->wk_v3 = game->rply_anm[plyr->opp_plyr->no][game->rply_anm_cur + dt].p;
            calg->wk_v3.y = plyr->opp_plyr->save.height * 1.3f / 1.85f;
            calg_SetWatchInterpTime(calg, dt, 0.0f);
            calg_SetFocusInterp(calg, 40.0f, 15.0f, dt);
            calg->mode++;
        } else if (game->rally_time == ev->drop_t + dt) {
            calg->mode = -1;
        }
        break;
    }
    CALG_SetCamByView(calg);
}

/*
================
game_CalgReplayA8

51: the ball, from 10 m in front of the player, on the line on which it comes. After the hit the view opens
================
*/
void game_CalgReplayA8(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;
    MagVec v2;    // unused
    MagVec v3;    // unused
    GameEvent *ev;
    int dt;

    game = calg->ptr[0];
    ev = &game->rply_event[game->rply_event_idx];
    plyr = &game->plyr[ev->plyr_no];
    dt = MAIN_GetFPS() / 2;
    switch (calg->mode) {
    case 0:
        calg_SetFocusInterp(calg, 20.0f, 20.0f, 1);

        RwV3dSub(&v, &game->ball.p, &plyr->p);
        Magvec_ResizeVector(&v, &v, 10.0f);
        RwV3dAdd(&calg->watch.p, &v, &plyr->p);
        calg->mode++;
        // fall through
    case 1:
        calg->watch.t = game->ball.p;
        calg_ExecFocusInterp(calg);
        if (game->rally_time == ev->hit_t) {
            calg_SetFocusInterp(calg, 20.0f, 40.0f, dt);
        } else if (game->rally_time == ev->hit_t + dt) {
            calg->mode = -1;
        }
    }
    CALG_SetCamByView(calg);
}

/*
================
game_CalgReplayA7

52: turns around the player, from the side to behind, 3 m above the chest. After the hit it looks between ball and player
================
*/
void game_CalgReplayA7(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;
    MagVec v2;
    GameEvent *ev;
    int dt;
    float f;

    game = calg->ptr[0];
    ev = &game->rply_event[game->rply_event_idx];
    plyr = &game->plyr[ev->plyr_no];
    dt = MAIN_GetFPS() / 2;
    switch (calg->mode) {
    case 0:
        game_CalgSetRndSgn(calg);
        calg_SetFocusInterp(calg, 35.0f, 20.0f, ev->hit_t - game->rally_time);
        calg->wk[3] = 0.0f;
        calg->ptr[1] = (void *) (ev->hit_t - game->rally_time - 1);
        calg->mode++;
        // fall through
    case 1:
    case 2:
        if (calg->mode == 1) {
            v = plyr->p;
            v.y = plyr->save.height * 1.3f / 1.85f;
            calg->watch.t = v;
        } else {
            calg_ExecWatchInterp(calg);
        }
        f = 135.0f / (int) calg->ptr[1];
        calg->wk[3] = MIN(135.0f, calg->wk[3] + f);
        // the v of these three lines is not used, and in mode 2 it was never set
        RwV3dSub(&v, &v, &calg->watch.t);
        Magvec_RotateY(&v, &v, calg->wk[3] * calg->wk[4]);
        RwV3dAdd(&v, &v, &calg->watch.t);
        v2 = calg_OfstV(plyr, 5.0f, calg->wk[3] + 90.0f, plyr->save.height * 1.3f / 1.85f + 3.0f, calg->wk[4]);
        RwV3dAdd(&calg->watch.p, &v2, &plyr->p);
        calg_ExecFocusInterp(calg);
        if (game->rally_time == ev->hit_t) {
            calg_SetWatchInterpTime(calg, dt, 0.0f);
            calg->wk_v2 = calg->watch.t;
            v = game->rply_ball[game->rply_anm_cur + dt].p;
            v2 = game->rply_anm[plyr->no][game->rply_anm_cur + dt].p;
            v2.y = plyr->save.height * 1.3f / 1.85f;
            Magvec_Blend(&calg->wk_v3, &v, &v2, 0.5f);
            calg->mode++;
        } else if (game->rally_time == ev->hit_t + dt) {
            calg->mode = -1;
        }
        break;
    }
    CALG_SetCamByView(calg);
}

/*
================
game_CalgReplayA6

53: the player from the front, near. After the hit it looks at the ball
================
*/
void game_CalgReplayA6(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;
    GameEvent *ev;
    int dt;

    game = calg->ptr[0];
    ev = &game->rply_event[game->rply_event_idx];
    plyr = &game->plyr[ev->plyr_no];
    dt = MAIN_GetFPS() / 2;
    switch (calg->mode) {
    case 0:
        game_CalgSetRndSgn(calg);
        calg_SetFocusInterp(calg, 15.0f, 40.0f, ev->hit_t - game->rally_time);
        calg->mode++;
        // fall through
    case 1:
        SET_VECTOR(&v, 0.0f, 0.65f, -1.0f);
        RwV3dAdd(&calg->watch.t, &v, &plyr->p);
        v = calg_OfstV(plyr, 5.0f, 45.0f, 0.0f, calg->wk[4]);
        RwV3dAdd(&v, &v, &calg->watch.t);
        v.y = 2.5f;
        calg->watch.p = v;
        calg_ExecFocusInterp(calg);
        if (game->rally_time == ev->hit_t) {
            calg_SetWatchInterpTime(calg, dt, 0.0f);
            v = game->rply_ball[game->rply_anm_cur + dt].p;
            calg->wk_v0 = calg->wk_v1 = calg->watch.p;
            calg->wk_v1.y = v.y;
            calg->wk_v2 = calg->watch.t;
            calg->wk_v3 = v;
            calg->mode++;
        }
        break;
    case 2:
        calg_ExecWatchInterp(calg);
        if (game->rally_time == ev->hit_t + dt) {
            calg->mode = -1;
        }
        break;
    }
    CALG_SetCamByView(calg);
}

/*
================
game_CalgReplayD1

54, not used and empty
================
*/
void game_CalgReplayD1(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;    // unused
    GameEvent *ev;

    game = calg->ptr[0];
    ev = &game->rply_event[game->rply_event_idx];
    plyr = &game->plyr[ev->plyr_no];
    switch (calg->mode) {
    case 0:
        ;    // until 2001 a print of the camera's name
    }
    CALG_SetCamByView(calg);
}

/*
================
game_CalgReplayE1

55: the ball, from 10 m in front of the player and 4 m up
================
*/
void game_CalgReplayE1(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;
    MagVec v2;
    MagVec v3;    // unused
    GameEvent *ev;
    GameEvent *nxt_ev;
    int end_t;

    game = calg->ptr[0];
    ev = &game->rply_event[game->rply_event_idx];
    nxt_ev = ev + 1;
    plyr = &game->plyr[ev->plyr_no];
    end_t = nxt_ev->hit_t - MAIN_GetFPS();

    switch (calg->mode) {
    case 0:
        calg_SetFocusInterp(calg, 35.0f, 35.0f, 1);

        v = game->rply_ball[game->rply_anm_cur + end_t - game->rally_time].p;
        v2 = game->rply_anm[plyr->no][game->rply_anm_cur + nxt_ev->hit_t - game->rally_time].p;
        v2.y = plyr->save.height * 1.3f / 1.85f;
        RwV3dSub(&v, &v, &v2);
        Magvec_ResizeVector(&v, &v, 10.0f);
        RwV3dAdd(&calg->watch.p, &v, &v2);
        calg->mode++;
        // fall through
    case 1:
        calg->watch.t = game->ball.p;
        calg->watch.p.y = 4.0f;
        calg_ExecFocusInterp(calg);
        if (game->rally_time == end_t) {
            calg->mode = -1;
        }
    }
    CALG_SetCamByView(calg);
}

/*
================
game_CalgReplayE2

56: from behind the player who will hit next, coming down. Looks at the one who has just hit first
================
*/
void game_CalgReplayE2(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    PLYR *opp_plyr;
    GameEvent *ev;
    GameEvent *nxt_ev;
    MagVec v;
    int dt;

    game = calg->ptr[0];
    ev = &game->rply_event[game->rply_event_idx];
    nxt_ev = ev + 1;
    plyr = &game->plyr[ev->plyr_no];
    opp_plyr = &game->plyr[nxt_ev->plyr_no];
    dt = MAIN_GetFPS() * 2;
    switch (calg->mode) {
    case 0:
        calg_SetFocusInterp(calg, 10.0f, 25.0f, dt);
        calg_SetWatchInterpTime(calg, dt, 0.0f);
        calg->wk_v2 = plyr->p;
        calg->wk_v2.y = plyr->save.height * 1.3f / 1.85f;
        // BUG: this goes back in time: the other cameras add hit_t - rally_time to get to the hit
        v = game->rply_anm[opp_plyr->no][game->rply_anm_cur + game->rally_time - ev->hit_t].p;
        Magvec_Blend(&v, &v, &ev->hit_p, 0.5f);
        v.y = opp_plyr->save.height * 1.3f / 1.85f;
        calg->wk_v3 = v;
        SET_VECTOR(&calg->wk_v0, 0.0f, 4.0f, 0.0f);
        SET_VECTOR(&calg->wk_v1, 0.0f, 0.8f, 0.0f);
        calg->mode++;
        // fall through
    case 1:
        calg_ExecFocusInterp(calg);
        calg_ExecWatchInterp(calg);
        v = opp_plyr->p;
        v.z += 4.0f * END_SIGN(opp_plyr);
        calg->watch.p.x = v.x;
        calg->watch.p.z = v.z;
        if (game->rally_time == nxt_ev->hit_t - MAIN_GetFPS()) {
            calg->mode = -1;
        }
    }
    CALG_SetCamByView(calg);
}

/*
================
game_CalgReplayE3

57: turns around the player, from the front, by 225 degrees
================
*/
void game_CalgReplayE3(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    PLYR *opp_plyr;
    GameEvent *ev;
    GameEvent *nxt_ev;
    MagVec v;
    int dt;
    float f;

    game = calg->ptr[0];
    ev = &game->rply_event[game->rply_event_idx];
    nxt_ev = ev + 1;
    plyr = &game->plyr[ev->plyr_no];
    opp_plyr = &game->plyr[nxt_ev->plyr_no];
    dt = nxt_ev->hit_t - MAIN_GetFPS() - game->rally_time;
    switch (calg->mode) {
    case 0:
        game_CalgSetRndSgn(calg);
        calg_SetFocusInterp(calg, 15.0f, 30.0f, dt);
        calg_SetWatchInterpTime(calg, dt, 0.0f);
        v = plyr->p;
        v.y = plyr->save.height * 1.3f / 1.85f;
        calg->wk_v2 = v;

        v = game->rply_anm[plyr->no][game->rply_anm_cur + dt].p;
        v.y = plyr->save.height * 1.3f / 1.85f;
        calg->wk_v3 = v;

        calg->wk[3] = 0.0f;
        calg->ptr[1] = (void *) (nxt_ev->hit_t - MAIN_GetFPS() - game->rally_time - 1);
        calg->mode++;
        // fall through
    case 1:
        calg_ExecFocusInterp(calg);
        calg_ExecWatchInterp(calg);
        v = plyr->p;
        v.z += -8.0f * END_SIGN(plyr);
        v.y = 2.5f;
        RwV3dSub(&v, &v, &calg->watch.t);
        Magvec_RotateY(&v, &v, calg->wk[3] * calg->wk[4]);
        RwV3dAdd(&v, &v, &calg->watch.t);
        f = 225.0f / (int) calg->ptr[1];
        calg->wk[3] = MIN(225.0f, calg->wk[3] + f);
        calg->watch.p = v;
        if (game->rally_time == nxt_ev->hit_t - MAIN_GetFPS()) {
            calg->mode = -1;
        }
    }
    CALG_SetCamByView(calg);
}

/*
================
game_CalgReplayE4

58: this and the following eight are not used and leave the camera where it is
================
*/
void game_CalgReplayE4(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    PLYR *opp_plyr;    // unused
    GameEvent *ev;
    GameEvent *nxt_ev;    // unused
    MagVec v;    // unused

    game = calg->ptr[0];
    ev = &game->rply_event[game->rply_event_idx];
    plyr = &game->plyr[ev->plyr_no];
    switch (calg->mode) {
    case 0:
        calg->mode++;
    }
    CALG_SetCamByView(calg);
}

/*
================
game_CalgReplayE5
================
*/
void game_CalgReplayE5(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    PLYR *opp_plyr;    // unused
    GameEvent *ev;
    GameEvent *nxt_ev;    // unused
    MagVec v;    // unused

    game = calg->ptr[0];
    ev = &game->rply_event[game->rply_event_idx];
    plyr = &game->plyr[ev->plyr_no];
    switch (calg->mode) {
    case 0:
        calg->mode++;
    }
    CALG_SetCamByView(calg);
}

/*
================
game_CalgReplayE6
================
*/
void game_CalgReplayE6(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    PLYR *opp_plyr;    // unused
    GameEvent *ev;
    GameEvent *nxt_ev;    // unused
    MagVec v;    // unused

    game = calg->ptr[0];
    ev = &game->rply_event[game->rply_event_idx];
    plyr = &game->plyr[ev->plyr_no];
    switch (calg->mode) {
    case 0:
        calg->mode++;
    }
    CALG_SetCamByView(calg);
}

/*
================
game_CalgReplayE7
================
*/
void game_CalgReplayE7(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    PLYR *opp_plyr;    // unused
    GameEvent *ev;
    GameEvent *nxt_ev;    // unused
    MagVec v;    // unused

    game = calg->ptr[0];
    ev = &game->rply_event[game->rply_event_idx];
    plyr = &game->plyr[ev->plyr_no];
    switch (calg->mode) {
    case 0:
        calg->mode++;
    }
    CALG_SetCamByView(calg);
}

/*
================
game_CalgReplayE8
================
*/
void game_CalgReplayE8(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    PLYR *opp_plyr;    // unused
    GameEvent *ev;
    GameEvent *nxt_ev;    // unused
    MagVec v;    // unused

    game = calg->ptr[0];
    ev = &game->rply_event[game->rply_event_idx];
    plyr = &game->plyr[ev->plyr_no];
    switch (calg->mode) {
    case 0:
        calg->mode++;
    }
    CALG_SetCamByView(calg);
}

/*
================
game_CalgReplayE9
================
*/
void game_CalgReplayE9(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    PLYR *opp_plyr;    // unused
    GameEvent *ev;
    GameEvent *nxt_ev;    // unused
    MagVec v;    // unused

    game = calg->ptr[0];
    ev = &game->rply_event[game->rply_event_idx];
    plyr = &game->plyr[ev->plyr_no];
    switch (calg->mode) {
    case 0:
        calg->mode++;
    }
    CALG_SetCamByView(calg);
}

/*
================
game_CalgReplayE10
================
*/
void game_CalgReplayE10(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    PLYR *opp_plyr;    // unused
    GameEvent *ev;
    GameEvent *nxt_ev;    // unused
    MagVec v;    // unused

    game = calg->ptr[0];
    ev = &game->rply_event[game->rply_event_idx];
    plyr = &game->plyr[ev->plyr_no];
    switch (calg->mode) {
    case 0:
        calg->mode++;
    }
    CALG_SetCamByView(calg);
}

/*
================
game_CalgReplayE11
================
*/
void game_CalgReplayE11(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    PLYR *opp_plyr;    // unused
    GameEvent *ev;
    GameEvent *nxt_ev;    // unused
    MagVec v;    // unused

    game = calg->ptr[0];
    ev = &game->rply_event[game->rply_event_idx];
    plyr = &game->plyr[ev->plyr_no];
    switch (calg->mode) {
    case 0:
        calg->mode++;
    }
    CALG_SetCamByView(calg);
}

/*
================
game_CalgReplayE12
================
*/
void game_CalgReplayE12(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    PLYR *opp_plyr;    // unused
    GameEvent *ev;
    GameEvent *nxt_ev;    // unused
    MagVec v;    // unused

    game = calg->ptr[0];
    ev = &game->rply_event[game->rply_event_idx];
    plyr = &game->plyr[ev->plyr_no];
    switch (calg->mode) {
    case 0:
        calg->mode++;
    }
    CALG_SetCamByView(calg);
}

/*
================
_game_CalgDemoReplay00

67: the cameras of the three recorded matches of the demo are in game_cm2.c
================
*/
void _game_CalgDemoReplay00(Calg *calg)
{
    game_CalgDemoReplay00(calg);
}

/*
================
_game_CalgDemoReplay01
================
*/
void _game_CalgDemoReplay01(Calg *calg)
{
    game_CalgDemoReplay01(calg);
}

/*
================
_game_CalgDemoReplay02
================
*/
void _game_CalgDemoReplay02(Calg *calg)
{
    game_CalgDemoReplay02(calg);
}

/*
================
game_Calg175

After a winner, or the match won: from the front, coming nearer
================
*/
void game_Calg175(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;    // unused

    game = calg->ptr[0];
    plyr = &game->plyr[game->rply_plyr_no];
    if (calg->mode == 0) {
        calg->watch.t = plyr->p;
        calg->watch.t.y = MAX(1.75f, plyr->save.height) * 1.15f - 0.8f;
        calg->watch.p = calg->watch.t;
        calg->watch.p.x += END_SIGN(plyr) * HAND_SIGN(plyr);
        calg->watch.p.z += -3.0f * END_SIGN(plyr);
        calg->mode++;
    } else if (calg->timer * 60 / 50 < 40) {
        calg->watch.p.x += END_SIGN(plyr) * HAND_SIGN(plyr) * 0.05f;
        calg->watch.p.z += 0.08f * END_SIGN(plyr);
        calg->watch.t.y += 0.015f;
        calg->watch.t.z += -0.03f * END_SIGN(plyr);
    }
    CALG_SetCamByView(calg);
}

/*
================
game_Calg176

After a winner: a tilted picture that comes down from above, from frame 10 on
================
*/
void game_Calg176(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;    // unused

    game = calg->ptr[0];
    plyr = &game->plyr[game->rply_plyr_no];
    if (calg->mode == 0) {
        SET_VECTOR(&calg->watch.yd, -0.4f, 1.0f, 0.0f);
        calg->watch.t = plyr->p;
        calg->watch.t.y = MAX(1.75f, plyr->save.height) * 1.15f - 0.5f;
        calg->watch.p = calg->watch.t;
        calg->watch.p.x += END_SIGN(plyr) * HAND_SIGN(plyr) * -1.0f;
        calg->watch.p.y += 12.0f;
        calg->watch.p.z += -2.0f * END_SIGN(plyr);
        calg->mode++;
    } else if (calg->timer * 60 / 50 < 10) {
        // nothing under this test in the release
    } else if (calg->timer * 60 / 50 < 40) {
        calg->watch.p.x += END_SIGN(plyr) * HAND_SIGN(plyr) * 0.125f;
        calg->watch.p.y += -0.42f;
        calg->watch.p.z += -0.05f * END_SIGN(plyr);
        calg->watch.t.y += -0.004f;
        calg->watch.t.z += -0.05f * END_SIGN(plyr);
    }
    CALG_SetCamByView(calg);
}

/*
================
game_Calg177

After a winner, for face 1 only: once around the player, coming down from above
================
*/
void game_Calg177(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;

    game = calg->ptr[0];
    plyr = &game->plyr[game->rply_plyr_no];
    if (calg->mode == 0) {
        calg->watch.t = plyr->p;
        calg->watch.t.y = MAX(1.75f, plyr->save.height) * 1.15f - 1.5f;
        calg->watch.p = calg->watch.t;
        calg->watch.p.y += 15.0f;
        calg->watch.p.z += -9.0f * END_SIGN(plyr);
        calg->mode++;
    } else if (calg->timer * 60 / 50 < 0) {
        // nothing under this test in the release
    } else if (calg->timer * 60 / 50 < 40) {
        calg->watch.p.y += -0.2f;
        RwV3dSub(&v, &calg->watch.p, &calg->watch.t);
        Magvec_RotateY(&v, &v, 9.0f);
        RwV3dScale(&v, &v, 0.98f);
        RwV3dAdd(&calg->watch.p, &calg->watch.t, &v);
    }
    CALG_SetCamByView(calg);
}

/*
================
game_Calg178

After a point won, or the match lost: from behind on the right, going past the player
================
*/
void game_Calg178(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;    // unused

    game = calg->ptr[0];
    plyr = &game->plyr[game->rply_plyr_no];
    if (calg->mode == 0) {
        calg->watch.t = plyr->p;
        calg->watch.t.y = MAX(1.75f, plyr->save.height) * 1.15f - 0.6f;
        calg->watch.p = calg->watch.t;
        calg->watch.p.z += 2.0f * END_SIGN(plyr);
        calg->watch.p.x += 4.0f * END_SIGN(plyr);
        calg->mode++;
    } else if (calg->timer * 60 / 50 < 30) {
        calg->watch.t.x += 0.01f * END_SIGN(plyr) * HAND_SIGN(plyr);
        calg->watch.p.z += -0.1f * END_SIGN(plyr);
    } else if (calg->timer * 60 / 50 < 45) {
        calg->watch.p.z += -0.1f * END_SIGN(plyr);
        calg->watch.t.y -= 0.01f;
        calg->watch.t.z += 0.01f * END_SIGN(plyr);
    } else if (calg->timer * 60 / 50 < 90) {
        calg->watch.p.z += -0.1f * END_SIGN(plyr);
        calg->watch.t.z += 0.01f * END_SIGN(plyr);
    }
    CALG_SetCamByView(calg);
}

/*
================
game_Calg179

After a winner, or the match won: from the front, then up to a place above the player
================
*/
void game_Calg179(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;    // unused

    game = calg->ptr[0];
    plyr = &game->plyr[game->rply_plyr_no];
    if (calg->mode == 0) {
        calg->watch.t = plyr->p;
        calg->watch.t.y = MAX(1.75f, plyr->save.height) * 1.15f - 0.8f;
        calg->watch.p = calg->watch.t;
        calg->watch.p.z += -5.0f * END_SIGN(plyr);
        calg->wk_v0 = plyr->p;
        calg->wk_v0.y = 5.0f;
        calg->wk_v0.x += 3.0f;
        calg->wk_v0.z += -2.0f * END_SIGN(plyr);
        calg->mode++;
    } else if (calg->timer * 60 / 50 < 30) {
        calg->watch.p.y += 0.01f;
        calg->watch.t.y += 0.01f;
        calg->watch.p.z += 0.05f * END_SIGN(plyr);
    } else if (calg->timer * 60 / 50 < 60) {
        RwV3dSub(&calg->wk_v1, &calg->wk_v0, &calg->watch.p);
        RwV3dScale(&calg->wk_v1, &calg->wk_v1, 0.05f);
        RwV3dAdd(&calg->watch.p, &calg->watch.p, &calg->wk_v1);
    }
    CALG_SetCamByView(calg);
}

/*
================
game_Calg180

Not used, as there is no animation m180: from the front, moving to the racket side
================
*/
void game_Calg180(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;    // unused

    game = calg->ptr[0];
    plyr = &game->plyr[game->rply_plyr_no];
    if (calg->mode == 0) {
        calg->watch.t = plyr->p;
        calg->watch.t.y = MAX(1.75f, plyr->save.height) * 1.15f - 0.8f;
        calg->watch.p = calg->watch.t;
        calg->watch.p.z += -5.0f * END_SIGN(plyr);
        calg->mode++;
    } else if (calg->timer * 60 / 50 < 120) {
        calg->watch.p.x += 0.03f * END_SIGN(plyr) * HAND_SIGN(plyr);
        calg->watch.t.y += 0.01f;
        calg->watch.t.z += -0.07f * END_SIGN(plyr);
    }
    CALG_SetCamByView(calg);
}

/*
================
game_Calg181

After a winner, or the match won: from the front on the left, nearly still
================
*/
void game_Calg181(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;    // unused

    game = calg->ptr[0];
    plyr = &game->plyr[game->rply_plyr_no];
    if (calg->mode == 0) {
        CALG_SetFocus(calg, 0.8f * 4.5f);
        CAM_SetNearClip(calg->cam, 1.0f);
        calg->watch.t = plyr->p;
        calg->watch.t.y = MAX(1.75f, plyr->save.height) * 1.15f - 0.8f;
        calg->watch.p = calg->watch.t;
        calg->watch.p.y += 0.0f;
        calg->watch.p.x += -5.0f * END_SIGN(plyr);
        calg->watch.p.z += -3.0f * END_SIGN(plyr);
        calg->mode++;
    } else if (calg->timer * 60 / 50 < 80) {
        calg->watch.p.z += 0.01f;
        calg->watch.t.y += 0.01f;
        calg->watch.t.z += -0.01f * END_SIGN(plyr);
    }
    CALG_SetCamByView(calg);
}

/*
================
game_Calg182

The match won: from far behind and high up, moving to the racket side
================
*/
void game_Calg182(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;    // unused

    game = calg->ptr[0];
    plyr = &game->plyr[game->rply_plyr_no];
    if (calg->mode == 0) {
        calg->watch.t = plyr->p;
        calg->watch.t.y = MAX(1.75f, plyr->save.height) * 1.15f - 0.8f;
        calg->watch.p = calg->watch.t;
        calg->watch.p.y = 10.0f;
        calg->watch.p.z += 20.0f * END_SIGN(plyr);
        calg->mode++;
    } else if (calg->timer * 60 / 50 < 60) {
        calg->watch.p.x += 0.15f * END_SIGN(plyr) * HAND_SIGN(plyr);
    }
    CALG_SetCamByView(calg);
}

/*
================
game_Calg183

After a point lost, or the match lost: a tilted picture that turns around the player
================
*/
void game_Calg183(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;

    game = calg->ptr[0];
    plyr = &game->plyr[game->rply_plyr_no];
    if (calg->mode == 0) {
        SET_VECTOR(&calg->watch.yd, 0.5f, 1.0f, 0.0f);
        calg->watch.t = plyr->p;
        calg->watch.t.y = MAX(1.75f, plyr->save.height) * 1.15f - 0.8f;
        calg->watch.p = calg->watch.t;
        calg->watch.p.x += -6.0f * END_SIGN(plyr);
        calg->watch.p.y += 3.0f;
        calg->watch.p.z += 2.0f * END_SIGN(plyr);
        calg->mode++;
    } else if (calg->timer * 60 / 50 < 90) {
        calg->watch.p.y += -0.01f;
        RwV3dSub(&v, &calg->watch.p, &calg->watch.t);
        Magvec_RotateY(&v, &v, -2.0f / 3.0f);
        RwV3dScale(&v, &v, 1.001f);
        RwV3dAdd(&calg->watch.p, &calg->watch.t, &v);
    }
    CALG_SetCamByView(calg);
}

/*
================
game_Calg184

After a point lost, or the match lost: from behind, rising while the view opens
================
*/
void game_Calg184(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;    // unused

    game = calg->ptr[0];
    plyr = &game->plyr[game->rply_plyr_no];
    if (calg->mode == 0) {
        calg->watch.t = plyr->p;
        calg->watch.t.y = MAX(1.75f, plyr->save.height) * 1.15f - 0.8f;
        calg->watch.p = calg->watch.t;
        calg->watch.p.y -= 0.5f;
        calg->watch.p.z += 5.5f * END_SIGN(plyr);
        calg->wk[0] = 1.0f;
        calg->mode++;
    } else if (calg->timer * 60 / 50 < 40) {
        calg->watch.p.y += 0.1f;
        calg->wk[0] -= 0.01f;

        calg->watch.p.z += 0.1f * END_SIGN(plyr);
        CALG_SetFocus(calg, calg->wk[0] * 4.5f);
    }
    CALG_SetCamByView(calg);
}

/*
================
game_Calg185

After a point lost, or the match lost: from the front, near the ground, coming nearer
================
*/
void game_Calg185(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;    // unused

    game = calg->ptr[0];
    plyr = &game->plyr[game->rply_plyr_no];
    if (calg->mode == 0) {
        calg->watch.t = plyr->p;
        calg->watch.t.y = MAX(1.75f, plyr->save.height) * 1.15f - 0.45f;
        calg->watch.p = calg->watch.t;
        calg->watch.p.x += -1.0f * END_SIGN(plyr);
        calg->watch.p.y = 0.5f;
        calg->watch.p.z += -6.0f * END_SIGN(plyr);
        calg->mode++;
    } else if (calg->timer * 60 / 50 < 70) {
        calg->watch.p.z += 0.05f * END_SIGN(plyr);
    }
    CALG_SetCamByView(calg);
}

/*
================
game_Calg186

After a winner: from behind. From frame 48 on it looks up, to the racket side
================
*/
void game_Calg186(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;    // unused

    game = calg->ptr[0];
    plyr = &game->plyr[game->rply_plyr_no];
    if (calg->mode == 0) {
        calg->watch.t = plyr->p;
        calg->watch.t.y = MAX(1.75f, plyr->save.height) * 1.15f - 0.8f;
        calg->watch.p = calg->watch.t;
        calg->watch.p.x += END_SIGN(plyr) * HAND_SIGN(plyr) * -1.5f;
        calg->watch.p.y = 1.0f;
        calg->watch.p.z += 5.0f * END_SIGN(plyr);
        calg->mode++;
    } else if (calg->timer * 60 / 50 < 48) {
        calg->watch.p.z += 0.01f * END_SIGN(plyr);
        calg->wk[0] = 0.03f;
    } else {
        calg->watch.t.x += END_SIGN(plyr) * HAND_SIGN(plyr) * calg->wk[0];
        calg->watch.t.y += calg->wk[0] * 0.8f;
        calg->wk[0] *= 0.95f;
    }
    CALG_SetCamByView(calg);
}

/*
================
game_Calg187

After an error of the player's own: turns around the player, and nods at frames 31, 45 and 56
================
*/
void game_Calg187(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;

    game = calg->ptr[0];
    plyr = &game->plyr[game->rply_plyr_no];
    if (calg->mode == 0) {
        calg->watch.t = plyr->p;
        calg->watch.t.y = MAX(1.75f, plyr->save.height) * 1.15f - 0.35f;
        calg->watch.t.z += -0.5f * END_SIGN(plyr);
        calg->watch.p = calg->watch.t;
        calg->watch.p.x += END_SIGN(plyr) * HAND_SIGN(plyr) * -3.0f;
        calg->watch.p.y = 1.0f;
        calg->watch.p.z += -1.5f * END_SIGN(plyr);
        calg->wk[0] = 0.0f;
        calg->wk[1] = -0.04f;
        calg->mode++;
    } else if (calg->timer * 60 / 50 < 80) {
        if (calg->timer * 60 / 50 == 31 || calg->timer * 60 / 50 == 45 || calg->timer * 60 / 50 == 56) {
            calg->wk[0] = calg->wk[1];
            calg->wk[1] *= 0.9f;
        }
        calg->watch.t.y += calg->wk[0];
        calg->wk[0] *= 0.7f;
        if (calg->timer * 60 / 50 >= 30 && calg->timer * 60 / 50 < 77) {
            calg->watch.t.y += 0.01f;
        }
        RwV3dSub(&v, &calg->watch.p, &calg->watch.t);
        Magvec_RotateY(&v, &v, -2.0f / 3.0f);
        RwV3dScale(&v, &v, 0.995f);
        RwV3dAdd(&calg->watch.p, &calg->watch.t, &v);
    }
    CALG_SetCamByView(calg);
}

/*
================
game_Calg188

After an error of the player's own: from the front, going away from frame 30 on
================
*/
void game_Calg188(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;    // unused

    game = calg->ptr[0];
    plyr = &game->plyr[game->rply_plyr_no];
    if (calg->mode == 0) {
        calg->watch.t = plyr->p;
        calg->watch.t.y = MAX(1.75f, plyr->save.height) * 1.15f - 0.35f;
        calg->watch.p = calg->watch.t;
        calg->watch.p.z += -2.0f * END_SIGN(plyr);
        calg->mode++;
    } else if (calg->timer * 60 / 50 < 30) {
        // nothing under this test in the release
    } else if (calg->timer * 60 / 50 < 110) {
        calg->watch.p.x += -0.05f * END_SIGN(plyr) * HAND_SIGN(plyr);
        calg->watch.p.y += 0.03f;
        calg->watch.p.z += -0.05f * END_SIGN(plyr);
    }
    CALG_SetCamByView(calg);
}

/*
================
game_Calg189

After a point lost, or the match lost: from high up behind, coming nearer from frame 40 on
================
*/
void game_Calg189(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;

    game = calg->ptr[0];
    plyr = &game->plyr[game->rply_plyr_no];
    if (calg->mode == 0) {
        calg->watch.t = plyr->p;
        calg->watch.t.y = 0.5f;
        calg->watch.t.z += -0.5f * END_SIGN(plyr);
        calg->watch.p = calg->watch.t;

        calg->watch.p.x += END_SIGN(plyr) * HAND_SIGN(plyr) * -10.0f;
        calg->watch.p.y += 7.0f;
        calg->watch.p.z += 5.0f * END_SIGN(plyr);
        calg->wk[0] = 0.6f;
        calg->mode++;
    } else if (calg->timer * 60 / 50 < 40) {
        // nothing under this test in the release
    } else if (calg->timer * 60 / 50 < 80) {
        RwV3dSub(&v, &calg->watch.t, &calg->watch.p);
        RwV3dScale(&v, &v, 0.975f);
        RwV3dSub(&calg->watch.p, &calg->watch.t, &v);
    }
    CALG_SetCamByView(calg);
}

/*
================
game_Calg192

Before the server's next point: from the front, moving along with the player for 90 frames
================
*/
void game_Calg192(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;    // unused

    game = calg->ptr[0];
    plyr = &game->plyr[game->rply_plyr_no];
    if (calg->mode == 0) {
        calg->watch.t = plyr->p;
        calg->watch.t.y = MAX(1.75f, plyr->save.height) * 1.15f - 0.8f;
        calg->watch.p = calg->watch.t;
        calg->watch.p.x += END_SIGN(plyr) * HAND_SIGN(plyr) * -3.0f;
        calg->watch.p.z += -8.0f * END_SIGN(plyr);
        calg->mode++;
    } else if (calg->timer * 60 / 50 < 90) {
        calg->watch.p.x += 0.05f * END_SIGN(plyr) * HAND_SIGN(plyr);
        calg->watch.p.z -= 0.05f * END_SIGN(plyr);
        calg->watch.t.z -= 0.05f * END_SIGN(plyr);
    }
    CALG_SetCamByView(calg);
}

/*
================
game_Calg193

When the players change ends: the same for 80 frames
================
*/
void game_Calg193(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;    // unused

    game = calg->ptr[0];
    plyr = &game->plyr[game->rply_plyr_no];
    if (calg->mode == 0) {
        calg->watch.t = plyr->p;
        calg->watch.t.y = MAX(1.75f, plyr->save.height) * 1.15f - 0.8f;
        calg->watch.p = calg->watch.t;
        calg->watch.p.x += END_SIGN(plyr) * HAND_SIGN(plyr) * -3.0f;
        calg->watch.p.z += -8.0f * END_SIGN(plyr);
        calg->mode++;
    } else if (calg->timer * 60 / 50 < 80) {
        calg->watch.p.x += 0.05f * END_SIGN(plyr) * HAND_SIGN(plyr);
        calg->watch.p.z -= 0.05f * END_SIGN(plyr);
        calg->watch.t.z -= 0.05f * END_SIGN(plyr);
    }
    CALG_SetCamByView(calg);
}

/*
================
game_Calg194

After an error of the player's own: from close behind, for face 11 from the front
================
*/
void game_Calg194(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;

    game = calg->ptr[0];
    plyr = &game->plyr[game->rply_plyr_no];
    if (calg->mode == 0) {
        calg->watch.t = plyr->p;
        calg->watch.t.y = MAX(1.75f, plyr->save.height) * 1.15f - 0.35f;
        calg->watch.p = calg->watch.t;
        calg->watch.p.y += 1.5f;
        if (plyr->save.face == 11) {
            calg->watch.p.z -= 2.5f * END_SIGN(plyr);
        } else {
            calg->watch.p.z += 1.5f * END_SIGN(plyr);
        }
        calg->mode++;
    } else if (calg->timer * 60 / 50 < 70) {
        calg->watch.t.x += -0.002f * END_SIGN(plyr) * HAND_SIGN(plyr);
        calg->watch.p.y -= 0.02f;
        RwV3dSub(&v, &calg->watch.p, &calg->watch.t);
        Magvec_RotateY(&v, &v, -1.0f / 3.0f);
        RwV3dScale(&v, &v, 1.002f);
        RwV3dAdd(&calg->watch.p, &calg->watch.t, &v);
    }
    CALG_SetCamByView(calg);
}

/*
================
game_Calg195

After the opponent's winner, for face 4 only: from the front, rising 12 m
================
*/
void game_Calg195(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;    // unused

    game = calg->ptr[0];
    plyr = &game->plyr[game->rply_plyr_no];
    if (calg->mode == 0) {
        calg->watch.t = plyr->p;
        calg->watch.t.y = MAX(1.75f, plyr->save.height) * 1.15f - 0.5f;
        calg->watch.p = calg->watch.t;
        calg->watch.p.z += -5.0f * END_SIGN(plyr);
        calg->mode++;
    } else if (calg->timer * 60 / 50 < 70) {
        calg->watch.p.x += -0.01f * END_SIGN(plyr) * HAND_SIGN(plyr);
        calg->watch.p.y += 0.17f;
        calg->watch.p.z += -0.05f * END_SIGN(plyr);
        calg->watch.t.z += -0.01f * END_SIGN(plyr);
    }
    CALG_SetCamByView(calg);
}

/*
================
game_Calg196

After anything but the opponent's winner: from the front and above, coming nearer from frame 20 on
================
*/
void game_Calg196(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;    // unused

    game = calg->ptr[0];
    plyr = &game->plyr[game->rply_plyr_no];
    if (calg->mode == 0) {
        CAM_SetNearClip(calg->cam, 0.1f);
        calg->watch.t = plyr->p;
        calg->watch.t.y = MAX(1.75f, plyr->save.height) * 1.15f - 0.5f;
        calg->watch.t.z += -0.3f * END_SIGN(plyr);
        calg->watch.p = calg->watch.t;
        calg->watch.p.y += 3.0f;
        calg->watch.p.x += -1.2f * END_SIGN(plyr) * HAND_SIGN(plyr);
        calg->watch.p.z += -3.0f * END_SIGN(plyr);
        calg->mode++;
    } else if (calg->timer * 60 / 50 < 20) {
        // nothing under this test in the release
    } else if (calg->timer * 60 / 50 < 80) {
        calg->watch.p.x += 0.0075f * END_SIGN(plyr) * HAND_SIGN(plyr);
        calg->watch.p.z += 0.017f * END_SIGN(plyr);
        calg->watch.t.y -= 0.002f;
    }
    CALG_SetCamByView(calg);
}

/*
================
game_Calg197

After an error of either side, only on court 1, a clay court: from behind, passing from the racket side to the other
================
*/
void game_Calg197(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;    // unused

    game = calg->ptr[0];
    plyr = &game->plyr[game->rply_plyr_no];
    if (calg->mode == 0) {
        calg->watch.t = plyr->p;
        calg->watch.t.y = 0.9f;
        calg->watch.p = calg->watch.t;
        calg->watch.t.z += -2.0f * END_SIGN(plyr);

        calg->watch.p.z += 4.0f * END_SIGN(plyr);
        calg->watch.p.x += END_SIGN(plyr) * HAND_SIGN(plyr) * 5.0f;
        calg->mode++;
    } else if (calg->timer * 60 / 50 < 70) {
        calg->watch.p.x -= 0.1f * END_SIGN(plyr) * HAND_SIGN(plyr);
    }
    CALG_SetCamByView(calg);
}

/*
================
game_Calg199

When the players change ends: the same as game_Calg192
================
*/
void game_Calg199(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;    // unused

    game = calg->ptr[0];
    plyr = &game->plyr[game->rply_plyr_no];
    if (calg->mode == 0) {
        calg->watch.t = plyr->p;
        calg->watch.t.y = MAX(1.75f, plyr->save.height) * 1.15f - 0.8f;
        calg->watch.p = calg->watch.t;
        calg->watch.p.x += END_SIGN(plyr) * HAND_SIGN(plyr) * -3.0f;
        calg->watch.p.z += -8.0f * END_SIGN(plyr);
        calg->mode++;
    } else if (calg->timer * 60 / 50 < 90) {
        calg->watch.p.x += 0.05f * END_SIGN(plyr) * HAND_SIGN(plyr);
        calg->watch.p.z -= 0.05f * END_SIGN(plyr);
        calg->watch.t.z -= 0.05f * END_SIGN(plyr);
    }
    CALG_SetCamByView(calg);
}

/*
================
game_Calg200

Before the server's next point: the same as game_Calg192, but 6 m away, not 8
================
*/
void game_Calg200(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;    // unused

    game = calg->ptr[0];
    plyr = &game->plyr[game->rply_plyr_no];
    if (calg->mode == 0) {
        calg->watch.t = plyr->p;
        calg->watch.t.y = MAX(1.75f, plyr->save.height) * 1.15f - 0.8f;
        calg->watch.p = calg->watch.t;
        calg->watch.p.x += END_SIGN(plyr) * HAND_SIGN(plyr) * -3.0f;
        calg->watch.p.z += -6.0f * END_SIGN(plyr);
        calg->mode++;
    } else if (calg->timer * 60 / 50 < 90) {
        calg->watch.p.x += 0.05f * END_SIGN(plyr) * HAND_SIGN(plyr);
        calg->watch.p.z -= 0.05f * END_SIGN(plyr);
        calg->watch.t.z -= 0.05f * END_SIGN(plyr);
    }
    CALG_SetCamByView(calg);
}

/*
================
game_Calg201

After a winner or an error of the player's own: from very near in front, moving to the racket side from frame 20 on
================
*/
void game_Calg201(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;    // unused

    game = calg->ptr[0];
    plyr = &game->plyr[game->rply_plyr_no];
    if (calg->mode == 0) {
        calg->watch.t = plyr->p;
        calg->watch.t.y = MAX(1.75f, plyr->save.height) * 1.15f - 0.4f;
        calg->watch.p = calg->watch.t;
        calg->watch.t.x += 0.2f * END_SIGN(plyr) * HAND_SIGN(plyr);
        calg->watch.p.x += 0.5f * END_SIGN(plyr) * HAND_SIGN(plyr);
        calg->watch.p.y += 0.5f;
        calg->watch.p.z += -1.5f * END_SIGN(plyr);
        calg->mode++;
    } else if (calg->timer * 60 / 50 < 20) {
        // nothing under this test in the release
    } else if (calg->timer * 60 / 50 < 80) {
        calg->watch.p.z -= 0.01f * END_SIGN(plyr);
        calg->watch.p.x += 0.03f * END_SIGN(plyr) * HAND_SIGN(plyr);
        calg->watch.t.y += -0.001f;
    }
    CALG_SetCamByView(calg);
}

/*
================
game_Calg202

After an error of the player's own: from low in front, on the right
================
*/
void game_Calg202(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;    // unused

    game = calg->ptr[0];
    plyr = &game->plyr[game->rply_plyr_no];
    if (calg->mode == 0) {
        calg->watch.t = plyr->p;
        calg->watch.t.y = MAX(1.75f, plyr->save.height) * 1.15f - 0.3f;
        calg->watch.t.z += -0.3f * END_SIGN(plyr);
        calg->watch.p = calg->watch.t;
        calg->watch.p.x += 2.0f * END_SIGN(plyr);
        calg->watch.p.y -= 1.0f;
        calg->watch.p.z -= 3.0f * END_SIGN(plyr);
        calg->mode++;
    } else if (calg->timer * 60 / 50 < 80) {
        calg->watch.p.y += 0.01f;
        calg->watch.p.z += 0.02f * END_SIGN(plyr);
    }
    CALG_SetCamByView(calg);
}

/*
================
game_Calg203

After an error of either side: from high up behind, moving forward
================
*/
void game_Calg203(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;    // unused

    game = calg->ptr[0];
    plyr = &game->plyr[game->rply_plyr_no];
    if (calg->mode == 0) {
        calg->watch.p = calg->watch.t = plyr->p;
        calg->watch.t.y = 1.0f;
        calg->watch.p.x += END_SIGN(plyr) * HAND_SIGN(plyr) * 4.0f;
        calg->watch.p.y = 10.0f;
        calg->watch.p.z += 4.0f * END_SIGN(plyr);
        calg->mode++;
    } else if (calg->timer * 60 / 50 < 60) {
        calg->watch.p.z += -0.15f * END_SIGN(plyr);
        calg->watch.t.y += -0.015f;
    }
    CALG_SetCamByView(calg);
}

/*
================
game_Calg204

After an error of the player's own: from behind, looking at a point 1 m in front of the player, whom it follows
================
*/
void game_Calg204(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;    // unused
    RwFrame *frame;

    game = calg->ptr[0];
    plyr = &game->plyr[game->rply_plyr_no];
    if (calg->mode == 0) {
        calg->watch.t = plyr->p;
        calg->watch.t.y = MAX(1.75f, plyr->save.height) * 1.15f - 0.8f;
        calg->watch.p = calg->watch.t;
        calg->watch.p.x += END_SIGN(plyr) * HAND_SIGN(plyr) * 2.5f;
        calg->watch.p.y += 1.0f;
        calg->watch.p.z += 6.0f * END_SIGN(plyr);
        calg->mode++;
    }
    frame = RhSkinFrameGetFrame(game->panm[game->rply_plyr_no].skin[0], 0);
    if (frame) {
        MagMtx *mtx = RwFrameGetMatrix(frame);

        Rwutl_LocalTransform(&calg->watch.t, &mtx->pos);
        calg->watch.t.z += -1.0f * END_SIGN(plyr);
    }
    calg->watch.p.x += END_SIGN(plyr) * HAND_SIGN(plyr) * -0.02f;
    CALG_SetCamByView(calg);
}

/*
================
game_Calg205

After an error of the player's own: from low in front, moving to the left
================
*/
void game_Calg205(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;    // unused

    game = calg->ptr[0];
    plyr = &game->plyr[game->rply_plyr_no];
    if (calg->mode == 0) {
        calg->watch.t = plyr->p;
        calg->watch.t.y = MAX(1.75f, plyr->save.height) * 1.15f - 0.3f;
        calg->watch.p = calg->watch.t;
        calg->watch.p.y += -0.9f;
        calg->watch.p.x += END_SIGN(plyr) * HAND_SIGN(plyr) * 2.0f;
        calg->watch.p.z += -1.5f * END_SIGN(plyr);
        calg->mode++;
    } else if (calg->timer * 60 / 50 < 90) {
        calg->watch.p.x += -0.04f * END_SIGN(plyr);
        calg->watch.p.y += 0.005f;
        calg->watch.p.z += 0.001f * END_SIGN(plyr);
    }
    CALG_SetCamByView(calg);
}

/*
================
game_Calg210

After a winner, or the match won: from in front and above, coming down
================
*/
void game_Calg210(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;    // unused

    game = calg->ptr[0];
    plyr = &game->plyr[game->rply_plyr_no];
    if (calg->mode == 0) {
        calg->watch.t = plyr->p;
        calg->watch.t.y = MAX(1.75f, plyr->save.height) * 1.15f - 0.8f;
        calg->watch.p = calg->watch.t;
        calg->watch.p.x += 2.0f * END_SIGN(plyr) * HAND_SIGN(plyr);
        calg->watch.p.y += 3.0f;
        calg->watch.p.z += -1.5f * END_SIGN(plyr);
        calg->mode++;
    } else if (calg->timer * 60 / 50 < 70) {
        calg->watch.t.y += 0.003f;
        calg->watch.t.z += -0.005f * END_SIGN(plyr);
        calg->watch.p.y += -0.02f;
    }
    CALG_SetCamByView(calg);
}

/*
================
game_Calg211

After a winner: from the front, turning around the player from frame 10 on. How far depends on the player's angle
================
*/
void game_Calg211(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;

    game = calg->ptr[0];
    plyr = &game->plyr[game->rply_plyr_no];
    if (calg->mode == 0) {
        calg->watch.t = plyr->p;
        calg->watch.t.y = MAX(1.75f, plyr->save.height) * 1.15f - 0.8f;
        calg->watch.p = calg->watch.t;
        calg->watch.p.y += 0.3f;
        calg->watch.p.z += -5.0f * END_SIGN(plyr);
        calg->wk[0] = game->panm[plyr->no].rot.end;
        calg->mode++;
    } else if (calg->timer * 60 / 50 < 10) {
        // nothing under this test in the release
    } else if (calg->timer * 60 / 50 < 70) {
        calg->watch.t.z += -0.04f * END_SIGN(plyr);
        RwV3dSub(&v, &calg->watch.p, &calg->watch.t);
        Magvec_RotateY(&v, &v, (calg->wk[0] + 160.0f) / 60.0f);
        RwV3dScale(&v, &v, 1.01f);
        RwV3dAdd(&calg->watch.p, &calg->watch.t, &v);
    }
    CALG_SetCamByView(calg);
}

/*
================
game_Calg300

After a winner: from the front, following the player and coming nearer
================
*/
void game_Calg300(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;

    game = calg->ptr[0];
    plyr = &game->plyr[game->rply_plyr_no];
    if (calg->mode == 0) {
        calg->watch.t = plyr->p;
        calg->watch.t.y = MAX(1.75f, plyr->save.height) * 1.15f - 0.5;
        calg->watch.p = calg->watch.t;

        calg->watch.p.z += -6.0f * END_SIGN(plyr);
        calg->mode++;
    } else if (calg->timer * 60 / 50 < 60) {
        calg->watch.t = plyr->p;
        calg->watch.t.y = 1.8f;
        RwV3dSub(&v, &calg->watch.p, &calg->watch.t);
        RwV3dScale(&v, &v, 0.99f);
        RwV3dAdd(&calg->watch.p, &calg->watch.t, &v);
    }
    CALG_SetCamByView(calg);
}

/*
================
game_Calg301

After a winner, or the match won: from low in front, coming nearer
================
*/
void game_Calg301(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;

    game = calg->ptr[0];
    plyr = &game->plyr[game->rply_plyr_no];
    if (calg->mode == 0) {
        calg->watch.t = plyr->p;
        calg->watch.t.x += 0.2 * END_SIGN(plyr);
        calg->watch.t.y = MAX(1.75f, plyr->save.height) * 1.15f - 0.5f;
        calg->watch.p = calg->watch.t;
        calg->watch.p.y = 0.3f;
        calg->watch.p.x += END_SIGN(plyr) * HAND_SIGN(plyr) * 2.0f;
        calg->watch.p.z += -4.0f * END_SIGN(plyr);
        calg->mode++;
    } else if (calg->timer * 60 / 50 < 40) {
        RwV3dSub(&v, &calg->watch.p, &calg->watch.t);
        RwV3dScale(&v, &v, 0.99f);
        RwV3dAdd(&calg->watch.p, &calg->watch.t, &v);
    }
    CALG_SetCamByView(calg);
}

/*
================
game_Calg302

After a winner, or the match won: from the front, going away
================
*/
void game_Calg302(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;    // unused

    game = calg->ptr[0];
    plyr = &game->plyr[game->rply_plyr_no];
    if (calg->mode == 0) {
        calg->watch.t = plyr->p;
        calg->watch.t.y = MAX(1.75f, plyr->save.height) * 1.15f - 0.3f;
        calg->watch.p = calg->watch.t;

        calg->watch.p.z += -1.8f * END_SIGN(plyr);
        calg->mode++;
    } else if (calg->timer * 60 / 50 < 90) {
        calg->watch.p.z += -0.02f * END_SIGN(plyr);
    }
    CALG_SetCamByView(calg);
}

/*
================
game_Calg303

After a winner: from behind, following the player
================
*/
void game_Calg303(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;    // unused

    game = calg->ptr[0];
    plyr = &game->plyr[game->rply_plyr_no];
    if (calg->mode == 0) {
        calg->watch.t = plyr->p;
        calg->watch.t.y = MAX(1.75f, plyr->save.height) * 1.15f - 0.3f;
        calg->watch.p = calg->watch.t;
        calg->watch.p.x += END_SIGN(plyr) * HAND_SIGN(plyr);
        calg->watch.p.y += 3.0f;
        calg->watch.p.z += 8.0f * END_SIGN(plyr);
        calg->mode++;
    } else if (calg->timer * 60 / 50 < 90) {
        calg->watch.t = plyr->p;
        calg->watch.t.y = MAX(1.75f, plyr->save.height) * 1.15f - 0.3f;
        // BUG: the camera sinks at the near end, but rises at the far one
        calg->watch.p.y += -0.02f * END_SIGN(plyr);
        calg->watch.p.z += -0.02f * END_SIGN(plyr);
    }
    CALG_SetCamByView(calg);
}

/*
================
game_Calg304

After a winner: turns around the player, following the player
================
*/
void game_Calg304(Calg *calg)
{
    Game *game;
    PLYR *plyr;
    MagVec v;

    game = calg->ptr[0];
    plyr = &game->plyr[game->rply_plyr_no];
    if (calg->mode == 0) {
        calg->watch.t = plyr->p;
        calg->watch.t.y = MAX(1.75f, plyr->save.height) * 1.15f - 0.3f;
        calg->watch.p = calg->watch.t;
        calg->watch.p.x += END_SIGN(plyr) * HAND_SIGN(plyr) * -5.0f;
        calg->mode++;
    } else if (calg->timer * 60 / 50 < 90) {
        calg->watch.t = plyr->p;
        calg->watch.t.y = MAX(1.75f, plyr->save.height) * 1.15f - 0.3f;
        RwV3dSub(&v, &calg->watch.p, &calg->watch.t);
        Magvec_RotateY(&v, &v, -1.0f);
        RwV3dAdd(&calg->watch.p, &calg->watch.t, &v);
    }
    CALG_SetCamByView(calg);
}

/*
================
game_Calg207A

The table has animations for these three, but nothing chooses them
================
*/
void game_Calg207A(Calg *calg)
{
}

/*
================
game_Calg207B
================
*/
void game_Calg207B(Calg *calg)
{
}

/*
================
game_Calg207C
================
*/
void game_Calg207C(Calg *calg)
{
}

/*
================
game_DispCalgInfo

Shows the name of the current camera during a replay or an emotion. Not called
================
*/
void game_DispCalgInfo(Game *game)
{
    static char *tbl[115] = {
        "All", "BustShot", "MinamitaniA", "MinamitaniB", "MinamitaniC", "MinamitaniD", "WatchPlayer", "Service",    // 0
        "Service2", "BirdView", "WideAll", "LowAll", "HighAll", "ChaseBall", "BehindPlayer", "IntroVs",    // 8
        "RplyFixed", "LookDown", "Training", "Coach", "Coach2", "Music", "Shooting", "Replay-1",    // 16
        "Replay-2", "Replay-3", "Replay-4", "Replay-5", "Replay-6", "Replay-7", "Replay-8", "Replay-9",    // 24
        "Replay-C1", "Replay-C2", "Replay-A1", "Replay-B1", "Replay-A2", "Replay-B2", "Replay-D2", "Replay-D3",    // 32
        "Replay-D4", "Replay-D5", "Replay-B3", "Replay-B4", "Replay-A5", "Replay-B5", "Replay-D7", "Replay-D6",    // 40
        "Replay-B6", "Replay-B7", "Replay-B8", "Replay-A8", "Replay-A7", "Replay-A6", "Replay-D1", "Replay-E1",    // 48
        "Replay-E2", "Replay-E3", "Replay-E4", "Replay-E5", "Replay-E6", "Replay-E7", "Replay-E8", "Replay-E9",    // 56
        "Replay-E10", "Replay-E11", "Replay-E12", "DemoReplay00", "DemoReplay01", "DemoReplay02", "175", "176",    // 64
        "177", "178", "179", "180", "181", "182", "183", "184",    // 72
        "185", "186", "187", "188", "189", "192", "193", "194",    // 80
        "195", "196", "197", "199", "200", "201", "202", "203",    // 88
        "204", "205", "210", "211", "300", "301", "302", "303",    // 96
        "304", "207A", "207B", "207C", "???", "???", "???", "???",    // 104
        "???", "???", "???"    // 112
    };
    int i;

    i = game->cur_calg->alg_no;
    if (i < 0 || game->phase == 32 || game->phase == 33) {
        // nothing under this test in the release
    }
}

/*
================
game_CalgExec

Runs all cameras, and gives a new one the default settings first. When the game is paused, only the debug pad's camera moves
(-3, CALG_PadControl). -2 is CALG_Keep
================
*/
void game_CalgExec(Game *game)
{
    int i;
    static CalgFunc *game_calg_tbl[108] = {
        game_CalgAll, game_CalgBustShot, game_CalgMinamitaniA, game_CalgMinamitaniB,    // 0
        game_CalgMinamitaniC, game_CalgMinamitaniD, game_CalgWatchPlayer, game_CalgService,    // 4
        game_CalgService2, game_CalgBirdView, game_CalgWideAll, game_CalgLowAll,    // 8
        game_CalgHighAll, game_CalgChaseBall, game_CalgBehindPlayer, game_CalgIntroVs,    // 12
        game_CalgRplyFixed, game_CalgLookDown, game_CalgTraining, game_CalgCoach,    // 16
        game_CalgCoach2, game_CalgMusic, game_CalgShooting, _game_CalgReplay1,    // 20
        _game_CalgReplay2, _game_CalgReplay3, _game_CalgReplay4, _game_CalgReplay5,    // 24
        _game_CalgReplay6, _game_CalgReplay7, _game_CalgReplay8, _game_CalgReplay9,    // 28
        game_CalgReplayC1, game_CalgReplayC2, game_CalgReplayA1, game_CalgReplayB1,    // 32
        game_CalgReplayA2, game_CalgReplayB2, game_CalgReplayD2, game_CalgReplayD3,    // 36
        game_CalgReplayD4, game_CalgReplayD5, game_CalgReplayB3, game_CalgReplayB4,    // 40
        game_CalgReplayA5, game_CalgReplayB5, game_CalgReplayD7, game_CalgReplayD6,    // 44
        game_CalgReplayB6, game_CalgReplayB7, game_CalgReplayB8, game_CalgReplayA8,    // 48
        game_CalgReplayA7, game_CalgReplayA6, game_CalgReplayD1, game_CalgReplayE1,    // 52
        game_CalgReplayE2, game_CalgReplayE3, game_CalgReplayE4, game_CalgReplayE5,    // 56
        game_CalgReplayE6, game_CalgReplayE7, game_CalgReplayE8, game_CalgReplayE9,    // 60
        game_CalgReplayE10, game_CalgReplayE11, game_CalgReplayE12, _game_CalgDemoReplay00,    // 64
        _game_CalgDemoReplay01, _game_CalgDemoReplay02, game_Calg175, game_Calg176,    // 68
        game_Calg177, game_Calg178, game_Calg179, game_Calg180,    // 72
        game_Calg181, game_Calg182, game_Calg183, game_Calg184,    // 76
        game_Calg185, game_Calg186, game_Calg187, game_Calg188,    // 80
        game_Calg189, game_Calg192, game_Calg193, game_Calg194,    // 84
        game_Calg195, game_Calg196, game_Calg197, game_Calg199,    // 88
        game_Calg200, game_Calg201, game_Calg202, game_Calg203,    // 92
        game_Calg204, game_Calg205, game_Calg210, game_Calg211,    // 96
        game_Calg300, game_Calg301, game_Calg302, game_Calg303,    // 100
        game_Calg304, game_Calg207A, game_Calg207B, game_Calg207C    // 104
    };

    for (i = 0; i < 6; i++) {
        if (!game->calg[i].cam) {
            continue;
        }
        if (game->calg[i].alg_no == -3) {
            if (game->cam_idx != i) {
                continue;
            }
        } else if (game->pause_mode & 1) {
            continue;
        }

        if (game->calg[i].next_alg_no != -1 && game->calg[i].next_alg_no != -2) {
            CALG_SetDefaultFocus(&game->calg[i]);
            CAM_SetNearClip(game->calg[i].cam, 0.5f);
            CAM_SetFarClip(game->calg[i].cam, 120.0f);
            SET_VECTOR(&game->calg[i].watch.yd, 0.0f, 1.0f, 0.0f);
        }
        CALG_Exec(&game->calg[i], game_calg_tbl);
        CAM_SetRwCamera(game->calg[i].cam);
    }
}
