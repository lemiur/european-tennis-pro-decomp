// game.c -- the game's phases, from the first screen to the ending, and the call that runs one frame
//
// GAME_Exec calls the function of game->phase once a frame; game_func_tbl has the numbers. A phase starts with stat, timer,
// enter_timer and exit_timer at 0 and counts its own steps in stat. It ends by setting next_phase. phase_after_exit is where a
// menu goes once its closing step is through, phase_after_replay where the match goes after the replay and the emotion.
//
// game_mode: 0 training, 1 the world tour ("arcade" in the names), 2 a single match, 3 the colour mode, 4 team, 5 music. The
// main menu leads to 1 to 3 only: the training and the two other mini games are still in the code, but cannot be reached
// Buttons: 0x840 is start or cross, 0x10 triangle. Up is 0x11000, down 0x24000, left 0x48000 and right 0x82000, each on the
// pad or the left stick
// game_SndPlaySystem: 0 decide, 1 choice, 2 cancel, as the effects are called in dsound.c. 2 is also for "not possible"
// Mem_SetType2: the numbers belong to the names in game_DispMemInfo (game_lcl.c)

#include "common.h"

static BOOL ball_stop = FALSE;    // never set
int demo_num = -1;
static Game game_info;

/*
================
game_PhaseInit

The first phase, only entered at the start. Waits 60 frames, and for the animation data that game_InitWork has asked for
================
*/
void game_PhaseInit(Game *game)
{
    if (!Cdrom_IsLoadFileEnd()) {
        return;
    }
    if (game->timer < 60) {
        return;
    }

    PANM_LoadDataEnd();

    game->next_phase = 1;
}

/*
================
game_PhaseDrwInit

Readies the drawing for the menus. Then comes the memory card after the start, and later the main menu or the title
================
*/
void game_PhaseDrwInit(Game *game)
{
    Mem_SetType2(16);
    if (game->stat == 0) {
        if (game->boot) {
            LANG_Set(1);

            game->language = LANG_Get();
        }
        game->stat++;
    }
    game_DrwInit(game);
    if (game->drw_init_stat == 5) {
        if (game->boot) {
            game->next_phase = 3;
            game_SetMenuDir(game);

            DSOUND_InitData(game->language);
            game->disp = 0;
        } else if (game->to_modeslct) {
            game->next_phase = 6;
        } else {
            game->next_phase = 4;
        }
    }

    Mem_ReturnType2();
}

/*
================
game_PhaseSlctLanguage

The choice of the language in Hard Hitter 2. Empty here, where only English is left, and nothing leads to this phase
================
*/
void game_PhaseSlctLanguage(Game *game)
{
}

/*
================
game_PhaseChkMemCard

Looks at the memory card once, after the start: loads the options and the rankings, or saves them for the first time
================
*/
void game_PhaseChkMemCard(Game *game)
{
    int ret;

    switch (game->stat) {
    case 0:
        game_MemCardInitWork(game);
        game_McInitDisp(game);
        game->no_mc_boot = 0;
        game->disp = 1;
        game->stat++;
        break;
    case 1:
        ret = game_MemCardBootCheck(game);
        FlushCache(0);
        if (ret < 0) {
            game->mc.focus = FOCUS_INIT;
            game->mc.rno[0] = 0;

            memcpy(&save_bufs.option, &game->option, sizeof(save_bufs.option));
            memcpy(&save_bufs.msc_ranking, &game->msc_ranking, sizeof(save_bufs.msc_ranking));
            memcpy(&save_bufs.shooting_ranking, &game->shooting_ranking, sizeof(save_bufs.shooting_ranking));
            MemCardSetAddress(&save_bufs);
            MemCardSetLength(sizeof(save_bufs));

            Memcard_SetMode(MC_MODE_SYSLOAD_BOOT);
            if (!MemCardSystemTerm(4)) {
                if (MemCardSystemTerm(5) == 7) {
                    if (!MemCardSystemTerm(7)) {
                        game->mc.focus = FOCUS_INIT;
                        game->mc.rno[0] = 0;

                        game->stat = 2;    // the card has the file: load it
                        break;
                    }
                }
            }

            Memcard_SetMode(MC_MODE_SYSSAVE_BOOT);

            game->stat = 3;    // no file yet: save one
        } else if (ret > 0) {
            game->no_mc_boot = 1;
            game->stat = 99;
        }
        break;
    case 2:
        ret = game_MemCardMain(game, 1);
        FlushCache(0);
        if (ret < 0) {
            game->stat = 1;
            game->mc.focus = FOCUS_INIT;
            game->mc.rno[0] = 0;
        } else if (ret > 0) {
            memcpy(&game->option, &save_bufs.option, sizeof(game->option));
            memcpy(&game->msc_ranking, &save_bufs.msc_ranking, sizeof(game->msc_ranking));
            memcpy(&game->shooting_ranking, &save_bufs.shooting_ranking, sizeof(game->shooting_ranking));

            game_SndSetBgmVolume(game->option.bgm_vol);
            Sound_ChangeMode(game->option.stereo_mode);
            game->stat = 99;
        }
        break;
    case 3:
        ret = game_MemCardMain(game, 0);
        FlushCache(0);
        if (ret < 0) {
            game->stat = 1;
        } else if (ret > 0) {
            game->stat = 99;
        }
        break;
    case 99:
        game_McTermDisp(game);
        game->disp = 0;
        game->boot = 0;

        game->next_phase = 5;
        break;
    }
}

/*
================
game_PhaseTitle

The title. Without a button the demo starts after 1584 frames
================
*/
void game_PhaseTitle(Game *game)
{
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    Mem_SetType2(17);

    switch (game->stat) {
    case 0:
        game->movie_no = 0;
        game_StopBgm(game);

        Layout_Init();
        game_ReadTitleMrgFile();
        game_SetTitleSprite();
        game->menu_slct_ok = 0;
        game_PlayBgm(game, 7);
        game->disp = 1;
        game->stat++;
        // fall through
    case 1:
        if (++game->enter_timer == 1) {
            while (Sound_IsCdReading()) {
            }
        } else if (game->enter_timer >= 26) {
            game->menu_slct_ok = 1;
            game->stat++;
        }
        break;
    case 2:
        if (IPT_menu_pad->btn_e & 0x840) {
            game_SndPlaySystem(game, 0);
            game->phase_after_exit = 6;
            game->stat = 100;
        } else if (game->timer >= 1584) {
            game->phase_after_exit = 23;
            game->stat = 100;
        }
        break;
    case 100:
        if (game->exit_timer++ < 25) {
            break;
        }
        game_DeleteTitleSprite();
        game->disp = 0;
        game->next_phase = game->phase_after_exit;

        if (game->next_phase == 5) {
            game_StopBgm(game);
        }
        break;
    }
    if (game->disp) {
        game_MoveTitleSprite(game);
    }
    Mem_ReturnType2();
}

/*
================
game_PhaseMovie

Shows the picture phoenix, the film MAGI.PSS and then RenderWare's logo; movie_no says which. This only comes after the start,
when boot is still set, so the tests for a button never hold
================
*/
void game_PhaseMovie(Game *game)
{
    MovieInfo *movi;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    RwTexture *tex;
    static int skip;
    static Cam cam;    // not used
    static SprInfo *spr;    // not used
    static char *movie_fname[] = { "\\MOVIE\\MIDAS.PSS;1", "\\MOVIE\\MAGI.PSS;1" };    // the first isn't used: a picture has its place
    int h;    // unused as well
    static int end_time[] = { 459, 476 };

    Mem_SetType2(37);
    switch (game->stat) {
    case 0:
        if (game->movie_no == 2) {
            tex = UTL_PreLoadTim2Tex("cdrom0:/", "rw_logo", 0, 0.0f, 0);
            Spr_SetSprite(tex->raster, "rw_logo");

            game->disp = 1;
            game->stat = 10;
        } else if (game->movie_no == 0) {
            tex = UTL_PreLoadTim2Tex("cdrom0:/", "phoenix", 0, 0.0f, 0);
            Spr_SetSprite(tex->raster, "phoenix");
            game->disp = 1;
            game->stat = 10;
        } else if (!MovieOpen(movie_fname[game->movie_no], 320, 240, 2)) {
            game->next_phase = 1;
        } else {
            MAIN_SetVagSw(0);
            skip = 0;
            game->stat++;
        }
        break;
    case 1:
        MovieStart();
        Spr_SetSprite(MovieGetRaster(), "movie_spr");
        game->timer = 0;
        game->disp = 1;
        game->stat++;
        break;
    case 2:
        // BUG: if two of these come in one frame, stat jumps over 3, and no case takes it from there
        if (game->timer >= end_time[game->movie_no]) {
            game->stat++;
        }
        if (!MovieIsPlaying()) {
            game->stat++;
        }
        if (!game->boot) {
            if (IPT_menu_pad->btn_e & 0x840) {
                game_SndPlaySystem(game, 0);
                skip = 1;
                game->stat++;
            }
        }
        break;
    case 3:
        if (game->movie_no != 2) {    // also after the picture phoenix, where there is no film: both calls do nothing then
            MovieClose();
            Spr_Delete(Spr_GetSprInfoByName("movie_spr"));
        }
        game->disp = 0;
        MAIN_SetVagSw(1);
        if (game->movie_no >= 2 || skip) {
            if (skip) {
                game->phase_after_exit = 4;
            } else {
                game->phase_after_exit = 23;
            }
        } else {
            game->phase_after_exit = 5;
        }
        game->stat = 100;
        break;
    case 10:
        if (!game->boot && (IPT_menu_pad->btn_e & 0x840)) {
            game_SndPlaySystem(game, 0);
            skip = 1;
            game->stat = 3;
        } else if (game->timer >= 151) {
            game->stat = 3;
        }
        break;
    case 100:
        if (game->movie_no == 2) {
            Spr_Delete(Spr_GetSprInfoByName("rw_logo"));
            UTL_ReleasePreLoadTexOne("rw_logo");
        }

        if (game->movie_no == 0) {
            Spr_Delete(Spr_GetSprInfoByName("phoenix"));
            UTL_ReleasePreLoadTexOne("phoenix");
        }

        game->movie_no = (game->movie_no + 1) % 3;
        game->next_phase = game->phase_after_exit;
        break;
    }
    Mem_ReturnType2();
}

/*
================
game_PhaseModeSlct

The main menu (stat 2): the world tour, a single match, the colour mode, the options. The first two ask one more question, in
stat 3 (a new player or a saved one) and 4 (singles or doubles). 6 to 8 load the saved player
================
*/
void game_PhaseModeSlct(Game *game)
{
    static int select = 0;
    static int sub_select = 0;
    int i;
    int old;
    int ret;
    float scale;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    LayObj *lay;    // unused as well
    static BOOL wt_cont;

    Mem_SetType2(18);

    switch (game->stat) {
    case 0:
        game->game_mode = 0;

        Layout_Init();
        game_ReadGmodeMrgFile();
        game_SetGmodeSprite();

        game_McInitDisp(game);

        if (game->prev_phase == 4 || game->to_modeslct) {
            game_PlayBgm(game, 0);
        }
        game->plyr_save_buf[0].type = -1;
        game->plyr_save_buf[1].type = -1;
        game->plyr_save_buf[2].type = -1;
        game->plyr_save_buf[3].type = -1;

        game->to_modeslct = 0;
        game->demo_flag = 0;
        game->still_flag = FALSE;
        game->disp = 1;
        game->stat++;

        for (i = 0; i < 4; i++) {
            Layout_GetLayObj("layout2", i)->offx = -640 - i * 160;
        }
        // fall through
    case 1:
        if (game->enter_timer++ >= 21) {
            game->menu_slct_ok = 1;
            game->stat++;
        }
        break;
    case 2:
        game->game_mode = -1;

        for (i = 0; i < 4; i++) {
            float tmp;

            tmp = Layout_GetLayObj("layout2", i)->offx;
            tmp *= 0.85f;
            if (fabs(tmp) < 0.5) {
                tmp = 0.0f;
            }
            Layout_GetLayObj("layout2", i)->offx = tmp;
        }

        old = select;
        if (IPT_menu_pad->btn_e & 0x11000) {
            select = MAX(0, select - 1);
        } else if (IPT_menu_pad->btn_e & 0x24000) {
            select = MIN(3, select + 1);
        } else if (IPT_menu_pad->btn_e & 0x840) {
            for (i = 0; i < 4; i++) {
                Layout_GetLayObj("layout2", i)->offx = 0.0f;
            }
            game_SndPlaySystem(game, 0);
            game->round_no = 0;
            game->enter_timer = 20;

            switch (select) {
            case 0:
                game_InitArcadeModeWork(game);
                game->game_mode = 1;
                game->stat = 3;
                for (i = 0; i < 2; i++) {
                    Layout_GetLayObj("layout4", i)->offx = -320 - i * 160;
                }
                break;
            case 1:
                game->game_mode = 2;
                game->stat = 4;
                for (i = 0; i < 2; i++) {
                    Layout_GetLayObj("layout5", i)->offx = -320 - i * 160;
                }
                break;
            case 2:
                game->game_mode = 3;
                game_InitColorModeWork(game);
                game->phase_after_exit = 24;
                game_SndPlaySystem(game, 0);

                game->stat = 5;
                break;
            case 3:
                game->phase_after_exit = 13;
                game->stat = 5;
                break;
            }
        } else if (IPT_menu_pad->btn_e & 0x10) {
            game_SndPlaySystem(game, 2);
            game->phase_after_exit = 4;
            game->stat = 5;
        }

        if (old != select) {
            game_ReqMoveGmodeSprite(game, old);
            game_SndPlaySystem(game, 1);
        }
        break;
    case 3:
        for (i = 0; i < 2; i++) {
            float tmp;

            tmp = Layout_GetLayObj("layout4", i)->offx;
            tmp *= 0.75f;
            if (fabs(tmp) < 0.5) {
                tmp = 0.0f;
            }
            Layout_GetLayObj("layout4", i)->offx = tmp;
        }
        old = sub_select;
        if (IPT_menu_pad->btn_e & 0x11000) {
            sub_select = MAX(0, sub_select - 1);
        } else if (IPT_menu_pad->btn_e & 0x24000) {
            sub_select = MIN(1, sub_select + 1);
        } else if (IPT_menu_pad->btn_e & 0x840) {
            for (i = 0; i < 2; i++) {
                Layout_GetLayObj("layout4", i)->offx = 0.0f;
            }
            game_SndPlaySystem(game, 0);
            game->round_no = 0;
            game->enter_timer = 20;
            switch (sub_select) {
            case 0:
                game->phase_after_exit = 12;
                game->stat = 5;
                break;
            case 1:
                game->phase_after_exit = 15;
                game->stat = 6;
                break;
            }
        } else if (IPT_menu_pad->btn_e & 0x10) {
            game_SndPlaySystem(game, 2);
            game->stat = 2;
        }
        if (old != sub_select) {
            game_SndPlaySystem(game, 1);
        }
        break;
    case 4:
        for (i = 0; i < 2; i++) {
            float tmp;

            tmp = Layout_GetLayObj("layout5", i)->offx;
            tmp *= 0.75f;
            if (fabs(tmp) < 0.5) {
                tmp = 0.0f;
            }
            Layout_GetLayObj("layout5", i)->offx = tmp;
        }

        old = game->is_singles;
        if (IPT_menu_pad->btn_e & 0x11000) {
            game->is_singles = 1;
        } else if (IPT_menu_pad->btn_e & 0x24000) {
            game->is_singles = 0;
        } else if (IPT_menu_pad->btn_e & 0x840) {
            for (i = 0; i < 2; i++) {
                Layout_GetLayObj("layout5", i)->offx = 0.0f;
            }
            game_SndPlaySystem(game, 0);
            game->round_no = 0;
            game->enter_timer = 20;

            game->plyr_num = game->is_singles ? 2 : 4;
            game->phase_after_exit = 9;

            for (i = 0; i < game->plyr_num; i++) {
                if (game->is_singles) {
                    game->plyr[i].team = i;
                } else {
                    game->plyr[i].team = i / 2;
                }
            }
            game->phase_after_exit = 9;
            game->stat = 5;
        } else if (IPT_menu_pad->btn_e & 0x10) {
            game_SndPlaySystem(game, 2);
            game->stat = 2;
        }
        if (old != game->is_singles) {
            game_SndPlaySystem(game, 1);
        }
        break;
    case 5:
        if (--game->enter_timer > 0) {
            break;
        }
        game->disp = 0;

        game_McTermDisp(game);

        game_DeleteGmodeSprite();
        game->next_phase = game->phase_after_exit;
        break;
    case 6:
        Memcard_SetMode(MC_MODE_LOAD);
        MemCardSetAddress(&save_buf);
        MemCardSetLength(sizeof(save_buf));
        game->mc.focus = FOCUS_INIT;
        game->mc.rno[0] = 0;

        game->stat++;
        break;
    case 7:
        ret = game_MemCardMain(game, 1);

        FlushCache(0);
        if (ret < 0) {
            game->plyr[0].chara_no |= 0x40;
            game->phase_after_exit = -1;
            game_McUndisp();
            game->stat = 3;
        } else if (ret > 0) {
            game->plyr_save_buf[0] = save_buf.plyr;
            game->plyr[0].save = save_buf.plyr;
            game->wt = save_buf.wt;
            game->plyr[0].chara_no = 16;
            game->save_seq_no_rec[0] = game->save_seq_no++;
            wt_cont = game_ContinueWorldTour(game);
            game->stat++;
        }
        break;
    case 8:
        if (--game->enter_timer > 0) {
            break;
        }
        if (!wt_cont) {
            game->phase_after_exit = 40;
        }
        game->disp = 0;

        game_McTermDisp(game);

        game_DeleteGmodeSprite();
        game->next_phase = game->phase_after_exit;
        break;
    }

    if (game->disp) {
        game_DispGmodeSprite(game, select, sub_select);
    }

    Mem_ReturnType2();
}

/*
================
game_PhaseTrLevSlct

Not in game_func_tbl: game_PhaseIntroVs calls game_MnuTraining itself
================
*/
void game_PhaseTrLevSlct(Game *game)
{
    game_MnuTraining(game);
}

/*
================
game_PhaseMiniSlct

The menu of the mini games in Hard Hitter 2. Empty here, and nothing leads to this phase
================
*/
void game_PhaseMiniSlct(Game *game)
{
}

/*
================
game_PhaseGameformSlct

Singles or doubles. Nothing leads here in this release: the main menu asks that itself
================
*/
void game_PhaseGameformSlct(Game *game)
{
    int i;
    int old;

    Mem_SetType2(19);

    switch (game->stat) {
    case 0:
        game->is_singles = 1;

        game_ReadEx1MrgFile();
        game_SetEx1Sprite(game);
        game->disp = 1;
        game->stat++;
        break;
    case 1:
        game->menu_slct_ok = 1;
        game->stat++;
        break;
    case 2:
        old = game->is_singles;
        if (IPT_menu_pad->btn_e & 0x11000) {
            game->is_singles = 1;
        } else if (IPT_menu_pad->btn_e & 0x24000) {
            game->is_singles = 0;
        } else if (IPT_menu_pad->btn_e & 0x840) {
            game_SndPlaySystem(game, 0);
            game->plyr_num = game->is_singles ? 2 : 4;

            for (i = 0; i < game->plyr_num; i++) {
                if (game->is_singles) {
                    game->plyr[i].team = i;
                } else {
                    game->plyr[i].team = i / 2;
                }
            }
            game->phase_after_exit = 9;
        } else if (IPT_menu_pad->btn_e & 0x10) {
            game_SndPlaySystem(game, 2);
            game->phase_after_exit = 6;
        }
        if (old != game->is_singles) {
            game_SndPlaySystem(game, 1);
        }
        if (game->phase_after_exit >= 0) {
            game->stat = 100;
        }
        break;
    case 100:
        if (game->exit_timer++ < 20) {
            break;
        }
        game->disp = 0;
        game_DeleteEx1Sprite();

        game->next_phase = game->phase_after_exit;
        break;
    }
    if (game->disp) {
        game_DispEx1Sprite(game);
    }
    Mem_ReturnType2();
}

/*
================
game_PhaseVsSlct

Who plays, in plyr_ptn. Singles: 0 one player against the computer, 1 two players, 2 only the computer. Doubles: 3 one player
and the computer against the computer, 4 two players against the computer, 5 two players against each other, each with the
computer, 6 three players, 7 four players, 8 only the computer
================
*/
void game_PhaseVsSlct(Game *game)
{
    int min;
    int max;
    int i;
    int j;
    int old;

    Mem_SetType2(20);

    if (game->is_singles) {
        min = 0;
        max = 2;
    } else {
        min = 3;
        max = 8;
    }

    switch (game->stat) {
    case 0:
        game_InitBg(game);
        i = game->is_singles ? 14 : 15;    // not used
        game->plyr_ptn = min;
        game->menu_slct_ok = 1;
        game_ReadEx2MrgFile();
        game_SetEx2Sprite(game);
        game_DispEx2Sprite(game);
        game->disp = 1;
        game->stat++;
        break;
    case 1:
        old = game->plyr_ptn;
        if (IPT_menu_pad->btn_e & 0x11000) {
            game->plyr_ptn--;
        } else if (IPT_menu_pad->btn_e & 0x24000) {
            game->plyr_ptn++;
        } else if (IPT_menu_pad->btn_e & 0x840) {
            game_SndPlaySystem(game, 0);
            if (game->is_singles) {
                game->plyr[0].is_cpu = game->plyr_ptn == 2;
                game->plyr[1].is_cpu = game->plyr_ptn != 1;
            } else {
                game->plyr[0].is_cpu = game->plyr_ptn == 8;
                game->plyr[1].is_cpu = game->plyr_ptn == 8 || game->plyr_ptn == 3 || game->plyr_ptn == 5;
                game->plyr[2].is_cpu = !(game->plyr_ptn == 6 || game->plyr_ptn == 7 || game->plyr_ptn == 5);
                game->plyr[3].is_cpu = game->plyr_ptn != 7;
            }

            game->cpu_num = 0;
            for (i = j = 0; i < game->plyr_num; i++) {
                if (game->plyr[i].is_cpu) {
                    game->cpu_num++;
                    game->plyr[i].cpu_no = j++;
                }
            }
            game->phase_after_exit = 10;
        } else if (IPT_menu_pad->btn_e & 0x10) {
            game_SndPlaySystem(game, 2);
            game->phase_after_exit = 6;
        }
        game->plyr_ptn = MIN(max, MAX(min, game->plyr_ptn));
        if (old != game->plyr_ptn) {
            game_SndPlaySystem(game, 1);
        }
        if (game->phase_after_exit >= 0) {
            game->stat = 100;
        }

        game_DispEx2Sprite(game);
        break;
    case 100:
        if (game->exit_timer++ < 20) {
            break;
        }
        game_TermBg(game);
        game_DeleteEx2Sprite();
        game->disp = 0;
        game->next_phase = game->phase_after_exit;
    }
    Mem_ReturnType2();
}

/*
================
game_PhaseSetSlct

The length of the match: first the games of a set (set_compo), then the sets, 1, 3 or 5
================
*/
void game_PhaseSetSlct(Game *game)
{
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int old;

    Mem_SetType2(21);

    switch (game->stat) {
    case 0:
        game_InitBg(game);
        game_ReadSeMrgFile();
        game_SetSeSprite(game);
        game->score.total_set = 1;
        game->score.set_compo = 1;
        game->menu_slct_ok = 1;
        game->disp = 1;
        game->stat++;
        break;
    case 1:
        old = game->score.set_compo;
        if (IPT_menu_pad->btn_e & 0x11000) {
            game->score.set_compo = MAX(0, game->score.set_compo - 1);
        } else if (IPT_menu_pad->btn_e & 0x24000) {
            game->score.set_compo = MIN(2, game->score.set_compo + 1);
        } else if (IPT_menu_pad->btn_e & 0x840) {
            game_SndPlaySystem(game, 0);
            game->stat++;
        } else if (IPT_menu_pad->btn_e & 0x10) {
            game_SndPlaySystem(game, 2);
            game->phase_after_exit = 9;
        }
        if (old != game->score.set_compo) {
            game_SndPlaySystem(game, 1);
        }
        break;
    case 2:
        old = game->score.total_set;
        if (IPT_menu_pad->btn_e & 0x11000) {
            game->score.total_set = MAX(1, game->score.total_set - 2);
        } else if (IPT_menu_pad->btn_e & 0x24000) {
            game->score.total_set = MIN(5, game->score.total_set + 2);
        } else if (IPT_menu_pad->btn_e & 0x840) {
            game_SndPlaySystem(game, 0);
            game->phase_after_exit = 11;
        } else if (IPT_menu_pad->btn_e & 0x10) {
            game_SndPlaySystem(game, 2);
            game->stat--;
        }
        if (old != game->score.total_set) {
            game_SndPlaySystem(game, 1);
        }
        break;
    case 100:
        if (game->exit_timer++ < 20) {
            break;
        }

        game_TermBg(game);
        game_DeleteSeSprite();

        game->disp = 0;
        game->next_phase = game->phase_after_exit;
    }
    if (game->phase_after_exit >= 0 && game->stat < 100) {
        game->stat = 100;
    }

    if (game->disp) {
        game_DispSeSprite(game);
    }
    Mem_ReturnType2();
}

/*
================
game_PhaseCourtSlct
================
*/
void game_PhaseCourtSlct(Game *game)
{
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int old;
    int num;

    Mem_SetType2(22);

    switch (game->stat) {
    case 0:
        game_InitBg(game);

        game_ReadCourtMrgFile();
        game_SetCourtSprite(game);
        game->disp = 1;
        game->menu_slct_ok = 1;

        if (game->cort.type >= 10) {
            game->cort.type = 0;
        }
        game->stat++;
        // fall through
    case 1:
        old = game->cort.type;
        num = 10;

        if (IPT_menu_pad->btn_r & 0x82000) {
            game->cort.type = MIN(num - 1, game->cort.type + 1);
        } else if (IPT_menu_pad->btn_r & 0x48000) {
            game->cort.type = MAX(0, game->cort.type - 1);
        } else if (IPT_menu_pad->btn_e & 0x840) {
            if (game_GetCourtSelType(game) == 11) {
                game_SndPlaySystem(game, 2);
            } else {
                // with R1 held, court 5 gives 4, which can't be chosen at first
                if ((IPT_menu_pad->btn & 8) && game->cort.type == 5) {
                    game->cort.type = 4;
                }
                game_SndPlaySystem(game, 0);
                game->phase_after_exit = 12;
            }
        } else if (IPT_menu_pad->btn_e & 0x10) {
            game_SndPlaySystem(game, 2);
            game->phase_after_exit = 10;
        }

        if (old != game->cort.type) {
            game_SndPlaySystem(game, 1);
        }
        if (game->phase_after_exit >= 0) {
            game->stat = 100;
        }

        game_DispCourtSprite(game);
        break;
    case 100:
        game_DeleteCourtSprite();
        game_TermBg(game);
        game->disp = 0;
        game->next_phase = game->phase_after_exit;
    }
    Mem_ReturnType2();
}

/*
================
game_PhaseCharaSlct
================
*/
void game_PhaseCharaSlct(Game *game)
{
    game_MnuCharaSlct(game);
}

/*
================
game_PhaseOption
================
*/
void game_PhaseOption(Game *game)
{
    game_MnuOption(game);
}

/*
================
game_PhaseWstartEntry
================
*/
void game_PhaseWstartEntry(Game *game)
{
    game_MnuWstart(game);
}

/*
================
game_PhaseNameEntry
================
*/
void game_PhaseNameEntry(Game *game)
{
    game_MnuNameEntry(game);
}

/*
================
game_PhasePhysical
================
*/
void game_PhasePhysical(Game *game)
{
    game_MainPhysical(game);
}

/*
================
game_PhaseQandA
================
*/
void game_PhaseQandA(Game *game)
{
    game_MnuQandA(game);
}

/*
================
game_PhasePlyrTypeSlct
================
*/
void game_PhasePlyrTypeSlct(Game *game)
{
    game_MnuPltpSlct(game);
}

/*
================
game_PhaseStyleSlct
================
*/
void game_PhaseStyleSlct(Game *game)
{
    game_MnuStylSlct(game);
}

/*
================
game_PhaseNtnltySlct
================
*/
void game_PhaseNtnltySlct(Game *game)
{
    game_MnuNtnltySlct(game);
}

/*
================
game_PhaseFormSlct
================
*/
void game_PhaseFormSlct(Game *game)
{
    game_MnuFormSlct(game);
}

/*
================
game_PhaseTourSlct
================
*/
void game_PhaseTourSlct(Game *game)
{
    game_MtMain(game);
}

/*
================
game_PhaseInitDemo

Sets up the demo, which shows recorded rallies between two computer players. Each time it is the next one of demo_tbl
================
*/
void game_PhaseInitDemo(Game *game)
{
    int i;
    static struct { int cort; int chara_no[2]; } demo_tbl[4] = {
        { 2, { 9, 11 } },
        { 1, { 1, 6 } },
        { 0, { 14, 12 } },
        { -1 }
    };

    game->demo_flag = 1;
    game->demo_timer = 3000;
    game->game_mode = 2;
    game->score.plyr_num = game->plyr_num = 2;
    for (i = 0; i < game->plyr_num; i++) {
        game->plyr[i].team = i;
        game->plyr[i].is_cpu = 1;
        game->plyr[i].cpu_no = i;
        game->cpu_level[i] = 4;
    }
    game->cpu_num = 2;
    game->plyr_ptn = 2;
    game->is_singles = 1;
    game->score.total_set = 1;
    game->score.set_compo = 0;
    game->next_phase = 24;

    demo_num++;
    if (demo_tbl[demo_num].cort == -1) {
        demo_num = 0;
    }
    game->plyr[0].chara_no = demo_tbl[demo_num].chara_no[0];
    game->plyr[1].chara_no = demo_tbl[demo_num].chara_no[1];
    game->cort.type = demo_tbl[demo_num].cort;
}

/*
================
game_PhaseInitMatch

Sets up a match, or the next round of the world tour: first the loading screen, then the match, then the court and the players
================
*/
void game_PhaseInitMatch(Game *game)
{
    int i;
    int j;
    PLYR *opp;
    PLYR *plyr;

    if (game->stat == 0) {
        game_StopBgm(game);
        RwResourcesEmptyArena();
        gamen_SprNowLoading(game);
        game->still_flag = FALSE;
        game->disp = 0;
        game->stat++;
    } else if (game->stat == 1) {
        RwResourcesEmptyArena();


        game_NrtInit(game);
        if (game->game_mode == 1) {
            game->plyr_num = 2;
            game->plyr[1].chara_no = game_GetTournamentOpponent(game);
            game_WtSetCpuLevel(game);

            game->cort.type = game_GetTourSchedule(game_GetPlyrEntryTournament(game))->cort_type;
        } else if (game->game_mode == 0) {
            game_InitTrainingModeWork(game);
        }

        game->score.plyr_num = game->plyr_num;
        game_InitPlyr(game);
        if (game->game_mode == 2) {
            // two players in the same clothes: the first one changes
            for (i = 0; i < game->plyr_num; i++) {
                plyr = &game->plyr[i];
                if (plyr->chara_no == 16) {
                    continue;
                }
                for (j = 0; j < game->plyr_num; j++) {
                    if (i != j && plyr->save.wear == game->plyr[j].save.wear) {
                        plyr->save.wear = i + (PLYR_IsMale(plyr) ? 20 : 40);
                        plyr->save.racket = i + (PLYR_IsMale(plyr) ? 20 : 30);
                        break;
                    }
                }
            }
        }

        game->capture_timer = 0;
        CORT_Init(&game->cort, game->cort.type, game->is_singles);
        Score_InitMatch(&game->score);

        // is the other side only the computer?
        game->vs_com_flag = TRUE;
        opp = game->plyr[0].opp_plyr;
        if (!opp->is_cpu) {
            game->vs_com_flag = FALSE;
        } else if (opp->pair) {
            if (!opp->pair->is_cpu) {
                game->vs_com_flag = FALSE;
            }
        }

        if (game->game_mode == 0) {
            game->score.server = 0;
        } else if (game->game_mode == 1) {
            game->score.server = RANDOM() % 2;
        }
        game->tie_break_first_server = -1;
        game->change_end = FALSE;
        game->pause_mode = 0;
        switch (game->game_mode) {
        case 3:
        case 4:
        case 5:
            game->intro_vs_mode = 1;
            break;
        default:
            game->intro_vs_mode = 0;
            break;
        }

        game->hide_game2d_flag = 0;
        game_InitRecord(game);
        game->game_play_time = 0;
        game->rply_fixed_cam_idx = 0;
        game->rply_anm_rec_cur = 0;
        game->rply_anm_cur = 0;
        game->rply_anm_num = 0;
        game->rply_file_no = 0;
        game->wink_cnt = -1;
        game->wink_timer = RANDOM() % 25 + 7;
        game->hide_mentality_flag = 0;
        game->shot_mask = 0;
        game->trng_tamadashi = FALSE;
        game->sun_v_flag = FALSE;
        game_InitAdvice(game);
        game->chara_lgt_tbl = game_GetCharaLightTbl(game);

        game->cs_alg_no = RANDOM() % 8;
        game->scene_change = 0;
        game->cam_idx_in_game = 0;
        if (game->game_mode != 1 || !game->load_ball_end) {
            game->drw_init_stat = 1;
        } else {
            game->drw_init_stat = 2;
        }
        game->stat++;
    } else {
        game_DrwInit(game);
        if (game->drw_init_stat == 5) {
            if (game->game_mode == 4) {
                game_ReadTeMrgFile();
                game_SetTeSprite(game);
            } else if (game->game_mode == 3) {
                game_ReadShMrgFile();
                game_SetShSprite(game);
            }

            game_SndInit(game);
            if (!game->demo_flag) {
                game_PlayBgm(game, 1);
            }
            switch (game->game_mode) {
            case 1:
            case 3:
            case 4:
            case 5:
                game->next_phase = 25;
                break;
            default:
                game->next_phase = 26;
                break;
            }
        }
    }
}

/*
================
game_PhaseIntroMatch

Shows the title of a mini game until a button is pressed
================
*/
void game_PhaseIntroMatch(Game *game)
{
    if (game->game_mode == 5) {
        if (IPT_menu_pad->btn_e & 0x840) {
            game_SndPlaySystem(game, 0);
            game->next_phase = 26;
        }
    } else if (game->game_mode == 4) {
        if (IPT_menu_pad->btn_e & 0x840) {
            game_SndPlaySystem(game, 0);
            game->next_phase = 26;
            Layout_SetUndispGroup(game->team_title_gid);
        }
    } else if (game->game_mode == 3) {
        if (IPT_menu_pad->btn_e & 0x840) {
            game_SndPlaySystem(game, 0);
            game->next_phase = 26;
            Layout_SetUndispGroup(game->shooting_title_gid);
        }
    } else {
        game->next_phase = 26;
    }
}

/*
================
game_PhaseInitSet
================
*/
void game_PhaseInitSet(Game *game)
{
    int cur_set;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    game->disp = 0;
    if (game->tie_break_first_server >= 0) {
        game->score.server = game->tie_break_first_server;
        game->tie_break_first_server = -1;
    }
    Score_InitSet(&game->score);
    game_ConcentrationBalance(game, 0.5f);
    game->next_phase = 27;
}

/*
================
game_PhaseInitGame

Starts a game, and has the score called if the disc is free. It doesn't wait longer than 10000 tries for that
================
*/
void game_PhaseInitGame(Game *game)
{
    int cur_set;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int i;

    game->disp = 0;
    Score_InitGame(&game->score);
    game_ConcentrationBalance(game, 0.8f);
    if (game->score.tie_break && game->score.set_compo) {
        game->tie_break_first_server = game->score.server;
    }
    game->next_phase = 28;
    if (!game->demo_flag) {
        i = 0;
        while (Sound_IsCdReading() && i < 10000) {
            i++;
        }
        if (!Sound_IsCdReading()) {
            game_NrtGameStart(game);
        }
    }
}

/*
================
game_PhaseInitPoint

Starts a point. In the team mode the serve goes round among the three players
================
*/
void game_PhaseInitPoint(Game *game)
{
    int i;

    game->disp = 0;
    game->advice.no = -1;

    if (game->game_mode == 4) {
        ScoreInfo *score;

        score = &game->score;

        score->second_service = FALSE;
        if (score->tie_break && ADVANTAGE_COURT(score)) {
            if (++score->server >= 3) {
                score->server = 0;
            }
        }
    } else {
        Score_InitPoint(&game->score);
    }

    game_SetServerAndReturner(game);
    game_InitAto(game);

    for (i = 0; i < game->plyr_num; i++) {
        if (game->change_end) {
            game->plyr[i].end ^= 1;
        }
        PLYR_CheckPosition(&game->plyr[i]);
        game_SetPointConcentration(game, i);
    }
    game_InitSkillShotCnt(game);
    if (game->phase == 28) {
        game_SetOnGameSprPtr(game);
    }

    game->change_end = FALSE;
    game->is_1st_service_fault = FALSE;

    TSK_FuncDel(game_SprTskDispServiceSpeed);
    if (!Sound_IsCdReading()) {
        game_NrtBeforeServe(game, 0);
    }
    game_SndStopEnv2(game, 0);

    game->next_phase = 29;
}

/*
================
game_PhaseInitService

Puts the players and the ball in their places for a service, the second one included
================
*/
void game_PhaseInitService(Game *game)
{
    PANM *panm;
    int i;
    int j;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    game->still_flag = FALSE;
    if (game->is_1st_service_fault) {
        game->score.second_service = TRUE;
    }
    for (i = 0; i < game->plyr_num; i++) {
        PLYR_Init2(&game->plyr[i]);
    }
    switch (game->game_mode) {
    case 0:
        game_InitTrainingPlyrPos(game);
        break;
    case 4:
        game_InitTeamPlyrPos(game);
        break;
    case 5:
        game_InitMusicQuestion(game);
        break;
    case 3:
        game_InitColorLevel(game);
        break;
    }

    for (i = 0; i < game->plyr_num; i++) {
        game->plyr_1st_volley_flag[i] = 0;
        panm = &game->panm[i];
        PANM_ReInit(panm);
        PANM_StopAll(panm);
        PANM_ReInit(panm);
        game_DrwPlayerPreProc(game, i);
        game->anm_stop[i] = 0;
        game->pad[i].btn = game->pad[i].btn_e = 0;
        game->pad[i].ax = game->pad[i].ay = 0;
    }
    game_CamSetCurIdx(game, 4);
    game->cur_calg->next_alg_no = -2;
    for (i = 0; i < game->plyr_num; i++) {
        game->ai_info[i].alg_no = -1;
        game->ai_info[i].force_alg_type = -1;
    }
    game_InitBallStat(game);
    game->mark_wait = 0;
    game->turn = game->plyr[game->score.server].team;
    game->shot_cnt = 0;
    game->net_vibraion = 0;
    game->net_vib_timer = 0;
    game->is_replay = 0;
    game_SetBallInHand(game);
    game->old_ball = game->ball;
    game_SetDispMarkTsk(game);
    game->gauge_efct_timer = 0;
    game->inchiki_ball_timer = 0;
    game->last_shot_param = NULL;
    game->advice.enable_sw = 0;
    game->sv_spdup_cnt = 0;
    game->shot_mask = 0;
    game->trng_tamadashi = FALSE;
    game->swing_out = 0;
    game->disp_sw = 1;
    game->set_ball_in_hand = TRUE;
    game->chara_lgt_tbl = game_GetCharaLightTbl(game);
    for (i = 0; i < 8; i++) {
        game->hit_ball[i].time = -1;
    }
    TSK_FuncDel(game_SprTskDispServiceSpeed);
    game->disp = 0;
    for (i = 0; i < game->plyr_num; i++) {
        game->anm_stop[i] = 0;
    }
    if (game->score.second_service) {
        game->gauge_efct_mode = 5;
    } else {
        game->gauge_efct_mode = 0;
    }
    if (!game->intro_vs_mode) {
        game->next_phase = 30;
    } else {
        game->next_phase = 31;
    }
}

/*
================
game_PhaseIntroVs

What comes before the first service of a match: in training the menu (stat 1 and 2), in a mini game the wait for a button (20),
otherwise the presentation of the players (10)
================
*/
void game_PhaseIntroVs(Game *game)
{
    static int cnt = 0;    // not used

    switch (game->stat) {
    case 0:
        if (game->demo_flag) {
            game->next_phase = 31;
            break;
        }

        if (game->game_mode == 0) {
            game_RedispTrSprite(game);

            game->intro_vs_mode = 1;
            game->cur_calg->next_alg_no = 0;

            game->stat++;
        } else if (game->game_mode == 3 || game->game_mode == 4 || game->game_mode == 5) {
            if (game->game_mode == 5) {
                game->cur_calg->next_alg_no = 21;
            } else if (game->game_mode == 3) {
                game->cur_calg->next_alg_no = 22;
            } else {
                game->cur_calg->next_alg_no = 0;
            }
            game->stat = 20;
        } else {
            TSK_Set(1, game_SprTskDispIntroVs)->ptr = game;
            game_CamSetCurIdx(game, 4);
            game->cur_calg->next_alg_no = 15;
            game->stat = 10;
        }
        game->disp = 1;
        break;
    case 1:
        if (game->timer >= 121) {
            game->timer = 0;
            game->stat++;
        }
        break;
    case 2:
        if (game_MnuTraining(game)) {
            game->next_phase = game->phase_after_exit;
            game->disp = 0;
        }
        break;
    case 10:
        if (game->timer >= 121) {
            if (TSK_FuncSearch(game_SprTskDispIntroVs, 0)) {
                if (IPT_menu_pad->btn_e & 0x840) {
                    TSK_FuncDel(game_SprTskDispIntroVs);
                }
            } else {
                game->intro_vs_mode = 1;
                game->scene_change = 1;
                game->next_phase = 31;
            }
        }
        break;
    case 20:
        if (game->timer >= 16) {
            if (IPT_menu_pad->btn_e & 0x840) {
                game->intro_vs_mode = 1;
                game->scene_change = 1;
                game->next_phase = 31;
            }
        }
        break;
    }
}

/*
================
game_PhaseInGame

One frame of a rally
================
*/
void game_PhaseInGame(Game *game)
{
    int i;
    int j;
    int shot;
    PLYR *plyr;
    PLYR *opp;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    PANM *panm;    // unused as well
    BALL *ball;

    if (game->stat == 0) {
        RwResourcesEmptyArena();
        game->rally_time = 0;
        game_CamSetCurIdx(game, game->cam_idx_in_game);
        for (i = 0; i < 4; i++) {
            game->calg[i].mode = 0;
        }
        if (game->game_mode == 0) {
            game->cur_calg->next_alg_no = 18;
        } else if (game->game_mode == 5) {
            game->cur_calg->next_alg_no = 21;
        } else if (game->game_mode == 3) {
            game->cur_calg->next_alg_no = 22;
        } else if (game->is_singles && game->vs_com_flag && game->plyr[game->score.server].end == 0
                && game->cam_idx_in_game == 0) {
            game->cur_calg->next_alg_no = 7;
        }
        TSK_FuncDel(game_SprTskDispJudge);
        TSK_FuncDel(game_SprTskDispSituation);
        game_InitRplyEvent(game);
        if (game->demo_flag) {
            game->next_phase = 32;
            return;
        }

        game->disp = 1;
        game->stat++;
    }

    game->grunting_flag = FALSE;
    game_ChgCamera(game);
    game_ManipulateDbgLight(game);
    if (game_PauseMenuExec(game)) {
        game_AnmChangeIndex(game);
        return;
    } else if (game->inchiki_ball_timer > 0) {
        game_ServiceExecution(game);
        return;
    }

    if (TSK_FuncSearch(game_MusicDispGetReadyTsk, 0) || game_IsMissDisp(game)) {
        game_MusicExec(game);
        return;
    }

    ball = &game->ball;
    if (!ball_stop) {
        game->old_ball = *ball;
        if (ball->stat == 1) {
            game_BallBounce(game);
        } else if (ball->stat == 0) {
            game->set_ball_in_hand = TRUE;
        } else {
            BALL_Move(ball, 0.0f, 1, &game->cort);
            if (ball->net) {
                game->net_vibraion = 1;
                game->net_vib_timer = 3;
            }
        }
    }
    shot = 0;
    for (i = 0; i < game->plyr_num; i++) {
        game->plyr[i].is_turn = game->turn == game->plyr[i].team;
        game_SetConcentration(game, i);
        game_ChkForeSgn(game, i);
    }
    game_SetGamePad(game);
    for (i = 0; i < game->plyr_num; i++) {
        plyr = &game->plyr[i];
        if (plyr->is_cpu) {
            switch (game->game_mode) {
            case 0:
                game_TrainingAi(game, i);
                break;
            case 4:
                if (i == 3) {
                    plyr->score->plyr_num = 2;
                    Ai_TeamAiExec(&game->ai_info[i]);
                    plyr->score->plyr_num = 4;
                }
                break;
            default:
                Ai_Exec(&game->ai_info[i]);
                break;
            }
            game_CpuExec(game, i);
        }

        if (game->rally_time >= 16) {
            game_MovePlayer(game, i, &game->pad[i]);
            game_ChkCharge(game, i, &game->pad[i]);
        }
        game_ChkLock(game, i);
        shot |= game_Shot(game, i);
        if (game->score.server == i) {
            if (ball->stat == 0) {
                if (plyr->stat == 1) {
                    game_TossUp(game, plyr);
                }
            } else if (ball->stat == 2 && !plyr->is_cpu) {
                if (game->pad[i].btn_e & 0x200) {
                    game->sv_spdup_cnt++;
                }
            }
        }
    }
    if (shot) {
        game->shot_cnt++;
        game->swing_out = 0;
        for (i = 0; i < game->plyr_num; i++) {
            game->ai_info[i].alg_no = -1;
            game->ai_info[i].hit_time = 999;
        }
        if (game->game_mode == 5) {
            game_MusicShot(game);
        }
    }
    game_GenSmk(game);
    if (ball->pre_bound_cnt != ball->bound_cnt && ball->bound_cnt < 4) {
        if (ball->bound_cnt == 1) {
            game_FirstBoundProc(game);
        } else if (ball->bound_cnt == 2) {
            if (fabsf(ball->p.z) < 6.4f) {
                game->last_drop_time = game->rally_time;
                game->last_drop_p = ball->p;
            }

            // the audience groans if the loser of the point has swung and missed
            i = game->get_team ^ 1;
            if (game->turn == i) {
                j = 0;
                if (game->is_singles) {
                    // BUG: swing_out has 1 << i, so a miss of player 0 doesn't count
                    if (game->swing_out & (i * 2)) {
                        j = 1;
                    }
                } else {
                    if (game->swing_out & (3 << (i * 2))) {
                        j = 1;
                    }
                }
                if (j) {
                    game_SndPlayEnv(game, 40);
                }
            }
        }
        if (game->game_mode && !ball->wall_reflect) {
            game_SndPlayBound(game, ball);
        }
    }
    if ((ball->pre_bound_cnt != ball->bound_cnt && ball->bound_cnt >= 11) || ball->time >= 751) {
        ball->stat = 5;
    }
    game_SndPlayHit(game);
    game_SndPlaySpike(game);
    game_SndExec();

    if (game->game_mode && game->game_mode != 5 && game->game_mode != 3) {
        if (fabsf(ball->p.z) > 25.0f || ball->stat == 5
                || (ball->bound_cnt >= 3 && ball->time > ball->drop2_time + 30)) {
            game_PointProc(game);
        }
    }
    game_SetAto(game);

    game_AddEfctTimer(game);
    game_ChkChargeDispSw(game);
    switch (game->game_mode) {
    case 0:
        game_TrainingExec(game);
        break;
    case 5:
        game_MusicExec(game);
        break;
    case 3:
        game_ColorExec(game);
        break;
    }
    game->game_play_time++;
}

/*
================
game_PhaseReplay

The replay after a point, or the demo. A point that ended with an error is only shown if it was close: 3% further in, the ball
would have been good
================
*/
void game_PhaseReplay(Game *game)
{
    BOOL end_flag;
    int i;
    int j;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int t;    // unused as well
    int cur;
    int end_time;
    int skip;
    int last_event;
    GameEvent *ev;
    static BOOL term;
    MagVec p;
    static int emergency_timer;

    if (game->stat == 0) {
        RwResourcesEmptyArena();
        emergency_timer = 0;
        game->rally_time_rec = game->rally_time;
        game_InitAto(game);
        if (game->demo_flag) {
            game_SetDispSituationTsk(game, 6);

            game->calg[4].next_alg_no = demo_num + 67;
            game->disp = 1;
        } else if (game->game_mode == 4) {
            game->next_phase = 33;
            return;
        } else {
            MAIN_SetFPS(25);
            if (game_PrepareRplyEvent(game) < 0) {
                game_CamSetCurIdx(game, game->cam_idx_in_game);
                game->calg[4].next_alg_no = -2;
                MAIN_SetFPS(50);
                game->next_phase = game->phase_after_replay;
                return;
            }

            if (game->turn == game->get_team && game->score_result == 0) {
                skip = 1;
                if (game->ball.p0.z * game->ball.drop_p.z < 0.0f) {
                    RwV3dScale(&p, &game->ball.drop_p, 0.97f);
                    p.z = fabsf(p.z);
                    if (game->shot_cnt == 1) {
                        // guess: a macro that took &game->score; game->score.point[0] gives other code
                        if (!ADVANTAGE_COURT(&game->score)) {
                            p.x *= -1.0f;
                        }
                        if (!CORT_IsFault(p.x, p.z)) {
                            skip = 0;
                        }
                    } else {
                        if (!CORT_IsOut(p.x, p.z)) {
                            skip = 0;
                        }
                    }
                }
                if (skip) {
                    if (game->change_end) {
                        game->next_phase = 33;
                    } else if (game->shot_cnt < 7 || !game->is_singles || (game->plyr_ptn == 0 && game->get_team)) {
                        MAIN_SetFPS(50);
                        game->next_phase = game->phase_after_replay;
                    } else {
                        game->next_phase = 33;
                    }
                    game_CamSetCurIdx(game, game->cam_idx_in_game);
                    game->calg[4].next_alg_no = -2;
                    return;
                }
            }

            game_SetDispSituationTsk(game, 5);
        }
        game_CamSetCurIdx(game, 4);
        game->after_play = 1;
        term = FALSE;

        if (game->demo_flag) {
            game->rply_anm_rec_cur = 0;
            if (game_ReplayLoadFile(game, "cdrom0:/rply/")) {
                for (;;) {    // failed: stop here
                }
            }
            game->rply_anm_num = game->rally_time_rec = game->rply_anm_rec_cur;
            game->rally_time = game->rply_anm_cur = 0;
            game_PlayBgm(game, 1);
        }

        game->stat++;
    }

    game_ChgCamera(game);
    game_ManipulateDbgLight(game);
    if (game->rply_event_mode == 10) {
        game_ReplaySaveFile(game);
    }

    if (!game->demo_flag) {
        // the replay hangs: give up
        if (++emergency_timer >= 751) {
            TSK_FuncDel(game_SprTskDispSituation);
            TSK_FuncDel(game_SprTskDispPoint);
            TSK_FuncDel(game_SprTskDispServiceSpeed);
            game->calg[4].next_alg_no = -2;
            for (i = 0; i < game->plyr_num; i++) {
                game->panm[i].rot.cur = game->panm[i].rot.end = 0.0f;
            }
            game->pause_mode = 0;
            game->still_flag = FALSE;
            game->next_phase = 33;
            return;
        }
    }

    if (game_PauseMenuExec(game)) {
        game_AnmChangeIndex(game);
        return;
    }

    if (game->still_flag) {
        return;
    }
    end_flag = FALSE;
    cur = game->rply_event_idx;    // not used
    last_event = 7;

    if (!game->demo_flag) {
        if (game->rply_event_mode == 10) {
            end_time = 9999;
            if ((IPT_dbg_pad->btn_e & 0x200) || game->rally_time >= game->rally_time_rec) {
                game->rply_anm_cur = 0;
                game->rally_time = 0;
                game->timer = 0;
            }
        } else if (game->rply_event_mode == 1) {
            end_time = game->rply_event[last_event].end;

            if (game->rally_time >= end_time) {
                end_flag = TRUE;
            } else if (game->calg[4].mode < 0) {
                end_flag = TRUE;
            }
        } else if (game->rply_event_mode == 2 || game->rply_event_mode == 3 || game->rply_event_mode == 4
                || game->rply_event_mode == 5 || game->rply_event_mode == 6 || game->rply_event_mode == 7
                || game->rply_event_mode == 8 || game->rply_event_mode == 9) {
            end_time = game->rply_event[game->rply_event_idx].end;
            if (game->rally_time >= end_time || game->calg[4].mode < 0) {
                if (game->rply_event_idx >= 7) {
                    end_flag = TRUE;
                } else {
                    ev = &game->rply_event[++game->rply_event_idx];
                    game->rply_anm_cur = ev->rply_top;
                    game->rally_time = ev->start;
                    if (ev->calg_no >= 0) {
                        game->calg[4].next_alg_no = ev->calg_no;
                    }
                }
            }
        }
    } else {
        if (IPT_menu_pad->btn & 0x840) {
            game_SndPlaySystem(game, 0);
            end_flag = TRUE;
        } else if (game->cur_calg->next_alg_no == -2) {
            end_flag = TRUE;
        }
    }
    if (term) {
        game->calg[4].next_alg_no = -2;
        end_flag = TRUE;
    } else if (!end_flag) {
        if (game_ChkRplyCancelByBtn(game)) {
            TSK_FuncDel(game_SprTskDispPoint);
            term = TRUE;
        }
    }

    if (end_flag) {
        TSK_FuncDel(game_SprTskDispSituation);
        TSK_FuncDel(game_SprTskDispPoint);
        TSK_FuncDel(game_SprTskDispServiceSpeed);
        game->calg[4].next_alg_no = -2;
        if (game->demo_flag) {
            game->next_phase = 41;
        } else {
            game->next_phase = 33;
        }
        for (i = 0; i < game->plyr_num; i++) {
            game->panm[i].rot.cur = game->panm[i].rot.end = 0.0f;
        }
        game->still_flag = FALSE;
    } else {
        game_CheckPause(game);
        game->rally_time_inc = TRUE;
    }
    if (game->pause_mode == 4) {
        game->pause_mode = 0;
    }
    game->game_play_time++;
}

/*
================
game_PhaseEmotion

The joy or grief of the players after the point. rply_plyr_no is the one whom the camera shows
================
*/
void game_PhaseEmotion(Game *game)
{
    BOOL end_flag;
    int i;
    int j;
    int pad_disable_time;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    PLYR *plyr;    // unused as well
    MagVec v;    // unused as well

    if (game->stat == 0) {
        RwResourcesEmptyArena();
        game_InitEmotion(game);
        game->stat++;
    } else {
        if (game->stat == 1) {
            if (!Sound_IsCdReading()) {
                game_NrtEmotion(game, game->rply_plyr_no);
            }
            game->stat++;
        }
        game_MoveEmotionBall(game);
        game_ChgCamera(game);
        game_ManipulateDbgLight(game);
        if (game_PauseMenuExec(game)) {
            game_AnmChangeIndex(game);
            return;
        }

        for (i = 0; i < game->plyr_num; i++) {
            if (game->timer * 60 / 50 >= game->emotion_anm_stop_time[i]) {
                game->anm_stop[i] = 2;
            }
        }
        if (game->anm_stop[game->rply_plyr_no] == 2) {
            game_WinkTerm(game);
        } else {
            game_WinkExec(game);
        }
        end_flag = FALSE;
        if (TSK_FuncSearch(game_MusicDispGameOverTsk, 0)) {
            // nothing under this test in the release
        } else if (game->score_result == 3) {
            if (game->timer * 60 / 50 >= 121) {
                end_flag = TRUE;
            }
        } else if (game->score_result == 0) {
            if (game->timer * 60 / 50 >= game->emotion_anm_stop_time[game->rply_plyr_no]) {
                end_flag = TRUE;
            }
        } else {
            if (game->timer * 60 / 50 >= 91) {
                end_flag = TRUE;
            }
        }
        if (!end_flag) {
            if (game_ChkRplyCancelByBtn(game)) {
                end_flag = TRUE;
            }
        }

        if (end_flag) {
            game_DelTimerSprTsk(game);
            game_WinkTerm(game);
            if (game->game_mode == 0) {
                game->intro_vs_mode = 0;
                game->next_phase = 28;
            } else {
                game->next_phase = game->phase_after_replay;
                if (game->game_mode == 5 && game->msc_rslt == 1) {
                    game_MscNextStage(game);
                }

                if (game->game_mode == 3) {
                    game_ColorNextScreen(game);
                }
            }
            if (game->score_result != 3) {
                for (j = 0; j < game->plyr_num; j++) {
                    if (game->anm_stop[j] == 0) {
                        game->anm_stop[j] = 1;
                    }
                }
                game->scene_change = 1;
            }
            MAIN_SetFPS(50);
        } else {
            game_CheckPause(game);
        }
        if (game->pause_mode == 4) {
            game->pause_mode = 0;
        }
    }
    game->game_play_time++;
}

/*
================
game_PhaseResult

The table after the match. In the world tour the next round, the victory or the defeat follows, otherwise the menu
================
*/
void game_PhaseResult(Game *game)
{
    int i;

    Mem_SetType2(32);
    switch (game->stat) {
    case 0:
        if (game->game_mode == 1) {
            game_SetPlyrMatchResult(game, game->get_team == 0);
            game_CalcOtherMatchResult(game);
        }
        RwResourcesEmptyArena();
        game->stat++;
        break;
    case 1:
        game->disp = 0;
        game_DrwTermDispTsk(game);
        game->after_play = 1;
        for (i = 0; i < game->plyr_num; i++) {
            game->anm_stop[i] = 2;
        }
        game_StopBgm(game);

        if (game->game_mode == 1) {
            game_DrwTermArcadeContinue(game);
        } else {
            game_DrwTermExbition(game);
        }

        RwResourcesEmptyArena();


        game->stat++;
        break;
    case 2:
        game_InitBg(game);
        game_ReadReMrgFile(game);
        game_SetReSprite(game);

        game->disp = 1;
        game->stat++;
        break;
    case 3:
        if (game->enter_timer++ >= 20) {
            game->stat++;
        }
        break;
    case 4:
        RwResourcesEmptyArena();

        if (IPT_pad[0].btn_e & 0x840) {
            game_SndPlaySystem(game, 0);
            game->stat++;
        }
        break;
    case 5:
        if (game->exit_timer++ >= 41) {
            if (game->game_mode == 1) {
                game_TermBg(game);
                game_DeleteReSprite(game);

                game->disp = 0;

                if (game->get_team == 0) {
                    GameTournament *gt;

                    gt = game_GetPlyrEntryTournament(game);
                    if (gt->round == gt->total_round) {
                        GameTourSchedule *sche;
                        int money;

                        sche = game_GetTourSchedule(gt);
                        money = game_CalcPrizeMoney(game, sche->prize_money, gt->total_round, gt->round);
                        game_SetMenuPrizeMoney(money);

                        while (game_CalcOtherMatchResult(game)) {
                        }

                        game->next_phase = 36;
                    } else {
                        RwResourcesEmptyArena();
                        game->intro_vs_mode = 0;
                        game->next_phase = 24;
                    }
                } else {
                    GameTournament *gt;
                    GameTourSchedule *sche;
                    int money;

                    gt = game_GetPlyrEntryTournament(game);
                    sche = game_GetTourSchedule(gt);
                    money = game_CalcPrizeMoney(game, sche->prize_money, gt->total_round, gt->round - 1);
                    game_SetMenuPrizeMoney(money);

                    while (game_CalcOtherMatchResult(game)) {
                    }

                    game->next_phase = 35;
                }
            } else {
                game_TermBg(game);
                game_DeleteReSprite(game);
                game_DrwTerm(game);

                game->exit_timer = 0;
                game->stat++;
            }
        }
        break;
    case 6:
        RwResourcesEmptyArena();
        if (game->exit_timer++ >= 6) {
            game_DispBlackScreen(game);
            game->drw_init_stat = 0;
            game->next_phase = 1;
        }
        break;
    }

    switch (game->stat) {
    case 3:
    case 4:
    case 5:
        if (game->disp) {
            game_DispReSprite(game);
        }
        break;
    default:
        break;
    }

    Mem_ReturnType2();
}

/*
================
game_PhaseLose

The defeat in the world tour
================
*/
void game_PhaseLose(Game *game)
{
    Mem_SetType2(45);

    switch (game->stat) {
    case 0:
        game_ReadLoMrgFile(game);
        game_SetLoSprite(game);
        game_PlayBgm(game, 5);
        game->disp = 1;
        game->stat++;
        // fall through
    case 1:
        game->stat++;
        // fall through
    case 2:
        if (IPT_menu_pad->btn_e & 0x840) {
            game_SndPlaySystem(game, 0);
            game->stat = 3;
        }
        break;
    case 3:
        game_DeleteLoSprite(game);
        game->disp = 0;
        game_StopBgm(game);
        game->next_phase = 39;
        break;
    }

    if (game->disp) {
        game_DispLoSprite(game);
    }
    Mem_ReturnType2();
}

/*
================
game_PhaseChanpionship

The victory in a tournament of the world tour
================
*/
void game_PhaseChanpionship(Game *game)
{
    Mem_SetType2(44);

    switch (game->stat) {
    case 0:
        game_ReadWiMrgFile(game);
        game_SetWiSprite(game);
        game_PlayBgm(game, 4);
        game->disp = 1;
        game->stat++;
        // fall through
    case 1:
        game->stat++;
        // fall through
    case 2:
        if (IPT_menu_pad->btn_e & 0x840) {
            game_SndPlaySystem(game, 0);
            game->stat = 3;
        }
        break;
    case 3:
        game_DeleteWiSprite(game);
        game->disp = 0;
        game_StopBgm(game);
        game->next_phase = 39;
        break;
    }

    if (game->disp) {
        game_DispWiSprite(game);
    }
    Mem_ReturnType2();
}

/*
================
game_PhaseAllClear

The end of a mini game of which all stages are done
================
*/
void game_PhaseAllClear(Game *game)
{
    if (game->timer < 250) {
        return;
    }

    if (IPT_menu_pad->btn_e & 0x840) {
        game_SndPlaySystem(game, 0);
        game->next_phase = 39;
    }
}

/*
================
game_PhaseGrowth

Lets the player's skills grow after a tournament, and shows it
================
*/
void game_PhaseGrowth(Game *game)
{
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int j;    // unused as well
    int min;    // unused as well
    int ret;    // unused as well
    static BOOL growth_end;

    if (game->wt.tour_end & 1) {
        growth_end = TRUE;
    } else {
        growth_end = FALSE;
    }
    Mem_SetType2(33);
    switch (game->stat) {
    case 0:
        game_SetGrowthInfo(game, 1);
        if (!growth_end) {
            game_SkillUp(game, game->plyr);
        }
        game_SetGrowthInfo(game, 2);
        game_SetGrowthParam(game);
        game_ReadGrMrgFile(game);
        game_SetGrSprite(game);

        if (game->prev_phase == 35 || game->prev_phase == 36) {
            game_PlayBgm(game, 6);
        }
        game->stat++;
        break;
    case 1:
        if (game->timer >= 11) {
            game->disp = 1;
            game->stat++;
        }
        break;
    case 2:
        if (IPT_pad[0].btn_e & 0x840) {
            game_SndPlaySystem(game, 0);
            game->make_pow_tbl_sw = 0;
            game_MakePowDistTbl(game, game->plyr);

            game->disp = 0;
            game->stat++;
        }
        break;
    case 3:
        if (game->exit_timer++ >= 31) {
            game->disp = 0;
            game->stat = 99;
        }
        break;
    case 99:
        game_DeleteGrSprite(game);

        RwResourcesEmptyArena();
        game->next_phase = 39;
        break;
    }

    if (game->disp) {
        game_DispGrSprite(game);
    }
    Mem_ReturnType2();
}

/*
================
game_PhaseRanking

The rankings. After a mini game: the five best scores, saved if the new one is among them. In the world tour: the prize money,
then the player is saved and the next week begins
================
*/
void game_PhaseRanking(Game *game)
{
    GameMGRanking *p;
    Tsk *tsk;
    int i;
    int j;
    int k;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int ret;
    static int end_plyr;
    static int end_year;
    static int ranking;

    Mem_SetType2(46);

    if (game->game_mode == 5 || game->game_mode == 3) {
        switch (game->stat) {
        case 0:
            p = game->game_mode == 5 ? &game->msc_ranking : &game->shooting_ranking;
            for (i = 0; i < 5; i++) {
                if (game->mini_score > p->score[i]) {
                    break;
                }
            }
            if (i < 5) {
                for (j = 4; j > i; j--) {
                    p->score[j] = p->score[j - 1];
                }
                p->score[i] = game->mini_score;
            }

            if (game->game_mode == 5) {
                tsk = TSK_Set(1, game_MusicDispRankingTsk);
            } else if (game->game_mode == 3) {
                tsk = TSK_Set(1, game_ColorDispRankingTsk);
            }
            if (tsk) {
                tsk->ptr = game;
                if (i < 5) {
                    tsk->work[0] = i;
                    ranking = 1;
                } else {
                    tsk->work[0] = -1.0f;
                    ranking = 0;
                }
            }
            game->stat++;
            break;
        case 1:
            if (game->timer >= 51) {
                if (IPT_menu_pad->btn_e & 0x840) {
                    game_SndPlaySystem(game, 0);
                    game_DrwTermExbition(game);

                    if (ranking) {
                        game->stat = 2;
                    } else {
                        game->stat = 4;
                    }
                }
            }
            break;
        case 2:
            game_McInitDisp(game);

            memcpy(&save_bufs.option, &game->option, sizeof(save_bufs.option));
            memcpy(&save_bufs.msc_ranking, &game->msc_ranking, sizeof(save_bufs.msc_ranking));
            memcpy(&save_bufs.shooting_ranking, &game->shooting_ranking, sizeof(save_bufs.shooting_ranking));
            MemCardSetAddress(&save_bufs);
            MemCardSetLength(sizeof(save_bufs));

            game->mc.focus = FOCUS_INIT;
            game->mc.rno[0] = 0;
            Memcard_SetMode(MC_MODE_SYSSAVE);
            game->stat++;
            break;
        case 3:
            ret = game_MemCardMain(game, 0);
            FlushCache(0);
            if (ret > 0) {
                game->stat = 4;
            } else if (ret == -2) {
                game->stat = 4;
            } else if (ret < 0) {
                game->stat = 2;
            }
            game->disp = 1;
            break;
        case 4:
            RwResourcesEmptyArena();
            if (game->timer >= 3) {
                if (ranking) {
                    game_McTermDisp(game);
                }

                game->disp = 0;
                RwResourcesEmptyArena();
                game_DrwTerm(game);
                game->stat = 5;
            }
            break;
        case 5:
            game_DispBlackScreen(game);


            game->drw_init_stat = 0;
            game->next_phase = 1;
            break;
        }
    } else {
        int min;    // unused as well
        int j;    // unused as well
        int ret;

        switch (game->stat) {
        case 0:
            game_AllotPrizeMoney(game);
            game_InitBg(game);
            game_ReadRaMrgFile();
            game_SetRaSprite(game);
            game_DispRaSprite1(game);

            game_McInitDisp(game);

            if (game->wt.tour_end & 1) {
                end_plyr = 1;
            } else {
                end_plyr = 0;
            }

            end_year = 0;
            if (!end_plyr) {
                if (game_WtNextWeek(game)) {
                    end_year = 1;
                }
                game->wt.trnmnt_no = -1;
            }
            game->disp = 1;
            game->stat++;
            // fall through
        case 1:
            game->stat++;
            // fall through
        case 2:
            if (IPT_menu_pad->btn_e & 0x840) {
                if (end_plyr) {
                    game->stat = 6;
                    game->disp = 0;
                } else {
                    game->stat = 3;
                }
            }
            break;
        case 3:
            Memcard_SetMode(MC_MODE_SAVE);
            memcpy(&save_buf.plyr, &game->plyr[0].save, sizeof(save_buf.plyr));
            memcpy(&save_buf.wt, &game->wt, sizeof(save_buf.wt));
            MemCardSetAddress(&save_buf);
            MemCardSetLength(sizeof(save_buf));

            game->mc.focus = FOCUS_INIT;
            game->mc.rno[0] = 0;
            game->stat++;
            break;
        case 4:
            ret = game_MemCardMain(game, 0);
            FlushCache(0);
            if (ret < 0) {
                game->stat++;
            } else if (ret > 0) {
                game->stat++;
            }
            break;
        case 5:
            game->stat = 6;
            game->disp = 0;
            break;
        case 6:
            RwResourcesEmptyArena();
            game->intro_vs_mode = 0;

            game_SndPlaySystem(game, 0);

            game_McTermDisp(game);

            game_TermBg(game);
            game_DeleteRaSprite();
            if (end_year) {
                game_DrwTermDispPlyr(game, 0);
                game_DrwReleaseCharaTex(game, 0);
                game_DrwTermDispBall(game);
                Layout_TermData();
                game->next_phase = 40;
            } else if (end_plyr) {
                game->next_phase = 6;
            } else {
                game->next_phase = 15;
            }
            break;
        }
        if (game->disp) {
            game_DispRaSprite2(game);
        }
    }
    Mem_ReturnType2();
}

/*
================
game_PhaseEnding

The ending of the world tour: ten pictures, each in two halves and shown for 750 frames
================
*/
void game_PhaseEnding(Game *game)
{
    int ret;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int i;
    int j;
    int n;    // unused as well
    int face;
    RwTexture *tex;    // unused as well
    RwRaster *ras;
    void *d;
    void *s;
    unsigned char *d8;
    unsigned char *s8;
    TIM2_PICTUREHEADER *ph;
    char str[32];

    game->game_mode = 1;
    Mem_SetType2(35);
    switch (game->stat) {
    case 0:
        Cdrom_ReadMrgFile(game_GetDirFileName2("ending.mrg"), 0x100000);
        game_InitEndingSpr(game);
        Cdrom_ReleaseMrgFile();
        game->disp = 1;
        face = game->plyr[0].save.face;
        sprintf(str, "\\GAMEOVER\\END%02d.MRG;1", face);
        game_CdFopen(str);
        game->mrg_file = Mem_Alloc(0x47000);
        game_CdFread(game->mrg_file, 142);
        Cdrom_SetMrgFileAdr(game->mrg_file);
        for (i = 0; i < 2; i++) {
            sprintf(str, "%02d_00_%c%d", face, "ab"[i / 2], (i & 1) + 1);
            game->end_bg_tex[i] = UTL_LoadTim2Tex("", str, 0, 0.0f, 1);
            game->end_bg_spr[i] = Spr_SetSprite(game->end_bg_tex[i]->raster, str);
        }
        game->round_no = 0;
        game_PlayBgm(game, 3);
        game->stat++;
        break;
    case 1:
        if (game->timer < 100) {
            game->enter_timer = 0;
        } else {
            game->enter_timer++;
        }
        if (game->enter_timer >= 750 && game->round_no < 9) {
            game_CdFread(game->mrg_file, 142);
            RwResourcesEmptyArena();
            for (i = 0; i < 2; i++) {
                ras = game->end_bg_spr[i]->raster;
                d = RwRasterLock(ras, 0, rwRASTERLOCKWRITE | rwRASTERLOCKREAD);
                ph = Tim2GetPictureHeader(Cdrom_GetMrgFilePtr(i), 0);
                s = Tim2GetImage(ph, 0);
                memcpy(d, s, ras->height * ras->stride);
                RwRasterUnlock(ras);
                d = RwRasterLockPalette(ras, rwRASTERLOCKWRITE | rwRASTERLOCKREAD);
                s = Tim2GetClut(ph);
                d8 = d;
                s8 = s;
                for (j = 0; j < 256; j++) {
                    d8[0] = s8[0];
                    d8[1] = s8[1];
                    d8[2] = s8[2];
                    d8[3] = s8[3] >> 1;    // the hardware's alpha goes up to 128
                    d8 += 4;
                    s8 += 4;
                }
                RwRasterUnlockPalette(ras);
            }
            RwResourcesEmptyArena();
            game->round_no++;
            game->enter_timer = 0;
        }
        if (game->timer >= 7301) {
            game->timer = 0;
            game->stat = 99;
        }
        break;
    case 99:
        if (game->timer >= 51) {
            game_StopBgm(game);
            game->timer = 0;
            game->stat++;
        }
        break;
    case 100:
        RwResourcesEmptyArena();
        if (game->timer >= 3) {
            game->disp = 0;
            Cdrom_ReleaseMrgFile2();
            Mem_Free(game->mrg_file);
            game->mrg_file = NULL;
            for (i = 0; i < 2; i++) {
                RwRasterDestroy(game->end_bg_spr[i]->raster);
                Spr_Delete(game->end_bg_spr[i]);
                game->end_bg_spr[i] = NULL;
                RwTextureDestroy(game->end_bg_tex[i]);
                game->end_bg_tex[i] = NULL;
            }
            game_TermEndingSpr(game);
            RwResourcesEmptyArena();
            game_DrwTerm(game);
            game->stat++;
        }
        break;
    case 101:
        game_DispBlackScreen(game);


        game->drw_init_stat = 0;
        game->next_phase = 1;
        break;
    }
    Mem_ReturnType2();
}

/*
================
game_PhaseAbortGame

Leaves a match for the main menu, or the demo for the title
================
*/
void game_PhaseAbortGame(Game *game)
{
    switch (game->stat) {
    case 0:
        game->pause_mode = 0;
        game->inchiki_ball_timer = 0;
        MAIN_SetFPS(50);
        game_SndClear(game);
        game_StopBgm(game);
        game->stat++;
        break;
    case 1:
        RwResourcesEmptyArena();
        if (game->timer >= 3) {
            game->disp = 0;
            game_DrwTermDispTsk(game);
            game_DrwTermExbition(game);
            game_DrwTerm(game);
            game->stat++;
        }
        break;
    case 2:
        game_DispBlackScreen(game);
        if (!game->demo_flag) {
            game->to_modeslct = 1;
        } else {
            game->demo_flag = 0;
        }
        RwResourcesEmptyArena();

        game_DispMemInfo();
        game->next_phase = 1;
        break;
    }
}

/*
================
game_PhaseTerm
================
*/
void game_PhaseTerm(Game *game)
{
}

/*
================
game_PhaseExit

Ends the game: GAME_Exec returns 1
================
*/
void game_PhaseExit(Game *game)
{
    game->phase = -1;
}

/*
================
GAME_Exec

Runs one frame: the phase, the animation, the cameras and the drawing. Then changes to next_phase, if there is one. init_flag
is 0 in the first call. Returns 0 as long as the game goes on
================
*/
int GAME_Exec(int *init_flag)
{
    Game *game;
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int j;
    int plyr_no;    // unused as well
    char str[16];    // unused as well
    static GameModeFunc *game_func_tbl[44] = {
        game_PhaseInit,             //  0
        game_PhaseDrwInit,          //  1
        game_PhaseSlctLanguage,     //  2
        game_PhaseChkMemCard,       //  3
        game_PhaseTitle,            //  4
        game_PhaseMovie,            //  5
        game_PhaseModeSlct,         //  6
        game_PhaseMiniSlct,         //  7
        game_PhaseGameformSlct,     //  8  not used
        game_PhaseVsSlct,           //  9
        game_PhaseSetSlct,          // 10
        game_PhaseCourtSlct,        // 11
        game_PhaseCharaSlct,        // 12
        game_PhaseOption,           // 13
        game_PhaseWstartEntry,      // 14  not used
        game_PhaseTourSlct,         // 15
        game_PhaseNameEntry,        // 16
        game_PhasePhysical,         // 17
        game_PhaseQandA,            // 18  not used
        game_PhasePlyrTypeSlct,     // 19
        game_PhaseStyleSlct,        // 20
        game_PhaseNtnltySlct,       // 21
        game_PhaseFormSlct,         // 22
        game_PhaseInitDemo,         // 23
        game_PhaseInitMatch,        // 24
        game_PhaseIntroMatch,       // 25
        game_PhaseInitSet,          // 26
        game_PhaseInitGame,         // 27
        game_PhaseInitPoint,        // 28
        game_PhaseInitService,      // 29
        game_PhaseIntroVs,          // 30
        game_PhaseInGame,           // 31
        game_PhaseReplay,           // 32
        game_PhaseEmotion,          // 33
        game_PhaseResult,           // 34
        game_PhaseLose,             // 35
        game_PhaseChanpionship,     // 36
        game_PhaseAllClear,         // 37
        game_PhaseGrowth,           // 38
        game_PhaseRanking,          // 39
        game_PhaseEnding,           // 40
        game_PhaseAbortGame,        // 41
        game_PhaseTerm,             // 42  not used
        game_PhaseExit              // 43  not used
    };

    Mem_SetType2(0);
    game = &game_info;
    if (!*init_flag) {
        memset(game, 0, sizeof(*game));
        game_InitWork(game);
        *init_flag = 1;
    }

    if (game->discon >= 0) {
        if (IPT_pad[game->discon].btn_e & 0x800) {
            game->discon = -1;
        }
        IPT_ClearPad(-1);
    }
    game->set_ball_in_hand = FALSE;
    game->rally_time_inc = FALSE;

    Timer_Start(2);
    Mem_BackwardSearchSw(1);
    game_func_tbl[game->phase](game);
    TSK_Exec(5, 1);
    Mem_BackwardSearchSw(0);
    Timer_End(2);

    Mem_SetType2(13);
    Timer_Start(3);
    game_AnimProc(game);
    Timer_End(3);
    Mem_ReturnType2();
    if (game->drw_init_stat > 0) {
        game_CalgExec(game);
    }
    if (game->disp) {
        Timer_Start(4);
        game_DrwExec(game);
        Timer_End(4);
    }
    if (game->phase == 31) {
        game_CheckPause(game);
        if (game->pause_mode == 4) {
            game->pause_mode = 0;
        }
    }
    if (game->rally_time_inc) {
        game->rally_time++;
    }

    // anm_stop: 1 ends the player's animation here, 2 holds it
    for (j = 0; j < game->plyr_num; j++) {
        if (game->anm_stop[j] == 1) {
            game_AnmStopAtOnce(game, j);
            game->anm_stop[j] = 0;
        }
    }

    if (!(game->pause_mode & 1) && game->discon < 0 && game->inchiki_ball_timer == 0) {
        game->timer++;
    }
    if (game->demo_timer > 0) {
        game->demo_timer--;
    }
    if (game->next_phase >= 0) {
        if (game->phase == 32) {
            game_StopReplayAnim(game);
        }
        game->after_play = 0;
        game->prev_phase = game->phase;
        game->phase = game->next_phase;
        game->next_phase = -1;
        game->phase_after_exit = -1;
        game->stat = 0;
        game->timer = 0;
        game->enter_timer = game->exit_timer = 0;
    }
    if (game->phase < 0) {
        return -game->phase;
    } else {
        return 0;
    }
}
