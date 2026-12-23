// game_boy.c -- the ball boys, and the heads of the line judges, which turn to follow the ball
//
// The court's model has the judges without heads and the ball boys in a pose. Ball boys 0 and 1 sit at the net, 2 stands
// behind the court. When one of them has to move, an animated figure is drawn in place of the model
// (game_DrwCourt leaves it out). Courts 10 to 12, those for training, the colour mode and music, have neither.
// phase 31 is the rally, 32 the replay and 33 the emotion after a point. Cameras 105 to 107 are game_Calg207A to C

// RULE-EXCEPTION: R25, the original called Magmtx_RotateY, Magmtx_Scale and game_AnimGetRotation (which so gives an int in
// game_DrwBoy1) without a prototype. functions.h has them, so they get another name while the headers are read
#define Magmtx_RotateY Magmtx_RotateY_with_prototype
#define Magmtx_Scale Magmtx_Scale_with_prototype
#define game_AnimGetRotation game_AnimGetRotation_with_prototype
#include "common.h"
#undef Magmtx_RotateY
#undef Magmtx_Scale
#undef game_AnimGetRotation

// line judges, by court
static int judge_num[13] = { 4, 6, 4, 6, 4, 4, 6, 4, 6, 4 };

// where ball boy 2 stands, doubles and singles, by court
static MagVec boy3_pos[2][13] = {
    {
        { 7.6386f, 1.0101f, -19.0425f },
        { -7.6107f, 1.0101f, -20.2461f },
        { 7.6407f, 1.0156f, -18.6709f },
        { 7.039f, 1.0052f, -19.2033f },
        { 7.6386f, 1.0101f, -19.0425f },
        { 7.6386f, 1.0101f, -19.0425f },
        { -7.6107f, 1.0101f, -20.2461f },
        { 7.6407f, 1.0156f, -18.6709f },
        { 7.039f, 1.0052f, -19.2033f },
        { 7.6407f, 1.0156f, -18.6709f }
    },
    {
        { 7.6386f, 1.0101f, -19.0425f },
        { -7.6107f, 1.0101f, -20.2461f },
        { 7.6407f, 1.0156f, -19.0307f },
        { 7.039f, 1.0052f, -19.2033f },
        { 7.6386f, 1.0101f, -19.0425f },
        { 7.6386f, 1.0101f, -19.0425f },
        { -7.6107f, 1.0101f, -20.2461f },
        { 7.6407f, 1.0156f, -19.0307f },
        { 7.039f, 1.0052f, -19.2033f },
        { 7.6407f, 1.0156f, -19.0307f }
    }
};

// where ball boys 0 and 1 sit
static MagVec boy_pos[2][13][2] = {
    {
        {
            { -7.4166f, 0.4794f, 1.2617f },
            { 7.3426f, 0.4797f, -1.2847f }
        },
        {
            { -6.9751f, 0.4879f, 1.2733f },
            { -6.9751f, 0.4879f, -1.3425f }
        },
        {
            { -6.9125f, 0.4857f, 1.2658f },
            { 6.8901f, 0.4851f, -1.3262f }
        },
        {
            { -7.1859f, 0.4701f, 1.2891f },
            { 7.131f, 0.4701f, -1.2817f }
        },
        {
            { -7.4229f, 0.4697f, 1.2452f },
            { 7.3694f, 0.4697f, -1.2966f }
        },
        {
            { -7.4166f, 0.4794f, 1.2617f },
            { 7.3426f, 0.4797f, -1.2847f }
        },
        {
            { -6.9751f, 0.4879f, 1.2733f },
            { -6.9751f, 0.4879f, -1.3425f }
        },
        {
            { -6.9125f, 0.4857f, 1.2658f },
            { 6.8901f, 0.4851f, -1.3262f }
        },
        {
            { -7.1859f, 0.4701f, 1.2891f },
            { 7.131f, 0.4701f, -1.2817f }
        },
        {
            { -6.9125f, 0.4857f, 1.2658f },
            { 6.8901f, 0.4851f, -1.3262f }
        }
    },
    {
        {
            { -6.4037f, 0.4794f, 1.2617f },
            { 6.3884f, 0.4797f, -1.2847f }
        },
        {
            { -5.4451f, 0.4879f, 1.2733f },
            { -5.4451f, 0.4879f, -1.3425f }
        },
        {
            { -6.2138f, 0.4843f, 1.6145f },
            { 6.5137f, 0.4843f, -0.9845f }
        },
        {
            { -5.6973f, 0.4701f, 1.2891f },
            { 5.558f, 0.4701f, -1.2817f }
        },
        {
            { -6.4024f, 0.4697f, 1.2452f },
            { 6.3883f, 0.4697f, -1.2966f }
        },
        {
            { -6.4037f, 0.4794f, 1.2617f },
            { 6.3884f, 0.4797f, -1.2847f }
        },
        {
            { -5.4451f, 0.4879f, 1.2733f },
            { -5.4451f, 0.4879f, -1.3425f }
        },
        {
            { -6.2138f, 0.4843f, 1.6145f },
            { 6.5137f, 0.4843f, -0.9845f }
        },
        {
            { -5.6973f, 0.4701f, 1.2891f },
            { 5.558f, 0.4701f, -1.2817f }
        },
        {
            { -6.2138f, 0.4843f, 1.6145f },
            { 6.5137f, 0.4843f, -0.9845f }
        }
    }
};

// the heads: those of the judges, then those of ball boys 0 and 1
static MagVec head_pos_judge[2][13][8] = {
    {
        {
            { -8.20088f, 2.33047f, 0.00674f },
            { 7.20971f, 1.20686f, 0.00335f },
            { 9.58764f, 1.20034f, -12.47185f },
            { 9.58993f, 1.17034f, 12.48152f },
            { -6.912f, 0.7816f, 1.3066f },
            { 6.8385f, 0.7838f, -1.3285f }
        },
        {
            { 8.16993f, 2.32768f, -0.01035f },
            { -7.12286f, 1.23697f, 0.0084f },
            { -10.34251f, 1.20034f, -11.90284f },
            { -10.3425f, 1.20035f, -6.20534f },
            { -10.3425f, 1.20035f, 6.23125f },
            { -10.34252f, 1.20034f, 11.90523f },
            { -6.4706f, 0.793f, 1.3174f },
            { -6.4706f, 0.793f, -1.298f }
        },
        {
            { -8.14346f, 2.33047f, -0.00946f },
            { 7.15605f, 1.18975f, -0.00946f },
            { 9.66119f, 1.20034f, -11.90457f },
            { 9.66119f, 1.20034f, 11.9044f },
            { -6.4082f, 0.7895f, 1.3094f },
            { 6.3888f, 0.7882f, -1.3691f }
        },
        {
            { -8.1263f, 2.33047f, 0.00168f },
            { 7.27586f, 1.20686f, 0.00051f },
            { 9.76211f, 1.20034f, -11.90523f },
            { 9.763f, 1.20011f, -6.24923f },
            { 9.763f, 1.20011f, 6.19941f },
            { 9.7644f, 1.20034f, 11.90284f },
            { -6.681f, 0.7737f, 1.3345f },
            { 6.6269f, 0.7737f, -1.3255f }
        },
        {
            { -8.2f, 2.33047f, 0.00044f },
            { 7.20885f, 1.20686f, 0.00431f },
            { 9.58764f, 1.20034f, -12.47185f },
            { 9.58993f, 1.17034f, 12.48152f },
            { -6.9182f, 0.7738f, 1.2896f },
            { 6.8648f, 0.7738f, -1.341f }
        },
        {
            { -8.20088f, 2.33047f, 0.00674f },
            { 7.20971f, 1.20686f, 0.00335f },
            { 8.58764f, 1.20034f, -12.47185f },
            { 8.58993f, 1.17034f, 12.48152f },
            { -6.912f, 0.7816f, 1.3066f },
            { 6.8385f, 0.7838f, -1.3285f }
        },
        {
            { 8.16993f, 2.32768f, -0.01035f },
            { -7.12286f, 1.23697f, 0.0084f },
            { -10.34251f, 1.20034f, -11.90284f },
            { -10.3425f, 1.20035f, -6.20534f },
            { -10.3425f, 1.20035f, 6.23125f },
            { -10.34252f, 1.20034f, 11.90523f },
            { -6.4706f, 0.793f, 1.3174f },
            { -6.4706f, 0.793f, -1.298f }
        },
        {
            { -8.14346f, 2.33047f, -0.00946f },
            { 7.15605f, 1.18975f, -0.00946f },
            { 9.66119f, 1.20034f, -11.90457f },
            { 9.66119f, 1.20034f, 11.9044f },
            { -6.4082f, 0.7895f, 1.3094f },
            { 6.3888f, 0.7882f, -1.3691f }
        },
        {
            { -8.1263f, 2.33047f, 0.00168f },
            { 7.27586f, 1.20686f, 0.00051f },
            { 9.76211f, 1.20034f, -11.90523f },
            { 9.763f, 1.20011f, -6.24923f },
            { 9.763f, 1.20011f, 6.19941f },
            { 9.7644f, 1.20034f, 11.90284f },
            { -6.681f, 0.7737f, 1.3345f },
            { 6.6269f, 0.7737f, -1.3255f }
        },
        {
            { -8.14346f, 2.33047f, -0.00946f },
            { 7.15605f, 1.18975f, -0.00946f },
            { 9.66119f, 1.20034f, -11.90457f },
            { 9.66119f, 1.20034f, 11.9044f },
            { -6.4082f, 0.7895f, 1.3094f },
            { 6.3888f, 0.7882f, -1.3691f }
        }
    },
    {
        {
            { -6.25541f, 2.33047f, -0.01035f },
            { 5.70784f, 1.20686f, 0.0077f },
            { 9.58764f, 1.20034f, -12.47185f },
            { 9.58993f, 1.17034f, 12.48152f },
            { -5.8988f, 0.7816f, 1.3066f },
            { 5.8842f, 0.7838f, -1.3285f }
        },
        {
            { 6.73841f, 2.34332f, -0.01035f },
            { -5.61239f, 1.23697f, 0.0084f },
            { -10.34251f, 1.20034f, -11.90284f },
            { -10.3425f, 1.20035f, -6.20534f },
            { -10.3425f, 1.20035f, 6.23125f },
            { -10.34235f, 1.20035f, 11.90523f },
            { -4.9406f, 0.793f, 1.3174f },
            { -4.9406f, 0.793f, -1.298f }
        },
        {
            { -7.23555f, 2.33047f, -0.01035f },
            { 5.76662f, 1.18975f, -0.01035f },
            { 9.68042f, 1.20034f, -11.90242f },
            { 9.68042f, 1.20034f, 11.89855f },
            { -5.7088f, 0.7895f, 1.6596f },
            { 6.0113f, 0.7882f, -1.0292f }
        },
        {
            { -6.64395f, 2.33047f, -0.00168f },
            { 5.71524f, 1.20686f, 0.00051f },
            { 9.76211f, 1.20034f, -11.90523f },
            { 9.763f, 1.20011f, -6.24923f },
            { 9.763f, 1.20011f, 6.19941f },
            { 9.7644f, 1.20034f, 11.90284f },
            { -5.1921f, 0.7737f, 1.3345f },
            { 5.0526f, 0.7737f, -1.3255f }
        },
        {
            { -6.25541f, 2.33047f, -0.01035f },
            { 5.70784f, 1.20686f, 0.0077f },
            { 9.58764f, 1.20034f, -12.47185f },
            { 9.58993f, 1.17034f, 12.48152f },
            { -5.8975f, 0.7738f, 1.2896f },
            { 5.8838f, 0.7738f, -1.341f }
        },
        {
            { -6.25541f, 2.33047f, -0.01035f },
            { 5.70784f, 1.20686f, 0.0077f },
            { 8.58764f, 1.20034f, -12.47185f },
            { 8.58993f, 1.17034f, 12.48152f },
            { -5.8988f, 0.7816f, 1.3066f },
            { 5.8842f, 0.7838f, -1.3285f }
        },
        {
            { 6.73841f, 2.34332f, -0.01035f },
            { -5.61239f, 1.23697f, 0.0084f },
            { -10.34251f, 1.20034f, -11.90284f },
            { -10.3425f, 1.20035f, -6.20534f },
            { -10.3425f, 1.20035f, 6.23125f },
            { -10.34235f, 1.20035f, 11.90523f },
            { -4.9406f, 0.793f, 1.3174f },
            { -4.9406f, 0.793f, -1.298f }
        },
        {
            { -7.23555f, 2.33047f, -0.01035f },
            { 5.76662f, 1.18975f, -0.01035f },
            { 9.68042f, 1.20034f, -11.90242f },
            { 9.68042f, 1.20034f, 11.89855f },
            { -5.7088f, 0.7895f, 1.6596f },
            { 6.0113f, 0.7882f, -1.0292f }
        },
        {
            { -6.64395f, 2.33047f, -0.00168f },
            { 5.71524f, 1.20686f, 0.00051f },
            { 9.76211f, 1.20034f, -11.90523f },
            { 9.763f, 1.20011f, -6.24923f },
            { 9.763f, 1.20011f, 6.19941f },
            { 9.7644f, 1.20034f, 11.90284f },
            { -5.1921f, 0.7737f, 1.3345f },
            { 5.0526f, 0.7737f, -1.3255f }
        },
        {
            { -7.23555f, 2.33047f, -0.01035f },
            { 5.76662f, 1.18975f, -0.01035f },
            { 9.68042f, 1.20034f, -11.90242f },
            { 9.68042f, 1.20034f, 11.89855f },
            { -5.7088f, 0.7895f, 1.6596f },
            { 6.0113f, 0.7882f, -1.0292f }
        }
    }
};

/*
================
game_LoadBoy

Loads the three ball boys, who are dressed for the court
================
*/
void game_LoadBoy(Game *game)
{
    int i;
    static char fn[64];
    static char *path1[10] =
            { "0_hrde", "1_cly", "2_lwn", "3_ind", "4_hrdn", "5_hrd", "6_clye", "7_lwne", "8_ind2", "9_omn" };

    if (game->cort.type == 10 || game->cort.type == 11 || game->cort.type == 12) {
        return;
    }

    for (i = 0; i < 3; i++) {
        sprintf(fn, "cdrom0:/court/%s/ballboy%d.dff", path1[game->cort.type], i + 1);
        game->boy_skin[i] = RhSkinAnimSkinLoad(fn);
        if (game->boy_skin[i]) {
            RhSkinAnimFrameInitialize(game->boy_skin[i], game->boy_bone_frame_ary[i]);
        }
    }
}

/*
================
game_DrwHead

Draws the heads of the judges, and of ball boys 0 and 1 unless they are moving. During a rally they look at where the ball
was 9 frames ago, up to 80 degrees to each side; after the point straight ahead.

When player 0 is less than 1 m tall, the heads grow with the rally, up to five times as large
================
*/
void game_DrwHead(Game *game)
{
    RpClump *clump;
    RwFrame *frame;
    MagMtx *mtx;
    MagVec v;
    MagVec pos;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    float s;    // unused as well
    float ang;
    float scale;
    int i;
    int j;
    int k;
    int start;
    int end;
    int k2;
    static int no = 0;    // these three are not used
    static MagVec tmp;
    static MagVec delta;

    if (game->cort.type == 10 || game->cort.type == 11 || game->cort.type == 12) {
        return;
    }

    if (game->plyr[0].save.height < 1.0f) {
        if (game->shot_cnt >= 80) {
            scale = 5.0f;
        } else if (game->shot_cnt >= 2) {
            scale = game->shot_cnt % 80 / 20.0f + 1.0f;
        } else {
            scale = 1.0f;
        }
    } else {
        scale = 1.0f;
    }

    if (game->is_boy_move || game->is_boy2_move) {
        k2 = 1;
    } else {
        k2 = 2;
    }

    for (k = 0; k < k2; k++) {
        switch (k) {
        case 0:
            start = 0;
            end = judge_num[game->cort.type];
            break;
        case 1:
            start = judge_num[game->cort.type];
            end = judge_num[game->cort.type] + 2;
            break;
        }
        for (i = start; i < end; i++) {
            clump = game->head_clump[k][i - start];
            if (!clump) {
                return;
            }
            frame = RpClumpGetFrame(clump);

            if (game->phase != 33) {
                if (game->ball.stat == 4) {
                    j = 9;
                    j = MAX(0, MIN(game->antcp_time, game->ball.time - j));
                    RwV3dSub(&v, &game->antcp_ball[j].p, &head_pos_judge[game->is_singles][game->cort.type][i]);
                } else {
                    RwV3dSub(&v, &game->ball.p, &head_pos_judge[game->is_singles][game->cort.type][i]);
                }
                ang = UTL_Adj180(RAD2DEG(atan2f(v.x, v.z)));
            } else {
                if (head_pos_judge[game->is_singles][game->cort.type][i].x > 0.0f) {
                    ang = 270.0f;
                } else {
                    ang = 90.0f;
                }
            }

            if (head_pos_judge[game->is_singles][game->cort.type][i].x > 0.0f) {
                ang = MIN(80.0f, MAX(-80.0f, UTL_Adj180(ang + 90.0f))) + 270.0f;
            } else {
                ang = MIN(80.0f, MAX(-80.0f, UTL_Adj180(ang + 270.0f))) + 90.0f;
            }
            if (frame) {
                mtx = RwFrameGetMatrix(frame);
                if (mtx) {
                    Magmtx_InitMatrix(mtx);
                    UTL_WorldTranslate(mtx);
                    Magmtx_Translate(mtx, &head_pos_judge[game->is_singles][game->cort.type][i]);
                    // BUG: without a prototype, ang and scale go as doubles in $a1, and the functions
                    // expect floats in $f12. It works by luck: the conversion to double leaves the float there
                    Magmtx_RotateY(mtx, ang);

                    Magmtx_Scale(mtx, scale);
                }
                RwMatrixUpdate(mtx);
                RwFrameUpdateObjects(frame);
                RpClumpRender(clump);
            }
        }
    }
}

/*
================
game_SetBoyLight

Lights the ball boys: from the camera's direction during play, and for the replay and the emotion from fixed directions
or from that of the player who is shown
================
*/
void game_SetBoyLight(Game *game)
{
    static MagVec vvv = { 0.0f, 1.0f, 0.0f };
    static int bone_no = 21;
    MagMtx *mtx;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    MagMtx tmp_mtx;
    RwFrame *frame;
    MagVec v;
    MagVec v2;
    float ry;
    int alg_no;
    int old_alg_no;
    int i;
    int court;
    Calg *calg;
    RhSkinAnimSkin *animskin;
    MagVec *cv;
    static MagVec lgt_tbl[10][3] = {
        {
            { 0.7f, 0.35f, 0.3f },
            { 0.7f, 0.35f, 0.3f },
            { 0.44f, 0.35f, 0.3f }
        },
        {
            { 0.3f, 0.3f, 0.3f },
            { 0.3f, 0.3f, 0.3f },
            { 0.9f, 0.9f, 0.9f }
        },
        {
            { 0.3f, 0.3f, 0.3f },
            { 0.3f, 0.3f, 0.3f },
            { 0.9f, 0.9f, 0.9f }
        },
        {
            { 0.3f, 0.3f, 0.3f },
            { 0.3f, 0.3f, 0.3f },
            { 0.9f, 0.9f, 0.9f }
        },
        {
            { 0.3f, 0.3f, 0.3f },
            { 0.3f, 0.3f, 0.3f },
            { 0.9f, 0.9f, 0.9f }
        },
        {
            { 0.7f, 0.35f, 0.3f },
            { 0.7f, 0.35f, 0.3f },
            { 0.44f, 0.35f, 0.3f }
        },
        {
            { 0.3f, 0.3f, 0.3f },
            { 0.3f, 0.3f, 0.3f },
            { 0.9f, 0.9f, 0.9f }
        },
        {
            { 0.3f, 0.3f, 0.3f },
            { 0.3f, 0.3f, 0.3f },
            { 0.9f, 0.9f, 0.9f }
        },
        {
            { 0.3f, 0.3f, 0.3f },
            { 0.3f, 0.3f, 0.3f },
            { 0.9f, 0.9f, 0.9f }
        },
        {
            { 0.3f, 0.3f, 0.3f },
            { 0.3f, 0.3f, 0.3f },
            { 0.9f, 0.9f, 0.9f }
        }
    };

    if (game->cort.type == 10 || game->cort.type == 11 || game->cort.type == 12) {
        return;
    }

    SET_VECTOR(&v2, -0.0f, 0.0f, 0.0f);

    court = game->cort.type;

    cv = lgt_tbl[court];
    for (i = 0; i < 3; i++) {
        LGT_SetColor(game->boy_lgt[i + 1], cv[i].x, cv[i].y, cv[i].z);
    }
    calg = game->cur_calg;
    alg_no = calg->alg_no;
    old_alg_no = calg->old_alg_no;
    ry = UTL_Adj180(calg->cam->r.y);
    if (!game->after_play) {
        SET_VECTOR(&v, 0.5f, -0.5f, 1.0f);
        if (court == 5) {
            v.y *= 0.5f;
        }
        Magvec_RotateY(&v, &v, ry);
        LGT_SetDir(game->boy_lgt[2], v.x, v.y, v.z);

        SET_VECTOR(&v, 0.5f, -0.5f, 1.0f);
        if (court == 5) {
            v.y *= 0.5f;
        }
        Magmtx_InitMatrix(&tmp_mtx);
        Magmtx_RotateY(&tmp_mtx, ry + 120.0f + 87.0f);
        Magmtx_RotateZXY(&tmp_mtx, &game->cur_cam->r);
        Magmtx_Transform(&tmp_mtx, &v, &v);
        LGT_SetDir(game->boy_lgt[3], v.x, v.y, v.z);
    } else if (game->phase == 32) {
        SET_VECTOR(&v, -1.0f, 0.0f, 1.0f);
        LGT_SetDir(game->boy_lgt[1], v.x, v.y, v.z);

        SET_VECTOR(&v, -1.0f, 0.0f, -1.0f);
        LGT_SetDir(game->boy_lgt[2], v.x, v.y, v.z);

        SET_VECTOR(&v, 0.0f, -0.5f, fabsf(ry) < 90.0f ? 1.0f : -1.0f);
        LGT_SetDir(game->boy_lgt[3], v.x, v.y, v.z);
    } else {
        SET_VECTOR(&v, 0.5f, -0.5f, 1.0f);
        LGT_SetDir(game->boy_lgt[1], v.x, v.y, v.z);

        SET_VECTOR(&v, 1.0f, -0.5f, -1.0f);
        LGT_SetDir(game->boy_lgt[2], v.x, v.y, v.z);
        if (game->cur_calg->alg_no == 84) {
            if (game->plyr[game->rply_plyr_no].end == 0) {
                Magvec_RotateY(&v, &v, 180.0f);
            }
        } else if (game->cur_calg->alg_no == 5) {
            Magmtx_InitMatrix(&tmp_mtx);
            Magmtx_RotateY(&tmp_mtx, ry + 180.0f);
            Magmtx_Transform(&tmp_mtx, &v, &v);
        } else {
            animskin = game->panm[game->rply_plyr_no].skin[0];
            frame = RhSkinFrameGetFrame(animskin, bone_no);
            SET_VECTOR(&v, -0.5f, -1.0f, 0.0f);
            RwV3dTransformVectors(&v, &v, 1, RwFrameGetMatrix(frame));
            v.y = -0.5f;
            if (v.z * (fabsf(ry) < 90.0f ? 1.0f : -1.0f) < 0.0f) {
                v.x *= -1.0f;
                v.z *= -1.0f;
            }
        }
        LGT_SetDir(game->boy_lgt[3], v.x, v.y, v.z);
    }

    LGT_DisableAll();

    if (!game->after_play) {
        i = 2;
    } else {
        i = 1;
    }
    for (; i < 4; i++) {
        LGT_Enable(game->boy_lgt[i]);
    }
}

/*
================
game_GetBoyPos

Returns the place of ball boy 0
================
*/
MagVec game_GetBoyPos(Game *game)
{
    MagVec pos;

    pos = boy_pos[game->is_singles][game->cort.type][0];

    return pos;
}

/*
================
game_GetBoy3Pos

Returns the place of ball boy 2
================
*/
MagVec game_GetBoy3Pos(Game *game)
{
    MagVec pos;

    pos = boy3_pos[game->is_singles][game->cort.type];

    return pos;
}

/*
================
game_DrwBoy1

Ball boys 0 and 1 run off to fetch the ball: when it bounces for the second time between the service lines, and not within
4.115 m to the side of the boy in that half
================
*/
void game_DrwBoy1(Game *game)
{
    RwFrame *frame;
    MagMtx *mtx;
    MagMtx tmp_mtx;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    RhSkinAnimSkin *skin;
    PLYR *plyr;
    MagVec v;
    MagVec tmp;
    MagVec *cur_p;
    MagVec tmp1;
    MagVec tmp2;    // unused as well
    float scale;
    float cur;
    float rot;
    float speed;
    int i;
    int j;    // unused as well
    int t;    // unused as well
    static float weight[2];
    static float rot_cur[2];
    static float rot_delta[2];
    static int sw[2];
    static int flg_blend[2];
    static int flg_init[2];
    static int flg_end[2];

    speed = 1.6f;

    game->is_boy_move = 1;

    if (game->game_mode == 0) {
        game->is_boy_move = 0;
    } else if (game->ball.bound_cnt < 2 || game->phase != 31) {
        game->is_boy_move = 0;
    } else if (fabsf(game->ball.drop2_p.z) >= 6.4f) {
        game->is_boy_move = 0;
    } else {
        for (i = 0; i < 2; i++) {
            if (game->ball.drop2_p.z * boy_pos[game->is_singles][game->cort.type][i].z > 0.0f) {
                if (fabsf(boy_pos[game->is_singles][game->cort.type][i].x - game->ball.drop2_p.x) < 4.115f) {
                    game->is_boy_move = 0;
                }
            }
        }
    }

    if (!game->is_boy_move) {
        for (i = 0; i < 2; i++) {
            skin = game->boy_skin[i];
            if (skin) {
                if (RhSkinAnimIsPlaying(skin) && !game->is_boy2_move) {
                    RhSkinAnimStopAllAnims(skin);
                }
            }
        }
        return;
    }

    LGT_DisableAll();
    for (i = 0; i < 2; i++) {
        plyr = &game->plyr[i];
        tmp = boy_pos[game->is_singles][game->cort.type][i];
        tmp.y = 0.0f;
        skin = game->boy_skin[i];
        if (!skin) {
            continue;
        }
        frame = RpAtomicGetFrame(skin->atomic);
        if (!(game->pause_mode & 1)) {
            if (game->ball.bound_cnt != game->ball.pre_bound_cnt && game->ball.bound_cnt == 2) {
                RhSkinAnimStopAllAnims(skin);
                RhSkinAnimDirectStartAnim(skin, "m209", 0.0f, 3000.0f, speed, 1.0f, 0, 1);
                flg_blend[i] = 1;
                flg_init[i] = 1;
                flg_end[i] = 0;
                sw[i] = 0;
                rot_delta[i] = 0.0f;
                rot_cur[i] = 0.0f;
            } else {
                cur = RhSkinAnimGetCurrentAnimFrame(skin);
                if (flg_blend[i] == 0) {
                    weight[i] += 0.1;
                    if (weight[i] <= 1.0f) {
                        rhSkinAnimChangeWeight(skin, "m209", 1.0f - weight[i]);
                        rhSkinAnimChangeWeight(skin, "m020a", weight[i] + 0.0f);
                    } else {
                        if (flg_end[i] == 0) {
                            flg_end[i] = 1;
                        }
                    }
                }
                if (flg_end[i] == 1) {
                    RhSkinAnimStopAnim(skin, "m209");
                    flg_end[i] = 2;
                }
                if (!RhSkinAnimIsPlaying(skin)) {
                    RhSkinAnimStopAllAnims(skin);
                    if (sw[i] == 0) {
                        RhSkinAnimDirectStartAnim(skin, "m020b", 0.0f, 1000.0f, speed, 1.0f, 0, 1);
                        sw[i] = 1;
                    } else {
                        sw[i] = 0;
                        RhSkinAnimDirectStartAnim(skin, "m020a", 0.0f, 1000.0f, speed, 1.0f, 0, 1);
                    }
                    flg_init[i] = 1;
                    cur_p = RaAtomicGetPos(skin->atomic);
                    Rwutl_LocalTransform(&tmp, cur_p);
                }
                if (cur >= 55.0f) {
                    if (flg_blend[i]) {
                        rhSkinAnimTransAnim(skin, "m020a", 0.0f, 1000.0f, speed, 0.0f, 0, 1);
                        weight[i] = 0.0f;
                        flg_blend[i] = 0;
                        flg_init[i] = 1;
                        cur_p = RaAtomicGetPos(skin->atomic);
                        Rwutl_LocalTransform(&tmp, cur_p);
                    }
                }
            }

            RhSkinAnimAddTime(skin, 1000.0f / 50.0f);
        }
        if (game->ball.drop2_p.z * boy_pos[game->is_singles][game->cort.type][i].z > 0.0f) {
            SET_VECTOR(&tmp1, 1.0f, 0.0f, 0.0f);
            // BUG: without a prototype, the result is taken for an int. Nothing uses rot_cur, so it doesn't show
            rot = game_AnimGetRotation(game, 0, &tmp1, &game->ball.drop2_p);
            rot_delta[i] = rot / 10.0f;
            if (rot_cur[i] < fabsf(rot)) {
                rot_cur[i] += rot_delta[i];
            }
        } else {
            rot_delta[i] = 0.0f;
            rot_cur[i] += rot_delta[i];
            rot_cur[i] = 0.0f;
        }

        if (flg_init[i]) {
            if (frame) {
                mtx = RwFrameGetMatrix(frame);
                if (mtx) {
                    Magmtx_InitMatrix(mtx);
                    UTL_WorldTranslate(mtx);
                    Magmtx_Translate(mtx, &tmp);
                    // BUG: without a prototype, the angle goes as an int in $a1. Magmtx_RotateY expects a float in $f12
                    // and turns by whatever is there
                    if (boy_pos[game->is_singles][game->cort.type][i].x > 0.0f) {
                        Magmtx_RotateY(mtx, 270);
                    } else {
                        Magmtx_RotateY(mtx, 90);
                    }
                    scale = 1.0f;
                    SET_VECTOR(&v, scale, scale, scale);
                    Magmtx_ScaleV(mtx, &v);
                }

                if (!(game->pause_mode & 1)) {
                    // nothing under this test in the release; 2001, line 773: the same
                }

                RwMatrixUpdate(mtx);
                RwFrameUpdateObjects(frame);
            }
            flg_init[i] = 0;
        }

        if (frame) {
            mtx = RwFrameGetMatrix(frame);
            if (mtx) {
                if (!UTL_IsInScreen(&tmp, 2.0f, 0.7f)) {
                    continue;
                }
                *mtx = *RwFrameGetMatrix(RpAtomicGetFrame(skin->atomic));
                RwMatrixUpdate(mtx);
                RwFrameUpdateObjects(frame);
                RpAtomicRender(skin->atomic);
            }
        }
    }
    LGT_DisableAll();
}

/*
================
game_DrwBoy2

Ball boy 0 in the emotion phase, for camera 107
================
*/
void game_DrwBoy2(Game *game)
{
    RwFrame *frame;
    MagMtx *mtx;
    MagMtx tmp_mtx;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    RhSkinAnimSkin *skin;
    PLYR *plyr;    // unused as well
    MagVec v;
    MagVec tmp;
    MagVec *cur_p;    // unused as well
    MagVec tmp1;    // unused as well
    MagVec tmp2;    // unused as well
    float scale;
    float cur;    // unused as well
    float rot;    // unused as well
    float speed;
    int i;
    int j;    // unused as well
    int t;    // unused as well
    static int flg_init[2];
    static int flg_end[2];

    speed = 1.8f;

    i = 0;
    skin = game->boy_skin[i];
    if (!skin) {
        return;
    }

    game->is_boy2_move = 1;

    if (game->phase != 33 || game->cur_calg->alg_no != 107) {
        game->is_boy2_move = 0;
    }

    if (!game->is_boy2_move) {
        if (RhSkinAnimIsPlaying(skin) && !game->is_boy_move) {
            RhSkinAnimStopAllAnims(skin);
        }
        return;
    }

    LGT_DisableAll();

    tmp = boy_pos[game->is_singles][game->cort.type][i];
    tmp.y = 0.0f;
    frame = RpAtomicGetFrame(skin->atomic);
    if (game->cur_calg->timer == 2) {
        RhSkinAnimStopAllAnims(skin);
        RhSkinAnimDirectStartAnim(skin, "m207c", 0.0f, 1000.0f, 1.8f, 1.0f, 0, 1);
        RhSkinAnimAddTime(skin, 1000.0f / 50.0f);
        flg_init[i] = 1;
    }
    if (flg_init[i]) {
        if (frame) {
            mtx = RwFrameGetMatrix(frame);
            if (mtx) {
                Magmtx_InitMatrix(mtx);
                UTL_WorldTranslate(mtx);
                Magmtx_Translate(mtx, &tmp);
                // BUG: without a prototype, 0.0 goes as a double in $a1. Magmtx_RotateY turns by whatever is in $f12
                Magmtx_RotateY(mtx, 0.0);
                scale = 1.0f;
                SET_VECTOR(&v, scale, scale, scale);
                Magmtx_ScaleV(mtx, &v);
            }
            RwMatrixUpdate(mtx);
            RwFrameUpdateObjects(frame);
        }
        flg_init[i] = 0;
    }

    if (frame) {
        mtx = RwFrameGetMatrix(frame);
        if (mtx) {
            if (UTL_IsInScreen(&tmp, 2.0f, 0.7f)) {
                *mtx = *RwFrameGetMatrix(RpAtomicGetFrame(skin->atomic));
                RwMatrixUpdate(mtx);
                RwFrameUpdateObjects(frame);
                RpAtomicRender(skin->atomic);
            }
        }
    }
    LGT_DisableAll();
}

/*
================
game_DrwBoy3

Ball boy 2 in the emotion phase, for cameras 105 and 106
================
*/
void game_DrwBoy3(Game *game)
{
    RwFrame *frame;
    MagMtx *mtx;
    MagMtx tmp_mtx;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    RhSkinAnimSkin *skin;
    PLYR *plyr;    // unused as well
    MagVec v;
    MagVec tmp;
    MagVec *cur_p;    // unused as well
    MagVec tmp1;    // unused as well
    MagVec tmp2;    // unused as well
    float scale;
    float cur;    // unused as well
    float rot;    // unused as well
    float speed;
    int i;
    int j;    // unused as well
    int t;    // unused as well
    static int flg_init[2];
    static int flg_end[2];

    speed = 1.8f;

    game->is_boy3_move = 1;
    i = 2;
    skin = game->boy_skin[i];
    if (!skin) {
        return;
    }
    if (game->phase != 33) {
        game->is_boy3_move = 0;
    }

    if (game->cur_calg->alg_no != 105 && game->cur_calg->alg_no != 106) {
        game->is_boy3_move = 0;
    }

    if (!game->is_boy3_move) {
        if (RhSkinAnimIsPlaying(skin)) {
            RhSkinAnimStopAllAnims(skin);
        }
        return;
    }

    LGT_DisableAll();
    tmp = boy3_pos[game->is_singles][game->cort.type];
    SET_VECTOR(&tmp, boy3_pos[game->is_singles][game->cort.type].x, 0.0f,
            boy3_pos[game->is_singles][game->cort.type].z);
    if (skin) {
        frame = RpAtomicGetFrame(skin->atomic);
        if (game->cur_calg->timer == 2) {
            flg_init[i] = 1;
        }
        if (flg_init[i]) {
            if (frame) {
                mtx = RwFrameGetMatrix(frame);
                if (mtx) {
                    Magmtx_InitMatrix(mtx);
                    UTL_WorldTranslate(mtx);
                    Magmtx_Translate(mtx, &tmp);
                    // BUG: Magmtx_RotateY turns by whatever is in $f12, as in game_DrwBoy2
                    if (game->cur_calg->alg_no == 106) {
                        if (game->cort.type == 1) {
                            Magmtx_RotateY(mtx, 60);
                        } else {
                            Magmtx_RotateY(mtx, 310);
                        }
                    } else {
                        Magmtx_RotateY(mtx, 0.0);
                    }
                    scale = 1.0f;
                    SET_VECTOR(&v, scale, scale, scale);
                    Magmtx_ScaleV(mtx, &v);
                }
                RwMatrixUpdate(mtx);
                RwFrameUpdateObjects(frame);
            }
            flg_init[i] = 0;
        }

        if (frame) {
            mtx = RwFrameGetMatrix(frame);
            if (mtx) {
                if (!UTL_IsInScreen(&tmp, 2.0f, 0.7f)) {
                    // nothing under this test in the release
                } else {
                    *mtx = *RwFrameGetMatrix(RpAtomicGetFrame(skin->atomic));
                    RwMatrixUpdate(mtx);
                    RwFrameUpdateObjects(frame);
                    RpAtomicRender(skin->atomic);
                }
            }
        }
    }
    LGT_DisableAll();
}

/*
================
game_DrwBoy
================
*/
void game_DrwBoy(Game *game)
{
    if (game->cort.type == 10 || game->cort.type == 11 || game->cort.type == 12) {
        return;
    }

    game_DrwBoy1(game);
    game_DrwBoy2(game);
    game_DrwBoy3(game);
}

/*
================
game_DrwBallForBallBoy

game_DrwBall for the ball that a ball boy has: only for cameras 105 to 107. It has lights of its own, darker ones on courts
4 and 5
================
*/
void game_DrwBallForBallBoy(Game *game, MagVec *ball_p, MagVec *ball_r, int alpha, float k)
{
    RpClump *clump;
    RwFrame *frame;
    MagMtx *mtx;
    MagVec p3d;
    float s;    // only set
    int lod;

    if (game->cort.type == 10 || game->cort.type == 11 || game->cort.type == 12) {
        return;
    }

    if (game->cur_calg->alg_no != 107 && game->cur_calg->alg_no != 105 && game->cur_calg->alg_no != 106) {
        return;
    }
    UTL_TransRWCoord(&p3d, ball_p);
    if (p3d.z < -0.01f) {
        return;
    }

    s = UTL_GetCamScale(p3d.z) * 0.0325f * 2.0f;
    lod = 1;
    if (alpha < 255) {
        clump = game->ball_blur_clump;
    } else {
        clump = game->ball_clump[lod];
    }
    frame = RpClumpGetFrame(clump);
    if (frame) {
        mtx = RwFrameGetMatrix(frame);
        if (mtx) {
            Magmtx_InitMatrix(mtx);
            UTL_WorldTranslate(mtx);
            Magmtx_Translate(mtx, ball_p);

            Magmtx_RotateZXY(mtx, ball_r);
            // BUG: without a prototype, 1.265 goes as a double in $a1. Magmtx_Scale scales by whatever is in $f12
            Magmtx_Scale(mtx, 1.1f * 1.15f);
            if ((game->cort.type == 5 || game->cort.type == 4) && game->cur_calg->alg_no != 107) {
                LGT_SetColor(game->ball_lgt_emotion[0], 0.5f / 3.0f, 0.5f / 3.0f, 0.5f / 3.0f);
                LGT_SetColor(game->ball_lgt_emotion[1], 0.7f / 3.0f, 0.7f / 3.0f, 0.7f / 3.0f);
                LGT_SetColor(game->ball_lgt_emotion[2], 0.7f / 3.0f, 0.7f / 3.0f, 0.7f / 3.0f);
            } else {
                LGT_SetColor(game->ball_lgt_emotion[0], 0.5f, 0.5f, 0.5f);
                LGT_SetColor(game->ball_lgt_emotion[1], 0.7f, 0.7f, 0.7f);
                LGT_SetColor(game->ball_lgt_emotion[2], 0.7f, 0.7f, 0.7f);
            }

            LGT_Enable(game->ball_lgt_emotion[0]);
            LGT_Enable(game->ball_lgt_emotion[1]);
            LGT_Enable(game->ball_lgt_emotion[2]);
            Magmtx_Scale(mtx, k * 1.15f);
            if (game->phase != 32) {
                // the ball is flat one frame before and after a bounce
                if (ABS(game->ball.time - game->ball.drop_time) == 1) {
                    SET_VECTOR(&p3d, 1.0f, 0.7f, 1.0f);
                    Magmtx_ScaleV(mtx, &p3d);
                } else if (game->ball.pre_bound_cnt != game->ball.bound_cnt) {
                    SET_VECTOR(&p3d, 1.0f, 0.5f, 1.0f);
                    Magmtx_ScaleV(mtx, &p3d);
                }
            }
            RwMatrixUpdate(mtx);
            RwFrameUpdateObjects(frame);
            UTL_ChangeAlpha(clump, alpha);
            RpClumpRender(clump);

            LGT_DisableAll();
        }
    }
}

/*
================
game_GetJudgeNum
================
*/
int game_GetJudgeNum(int type)
{
    return judge_num[type];
}
