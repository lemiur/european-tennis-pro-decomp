// game_col.c -- the colour mode: ball machine, coloured balls, and goals of the same colours on the far court
//
// It stands in the place of Hard Hitter 2's shooting mode, and was made from it: the layouts and the ranking still have the names
// shooting_... Ten stages with one to five goals. The ball machine throws balls in the colours of the stage's goals. A ball that
// the player hits into the goal of its own colour gives 100 points and one more ball. After in_ball goals the stage is done. The
// game is over when no balls are left (odd_ball) and none is on its way.
//
// lwco->rno[0] is the step: 0 to 2 play, 3 the stage is done, 4 no balls are left, 5 all stages are done.

#include "common.h"

static void game_ColorCollisionTgt(Game *game);
static void game_ColorShot(Game *game);
static int game_ColorGetDispBallNum(Game *game);
static void game_ColorDrwGoal(Game *game);
static void game_ColorDrwTgtShadow(Game *game);

static LocalWork_Color localwork_color;
static LocalWork_Color *lwco = &localwork_color;

/*
================
game_InitColorModeWork
================
*/
void game_InitColorModeWork(Game *game)
{
    int i;

    memset(&localwork_color, 0, sizeof(localwork_color));

    lwco->stage = 0;

    lwco->odd_ball = 10;

    Mem_SetType2(47);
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

    game->cort.type = 11;
    for (i = 0; i < game->plyr_num; i++) {
        game->plyr[i].save.face = game->plyr[i].chara_no;
    }
    game->mini_score = 0;

    lwco->goal_alpha = 0;
    lwco->ball_wait = 1;

    Mem_ReturnType2();
}

// the last one ends the list
GameMenuSpriteData sh_sprdata[] = {
    { 1, "sh_bg01", NULL, 1 },
    { 1, "sh_bg02", NULL, 1 },
    { 1, "sh_bg03", NULL, 1 },
    { 1, "sh_bg04", NULL, 1 },
    { 4, "sh_sp01", NULL, 1 },
    { 4, "sh_sp02", NULL, 1 },
    { 1, "goal0", NULL, 1 },
    { 1, "goal1", NULL, 1 },
    { 1, "goal2", NULL, 1 },
    { 1, "goal3", NULL, 1 },
    { 1, "goal4", NULL, 1 },
    { -1, "", NULL, 1 }
};

/*
================
game_ReadShMrgFile

Loads the file with the pictures and layouts of this mode
================
*/
void game_ReadShMrgFile(void)
{
    Cdrom_ReadMrgFile(game_GetDirFileName2("color.mrg"), 0x100000);

    game_SetMrgfileAddress(Cdrom_GetMrgFileTopAdr());
}

/*
================
game_SetShSprite

Takes the layouts, the pictures and the goals from the loaded file, one goal for each of the five colours
================
*/
void game_SetShSprite(Game *game)
{
    MagCol col = { 0 };

    col.alpha = 255;

    game_SetupSprite(sh_sprdata);
    game->shooting_title_gid = Layout_SetData(Cdrom_GetMrgFileAdr("st_lay.lbn"), "sh_lay0");
    Layout_SetDispGroup(game->shooting_title_gid);
    game->shooting_game_gid = Layout_SetData(Cdrom_GetMrgFileAdr("sg_lay.lbn"), "sg_lay0");
    Layout_SetUndispGroup(game->shooting_game_gid);
    game->shooting_result_gid = Layout_SetData(Cdrom_GetMrgFileAdr("sr_lay.lbn"), "sr_lay0");
    Layout_SetUndispGroup(game->shooting_result_gid);
    game->shooting_allclear_gid = Layout_SetData(Cdrom_GetMrgFileAdr("sc_lay.lbn"), "sc_lay0");
    Layout_SetUndispGroup(game->shooting_allclear_gid);

    game->goal[0] = UTL_ReadClump("cdrom0:/menu/goal0.dff");
    game->goal[1] = UTL_ReadClump("cdrom0:/menu/goal1.dff");
    game->goal[2] = UTL_ReadClump("cdrom0:/menu/goal2.dff");
    game->goal[3] = UTL_ReadClump("cdrom0:/menu/goal3.dff");
    game->goal[4] = UTL_ReadClump("cdrom0:/menu/goal4.dff");
    game->goal_shadow = UTL_ReadClump("cdrom0:/menu/goal0.dff");
    UTL_ChangeColor(game->goal_shadow, &col);

    Cdrom_ReleaseMrgFile();
    game_ColorInitLight(game);

    game_InitLobster(game);
}

/*
================
game_DispShSprite

The balls left, the stage and the score, and the messages for the start of a stage and the end of the game
================
*/
void game_DispShSprite(Game *game)
{
    static char *ssc[10] = { "ssc_0", "ssc_1", "ssc_2", "ssc_3", "ssc_4", "ssc_5", "ssc_6", "ssc_7", "ssc_8", "ssc_9" };
    static char *s_[10] = { "s_0", "s_1", "s_2", "s_3", "s_4", "s_5", "s_6", "s_7", "s_8", "s_9" };
    static char *s_num[10] =
            { "s_num0", "s_num1", "s_num2", "s_num3", "s_num4", "s_num5", "s_num6", "s_num7", "s_num8", "s_num9" };
    static char *r_[10] = { "r_0", "r_1", "r_2", "r_3", "r_4", "r_5", "r_6", "r_7", "r_8", "r_9" };
    int i;
    LayObj *parent;
    LayObj *obj;
    int tmp;
    int tmp2;
    char str[128];    // unused in the original as well: the debug info lists it and the stack frame has room for it

    if (!lwco->allclear) {
        Layout_SetDispGroup(game->shooting_game_gid);
    }
    Layout_GetLayObj_NN("sg_lay0", "sg_lay1", 0)->disp = 0;
    Layout_GetLayObj("sg_lay0", 2)->disp = 0;
    Layout_GetLayObj("sg_lay0", 3)->disp = 0;

    tmp = lwco->odd_ball;
    parent = Layout_GetLayObj_NN("sg_lay0", "sg_lay3", 0);
    obj = Layout_GetLayObj_P(parent, 1);
    Layout_ChangeLayout_Parts(obj, r_[tmp / 10]);
    obj->disp = tmp / 10 != 0;
    obj = Layout_GetLayObj_P(parent, 2);
    Layout_ChangeLayout_Parts(obj, r_[tmp % 10]);
    obj->disp = 1;

    tmp = lwco->stage + 1;
    parent = Layout_GetLayObj_NN("sg_lay0", "sg_lay5", 0);
    obj = Layout_GetLayObj_P(parent, 1);
    Layout_ChangeLayout_Parts(obj, r_[tmp / 10]);
    obj->disp = tmp / 10 != 0;
    obj = Layout_GetLayObj_P(parent, 2);
    Layout_ChangeLayout_Parts(obj, r_[tmp % 10]);
    obj->disp = 1;

    parent = Layout_GetLayObj_NN("sg_lay0", "sg_lay4", 0);
    tmp = lwco->score;
    tmp2 = 10000;
    for (i = 0; i < 5; i++) {
        obj = Layout_GetLayObj_P(parent, i + 1);
        Layout_ChangeLayout_Parts(obj, ssc[tmp / tmp2 % 10]);
        if (i < 4 && tmp2 > lwco->score) {
            obj->disp = tmp / tmp2 % 10 != 0;
        } else {
            obj->disp = 1;
        }
        tmp %= tmp2;
        tmp2 /= 10;
    }

    parent = Layout_GetLayObj_NN("sg_lay0", "sg_lay1", 0);
    if (lwco->stage_disp) {
        parent->disp = 1;
        tmp = lwco->stage + 1;
        obj = Layout_GetLayObj_P(parent, 1);
        Layout_ChangeLayout_Parts(obj, s_[tmp / 10]);
        obj->disp = 1;
        obj = Layout_GetLayObj_P(parent, 2);
        Layout_ChangeLayout_Parts(obj, s_[tmp % 10]);
        obj->disp = 1;
    } else {
        parent->disp = 0;
    }

    parent = Layout_GetLayObj("sg_lay0", 3);
    if (lwco->gameover_disp) {
        parent->disp = 1;
    } else {
        parent->disp = 0;
    }
}

/*
================
game_ColorDeleteSprite
================
*/
void game_ColorDeleteSprite(Game *game)
{
    int i;

    game_EraseSprite(sh_sprdata);
    Layout_TermData();

    for (i = 0; i < 6; i++) {
        if (game->goal[i]) {
            Rwutl_ClumpDestroy(game->goal[i]);
            game->goal[i] = NULL;
        }
    }
    if (game->goal_shadow) {
        Rwutl_ClumpDestroy(game->goal_shadow);
        game->goal_shadow = NULL;
    }

    game_TermLobster(game);
}

/*
================
game_ColorExec

One frame of the game. req_count counts the frames to the next ball: that comes four frames after the player's shot, or after
a ball that he has missed is dead. The ball flies from the far end towards the player, and its path is worked out in advance.
The balls that the player has hit go on in hit_ball
================
*/
void game_ColorExec(Game *game)
{
    static float bvz;
    BALL *ball;
    BALL *hb;
    PLYR *plyr;
    int i;
    int cnt;
    Tsk *tsk;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int req;
    static MagVec fv = { -0.02f, 0.146f, 0.25f };
    static MagVec fp = { 1.95f, 0.88f, -12.0f };

    Mem_SetType2(47);

    switch (lwco->rno[0]) {
    case 0:
        game->ball.stat = 5;

        lwco->rno[0]++;
        // fall through
    case 1:
        lwco->rno[0]++;
        // fall through
    case 2:
        if (lwco->stage_disp) {
            if (--lwco->stage_disp_count < 0) {
                lwco->stage_disp = 0;
            }
        }
        game->trng_tamadashi = 1;

        game_ColorCollisionTgt(game);

        req = 0;

        if (bvz > 0.0f && game->ball.v.z < 0.0f) {
            game_ColorShot(game);
            lwco->req_count = 4;
        }
        bvz = game->ball.v.z;

        for (i = cnt = 0; i < 8; i++) {
            hb = &game->hit_ball[i];
            if (hb->time >= 0) {
                if (hb->stat == 5) {
                    hb->time = -1;
                } else if (hb->stat == 3) {
                    hb->stat = 4;
                } else {
                    BALL_Move(hb, 0.0f, 1, &game->cort);

                    if (hb->bound_cnt > hb->pre_bound_cnt) {
                        game_SndPlayBound(game, hb);
                        if (hb->bound_cnt >= 3) {
                            hb->stat = 5;
                        }
                    }
                }
                cnt++;
            }
        }

        lwco->req_count--;
        if (lwco->req_count <= 0) {
            if (lwco->odd_ball > 0) {
                lwco->ball_wait = 0;
                req = 1;
                lwco->odd_ball--;
                lwco->req_count = 600;
                game_PlaySe(4001);
            } else {
                lwco->req_count = 0;
            }
        }

        ball = &game->ball;
        if (req) {
            plyr = game->plyr;

            ball->p = fp;
            ball->pp = ball->p;
            ball->v = fv;

            {
                static int cntcnt = 0;    // three heights in turn

                switch (cntcnt) {
                case 0:
                    Magvec_VectorRotateX(&ball->v, &ball->v, 0.0f);
                    break;
                case 1:
                    Magvec_VectorRotateX(&ball->v, &ball->v, -5.0f);
                    break;
                case 2:
                    Magvec_VectorRotateX(&ball->v, &ball->v, -10.0f);
                    break;
                }
                cntcnt++;
                if (cntcnt >= 3) {
                    cntcnt = 0;
                }
            }

            SET_VECTOR(&ball->axis, 1.0f, 0.0f, 0.0f);
            ball->rs = 0.0f;
            BALL_InitShot(ball);
            ball->time = 0;
            ball->bound_in = 0;
            ball->let = 0;
            ball->slip = 0;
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

            ball->color = lwco->target[RANDOM() % lwco->goal_count].color;

            game_PlaySe(4002);
        }

        if (lwco->pre_stat == 4) {
            if (ball->stat == 5) {
                lwco->req_count = 4;
            }
        }
        lwco->pre_stat = ball->stat;

        if (!game_ColorGetDispBallNum(game)) {
            if (lwco->odd_ball <= 0) {
                lwco->odd_ball = 0;
                lwco->gameover = 1;
            }
        }

        if (lwco->stageclear) {
            lwco->rno[0] = 3;
        }
        if (lwco->gameover) {
            lwco->rno[0] = 4;
        }
        if (lwco->allclear) {
            lwco->rno[0] = 5;
        }

        if (lwco->ball_wait) {    // out of sight
            ball = &game->ball;
            ball->p.x = -20.0f;
            ball->p.y = ball->p.z = 0.0f;
        }
        break;
    case 3:
        for (i = cnt = 0; i < 8; i++) {
            hb = &game->hit_ball[i];
            if (hb->time >= 0) {
                if (hb->stat == 5) {
                    hb->time = -1;
                } else if (hb->stat == 3) {
                    hb->stat = 4;
                } else {
                    BALL_Move(hb, 0.0f, 1, &game->cort);

                    if (hb->bound_cnt > hb->pre_bound_cnt) {
                        game_SndPlayBound(game, hb);
                        if (hb->bound_cnt >= 3) {
                            hb->stat = 5;
                        }
                    }
                }
                cnt++;
            }
        }

        if (lwco->cnt[0]++ > 60) {
            if (!game_ColorGetDispBallNum(game)) {
                lwco->stage++;
                game_InitColorLevel(game);
                lwco->ball_wait = 1;
                lwco->stageclear = 0;
                lwco->cnt[0] = 0;
                lwco->rno[0] = 2;

                lwco->req_count = 120;
                lwco->pre_stat = 5;
            }
        }
        break;
    case 4:
        lwco->gameover_disp = 1;
        game->mini_score = lwco->score;
        game->next_phase = 33;
        game->phase_after_replay = 39;
        game->shooting_result = 0;
        break;
    case 5:
        lwco->gameover_disp = 0;
        game->mini_score = lwco->score;
        game->next_phase = 33;
        game->phase_after_replay = 37;
        game->shooting_result = 1;
        break;
    case 7:
        break;
    }

    Mem_ReturnType2();
}

/*
================
game_ColorNextScreen

What follows the last ball: the picture for all stages done, or the ranking
================
*/
void game_ColorNextScreen(Game *game)
{
    Layout_SetUndispGroup(game->shooting_game_gid);

    if (lwco->allclear) {
        Layout_SetDispGroup(game->shooting_allclear_gid);
    } else {
        Layout_SetDispGroup(game->shooting_result_gid);
    }
}

/*
================
game_ColorInitLight
================
*/
void game_ColorInitLight(Game *game)
{
    LGT_SetDir(game->mini_game_lgt[1], -0.0f, -0.5f, -1.0f);
    LGT_SetDir(game->mini_game_lgt[2], -1.0f, -0.2f, 0.1f);

    LGT_SetColor(game->mini_game_lgt[0], 0.2f, 0.0f, 0.0f);
    LGT_SetColor(game->mini_game_lgt[1], 0.5f, 0.1f, 0.1f);

    LGT_SetColor(game->mini_game_lgt[2], 1.0f, 1.0f, 1.0f);
}

/*
================
game_DispScoreParts

The points for each ball in a goal, which rise from the goal
================
*/
void game_DispScoreParts(Game *game)
{
    int i;
    SprInfo *spr;
    static char *name[10] =
            { "dummy", "p_100", "p_200", "p_300", "p_400", "p_500", "p_600", "p_700", "p_800", "p_900" };

    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *) rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDINVSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *) FALSE);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *) FALSE);

    for (i = 0; i < 5; i++) {
        if (lwco->sparts[i].active) {
            spr = Spr_GetSprInfoByName(name[lwco->sparts[i].type]);
            if (spr) {
                spr->col.red = 255;
                spr->col.green = 255;
                spr->col.blue = 255;
                Spr_NormSpr(spr, lwco->sparts[i].pos.x, lwco->sparts[i].pos.y, 0.0f, 255);
            }

            lwco->sparts[i].pos.y -= 0.5f;
            if (lwco->sparts[i].cnt++ > 30) {
                lwco->sparts[i].active = 0;
            }
        }
    }
}

/*
================
game_ColorDrw
================
*/
void game_ColorDrw(Game *game)
{
    game_ColorDrwGoal(game);
    game_ColorDrwTgtShadow(game);
    game_DispLobster(game);

    game_DispShSprite(game);
    game_DispScoreParts(game);
}

/*
================
game_ColorDispRankingTsk

The five best scores, and the player's own as a sixth line if it isn't one of them. work[0] is its place, or -1; that line
blinks
================
*/
void game_ColorDispRankingTsk(Tsk *tsk)
{
    Game *game;
    static char str[16];
    static char numstr[16];
    int s;
    int i;
    int j;
    int n;
    int alpha;
    static int my_rank;
    GameMGRanking *p;
    LayObj *obj;
    LayObj *obj2;
    LayObj *parent;

    game = tsk->ptr;
    parent = Layout_GetLayObj("sr_lay0", -1);

    if (tsk->stat == -1 || tsk->stat == -2) {
        parent->disp = 0;
        TSK_DelSelf(tsk);
        return;
    }

    Mem_SetType2(47);
    if (tsk->stat == 0) {
        Layout_SetUndispGroup(game->shooting_title_gid);
        Layout_SetUndispGroup(game->shooting_game_gid);
        Layout_SetUndispGroup(game->shooting_allclear_gid);
        Layout_SetDispGroup(game->shooting_result_gid);

        Layout_UndispAll();
        Layout_SetDispLayout(parent);
        p = &game->shooting_ranking;
        strcpy(numstr, "sc_0");
        my_rank = (int) tsk->work[0];
        if (my_rank < 0) {
            n = 6;
        } else {
            Layout_GetLayObj_NN("sr_lay0", "sr_lay7", 0)->disp = 0;
            n = 5;
        }
        for (i = 0; i < n; i++) {
            if (i < 5) {
                s = MAX(0, p->score[i]);
            } else {
                s = game->mini_score;
            }
            strcpy(str, "sr_lay2");
            str[6] = '2' + i;
            obj = Layout_GetLayObj_NN("sr_lay0", str, 0);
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
        strcpy(str, "sr_lay2");
        if (my_rank == -1) {
            str[6] = '7';    // the line below the five
        } else {
            str[6] = '2' + my_rank;
        }
        obj = Layout_GetLayObj_NN("sr_lay0", str, 0);
        alpha = game_CalcBlink(game);
        for (j = 0; j < 7; j++) {
            Layout_GetLayObj_P(obj, j)->col.alpha = alpha;
        }
    }

    Mem_ReturnType2();
}

/*
================
game_InitColorLevel

Sets up the goals of the current stage
================
*/
void game_InitColorLevel(Game *game)
{
    // the balls that have to go in
    static int in_ball_dat[10] = { 4, 5, 6, 6, 8, 10, 10, 12, 10, 10 };
    // place, scale and colour (0 yellow, 1 red, 2 blue, 3 green, 4 violet, as in game_DrwBall); -1 ends the list
    static Color_GoalData dat[10][6] = {
        {
            { 0.0f, 0.0f, -10.8f, 0.3f, 0 },
            { 0.0f, 0.0f, 0.0f, 0.0f, -1 }
        },
        {
            { -2.5f, 0.0f, -10.8f, 0.3f, 0 },
            { 2.5f, 0.0f, -10.8f, 0.3f, 1 },
            { 0.0f, 0.0f, 0.0f, 0.0f, -1 }
        },
        {
            { -5.0f, 0.0f, -10.8f, 0.3f, 0 },
            { 5.0f, 0.0f, -10.8f, 0.3f, 1 },
            { 0.0f, 0.0f, 0.0f, 0.0f, -1 }
        },
        {
            { -4.0f, 0.0f, -10.8f, 0.25f, 0 },
            { 0.0f, 0.0f, -10.8f, 0.25f, 1 },
            { 4.0f, 0.0f, -10.8f, 0.25f, 2 },
            { 0.0f, 0.0f, 0.0f, 0.0f, -1 }
        },
        {
            { -4.0f, 0.0f, -10.8f, 0.2f, 3 },
            { 0.0f, 0.0f, -10.8f, 0.2f, 0 },
            { 4.0f, 0.0f, -10.8f, 0.2f, 1 },
            { 0.0f, 0.0f, 0.0f, 0.0f, -1 }
        },
        {
            { -4.0f, 0.0f, -10.8f, 0.2f, 0 },
            { 0.0f, 0.0f, -5.0f, 0.175f, 3 },
            { 4.0f, 0.0f, -10.8f, 0.2f, 2 },
            { 0.0f, 0.0f, 0.0f, 0.0f, -1 }
        },
        {
            { -4.5f, 0.0f, -7.8f, 0.2f, 2 },
            { 0.0f, 0.0f, -5.0f, 0.15f, 4 },
            { 4.5f, 0.0f, -7.8f, 0.2f, 1 },
            { 0.0f, 0.0f, 0.0f, 0.0f, -1 }
        },
        {
            { -4.0f, 0.0f, -10.8f, 0.175f, 0 },
            { -1.5f, 0.0f, -10.8f, 0.175f, 2 },
            { 1.5f, 0.0f, -10.8f, 0.175f, 3 },
            { 4.0f, 0.0f, -10.8f, 0.175f, 1 },
            { 0.0f, 0.0f, 0.0f, 0.0f, -1 }
        },
        {
            { -4.0f, 0.0f, -6.0f, 0.15f, 0 },
            { -2.0f, 0.0f, -10.8f, 0.15f, 2 },
            { 2.0f, 0.0f, -10.8f, 0.15f, 3 },
            { 4.0f, 0.0f, -6.0f, 0.15f, 1 },
            { 0.0f, 0.0f, 0.0f, 0.0f, -1 }
        },
        {
            { -4.0f, 0.0f, -10.8f, 0.15f, 0 },
            { -2.0f, 0.0f, -10.8f, 0.15f, 1 },
            { 0.0f, 0.0f, -10.8f, 0.15f, 2 },
            { 2.0f, 0.0f, -10.8f, 0.15f, 3 },
            { 4.0f, 0.0f, -10.8f, 0.15f, 4 },
            { 0.0f, 0.0f, 0.0f, 0.0f, -1 }
        }
    };
    int i;
    int max;
    int stage;
    Color_Goal *tar;

    stage = lwco->stage;

    for (i = 0; i < 5; i++) {
        tar = &lwco->target[i];
        tar->active = 0;
        tar->pos.x = 0.0f;
        tar->pos.y = 0.0f;
        tar->pos.z = 0.0f;
        tar->ang.x = 0.0f;
        tar->ang.y = 0.0f;
        tar->ang.z = 0.0f;
        tar->scale = 1.0f;
        tar->alpha = 0;
        tar->color = 0;
        tar->cnt[0] = tar->cnt[1] = tar->cnt[2] = tar->cnt[3] = 0;
    }

    max = 0;
    for (i = 0; i < 5; i++) {
        if (dat[stage][i].col == -1) {
            break;
        }
        tar = &lwco->target[i];
        tar->active = 1;
        tar->pos.x = dat[stage][i].x;
        tar->pos.y = dat[stage][i].y;
        tar->pos.z = dat[stage][i].z;
        tar->scale = dat[stage][i].scale;
        tar->color = dat[stage][i].col;
        max++;
    }

    lwco->in_ball = in_ball_dat[stage];

    lwco->goal_count = max;

    lwco->stage_disp = 1;
    lwco->stage_disp_count = 120;

    lwco->req_count = 240;
}

/*
================
game_ColorCollisionTgt

Tests the balls that the player has hit against the goals. A goal is 12 wide, 9 high and 6 deep, times its scale, and pos is
the middle of its front on the ground. A ball of another colour flies through
================
*/
static void game_ColorCollisionTgt(Game *game)
{
    int i;
    int j;
    float len;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    float dir_len;    // unused as well
    MagVec tmp;
    BALL *ball;
    Color_Goal *goal;

    for (j = 0; j < 8; j++) {
        ball = &game->hit_ball[j];
        if (ball->time < 0) {
            continue;
        }

        if (ball->v.z > 0.0f) {
            continue;
        }
        for (i = 0; i < 5; i++) {
            goal = &lwco->target[i];

            if (goal->active) {
                float w;
                float h;
                float r;
                float x;
                float y;
                float z;
                float px;
                float py;
                float pz;

                x = lwco->target[i].pos.x;
                y = lwco->target[i].pos.y;
                z = lwco->target[i].pos.z;

                px = ball->p.x;
                py = ball->p.y;
                pz = ball->p.z;

                w = lwco->target[i].scale * 12.0f / 2.0f;
                h = lwco->target[i].scale * 9.0f;
                r = lwco->target[i].scale * 6.0f;

                if (pz < z && z - r < pz) {
                    if (x - w < px && x + w > px) {
                        if (py > y && y + h > py) {
                            if (goal->color == ball->color) {
                                lwco->odd_ball++;

                                game_PlaySe(4004);

                                lwco->sparts[i].active = 1;
                                lwco->sparts[i].cnt = 0;
                                UTL_TransRWCoord(&tmp, &lwco->target[i].pos);
                                UTL_Trans2D(&lwco->sparts[i].pos, &tmp);
                                lwco->sparts[i].pos.x += 320.0f;
                                lwco->sparts[i].pos.y += 256.0f;

                                lwco->score += 100;
                                lwco->sparts[i].type = 1;

                                ball->stat = 5;

                                if (--lwco->in_ball <= 0) {
                                    if (lwco->stage == 9) {
                                        lwco->allclear = 1;
                                    } else {
                                        lwco->stageclear = 1;
                                    }

                                    lwco->odd_ball += game_ColorGetDispBallNum(game);    // gives back the ones in play
                                    lwco->req_count = 120;
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}

/*
================
game_ColorShot

The player has hit the ball: it goes on in hit_ball, of which there are eight, and the ball itself is free for the next one
================
*/
static void game_ColorShot(Game *game)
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
game_ColorGetDispBallNum

Counts the balls in play
================
*/
static int game_ColorGetDispBallNum(Game *game)
{
    BALL *ball;
    int i;
    int cnt;

    cnt = 0;

    ball = &game->ball;
    if (ball->stat == 3 || ball->stat == 4) {
        cnt++;
    }

    for (i = 0; i < 8; i++) {
        ball = &game->hit_ball[i];
        if (ball->stat != 3 && ball->stat != 4) {
            continue;
        }
        cnt++;
    }

    return cnt;
}

/*
================
game_ColorDrwGoal

Draws the goals, which fade in, and out when the stage is done.
BUG: goal_alpha belongs to all of them, but each goal changes it, so they fade the faster, the more there are
================
*/
static void game_ColorDrwGoal(Game *game)
{
    MagVec p;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    MagVec r;    // unused as well
    MagVec s;
    int i;
    int t;    // unused as well
    char c;    // unused as well
    float k;
    float alpha;
    RpClump *cp;
    RpAtomic *at;    // unused as well

    Mem_SetType2(47);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *) rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDINVSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *) TRUE);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *) TRUE);
    LGT_DisableAll();

    game_ColorInitLight(game);
    LGT_Enable(game->mini_game_lgt[0]);
    LGT_Enable(game->mini_game_lgt[1]);
    LGT_Enable(game->mini_game_lgt[2]);

    for (i = 0; i < 5; i++) {
        Color_Goal *tar;

        tar = &lwco->target[i];

        if (tar->active) {
            LGT_SetColor(game->mini_game_lgt[0], 255.0f, 255.0f, 255.0f);
            LGT_SetColor(game->mini_game_lgt[1], 255.0f, 255.0f, 255.0f);

            if (lwco->stageclear) {
                lwco->goal_alpha -= 8;
                if (lwco->goal_alpha < 0) {
                    lwco->goal_alpha = 0;
                }
            } else {
                lwco->goal_alpha += 8;
                if (lwco->goal_alpha > 255) {
                    lwco->goal_alpha = 255;
                }
            }
            alpha = lwco->goal_alpha;

            cp = game->goal[tar->color];
            UTL_ChangeAlpha(cp, (int) alpha);

            k = tar->scale;
            SET_VECTOR(&s, k, k, k);

            UTL_DrwClumpSclV(cp, &tar->pos, &tar->ang, &s, NULL);
        }
    }

    LGT_DisableAll();
    Mem_ReturnType2();
}

/*
================
game_ColorDrwTgtShadow

The shadows: goal_shadow, which is black, drawn with a matrix that flattens it
================
*/
static void game_ColorDrwTgtShadow(Game *game)
{
    MagVec p;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    MagVec r;    // unused as well
    MagVec s;
    MagVec tmp;
    int i;
    int t;    // unused as well
    char c;    // unused as well
    float k;
    float k2;    // unused as well
    RpClump *cp;
    MagMtx sdw_mtx;
    int alpha;

    Mem_SetType2(47);
    LGT_DisableAll();
    LGT_Enable(game->mini_game_lgt[0]);
    Magmtx_InitMatrix(&sdw_mtx);
    sdw_mtx.up.x = -1.0f;
    sdw_mtx.up.y = 0.0f;
    sdw_mtx.up.z = 0.5f;
    cp = game->goal_shadow;
    alpha = 255;
    k = 0.5f;
    for (i = 0; i < 5; i++) {
        Color_Goal *tar;

        tar = &lwco->target[i];

        if (tar->active) {
            alpha = lwco->goal_alpha / 2;
            UTL_ChangeAlpha(cp, alpha);

            tmp = tar->pos;
            tmp.y = 0.0f;

            k = tar->scale;
            SET_VECTOR(&s, k, k, k);

            UTL_DrwClumpSclV(cp, &tmp, &tar->ang, &s, &sdw_mtx);
        }
    }
    UTL_ChangeAlpha(cp, 255);
    Mem_ReturnType2();
}
