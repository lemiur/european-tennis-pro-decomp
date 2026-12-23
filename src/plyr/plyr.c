// plyr.c -- setting up the players, and what is recorded about their shots
//
// Characters 0 to 15 are the game's own, and 16 is one that the user has created.
// shot_type: 0 stroke, 1 volley, 2 smash, 3 serve. spin_type: 0 flat, 1 slice, 2 topspin.

#include "common.h"

/*
================
PLYR_GetPlayStyle

Returns the play style of one of the game's own characters: PLYR_SAVE.type
================
*/
int PLYR_GetPlayStyle(int cn)
{
    static int style_tbl[16] = { 0, 2, 3, 2, 0, 2, 1, 1, 2, 3, 3, 1, 2, 0, 1, 1 };

    return style_tbl[cn];
}

/*
================
PLYR_GetName
================
*/
char *PLYR_GetName(int cn)
{
    static char *name_tbl[16] = {
        "B.Mand", "M.Smith", "O.Zeebergh", "S.Bartoli", "G.Bolts", "J.Palmer", "I.Chabaev", "S.Weibel", "H.Baxter",
        "A.Mendes", "C.Imlig", "K.Ramirez", "X.FAN", "S.Vidal", "M.Klassen", "S.Zdenka"
    };

    return name_tbl[cn];
}

/*
================
PLYR_GetInitial

Returns the letter that stands for a face in the names of textures
================
*/
char PLYR_GetInitial(int face)
{
    static char initial_tbl[17] = "bacsmlnrdopjykgh";

    return initial_tbl[face];
}

/*
================
PLYR_GetNationality

Returns 99 for all but the game's own characters
================
*/
int PLYR_GetNationality(int cn)
{
    static int nationality_tbl[16] = { 1, 22, 2, 12, 10, 9, 18, 19, 9, 22, 19, 7, 5, 8, 4, 6 };

    if (cn >= 0 && cn < 16) {
        return nationality_tbl[cn];
    } else {
        return 99;
    }
}

/*
================
PLYR_Init

Sets up a player for a match. For the game's own characters that includes everything a created one has in its save data
================
*/
void PLYR_Init(PLYR *plyr, int idx)
{
    int i;
    int cn;
    static int foreback_type_tbl[16][3] = {
        { 0, 1, -1 },
        { 0, 0, -1 },
        { 0, 0, -1 },
        { 1, 1, -1 },
        { 1, 1, 1 },
        { 1, 1, 1 },
        { 0, 1, -1 },
        { 1, 1, -1 },
        { 1, 0, -1 },
        { 1, 1, -1 },
        { 0, 0, -1 },
        { 0, 0, -1 },
        { 0, 0, -1 },
        { 1, 1, -1 },
        { 0, 1, -1 },
        { 0, 1, -1 }
    };
    static float conc_k_tbl[16] =
            { 0.9f, 0.3f, 0.1f, 0.5f, 0.8f, 0.7f, 0.2f, 0.1f, 0.6f, 0.4f, 0.1f, 0.6f, 0.8f, 0.3f, 0.9f, 0.9f };
    static float height_tbl[16] = {
        1.91f, 1.8f, 1.75f, 2.1f, 1.8f, 1.85f, 1.93f, 1.8f, 1.73f, 1.67f, 1.69f, 1.7f, 1.57f, 1.8f, 1.77f, 1.77f
    };
    static float service_form_tbl[16] =
            { 0.0f, 1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f, 5.0f, 7.0f, 0.0f, 1.0f, 6.0f, 3.0f, 2.0f, 5.0f, 5.0f };

    if (plyr->chara_no < 16) {
        cn = plyr->chara_no;
        plyr->save.face = cn;
        plyr->save.nationality = PLYR_GetNationality(cn);
        plyr->save.type = PLYR_GetPlayStyle(cn);
        plyr->save.wear = cn;
        plyr->save.racket = cn;
        strcpy(plyr->save.name, PLYR_GetName(cn));
        plyr->save.lefty = cn == 4 || cn == 5 || cn == 12;
        plyr->save.fore_type = foreback_type_tbl[cn][0];
        plyr->save.back_type = foreback_type_tbl[cn][1];
        plyr->save.service_form = service_form_tbl[cn];
        plyr->save.return_wait_form = cn;
        plyr->save.weak_side_sgn = foreback_type_tbl[cn][2];
        PLYR_InitSkillParam(plyr);
        plyr->save.concentration_k = conc_k_tbl[cn];
        plyr->save.height = height_tbl[cn];
        plyr->save.growing = FALSE;
        PLYR_SetConcentrationSkill(plyr);
        PLYR_AdjustConcentrationSkill(plyr);
    }
    SET_VECTOR(&plyr->p, 0.0f, 0.0f, 10.0f);
    plyr->end = 0;

    if (plyr->score->plyr_num < 3) {
        if (idx & 1) {
            plyr->end = 1;
        }
    } else {
        if (idx >= 2) {
            plyr->end = 1;
        }
    }

    plyr->no = idx;
    plyr->footwork = 1.0f;
    plyr->bonus_concentration = 0.0f;
    for (i = 0; i < 5; i++) {
        plyr->record_top[i] = plyr->record_num[i] = 0;
    }
    for (i = 0; i < 28; i++) {
        plyr->concentration_total_point[i] = plyr->concentration_won_point[i] = 0;
    }
}

/*
================
PLYR_Init2

Sets up a player for a point: puts them where they serve, return or wait
================
*/
void PLYR_Init2(PLYR *plyr)
{
    float w;
    float h;

    plyr->lock = 0;
    plyr->charge_btn = 0;
    plyr->charge_cnt = 0;
    plyr->charge_cnt_rec = 0;
    plyr->swing_cnt = 0;
    plyr->impact_cnt = 0;
    plyr->shot_type = 0;
    plyr->spin_type = 0;
    plyr->hit_time_valid = 0;
    SET_VECTOR(&plyr->v, 0.0f, 0.0f, 0.0f);

    w = plyr->cort->half_width;
    h = plyr->cort->length / 2.0f;

    if (plyr->is_server) {
        plyr->p.x = plyr->score->plyr_num >= 3 ? w / 2.0f : 0.5f;

        if (plyr->save.service_form == 4) {
            if (ADVANTAGE_COURT(plyr->score)) {
                if (plyr->save.lefty) {
                    plyr->p.x += 0.45f;
                }
            } else {
                if (!plyr->save.lefty) {
                    plyr->p.x += 0.45f;
                }
            }
        }
        plyr->p.z = h + 0.6f;
        plyr->stat = 0;
    } else if (plyr->is_returner) {
        plyr->p.x = w / 1.5f;
        plyr->p.z = h + 0.5f;

        plyr->stat = 2;
    } else {
        plyr->p.x = -4.115f / 2.0f;
        plyr->p.z = 5.9f;
        if (plyr->pair && plyr->pair->is_server) {
            plyr->p.z -= 2.0f;
        }
        plyr->stat = 3;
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

/*
================
PLYR_IsOriginalChara
================
*/
BOOL PLYR_IsOriginalChara(PLYR *plyr)
{
    if (plyr->chara_no == 16) {
        return TRUE;
    } else {
        return FALSE;
    }
}

/*
================
PLYR_CheckPosition

Sets position: bit 0 for the advantage court, bit 1 for the far end, and returns it
================
*/
int PLYR_CheckPosition(PLYR *plyr)
{
    int server_team;
    int adv_point;
    int pos;

    server_team = 0;
    if (plyr->is_server) {
        server_team = 1;
    } else if (plyr->pair) {
        if (plyr->pair->is_server) {
            server_team = 1;
        }
    }

    adv_point = ADVANTAGE_COURT(plyr->score);
    if (server_team) {
        if (plyr->is_server) {
            pos = adv_point;
        } else {
            pos = adv_point ^ 1;
        }
    } else if (!plyr->pair) {
        pos = adv_point;
    } else {
        pos = plyr->no & 1;
    }
    if (plyr->end) {
        pos |= 2;
    }
    plyr->position = pos;

    return pos;
}

/*
================
PLYR_SearchHitPos

Works out where and when the ball comes to the player: hit_p and hit_time. offset is how far in front of the player.
Returns 0 when the ball isn't theirs or isn't coming
================
*/
int PLYR_SearchHitPos(PLYR *plyr, float offset)
{
    MagVec p;
    MagVec p0;
    MagVec p1;
    MagVec v;
    float d;
    float k;
    int t;
    int i;

    plyr->hit_time_valid = 0;
    if (!plyr->is_turn) {
        return 0;
    }
    if (plyr->ball->stat != 4 && plyr->ball->stat != 3) {
        return 0;
    }
    p = plyr->p;

    if (fabsf(p.z) < fabsf(plyr->ball->p.z) && plyr->ball->p.z * END_SIGN(plyr) > 0.0f) {
        // nothing under this test in the release
    }

    if (p.z > 0.0f) {
        p.z -= offset;
        if (p.z < 0.0f) {
            p.z = 1.0f;
        }
    } else {
        p.z += offset;
        if (p.z > 0.0f) {
            p.z = -1.0f;
        }
    }

    if (plyr->ball->drop2_time >= 0 && fabsf(p.z) > fabsf(plyr->ball->drop2_p.z)) {
        return 0;
    }
    if (fabsf(p.z) > fabsf(plyr->ball->drop_p.z)) {
        p0 = plyr->ball->drop_p;
        p1 = plyr->ball->drop2_p;
        t = plyr->ball->drop_time;
    } else {
        p0 = plyr->ball->p;
        p1 = plyr->ball->drop_p;
        t = plyr->ball->time;
    }
    RwV3dSub(&v, &p1, &p0);
    d = v.z;
    if (fabsf(d) < 0.1f) {
        d = SIGN(d) * 0.1f;
    }
    k = MIN(1.0f, (p.z - p0.z) / d);
    RwV3dScale(&v, &v, k);
    RwV3dAdd(&plyr->hit_p, &p0, &v);

    for (i = t;; i++) {
        if (plyr->antcp_ball[i].stat == 5) {
            break;
        } else if (fabsf(plyr->antcp_ball[i].p.z) > fabsf(p.z)
                && plyr->antcp_ball[i].p.z * END_SIGN(plyr) > 0.0f) {
            break;
        }
    }

    plyr->hit_time = i;
    plyr->hit_time_valid = 1;

    return 1;
}

/*
================
PLYR_SetShotRecord

Records the shot that the player has just hit. shot_cnt is its number in the rally, starting at 1 with the serve

  record[]            0 serve, 1 return, 2 smash, 3 stroke, 4 volley
  situation           0x01 second service        0x02 advantage court
                      0x04 to the left           0x08 to the right
                      0x10 hit from the side     0x20 hit from the middle
                      0x40 short                 0x80 deep
  spin_and_shot_type  shot_type + spin_type * 8, 0x40 lob, 0x80 drop shot

BUG: for a serve, 4 and 8 only repeat which court it is. After the rotation x is about the length of v, some 18 m to one
side or the other, and not the distance to the side
================
*/
void PLYR_SetShotRecord(PLYR *plyr, int shot_cnt)
{
    PLYR_SHOT_RECORD *rec;
    int situ;
    int type;
    int i;
    int shot;
    float w;
    float x;
    float ang;
    MagVec v;
    MagVec p1;
    MagVec p2;

    situ = 0;
    if (plyr->score->second_service) {
        situ |= 1;
    }
    if (plyr->position & 1) {
        situ |= 2;
    }

    if (plyr->shot_type == 3) {
        RwV3dSub(&v, &plyr->ball->drop_p, &plyr->ball->p);
        if (plyr->score->plyr_num < 3) {
            SET_VECTOR(&p1, 4.115f, 0.0f, 6.4f);
            SET_VECTOR(&p2, 0.0f, 0.0f, 6.4f);
            RwV3dSub(&p1, &p1, &plyr->ball->p);
            RwV3dSub(&p2, &p2, &plyr->ball->p);
        } else {
            SET_VECTOR(&p1, 4.115f, 0.0f, 5.9f);
            SET_VECTOR(&p2, 0.0f, 0.0f, 6.4f);
            RwV3dSub(&p1, &p1, &plyr->ball->p);
            RwV3dSub(&p2, &p2, &plyr->ball->p);
        }
        ang = (RAD2DEG(atan2f(p1.z, p1.x)) + RAD2DEG(atan2f(p2.z, p2.x))) * 0.5f;
        ang *= plyr->position & 1 ? 1.0f : -1.0f;
        if (plyr->end) {
            ang += 180.0f;
        }
        Magvec_RotateY(&v, &v, ang);
        x = v.x;
        w = 1.0f;
    } else {
        x = plyr->tgt.x * END_SIGN(plyr);
        w = plyr->cort->width / 3.0f;
    }
    if (-w > x) {
        situ |= 4;
    } else if (x > w) {
        situ |= 8;
    }

    if (plyr->shot_type == 3) {
        if (fabsf(plyr->p.x) < 1.5f) {
            situ |= 0x20;
        } else if (fabsf(plyr->p.x) > 3.0f) {
            situ |= 0x10;
        }
    } else {
        if (fabsf(plyr->p.x) < 2.0f) {
            situ |= 0x20;
        } else if (fabsf(plyr->p.x) > plyr->cort->half_width - 1.0f) {
            situ |= 0x10;
        }
    }

    if (plyr->shot_type == 3) {
        if (fabsf(plyr->ball->drop_p.z) > 5.9f) {
            situ |= 0x80;
        } else if (fabsf(plyr->ball->drop_p.z) < 4.9f) {
            situ |= 0x40;
        }
    } else {
        if (fabsf(plyr->tgt.z) > 11.885f - 1.0f) {
            situ |= 0x80;
        } else if (fabsf(plyr->tgt.z) < 6.4f) {
            situ |= 0x40;
        }
    }

    type = 0;
    if (plyr->lob_shot) {
        type |= 0x40;
    } else if (plyr->drop_shot) {
        type |= 0x80;
    }
    type |= plyr->spin_type << 3;
    type |= plyr->shot_type;

    if (plyr->shot_type == 3) {
        shot = 0;
    } else if (shot_cnt < 2) {
        shot = 1;
    } else if (plyr->shot_type == 2) {
        shot = 2;
    } else if (plyr->shot_type == 1) {
        shot = 4;
    } else {
        shot = 3;
    }
    rec = &plyr->record[shot][plyr->record_top[shot]];
    rec->situation = situ;
    rec->spin_and_shot_type = type;
    for (i = 0; i < 2; i++) {
        rec->point[i] = plyr->score->point[i];
        rec->game_cnt[i] = plyr->score->game_cnt[CURRENT_SET(plyr->score)][i];
        rec->set_cnt[i] = plyr->score->set_cnt[i];
    }
    plyr->record_top[shot] = (plyr->record_top[shot] + 1) % 100;
    plyr->record_num[shot]++;
}

/*
================
PLYR_InitSkillParam

Fetches the skills. A created player's footwork depends on the height: 1.8 changes nothing, and less makes it quicker
================
*/
void PLYR_InitSkillParam(PLYR *plyr)
{
    PLYR_SKILL_PARAM *skill;
    int no;
    int i;
    float k;
    static float max[3] = { 0.9f, 0.8f, 1.0f };

    no = plyr->chara_no;
    if (no >= 16) {
        no = plyr->save.type + 16;
    }
    skill = &plyr->save.skill;
    *skill = plyr_skill_param_tbl[no];
    if (plyr->chara_no >= 16) {
        k = 1.8f / plyr->save.height;
        for (i = 0; i < 3; i++) {
            skill->footwork[i].top_speed = MIN(max[i], skill->footwork[i].top_speed * k);
            skill->footwork[i].acceleration = MIN(max[i], skill->footwork[i].acceleration * k);
        }
    }
}

/*
================
PLYR_IsMaleFace
================
*/
BOOL PLYR_IsMaleFace(int face)
{
    switch (face) {
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
        return FALSE;
    }
    return TRUE;
}

/*
================
PLYR_IsMale
================
*/
BOOL PLYR_IsMale(PLYR *plyr)
{
    return PLYR_IsMaleFace(plyr->save.face);
}

/*
================
PLYR_AdjustConcentrationSkill

Scales each of the five groups of concentration_skill to an average of 0.5. When a value is then more than 0.5 away from
that, scales the distances so that the greatest is 1

guess: that should be 0.5. As it is, the greatest value becomes 1.5
================
*/
void PLYR_AdjustConcentrationSkill(PLYR *plyr)
{
    int i;
    int n;
    float s;
    float k;
    float d;
    int stat_s;
    int stat_e;

    stat_s = 0;
    stat_e = 2;
    s = 0.0f;
    n = 0;
    for (i = stat_s; i <= stat_e; i++) {
        s += plyr->save.concentration_skill[i];
        n++;
    }
    k = n * 0.5f / s;
    d = 0.0f;
    for (i = stat_s; i <= stat_e; i++) {
        plyr->save.concentration_skill[i] *= k;
        d = MAX(d, fabsf(plyr->save.concentration_skill[i] - 0.5f));
    }
    if (d > 0.5f) {
        for (i = stat_s; i <= stat_e; i++) {
            plyr->save.concentration_skill[i] = (plyr->save.concentration_skill[i] - 0.5f) / d + 0.5f;
        }
    }

    stat_s = 3;
    stat_e = 18;
    s = 0.0f;
    n = 0;
    for (i = stat_s; i <= stat_e; i++) {
        s += plyr->save.concentration_skill[i];
        n++;
    }
    k = n * 0.5f / s;
    d = 0.0f;
    for (i = stat_s; i <= stat_e; i++) {
        plyr->save.concentration_skill[i] *= k;
        d = MAX(d, fabsf(plyr->save.concentration_skill[i] - 0.5f));
    }
    if (d > 0.5f) {
        for (i = stat_s; i <= stat_e; i++) {
            plyr->save.concentration_skill[i] = (plyr->save.concentration_skill[i] - 0.5f) / d + 0.5f;
        }
    }

    stat_s = 19;
    stat_e = 20;
    s = 0.0f;
    n = 0;
    for (i = stat_s; i <= stat_e; i++) {
        s += plyr->save.concentration_skill[i];
        n++;
    }
    k = n * 0.5f / s;
    d = 0.0f;
    for (i = stat_s; i <= stat_e; i++) {
        plyr->save.concentration_skill[i] *= k;
        d = MAX(d, fabsf(plyr->save.concentration_skill[i] - 0.5f));
    }
    if (d > 0.5f) {
        for (i = stat_s; i <= stat_e; i++) {
            plyr->save.concentration_skill[i] = (plyr->save.concentration_skill[i] - 0.5f) / d + 0.5f;
        }
    }

    stat_s = 21;
    stat_e = 22;
    s = 0.0f;
    n = 0;
    for (i = stat_s; i <= stat_e; i++) {
        s += plyr->save.concentration_skill[i];
        n++;
    }
    k = n * 0.5f / s;
    d = 0.0f;
    for (i = stat_s; i <= stat_e; i++) {
        plyr->save.concentration_skill[i] *= k;
        d = MAX(d, fabsf(plyr->save.concentration_skill[i] - 0.5f));
    }
    if (d > 0.5f) {
        for (i = stat_s; i <= stat_e; i++) {
            plyr->save.concentration_skill[i] = (plyr->save.concentration_skill[i] - 0.5f) / d + 0.5f;
        }
    }

    stat_s = 23;
    stat_e = 26;
    s = 0.0f;
    n = 0;
    for (i = stat_s; i <= stat_e; i++) {
        s += plyr->save.concentration_skill[i];
        n++;
    }
    k = n * 0.5f / s;
    d = 0.0f;
    for (i = stat_s; i <= stat_e; i++) {
        plyr->save.concentration_skill[i] *= k;
        d = MAX(d, fabsf(plyr->save.concentration_skill[i] - 0.5f));
    }
    if (d > 0.5f) {
        for (i = stat_s; i <= stat_e; i++) {
            plyr->save.concentration_skill[i] = (plyr->save.concentration_skill[i] - 0.5f) / d + 0.5f;
        }
    }
}
