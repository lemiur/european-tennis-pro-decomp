// game_mn3.c -- menus: the choice of the characters, the results, the ranking, the growth of the player, the physical test
//
// The screens are made like those of game_mn2.c: game_Read..MrgFile, game_Set..Sprite, game_Disp..Sprite, game_Delete..Sprite.
// Cselect is the choice of the characters, Re the result of a match, Wi and Lo the end of a tournament for the winner and for a
// loser, Ra the ranking, Gr the growth, Physical the test that finds the type of a new player.
//
// The pictures of the players, ch.. and chr.., are numbered from 1: 01 to 16 are chara_no 0 to 15.

#include "common.h"

static int menu_prize_money;

/*
================
game_SetMenuPrizeMoney

money in thousands. game_PhaseResult sets it for the screens of the winner and the loser
================
*/
void game_SetMenuPrizeMoney(int money)
{
    menu_prize_money = money;
}

/*
================
game_GetMenuPrizeMoney
================
*/
int game_GetMenuPrizeMoney(void)
{
    return menu_prize_money;
}

/*
================
game_BlinkPartsCommon

A blinking part's disp: 10 frames off, 30 on. All parts that call this share the counter
================
*/
int game_BlinkPartsCommon(void)
{
    static int count = 0;

    count++;
    if (count < 10) {
        return 0;
    }
    if (count < 40) {
        return 1;
    }
    count = 0;

    return 0;
}

/*
================
game_BlinkPartsCommon_Alpha

A pulsing alpha, about 64 to 255. Nothing calls it
================
*/
int game_BlinkPartsCommon_Alpha(void)
{
    static int count = 0;
    static int rno = 0;

    switch (rno) {
    case 0:
        if (++count >= 256) {
            count = 255;
            rno++;
        }
        break;
    case 1:
        if (--count < 64) {
            rno = 0;
        }
        break;
    }
    return count;
}

static Cselect_LocalWork clocalwork;
static Cselect_LocalWork *clw = &clocalwork;

static GameMenuSpriteData cselect_sprdata[] = {
    { 4, "csl_sp01", NULL, 1 },
    { 4, "csl_sp02", NULL, 1 },
    { 4, "num_l", NULL, 1 },
    { 4, "alpha", NULL, 1 },
    { 4, "flag", NULL, 1 },
    { 4, "pr", NULL, 1 },
    { -1, "", NULL, 1 }
};

static char *name_type[] = { "pt_NETP", "pt_ARND", "pt_HHIT", "pt_STRK" };

// The places on the screen: a row of men and a row of women
static char charno_data[2][8] = {
    { 0, 1, 2, 3, 4, 5, 6, 7 },
    { 8, 9, 10, 11, 12, 13, 14, 15 }
};

// [plyr_ptn][player]: the number beside the cursor, 1P to 4P or COM 1 to 3. 0 is COM without a number, -1 nobody
static int p_com_num[9][4] = {
    { 1, 0, -1, -1 },
    { 1, 2, -1, -1 },
    { 1, 2, -1, -1 },
    { 1, 1, 2, 3 },
    { 1, 2, 1, 2 },
    { 1, 1, 2, 2 },
    { 1, 2, 3 },
    { 1, 2, 3, 4 },
    { 1, 2, 3, 4 }
};

/*
================
game_ReadCselectMrgFile
================
*/
void game_ReadCselectMrgFile(void)
{
    int i;
    char filename[255];

    for (i = 0; i < 10000; i++) {
        if (!Sound_IsCdReading()) {
            break;
        }
    }
    strcpy(filename, GAME_menu_dir);
    strcat(filename, "csl.mrg");
    Cdrom_ReadMrgFile(filename, 0x100000);
    game_SetMrgfileAddress(Cdrom_GetMrgFileTopAdr());

    memset(&clocalwork, 0, sizeof(clocalwork));
}

/*
================
game_SetCselectSprite
================
*/
void game_SetCselectSprite(Game *game)
{
    int gid;

    game_SetupSprite(cselect_sprdata);

    Layout_Init();
    gid = Layout_SetData(Cdrom_GetMrgFileAdr("csl_lay.lbn"), "layout_s0");
    Layout_SetDisp(gid);

    Cdrom_ReleaseMrgFile();
}

/*
================
game_DispCselectSelect

The cursor of one player and the label beside it: 1P, COM or "select"
================
*/
void game_DispCselectSelect(Game *game, int plyr_no)
{
    LayObj *lay;
    LayObj *obj;
    char str[128];
    char str2[128];
    int disp_no;

    if (!clw->active[plyr_no]) {
        return;
    }
    lay = Layout_GetLayObj("layout_s3", clw->y[plyr_no] * 8 + clw->x[plyr_no]);
    Layout_ChangeLayout_Parts(lay, "cur_b");
    if (clw->decide[plyr_no] > 0) {
        lay->col.alpha = 128;
    } else {
        lay->col.alpha = 255;
    }

    if (clw->decide[plyr_no] == 2) {
        sprintf(str2, "select");
    } else {
        disp_no = p_com_num[game->plyr_ptn][plyr_no];
        if (game->plyr[plyr_no].is_cpu) {
            if (disp_no == 0) {
                sprintf(str2, "s_c");
            } else {
                sprintf(str2, "s_c%d", disp_no);
            }
        } else {
            sprintf(str2, "s_%dp", disp_no);
        }
    }
    sprintf(str, "layout_s%d", plyr_no + 5);
    obj = Layout_GetLayObj(str, 0);
    Layout_ChangeLayout_Pos(obj, lay->x, lay->y + plyr_no * 16);
    Layout_ChangeLayout_Parts(obj, str2);
    obj->disp = 1;
}

/*
================
game_DispCselectPanel

The panel of one player: picture, name, flag and type of the character under the cursor, or the level of the computer
================
*/
void game_DispCselectPanel(Game *game, int panel, int plyr_no)
{
    int i;
    int disp;
    int pno;
    PLYR_SAVE *sp;
    char *p;
    LayObj *parent;
    LayObj *lay;
    LayObj *lay2;
    char str[128];
    int disp_no;

    pno = charno_data[clw->y[plyr_no]][clw->x[plyr_no]];
    parent = Layout_GetLayObj("layout_s0", panel + 3);

    lay = Layout_GetLayObj_P(parent, 1);

    sprintf(str, "ch%02d", pno + 1);
    Layout_ChangeLayout_Parts(lay, str);
    lay->disp = 1;
    lay = Layout_GetLayObj_P(parent, 2);

    disp_no = p_com_num[game->plyr_ptn][plyr_no];
    if (disp_no == -1) {
        printf("Error p_com_num\n");
    } else if (disp_no == 0) {
        sprintf(str, "p_c");
    } else {
        if (game->plyr[plyr_no].is_cpu) {
            sprintf(str, "p_c%d", disp_no);
        } else {
            sprintf(str, "p_%dp", disp_no);
        }
    }
    Layout_ChangeLayout_Parts(lay, str);
    lay->disp = 1;

    disp = 1;

    switch (disp) {
    case 0:
        lay = Layout_GetLayObj_P(parent, 3);
        lay->disp = 0;
        lay = Layout_GetLayObj_P(parent, 4);
        lay->disp = 0;
        lay = Layout_GetLayObj_P(parent, 5);
        lay->disp = 0;
        for (i = 0; i < 13; i++) {
            lay = Layout_GetLayObj_P(parent, i + 6);
            lay->disp = 0;
        }
        break;
    case 1:
        lay = Layout_GetLayObj_P(parent, 3);
        sprintf(str, "flag_%s", game_GetMenuNation2Name(PLYR_GetNationality(pno)));
        Layout_ChangeLayout_Parts(lay, str);
        lay->disp = 1;
        lay = Layout_GetLayObj_P(parent, 4);
        sprintf(str, "pr_%s", game_GetMenuNation2Name(PLYR_GetNationality(pno)));
        Layout_ChangeLayout_Parts(lay, str);
        lay->disp = 1;
        lay = Layout_GetLayObj_P(parent, 5);
        Layout_ChangeLayout_Parts(lay, name_type[PLYR_GetPlayStyle(pno)]);
        lay->disp = 1;

        p = PLYR_GetName(pno);
        for (i = 0; i < 13; i++) {
            if (*p == '\0') {
                break;
            }
            lay = Layout_GetLayObj_P(parent, i + 6);
            switch (*p) {
            case '.':
                Layout_ChangeLayout_Parts(lay, "alpha_pi");
                break;
            case '-':
                Layout_ChangeLayout_Parts(lay, "alpha_hi");
                break;
            default:
                if (*p < 'a') {
                    sprintf(str, "alpha_%c", *p - 'A' + 'a');
                } else {
                    sprintf(str, "alpha_%c", *p);
                }
                Layout_ChangeLayout_Parts(lay, str);
                break;
            }
            lay->disp = 1;
            p++;
        }
        for (; i < 12; i++) {
            lay = Layout_GetLayObj_P(parent, i + 6);
            lay->disp = 0;
        }
        break;
    case 2:
        sp = &game->plyr_save_buf[clw->y[plyr_no] * 3 + clw->x[plyr_no] - 14];

        lay = Layout_GetLayObj_P(parent, 3);
        sprintf(str, "flag_%s", game_GetMenuNation2Name(sp->nationality));
        Layout_ChangeLayout_Parts(lay, str);
        lay->disp = 1;
        lay = Layout_GetLayObj_P(parent, 4);
        sprintf(str, "pr_%s", game_GetMenuNation2Name(sp->nationality));
        Layout_ChangeLayout_Parts(lay, str);
        lay->disp = 1;
        lay = Layout_GetLayObj_P(parent, 5);
        Layout_ChangeLayout_Parts(lay, name_type[sp->type]);
        lay->disp = 1;

        p = sp->name;
        for (i = 0; i < 13; i++) {
            if (*p == '\0') {
                break;
            }
            lay = Layout_GetLayObj_P(parent, i + 6);
            switch (*p) {
            case '.':
                Layout_ChangeLayout_Parts(lay, "alpha_pi");
                break;
            case '-':
                Layout_ChangeLayout_Parts(lay, "alpha_hi");
                break;
            default:
                if (*p < 'a') {
                    sprintf(str, "alpha_%c", *p - 'A' + 'a');
                } else {
                    sprintf(str, "alpha_%c", *p);
                }
                Layout_ChangeLayout_Parts(lay, str);
                break;
            }
            lay->disp = 1;
            p++;
        }
        for (; i < 12; i++) {
            lay = Layout_GetLayObj_P(parent, i + 6);
            lay->disp = 0;
        }
        break;
    }

    if (game->game_mode == 1) {
        parent = Layout_GetLayObj("layout_s0", 6);
        Layout_GetLayObj_P(parent, 19)->disp = 0;
    } else {
        if (game->plyr_num < 3) {
            parent = Layout_GetLayObj("layout_s0", plyr_no + 3);
        } else {
            parent = Layout_GetLayObj("layout_s0", plyr_no + 5);
        }
        lay = Layout_GetLayObj_P(parent, 19);
        switch (clw->decide[plyr_no]) {
        case 0:
            lay->disp = 0;
            break;
        case 1:
            lay2 = Layout_GetLayObj_P(lay, 1);
            sprintf(str, "num_%d", game->cpu_level[plyr_no] + 1);
            Layout_ChangeLayout_Parts(lay2, str);
            if (game->cpu_level[plyr_no] == 0) {
                Layout_GetLayObj_P(lay, 2)->disp = 0;
            } else {
                Layout_GetLayObj_P(lay, 2)->disp = 1;
            }
            if (game->cpu_level[plyr_no] == 8) {
                Layout_GetLayObj_P(lay, 3)->disp = 0;
            } else {
                Layout_GetLayObj_P(lay, 3)->disp = 1;
            }
            lay->disp = 1;
            break;
        case 2:
            if (game->plyr[plyr_no].is_cpu) {
                lay2 = Layout_GetLayObj_P(lay, 1);
                sprintf(str, "num_%d", game->cpu_level[plyr_no] + 1);
                Layout_ChangeLayout_Parts(lay2, str);
                Layout_GetLayObj_P(lay, 2)->disp = 0;
                Layout_GetLayObj_P(lay, 3)->disp = 0;
                lay->disp = 1;
            } else {
                lay->disp = 0;
            }
            break;
        }
    }
}

/*
================
game_ContorlCselectSprite

Sets up everything on the screen for this frame: the cursors, the panels, and the characters. The row that can't be chosen is dimmed
================
*/
void game_ContorlCselectSprite(Game *game)
{
    int i;
    LayObj *lay;
    char str[128];

    for (i = 3; i < 13; i++) {
        lay = Layout_GetLayObj("layout_s0", i);
        lay->disp = 0;
    }

    for (i = 0; i < 16; i++) {
        lay = Layout_GetLayObj("layout_s3", i);
        Layout_ChangeLayout_Parts(lay, "cur_a");

        switch (clw->sex) {
        case -1:
            lay->col.alpha = 255;
            break;
        case 0:
            if (i < 8) {
                lay->col.alpha = 255;
            } else {
                lay->col.alpha = 128;
            }
            break;
        case 1:
            if (i < 8) {
                lay->col.alpha = 128;
            } else {
                lay->col.alpha = 255;
            }
            break;
        }
    }
    for (i = 0; i < 16; i++) {
        lay = Layout_GetLayObj("layout_s2", i);
        sprintf(str, "ch%02d", i + 1);
        Layout_ChangeLayout_Parts(lay, str);

        switch (clw->sex) {
        case -1:
            lay->col.alpha = 255;
            break;
        case 0:
            if (i < 8) {
                lay->col.alpha = 255;
            } else {
                lay->col.alpha = 128;
            }
            break;
        case 1:
            if (i < 8) {
                lay->col.alpha = 128;
            } else {
                lay->col.alpha = 255;
            }
            break;
        }
    }

    switch (game->game_mode) {
    case 2:
        if (game->plyr_num < 3) {
            for (i = 0; i < 2; i++) {
                lay = Layout_GetLayObj("layout_s0", i + 3);
                lay->disp = clw->active[i];
                lay = Layout_GetLayObj("layout_s0", i + 9);
                lay->disp = clw->active[i];
                game_DispCselectSelect(game, i);
                game_DispCselectPanel(game, i, i);
            }
        } else {
            for (i = 0; i < 4; i++) {
                lay = Layout_GetLayObj("layout_s0", i + 5);
                lay->disp = clw->active[i];
                lay = Layout_GetLayObj("layout_s0", i + 9);
                lay->disp = clw->active[i];
                game_DispCselectSelect(game, i);
                game_DispCselectPanel(game, i + 2, i);
            }
        }
        break;
    case 1:
        lay = Layout_GetLayObj("layout_s0", 6);
        lay->disp = 1;
        lay = Layout_GetLayObj("layout_s0", 9);
        lay->disp = 1;
        game_DispCselectSelect(game, 0);
        game_DispCselectPanel(game, 3, 0);
        break;
    }
}

/*
================
game_DeleteCselectSprite
================
*/
void game_DeleteCselectSprite(void)
{
    game_EraseSprite(cselect_sprdata);
    Layout_TermData();
}

// [plyr_ptn][pad][n]: the player whose character this pad chooses as its n-th, -1 no more
static char select_data[9][4][5] = {
    {
        { 0, 1, -1, -1, -1 },
        { -1, -1, -1, -1, -1 },
        { -1, -1, -1, -1, -1 },
        { -1, -1, -1, -1, -1 }
    },
    {
        { 0, -1, -1, -1, -1 },
        { 1, -1, -1, -1, -1 },
        { -1, -1, -1, -1, -1 },
        { -1, -1, -1, -1, -1 }
    },
    {
        { 0, 1, -1, -1, -1 },
        { -1, -1, -1, -1, -1 },
        { -1, -1, -1, -1, -1 },
        { -1, -1, -1, -1, -1 }
    },
    {
        { 0, 1, 2, 3, -1 },
        { -1, -1, -1, -1, -1 },
        { -1, -1, -1, -1, -1 },
        { -1, -1, -1, -1, -1 }
    },
    {
        { 0, 2, 3, -1, -1 },
        { 1, -1, -1, -1, -1 },
        { -1, -1, -1, -1, -1 },
        { -1, -1, -1, -1, -1 }
    },
    {
        { 0, 1, -1, -1, -1 },
        { 2, 3, -1, -1, -1 },
        { -1, -1, -1, -1, -1 },
        { -1, -1, -1, -1, -1 }
    },
    {
        { 0, -1, -1, -1, -1 },
        { 1, -1, -1, -1, -1 },
        { 2, 3, -1, -1, -1 },
        { -1, -1, -1, -1, -1 }
    },
    {
        { 0, -1, -1, -1, -1 },
        { 1, -1, -1, -1, -1 },
        { 2, -1, -1, -1, -1 },
        { 3, -1, -1, -1, -1 }
    },
    {
        { 0, 1, 2, 3, -1 },
        { -1, -1, -1, -1, -1 },
        { -1, -1, -1, -1, -1 },
        { -1, -1, -1, -1, -1 }
    }
};

static int sel_tbl[2][8];    // 1: the cursor may stand on this place

/*
================
game_check_selchara

Moves the cursor of player n by one place that may be chosen, and returns the new place. dir: 0 left, 1 right, 2 up, 3 down
================
*/
int game_check_selchara(Game *game, int n, int dir)
{
    int cx;
    int cy;
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int x;
    int y;
    int xx;
    int yy;

    switch (dir) {
    case 0:
        xx = -1;
        yy = 0;
        break;
    case 1:
        xx = 1;
        yy = 0;
        break;
    case 2:
        xx = 0;
        yy = -1;
        break;
    case 3:
        xx = 0;
        yy = 1;
        break;
    }
    for (y = 0; y < 2; y++) {
        for (x = 0; x < 8; x++) {
            sel_tbl[y][x] = 1;
        }
    }

    cx = clw->x[n];
    cy = clw->y[n];

    do {
        cx += xx;
        cy += yy;
        if (cx < 0) {
            cx = 7;
        }
        if (cx >= 8) {
            cx = 0;
        }
        if (cy < 0) {
            cy = 1;
        }
        if (cy >= 2) {
            cy = 0;
        }
    } while (sel_tbl[cy][cx] == 0);
    return cy * 8 + cx;
}

/*
================
game_NextSelectCharacter

The pad of char_no goes on to its next player. Returns that player, -1 if there is no other
================
*/
int game_NextSelectCharacter(Game *game, int char_no)
{
    int plyr_no;
    int n;
    int tmp;

    plyr_no = clw->sel_pn[char_no];
    n = ++clw->sel_step[plyr_no];
    tmp = select_data[game->plyr_ptn][plyr_no][n];

    if (tmp == -1) {
        clw->sel_end[char_no] = 1;
    } else {
        int k;
        char flag[8];

        for (k = 0; k < 8; k++) {
            flag[k] = 0;
        }
        for (k = 0; k < 4; k++) {
            if (clw->active[k]) {
                flag[clw->x[k]] = 1;
            }
        }
        for (k = 0; k < 8; k++) {
            if (flag[k] == 0) {
                break;
            }
        }
        clw->x[tmp] = k;
        clw->y[tmp] = clw->sex;

        clw->active[tmp] = 1;
        clw->sel_pn[tmp] = plyr_no;
    }

    return tmp;
}

/*
================
game_CheckCselectDecideNum

Counts the cursors that have chosen a character. As long as there is none, sex may still change (game_MnuCharaSlct)
================
*/
int game_CheckCselectDecideNum(Game *game)
{
    int ii;
    int cnt = 0;

    for (ii = 0; ii < game->plyr_num; ii++) {
        switch (clw->decide[ii]) {
        case 0:
            break;
        case 1:
        case 2:
            cnt++;
            break;
        }
    }
    return cnt;
}

/*
================
game_MnuCharaSlct

The choice of the characters. stat: 0 load, 1 set up, 2 choose, 5 leave. 3 and 4, which load a player from the memory card, can't be
reached: nothing leaves stat 2 for 3

clw->decide of each player: 0 choosing, 1 choosing the level of the computer, 2 done
clw->sex: the row that the first player chose from, 0 men and 1 women, or -1. The others can only choose from the same row
================
*/
void game_MnuCharaSlct(Game *game)
{
    int n;
    int i;
    int ii;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int j;
    int btn_e_buf[4];
    int btn_r_buf[4];
    int tmp;    // unused as well
    int ret;
    int flag;

    Mem_SetType2(23);

    for (i = 0; i < 4; i++) {
        btn_r_buf[i] = IPT_pad[i].btn_r;
        btn_e_buf[i] = IPT_pad[i].btn_e;
    }

    switch (game->stat) {
    case 0:
        Layout_Init();
        memset(clw, 0, sizeof(*clw));

        game_InitBg(game);
        game_ReadCselectMrgFile();
        game_SetCselectSprite(game);

        game_McInitDisp(game);

        clw->sex = -1;

        game->stat++;
        // fall through
    case 1:
        for (i = 0; i < game->plyr_num; i++) {
            switch (game->game_mode) {
            case 2:
                game->plyr[i].chara_no = 0;
                clw->x[i] = i;
                clw->y[i] = 0;
                break;
            case 1:
                if (i == 0) {
                    game->plyr[i].chara_no = 0;
                    clw->x[0] = 0;
                    clw->y[0] = 0;
                } else {
                    game_SetArcadeEnemy(game);
                }
                break;
            }
            game->cpu_level[i] = game->cpu_level_rec[i];
        }

        switch (game->game_mode) {
        case 2:
            for (j = 0; j < 4; j++) {
                clw->active[j] = 0;
                clw->sel_pn[j] = 0;
                clw->decide[j] = 0;
            }
            for (j = 0; j < 4; j++) {
                int tmp;

                tmp = select_data[game->plyr_ptn][j][0];

                if (tmp != -1) {
                    clw->active[tmp] = 1;
                    clw->sel_pn[tmp] = j;
                    clw->decide[tmp] = 0;
                }
            }
            break;
        case 1:
            clw->active[0] = 1;
            clw->decide[0] = 0;
            clw->sel_pn[0] = 0;
            break;
        }
        game->disp = 1;
        game->stat++;
        // fall through
    case 2:
        for (i = 0; i < game->plyr_num; i++) {
            if (clw->active[i]) {
                int btn_r;
                int btn_e;
                int tmp;
                int pl;
                int ans;

                btn_r = btn_r_buf[clw->sel_pn[i]];
                btn_e = btn_e_buf[clw->sel_pn[i]];

                switch (clw->decide[i]) {
                case 0:
                    clw->bx[i] = clw->x[i];
                    clw->by[i] = clw->y[i];

                    ans = clw->y[i] * 8 + clw->x[i];
                    if (btn_r & 0x48000) {
                        ans = game_check_selchara(game, i, 0);
                    } else if (btn_r & 0x82000) {
                        ans = game_check_selchara(game, i, 1);
                    } else if ((btn_r & 0x11000) && clw->sex == -1) {
                        ans = game_check_selchara(game, i, 2);
                    } else if ((btn_r & 0x24000) && clw->sex == -1) {
                        ans = game_check_selchara(game, i, 3);
                    }
                    clw->x[i] = ans % 8;
                    clw->y[i] = ans / 8;

                    if (btn_e & 0x840) {
                        int ii;

                        game_SndPlaySystem(game, 0);
                        for (ii = 0; ii < game->plyr_num; ii++) {
                            int cno;
                            int cnum;    // only set

                            cno = charno_data[clw->y[ii]][clw->x[ii]];
                            cnum = clw->y[ii] * 8 + clw->x[ii];
                            game->plyr[ii].chara_no = cno;
                            game->plyr[ii].save.face = game->plyr[ii].chara_no;
                        }

                        if (clw->sex == -1) {
                            clw->sex = clw->y[i];
                            for (ii = 0; ii < game->plyr_num; ii++) {
                                clw->y[ii] = clw->sex;
                            }
                        }

                        if (game->plyr[i].is_cpu) {
                            clw->decide[i] = 1;
                        } else {
                            clw->decide[i] = 2;
                            switch (game->game_mode) {
                            case 1:
                                game_MCclearLastData();
                                break;
                            case 2:
                            default:
                                btn_r_buf[clw->sel_pn[i]] = 0;
                                btn_e_buf[clw->sel_pn[i]] = 0;
                                game_NextSelectCharacter(game, i);
                                break;
                            }
                        }
                    } else if (btn_e & 0x10) {
                        switch (game->game_mode) {
                        case 1:
                            game->phase_after_exit = 6;
                            game_SndPlaySystem(game, 2);
                            break;
                        case 2:
                            pl = clw->sel_pn[i];
                            if (clw->sel_step[pl]) {
                                clw->active[i] = 0;
                                clw->sel_pn[i] = 0;

                                n = --clw->sel_step[pl];
                                tmp = select_data[game->plyr_ptn][pl][n];
                                clw->active[tmp] = 1;
                                clw->sel_pn[tmp] = pl;

                                if (game->plyr[tmp].is_cpu) {
                                    clw->decide[tmp] = 1;
                                } else {
                                    clw->decide[tmp] = 0;
                                }
                                btn_r_buf[clw->sel_pn[i]] = 0;
                                btn_e_buf[clw->sel_pn[i]] = 0;
                            }

                            if (!game_CheckCselectDecideNum(game)) {
                                clw->sex = -1;
                            }
                            if (i == 0) {
                                game->phase_after_exit = 11;
                            }
                            game_SndPlaySystem(game, 2);
                            break;
                        }
                    } else if (btn_e & 0x80) {
                        if (game->game_mode == 1) {
                            // nothing under this test in the release
                        } else {
                            // the square button takes a loaded player away in Hard Hitter 2. Only this is left of it
                            if (clw->sel_pn[i] == 0) {
                                int tmp;    // unused in the original as well: the debug info lists it and the stack frame has room for it
                                int ii;    // unused as well
                                int flag;
                                int buf[4];

                                buf[0] = buf[1] = buf[2] = buf[3] = 0;
                                flag = 0;
                            }
                        }
                    }

                    if (clw->bx[i] != clw->x[i] || clw->by[i] != clw->y[i]) {
                        game_SndPlaySystem(game, 1);
                    }
                    break;
                case 1:
                    if (btn_r & 0x48000) {
                        if (game->cpu_level[i] > 0) {
                            game->cpu_level[i]--;
                            game_SndPlaySystem(game, 1);
                        }
                    }
                    if (btn_r & 0x82000) {
                        if (game->cpu_level[i] < 8) {
                            game->cpu_level[i]++;
                            game_SndPlaySystem(game, 1);
                        }
                    }
                    if (btn_e & 0x840) {
                        clw->decide[i] = 2;
                        game->cpu_level_rec[i] = game->cpu_level[i];

                        btn_r_buf[clw->sel_pn[i]] = 0;
                        btn_e_buf[clw->sel_pn[i]] = 0;

                        game_NextSelectCharacter(game, i);
                        game_SndPlaySystem(game, 0);
                    } else if (btn_e & 0x10) {
                        clw->decide[i] = 0;
                        game_SndPlaySystem(game, 2);

                        if (!game_CheckCselectDecideNum(game)) {
                            clw->sex = -1;
                        }
                    }
                    break;
                case 2:
                    if ((btn_e & 0x10) && clw->sel_end[i] == 1) {
                        clw->decide[i] = 0;
                        clw->sel_end[i] = 0;

                        game_SndPlaySystem(game, 2);
                        if (!game_CheckCselectDecideNum(game)) {
                            clw->sex = -1;
                        }
                    }
                    break;
                }
            }
        }

        flag = 0;
        for (j = 0; j < 4; j++) {
            if (clw->active[j] && clw->decide[j] != 2) {
                flag = 1;
            }
        }
        if (!flag) {
            if (game->game_mode == 1) {
                game_SetWtExsistingCharaParam(game);
                game->phase_after_exit = 15;
                game_InitWorldTour(game);
            } else {
                game->phase_after_exit = 24;
            }
        }

        if (game->phase_after_exit >= 0) {
            game->stat = 5;
            game->disp = 0;
        }
        game_ContorlCselectSprite(game);

        for (i = 0; i < game->plyr_num; i++) {
            if (clw->active[i]) {
                int shikaku_disp;

                shikaku_disp = 0;

                // what is left of the square button's hint, which Hard Hitter 2 shows for a loaded player
                if (game->game_mode == 1) {
                    continue;
                } else if (clw->sel_pn[i] == 0) {
                    int tmp;    // unused in the original as well: the debug info lists it and the stack frame has room for it
                    int ii;    // unused as well
                    int flag;
                    int buf[4];

                    buf[0] = buf[1] = buf[2] = buf[3] = 0;
                    flag = 0;
                }
            }
        }
        break;
    case 3:
        Memcard_SetMode(MC_MODE_LOAD);
        MemCardSetAddress(&save_buf);
        MemCardSetLength(sizeof(save_buf));
        game->mc.focus = FOCUS_INIT;
        game->mc.rno[0] = 0;
        game->stat++;
        break;
    case 4:
        ret = game_MemCardMain(game, 1);

        FlushCache(0);
        if (ret < 0) {
            game_McUndisp();
            game->stat = 2;
        } else if (ret > 0) {
            int tmp;

            tmp = clw->y[clw->load_pn] * 3 + clw->x[clw->load_pn] - 14;
            game->plyr_save_buf[tmp] = save_buf.plyr;
            game->wt = save_buf.wt;

            game->save_seq_no_rec[tmp] = game->save_seq_no++;
            game->chara_slct_name_timer[j + 16] = 0;    // BUG: j has no value here. guess: tmp was meant, 16 to 19 are the loaded players

            game_McUndisp();
            game->stat = 2;
        }
        break;
    case 5:
        game_McTermDisp(game);

        game_TermBg(game);
        game_DeleteCselectSprite();
        game->next_phase = game->phase_after_exit;
        break;
    }

    Mem_ReturnType2();
}

GameMenuSpriteData re_sprdata[] = {
    { 4, "re_sp01", NULL, 1 },
    { 4, "re_sp02", NULL, 1 },
    { 4, "alpha1", NULL, 1 },
    { 4, "num1", NULL, 1 },
    { 4, "num2", NULL, 1 },
    { -1, "", NULL, 1 }
};

/*
================
game_ReadReMrgFile
================
*/
void game_ReadReMrgFile(Game *game)
{
    int i;
    char filename[255];

    for (i = 0; i < 10000; i++) {
        if (!Sound_IsCdReading()) {
            break;
        }
    }
    strcpy(filename, GAME_menu_dir);
    strcat(filename, "result.mrg");
    Cdrom_ReadMrgFile(filename, 0x100000);
    game_SetMrgfileAddress(Cdrom_GetMrgFileTopAdr());
}

/*
================
game_SetReSprite
================
*/
void game_SetReSprite(Game *game)
{
    int gid;

    game_SetupSprite(re_sprdata);
    Layout_Init();
    gid = Layout_SetData(Cdrom_GetMrgFileAdr("re_lay.lbn"), "re_lay0");
    Layout_SetDisp(gid);

    Cdrom_ReleaseMrgFile();
}

/*
================
game_DispReSprite

The result of a match: score, time, names or pictures, and six numbers for each side. Team mode, singles and doubles have
different layouts
================
*/
void game_DispReSprite(Game *game)
{
    LayObj *parent2;
    LayObj *parent;
    LayObj *obj;
    int i;
    int j;
    int l;
    int tmp;
    int tmp1;
    char str[128];
    static char *num1_str[10] =
            { "num1_0", "num1_1", "num1_2", "num1_3", "num1_4", "num1_5", "num1_6", "num1_7", "num1_8", "num1_9" };
    static char *num2_str[10] =
            { "num2_0", "num2_1", "num2_2", "num2_3", "num2_4", "num2_5", "num2_6", "num2_7", "num2_8", "num2_9" };
    int score[2];
    int plyr_no[4];
    int time;
    char name[4][16];
    int param[2][6];

    switch (game->score.total_set) {
    case 1:
        score[0] = game->score.game_cnt[0][0];
        score[1] = game->score.game_cnt[0][1];
        break;
    case 3:
    case 5:
        score[0] = game->score.set_cnt[0];
        score[1] = game->score.set_cnt[1];
        break;
    }

    time = game->game_play_time / 50;

    plyr_no[0] = game->plyr[0].save.face;
    plyr_no[1] = game->plyr[1].save.face;
    plyr_no[2] = game->plyr[2].save.face;
    plyr_no[3] = game->plyr[3].save.face;

    for (i = 0; i < 16; i++) {
        name[0][i] = '\0';
        name[1][i] = '\0';
        name[2][i] = '\0';
        name[3][i] = '\0';
    }
    game_strlower(name[0], game->plyr[0].save.name);
    game_strlower(name[1], game->plyr[1].save.name);
    game_strlower(name[2], game->plyr[2].save.name);
    game_strlower(name[3], game->plyr[3].save.name);

    for (i = 0; i < 2; i++) {
        GameRecord *rec;

        rec = &game->record[i];

        if (rec->sv1st_total == 0) {
            param[i][0] = 0;
        } else {
            param[i][0] = rec->sv1st_success * 100 / rec->sv1st_total;
        }
        param[i][1] = rec->aces;

        param[i][2] = rec->dbl_faults;

        param[i][3] = rec->winners;

        param[i][4] = rec->unforced_errs;

        param[i][5] = rec->break_pnt_won;
    }

    if (game->game_mode == 4) {
        Layout_GetLayObj_NN("re_lay0", "re_lay11", 0)->disp = 0;
        parent2 = Layout_GetLayObj_NN("re_lay0", "re_lay2", 0);

        for (i = 0; i < 2; i++) {
            Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent2, i * 2 + 4), num1_str[score[i] / 10 % 10]);
            Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent2, i * 2 + 5), num1_str[score[i] % 10]);
            if (score[i] / 10 == 0) {
                Layout_GetLayObj_P(parent2, i * 2 + 4)->disp = 0;
            } else {
                Layout_GetLayObj_P(parent2, i * 2 + 4)->disp = 1;
            }
        }
        {
            int min;
            int second;

            min = time / 60;
            if (min >= 1000) {
                min = 999;
            }
            second = time % 60;
            if (second >= 60) {
                second = 59;
            }
            // BUG: 100 and 10 minutes, and 10 seconds, are shown without their first digit. guess: >= was meant
            if (time / 60 > 100) {
                Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent2, 8), num2_str[min / 100]);
            } else {
                Layout_GetLayObj_P(parent2, 8)->disp = 0;
            }
            min %= 100;
            if (time / 60 > 10) {
                Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent2, 9), num2_str[min / 10]);
            } else {
                Layout_GetLayObj_P(parent2, 9)->disp = 0;
            }
            min %= 10;
            Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent2, 10), num2_str[min]);

            if (second > 10) {
                Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent2, 12), num2_str[second / 10]);
            } else {
                Layout_GetLayObj_P(parent2, 12)->disp = 0;
            }
            second %= 10;
            Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent2, 13), num2_str[second]);
        }

        for (i = 0; i < 2; i++) {
            parent = Layout_GetLayObj_PN(parent2, "re_lay3", i);
            for (j = 0; j < 13; j++) {
                Layout_GetLayObj_P(parent, j + 2)->disp = 0;
            }
        }

        for (i = 0; i < 2; i++) {
            parent = Layout_GetLayObj_PN(parent2, "re_lay3", i);
            switch (i) {
            case 0:
                Layout_GetLayObj_P(parent, 1)->disp = 0;
                sprintf(str, "ch%02d", plyr_no[0]);
                obj = Layout_GetLayObj_P(parent, 15);
                Layout_ChangeLayout_Parts(obj, str);
                obj->disp = 1;
                sprintf(str, "ch%02d", plyr_no[1]);
                obj = Layout_GetLayObj_P(parent, 16);
                Layout_ChangeLayout_Parts(obj, str);
                obj->disp = 1;
                sprintf(str, "ch%02d", plyr_no[2]);
                obj = Layout_GetLayObj_P(parent, 17);
                Layout_ChangeLayout_Parts(obj, str);
                obj->disp = 1;
                break;
            case 1:
                sprintf(str, "ch%02d", plyr_no[3] + 1);
                Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, 1), str);
                Layout_GetLayObj_P(parent, 1)->disp = 1;
                Layout_GetLayObj_P(parent, 15)->disp = 0;
                Layout_GetLayObj_P(parent, 16)->disp = 0;
                Layout_GetLayObj_P(parent, 17)->disp = 0;
                break;
            }
        }
    } else {
        if (game->is_singles) {
            Layout_GetLayObj_NN("re_lay0", "re_lay11", 0)->disp = 0;

            parent2 = Layout_GetLayObj_NN("re_lay0", "re_lay2", 0);

            for (i = 0; i < 2; i++) {
                Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent2, i * 2 + 4), num1_str[score[i] / 10 % 10]);
                Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent2, i * 2 + 5), num1_str[score[i] % 10]);
                if (score[i] / 10 == 0) {
                    Layout_GetLayObj_P(parent2, i * 2 + 4)->disp = 0;
                } else {
                    Layout_GetLayObj_P(parent2, i * 2 + 4)->disp = 1;
                }
            }
            {
                int min;
                int second;

                min = time / 60;
                if (min >= 1000) {
                    min = 999;
                }
                second = time % 60;
                if (second >= 60) {
                    second = 59;
                }
                if (time / 60 > 100) {
                    Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent2, 8), num2_str[min / 100]);
                } else {
                    Layout_GetLayObj_P(parent2, 8)->disp = 0;
                }
                min %= 100;
                if (time / 60 > 10) {
                    Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent2, 9), num2_str[min / 10]);
                } else {
                    Layout_GetLayObj_P(parent2, 9)->disp = 0;
                }
                min %= 10;
                Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent2, 10), num2_str[min]);

                if (second > 10) {
                    Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent2, 12), num2_str[second / 10]);
                } else {
                    Layout_GetLayObj_P(parent2, 12)->disp = 0;
                }
                second %= 10;
                Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent2, 13), num2_str[second]);
            }
            for (i = 0; i < 2; i++) {
                parent = Layout_GetLayObj_PN(parent2, "re_lay3", i);

                sprintf(str, "ch%02d", plyr_no[i] + 1);

                Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, 1), str);
                Layout_GetLayObj_P(parent, 1)->disp = 1;
                Layout_GetLayObj_P(parent, 15)->disp = 0;
                Layout_GetLayObj_P(parent, 16)->disp = 0;
                Layout_GetLayObj_P(parent, 17)->disp = 0;

                parent = Layout_GetLayObj_PN(parent2, "re_lay3", i);
                for (j = 0; j < 13; j++) {
                    tmp = name[i][j];
                    if (tmp == '\0') {
                        Layout_GetLayObj_P(parent, j + 2)->disp = 0;
                    } else {
                        switch (tmp) {
                        case '.':
                            sprintf(str, "alpha_co", tmp);
                            Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, j + 2), str);
                            break;
                        case '-':
                            sprintf(str, "alpha_ha", tmp);
                            Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, j + 2), str);
                            break;
                        default:
                            sprintf(str, "alpha_%c", tmp);
                            Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, j + 2), str);
                            break;
                        }
                    }
                }
            }
        } else {
            Layout_GetLayObj_NN("re_lay0", "re_lay2", 0)->disp = 0;
            parent2 = Layout_GetLayObj_NN("re_lay0", "re_lay11", 0);

            for (i = 0; i < 2; i++) {
                Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent2, i * 2 + 4), num1_str[score[i] / 10 % 10]);
                Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent2, i * 2 + 5), num1_str[score[i] % 10]);
                if (score[i] / 10 == 0) {
                    Layout_GetLayObj_P(parent2, i * 2 + 4)->disp = 0;
                } else {
                    Layout_GetLayObj_P(parent2, i * 2 + 4)->disp = 1;
                }
            }
            {
                int min;
                int second;

                min = time / 60;
                if (min >= 1000) {
                    min = 999;
                }
                second = time % 60;
                if (second >= 60) {
                    second = 59;
                }
                if (time / 60 > 100) {
                    Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent2, 8), num2_str[min / 100]);
                } else {
                    Layout_GetLayObj_P(parent2, 8)->disp = 0;
                }
                min %= 100;
                if (time / 60 > 10) {
                    Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent2, 9), num2_str[min / 10]);
                } else {
                    Layout_GetLayObj_P(parent2, 9)->disp = 0;
                }
                min %= 10;
                Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent2, 10), num2_str[min]);

                if (second > 10) {
                    Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent2, 12), num2_str[second / 10]);
                } else {
                    Layout_GetLayObj_P(parent2, 12)->disp = 0;
                }
                second %= 10;
                Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent2, 13), num2_str[second]);
            }
            for (i = 0; i < 2; i++) {
                int k;

                parent = Layout_GetLayObj_PN(parent2, "re_lay12", i);

                for (k = 0; k < 2; k++) {
                    sprintf(str, "ch%02d", plyr_no[i * 2 + k] + 1);

                    Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, k * 15 + 1), str);
                    Layout_GetLayObj_P(parent, k * 15 + 1)->disp = 1;

                    for (j = 0; j < 13; j++) {
                        tmp = name[i * 2 + k][j];
                        if (tmp == '\0') {
                            Layout_GetLayObj_P(parent, k * 15 + j + 2)->disp = 0;
                        } else {
                            switch (tmp) {
                            case '.':
                                sprintf(str, "alpha_co", tmp);
                                Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, k * 15 + j + 2), str);
                                break;
                            case '-':
                                sprintf(str, "alpha_ha", tmp);
                                Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, k * 15 + j + 2), str);
                                break;
                            default:
                                sprintf(str, "alpha_%c", tmp);
                                Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, k * 15 + j + 2), str);
                                break;
                            }
                        }
                    }
                }
            }
        }
    }

    parent2 = Layout_GetLayObj_NN("re_lay0", "re_lay4", 0);
    for (j = 0; j < 6; j++) {
        parent = Layout_GetLayObj_P(parent2, j);
        for (l = 0; l < 2; l++) {
            tmp = param[l][j];
            tmp1 = 100;
            if (tmp / tmp1 == 0 && param[l][j] < tmp1) {
                Layout_GetLayObj_P(parent, l * 3 + 2)->disp = 0;
            } else {
                Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, l * 3 + 2), num2_str[tmp / tmp1 % 10]);
            }
            tmp %= tmp1;
            tmp1 /= 10;
            if (tmp / tmp1 == 0 && param[l][j] < tmp1) {
                Layout_GetLayObj_P(parent, l * 3 + 3)->disp = 0;
            } else {
                Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, l * 3 + 3), num2_str[tmp / tmp1 % 10]);
            }
            tmp %= tmp1;
            tmp1 /= 10;
            Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, l * 3 + 4), num2_str[tmp / tmp1 % 10]);
        }
    }
}

/*
================
game_DeleteReSprite
================
*/
void game_DeleteReSprite(Game *game)
{
    game_EraseSprite(re_sprdata);
    Layout_TermData();
}

GameMenuSpriteData wi_sprdata[] = {
    { 1, "wi_bg01", NULL, 1 },
    { 1, "wi_bg02", NULL, 1 },
    { 4, "wi_sp01", NULL, 1 },
    { 4, "alpha", NULL, 1 },
    { 4, "num1", NULL, 1 },
    { -1, "", NULL, 1 }
};

static Win_LocalWork win_localwork;
static Win_LocalWork *wilw = &win_localwork;

/*
================
game_ReadWiMrgFile

The win and the lose screen also need the picture of the player, and the sign of the tournament: co000 and on for the
men, co100 and on for the women
================
*/
void game_ReadWiMrgFile(Game *game)
{
    RwTexture *tex;
    char str[128];
    char filename[255];
    PLYR_SAVE *save;
    GameTournament *gt;
    int i;

    for (i = 0; i < 10000; i++) {
        if (!Sound_IsCdReading()) {
            break;
        }
    }

    memset(&win_localwork, 0, sizeof(win_localwork));
    wilw->prize_money = game_GetMenuPrizeMoney() * 1000;

    gt = game_GetPlyrEntryTournament(game);

    wilw->tournament_no = gt->trnmnt_no;

    save = &game->plyr[0].save;
    game_strlower(wilw->name, save->name);

    strcpy(filename, GAME_menu_dir);

    if (save->face < 8) {
        strcat(filename, "win2.mrg");
        Cdrom_ReadMrgFile(filename, 0x100000);
        game_SetMrgfileAddress(Cdrom_GetMrgFileTopAdr());
        sprintf(str, "chr%02d", save->face + 1);
    } else {
        strcat(filename, "win3.mrg");
        Cdrom_ReadMrgFile(filename, 0x100000);
        game_SetMrgfileAddress(Cdrom_GetMrgFileTopAdr());
        sprintf(str, "chr%02d", save->face + 1);
    }
    tex = UTL_PreLoadTim2Tex("", str, 0, 0.0f, 1);
    Spr_SetSprite(tex->raster, str);
    Cdrom_ReleaseMrgFile();

    strcpy(filename, GAME_menu_dir);
    strcat(filename, "win1.mrg");
    Cdrom_ReadMrgFile(filename, 0x100000);
    game_SetMrgfileAddress(Cdrom_GetMrgFileTopAdr());
}

/*
================
game_SetWiSprite
================
*/
void game_SetWiSprite(Game *game)
{
    int gid;
    char str[128];
    RwTexture *tex;
    LayObj *parent;
    int tmp;
    int tmp1;
    int tmp2;
    int i;

    game_SetupSprite(wi_sprdata);
    Layout_Init();
    gid = Layout_SetData(Cdrom_GetMrgFileAdr("wi_lay.lbn"), "wi_lay0");
    Layout_SetDisp(gid);

    sprintf(str, "co%03d", wilw->tournament_no);
    tex = UTL_PreLoadTim2Tex("", str, 0, 0.0f, 0);
    Spr_SetSprite(tex->raster, str);

    parent = Layout_GetLayObj_NN("wi_lay0", "wi_lay3", 0);
    Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, 0), str);
    Layout_GetLayObj_P(parent, 0)->disp = 1;

    parent = Layout_GetLayObj_NN("wi_lay0", "wi_lay2", 0);
    tmp = wilw->prize_money;
    tmp1 = 1000000;
    for (i = 0; i < 7; i++) {
        tmp2 = tmp / tmp1 % 10;
        if (tmp2 == 0 && tmp1 > wilw->prize_money && i != 6) {
            Layout_GetLayObj_P(parent, i + 4)->disp = 0;
        } else {
            sprintf(str, "num1_%d", tmp2);
            Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, i + 4), str);
        }
        tmp %= tmp1;
        tmp1 /= 10;
    }
    if (wilw->prize_money < 1000000) {
        Layout_GetLayObj_P(parent, 2)->disp = 0;
    }
    if (wilw->prize_money < 1000) {
        Layout_GetLayObj_P(parent, 3)->disp = 0;
    }
    parent = Layout_GetLayObj_NN("wi_lay0", "wi_lay4", 0);
    for (i = 0; i < 13; i++) {
        if (wilw->name[i] == '\0') {
            Layout_GetLayObj_P(parent, i + 1)->disp = 0;
        } else {
            switch (wilw->name[i]) {
            case '-':
                sprintf(str, "alpha_hai");
                break;
            case '.':
                sprintf(str, "alpha_con");
                break;
            default:
                sprintf(str, "alpha_%c", wilw->name[i]);
                break;
            }
            Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, i + 1), str);
        }
    }

    Cdrom_ReleaseMrgFile();
}

/*
================
game_DispWiSprite
================
*/
void game_DispWiSprite(Game *game)
{
    char str[128];
    LayObj *parent2;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    LayObj *parent;
    LayObj *obj;    // unused as well
    PLYR_SAVE *save = &game->plyr[0].save;

    parent = Layout_GetLayObj_NN("wi_lay0", "wi_lay1", 0);

    sprintf(str, "chr%02d", save->face + 1);

    Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, 3), str);
    Layout_GetLayObj_P(parent, 3)->disp = 1;

    Layout_GetLayObj_P(parent, 3)->ky = 1.15f;
}

/*
================
game_DeleteWiSprite
================
*/
void game_DeleteWiSprite(Game *game)
{
    char str[128];
    PLYR_SAVE *save;

    save = &game->plyr[0].save;

    game_EraseSprite(wi_sprdata);

    sprintf(str, "chr%02d", save->face + 1);

    Spr_Delete(Spr_GetSprInfoByName(str));
    UTL_ReleasePreLoadTexOne(str);

    sprintf(str, "co%03d", wilw->tournament_no);
    Spr_Delete(Spr_GetSprInfoByName(str));
    UTL_ReleasePreLoadTexOne(str);

    Layout_TermData();
}

GameMenuSpriteData lo_sprdata[] = {
    { 1, "lo_bg01", NULL, 1 },
    { 1, "lo_bg02", NULL, 1 },
    { 4, "lo_sp01", NULL, 1 },
    { 4, "num1", NULL, 1 },
    { -1, "", NULL, 1 }
};

static Lose_LocalWork lose_localwork;
static Lose_LocalWork *lolw = &lose_localwork;

/*
================
game_ReadLoMrgFile
================
*/
void game_ReadLoMrgFile(Game *game)
{
    RwTexture *tex;
    char str[128];
    char filename[255];
    PLYR_SAVE *save;
    int i;
    GameTournament *gt;

    for (i = 0; i < 10000; i++) {
        if (!Sound_IsCdReading()) {
            break;
        }
    }

    memset(&lose_localwork, 0, sizeof(lose_localwork));
    lolw->prize_money = game_GetMenuPrizeMoney() * 1000;

    gt = game_GetPlyrEntryTournament(game);

    lolw->tournament_no = gt->trnmnt_no;

    save = &game->plyr[0].save;
    strcpy(filename, GAME_menu_dir);
    strcat(filename, "lose2.mrg");
    Cdrom_ReadMrgFile(filename, 0x100000);
    game_SetMrgfileAddress(Cdrom_GetMrgFileTopAdr());

    sprintf(str, "chr%02d", save->face + 1);

    tex = UTL_PreLoadTim2Tex("", str, 0, 0.0f, 1);
    Spr_SetSprite(tex->raster, str);
    Cdrom_ReleaseMrgFile();

    strcpy(filename, GAME_menu_dir);
    strcat(filename, "lose1.mrg");
    Cdrom_ReadMrgFile(filename, 0x100000);
    game_SetMrgfileAddress(Cdrom_GetMrgFileTopAdr());
}

/*
================
game_SetLoSprite
================
*/
void game_SetLoSprite(Game *game)
{
    int gid;
    char str[128];
    LayObj *parent2;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    LayObj *parent;
    LayObj *obj;    // unused as well
    PLYR_SAVE *save;
    RwTexture *tex;
    int i;
    int tmp;
    int tmp1;
    int tmp2;

    game_SetupSprite(lo_sprdata);
    Layout_Init();
    gid = Layout_SetData(Cdrom_GetMrgFileAdr("lo_lay.lbn"), "lo_lay0");
    Layout_SetDisp(gid);

    save = &game->plyr[0].save;
    parent = Layout_GetLayObj_NN("lo_lay0", "lo_lay1", 0);

    sprintf(str, "chr%02d", save->face + 1);

    Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, 3), str);
    Layout_GetLayObj_P(parent, 3)->disp = 1;

    sprintf(str, "co%03d", lolw->tournament_no);
    tex = UTL_PreLoadTim2Tex("", str, 0, 0.0f, 0);
    Spr_SetSprite(tex->raster, str);

    parent = Layout_GetLayObj_NN("lo_lay0", "lo_lay3", 0);
    Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, 1), str);
    Layout_GetLayObj_P(parent, 1)->disp = 1;

    if ((game->wt.month == 9 && game->wt.week == 3) || game->wt.month == 10) {
        Layout_GetLayObj_P(parent, 0)->disp = 0;
    }

    parent = Layout_GetLayObj_NN("lo_lay0", "lo_lay2", 0);
    tmp = lolw->prize_money;
    tmp1 = 1000000;
    for (i = 0; i < 7; i++) {
        tmp2 = tmp / tmp1 % 10;
        if (tmp2 == 0 && i != 6 && tmp1 > lolw->prize_money) {
            Layout_GetLayObj_P(parent, i + 4)->disp = 0;
        } else {
            sprintf(str, "num1_%d", tmp2);
            Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, i + 4), str);
        }
        tmp %= tmp1;
        tmp1 /= 10;
    }
    if (lolw->prize_money < 1000000) {
        Layout_GetLayObj_P(parent, 2)->disp = 0;
    }
    if (lolw->prize_money < 1000) {
        Layout_GetLayObj_P(parent, 3)->disp = 0;
    }
    Cdrom_ReleaseMrgFile();
}

/*
================
game_DispLoSprite
================
*/
void game_DispLoSprite(Game *game)
{
}

/*
================
game_DeleteLoSprite
================
*/
void game_DeleteLoSprite(Game *game)
{
    char str[128];
    PLYR_SAVE *save;

    save = &game->plyr[0].save;

    game_EraseSprite(lo_sprdata);

    sprintf(str, "chr%02d", save->face + 1);

    Spr_Delete(Spr_GetSprInfoByName(str));
    UTL_ReleasePreLoadTexOne(str);

    sprintf(str, "co%03d", lolw->tournament_no);
    Spr_Delete(Spr_GetSprInfoByName(str));
    UTL_ReleasePreLoadTexOne(str);

    Layout_TermData();
}

GameMenuSpriteData ra_sprdata[] = {
    { 4, "ra_sp01", NULL, 1 },
    { 4, "alpha2", NULL, 1 },
    { 4, "num1", NULL, 1 },
    { 4, "num2", NULL, 1 },
    { 4, "nation", NULL, 1 },
    { -1, "", NULL, 1 }
};

static Rank_LocalWork rank_localwork;
static Rank_LocalWork *ralw = &rank_localwork;

/*
================
game_ReadRaMrgFile
================
*/
void game_ReadRaMrgFile(void)
{
    int i;
    char filename[255];

    for (i = 0; i < 10000; i++) {
        if (!Sound_IsCdReading()) {
            break;
        }
    }
    strcpy(filename, GAME_menu_dir);
    strcat(filename, "ranking.mrg");
    Cdrom_ReadMrgFile(filename, 0x100000);

    game_SetMrgfileAddress(Cdrom_GetMrgFileTopAdr());
}

/*
================
game_SetRaSprite

Fills the table: the first ten of the ranking, and as number 10 the user's player, who is shown below them if not among
them. The lines start outside the screen, by turns on the right and on the left
================
*/
void game_SetRaSprite(Game *game)
{
    int i;
    int gid;
    int my;
    LayObj *parent2;
    LayObj *parent;

    game_SetupSprite(ra_sprdata);
    Layout_Init();
    gid = Layout_SetData(Cdrom_GetMrgFileAdr("ra_lay.lbn"), "ra_lay0");
    Layout_SetDisp(gid);

    memset(&rank_localwork, 0, sizeof(rank_localwork));
    for (i = 0; i < 11; i++) {
        memset(ralw->name[i], 0, 4);
    }

    ralw->month = game->wt.month;

    for (i = 0; i < 10; i++) {
        int cno;

        cno = game->wt.rnk_chr_no[i];
        ralw->disprank[i] = game_GetWTRanking(game, cno);
        if (cno == 16) {
            ralw->rank = i;
            game_strlower(ralw->name[i], game->plyr[0].save.name);
            ralw->money[i] = game_GetPrizeMoney(game, cno) * 1000;
            ralw->nation_str[i] = game_GetMenuNation2Name(game->plyr[0].save.nationality);
        } else {
            if (game_IsZakoChara(cno)) {
                GameZako *zako;

                zako = game_GetZakoData(game, cno);
                game_strlower(ralw->name[i], zako->name);
                ralw->money[i] = game_GetPrizeMoney(game, cno) * 1000;
                ralw->nation_str[i] = zako->nation;
            } else {
                game_strlower(ralw->name[i], PLYR_GetName(cno));
                ralw->money[i] = game_GetPrizeMoney(game, cno) * 1000;
                ralw->nation_str[i] = game_GetMenuNation2Name(PLYR_GetNationality(cno));
            }
        }

        parent2 = Layout_GetLayObj_NN("ra_lay0", "ra_lay4", 0);
        parent = Layout_GetLayObj_P(parent2, i);

        parent->offx = (i * 128 + 640) * (i & 1 ? 1 : -1);
    }

    my = 16;
    for (i = 0; i < 46; i++) {
        if (my == game->wt.rnk_chr_no[i]) {
            break;
        }
    }
    ralw->rank = i;
    game_strlower(ralw->name[10], game->plyr[0].save.name);
    ralw->money[10] = game_GetPrizeMoney(game, my) * 1000;
    ralw->nation_str[10] = game_GetMenuNation2Name(game->plyr[0].save.nationality);

    for (i = 0; i < 11; i++) {
        if (ralw->money[i] > 9999999) {
            ralw->money[i] = 9999999;
        }
    }
    Cdrom_ReleaseMrgFile();
}

/*
================
game_DispRaSprite1

Gives the parts their pictures; called once
================
*/
void game_DispRaSprite1(Game *game)
{
    static char *month_str[12] = {
        "m_jan", "m_feb", "m_mar", "m_apr", "m_may", "m_june", "m_jul", "m_aug", "m_sep", "m_oct", "m_nov",
        "m_dec"
    };
    static char *num1_str[10] =
            { "num1_0", "num1_1", "num1_2", "num1_3", "num1_4", "num1_5", "num1_6", "num1_7", "num1_8", "num1_9" };
    static char *num2_str[10] =
            { "num2_0", "num2_1", "num2_2", "num2_3", "num2_4", "num2_5", "num2_6", "num2_7", "num2_8", "num2_9" };
    int i;
    int j;
    int tmp;
    int tmp1;
    char str[128];
    LayObj *parent2;
    LayObj *parent;
    LayObj *obj;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int blink;    // unused as well

    parent = Layout_GetLayObj_NN("ra_lay0", "ra_lay2", 0);
    Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, 1), month_str[ralw->month]);

    parent2 = Layout_GetLayObj_NN("ra_lay0", "ra_lay4", 0);
    for (i = 0; i < 10; i++) {
        parent = Layout_GetLayObj_P(parent2, i);

        if (ralw->rank == i) {
            Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, 0), "p_rank03");
            Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, 1), "p_rank04");
        }

        tmp = ralw->disprank[i];
        if (tmp >= 9) {
            Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, 26), num1_str[(tmp + 1) / 10]);
            Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, 27), num1_str[(tmp + 1) % 10]);
        } else {
            Layout_GetLayObj_P(parent, 26)->disp = 0;
            Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, 27), num1_str[tmp + 1]);
        }
        if (i > 1) {
            // the same rank as the player above: not shown again
            if (tmp == ralw->disprank[i - 1]) {
                Layout_GetLayObj_P(parent, 26)->disp = 0;
                Layout_GetLayObj_P(parent, 27)->disp = 0;
            }
        }

        for (j = 0; j < 13; j++) {
            tmp = ralw->name[i][j];
            if (tmp == '\0') {
                Layout_GetLayObj_P(parent, j + 2)->disp = 0;
            } else {
                switch (tmp) {
                case '.':
                    sprintf(str, "alpha_co");
                    break;
                case '-':
                    sprintf(str, "alpha_ha");
                    break;
                default:
                    sprintf(str, "alpha_%c", tmp);
                    break;
                }
                Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, j + 2), str);
            }
        }

        sprintf(str, "na_%s", ralw->nation_str[i]);
        Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, 15), str);
        Layout_GetLayObj_P(parent, 15)->disp = 1;

        tmp = ralw->money[i];
        tmp1 = 1000000;
        for (j = 0; j < 7; j++) {
            if (j == 6 && ralw->money[i] == 0) {
                Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, j + 19), num2_str[tmp / tmp1]);
            } else if (tmp / tmp1 == 0 && ralw->money[i] < tmp1) {
                Layout_GetLayObj_P(parent, j + 19)->disp = 0;
            } else {
                Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, j + 19), num2_str[tmp / tmp1]);
            }
            tmp %= tmp1;
            tmp1 /= 10;
        }
        if (ralw->money[i] < 1000000) {
            Layout_GetLayObj_P(parent, 17)->disp = 0;
        }
        if (ralw->money[i] < 1000) {
            Layout_GetLayObj_P(parent, 18)->disp = 0;
        }
    }
    if (ralw->rank < 10) {
        Layout_GetLayObj_P(parent2, 10)->disp = 0;
    } else {
        parent = Layout_GetLayObj_P(parent2, 10);
        Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, 26), num1_str[(ralw->rank + 1) / 10]);
        Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, 27), num1_str[(ralw->rank + 1) % 10]);

        for (j = 0; j < 13; j++) {
            tmp = ralw->name[10][j];
            if (tmp == '\0') {
                Layout_GetLayObj_P(parent, j + 2)->disp = 0;
            } else {
                switch (tmp) {
                case '.':
                    sprintf(str, "alpha_co");
                    break;
                case '-':
                    sprintf(str, "alpha_ha");
                    break;
                default:
                    sprintf(str, "alpha_%c", tmp);
                    break;
                }
                Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, j + 2), str);
            }
        }

        sprintf(str, "na_%s", ralw->nation_str[10]);

        Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, 15), str);
        Layout_GetLayObj_P(parent, 15)->disp = 1;

        tmp = ralw->money[10];
        tmp1 = 1000000;
        for (j = 0; j < 7; j++) {
            if (j == 6 && ralw->money[i] == 0) {
                Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, j + 19), num2_str[tmp / tmp1]);
            } else if (tmp / tmp1 == 0 && ralw->money[10] < tmp1) {
                Layout_GetLayObj_P(parent, j + 19)->disp = 0;
            } else {
                Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, j + 19), num2_str[tmp / tmp1]);
            }
            tmp %= tmp1;
            tmp1 /= 10;
        }
        if (ralw->money[i] < 1000000) {
            Layout_GetLayObj_P(parent, 17)->disp = 0;
        }
        if (ralw->money[i] < 1000) {
            Layout_GetLayObj_P(parent, 18)->disp = 0;
        }
    }
}

/*
================
game_DispRaSprite2

Slides the lines into the screen; then the user's player blinks
================
*/
void game_DispRaSprite2(Game *game)
{
    int i;
    int blink;
    int flag;
    LayObj *parent2 = Layout_GetLayObj_NN("ra_lay0", "ra_lay4", 0);
    LayObj *parent;

    flag = 1;
    for (i = 0; i < 11; i++) {
        float tmp;

        parent = Layout_GetLayObj_P(parent2, i);

        if (fabsf(parent->offx) < 1.0f) {
            parent->offx = 0.0f;
        } else {
            tmp = parent->offx * 0.1f;
            if (fabsf(tmp) < 1.0f) {
                tmp = tmp < 0.0f ? -1.0f : 1.0f;
            }
            parent->offx -= tmp;
        }
        if (parent->offx != 0.0f) {
            flag = 0;
        }
    }

    if (flag) {
        if (ralw->rank < 10) {
            blink = ralw->rank;
        } else {
            blink = 10;
        }
        parent = Layout_GetLayObj_P(parent2, blink);
        Layout_GetLayObj_P(parent, 0)->disp = game_BlinkPartsCommon();
        Layout_GetLayObj_P(parent, 1)->disp = game_BlinkPartsCommon();
    }
}

/*
================
game_DeleteRaSprite
================
*/
void game_DeleteRaSprite(void)
{
    game_EraseSprite(ra_sprdata);
    Layout_TermData();
}

GameMenuSpriteData gr_sprdata[] = {
    { 4, "gr_sp01", NULL, 1 },
    { 4, "alpha1", NULL, 1 },
    { 4, "num1", NULL, 1 },
    { 4, "flag", NULL, 1 },
    { 4, "pr", NULL, 1 },
    { -1, "", NULL, 1 }
};

static Growth_LocalWork growth_localwork;
static Growth_LocalWork *grlw = &growth_localwork;

/*
================
game_ReadGrMrgFile
================
*/
void game_ReadGrMrgFile(Game *game)
{
    int i;
    RwTexture *tex;
    char str[128];
    char filename[255];

    for (i = 0; i < 10000; i++) {
        if (!Sound_IsCdReading()) {
            break;
        }
    }
    strcpy(filename, GAME_menu_dir);
    strcat(filename, "growth2.mrg");
    Cdrom_ReadMrgFile(filename, 0x100000);
    game_SetMrgfileAddress(Cdrom_GetMrgFileTopAdr());

    sprintf(str, "chr%02d", game->plyr[0].save.face + 1);

    tex = UTL_PreLoadTim2Tex("", str, 0, 0.0f, 1);
    Cdrom_ReleaseMrgFile();

    strcpy(filename, GAME_menu_dir);
    strcat(filename, "growth.mrg");
    Cdrom_ReadMrgFile(filename, 0x100000);
    game_SetMrgfileAddress(Cdrom_GetMrgFileTopAdr());

    Spr_SetSprite(tex->raster, str);
}

/*
================
game_SetGrSprite
================
*/
void game_SetGrSprite(Game *game)
{
    int gid;

    game_SetupSprite(gr_sprdata);
    Layout_Init();
    gid = Layout_SetData(Cdrom_GetMrgFileAdr("gr_lay.lbn"), "gr_lay0");
    Layout_SetDispGroup(gid);

    Cdrom_ReleaseMrgFile();
}

/*
================
game_SetGrowthParam

Compares the player after the week's growth (growth[2]) with the one before (growth[1])

rank is the level, 0 (E) to 4 (A); levup the points won, next_lev those missing for the next level; bar the length of the bar,
up to 128
================
*/
void game_SetGrowthParam(Game *game)
{
    int i;
    int max;
    float all_area;
    float now_area;

    memset(&growth_localwork, 0, sizeof(growth_localwork));

    grlw->rank[0] = game_GetLevel(game->growth[2].serve);
    grlw->rank[1] = game_GetLevel(game->growth[2].fore);
    grlw->rank[2] = game_GetLevel(game->growth[2].back);
    grlw->rank[3] = game_GetLevel(game->growth[2].volley);
    grlw->rank[4] = game_GetLevel(game->growth[2].smash);
    grlw->rank[5] = game_GetLevel(game->growth[2].footwork);

    if (game_GetLevel(game->growth[1].serve) != game_GetLevel(game->growth[2].serve)) {
        grlw->levup_mark[0] = 1;
    }
    if (game_GetLevel(game->growth[1].fore) != game_GetLevel(game->growth[2].fore)) {
        grlw->levup_mark[1] = 1;
    }
    if (game_GetLevel(game->growth[1].back) != game_GetLevel(game->growth[2].back)) {
        grlw->levup_mark[2] = 1;
    }
    if (game_GetLevel(game->growth[1].volley) != game_GetLevel(game->growth[2].volley)) {
        grlw->levup_mark[3] = 1;
    }
    if (game_GetLevel(game->growth[1].smash) != game_GetLevel(game->growth[2].smash)) {
        grlw->levup_mark[4] = 1;
    }
    if (game_GetLevel(game->growth[1].footwork) != game_GetLevel(game->growth[2].footwork)) {
        grlw->levup_mark[5] = 1;
    }

    grlw->levup[0] = game->growth[2].serve - game->growth[1].serve;
    grlw->levup[1] = game->growth[2].fore - game->growth[1].fore;
    grlw->levup[2] = game->growth[2].back - game->growth[1].back;
    grlw->levup[3] = game->growth[2].volley - game->growth[1].volley;
    grlw->levup[4] = game->growth[2].smash - game->growth[1].smash;
    grlw->levup[5] = game->growth[2].footwork - game->growth[1].footwork;

    max = 0;
    for (i = 0; i < 6; i++) {
        if (grlw->levup[max] < grlw->levup[i]) {
            max = i;
        }
    }
    grlw->max_levup = max;

    for (i = 0; i < 6; i++) {
        if (grlw->rank[i] == 4) {
            grlw->next_lev[i] = 0;
        }
        switch (i) {
        case 0:
            grlw->next_lev[i] = game_GetPointToLevelAbs(grlw->rank[i] + 1) - game->growth[2].serve;
            break;
        case 1:
            grlw->next_lev[i] = game_GetPointToLevelAbs(grlw->rank[i] + 1) - game->growth[2].fore;
            break;
        case 2:
            grlw->next_lev[i] = game_GetPointToLevelAbs(grlw->rank[i] + 1) - game->growth[2].back;
            break;
        case 3:
            grlw->next_lev[i] = game_GetPointToLevelAbs(grlw->rank[i] + 1) - game->growth[2].volley;
            break;
        case 4:
            grlw->next_lev[i] = game_GetPointToLevelAbs(grlw->rank[i] + 1) - game->growth[2].smash;
            break;
        case 5:
            grlw->next_lev[i] = game_GetPointToLevelAbs(grlw->rank[i] + 1) - game->growth[2].footwork;
            break;
        }
        if (grlw->next_lev[i] == 0) {
            grlw->next_lev[i] = 1;
        }
    }

    for (i = 0; i < 6; i++) {
        all_area = game_GetPointToLevelAbs(grlw->rank[i] + 1) - game_GetPointToLevelAbs(grlw->rank[i]);
        switch (i) {
        case 0:
            now_area = game->growth[2].serve - game_GetPointToLevelAbs(grlw->rank[i]);
            break;
        case 1:
            now_area = game->growth[2].fore - game_GetPointToLevelAbs(grlw->rank[i]);
            break;
        case 2:
            now_area = game->growth[2].back - game_GetPointToLevelAbs(grlw->rank[i]);
            break;
        case 3:
            now_area = game->growth[2].volley - game_GetPointToLevelAbs(grlw->rank[i]);
            break;
        case 4:
            now_area = game->growth[2].smash - game_GetPointToLevelAbs(grlw->rank[i]);
            break;
        case 5:
            now_area = game->growth[2].footwork - game_GetPointToLevelAbs(grlw->rank[i]);
            break;
        }
        if (now_area == 0.0f) {
            grlw->bar[i] = 0.0f;
        } else {
            grlw->bar[i] = now_area / all_area * 128.0f;
        }
        printf("★all%f  now%f   %f\n", all_area, now_area, grlw->bar[i]);
    }
}

/*
================
game_DispGrSprite
================
*/
void game_DispGrSprite(Game *game)
{
    static char *rank_str[5] = { "r_e", "r_d", "r_c", "r_b", "r_a" };
    static char *num1_str[10] =
            { "num1_0", "num1_1", "num1_2", "num1_3", "num1_4", "num1_5", "num1_6", "num1_7", "num1_8", "num1_9" };
    // not used in the original either
    static char *flag_str[24] = {
        "ARG", "CAN", "FRA", "ITA", "ROM", "SWE", "AUS", "CHN", "GBR", "JPN", "RSA", "THA", "BEL", "CZE", "GER",
        "KOR", "RUS", "USA", "BRA", "ESP", "IND", "NZL", "SUI", "ZIM"
    };
    LayObj *parent2;
    LayObj *parent;
    LayObj *obj;
    int i;
    int j;
    int tmp;
    int tmp1;
    int tmpdisp;
    char str[128];

    grlw->ptype = game->plyr[0].save.type;
    grlw->nation = game->plyr[0].save.nationality;
    game_strlower(grlw->name, game->plyr[0].save.name);

    parent2 = Layout_GetLayObj_NN("gr_lay0", "gr_lay2", 0);

    tmpdisp = game_BlinkPartsCommon();
    for (i = 0; i < 6; i++) {
        parent = Layout_GetLayObj_P(parent2, i);

        sprintf(str, "sp_m%02d", i + 1);
        Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, 1), str);

        Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, 2), rank_str[grlw->rank[i]]);

        if (grlw->levup_mark[i] == 0) {
            Layout_GetLayObj_P(parent, 4)->disp = 0;
        } else {
            obj = Layout_GetLayObj_P(parent, 4);
            obj->disp = tmpdisp;
        }

        tmp = grlw->levup[i];
        tmp1 = 100000;
        for (j = 0; j < 6; j++) {
            obj = Layout_GetLayObj_P(parent, j + 5);
            if (j == 5 && grlw->levup[i] == 0) {
                Layout_ChangeLayout_Parts(obj, num1_str[tmp / tmp1]);
            } else if (tmp / tmp1 == 0 && grlw->levup[i] < tmp1) {
                obj->disp = 0;
            } else {
                Layout_ChangeLayout_Parts(obj, num1_str[tmp / tmp1]);
            }
            tmp %= tmp1;
            tmp1 /= 10;
        }

        tmp = grlw->next_lev[i];
        tmp1 = 100000;
        if (tmp >= 1000) {
            for (j = 0; j < 6; j++) {
                obj = Layout_GetLayObj_P(parent, j + 11);
                Layout_ChangeLayout_Parts(obj, "num1_h");
            }
        } else {
            for (j = 0; j < 6; j++) {
                obj = Layout_GetLayObj_P(parent, j + 11);
                if (j == 5 && grlw->next_lev[i] == 0) {
                    Layout_ChangeLayout_Parts(obj, num1_str[tmp / tmp1]);
                } else if (tmp / tmp1 == 0 && grlw->next_lev[i] < tmp1) {
                    obj->disp = 0;
                } else {
                    Layout_ChangeLayout_Parts(obj, num1_str[tmp / tmp1]);
                }
                tmp %= tmp1;
                tmp1 /= 10;
            }
        }
    }

    parent = Layout_GetLayObj_NN("gr_lay0", "gr_lay4", 0);

    sprintf(str, "flag_%s", game_GetMenuNation2Name(grlw->nation));
    Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, 1), str);

    sprintf(str, "pr_%s", game_GetMenuNation2Name(grlw->nation));
    Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, 2), str);

    sprintf(str, "sp_m%02d", grlw->max_levup + 1);
    Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, 3), str);

    for (i = 0; i < 13; i++) {
        tmp = grlw->name[i];
        if (tmp == '\0') {
            Layout_GetLayObj_P(parent, i + 4)->disp = 0;
        } else {
            switch (tmp) {
            case '.':
                sprintf(str, "alpha_con", tmp);
                break;
            case '-':
                sprintf(str, "alpha_hai", tmp);
                break;
            default:
                sprintf(str, "alpha_%c", tmp);
                break;
            }
            Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, i + 4), str);
        }
    }
    parent = Layout_GetLayObj_NN("gr_lay0", "gr_lay1", 0);

    sprintf(str, "chr%02d", game->plyr[0].save.face + 1);

    Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, 1), str);
    Layout_GetLayObj_P(parent, 1)->disp = 1;
}

/*
================
game_DeleteGrSprite
================
*/
void game_DeleteGrSprite(Game *game)
{
    char str[128];

    sprintf(str, "chr%02d", game->plyr[0].save.face + 1);

    Spr_Delete(Spr_GetSprInfoByName(str));
    UTL_ReleasePreLoadTexOne(str);
    game_EraseSprite(gr_sprdata);
    Layout_TermData();
}

/*
================
game_DrawGrowthBar

Called while the 3D scene is drawn, because it draws boxes and not sprites
================
*/
void game_DrawGrowthBar(Game *game)
{
    int i;
    LayObj *parent2;
    LayObj *parent;
    LayObj *obj;
    float x;
    float y;

    parent2 = Layout_GetLayObj_NN("gr_lay0", "gr_lay2", 0);
    for (i = 0; i < 6; i++) {
        parent = Layout_GetLayObj_P(parent2, i);
        obj = Layout_GetLayObj_PN(parent, "bar", 0);
        Layout_GetLayObj_APos(obj, &x, &y);
        Spr_DrawBoxFill(x, y, 0.0f, grlw->bar[i], 12.0f, 105, 254, 151, 255);
    }
}

/*
================
game_MnuQandA

Empty: the phase QandA is not used
================
*/
void game_MnuQandA(Game *game)
{
}

static Physical_LocalWork phlocalwork;
static Physical_LocalWork *phlw = &phlocalwork;

GameMenuSpriteData physical_sprdata[] = {
    { 4, "ph_sp01", NULL, 1 },
    { 4, "ph_num1", NULL, 1 },
    { -1, "", NULL, 1 }
};

/*
================
game_ReadPhysicalMrgFile
================
*/
void game_ReadPhysicalMrgFile(void)
{
    int i;
    char filename[255];

    for (i = 0; i < 10000; i++) {
        if (!Sound_IsCdReading()) {
            break;
        }
    }
    strcpy(filename, GAME_menu_dir);
    strcat(filename, "physical.mrg");
    Cdrom_ReadMrgFile(filename, 0x100000);
    game_SetMrgfileAddress(Cdrom_GetMrgFileTopAdr());

    memset(&phlocalwork, 0, sizeof(phlocalwork));
}

/*
================
game_SetPhysicalSprite
================
*/
void game_SetPhysicalSprite(Game *game)
{
    int gid;

    game_SetupSprite(physical_sprdata);
    Layout_Init();
    gid = Layout_SetData(Cdrom_GetMrgFileAdr("ph_lay.lbn"), "ph_lay0");
    Layout_SetDispGroup(gid);
    gid = Layout_SetData(Cdrom_GetMrgFileAdr("res_lay.lbn"), "res_lay0");
    Layout_SetUndispGroup(gid);

    game->phys_clump[0] = UTL_ReadClump("cdrom0:/menu/flag_r.dff");
    game->phys_clump[1] = UTL_ReadClump("cdrom0:/menu/flag_w.dff");

    game->phys_clump[2] = UTL_ReadClump("cdrom0:/menu/wl_bar.dff");
    game->phys_clump[3] = UTL_ReadClump("cdrom0:/menu/wl_disk.dff");

    Cdrom_ReleaseMrgFile();
}

/*
================
game_DispPhysicalModel

The athlete with the barbell or the two flags
================
*/
void game_DispPhysicalModel(Game *game)
{
    RpClump *cp;
    RwFrame *frame;
    MagMtx *mtx;
    int i;
    int j;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int lod;    // unused as well
    int t;    // unused as well
    int alpha;    // unused as well
    void *tmp_p;    // unused as well
    RhSkinAnimSkin *skin;
    static float lgt_ang = 0.0f;
    static MagVec col = { 255.0f, 255.0f, 255.0f };
    static MagVec ang = { 0.0f, 0.0f, 0.0f };
    static MagVec pos = { 0.0f, 0.0f, 10.0f };
    static float tmp = 0.0f;

    if (!phlw->disp) {
        return;
    }
    if (game->stat < 2 || game->stat >= 100) {
        return;
    }
    Mem_SetType(-13);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDINVSRCALPHA);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *) rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *) FALSE);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *) TRUE);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *) TRUE);

    LGT_SetColor(game->chara_lgt[0], col.x / 255.0f, col.y / 255.0f, col.z / 255.0f);
    LGT_DisableAll();
    LGT_Enable(game->chara_lgt[0]);

    skin = game->panm[0].skin[0];
    frame = RpAtomicGetFrame(skin->atomic);

    if (frame) {
        mtx = RwFrameGetMatrix(frame);
        if (mtx) {
            Magmtx_InitMatrix(mtx);
            Magmtx_Translate(mtx, &phlw->pos);
            Magmtx_RotateY(mtx, phlw->ang.y);
            Magmtx_Scale(mtx, 0.25f);

            RwFrameUpdateObjects(frame);
            RpAtomicRender(skin->atomic);
        }

        if (phlw->wl_disp) {
            cp = game->phys_clump[2];
            frame = RpClumpGetFrame(cp);
            mtx = RwFrameGetMatrix(frame);
            if (mtx) {
                MagVec *vp;

                *mtx = *RwFrameGetMatrix(RhSkinFrameGetFrame(skin, 8));
                vp = &mtx->pos;

                pos.y = vp->y;
                UTL_DrwClumpK(cp, &pos, &ang, 1.0f);
                UTL_DrwClumpK(game->phys_clump[3], &pos, &ang, 1.0f);
            }
        }

        if (phlw->flag_disp) {
            LGT_DisableAll();
            for (i = 0; i < 2; i++) {
                MagVec v;

                cp = game->phys_clump[i];
                frame = RpClumpGetFrame(cp);
                mtx = RwFrameGetMatrix(frame);
                tmp += 1.0f;

                switch (i) {
                case 0:
                    *mtx = *RwFrameGetMatrix(RhSkinFrameGetFrame(skin, 7));
                    break;
                case 1:
                    *mtx = *RwFrameGetMatrix(RhSkinFrameGetFrame(skin, 15));
                    break;
                }
                SET_VECTOR(&v, 2.0f, 2.0f, 2.0f);
                RwMatrixScale(mtx, &v, rwCOMBINEPRECONCAT);
                Magmtx_RotateX(mtx, tmp);
                RwMatrixUpdate(mtx);
                RwFrameUpdateObjects(frame);
                RpClumpRender(cp);
            }
        }
    }

    LGT_DisableAll();
    Mem_ReturnType();
}

/*
================
game_ChangePhysicalAnim

anm_no: 0 running, 1 the barbell, 3 and on the flags
================
*/
void game_ChangePhysicalAnim(Game *game, int anm_no)
{
    static AnimDat anmno_lst[17] = {
        { 51, 1 },
        { 298, 0 },
        { 299, 0 },
        { 300, 0 },
        { 301, 0 },
        { 302, 0 },
        { 303, 0 },
        { 304, 0 },
        { 305, 0 },
        { 306, 0 },
        { 307, 0 },
        { 308, 0 },
        { 309, 0 },
        { 310, 0 },
        { 311, 0 },
        { 312, 0 },
        { 313, 0 }
    };
    RhSkinAnimSkin *animskin;
    float spd;

    spd = 1.0f;

    animskin = game->panm[0].skin[0];

    RhSkinAnimStopAllAnims(animskin);

    RhSkinAnimDirectStartAnim(animskin, PANM_GetAnimName(anmno_lst[anm_no].ano), 0.0f, 100.0f, spd, 1.0f,
            anmno_lst[anm_no].loop, 0);

    RhSkinAnimAddTime(animskin, 1000.0f / 50.0f);
}

/*
================
game_InitPhysicalModel
================
*/
void game_InitPhysicalModel(Game *game)
{
    int i;

    for (i = 0; i < 10000; i++) {
        if (!Sound_IsCdReading()) {
            break;
        }
    }

    game->panm[0].skin[0] = RhSkinAnimSkinLoad("cdrom0:/chara/agassi0.dff");
    game->panm[1].skin[0] = RhSkinAnimSkinLoad("cdrom0:/chara/hingis0.dff");

    RhSkinAnimFrameInitialize(game->panm[0].skin[0], game->bone_frame_ary[0]);

    UTL_DisablePreLit(game->panm[0].skin[0]->atomic, NULL);
    game_MaterialWhite(game->panm[0].skin[0]->atomic, NULL);

    game_ChangePhysicalAnim(game, 0);
    game_CamSetCurIdx(game, 0);
    game->cur_calg->next_alg_no = -2;

    SET_VECTOR(&game->cur_cam->p, 0.0f, 0.0f, 0.0f);
    SET_VECTOR(&game->cur_cam->r, 0.0f, 0.0f, 0.0f);

    game->chara_lgt[0] = LGT_CreateAmbient(Rwutl_GetWorld());
}

/*
================
game_TermPhysicalModel
================
*/
void game_TermPhysicalModel(Game *game)
{
    int i;

    LGT_Destroy(game->chara_lgt[0]);
    game->chara_lgt[0] = NULL;

    RhSkinAnimSkinDestroy(game->panm[0].skin[0]);
    RhSkinAnimSkinDestroy(game->panm[1].skin[0]);

    for (i = 0; i < 4; i++) {
        Rwutl_ClumpDestroy(game->phys_clump[i]);
        game->phys_clump[i] = NULL;
    }
}

/*
================
game_ControlPhysicalSprite_Init

Shows the panels of the second and the third exercise dark until it's their turn
================
*/
void game_ControlPhysicalSprite_Init(Game *game)
{
    int i;
    char str[128];    // unused in the original as well: the debug info lists it and the stack frame has room for it
    LayObj *parent;
    LayObj *parent2;    // unused as well
    LayObj *obj;

    if (phlw->gmode) {
        // nothing under this test in the release
    } else {
        // nothing under this test in the release
    }

    if (phlw->gmode <= 0) {
        parent = Layout_GetLayObj_NN("ph_lay0", "ph_lay3", 0);
        for (i = 0; i < 2; i++) {
            obj = Layout_GetLayObj_P(parent, i);
            obj->disp = 1;
            obj->col.alpha = 64;
        }
        for (; i < 7; i++) {
            Layout_GetLayObj_P(parent, i)->disp = 0;
        }
    } else {
        parent = Layout_GetLayObj_NN("ph_lay0", "ph_lay3", 0);
        for (i = 0; i < 7; i++) {
            switch (i) {
            case 0:
            case 1:
            case 2:
            case 3:
            case 5:
                obj = Layout_GetLayObj_P(parent, i);
                obj->col.alpha = 255;
                obj->disp = 1;
                break;
            case 4:
            case 6:
                break;
            }
        }
    }

    if (phlw->gmode < 2) {
        parent = Layout_GetLayObj_NN("ph_lay0", "ph_lay4", 0);
        for (i = 0; i < 2; i++) {
            obj = Layout_GetLayObj_P(parent, i);
            obj->disp = 1;
            obj->col.alpha = 64;
        }
        for (; i < 9; i++) {
            Layout_GetLayObj_P(parent, i)->disp = 0;
        }
    } else {
        parent = Layout_GetLayObj_NN("ph_lay0", "ph_lay4", 0);
        for (i = 0; i < 9; i++) {
            obj = Layout_GetLayObj_P(parent, i);
            obj->disp = 1;
            obj->col.alpha = 255;
        }
    }
}

/*
================
game_ControlPhysicalSprite

The numbers of the exercise that runs, and at the end the results
================
*/
void game_ControlPhysicalSprite(Game *game)
{
    static char *rank_str[3] = { "res_a", "res_b", "res_c" };
    static char *info_str[5] = { "res_c02", "res_c04", "res_c05", "res_c06", "res_c03" };
    static char *type_str[4] = { "res_ty01", "res_ty02", "res_ty03", "res_ty04" };
    int i;
    char str[128];
    LayObj *parent;
    LayObj *parent2;
    LayObj *obj;

    if (phlw->gmode == 0) {
        parent2 = Layout_GetLayObj_NN("ph_lay0", "ph_lay2", 0);
        parent = Layout_GetLayObj_PN(parent2, "ph_lay5", 0);
        for (i = 0; i < 4; i++) {
            sprintf(str, "num1_%d", phlw->time_dat[i]);
            Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, i + 2), str);
        }
    }

    if (phlw->gmode == 1) {
        parent2 = Layout_GetLayObj_NN("ph_lay0", "ph_lay3", 0);
        parent = Layout_GetLayObj_PN(parent2, "ph_lay6", 0);
        for (i = 0; i < 3; i++) {
            sprintf(str, "num1_%d", phlw->weight_dat[i]);
            Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, i + 2), str);
        }
    }

    if (phlw->gmode == 2) {
        parent2 = Layout_GetLayObj_NN("ph_lay0", "ph_lay4", 0);

        sprintf(str, "command%d", phlw->command + 1);
        Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent2, 5), str);
        Layout_GetLayObj_P(parent2, 5)->disp = phlw->disp;

        parent = Layout_GetLayObj_PN(parent2, "ph_lay5", 0);
        for (i = 0; i < 4; i++) {
            sprintf(str, "num1_%d", phlw->reftime_dat[i]);
            Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, i + 2), str);
        }

        parent = Layout_GetLayObj_PN(parent2, "ph_lay7", 0);
        sprintf(str, "num1_%d", phlw->ref_score / 10 % 10);
        Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, 1), str);
        sprintf(str, "num1_%d", phlw->ref_score % 10);
        Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, 2), str);
    }

    if (game->stat == 6) {
        parent2 = Layout_GetLayObj_NN("res_lay0", "res_lay2", 0);

        obj = Layout_GetLayObj_P(parent2, 2);
        Layout_ChangeLayout_Parts(obj, rank_str[phlw->result_speed]);
        obj = Layout_GetLayObj_P(parent2, 4);
        Layout_ChangeLayout_Parts(obj, rank_str[phlw->result_weight]);
        obj = Layout_GetLayObj_P(parent2, 6);
        Layout_ChangeLayout_Parts(obj, rank_str[phlw->result_reflexes]);

        obj = Layout_GetLayObj_P(parent2, 8);
        Layout_ChangeLayout_Parts(obj, info_str[phlw->result_info]);
        obj = Layout_GetLayObj_P(parent2, 10);
        Layout_ChangeLayout_Parts(obj, type_str[phlw->result_type]);
    }
}

/*
================
game_DeletePhysicalSprite
================
*/
void game_DeletePhysicalSprite(void)
{
    game_EraseSprite(physical_sprdata);
    Layout_TermData();
}

/*
================
game_NextPhysical3Command

The next order of the flag game, never the same twice in a row: 0 raise the left flag, 1 the right one, 4 lower the left one,
5 the right one. 2, 3, 6 and 7 are the same with "don't"
================
*/
void game_NextPhysical3Command(Game *game)
{
    int old_command;

    old_command = phlw->command;

    do {
        if (RANDOM() & 1) {
            if (phlw->is_left_up) {
                if (RANDOM() & 1) {
                    phlw->command = 4;
                } else {
                    phlw->command = 6;
                }
            } else {
                if (RANDOM() & 1) {
                    phlw->command = 0;
                } else {
                    phlw->command = 2;
                }
            }
        } else {
            if (phlw->is_right_up) {
                if (RANDOM() & 1) {
                    phlw->command = 5;
                } else {
                    phlw->command = 7;
                }
            } else {
                if (RANDOM() & 1) {
                    phlw->command = 1;
                } else {
                    phlw->command = 3;
                }
            }
        }
    } while (old_command == phlw->command);
}

/*
================
game_MainPhysical

The physical test. stat: 0 and 1 load, 2 start, 3 to 5 the three exercises, 6 the results, 7 leave

3 run: press the cross button 41 times, as fast as possible
4 weights: turn the left stick to lift the barbell
5 reflexes: raise and lower two flags on command for about 15 seconds, the cross button for the right one, triangle for the left one

The best of the three results decides the type of the player: a stroker for speed, a hard hitter for strength, a net player
for reflexes, an all-round player if none is the best
================
*/
void game_MainPhysical(Game *game)
{
    static int old_ax;
    static int old_ay;
    static int ax;
    static int ay;
    int old;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    LayObj *parent;
    LayObj *obj;    // unused as well
    int btn;
    int btn_e;
    int i;    // unused as well
    int old_anm;
    int flag;
    int tmp;
    int tmp2;

    Mem_SetType2(43);

    btn = IPT_pad[0].btn;
    btn_e = IPT_pad[0].btn_e;

    old_ax = ax;
    old_ay = ay;
    ax = IPT_pad[0].ax;
    ay = IPT_pad[0].ay;

    switch (game->stat) {
    case 0:
        phlw->gmode = 0;
        game->stat++;
        // fall through
    case 1:
        game_ReadPhysicalMrgFile();
        game_SetPhysicalSprite(game);
        game_InitPhysicalModel(game);
        game->stat++;
        // fall through
    case 2:
        game->menu_slct_ok = 1;
        phlw->anim_mode = 0;
        phlw->rno[0] = 0;
        game->stat++;
        break;
    case 3:
        parent = Layout_GetLayObj_NN("ph_lay0", "ph_lay2", 0);
        switch (phlw->rno[0]) {
        case 0:
            phlw->pos.x = 1.5f;
            phlw->pos.y = 0.45f;

            phlw->pos.z = 10.0f;
            phlw->ang.y = -90.0f;
            game->disp = 1;
            phlw->rno[0]++;
            // fall through
        case 1:
            game_ControlPhysicalSprite_Init(game);
            Layout_GetLayObj_P(parent, 7)->disp = 0;
            Layout_GetLayObj_P(parent, 4)->disp = game_BlinkPartsCommon();
            if (btn_e & 0x40) {
                game_SndPlaySystem(game, 0);
                game_ChangePhysicalAnim(game, 0);

                Layout_GetLayObj_P(parent, 4)->disp = 0;
                phlw->len = 0;
                phlw->time_l = phlw->time_h = 0;
                phlw->time_dat[0] = phlw->time_dat[1] = phlw->time_dat[2] = phlw->time_dat[3] = 0;
                phlw->disp = 1;
                phlw->rno[0]++;
            }
            break;
        case 2:
            phlw->time_l += 16;    // milliseconds; time_h is seconds
            if (phlw->time_l > 1000) {
                if (phlw->time_h == 99) {
                    phlw->time_l = 999;
                    Layout_ChangeLayout_Parts(Layout_GetLayObj_P(parent, 7), "ph_res02");
                    phlw->rno[0]++;
                } else {
                    phlw->time_l = 0;
                    phlw->time_h++;
                }
            }
            phlw->time_dat[0] = phlw->time_h / 10;
            phlw->time_dat[1] = phlw->time_h % 10;
            phlw->time_dat[2] = phlw->time_l / 100;
            phlw->time_dat[3] = phlw->time_l / 10 % 10;
            Layout_GetLayObj_P(parent, 3)->disp = game_BlinkPartsCommon();

            if (btn_e & 0x40) {
                phlw->pos.x += -0.0625;
                if (++phlw->len > 40) {
                    phlw->rno[0]++;
                }
            }
            break;
        case 3:
            Layout_GetLayObj_P(parent, 7)->disp = 1;

            if (++phlw->cnt[0] > 60) {
                phlw->run_time_result = phlw->time_h * 1000 + phlw->time_l;
                phlw->disp = 0;
                phlw->rno[0] = 0;
                phlw->cnt[0] = 0;
                phlw->gmode = 1;
                game->stat++;
            }
            break;
        }

        break;
    case 4:
        parent = Layout_GetLayObj_NN("ph_lay0", "ph_lay3", 0);
        switch (phlw->rno[0]) {
        case 0:
            phlw->pos.x = 0.0f;
            phlw->pos.y = -0.5f;

            phlw->pos.z = 10.0f;
            phlw->ang.y = 0.0f;
            phlw->weight = 50.0f;

            phlw->sp = 60.0f;
            phlw->pow = 80.0f;

            phlw->rno[0]++;
            break;
        case 1:
            game_ControlPhysicalSprite_Init(game);
            Layout_GetLayObj_P(parent, 6)->disp = 0;
            Layout_GetLayObj_P(parent, 4)->disp = game_BlinkPartsCommon();
            if (btn_e & 0x40) {
                game_SndPlaySystem(game, 0);
                game_ChangePhysicalAnim(game, 1);
                Layout_GetLayObj_P(parent, 4)->disp = 0;
                phlw->weight_dat[0] = phlw->weight_dat[1] = phlw->weight_dat[2] = 0;
                phlw->rno[0]++;
                phlw->rno[1] = 0;
                phlw->cnt[0] = 50;
                phlw->cnt[1] = 0;
                phlw->anim_mode = 1;
                phlw->disp = 1;
                phlw->wl_disp = 1;
            }
            break;
        case 2:
            Layout_GetLayObj_P(parent, 3)->disp = game_BlinkPartsCommon();

            switch (phlw->rno[1]) {
            case 0:
                if (ax < 0 && ay < 0) {
                    phlw->rno[1]++;
                }
                break;
            case 1:
                if (ax > 0 && ay < 0) {
                    phlw->rno[1]++;
                }
                break;
            case 2:
                if (ax > 0 && ay > 0) {
                    phlw->rno[1]++;
                }
                break;
            case 3:
                if (ax < 0 && ay > 0) {
                    phlw->rno[1]++;
                }
                break;
            case 4:
                phlw->cnt[0]++;
                phlw->rvcnt = phlw->cnt[1];
                phlw->cnt[1] = 0;
                phlw->rno[1] = 0;
                phlw->rno[2] = 0;
                break;
            }
            phlw->cnt[1]++;
            if (phlw->cnt[1] > 40) {
                phlw->cnt[1] = 40;
                phlw->rvcnt = 40;
            }

            switch (phlw->rno[2]) {
            case 0:
                if (ax < 0 && ay < 0) {
                    phlw->rno[2]++;
                }
                break;
            case 1:
                if (ax < 0 && ay > 0) {
                    phlw->rno[2]++;
                }
                break;
            case 2:
                // guess: ax > 0 && ay > 0 and then ax > 0 && ay < 0 were meant, the round of rno[1] backwards
                if (ax < 0 && ay > 0) {
                    phlw->rno[2]++;
                }
                break;
            case 3:
                if (ax < 0 && ay < 0) {
                    phlw->rno[2]++;
                }
                break;
            case 4:
                phlw->cnt[0]++;
                phlw->lvcnt = phlw->cnt[2];
                phlw->cnt[2] = 0;
                phlw->rno[1] = 0;
                phlw->rno[2] = 0;
            }
            phlw->cnt[2]++;
            if (phlw->cnt[2] > 40) {
                phlw->cnt[2] = 40;
                phlw->lvcnt = 40;
            }

            if (phlw->rvcnt > phlw->lvcnt) {
                if (phlw->rvcnt == 40) {
                    tmp2 = phlw->lvcnt;
                } else {
                    tmp2 = 40;
                }
            }
            if (phlw->rvcnt <= phlw->lvcnt) {
                if (phlw->lvcnt == 40) {
                    tmp2 = phlw->rvcnt;
                } else {
                    tmp2 = 40;
                }
            }
            if ((int) phlw->sp > tmp2) {
                phlw->pow += 1.0f;
            } else if (tmp2 > (int) phlw->sp) {
                phlw->pow -= 1.0f;
            }
            if (phlw->pow > 40.0f) {
                phlw->pow = 40.0f;
            }
            if (phlw->pow < -40.0f) {
                phlw->pow = -40.0f;
            }
            if (tmp2 == 40) {
                phlw->pow -= 0.25;
                if (phlw->pow > 0.0f) {
                    phlw->wanim_count += 8.0f;
                } else {
                    phlw->wanim_count -= 2.0f;
                }
            } else {
                if (phlw->pow > 0.0f) {
                    phlw->wanim_count += 16.0f;
                } else {
                    phlw->wanim_count -= 4.0f;
                }
            }
            if (phlw->wanim_count > 1333.0f) {
                phlw->wanim_count = 1333.0f;
            }
            if (phlw->wanim_count < 0.0f) {
                phlw->wanim_count = 0.0f;
            }

            switch (phlw->rno[3]) {
            case 0:
                if (phlw->wanim_count > 1000.0f) {
                    phlw->rno[3]++;
                }
                break;
            case 1:
                if (phlw->sp > 70.0f) {
                    phlw->sp -= 0.02f;
                } else if (phlw->sp > 40.0f) {
                    phlw->sp -= 0.2f;
                } else if (phlw->sp > 20.0f) {
                    phlw->sp -= 0.05f;
                } else if (phlw->sp > 10.0f) {
                    phlw->sp -= 0.01f;
                }
                if (phlw->wanim_count > 1000.0f) {
                    phlw->weight += 0.1;
                }
                if (phlw->wanim_count < 250.0f) {
                    phlw->rno[3]++;
                }
                break;
            case 2:
                phlw->rno[3] = 0;
                phlw->rno[0]++;
                break;
            }
            phlw->weight_dat[0] = (int) phlw->weight / 100 % 10;
            phlw->weight_dat[1] = (int) phlw->weight / 10 % 10;
            phlw->weight_dat[2] = (int) phlw->weight % 10;
            break;
        case 3:
            Layout_GetLayObj_P(parent, 3)->disp = 0;
            Layout_GetLayObj_P(parent, 6)->disp = 1;
            phlw->disp = 0;
            phlw->wl_disp = 0;
            if (++phlw->cnt[1] > 60) {
                phlw->rno[0] = phlw->rno[1] = 0;
                phlw->cnt[0] = phlw->cnt[1] = 0;
                phlw->gmode = 2;
                game->stat++;
            }
            break;
        }
        break;
    case 5:
        parent = Layout_GetLayObj_NN("ph_lay0", "ph_lay4", 0);
        switch (phlw->rno[0]) {
        case 0:
            phlw->command = 0;
            phlw->ref_score = 0;
            phlw->time_l = 0;
            phlw->time_h = 15;
            phlw->reftime_dat[0] = phlw->reftime_dat[1] = phlw->reftime_dat[2] = phlw->reftime_dat[3] = 0;

            phlw->is_left_up = 0;
            phlw->is_right_up = 0;

            phlw->pos.x = 0.0f;
            phlw->pos.y = -1.2f;

            phlw->pos.z = 10.0f;
            phlw->ang.y = 0.0f;

            phlw->flag_disp = 1;
            phlw->anim_mode = 0;

            phlw->rno[0]++;
            break;
        case 1:
            game_ControlPhysicalSprite_Init(game);

            Layout_GetLayObj_P(parent, 8)->disp = 0;
            Layout_GetLayObj_P(parent, 4)->disp = game_BlinkPartsCommon();
            if (btn_e & 0x40) {
                game_SndPlaySystem(game, 0);
                game_ChangePhysicalAnim(game, 3);
                phlw->disp = 1;
                phlw->rno[0]++;
            }
            break;
        case 2:
            Layout_GetLayObj_P(parent, 4)->disp = 0;
            phlw->time_l -= 16;
            if (phlw->time_l < 0) {
                phlw->time_l = 1000;
                phlw->time_h--;
                if (phlw->time_h < 0) {
                    phlw->time_h = 0;
                    phlw->rno[0]++;
                }
            }
            phlw->reftime_dat[0] = phlw->time_h / 10 % 10;
            phlw->reftime_dat[1] = phlw->time_h % 10;
            phlw->reftime_dat[2] = phlw->time_l / 100 % 10;
            phlw->reftime_dat[3] = phlw->time_l / 10 % 10;

            old_anm = phlw->anm;
            if (btn_e & 0x40) {
                if (phlw->is_right_up) {
                    switch (phlw->anm) {
                    case 0:
                        break;
                    case 1:
                        phlw->anm = 10;
                        break;
                    case 2:
                        break;
                    case 3:
                        break;
                    case 4:
                        phlw->anm = 6;
                        break;
                    case 5:
                        break;
                    case 6:
                        break;
                    case 7:
                        break;
                    case 8:
                        break;
                    case 9:
                        break;
                    case 10:
                        break;
                    case 11:
                        phlw->anm = 10;
                        break;
                    case 12:
                        phlw->anm = 6;
                        break;
                    case 13:
                        phlw->anm = 10;
                        break;
                    }
                } else {
                    switch (phlw->anm) {
                    case 0:
                        phlw->anm = 4;
                        break;
                    case 1:
                        break;
                    case 2:
                        break;
                    case 3:
                        phlw->anm = 4;
                        break;
                    case 4:
                        break;
                    case 5:
                        break;
                    case 6:
                        phlw->anm = 4;
                        break;
                    case 7:
                        phlw->anm = 11;
                        break;
                    case 8:
                        break;
                    case 9:
                        phlw->anm = 4;
                        break;
                    case 10:
                        phlw->anm = 11;
                        break;
                    case 11:
                        break;
                    case 12:
                        phlw->anm = 4;
                        break;
                    case 13:
                        break;
                    }
                }
                phlw->is_right_up ^= 1;
                if (old_anm != phlw->anm) {
                    game_ChangePhysicalAnim(game, phlw->anm + 3);
                }
            } else if (btn_e & 0x10) {
                if (phlw->is_left_up) {
                    switch (phlw->anm) {
                    case 0:
                        break;
                    case 1:
                        phlw->anm = 12;
                        break;
                    case 2:
                        break;
                    case 3:
                        break;
                    case 4:
                        break;
                    case 5:
                        break;
                    case 6:
                        break;
                    case 7:
                        phlw->anm = 9;
                        break;
                    case 8:
                        break;
                    case 9:
                        break;
                    case 10:
                        phlw->anm = 9;
                        break;
                    case 11:
                        phlw->anm = 12;
                        break;
                    case 12:
                        phlw->anm = 6;
                        break;
                    case 13:
                        phlw->anm = 12;
                        break;
                    }
                } else {
                    switch (phlw->anm) {
                    case 0:
                        phlw->anm = 7;
                        break;
                    case 1:
                        break;
                    case 2:
                        break;
                    case 3:
                        phlw->anm = 7;
                        break;
                    case 4:
                        phlw->anm = 13;
                        break;
                    case 5:
                        break;
                    case 6:
                        phlw->anm = 7;
                        break;
                    case 7:
                        break;
                    case 8:
                        break;
                    case 9:
                        phlw->anm = 7;
                        break;
                    case 10:
                        break;
                    case 11:
                        break;
                    case 12:
                        phlw->anm = 13;
                        break;
                    case 13:
                        break;
                    }
                }
                phlw->is_left_up ^= 1;
                if (old_anm != phlw->anm) {
                    game_ChangePhysicalAnim(game, phlw->anm + 3);
                }
            }
            flag = 0;

            switch (phlw->command) {
            case 0:
            case 1:
            case 4:
            case 5:
                if (old_anm != phlw->anm) {
                    flag = -1;
                    switch (phlw->command) {
                    case 0:
                        if (phlw->is_left_up == 1) {
                            flag = 1;
                        }
                        break;
                    case 1:
                        if (phlw->is_right_up == 1) {
                            flag = 1;
                        }
                        break;
                    case 4:
                        if (!phlw->is_left_up) {
                            flag = 1;
                        }
                        break;
                    case 5:
                        if (!phlw->is_right_up) {
                            flag = 1;
                        }
                        break;
                    default:
                        break;
                    }
                }
                break;
            case 2:
            case 3:
            case 6:
            case 7:
                phlw->cnt[0]++;
                if (old_anm != phlw->anm) {
                    flag = -1;
                }
                if (phlw->cnt[0] > 60) {
                    flag = 1;
                }
                break;
            }
            if (flag == 0) {
                // nothing under this test in the release; 2001, line 3275: the same
            } else if (flag == 1) {
                phlw->ref_score++;
                game_NextPhysical3Command(game);
                phlw->cnt[0] = 0;
            } else if (flag == -1) {
                phlw->ref_score--;
                if (phlw->ref_score < 0) {
                    phlw->ref_score = 0;
                }
                game_NextPhysical3Command(game);
                phlw->cnt[0] = 0;
            }
            break;
        case 3:
            Layout_GetLayObj_P(parent, 3)->disp = 0;
            Layout_GetLayObj_P(parent, 8)->disp = 1;
            phlw->disp = 0;
            if (++phlw->cnt[1] > 60) {
                phlw->rno[0] = phlw->rno[1] = 0;
                phlw->cnt[0] = phlw->cnt[1] = 0;
                game->stat = 6;
            }
            break;
        }
        break;
    case 6:
        switch (phlw->rno[0]) {
        case 0:
            // 0 is A, 1 B, 2 C
            tmp = phlw->run_time_result;
            if (tmp < 4500) {
                phlw->result_speed = 0;
            } else if (tmp < 6000) {
                phlw->result_speed = 1;
            } else {
                phlw->result_speed = 2;
            }

            if (phlw->weight > 150.0f) {
                phlw->result_weight = 0;
            } else if (phlw->weight > 100.0f) {
                phlw->result_weight = 1;
            } else {
                phlw->result_weight = 2;
            }

            if (phlw->ref_score > 16) {
                phlw->result_reflexes = 0;
            } else if (phlw->ref_score > 10) {
                phlw->result_reflexes = 1;
            } else {
                phlw->result_reflexes = 2;
            }

            game->plyr[0].save.type = 1;
            phlw->result_info = 1;
            phlw->result_type = 1;

            if (phlw->result_speed + phlw->result_weight + phlw->result_reflexes < 3) {
                phlw->result_info = 4;
            }

            if (phlw->result_speed < phlw->result_weight) {
                if (phlw->result_speed < phlw->result_reflexes) {
                    game->plyr[0].save.type = 3;
                    phlw->result_info = 3;
                    phlw->result_type = 3;
                }
            }
            if (phlw->result_weight < phlw->result_speed) {
                if (phlw->result_weight < phlw->result_reflexes) {
                    game->plyr[0].save.type = 2;
                    phlw->result_info = 2;
                    phlw->result_type = 2;
                }
            }
            if (phlw->result_reflexes < phlw->result_speed) {
                if (phlw->result_reflexes < phlw->result_weight) {
                    game->plyr[0].save.type = 0;
                    phlw->result_info = 0;
                    phlw->result_type = 0;
                }
            }

            Layout_SetUndispGroup(0);
            Layout_SetDispGroup(1);
            phlw->rno[0]++;
            break;
        case 1:
            if (btn_e & 0x40) {
                game_SndPlaySystem(game, 0);
                game->stat = 7;
                phlw->rno[0] = 0;
            }
            break;
        }
        break;
    case 7:
        if (game->exit_timer++ >= 20) {
            game->next_phase = game->phase_after_exit = 20;
            game->disp = 0;

            game_DeletePhysicalSprite();
            game_TermPhysicalModel(game);
            game->next_phase = game->phase_after_exit;
        }
        break;
    }

    if (game->disp) {
        game_ControlPhysicalSprite(game);

        if (phlw->disp) {
            switch (phlw->anim_mode) {
            case 0:
                RhSkinAnimAddTime(game->panm[0].skin[0], 1000.0f / 50.0f);
                break;
            case 1:
                {
                    RhSkinAnimSkin *animskin;
                    float spd;

                    spd = 1.0f;
                    animskin = game->panm[0].skin[0];

                    RhSkinAnimStopAllAnims(animskin);

                    RhSkinAnimDirectStartAnim(animskin, PANM_GetAnimName(298), 0.0f, 100.0f, spd, 1.0f, 0, 0);

                    RhSkinAnimAddTime(animskin, phlw->wanim_count);
                }
                break;
            }
        }
    }

    Mem_ReturnType2();
}
