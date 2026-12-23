// game_drw.c -- loading, drawing and freeing the match: the court, the players, the ball, their lights and shadows
//
// game_DrwInit loads what game->drw_init_stat asks for, game_DrwExec draws every picture of the game, menus included, and
// game_DrwInGame the match. chara_lod says for each player which model is drawn: 0 the simple one, 1 the better one, which has
// its hair and the light of the face apart.
//
// Locals marked "unused" are unused in the original as well: the debug info lists them and the stack frame has room for them.

#include "common.h"

static float lgt_k1 = 0.82f;    // not used
static float lgt_k2 = 0.9f;    // not used
static int shadow_alpha_tbl[] = { 100, 160, 160, 128, 70, 100, 160, 160, 70, 70, 100, 100, 100 };    // by court
// by face: textures of the eyes, open and three steps to shut. Not used, see game_WinkExec
static char *wink_tbl[][4] = {
    { "b_eye", "b_eye3", "b_eye4", "b_eye5" },
    { "a_eye1", "a_eye3", "a_eye4", "a_eye5" },
    { "c_eye4", "c_eye6", "c_eye7", "c_eye8" },
    { "s_eye", "s_eye2", "s_eye3", "s_eye4" },
    { "m_eye1", "m_eye3", "m_eye4", "m_eye5" },
    { "l_eye1", "l_eye3", "l_eye4", "l_eye5" },
    { "n_eye", "n_eye2", "n_eye3", "n_eye4" },
    { "r_eye1", "r_eye3", "r_eye4", "r_eye5" },
    { "d_eye", "d_eye3", "d_eye4", "d_eye5" },
    { "o_eye", "o_eye3", "o_eye4", "o_eye5" },
    { "p_eye", "p_eye3", "p_eye4", "p_eye5" },
    { "j_eye", "j_eye3", "j_eye4", "j_eye5" },
    { "y_eye", "y_eye3", "y_eye4", "y_eye5" },
    { "k_eye", "k_eye3", "k_eye4", "k_eye5" },
    { "g_eye", "g_eye3", "g_eye4", "g_eye5" },
    { "h_eye", "h_eye3", "h_eye4", "h_eye5" }
};
int man_test = 0;    // not used
static float spec_k;    // the strength of the highlights. Nothing reads it
static int drw_clump;    // the piece of the court that is drawn now, or -1. Nothing reads it

/*
================
game_DispConcStat

Shows on the debug screen which occasions of the concentration apply to player 0. Not used
================
*/
void game_DispConcStat(Game *game)
{
    int plyr_no;
    int stat;
    int i;
    float y;
    static char str[28][64] = {
        "FIRST_PHASE",
        "MIDDLE_PHASE",
        "LAST_PHASE",
        "OWN_MATCH_POINT",
        "OPP_MATCH_POINT",
        "OWN_SET_POINT",
        "OPP_SET_POINT",
        "SERVICE_FIRST_POINT",
        "RECEIVE_FIRST_POINT",
        "TIE_BREAK",
        "30_15",
        "15_30",
        "40_0",
        "0_40",
        "OWN_GAME_POINT",
        "OPP_GAME_POINT",
        "OWN_LEAD",
        "OPP_LEAD",
        "EVEN",
        "OWN_STAYBACK",
        "OPP_STAYBACK",
        "OWN_NET",
        "OPP_NET",
        "1ST_SERVICE",
        "2ND_SERVICE",
        "1ST_RETURN",
        "2ND_RETURN",
        "LONG_RALLY"
    };

    for (plyr_no = 0; plyr_no < 1; plyr_no++) {
        y = 300.0f;
        for (i = 0; i < 12; i++) {
            if (game->phase != 31 && plyr_no == 0) {
                stat = game->plyr_conc_stat_rec[i];
            } else {
                stat = game->plyr_conc_stat[plyr_no][i];
            }
            if (stat < 0) {
                continue;
            }
            DBG_FontPrint(NULL, 500, (int) y, str[stat]);
            y += 16.0f;
        }
    }
}

/*
================
game_DrwProcVcnt

Shows on the debug screen how many frames timer 0 took, as a row of digits: from "1" to "-54321". Not used
================
*/
void game_DrwProcVcnt(void)
{
    static char str[7];
    int i;
    int v;
    float time;

    time = Timer_Get(0) / 256.0f;
    strcpy(str, "-54321");
    v = (int) (-0.5f + (time - 3.0f) * 60.0f / 1000.0f);
    if (v < 0) {
        v = 0;
    } else if (v >= 6) {
        v = 5;
    }
    for (i = 0; i < 5 - v; i++) {
        str[i] = ' ';
    }
    DBG_FontPrint(NULL, 580, 12, str);
}

/*
================
game_LenzFlare

The flare of the sun, a long model along the line of sight when the camera looks towards it. None indoors and at night
================
*/
void game_LenzFlare(Game *game)
{
    RwFrame *frame;
    MagMtx *mtx_p;
    MagMtx mtx;
    MagVec v;
    MagVec v2;
    MagVec r;
    static MagVec sun_p = { 0.0f, 0.0f, 45.0f };
    MagVec sun_v;
    MagVec far_p;
    MagVec near_p;
    float k;
    int alpha;

    if (game->cort.type == 3 || game->cort.type == 8 || game->cort.type == 4) {
        return;
    }
    if (game->sun_v_flag) {
        sun_v = game->sun_v;
    } else if (game->cur_calg->alg_no == 8) {
        SET_VECTOR(&sun_v, 1.0f, -1.0f, 0.2f);
    } else {
        SET_VECTOR(&sun_v, -0.5f, -1.0f, 0.5f);
    }
    SET_VECTOR(&far_p, 0.0f, 0.0f, 90.0f);
    SET_VECTOR(&near_p, 0.0f, 0.0f, 0.1f);
    LGT_DisableAll();

    Magmtx_InitMatrix(&mtx);
    Magmtx_RotateZ(&mtx, -game->cur_cam->r.z);
    Magmtx_RotateX(&mtx, -game->cur_cam->r.x);
    Magmtx_RotateY(&mtx, -game->cur_cam->r.y);
    Magmtx_Transform(&mtx, &v, &sun_v);
    Magvec_NormalVector(&v, &v);
    k = -0.6f;
    if (v.z > k) {
        return;
    }

    k = (v.z - k) / (-1.0f - k);
    alpha = (int) (k * k * 255.0f);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *) rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDONE);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *) FALSE);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *) FALSE);

    k = (near_p.z - sun_p.z) / v.z;
    RwV3dScale(&v2, &v, k);
    RwV3dAdd(&near_p, &sun_p, &v2);
    k = (far_p.z - sun_p.z) / v.z;
    RwV3dScale(&v2, &v, k);
    RwV3dAdd(&far_p, &sun_p, &v2);

    Magmtx_InitMatrix(&mtx);
    Magmtx_Translate(&mtx, &game->cur_cam->p);
    Magmtx_RotateZXY(&mtx, &game->cur_cam->r);
    Magmtx_Transform(&mtx, &near_p, &near_p);
    Magmtx_Transform(&mtx, &far_p, &far_p);

    frame = RpClumpGetFrame(game->lenz_clump);
    mtx_p = RwFrameGetMatrix(frame);
    if (mtx_p) {
        UTL_ChangeAlpha(game->lenz_clump, alpha);
        Magmtx_InitMatrix(mtx_p);
        Rwutl_WorldTranslate(mtx_p);
        Magmtx_Translate(mtx_p, &far_p);
        RwV3dSub(&v2, &near_p, &far_p);

        Magmtx_InitMatrix(&mtx);
        Magmtx_TurnVMatrix(&mtx, &v2);
        Magmtx_GetMatrixAngle(&mtx, &r);
        Magmtx_RotateY(mtx_p, r.y);
        Magmtx_RotateX(mtx_p, r.x);

        Magmtx_RotateY(mtx_p, 180.0f);
        k = 4.5f / game->cur_cam->fx;
        SET_VECTOR(&v, k, k, Magvec_GetSizeVector(&v2) / 40.0f);
        Magmtx_ScaleV(mtx_p, &v);
        RwMatrixUpdate(mtx_p);
        RwFrameUpdateObjects(frame);
        RpClumpRender(game->lenz_clump);
    }
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDINVSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *) TRUE);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *) TRUE);
}

/*
================
game_DemoFadeOut

Darkens the last half second of the demo
================
*/
void game_DemoFadeOut(Game *game)
{
    if (!game->demo_flag) {
        return;
    }
    if (game->demo_timer < 30) {
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *) FALSE);
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *) rwBLENDSRCALPHA);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDINVSRCALPHA);
        Spr_DrawBoxFill(0.0f, 0.0f, 0.0f, 640.0f, 512.0f, 0, 0, 0, (30 - game->demo_timer) * 255 / 30);
    }
}

/*
================
game_DrwAto

The marks of the ball on the ground (ato), which fade away
================
*/
void game_DrwAto(Game *game)
{
    int i;
    int j;
    int a;
    int alpha_rec[8];
    MagVec p;
    MagVec r;
    GameAto *ato;

    if (!game->ato_clump[0]) {
        return;
    }
    SET_VECTOR(&p, 0.0f, 0.0f, 0.0f);
    SET_VECTOR(&r, 0.0f, 0.0f, 0.0f);
    for (i = 0; i < 8; i++) {
        alpha_rec[i] = -1;
    }
    ato = game->ato;
    for (i = 0; i < 64; i++, ato++) {
        j = ato->type;
        if (j < 0) {
            continue;
        }
        p.x = ato->x;
        p.z = ato->z;
        r.y = ato->r;
        a = (int) MAX(0.0f, MIN(255.0f, ato->timer * 512.0f / 750.0f));
        if (a != alpha_rec[j]) {
            UTL_ChangeAlpha(game->ato_clump[j], a);
            alpha_rec[j] = a;
        }
        UTL_DrwClumpK(game->ato_clump[j], &p, &r, 0.75f);
        if (!(game->pause_mode & 1)) {
            if (--ato->timer <= 0) {
                ato->type = -1;
            }
        }
    }
}

/*
================
game_DrwScope

The mark where the user's shot will land. Only in singles against the computer
================
*/
void game_DrwScope(Game *game)
{
    int i;    // unused
    MagVec p;
    MagVec r;
    PLYR *plyr;
    static float dy = 0.0f;    // not used
    static float ddy = 0.2f;    // not used

    if (game->game_mode != 0 && game->game_mode != 3 && !game->option.disp_scope_sw) {
        return;
    }
    if (!game->is_singles) {
        return;
    }
    if (game->cpu_num != 1) {
        return;
    }
    if (game->phase != 31) {
        return;
    }
    plyr = game->plyr;
    if (plyr->stat != 4 && plyr->stat != 2) {
        return;
    }
    if (plyr->ball->stat != 4 && plyr->ball->stat != 3) {
        return;
    }
    if (game->turn && (plyr->ball->bound_cnt > 0 || plyr->ball->stat == 3)) {
        return;
    }

    SET_VECTOR(&p, 0.0f, 0.0f, 0.0f);
    SET_VECTOR(&r, 0.0f, 0.0f, 0.0f);
    p.x = plyr->tgt.x;
    p.z = plyr->tgt.z;
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *) rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDINVSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *) TRUE);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *) TRUE);
    LGT_DisableAll();
    LGT_Enable(game->scope_lgt);
    r.y = game->timer * 720.0f / 50.0f;
    UTL_DrwClump(game->scope_clump, &p, &r);
}

/*
================
game_DrwSmkTsk

A cloud at the feet of a player. work[0] is its kind, 0 a step, 1 sand, 2 grass; work[1] and [2] are x and z, work[3] is the
side to which the player turns
================
*/
void game_DrwSmkTsk(Tsk *tsk)
{
    Game *game;
    MagVec p;
    MagVec r;
    int i;    // unused
    int j;
    int type;
    int td;
    float dx;

    if (tsk->stat == -1 || tsk->stat == -2) {
        TSK_DelSelf(tsk);
        return;
    }

    game = tsk->ptr;
    type = (int) tsk->work[0];
    SET_VECTOR(&p, tsk->work[1], 0.0f, tsk->work[2]);
    SET_VECTOR(&r, 0.0f, 0.0f, 0.0f);
    dx = 0.0f;
    if (tsk->work[3] * p.z > 0.0f) {
        dx *= -1.0f;
        r.y = 180.0f;
    }
    tsk->work[1] += dx;

    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *) FALSE);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *) FALSE);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *) rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDINVSRCALPHA);
    switch (type) {
    case 0:
    case 1:
    case 2:
        if (type == 2) {
            td = 2;
        } else {
            td = 3;
        }
        if (tsk->timer >= td * 8) {
            tsk->stat = -2;
        } else {
            j = tsk->timer / td;

            if (type == 0) {
                UTL_DrwClump(game->cly_smk_clump2[j], &p, NULL);
            } else {
                UTL_DrwClump(game->cly_smk_clump[j], &p, NULL);
            }
        }
        break;
    }
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *) TRUE);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *) TRUE);
}

/*
================
game_GenSmk

Starts the clouds of the players who brace their feet or, on sand, kick the ground
================
*/
void game_GenSmk(Game *game)
{
    Tsk *tsk;
    int i;
    int j;

    if (!game->is_singles) {
        return;
    }
    if (game->cort.surface != 1 && game->cort.surface != 2) {
        return;
    }
    for (i = 0; i < game->plyr_num; i++) {
        j = -1;
        if (game_AnmIsFunbari(game, i)) {
            j = game->cort.surface == 1 ? 1 : 2;
        } else if (game->cort.surface == 1 && game_AnmIsKick(game, i) && !TSK_FuncSearch(game_DrwSmkTsk, 5)) {
            j = 0;
        }
        if (j >= 0) {
            tsk = TSK_Set(6, game_DrwSmkTsk);
            if (tsk) {
                tsk->ptr = game;
                tsk->work[0] = j;
                tsk->work[1] = game->plyr[i].p.x;
                tsk->work[2] = game->plyr[i].p.z;
                tsk->work[3] = game->plyr[i].fore_sgn * HAND_SIGN(&game->plyr[i]);
            }
        }
    }
}

/*
================
game_ChangeMaterialColor

For RpClumpForAllAtomics
================
*/
RpAtomic *game_ChangeMaterialColor(RpAtomic *atomic, void *data)
{
    UTL_AtomicColorChange(atomic, data);

    return atomic;
}

/*
================
game_MaterialWhite

For RpClumpForAllAtomics
================
*/
RpAtomic *game_MaterialWhite(RpAtomic *atomic, void *data)
{
    MagCol col = { 255, 255, 255, 255 };

    UTL_AtomicColorChange(atomic, &col);

    return atomic;
}

/*
================
game_PreLitWhite

For RpClumpForAllAtomics. Not used
================
*/
RpAtomic *game_PreLitWhite(RpAtomic *atomic, void *data)
{
    MagCol col = { 255, 255, 255, 255 };

    UTL_SetPreLightColor(atomic, &col, NULL);

    return atomic;
}

/*
================
game_PreLitBlack

For RpClumpForAllAtomics. Not used
================
*/
RpAtomic *game_PreLitBlack(RpAtomic *atomic, void *data)
{
    MagCol col = { 0 };

    UTL_SetPreLightColor(atomic, &col, NULL);

    return atomic;
}

/*
================
game_SetLightTestParam

Sets a character's lights from the court's table: six colours, then the directions of lights 1 to 3
================
*/
void game_SetLightTestParam(Game *game, Lgt **lgt)
{
    int court;
    int i;
    MagVec *cv;

    court = game->cort.type;
    cv = game->chara_lgt_tbl;
    for (i = 0; i < 6; i++) {
        LGT_SetColor(lgt[i], cv[i].x / 255.0f, cv[i].y / 255.0f, cv[i].z / 255.0f);
    }
    cv += 6;
    for (i = 0; i < 3; i++) {
        LGT_SetDir(lgt[i + 1], cv[i].x, cv[i].y, cv[i].z);
        lgt[i + 1]->v = cv[i];
    }
}

/*
================
game_CourtLightTest

Shows the directions of the court's lights as arrows; start on the second debug pad prints them. Not used
================
*/
void game_CourtLightTest(Game *game)
{
    MagVec p;
    MagVec r;    // unused
    RwMatrix mtx;
    MagCol col;
    int i;
    RwFrame *frame;
    MagMtx *m;
    RpClump *clump;

    LGT_DisableAll();
    LGT_Enable(game->chara_lgt[0]);
    LGT_Enable(game->chara_lgt[1]);
    LGT_Enable(game->chara_lgt[2]);
    LGT_Enable(game->chara_lgt[3]);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *) TRUE);
    clump = game->tri_clump;
    for (i = 1; i < 4; i++) {
        Magmtx_InitMatrix(&mtx);
        Magmtx_TurnVMatrix(&mtx, &game->court_lgt[i]->v);
        SET_VECTOR(&p, 0.0f, 0.0f, 2.0f);
        Magmtx_Transform(&mtx, &p, &p);
        p.y += 2.2f;
        col = game->court_lgt[i]->col;
        if (i == game->dbg_csr1) {
            col.alpha = 255;
        } else {
            col.alpha = 96;
        }
        UTL_ChangeColor(clump, &col);

        frame = RpClumpGetFrame(clump);
        if (frame) {
            m = RwFrameGetMatrix(frame);
            if (m) {
                Magmtx_InitMatrix(m);
                UTL_WorldTranslate(m);
                Magmtx_Translate(m, &p);
                Magmtx_TurnVMatrix(m, &game->court_lgt[i]->v);
                Magmtx_RotateX(m, -90.0f);
                Magmtx_Scale(m, 0.7f);
                RwMatrixUpdate(m);
                RwFrameUpdateObjects(frame);
                RpClumpRender(clump);
            }
        }
    }
    if (IPT_dbg_pad2->btn_e & 0x800) {
        printf("// --- court %d ---\n", game->cort.type);
        printf("\t// << rgb >>\n");
        for (i = 0; i < 5; i++) {
            printf("\t{%d, %d, %d},\n", game->court_lgt[i]->col.red, game->court_lgt[i]->col.green,
                    game->court_lgt[i]->col.blue);
        }

        printf("\t// << dir >>\n");
        for (i = 1; i < 4; i++) {
            printf("\t{%f, %f, %f},\n", game->court_lgt[i]->v.x, game->court_lgt[i]->v.y, game->court_lgt[i]->v.z);
        }
    }
}

/*
================
game_LoadCourt

Loads the court: textures, models, ball boys and judges, lights, the ball's marks, the clouds at the feet
================
*/
void game_LoadCourt(Game *game)
{
    RwFrame *frame;    // unused
    RwMatrix *mtx;    // unused
    RpGeometry *geo;    // unused
    RpMaterialList *ml;    // unused
    RpMeshHeader *mesh;    // unused
    RwTexture *tex;
    GameCourtTex *court_tex;
    GameCourtDff *court_dff;
    MagVec v;
    void *mrg_p;
    float k;
    int i;
    int j;
    int n;    // unused
    int flag;    // unused
    int si;
    int res;
    int court;    // unused
    static char str[128];
    static char root[128];
    static char mrg_fn[128];
    static char fn[64];
    static char path[64];
    static char *path1[13] = {
        "0_hrde", "1_cly", "2_lwn", "3_ind", "4_hrdn", "5_hrd", "6_clye", "7_lwne", "8_ind2", "9_omn", "10_trn",
        "11_sht", "12_msc"
    };
    static char *path2[] = { "_s", "_d" };

    strcpy(root, "cdrom0:/court/");

    strcpy(path, path1[game->cort.type]);
    si = game->is_singles ? 0 : 1;

    strcpy(str, root);
    strcat(str, path);
    strcat(str, "/");

    sprintf(mrg_fn, "%s%s/tex%s.mrg", root, path1[game->cort.type], path2[si]);

    mrg_p = Mem_AllocWithType(-3, 0x100000);

    do {
        i = Cdrom_LoadFile(mrg_fn, mrg_p, 0);
    } while (i <= 0);
    while (!Cdrom_IsLoadFileEnd()) {
    }

    Cdrom_SetMrgFileAdr(mrg_p);

    court_tex = game_GetCourtTexTbl(game);

    for (i = 0;; i++) {
        if (!court_tex[i].name) {
            break;
        }
        strcpy(fn, court_tex[i].name);
        k = court_tex[i].mip_k;
        if (k >= 0.0f) {
            tex = UTL_PreLoadTim2Tex(str, fn, 0, 0.0f, 1);
        } else {
            tex = UTL_PreLoadTim2Tex(str, fn, 1, k, 1);
        }
        if (tex) {
            RwTextureSetFilterMode(tex, court_tex[i].filter);
        }
    }

    Cdrom_ReleaseMrgFile2();
    Mem_Free(mrg_p);

    game_LoadBoy(game);

    sprintf(mrg_fn, "%s%s/dff%s.mrg", root, path1[game->cort.type], path2[si]);
    Cdrom_ReadMrgFile(mrg_fn, 0x100000);

    for (i = 0; i < 40; i++) {
        game->court_clump[i] = NULL;
    }
    court_dff = game_GetCourtDffTbl(game);
    for (i = 0; i < 40; i++) {
        if (!court_dff[i].name) {
            break;
        }

        if (!strncmp(court_dff[i].name, "sinpan", 6)) {
            if (game->is_singles) {
                sprintf(str, "%s%s/%ss.dff", root, path, court_dff[i].name);
            } else {
                sprintf(str, "%s%s/%sd.dff", root, path, court_dff[i].name);
            }
        } else {
            sprintf(str, "%s%s/%s.dff", root, path, court_dff[i].name);
        }

        game->court_clump[i] = UTL_ReadClump(str);
    }

    Cdrom_ReleaseMrgFile();

    if (game->cort.type == 10 || game->cort.type == 11 || game->cort.type == 12) {
        // nothing under this test in the release; 2001, line 743: the same
    } else {
        for (i = 0; i < 2; i++) {
            for (j = 0; j < 6; j++) {
                if (game->head_clump[i][j]) {
                    game->head_clump[i][j] = NULL;
                }
            }
        }
        for (i = 0; i < game_GetJudgeNum(game->cort.type); i++) {
            sprintf(str, "%s%s/%s%d.dff", root, path1[game->cort.type], "sin_", i);

            game->head_clump[0][i] = UTL_ReadClump(str);
        }
        for (i = 0; i < 2; i++) {
            sprintf(str, "%s%s/%s%d.dff", root, path1[game->cort.type], "boy_", i);

            game->head_clump[1][i] = UTL_ReadClump(str);
        }
    }

    game->court_lgt[0] = LGT_CreateAmbient(Rwutl_GetWorld());
    LGT_SetColor(game->court_lgt[0], 0.0f, 0.0f, 0.0f);
    for (i = 1; i < 6; i++) {
        game->court_lgt[i] = LGT_CreateDirectional(Rwutl_GetWorld());
        LGT_SetColor(game->court_lgt[i], 0.0f, 0.0f, 0.0f);
        SET_VECTOR(&v, 0.0f, 0.0f, 1.0f);
        Magvec_RotateY(&v, &v, i * 60.0f);
        game->court_lgt[i]->v = v;
        LGT_SetDir(game->court_lgt[i], v.x, v.y, v.z);
    }

    sprintf(str, "cdrom0:/court/ato_%d.mrg", game->cort.type);
    res = Cdrom_ReadMrgFile(str, 0x20000);
    if (res == 0) {
        UTL_PreLoadTim2Tex("", "ato", 1, -8.5f, 1);
        for (i = 0; i < 6; i++) {
            sprintf(str, "ato%d.dff", i);
            game->ato_clump[i] = UTL_ReadClump(str);
        }
        Cdrom_ReleaseMrgFile();
    } else {
        for (i = 0; i < 6; i++) {
            game->ato_clump[i] = NULL;
        }
    }

    for (i = 0; i < 8; i++) {
        game->cly_smk_clump[i] = NULL;
    }
    if (game->cort.surface == 2) {
        res = Cdrom_ReadMrgFile("cdrom0:/court/turf.mrg", 0x20000);
        if (res == 0) {
            UTL_PreLoadTim2Tex("", "turf", 0, 0.0f, 1);
            for (i = 0; i < 8; i++) {
                sprintf(str, "turf%02d.dff", i);
                game->cly_smk_clump[i] = UTL_ReadClump(str);
            }
            Cdrom_ReleaseMrgFile();
        }
    } else {
        sprintf(str, "cdrom0:/court/raise.mrg", game->cort.type);
        res = Cdrom_ReadMrgFile(str, 0x20000);
        if (res == 0) {
            UTL_PreLoadTim2Tex("", "raise", 0, 0.0f, 1);
            for (i = 0; i < 8; i++) {
                sprintf(str, "raise%02d.dff", i);
                game->cly_smk_clump[i] = UTL_ReadClump(str);
            }
            Cdrom_ReleaseMrgFile();
        }
    }

    sprintf(str, "cdrom0:/court/step.mrg", game->cort.type);
    res = Cdrom_ReadMrgFile(str, 0x20000);
    if (res == 0) {
        UTL_PreLoadTim2Tex("", "step", 0, 0.0f, 1);
        for (i = 0; i < 8; i++) {
            sprintf(str, "step%02d.dff", i);
            game->cly_smk_clump2[i] = UTL_ReadClump(str);
        }
        Cdrom_ReleaseMrgFile();
    } else {
        for (i = 0; i < 8; i++) {
            game->cly_smk_clump2[i] = NULL;
        }
    }

    if (game->game_mode == 0) {
        game->sv_box_clump = UTL_ReadClump("cdrom0:/court/sv_box.dff");
    } else {
        game->sv_box_clump = NULL;
    }
}

/*
================
game_DrwCourt

Draws the court piece by piece. When a point is over, five textures take turns as "cou_05" (guess: the spectators). The
pieces on the near side (temae) are left out in play, and later as long as the camera looks from there. The marks of the ball
come after "cousha" (guess: the shadows of the court). A net that shakes is drawn as the model after it, and so are the
lights of the hard court at night in every second frame
================
*/
void game_DrwCourt(Game *game)
{
    MagVec p;    // unused
    MagVec r;
    MagVec v;    // unused
    MagMtx mtx;    // unused
    MagCol col;    // unused
    int i;
    int j;
    int sa;
    int da;
    int zt;
    int zw;
    float ry;
    static float mip_k = -8.5f;    // not used
    static float sky_ry = 0.0f;
    static int court_anim_idx = 0;
    RwTexture *tex;
    RwRaster *dst;
    RwRaster *src;
    void *dp;
    void *sp;
    GameCourtDff *court_dff;
    BOOL temae_skip;
    static char str[8] = "cou_051";
    static char anm_tbl[] = { 0, 1, 2, 3, 4, 3, 2, 1 };

    if ((game->phase == 33 && !game->anm_stop[game->rply_plyr_no]) || (game->phase == 31 && game->ball.bound_cnt >= 2)) {
        if (!(game->timer & 3)) {
            court_anim_idx = (court_anim_idx + 1) % 8;
            tex = Rwutl_TexDictionaryFindNamedTexture("cou_05");
            dst = tex->raster;
            str[6] = anm_tbl[court_anim_idx] + '1';
            tex = Rwutl_TexDictionaryFindNamedTexture(str);
            src = tex->raster;
            if (dst && src) {
                dp = RwRasterLock(dst, 0, rwRASTERLOCKWRITE | rwRASTERLOCKREAD);
                if (dp) {
                    sp = RwRasterLock(src, 0, rwRASTERLOCKREAD);
                    if (sp) {
                        memcpy(dp, sp, dst->height * dst->stride);
                        RwRasterUnlock(src);
                    }
                    RwRasterUnlock(dst);
                }
            }
            dp = RwRasterLockPalette(dst, rwRASTERLOCKWRITE | rwRASTERLOCKREAD);
            if (dp) {
                sp = RwRasterLockPalette(src, rwRASTERLOCKREAD);
                if (sp) {
                    memcpy(dp, sp, 1024);
                    RwRasterUnlockPalette(src);
                }
                RwRasterUnlockPalette(dst);
            }
        }
    }

    LGT_DisableAll();

    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *) FALSE);
    RwRenderStateSet(rwRENDERSTATESTENCILENABLE, (void *) FALSE);

    court_dff = game_GetCourtDffTbl(game);
    sa = da = zt = zw = -1;
    ry = game->cur_cam->r.y;
    ry = fabsf(UTL_Adj180(ry + 180.0f));
    if (game->game_mode == 0) {
        temae_skip = 0;
    } else if (game->phase == 33) {
        temae_skip = 0;
    } else if (game->demo_flag) {
        temae_skip = 0;
    } else if (!game->after_play || (ry < 45.0f && fabsf(UTL_Adj180(game->cur_cam->r.x)) < 45.0f)) {
        temae_skip = 1;
    } else {
        temae_skip = 0;
    }
    for (i = 0; i < 40; i++) {
        if (!game->court_clump[i]) {
            continue;
        }
        if (!strcmp(court_dff[i].name, "light01") || !strcmp(court_dff[i].name, "light02")) {
            continue;
        }

        if (!strcmp(court_dff[i].name, "cou13") || !strcmp(court_dff[i].name, "net10")) {
            continue;
        }

        if (game->phase == 31 && (game->cur_calg->alg_no == 0 || game->cur_calg->alg_no == 10
                || game->cur_calg->alg_no == 11 || game->cur_calg->alg_no == 12 || game->cur_calg->alg_no == -3)) {
            if (!strcmp(court_dff[i].name, "stand3")) {
                continue;
            }
        }
        ry = game->cur_cam->r.y;
        ry = fabsf(UTL_Adj180(ry + 180.0f));
        if (temae_skip) {
            if (!strcmp(court_dff[i].name, "cou15")) {
                continue;
            }
            if (!strcmp(court_dff[i].name, "kabe2")) {
                continue;
            }
            if (!strcmp(court_dff[i].name, "moji2")) {
                continue;
            }
            if (!strcmp(court_dff[i].name, "enkin2")) {
                continue;
            }
            if (!strcmp(court_dff[i].name, "hana2")) {
                continue;
            }
            if (!strcmp(court_dff[i].name, "komono2")) {
                continue;
            }
            if (!strcmp(court_dff[i].name, "sinpan2")) {
                continue;
            }
            if (!strcmp(court_dff[i].name, "light1")) {
                continue;
            }
            if (!strcmp(court_dff[i].name, "light2")) {
                continue;
            }
            if (game->cur_calg->alg_no != 8) {
                if (!strcmp(court_dff[i].name, "stand2")) {
                    continue;
                }
            }
        }

        if (game->is_boy_move || game->is_boy2_move) {
            if (!strcmp(court_dff[i].name, "ballboy")) {
                continue;
            }
        }
        if (game->is_boy3_move) {
            if (!strcmp(court_dff[i].name, "ballboy2")) {
                continue;
            }
        }
        if (sa != court_dff[i].src_alpha) {
            RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *) court_dff[i].src_alpha);
            sa = court_dff[i].src_alpha;
        }
        if (da != court_dff[i].dst_alpha) {
            RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) court_dff[i].dst_alpha);
            da = court_dff[i].dst_alpha;
        }
        if (zt != court_dff[i].ztest) {
            RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *) court_dff[i].ztest);
            zt = court_dff[i].ztest;
        }
        if (zw != court_dff[i].zwrite) {
            RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *) court_dff[i].zwrite);
            zw = court_dff[i].zwrite;
        }
        if (!strcmp(court_dff[i].name, "cou09")) {
            if (game->cur_calg->alg_no == 12) {
                continue;
            }
            SET_VECTOR(&r, 0.0f, sky_ry, 0.0f);
            drw_clump = i;

            UTL_DrwClump(game->court_clump[i], NULL, &r);

            drw_clump = -1;
            if (!(game->pause_mode & 1) && game->cort.time != 2 && (game->phase != 33 || game->anm_stop[0] == 0)) {
                sky_ry += 0.5f / 50.0f;
                if (sky_ry >= 180.0f) {
                    sky_ry -= 360.0f;
                }
            }
        } else {
            drw_clump = i;

            j = i;
            if (game->cort.type == 4 && (game->timer & 1)) {
                if (!strcmp(court_dff[i].name, "light1") || !strcmp(court_dff[i].name, "light2")) {
                    j = i + 1;
                }
            }
            if (game->net_vibraion && game->net_vib_timer > 0) {
                if (!strcmp(court_dff[i].name, "cou03") || !strcmp(court_dff[i].name, "net00")) {
                    j = i + 1;
                }
            }
            UTL_DrwClump(game->court_clump[j], NULL, NULL);

            drw_clump = -1;
        }
        if (!strcmp(court_dff[i].name, "cousha")) {
            drw_clump = 99;
            game_DrwAto(game);
            if (game->game_mode == 0) {
                TSK_Exec(7, 1);
            }
            sa = da = zt = zw = -1;
            drw_clump = -1;
        }
    }
}

/*
================
game_LoadBall

Loads the ball, its shadow and effects, and makes their lights
================
*/
void game_LoadBall(Game *game)
{
    RwTexture *tex;    // unused
    char str[32];
    char str2[64];    // unused
    static char *str3 = "0";    // not used
    int i;
    int j;    // unused
    static RwRGBA col = { 255, 255, 255, 255 };    // not used
    static MagCol col2 = { 255, 255, 255, 255 };

    Cdrom_ReadMrgFile("cdrom0:/ball.mrg", 0x100000);
    UTL_PreLoadTim2Tex("", "ball1", 0, 0.0f, 1);
    UTL_PreLoadTim2Tex("", "mizo", 0, 0.0f, 1);
    UTL_PreLoadTim2Tex("", "lenz", 0, 0.0f, 1);
    UTL_PreLoadTim2Tex("", "flash", 0, 0.0f, 1);
    game->ball_clump[0] = UTL_ReadClump("cdrom0:/ball01.dff");
    game->ball_clump[1] = UTL_ReadClump("cdrom0:/ball1.dff");
    game->ball_blur_clump = UTL_ReadClump("cdrom0:/ball02.dff");
    game->ball_sdw_clump = UTL_ReadClump("cdrom0:/ball_sdw.dff");
    game->ball_efct_clump = UTL_ReadClump("cdrom0:/ball03.dff");
    col2.alpha = shadow_alpha_tbl[game->cort.type];
    RpClumpForAllAtomics(game->ball_sdw_clump, game_ChangeMaterialColor, &col2);

    strcpy(str, "hit1");
    for (i = 0; i < 8; i++) {
        str[3] = i + '1';
        game_PreLoadAndSetSpriteTim2Tex(str, 1);
    }

    game->lenz_clump = UTL_ReadClump("cdrom0:/lenz.dff");

    game->scope_clump = UTL_ReadClump("scope0.dff");
    UTL_ChangeAlpha(game->scope_clump, 128);

    Cdrom_ReleaseMrgFile();

    game->ball_lgt[0] = LGT_CreateAmbient(Rwutl_GetWorld());
    game->ball_lgt[1] = LGT_CreateDirectional(Rwutl_GetWorld());
    game->ball_lgt[2] = LGT_CreateDirectional(Rwutl_GetWorld());
    LGT_SetColor(game->ball_lgt[0], 0.5f, 0.5f, 0.5f);
    LGT_SetColor(game->ball_lgt[1], 0.7f, 0.7f, 0.7f);
    LGT_SetColor(game->ball_lgt[2], 0.7f, 0.7f, 0.7f);
    LGT_SetDir(game->ball_lgt[1], 0.5f, -0.5f, 1.0f);
    LGT_SetDir(game->ball_lgt[2], -0.5f, -0.5f, -1.0f);

    game->ball_lgt_emotion[0] = LGT_CreateAmbient(Rwutl_GetWorld());
    game->ball_lgt_emotion[1] = LGT_CreateDirectional(Rwutl_GetWorld());
    game->ball_lgt_emotion[2] = LGT_CreateDirectional(Rwutl_GetWorld());
    LGT_SetDir(game->ball_lgt_emotion[1], 0.5f, -0.5f, 1.0f);
    LGT_SetDir(game->ball_lgt_emotion[2], -0.5f, -0.5f, -1.0f);

    game->mini_game_lgt[0] = LGT_CreateAmbient(Rwutl_GetWorld());
    game->mini_game_lgt[1] = LGT_CreateDirectional(Rwutl_GetWorld());
    game->mini_game_lgt[2] = LGT_CreateDirectional(Rwutl_GetWorld());
    if (game->game_mode == 5) {
        game_MusicInitLight(game);
    }

    game->scope_lgt = LGT_CreateAmbient(Rwutl_GetWorld());
    LGT_SetColor(game->scope_lgt, 0.0f, 1.0f, 1.0f);
}

/*
================
game_DrwBall

Draws a ball, k times its size, in the colour mode with one of five colours. One that would be smaller than 6 pixels is drawn larger
than it is. In play it is flat in the frame of the bounce, and a little flat in the ones before and after
================
*/
static void game_DrwBall(Game *game, MagVec *ball_p, MagVec *ball_r, int color, int alpha, float k)
{
    RpClump *clump;
    RwFrame *frame;
    MagMtx *mtx;
    MagVec p3d;
    float s;
    int lod;

    if (!game->disp_sw) {
        return;
    }
    UTL_TransRWCoord(&p3d, ball_p);
    if (p3d.z < -0.01f) {
        return;
    }

    s = UTL_GetCamScale(p3d.z) * 0.0325f * 2.0f;
    lod = 0;
    if (game->cur_calg->alg_no == 7 || game->cur_calg->alg_no == 8) {
        lod = 1;
    } else if (game->phase == 33) {
        lod = 1;
    } else if (game->phase == 32 && alpha == 255 && k >= 1.0f) {
        if (Magvec_GetDistance(&game->cur_cam->p, ball_p) < 50.0f) {
            lod = 1;
        }
    }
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
            if (lod == 0) {
                if (s < 6.0f) {
                    Magmtx_Scale(mtx, sqrtf(6.0f / s));
                }
                Magmtx_Scale(mtx, 1.1f * 1.15f);
                if (game->cort.type == 2) {
                    Magmtx_RotateY(mtx, 45.0f);
                }
            } else {
                Magmtx_RotateZXY(mtx, ball_r);
                Magmtx_Scale(mtx, 1.1f * 1.15f);
                LGT_Enable(game->ball_lgt[0]);
                LGT_Enable(game->ball_lgt[1]);
                LGT_Enable(game->ball_lgt[2]);
            }
            Magmtx_Scale(mtx, k * 1.15f);
            if (game->phase != 32 && game->phase != 33) {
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

            if (game->game_mode == 3) {
                static MagCol coldat[5] = {
                    { 240, 240, 0, 255 },    // yellow
                    { 240, 0, 0, 255 },      // red
                    { 0, 100, 255, 255 },    // blue
                    { 0, 255, 0, 255 },      // green
                    { 120, 0, 240, 255 }     // violet
                };

                UTL_ChangeColor(clump, &coldat[color]);
            }

            UTL_ChangeAlpha(clump, alpha);
            RpClumpRender(clump);
        }
    }
}

/*
================
game_DrwBallBlur

The trail of a fast ball: more balls behind it, smaller and fainter each time. A powerful shot has a longer one
================
*/
void game_DrwBallBlur(Game *game, BALL *ball)
{
    float d;
    float ad;
    int i;
    int alpha;
    int n;
    float k;
    float dk;
    float s;
    MagVec p;
    MagVec v;

    if (game->phase == 33) {
        return;
    }
    Mem_SetType(-13);
    UTL_TransRWCoord(&p, &ball->p);
    if (p.z < -0.01f) {
        return;
    }

    s = UTL_GetCamScale(p.z) * 0.0325f * 2.0f;
    if (Magvec_GetDistance(&game->cur_cam->p, &ball->p) / s < 3.0f) {
        return;
    }

    LGT_DisableAll();
    d = Magvec_GetSizeVector(&ball->v);
    if (d > 0.2f) {
        if (ABS(ball->time - ball->drop_time) >= 3) {
            RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *) rwBLENDSRCALPHA);
            RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDONE);
            RwV3dScale(&v, &ball->v, game->phase == 32 ? 0.2f : 0.4f);
            v.y *= 0.5f;
            p = ball->p;
            d = MIN(15.0f, Magvec_GetDistance(&game->cur_cam->p, &p)) / 15.0f;
            if (game->ball.powerful) {
                RwV3dScale(&v, &v, 0.5f);
                alpha = (int) (d * 96.0f);
                ad = d * 3.0f;
                dk = 0.03f;
                n = 24;
            } else {
                alpha = (int) (d * 64.0f);
                ad = d * 6.0f;
                dk = 0.1f;
                n = 8;
            }
            k = 1.0f;
            alpha = MIN(255, alpha);
            for (i = 0; i < n; i++) {
                RwV3dSub(&p, &p, &v);
                game_DrwBall(game, &p, &ball->r, ball->color, (int) (alpha * 0.7f), k);
                alpha = (int) (alpha - ad);
                k -= dk;
            }
            RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDINVSRCALPHA);
        }
    }
    Mem_ReturnType();
}

/*
================
game_DrwBallEfct

Not used
================
*/
void game_DrwBallEfct(Game *game, MagVec *p, float yk)
{
    MagVec p3d;
    MagVec scl;    // unused
    MagVec r;
    float s;
    float k;

    UTL_TransRWCoord(&p3d, p);
    if (p3d.z < -0.01f) {
        return;
    }

    k = 1.0f;
    s = UTL_GetCamScale(p3d.z) * 0.0325f * k;
    if (s < 6.0f) {
        k *= sqrtf(6.0f / s);
    }
    SET_VECTOR(&r, 0.0f, 0.0f, game->timer * 15 % 360 - 180);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDONE);
    UTL_DrwClumpK(game->ball_efct_clump, p, &r, k * 0.5f * yk);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDINVSRCALPHA);
}

/*
================
game_DrwBallShadow

The shadow lies straight under the ball. A small one is drawn larger than it is. A ball under the ground is lifted to it, not
only for the shadow: p is the place of the ball itself
================
*/
static void game_DrwBallShadow(Game *game, MagVec *p)
{
    RwFrame *frame;
    MagMtx *mtx;
    MagVec tp;
    MagVec p3d;
    MagVec scl;
    float s;
    float k;
    float k2;    // unused
    RpClump *cp;

    if (!game->disp_sw) {
        return;
    }
    SET_VECTOR(&tp, p->x, 0.0f, p->z);
    UTL_TransRWCoord(&p3d, &tp);
    if (p3d.z < -0.01f) {
        return;
    }

    if (p->y < 0.0f) {
        p->y = 0.0f;
    }
    k = MAX(0.0f, MIN(1.0f, (2.0f - p->y) * 0.2f)) + 2.0f;
    k *= 1.15f;
    s = UTL_GetCamScale(p3d.z) * 0.0325f * k;
    cp = game->ball_sdw_clump;
    frame = RpClumpGetFrame(cp);
    if (frame) {
        mtx = RwFrameGetMatrix(frame);
        if (mtx) {
            Magmtx_InitMatrix(mtx);
            UTL_WorldTranslate(mtx);
            Magmtx_Translate(mtx, &tp);
            if (s < 10.0f) {
                Magmtx_Scale(mtx, sqrtf(10.0f / s));
            }
            SET_VECTOR(&scl, k, 0.1f, k);
            Magmtx_ScaleV(mtx, &scl);
            RwMatrixUpdate(mtx);
            RwFrameUpdateObjects(frame);
            RpClumpRender(cp);
        }
    }
}

/*
================
game_DrwEmotionBall

The ball that a player plays with in an emotion (game_MoveEmotionBall)
================
*/
void game_DrwEmotionBall(Game *game)
{
    MagVec p;
    MagVec r;

    if (!game->disp_sw) {
        return;
    }
    p = game->antcp_ball->p;
    r = game->antcp_ball->r;
    game_DrwBall(game, &p, &r, 0, 255, 1.0f);
}

/*
================
game_ChgMrgFname

Loads the texture name from the open .mrg file under the name for this player: with the letter of the face and, if several
have the same face, a number
================
*/
void game_ChgMrgFname(char *name, int sf_no, int cn)
{
    static char fn[32];
    static char rn[32];
    char *tbl;
    int idx;
    int k;

    strcpy(fn, name);
    strcat(fn, ".tm2");
    idx = Cdrom_GetMrgFileIdx(fn);
    tbl = (char *) Cdrom_GetMrgFileTopAdr() + 16;
    tbl = &tbl[idx * 32];
    for (k = 0; tbl[k]; k++) {
        fn[k] = tolower(tbl[k]);
    }
    strcpy(rn, name);
    rn[0] = PLYR_GetInitial(cn);
    if (sf_no > 0) {
        rn[1] = sf_no + '0';
    }
    UTL_PreLoadTim2Tex2("", rn, name, 0, 0.0f, 1);
}

/*
================
game_ChgWearTex

Gives a player's models the clothes that game_ChgMrgFname loaded under a number
================
*/
void game_ChgWearTex(Game *game, int plyr_no, int sf_no, char *str)
{
    RwTexture *old_tex;
    RwTexture *new_tex;
    int cn;

    cn = game->plyr[plyr_no].save.face;
    *str = PLYR_GetInitial(cn);
    old_tex = Rwutl_TexDictionaryFindNamedTexture(str);
    str[1] = sf_no + '0';
    new_tex = Rwutl_TexDictionaryFindNamedTexture(str);
    UTL_ChangeTexPtr(game->panm[plyr_no].skin[0]->atomic, old_tex, new_tex);
    UTL_ChangeTexPtr(game->panm[plyr_no].skin[1]->atomic, old_tex, new_tex);
}

/*
================
game_ChgRacketTex

The same for the rackets
================
*/
void game_ChgRacketTex(Game *game, int plyr_no, int sf_no, char *str)
{
    RwTexture *old_tex;
    RwTexture *new_tex;
    int cn;
    int i;

    cn = game->plyr[plyr_no].save.face;
    *str = PLYR_GetInitial(cn);
    old_tex = Rwutl_TexDictionaryFindNamedTexture(str);
    str[1] = sf_no + '0';
    new_tex = Rwutl_TexDictionaryFindNamedTexture(str);
    for (i = 1; i < 3; i++) {
        UTL_ChangeTexPtr(UTL_GetFirstAtomic(game->racket_clump[plyr_no][i]), old_tex, new_tex);
    }
}

/*
================
game_LoadPlyr

Loads the players: clothes, rackets, faces, models. arcade_reload keeps player 0, for the next opponent in the world tour
================
*/
void game_LoadPlyr(Game *game, BOOL arcade_reload)
{
    int i;
    int j;
    int k;    // unused
    int idx;    // unused
    int cn;
    int skip;
    int wear;
    int racket;
    TexConvTbl *tc_tbl;    // unused
    char *dir_name[16] = {
        "becker", "agassi", "chang", "sampras", "mcenroe", "leconte", "noah", "rios", "dokic", "oka", "perez",
        "janning", "yoon", "khanna", "green", "hingis"
    };
    static char root[64];
    static char path[128];
    static char fn[128];
    static char rn[32];    // not used
    static char mrg_fn[128];
    static char str[64];
    char **tex_tbl;
    char *tex_name;
    char **wear_tbl;
    char **racket_tbl;
    int sex;
    int sf_no;
    RwTexture *old_tex;
    RwTexture *new_tex;
    RwTexture *tex;

    for (i = 0; i < 16; i++) {
        game->face_cnt[i] = 0;
    }

    strcpy(root, "cdrom0:/chara/");

    i = arcade_reload ? 1 : 0;
    for (; i < game->plyr_num; i++) {
        cn = game->plyr[i].save.face;
        game->same_face_no[i] = game->face_cnt[cn];
        sf_no = game->same_face_no[i];
        strcpy(path, root);
        strcat(path, dir_name[cn]);
        strcat(path, "/");
        RwImageSetPath(path);
        TEX_ReInit();
        TEX_SetPath(path);
        skip = 0;

        sex = PLYR_IsMale(&game->plyr[i]) ? 0 : 1;
        wear_tbl = game_GetWearTbl(sex);
        racket_tbl = game_GetRacketTbl();
        if (!skip) {
            wear = game->plyr[i].save.wear;
            if (game->is_singles) {
                if (wear < 31) {
                    sprintf(mrg_fn, "%swear_l0/wear%02d.mrg", root, wear);
                } else {
                    sprintf(mrg_fn, "%swear_l1/wear%02d.mrg", root, wear);
                }
            } else {
                if (wear < 31) {
                    sprintf(mrg_fn, "%swear_m0/wear%02d.mrg", root, wear);
                } else {
                    sprintf(mrg_fn, "%swear_m1/wear%02d.mrg", root, wear);
                }
            }
            Cdrom_ReadMrgFile(mrg_fn, 0x40000);

            for (j = 0;; j++) {
                if (!wear_tbl[j]) {
                    break;
                }
                game_ChgMrgFname(wear_tbl[j], sf_no, cn);
            }
            Cdrom_ReleaseMrgFile();

            racket = game->plyr[i].save.racket;
            if (racket < 20) {
                sprintf(mrg_fn, "%sracket_n/racket%02d.mrg", root, racket);
            } else {
                sprintf(mrg_fn, "%sracket_l/racket%02d.mrg", root, racket);
            }
            Cdrom_ReadMrgFile(mrg_fn, 0x40000);

            for (j = 0;; j++) {
                if (!racket_tbl[j]) {
                    break;
                }
                game_ChgMrgFname(racket_tbl[j], sf_no, cn);
            }
            Cdrom_ReleaseMrgFile();

            if (game->is_singles) {
                sprintf(mrg_fn, "cdrom0:/chara/%s.mrg", dir_name[cn]);
            } else {
                sprintf(mrg_fn, "cdrom0:/chara/middle/%s.mrg", dir_name[cn]);
            }
            Cdrom_ReadMrgFile(mrg_fn, 0x120000);

            tex_tbl = game_GetCharaTexTbl(cn);

            for (j = 0;; j++) {
                tex_name = tex_tbl[j];
                if (!tex_name) {
                    break;
                }
                if (j > 0 || sf_no == 0) {
                    tex = UTL_PreLoadTim2Tex("", tex_name, 0, 0.0f, 1);
                } else {
                    strcpy(str, tex_name);
                    str[1] = sf_no + '0';
                    tex = UTL_PreLoadTim2Tex2("", str, tex_name, 0, 0.0f, 1);
                }
                if (j == 0) {
                    old_tex = tex;
                }
            }
            if (wear >= 20) {
                sprintf(str, "wear%02d", wear);
                if (wear < 31) {
                    new_tex = UTL_LoadTim2Tex("cdrom0:/chara/wear_s0/", str, 0, 0.0f, 1);
                } else {
                    new_tex = UTL_LoadTim2Tex("cdrom0:/chara/wear_s1/", str, 0, 0.0f, 1);
                }
                UTL_ReplaceRaster(str, old_tex->raster, new_tex->raster, 0, 43, 128, 72);
                RwTextureDestroy(new_tex);
            }
            if (racket >= 20) {
                sprintf(str, "racket%02d", racket);
                new_tex = UTL_LoadTim2Tex("cdrom0:/chara/racket_s/", str, 0, 0.0f, 1);
                UTL_ReplaceRaster(str, old_tex->raster, new_tex->raster, 0, 115, 128, 13);
                RwTextureDestroy(new_tex);
            }
        }

        for (j = 0; j < 4; j++) {
            RpClump *cp;

            sprintf(fn, "%s%s%d.dff", path, dir_name[cn], j + 2);
            cp = UTL_ReadClump(fn);
            if (j == 0) {
                game->hair_clump[i] = cp;
            } else {
                game->racket_clump[i][j - 1] = cp;
            }
        }

        for (j = 0; j < 2; j++) {
            sprintf(fn, "%s%s%d.dff", path, dir_name[cn], j);
            game->panm[i].skin[j] = RhSkinAnimSkinLoad(fn);
        }
        RhSkinAnimFrameInitialize(game->panm[i].skin[0], game->bone_frame_ary[i]);

        if (sf_no > 0) {
            for (j = 0;; j++) {
                if (!wear_tbl[j]) {
                    break;
                }
                strcpy(fn, wear_tbl[j]);
                game_ChgWearTex(game, i, sf_no, fn);
            }

            for (j = 0;; j++) {
                if (!racket_tbl[j]) {
                    break;
                }
                strcpy(fn, racket_tbl[j]);
                game_ChgRacketTex(game, i, sf_no, fn);
            }

            strcpy(str, "a_128");
            game_ChgWearTex(game, i, sf_no, str);
        }
        Cdrom_ReleaseMrgFile();
        game->face_cnt[cn]++;
    }
}

/*
================
game_InitCharaLight
================
*/
void game_InitCharaLight(Game *game)
{
    int i;

    game->chara_lgt[0] = LGT_CreateAmbient(Rwutl_GetWorld());
    if (!game->chara_lgt[0]) {
        for (;;) {
        }
    }
    game->ambient_lgt = LGT_CreateAmbient(Rwutl_GetWorld());
    if (!game->ambient_lgt) {
        for (;;) {
        }
    }
    LGT_SetColor(game->ambient_lgt, 255.0f, 255.0f, 255.0f);
    for (i = 1; i < 6; i++) {
        game->chara_lgt[i] = LGT_CreateDirectional(Rwutl_GetWorld());
        if (!game->chara_lgt[i]) {
            for (;;) {
            }
        }
    }
    LGT_SetDir(game->chara_lgt[1], -0.784982f, -0.587783f, 0.195716f);
    LGT_SetDir(game->chara_lgt[2], 0.667734f, -0.275638f, 0.691474f);
}

/*
================
game_GetCharaLod

Returns which model a player gets: 1, the better one, near the camera and for the player whose emotion is shown. The two last
tests both give 1; there may have been a third model
================
*/
int game_GetCharaLod(Game *game, int plyr_no)
{
    float dist;
    BOOL emt_pl;
    MagVec p;

    p = game->plyr[plyr_no].p;
    dist = Magvec_GetDistance(&p, &game->cur_cam->p);
    dist *= 4.5f / game->cur_cam->fx;
    CAM_TransRWCoord(game->cur_cam, &p, &p);
    if (p.z < 0.01f) {
        dist = 999.0f;
    }
    if (game->game_mode == 0 && MAIN_GetFPS() < 50) {
        return 1;
    }
    if (!game->after_play) {
        if (dist < 12.0f) {
            return 1;
        } else {
            return 0;
        }
    } else {
        emt_pl = 0;
        if (game->phase == 33 && plyr_no == game->rply_plyr_no) {
            emt_pl = 1;
        }

        if (dist < 5.0f || (dist < 10.0f && emt_pl)) {
            return 1;
        } else if (dist < 25.0f || emt_pl) {
            return 1;
        } else {
            return 0;
        }
    }
}

/*
================
game_DrwPlayerPreProc

Moves a player's model to its place. A player who turns does so about the foot that is on the ground, or else about the
middle
================
*/
void game_DrwPlayerPreProc(Game *game, int plyr_no)
{
    RwFrame *frame;
    MagMtx *mtx;
    MagMtx tmp_mtx;
    MagMtx *mtx2;
    RhSkinAnimSkin *skin;
    PANM *panm;
    PLYR *plyr;
    MagVec v;
    MagVec v2;    // unused
    int lod;
    float scale;
    float yr;
    float yl;
    float d;
    static int r_bone_no = 30;
    static int l_bone_no = 35;
    static MagMtx mtx_l;
    static MagMtx mtx_r;
    static float cmp_y = 0.05f;

    panm = &game->panm[plyr_no];
    plyr = &game->plyr[plyr_no];
    lod = 0;
    skin = panm->skin[lod];
    frame = RpAtomicGetFrame(skin->atomic);
    if (frame) {
        mtx = RwFrameGetMatrix(frame);
        if (mtx) {
            if (PANM_CheckMtxFlg(panm, lod)) {
                Magmtx_InitMatrix(mtx);
                UTL_WorldTranslate(mtx);
                Magmtx_Translate(mtx, &plyr->p);
                if (plyr->end == 0) {
                    Magmtx_RotateY(mtx, panm->rot.cur + 180.0f);
                } else {
                    Magmtx_RotateY(mtx, panm->rot.cur);
                }

                scale = plyr->save.height / 1.85f * 1.15f;

                SET_VECTOR(&v, scale * HAND_SIGN(plyr), scale, scale);
                Magmtx_ScaleV(mtx, &v);
            }
            if (!plyr->lock && panm->rot.cur != panm->rot.end) {
                mtx_r = *RwFrameGetMatrix(RhSkinFrameGetFrame(skin, r_bone_no));
                mtx_l = *RwFrameGetMatrix(RhSkinFrameGetFrame(skin, l_bone_no));
                yr = mtx_r.pos.y;
                yl = mtx_l.pos.y;
                d = MIN(yr, yl);
                if (d < 0.0f) {
                    yr -= d;
                    yl -= d;
                }
                if (yr < cmp_y && yl < cmp_y) {
                    if (panm->rot.delta < 0.0f) {
                        mtx2 = &mtx_r;
                    } else {
                        mtx2 = &mtx_l;
                    }
                } else if (yr >= cmp_y && yl >= cmp_y) {
                    mtx2 = mtx;
                } else if (yr < yl) {
                    mtx2 = &mtx_r;
                } else {
                    mtx2 = &mtx_l;
                }
                v.x = mtx2->pos.x;
                v.y = 0.0f;
                v.z = mtx2->pos.z;
                RwMatrixInvert(&tmp_mtx, mtx);
                Magmtx_Transform(&tmp_mtx, &v, &v);
                v.y = 0.0f;
                Magmtx_Translate(mtx, &v);
            } else {
                SET_VECTOR(&v, 0.0f, 0.0f, 0.0f);
            }
            if (!(game->pause_mode & 1)) {
                PANM_ExecTrans(panm, mtx);
                PANM_ExecRotate(panm, mtx);
            }

            RwV3dScale(&v, &v, -1.0f);
            Magmtx_Translate(mtx, &v);

            RwMatrixUpdate(mtx);
            RwFrameUpdateObjects(frame);
        }
    }
}

/*
================
game_DrwPlayerShadow

The shadows are the simple models, pressed flat and pushed aside in the direction of the light. Some emotion cameras show none
================
*/
void game_DrwPlayerShadow(Game *game)
{
    RwFrame *frame;
    MagMtx *mtx;
    MagMtx tmp_mtx;
    RhSkinAnimSkin *skin;
    MagVec *v;    // unused
    int plyr_no;
    int ct;
    static RwRGBA sdw_col = { 0, 0, 0, 0 };
    static float xz_tbl[13][2] = {
        { -1.0f, 0.5f },
        { 0.5f, -0.15f },
        { -0.5f, 0.25f },
        { -0.7f, 0.5f },
        { -1.0f, 0.5f },
        { -1.0f, 0.5f },
        { 1.0f, -0.3f },
        { -1.0f, 0.5f },
        { -0.5f, 0.25f },
        { -1.0f, 0.5f },
        { -1.0f, 0.5f },
        { -1.0f, 0.5f },
        { -1.0f, 0.5f }
    };

    if (game->cur_calg->alg_no == 70 || game->cur_calg->alg_no == 71 || game->cur_calg->alg_no == 74
            || game->cur_calg->alg_no == 76 || game->cur_calg->alg_no == 82 || game->cur_calg->alg_no == 93
            || game->cur_calg->alg_no == 94 || game->cur_calg->alg_no == 99 || game->cur_calg->alg_no == 98) {
        return;
    }
    if (!game->disp_sw) {
        return;
    }
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *) FALSE);
    ct = game->cort.type;
    sdw_col.alpha = shadow_alpha_tbl[ct];
    for (plyr_no = 0; plyr_no < game->plyr_num; plyr_no++) {
        if (!UTL_IsInScreen(&game->plyr[plyr_no].p, 2.0f, 0.7f)) {
            continue;
        }
        skin = game->panm[plyr_no].skin[0];
        UTL_RemoveDffTex(skin->atomic);
        UTL_AtomicColorChange(skin->atomic, &sdw_col);
        frame = RpAtomicGetFrame(skin->atomic);
        if (frame) {
            mtx = RwFrameGetMatrix(frame);
            if (mtx) {
                tmp_mtx = *mtx;

                mtx->up.x += xz_tbl[ct][0];
                mtx->up.z += xz_tbl[ct][1];
                mtx->right.y = 0.0f;
                mtx->up.y = 0.0f;
                mtx->at.y = 0.0f;
                RwMatrixUpdate(mtx);
                RwFrameUpdateObjects(frame);
                RpAtomicRender(skin->atomic);
                *mtx = tmp_mtx;
                RwMatrixUpdate(mtx);
                RwFrameUpdateObjects(frame);
            }
        }
        UTL_RecoverDffTex(skin->atomic);
        UTL_RecoverAtomicColor(skin->atomic);
    }
}

/*
================
game_SetCharaLight

Sets the lights for a player. Light 4 is for the better model only. Light 5 gives the highlights: it comes from
above the camera, and it is weaker the less the camera looks the way that light 1 shines
================
*/
void game_SetCharaLight(Game *game, int lod)
{
    static MagVec vvv = { 0.0f, 1.0f, 0.0f };    // not used
    static int bone_no = 21;    // not used
    MagMtx *mtx;
    MagMtx tmp_mtx;
    RwFrame *frame;    // unused
    MagVec v;
    MagVec v2;
    MagVec v3;
    int i;
    float inn;
    float k;
    RhSkinAnimSkin *animskin;    // unused
    MagVec *cv;

    SET_VECTOR(&v2, -0.0f, 0.0f, 0.0f);

    game_SetLightTestParam(game, game->chara_lgt);

    Magmtx_InitMatrix(&tmp_mtx);
    Magmtx_RotateZXY(&tmp_mtx, &game->cur_cam->r);
    SET_VECTOR(&v, 0.0f, 0.0f, 1.0f);
    Magmtx_TransformRot(&tmp_mtx, &v, &v);
    v.y += -3.0f;

    LGT_SetDir(game->chara_lgt[5], v.x, v.y, v.z);

    if (game->cur_calg->alg_no == 0 || game->cur_calg->alg_no == 10 || game->cur_calg->alg_no == 12) {
        k = 0.7f;
    } else if (game->phase == 33) {
        k = 1.0f;
    } else {
        SET_VECTOR(&v2, 0.0f, 0.0f, 1.0f);

        mtx = RwFrameGetMatrix(game->chara_lgt[1]->frame);

        Magmtx_TransformRot(mtx, &v2, &v2);

        SET_VECTOR(&v3, 0.0f, 0.0f, 1.0f);
        Magmtx_TransformRot(&tmp_mtx, &v3, &v3);

        Magvec_NormalVector(&v3, &v3);
        Magvec_NormalVector(&v2, &v2);
        Magvec_NormalVector(&v, &v);
        inn = RwV3dDotProduct(&v3, &v2) - 0.5f;
        k = (RwV3dDotProduct(&v, &v2) + 1.0f) * 0.5f;
        k = MIN(1.0f, MAX(0.0f, k));
        k *= k;
        inn += 1.0f;
        k = MIN(1.0f, MAX(0.0f, k * inn));
    }

    spec_k = k;
    k /= 255.0f;
    i = 5;
    cv = game->chara_lgt_tbl;

    LGT_SetColor(game->chara_lgt[i], cv[i].x * k, cv[i].y * k, cv[i].z * k);

    LGT_DisableAll();

    for (i = 0; i < 4; i++) {
        LGT_Enable(game->chara_lgt[i]);
    }

    if (lod) {
        LGT_Enable(game->chara_lgt[4]);
    }
}

/*
================
game_DrwPlayer

Draws the players. In singles, each is drawn once more with light 5 alone, without textures, and added to the picture: the
highlights. Then come the hair and the racket in the same way
================
*/
void game_DrwPlayer(Game *game)
{
    RwFrame *frame;
    MagMtx *mtx;
    int i;
    int j;
    int h;
    int lod;
    int racket_lod;
    int t;    // unused
    int alpha;    // unused
    int face;
    int spec_sw;
    void *tmp_p;    // unused
    RhSkinAnimSkin *skin;
    RhSkinAnimSkin *skin0;
    RpClump *cp;
    MagVec v;
    float nc;
    static int head_bone_no = 21;
    static int rpt_cnt = 0;    // not used
    static float lgt_ang = 0.0f;    // not used
    static int spec = 71;
    static RwRGBA col = { 255, 255, 255, 254 };
    static char *hair_tbl[16][10] = {
        { "b_hair", "b_hairb" },
        { NULL },
        { "c_hair1", "c_hair1b" },
        { "s_hair", "s_hairb" },
        { "m_hair1", "m_hair1b" },
        { "l_hair", "l_hairb" },
        { "n_hair", "n_hairb" },
        { "r_hair1", "r_hair1b" },
        { "d_hair1", "d_hair1b", "d_hair3", "d_hair3b", "d_matu1", "d_matu1b" },
        { "o_hair2", "o_hair2b", "o_hair3", "o_hair3b", "o_matu1", "o_matu1b" },
        { "p_hair2", "p_hair2b", "p_hair3", "p_hair3b", "p_hair4", "p_hair4b", "p_matu1", "p_matu1b" },
        { "j_hair", "j_hairb", "j_hair2", "j_hair2b", "j_hair3", "j_hair3b", "j_matu1", "j_matu1b" },
        { "y_hair1", "y_hair1b", "y_hair3", "y_hair3b", "y_hair4", "y_hair4b", "y_matu1", "y_matu1b" },
        {
            "k_hair2", "k_hair2b", "k_hair3", "k_hair3b", "k_hair4", "k_hair4b", "k_hair5", "k_hair5b", "k_matu1",
            "k_matu1b"
        },
        { "g_hair2", "g_hair2b", "g_hair3", "g_hair3b", "g_matu1", "g_matu1b" },
        { "h_hair2", "h_hair2b", "h_hair3", "h_hair3b", "h_hair4", "h_hair4b", "h_matu1", "h_matu1b" }
    };

    Mem_SetType(-13);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDINVSRCALPHA);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *) rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *) FALSE);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *) TRUE);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *) TRUE);

    for (i = 0; i < game->plyr_num; i++) {
        lod = game->chara_lod[i];
        if (game->phase == 33) {
            if (i == game->rply_plyr_no) {
                racket_lod = 2;
            } else {
                racket_lod = 1;
            }
        } else {
            racket_lod = lod ? 1 : 0;
        }
        skin = game->panm[i].skin[lod ? 1 : 0];
        game->prev_lod[i] = lod;
        frame = RpAtomicGetFrame(skin->atomic);
        if (!frame) {
            continue;
        }
        mtx = RwFrameGetMatrix(frame);
        if (!mtx) {
            continue;
        }

        if (game->game_mode == 0) {
            nc = 1.0f;
        } else {
            nc = game->phase != 31 && i == game->rply_plyr_no ? 0.3f : 0.7f;
        }
        if (!UTL_IsInScreen(&game->plyr[i].p, 2.0f, nc)) {
            continue;
        }
        if (lod) {
            *mtx = *RwFrameGetMatrix(RpAtomicGetFrame(game->panm[i].skin[0]->atomic));
            RwMatrixUpdate(mtx);
            RwFrameUpdateObjects(frame);

            skin0 = game->panm[i].skin[0];
            frame = RhSkinFrameGetFrame(skin0, head_bone_no);
            SET_VECTOR(&v, 0.86f, -1.0f, 0.0f);
            RwV3dTransformVectors(&v, &v, 1, RwFrameGetMatrix(frame));

            LGT_SetDir(game->chara_lgt[4], v.x, v.y, v.z);
        }

        if (game->disp_sw) {
            game_SetCharaLight(game, lod);
            RpAtomicRender(skin->atomic);
        }

        spec_sw = game->disp_sw;
        if (!game->is_singles) {
            spec_sw = 0;
        } else {
            if (game->plyr[i].save.face == 14 || !CORT_IsOutdoor(game->cort.type)) {
                if (game->cur_calg->alg_no == 11 || game->cur_calg->alg_no == 10 || game->cur_calg->alg_no == 7) {
                    spec_sw = 0;
                }
            }
        }
        if (spec_sw && game->disp_sw) {
            RwSurfaceProperties prop;

            LGT_DisableAll();

            LGT_Enable(game->chara_lgt[5]);

            RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDONE);
            UTL_RemoveDffTex(skin->atomic);

            prop = *_rpGeometryGetSurfaceProperties(skin->atomic->geometry);
            prop.diffuse = spec / 128.0f;
            _rpGeometrySetSurfaceProperties(skin->atomic->geometry, &prop);
            UTL_AtomicColorChange(skin->atomic, &col);

            RpAtomicRender(skin->atomic);
            UTL_RecoverDffTex(skin->atomic);
            UTL_RecoverAtomicColor(skin->atomic);
            prop.diffuse = 1.0f;
            _rpGeometrySetSurfaceProperties(skin->atomic->geometry, &prop);
            RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDINVSRCALPHA);
        }

        for (j = 0; j < 2; j++) {
            if (j == 0) {
                if (lod == 0) {
                    continue;
                }
                cp = game->hair_clump[i];
            } else {
                cp = game->racket_clump[i][racket_lod];
            }
            if (cp) {
                frame = RpClumpGetFrame(cp);
                mtx = RwFrameGetMatrix(frame);
                *mtx = *RwFrameGetMatrix(RhSkinFrameGetFrame(game->panm[i].skin[0], j == 0 ? 21 : 8));
                RwMatrixUpdate(mtx);
                RwFrameUpdateObjects(frame);
                if (game->disp_sw) {
                    game_SetCharaLight(game, lod);
                    RpClumpRender(cp);
                }
                if (!spec_sw) {
                    continue;
                }
                if (j == 1 && racket_lod != 2) {
                    continue;
                }
                LGT_DisableAll();
                LGT_Enable(game->chara_lgt[5]);
                RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDONE);
                face = game->plyr[i].save.face;
                if (j == 0) {
                    for (h = 0; h < 10; h += 2) {
                        if (hair_tbl[face][h]) {
                            UTL_ChangeTexClumpOne(cp, hair_tbl[face][h], hair_tbl[face][h + 1]);
                        }
                    }
                } else {
                    UTL_RemoveDffTex(skin->atomic);
                }

                UTL_ChangeColor(cp, &col);
                if (game->disp_sw) {
                    RpClumpRender(cp);
                }

                if (j == 0) {
                    for (h = 0; h < 10; h += 2) {
                        if (hair_tbl[face][h]) {
                            UTL_ChangeTexClumpOne(cp, hair_tbl[face][h + 1], hair_tbl[face][h]);
                        }
                    }
                } else {
                    UTL_RecoverDffTex(skin->atomic);
                }
                UTL_RecoverAtomicColor(skin->atomic);
                RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDINVSRCALPHA);
            }
        }
    }
    LGT_DisableAll();
    Mem_ReturnType();
}

/*
================
game_DrwBallProc

Draws the ball and those of the ball machine. While inchiki_ball_timer runs, the place comes from antcp_ball
================
*/
void game_DrwBallProc(Game *game)
{
    BALL *b;
    int i;
    float hl;    // unused
    float hh;    // unused
    float yk;    // unused
    PLYR *plyr;    // unused
    RpAtomic *at;    // unused

    if (!game->disp_sw) {
        return;
    }
    if (game->phase == 30) {
        return;
    }
    if (game->inchiki_ball_timer == 0) {
        if (game->phase == 33) {
            game_DrwBallForBallBoy(game, &game->ball.p, &game->ball.r, 255, 1.0f);
        } else {
            float scale;

            scale = 1.0f;
            if (game->game_mode == 3) {
                scale = 1.5f;
            }
            game_DrwBall(game, &game->ball.p, &game->ball.r, game->ball.color, 255, scale);

            if (game->ball.time >= 5) {
                game_DrwBallBlur(game, &game->ball);
            }
            for (i = 0; i < 8; i++) {
                b = &game->hit_ball[i];
                if (b->time >= 0) {
                    game_DrwBall(game, &b->p, &b->r, b->color, 255, 1.0f);
                    game_DrwBallBlur(game, b);
                }
            }
        }
    } else {
        game_DrwBall(game, &game->antcp_ball->p, &game->antcp_ball->r, game->antcp_ball->color, 255, 1.0f);
    }
}

/*
================
game_DrwShadow

Draws all shadows. They go only into the alpha of the picture, so that those that overlap aren't darker; then a black box
darkens the picture by that alpha
================
*/
void game_DrwShadow(Game *game)
{
    BALL *b;
    int i;

    Mem_SetType(-13);
    LGT_DisableAll();
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *) TRUE);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *) FALSE);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *) TRUE);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *) rwBLENDZERO);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDONE);
    Spr_DrawBoxFill(0.0f, 0.0f, 1.0f, 640.0f, 512.0f, 0, 0, 0, 0);
    game_DrwPlayerShadow(game);
    if (game->game_mode == 5) {
        game_MusicDrwTgtShadow(game);
    }
    if (game->phase == 33 && game->emotion_ball_stat) {
        game_DrwBallShadow(game, &game->antcp_ball->p);
    } else if (game->demo_flag) {
        game_DrwBallShadow(game, &game->ball.p);
    } else if (game->phase != 33 && game->ball.stat && game->ball.stat != 2) {
        game_DrwBallShadow(game, &game->ball.p);
    }
    for (i = 0; i < 8; i++) {
        b = &game->hit_ball[i];
        if (b->time >= 0) {
            game_DrwBallShadow(game, &b->p);
        }
    }

    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *) rwBLENDZERO);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDINVDESTALPHA);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *) TRUE);
    Spr_DrawBoxFill(0.0f, 0.0f, 1.0f, 640.0f, 512.0f, 0, 0, 0, 0);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *) FALSE);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *) TRUE);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *) TRUE);
    Mem_ReturnType();
}

/*
================
game_DrwSpecGround

A shine on the ground that depends on where the camera is. Not used
================
*/
void game_DrwSpecGround(Game *game)
{
    RwIm3DVertex v3d[4];
    MagVec p[4];
    int i;
    int col[4];
    float r;

    RwRenderStateSet(rwRENDERSTATESHADEMODE, (void *) rwSHADEMODEGOURAUD);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *) TRUE);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *) rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDONE);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *) FALSE);
    SET_VECTOR(&p[0], -15.0f, 0.0f, -21.0f);
    SET_VECTOR(&p[1], -15.0f, 0.0f, 21.0f);
    SET_VECTOR(&p[2], 15.0f, 0.0f, 21.0f);
    SET_VECTOR(&p[3], 15.0f, 0.0f, -21.0f);
    for (i = 0; i < 4; i++) {
        r = game->cur_cam->p.z + game->cur_cam->p.x;
        r += i * 45 + game->cur_cam->r.y * 4.0f;
        while (r >= 180.0f) {
            r -= 360.0f;
        }
        while (r < -180.0f) {
            r += 360.0f;
        }
        r = fabsf(r) / 180.0f;
        r *= r * r;
        col[i] = (int) (r * 250.0f);
        RwIm3DVertexSetRGBA(&v3d[i], col[i], col[i], col[i], 64);
    }
    for (i = 0; i < 4; i++) {
        RwV3dAdd(&p[i], &p[i], RpWorldGetOrigin(Rwutl_GetWorld()));
        RwIm3DVertexSetPos(&v3d[i], p[i].x, p[i].y, p[i].z);
    }
    if (RwIm3DTransform(v3d, 4, NULL, 0)) {
        RwIm3DRenderPrimitive(rwPRIMTYPETRIFAN);
    }
    RwIm3DEnd();

    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *) TRUE);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDINVSRCALPHA);
}

/*
================
game_CaptureToRaster

Copies the picture that UTL_CaptureRawMem has fetched into cap_raster: 640 x 256 pixels, every second line, from 24 bits to 16.
Returns -1 if there is none

The original has assembly in the inner loop, too: 20 of these 29 instructions are multimedia ones, which C can't give (AGENTS.md,
R18). The instructions are the original's; how they are laid out and their comments are ours
================
*/
int game_CaptureToRaster(Game *game)
{
    register unsigned int *s32;
    register unsigned long *d64;
    register int x;
    register int y;
    // a register with a constant value leaves no debug record: the name is that of December 2001
    register unsigned long or_data = 0x8000800080008000;
    void *img;

    img = UTL_CaptureChk();
    if (!img) {
        return -1;
    }
    RwRasterLock(game->cap_raster, 0, rwRASTERLOCKWRITE | rwRASTERLOCKREAD);

    d64 = (unsigned long *) game->cap_raster->cpPixels;
    s32 = img;
    y = 256;
    do {
        x = 160;
        do {
            __asm__ volatile(
                // three words are four pixels of 24 bits
                "lwu    $7, 0(%0)\n"
                "mtsab  $0, 14\n"
                "lwu    $8, 4(%0)\n"
                "lwu    $9, 8(%0)\n"
                "pextlw $6, $9, $7\n"
                "pextlw $6, $8, $6\n"
                // one pixel in each word: $6 has the first, $7, $8 and $9 have the others, shifted by 8, 16 and 24 bits
                "qfsrv  $8, $6, $0\n"
                "dsll   $7, $6, 8\n"
                "nop\n"
                "nop\n"
                "mtsab  $0, 13\n"
                "qfsrv  $9, $6, $0\n"
                "li     $4, 0x00FFFFFF\n"
                "pand   $6, $6, $4\n"
                "mtsah  $0, 6\n"
                "qfsrv  $4, $4, $0\n"
                "pand   $7, $7, $4\n"
                "qfsrv  $4, $4, $0\n"
                "pand   $8, $8, $4\n"
                "qfsrv  $4, $4, $0\n"
                "pand   $9, $9, $4\n"
                "por    $6, $6, $7\n"
                "por    $6, $6, $8\n"
                "por    $6, $6, $9\n"
                // to 5 bits a colour, and four pixels into 64 bits
                "ppac5  $6, $6\n"
                "ppach  $5, $6, $6\n"
                "por    $5, $5, %1\n"
                "sd     $5, 0(%2)\n"
                :
                : "r" (s32), "r" (or_data), "r" (d64)
                : "$4", "$5", "$6", "$7", "$8", "$9");
            d64++;
            s32 += 3;
        } while (--x);
        d64 += 96;
        s32 += 480;
    } while (--y);
    RwRasterUnlock(game->cap_raster);

    return 0;
}

/*
================
game_WinkExec

Lets the man whose emotion is shown (phase 33) wink now and then: a texture of wink_tbl in each frame, shut and open again.
The return at the top turns it off

What follows the return leaves no instructions, but its message is in the executable, "tex not found.", which game_WinkTerm
shares. The statements are those of December 2001, which has the same return, on line 2492, and the same number of lines.
guess: they are unchanged
================
*/
void game_WinkExec(Game *game)
{
    static OneTexConv otc;
    int pl;
    int face;
    int idx;

    return;

    if (game->phase != 33) {
        return;
    }

    pl = game->rply_plyr_no;
    if (!PLYR_IsMale(&game->plyr[pl])) {
        return;
    }
    if (game->wink_cnt < 0) {
        if (game->chara_lod[pl] == 1) {
            if (--game->wink_timer <= 0) {
                game->wink_cnt = 0;
            }
        }
        return;
    }
    face = game->plyr[pl].save.face;
    idx = game->wink_cnt < 4 ? game->wink_cnt : 6 - game->wink_cnt;
    strcpy(otc.src_name, wink_tbl[face][idx]);
    game->wink_cnt++;
    idx = game->wink_cnt < 4 ? game->wink_cnt : 6 - game->wink_cnt;
    idx = game->wink_cnt < 4 ? game->wink_cnt : 6 - game->wink_cnt;
    otc.dst_tex = Rwutl_TexDictionaryFindNamedTexture(wink_tbl[face][idx]);
    if (!otc.dst_tex) {
        DBG_FatalErr("tex not found.", wink_tbl[face][idx], (void *) game->wink_cnt, NULL);
    }
    TEX_ChangeOneTexAtomic(game->panm[pl].skin[1]->atomic, &otc);
    if (game->wink_cnt >= 6) {
        game->wink_cnt = -1;
        game->wink_timer = RANDOM() % 50 + 10;
    }
}

/*
================
game_WinkTerm

Gives the player the texture with open eyes back. Turned off like game_WinkExec, on line 2537 of 2001
================
*/
void game_WinkTerm(Game *game)
{
    static OneTexConv otc;
    int pl;
    int face;
    int idx;

    return;

    if (game->wink_cnt < 0) {
        return;
    }
    pl = game->rply_plyr_no;
    face = game->plyr[pl].save.face;
    idx = game->wink_cnt < 4 ? game->wink_cnt : 6 - game->wink_cnt;
    strcpy(otc.src_name, wink_tbl[face][idx]);
    otc.dst_tex = Rwutl_TexDictionaryFindNamedTexture(wink_tbl[face][0]);
    if (!otc.dst_tex) {
        DBG_FatalErr("tex not found.", wink_tbl, NULL, NULL);    // BUG: the table, not the name
    }
    TEX_ChangeOneTexAtomic(game->panm[pl].skin[1]->atomic, &otc);
    game->wink_cnt = -1;
}

/*
================
game_DelTimerSprTsk

Ends the displays that go away after a time
================
*/
void game_DelTimerSprTsk(Game *game)
{
    TSK_FuncDel(game_SprTskDispSituation);
    TSK_FuncDel(game_SprTskDispPoint);
    TSK_FuncDel(game_SprTskDispServiceSpeed);
}

/*
================
game_SetForceLowPoly

Leaves the better model to the two players nearest to the camera. With some cameras the player
they show counts as nearer, and in doubles so does the partner
================
*/
void game_SetForceLowPoly(Game *game)
{
    float d;
    float min[2];
    int min_idx[2];
    int i;
    int j;

    min[0] = min[1] = 999.0f;
    min_idx[0] = -1;
    min_idx[0] = -1;    // BUG: probably meant for min_idx[1], which gets no value here
    for (i = 0; i < game->plyr_num; i++) {
        if (game->chara_lod[i] == 0) {
            d = 999.0f;
            continue;
        } else if (game->phase == 33 && i == game->rply_plyr_no) {
            d = 0.0f;
        } else if (!UTL_IsInScreen(&game->plyr[i].p, 2.0f, 0.7f)) {
            d = 999.0f;
        } else {
            d = Magvec_GetDistance(&game->plyr[i].p, &game->cur_cam->p);
            j = game->cur_calg->alg_no;
            if (j == 13 || j == 1 || j == 6 || j == 17) {
                if (i == game->rply_plyr_no) {
                    d *= 0.3f;
                } else if (!game->is_singles) {
                    if (i == (game->rply_plyr_no ^ 1)) {
                        d *= 0.7f;
                    }
                }
            }
        }
        if (d < min[1]) {
            if (d < min[0]) {
                min[1] = min[0];
                min_idx[1] = min_idx[0];
                min[0] = d;
                min_idx[0] = i;
            } else {
                min[1] = d;
                min_idx[1] = i;
            }
        }
    }
    for (i = 0; i < game->plyr_num; i++) {
        if (game->chara_lod[i]) {
            if (i != min_idx[0] && i != min_idx[1]) {
                game->chara_lod[i] = 0;
            }
        }
    }
}

/*
================
game_DrwInGame

Draws the match. mode is 0 in play and 2 in replays and emotions, which makes no difference
================
*/
void game_DrwInGame(Game *game, int mode)
{
    int i;
    int cnt;
    int alpha;
    static RwUInt32 FogColor = 0xFFFFFFFF;    // not used
    static RwReal FogDensity = 0.02f;    // not used
    MagVec v;    // unused
    MagVec p;    // unused
    float k;
    float d;
    static float kk = 294.0f;
    BOOL force_empty;
    static MagVec pos = { 0.0f, 3.0f, 0.0f };    // not used
    static MagVec ang = { 0.0f, 0.0f, 0.0f };    // not used

    LGT_DisableAll();

    Timer_Start(5);
    Mem_SetType(-13);
    game_DrwCourt(game);
    game_DrwScope(game);
    Mem_ReturnType();
    Timer_End(5);
    LGT_DisableAll();
    Timer_Start(6);
    force_empty = 0;

    for (i = 0; i < game->plyr_num; i++) {
        game_DrwPlayerPreProc(game, i);
    }
    for (i = 0; i < game->plyr_num; i++) {
        game->chara_lod[i] = game_GetCharaLod(game, i);
    }
    if (game->phase == 33 && game->wink_cnt >= 0) {
        game->chara_lod[game->rply_plyr_no] = 1;
    }
    for (i = cnt = 0; i < game->plyr_num; i++) {
        if (game->chara_lod[i]) {
            cnt++;
        }
    }
    if (cnt >= 3) {
        game_SetForceLowPoly(game);
    }
    game_DrwShadow(game);
    Timer_End(6);
    Timer_Start(7);

    if (game->game_mode == 5) {
        game_MusicDrwTgt(game);
    }

    if (game->game_mode == 3) {
        game_ColorDrw(game);
    }

    game_DrwPlayer(game);
    game_DrwBoy(game);
    game_DrwHead(game);
    Timer_End(7);
    i = !(game->pause_mode & 1);
    TSK_Exec(6, i);

    LGT_DisableAll();
    game_DrwBallProc(game);
    game_LenzFlare(game);
    if (game->phase == 33 && game->emotion_ball_stat) {
        game_DrwEmotionBall(game);
    }
    if (mode == 0 || mode == 2) {
        Spr_SetDefaultRenderState();
        Timer_Start(8);
        i = !(game->pause_mode & 1);
        if (!game->hide_game2d_flag) {
            game_DrwChargeBox(game);
            TSK_Exec(1, i);
            Layout_DispAll();
        }
        TSK_Exec(2, i);
        Timer_End(8);
        Timer_Start(9);
        TSK_Exec(4, i);
        Timer_End(9);
        Timer_Start(10);
        Spr_SetDefaultRenderState();
        if (game->pause_mode == 1) {
            if (!game->hide_game2d_flag) {
                game_SprDispPauseMenu(game);
            }
        } else if (game->phase == 30) {
            // nothing under this test in the release
        } else if (game->game_mode == 0) {
            if (game->trng_skip_ok) {
                alpha = game->timer * 8 & 0x1FF;
                if (alpha >= 256) {
                    alpha = 511 - alpha;
                }
                Spr_NormSpr(Spr_GetSprInfoByName("info"), 424.0f, 24.0f, 0.0f, alpha);
                Spr_NormSpr(Spr_GetSprInfoByName(game->trng_level < 11 ? "info1" : "info2"), 484.0f, 24.0f, 0.0f,
                        alpha);
            }
        } else if (game->phase == 31 && game->next_phase < 0 && !game->hide_game2d_flag) {
            game_SprDispPoint(game);
        }

        if (game->next_phase < 0 && (game->phase == 31 || game->phase == 32 || game->phase == 33)) {
            TSK_Exec(3, 60 / MAIN_GetFPS());
        }
        if (game->game_mode == 0 && *game->kwin.string) {
            d = 30.0f;
            k = 1.5f;
            Spr_ScaleSpr(Spr_GetSprInfoByName("mesw01"), 18.0f, 359.0f - d, 0.0f, 0.0f, 0.0f, 1.0f, k, 0, 255);
            Spr_ScaleSpr(Spr_GetSprInfoByName("mesw03"), 614.0f, 359.0f - d, 0.0f, 0.0f, 0.0f, 1.0f, k, 0, 255);
            Spr_ScaleSpr(Spr_GetSprInfoByName("mesw02"), 26.0f, 359.0f - d, 0.0f, 0.0f, 0.0f, kk, k, 0, 255);
            Spr_NormSpr(&game->kwin.sprite, 32.0f, 368.0f - d, 0.0f, 255);
        }

        Timer_End(10);
    }
}

/*
================
game_DrwDiscon

Tells the user that a pad is missing, in the phases where one is needed
================
*/
void game_DrwDiscon(Game *game)
{
    int i;
    int j;

    switch (game->phase) {
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
    case 16:
    case 17:
    case 18:
    case 19:
    case 20:
    case 21:
    case 22:
    case 31:
    case 34:
    case 35:
    case 36:
    case 37:
    case 38:
    case 39:
        if (!game->demo_flag) {
            if (game->discon < 0) {
                if (game->phase == 31) {
                    j = MAX(1, game->plyr_num - game->cpu_num);
                } else {
                    j = 1;
                }
                for (i = 0; i < j; i++) {
                    if (!IPT_IsConnect(i)) {
                        game->discon = i;
                        break;
                    }
                }
            }

            if (game->discon >= 0) {
                RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *) FALSE);
                Spr_DrawBoxFill(0.0f, 0.0f, 1.0f, 640.0f, 512.0f, 0, 0, 0, 200);
                Spr_NormSpr(Spr_GetSprInfoByName("control"), 160.0f, 200.0f, 1.0f, 255);
            }
        }
        break;
    default:
        game->discon = -1;
        break;
    }
}

/*
================
game_InitCam

Four views for play, one for everything else, and the one of the developers
================
*/
void game_InitCam(Game *game)
{
    Cam *cam;
    Calg *calg;
    int i;
    static int calg_no[6] = { 0, 10, 12, 11, -2, -3 };

    for (i = 0; i < 6; i++) {
        cam = &game->cam[i];
        calg = &game->calg[i];
        CAM_Init(cam, i);
        CAM_SetNearClip(cam, 1.0f);
        CAM_SetFarClip(cam, 120.0f);
        CALG_Init(calg, cam);
        calg->ptr[0] = game;
        calg->tgt_p = &game->ball.p;
        calg->tgt_v = &game->ball.v;
        calg->tgt_r = &game->ball.r;
        SET_VECTOR(&calg->wk_v0, 0.0f, 0.0f, 0.0f);
        SET_VECTOR(&calg->wk_v1, 0.0f, 0.0f, 0.0f);
        SET_VECTOR(&cam->p, 0.0f, 10.0f, 29.0f);
        SET_VECTOR(&cam->r, 21.0f, 180.0f, 0.0f);
        calg->next_alg_no = calg_no[i];
    }
    if (game->cam_idx_in_game >= 4) {
        game->cam_idx_in_game = 0;
    }
    game_CamSetCurIdx(game, game->cam_idx_in_game);
    CAM_SetCurrent(game->calg[game->cam_idx].cam);
}

/*
================
game_DrwTermDispTsk

Ends all tasks that draw
================
*/
void game_DrwTermDispTsk(Game *game)
{
    static int tsk_type[9] = { 1, 2, 3, 4, 5, 6, 8, 7, -1 };
    int i;
    int j;

    for (i = 0;; i++) {
        j = tsk_type[i];
        if (j < 0) {
            break;
        }
        TSK_TypeDel(j);
        TSK_Exec(j, 0);
    }
}

/*
================
game_DrwTermDispCourt
================
*/
void game_DrwTermDispCourt(Game *game)
{
    GameCourtTex *ct;
    int i;
    int j;

    UTL_ReleasePrelitBuf();
    for (i = 0; i < 40; i++) {
        Rwutl_ClumpDestroy(game->court_clump[i]);
        game->court_clump[i] = NULL;
    }
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 6; j++) {
            Rwutl_ClumpDestroy(game->head_clump[i][j]);
            game->head_clump[i][j] = NULL;
        }
    }
    for (i = 0; i < 3; i++) {
        if (game->boy_skin[i]) {
            RhSkinAnimSkinDestroy(game->boy_skin[i]);
            game->boy_skin[i] = NULL;
        }
    }

    ct = game_GetCourtTexTbl(game);

    for (i = 0;; i++) {
        if (!ct[i].name) {
            break;
        }
        UTL_ReleasePreLoadTexOne(ct[i].name);
    }

    for (i = 0; i < 6; i++) {
        LGT_Destroy(game->court_lgt[i]);
        game->court_lgt[i] = NULL;
    }

    for (i = 0; i < 6; i++) {
        Rwutl_ClumpDestroy(game->ato_clump[i]);
        game->ato_clump[i] = NULL;
    }
    UTL_ReleasePreLoadTexOne("ato");

    for (i = 0; i < 8; i++) {
        Rwutl_ClumpDestroy(game->cly_smk_clump[i]);
        game->cly_smk_clump[i] = NULL;
    }
    UTL_ReleasePreLoadTexOne("raise");
    UTL_ReleasePreLoadTexOne("turf");

    for (i = 0; i < 8; i++) {
        Rwutl_ClumpDestroy(game->cly_smk_clump2[i]);
        game->cly_smk_clump2[i] = NULL;
    }
    UTL_ReleasePreLoadTexOne("step");

    if (game->game_mode == 0) {
        Rwutl_ClumpDestroy(game->sv_box_clump);
        game->sv_box_clump = NULL;
    }
}

/*
================
game_DrwTermDispPlyr

arcade_cont keeps player 0
================
*/
void game_DrwTermDispPlyr(Game *game, BOOL arcade_cont)
{
    int i;
    int j;
    void *tmp_p;    // unused

    i = arcade_cont ? 1 : 0;
    for (; i < game->plyr_num; i++) {
        for (j = 0; j < 2; j++) {
            if (game->panm[i].skin[j]) {
                RhSkinAnimSkinDestroy(game->panm[i].skin[j]);
                game->panm[i].skin[j] = NULL;
            }
        }

        for (j = 0; j < 4; j++) {
            RpClump *cp;    // unused

            if (j == 0) {
                Rwutl_ClumpDestroy(game->hair_clump[i]);
                game->hair_clump[i] = NULL;
            } else {
                Rwutl_ClumpDestroy(game->racket_clump[i][j - 1]);
                game->racket_clump[i][j - 1] = NULL;
            }
        }
    }
}

/*
================
game_DrwTermDispBall
================
*/
void game_DrwTermDispBall(Game *game)
{
    static char str[16];
    int i;
    int j;    // unused

    Rwutl_ClumpDestroy(game->ball_clump[0]);
    Rwutl_ClumpDestroy(game->ball_clump[1]);
    Rwutl_ClumpDestroy(game->ball_blur_clump);
    Rwutl_ClumpDestroy(game->ball_sdw_clump);
    Rwutl_ClumpDestroy(game->ball_efct_clump);
    Rwutl_ClumpDestroy(game->lenz_clump);
    Rwutl_ClumpDestroy(game->scope_clump);

    strcpy(str, "hit1");
    for (i = 0; i < 8; i++) {
        str[3] = i + '1';
        Spr_Delete(Spr_GetSprInfoByName(str));    // the release of 2001 has a message if there is none

        UTL_ReleasePreLoadTexOne(str);
    }
    UTL_ReleasePreLoadTexOne("flash");
    UTL_ReleasePreLoadTexOne("lenz");
    UTL_ReleasePreLoadTexOne("ball1");
    UTL_ReleasePreLoadTexOne("mizo");
    game->ball_clump[0] = game->ball_clump[1] = game->ball_blur_clump = game->ball_sdw_clump = NULL;
}

/*
================
game_DrwReleaseCharaTex

Frees a player's textures. Those of a face are freed with the first player who has it
================
*/
void game_DrwReleaseCharaTex(Game *game, int plyr_no)
{
    TexConvTbl *tc_tbl;    // unused in the original as well: the debug info and the stack frame have it
    char **tex_tbl;
    char *tex_name;
    char str[16];
    RwTexture *tex;    // unused as well
    char **wear_tbl;
    char **racket_tbl;
    int i;    // unused as well
    int j;
    int cn;
    int cnt;    // unused as well
    int sex;

    cn = game->plyr[plyr_no].save.face;
    sex = PLYR_IsMale(&game->plyr[plyr_no]) ? 0 : 1;
    wear_tbl = game_GetWearTbl(sex);
    racket_tbl = game_GetRacketTbl();

    for (j = 0;; j++) {
        if (!wear_tbl[j]) {
            break;
        }
        strcpy(str, wear_tbl[j]);
        str[0] = PLYR_GetInitial(cn);
        if (game->same_face_no[plyr_no] > 0) {
            str[1] = game->same_face_no[plyr_no] + '0';
        }
        if (UTL_ReleasePreLoadTexOne(str) < 0) {
            // nothing under this test in the release; 2001, line 2982: "wear tex release err(%s)\n", str
        }
    }

    for (j = 0;; j++) {
        if (!racket_tbl[j]) {
            break;
        }
        strcpy(str, racket_tbl[j]);
        str[0] = PLYR_GetInitial(cn);
        if (game->same_face_no[plyr_no] > 0) {
            str[1] = game->same_face_no[plyr_no] + '0';
        }
        if (UTL_ReleasePreLoadTexOne(str) < 0) {
            // nothing under this test in the release; 2001, line 2996: "racket tex release err(%s)\n", str
        }
    }

    if (game->same_face_no[plyr_no] == 0) {
        tex_tbl = game_GetCharaTexTbl(cn);

        for (j = 1;; j++) {
            tex_name = tex_tbl[j];
            if (!tex_name) {
                break;
            }
            strcpy(str, tex_name);
            if (UTL_ReleasePreLoadTexOne(str) < 0) {
                // nothing under this test in the release; 2001, line 3010: "plyr tex release err(%s)\n", str
            }
        }
    }

    strcpy(str, "a_128");
    str[0] = PLYR_GetInitial(cn);
    if (game->same_face_no[plyr_no] > 0) {
        str[1] = game->same_face_no[plyr_no] + '0';
    }
    if (UTL_ReleasePreLoadTexOne(str) < 0) {
        // nothing under this test in the release; 2001, line 3027: "low-poly tex release err(%s)\n", str
    }
}

/*
================
game_DrwInit

Does the next step of loading: 0 for the menus only, 1 everything, 2 only the opponent (world tour), 3 the court and the
sprites, which follows 1 and 2. 5 means ready
================
*/
void game_DrwInit(Game *game)
{
    void *map;    // unused
    void *p;    // unused
    int j;    // unused

    switch (game->drw_init_stat) {
    case 0:
        Mem_SetType2(36);
        Rwutl_TexDictionaryDestroy();
        Rwutl_TexDictionaryCreate();
        Mem_ReturnType2();
        game_InitCam(game);
        SkinAnimCompCacheInit();
        if (!game->boot) {
            game->control_tex = UTL_LoadTim2Tex(game_GetDirFileName2(""), "control", 0, 0.0f, 0);
            Spr_SetSprite(game->control_tex->raster, "control");
        }
        game->load_ball_end = 0;
        game->drw_init_stat = 5;
        break;
    case 1:
        game_InitCam(game);
        Mem_SetType2(1);
        game_LoadBall(game);
        Mem_SetType2(2);

        game->cap_spr = Spr_SetSprite(game->cap_raster, "capture");
        game->cap_spr->w = 640.0f;
        game->cap_spr->h = 256.0f;

        Mem_SetType2(5);
        game_InitCharaLight(game);

        Mem_SetType2(4);
        game_LoadPlyr(game, 0);

        game->load_ball_end = 1;

        game->drw_init_stat = 3;
        Mem_ReturnType2();
        break;
    case 2:
        Mem_SetType2(4);
        game_LoadPlyr(game, 1);
        Mem_ReturnType2();
        game->drw_init_stat = 3;
        break;
    case 3:
        SkinAnimCompCacheTerm();
        SkinAnimCompCacheInit();
        Mem_SetType2(6);
        game_LoadCourt(game);
        Mem_ReturnType2();

        Mem_SetType2(2);
        game_LoadOnGameSpr(game);
        Mem_ReturnType2();
        if (game->game_mode == 5) {
            game_MusicInitDrw(game);
        }
        if (game->game_mode == 0) {
            Mem_SetType2(41);
            game_TrainingSelInit(game);
            game_DispTrSprite(game);
            Mem_ReturnType2();
        }
        game_InitCam(game);
        *game->kwin.string = '\0';
        game->disp = 1;
        game->drw_init_stat = 5;
        break;
    }
}

/*
================
game_DrwTerm

Frees everything
================
*/
void game_DrwTerm(Game *game)
{
    int i;
    int j;    // unused

    game->disp = 0;
    game_DrwTermDispTsk(game);
    if (game->game_mode == 0) {
        game_DeleteTrSprite();
    } else if (game->game_mode == 5) {
        game_MusicTermDrw(game);
    } else if (game->game_mode == 4) {
        game_DeleteTeSprite();
    } else if (game->game_mode == 3) {
        game_ColorDeleteSprite(game);
    }

    if (game->control_tex) {
        RwTextureDestroy(game->control_tex);
        game->control_tex = NULL;
    }

    Spr_DeleteAll();
    LGT_DestroyAll();
    i = UTL_ReleasePreLoadTex();    // how many textures are left. Only the release of 2001 prints it

    for (i = 0; i < 6; i++) {
        game->calg[i].next_alg_no = -2;
        CAM_Term(&game->cam[i]);
    }
    *game->kwin.string = '\0';
    game->cur_calg = NULL;
    game->cur_cam = NULL;

    RwResourcesEmptyArena();

    game->movie_no = 0;

    game->drw_init_stat = 0;

    game_DispMemInfo();
}

/*
================
game_DispBlackScreen
================
*/
void game_DispBlackScreen(Game *game)
{
    Cam cam;

    CAM_Init(&cam, 0);
    CAM_SetCurrent(&cam);
    CAM_Clear();
    CAM_Begin();
    CAM_End();
    CAM_ShowRaster();
    CAM_Term(&cam);
    RwResourcesEmptyArena();
}

/*
================
game_ResetCalg

Makes all cameras stand still, except the developers'
================
*/
void game_ResetCalg(Game *game)
{
    int i;

    for (i = 0; i < 6; i++) {
        if (game->calg[i].alg_no != -3) {
            game->calg[i].next_alg_no = -2;
        }
    }
    game_CamSetCurIdx(game, 0);
}

/*
================
game_DrwTermArcadeContinue

Frees the court and the opponent before the next match of the world tour
================
*/
void game_DrwTermArcadeContinue(Game *game)
{
    game->disp = 0;
    game_DrwTermDispTsk(game);
    game_EraseOnGameSpr(game);
    Layout_TermData();
    game_DrwTermDispCourt(game);
    game_DrwTermDispPlyr(game, 1);
    game_DrwReleaseCharaTex(game, 1);
    SkinAnimCompCacheTerm();
    SkinAnimCompCacheInit();
    game_ResetCalg(game);
    *game->kwin.string = '\0';

    RwResourcesEmptyArena();
}

/*
================
game_DrwTermExbition

Frees the match: the court, the players, the ball and the displays
================
*/
void game_DrwTermExbition(Game *game)
{
    int i;

    game->disp = 0;
    game_DrwTermDispTsk(game);
    game_EraseOnGameSpr(game);
    game_DrwTermDispCourt(game);
    game_DrwTermDispPlyr(game, 0);
    for (i = game->plyr_num - 1; i >= 0; i--) {
        game_DrwReleaseCharaTex(game, i);
    }
    SkinAnimCompCacheTerm();
    SkinAnimCompCacheInit();
    game_DrwTermDispBall(game);
    Layout_TermData();
    game_ResetCalg(game);
    *game->kwin.string = '\0';

    RwResourcesEmptyArena();
}

/*
================
game_DrwExec

Draws one picture
================
*/
void game_DrwExec(Game *game)
{
    RpGeometry *g;    // unused
    RwReal time;    // unused
    int i;    // unused
    int j;    // unused
    int cn;    // unused
    int m;    // unused
    char texname[64];    // unused
    static int arena_size = 0;

    if (game->capture_timer > 0) {
        if (!UTL_CaptureRawMem(game->cap_buf)) {
            Timer_Start(12);
            if (game_CaptureToRaster(game) < 0) {
                game->capture_timer = game->scene_change = 0;
                game_SprCSDelChangeSceneTsk();
                Timer_End(12);
            } else {
                Timer_End(12);

                game->capture_timer--;
            }
        } else {
            game->capture_timer = game->scene_change = 0;
            game_SprCSDelChangeSceneTsk();
        }
    }
    arena_size = MAX(arena_size, RwResourcesGetArenaUsage());
    CAM_SetCurrent(game->calg[game->cam_idx].cam);
    Mem_SetType(-15);
    CAM_Clear();
    CAM_Begin();

    Mem_ReturnType();
    if (game->drw_init_stat == 5) {
        switch (game->phase) {
        case 24:
            break;
        case 4:
        case 7:
            Layout_DispAll();
            break;
        case 6:
            Layout_DispAll2(0);
            if (game->stat >= 6) {
                game_McDisp(game);
            }
            Layout_DispAll2(1);
            break;
        case 8:
        case 16:
        case 19:
        case 20:
        case 21:
            Layout_DispAll();
            break;
        case 9:
        case 10:
        case 11:
            game_DispBg(game);
            Layout_DispAll();
            break;
        case 17:
            Layout_DispAll();
            if (game->stat >= 3 || (game->stat == 2 && game->enter_timer > 0)) {
                game_DispPhysicalModel(game);
            }
            break;
        case 15:
            game_DispBg(game);
            Layout_DispAll2(0);
            if (game->stat >= 4) {
                game_McDisp(game);
            }
            Layout_DispAll2(1);
            break;
        case 14:
            break;
        case 12:
            game_DispBg(game);

            Layout_DispAll2(0);
            if (game->stat >= 3) {
                game_McDisp(game);
            }
            Layout_DispAll2(1);
            break;
        case 2:
            game_SprSlctLanguage(game);
            break;
        case 3:
            game_McDisp(game);
            Layout_DispAll();
            break;
        case 18:
            break;
        case 22:
            Layout_DispAll2(0);
            if (game->stat >= 3 || (game->stat == 2 && game->enter_timer > 0)) {
                if (game->menu_csr != 3) {
                    game_DispFormPlayer(game);
                }
            }
            if (game->stat >= 4) {
                game_McDisp(game);
            }
            Layout_DispAll2(1);
            break;
        case 5:
            if (game->movie_no == 2) {
                Spr_NormSpr(Spr_GetSprInfoByName("rw_logo"), 0.0f, 0.0f, 0.0f, 255);
            } else if (game->movie_no == 0) {
                Spr_NormSpr(Spr_GetSprInfoByName("phoenix"), 0.0f, 0.0f, 0.0f, 255);
            } else if (MovieIsPlaying()) {
                MovieUpdate();
                Spr_SetDefaultRenderState();
                RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *) rwBLENDONE);
                Spr_DrawBoxFill(0.0f, 0.0f, 0.0f, 640.0f, 512.0f, 0, 0, 128, 255);
                Spr_ScaleSpr(Spr_GetSprInfoByName("movie_spr"), 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 2.0f,
                        512.0f / 240.0f, 0, 255);
            }
            break;
        case 13:
            Layout_DispAll2(0);
            if (game->stat >= 5) {
                game_McDisp(game);
            }
            Layout_DispAll2(1);
            break;
        case 25:
            switch (game->game_mode) {
            case 5:
                Spr_NormSpr(Spr_GetSprInfoByName("msc_bg01"), 0.0f, 0.0f, 0.0f, 255);
                Spr_NormSpr(Spr_GetSprInfoByName("msc_bg02"), 511.0f, 0.0f, 0.0f, 255);
                Layout_DispAll();
                break;
            case 3:
            case 4:
                Layout_DispAll();
                break;
            default:
                break;
            }
            break;
        case 29:
        case 30:
        case 31:
            if (game->game_mode == 0) {
                game_DispTrSprite(game);
            }

            game_DrwInGame(game, 0);
            if (game->phase == 30) {
                if (game->stat == 1 || game->stat == 10) {
                    game_SprWhiteIn(game, game->timer);
                }
            } else if (!game->intro_vs_mode) {
                game_SprWhiteIn(game, 0);
            }
            game_DemoFadeOut(game);
            break;
        case 32:
        case 33:
            game_DrwInGame(game, 2);
            break;
        case 34:
            game_DispBg(game);
            Layout_DispAll();
            break;
        case 38:
            Layout_DispAll();
            game_DrawGrowthBar(game);
            break;
        case 39:
            switch (game->game_mode) {
            case 0:
            case 1:
            case 2:
                game_DispBg(game);
                TSK_Exec(1, 1);
                Layout_DispAll2(0);
                if (game->stat >= 3) {
                    game_McDisp(game);
                }
                Layout_DispAll2(1);
                break;
            case 4:
                TSK_Exec(1, 1);
                Layout_DispAll();
                break;
            case 3:
                TSK_Exec(1, 1);
                Layout_DispAll2(9);
                if (game->stat >= 2) {
                    game_McDisp(game);
                    Layout_DispAll2(0);
                    Layout_DispAll2(1);
                }
                Layout_DispAll2(10);
                break;
            case 5:
                TSK_Exec(1, 1);
                Layout_DispAll2(9);
                if (game->stat >= 3) {
                    game_McDisp(game);
                    Layout_DispAll2(0);
                    Layout_DispAll2(1);
                }
                Layout_DispAll2(10);
                break;
            }
            break;
        case 35:
        case 36:
            Layout_DispAll();
            break;
        case 37:
            if (game->game_mode == 3) {
                Layout_DispAll();
            }
            if (game->game_mode == 5) {
                if (game->stat < 100) {
                    TSK_Exec(1, 1);
                    Layout_DispAll();
                    TSK_Exec(4, 1);
                }
            }
            break;
        case 40:
            if (game->stat < 100) {
                game_SprDispEnding(game);
            }
            break;
        }
    }

    game_DrwDiscon(game);

    CAM_End();

    CAM_SetCurrent(game->cur_cam);

    Timer_Start(11);
    CAM_ShowRaster();
    Timer_End(11);

    if (game->scene_change) {
        TSK_TypeDel(6);
        TSK_TypeDel(2);
        TSK_Exec(6, 0);
        TSK_Exec(2, 0);
        game_SetChangeSceneTsk(game);
        game->scene_change = 0;
    }
}
