// game_wt.c -- the world tour: calendar, draws, results, prize money, ranking, and the growth of the user's player
//
// chr_no is 0 to 7 for the game's men and 8 to 15 for its women, 16 for the user's player, 20 to 49 and 60 to 89 for made-up
// players ("zako", small fry), who only stand in the draws and in the ranking. The last man and the last woman, 7 and 15, don't
// take part in the tour, unless the user plays them.

#include "common.h"

// The made-up players. level is their strength on hard court, clay, grass, carpet and omni court
static GameZako zako_tbl_man[] = {
    { "N.Brunner", "GER", { 50, 50, 50, 50, 50 } },
    { "F.Louis", "USA", { 50, 50, 50, 50, 50 } },
    { "T.Bastelica", "FRA", { 50, 50, 50, 50, 50 } },
    { "V.Kaelin", "CAN", { 50, 50, 50, 50, 50 } },
    { "W.Lavoie", "CAN", { 50, 50, 50, 50, 50 } },
    { "N.Feller", "ITA", { 50, 50, 50, 50, 50 } },
    { "D.Meilleur", "FRA", { 50, 50, 50, 50, 50 } },
    { "E.Spencer", "USA", { 50, 50, 50, 50, 50 } },
    { "D.Mullen", "CAN", { 50, 50, 50, 50, 50 } },
    { "U.Ishioka", "JPN", { 50, 50, 50, 50, 50 } },
    { "Q.Jaerbyn", "SWE", { 50, 50, 50, 50, 50 } },
    { "Q.Wirth", "AUS", { 50, 50, 50, 50, 50 } },
    { "D.Puckett", "USA", { 50, 50, 50, 50, 50 } },
    { "D.Saioni", "FRA", { 50, 50, 50, 50, 50 } },
    { "B.Vogl", "GER", { 50, 50, 50, 50, 50 } },
    { "M.Galli", "ITA", { 50, 50, 50, 50, 50 } },
    { "N.Hansson", "SWE", { 50, 50, 50, 50, 50 } },
    { "I.Mankad", "IND", { 50, 50, 50, 50, 50 } },
    { "C.Robson", "GBR", { 50, 50, 50, 50, 50 } },
    { "V.Slater", "GBR", { 50, 50, 50, 50, 50 } },
    { "A.Waignein", "BEL", { 50, 50, 50, 50, 50 } },
    { "S.Caredda", "BEL", { 50, 50, 50, 50, 50 } },
    { "G.Carmo", "BRA", { 50, 50, 50, 50, 50 } },
    { "I.Helguera", "ESP", { 50, 50, 50, 50, 50 } },
    { "F.Morientes", "ESP", { 50, 50, 50, 50, 50 } },
    { "B.Emerton", "AUS", { 50, 50, 50, 50, 50 } },
    { "E.Stolijarov", "RUS", { 50, 50, 50, 50, 50 } },
    { "N.Korsakov", "RUS", { 50, 50, 50, 50, 50 } },
    { "F.Goya", "ESP", { 50, 50, 50, 50, 50 } },
    { "R.Korsakov", "RUS", { 50, 50, 50, 50, 50 } }
};

static GameZako zako_tbl_woman[] = {
    { "N.Brandner", "GER", { 50, 50, 50, 50, 50 } },
    { "F.Nelson", "USA", { 50, 50, 50, 50, 50 } },
    { "T.Robert", "FRA", { 50, 50, 50, 50, 50 } },
    { "V.Kelly", "CAN", { 50, 50, 50, 50, 50 } },
    { "W.Boucher", "CAN", { 50, 50, 50, 50, 50 } },
    { "N.Mosca", "ITA", { 50, 50, 50, 50, 50 } },
    { "D.Lenoir", "FRA", { 50, 50, 50, 50, 50 } },
    { "E.Schleper", "USA", { 50, 50, 50, 50, 50 } },
    { "D.Bergmann", "GER", { 50, 50, 50, 50, 50 } },
    { "U.Ikeda", "JPN", { 50, 50, 50, 50, 50 } },
    { "Q.Haelldahl", "SWE", { 50, 50, 50, 50, 50 } },
    { "Q.Steggall", "AUS", { 50, 50, 50, 50, 50 } },
    { "D.Shaffer", "USA", { 50, 50, 50, 50, 50 } },
    { "D.Vidal", "FRA", { 50, 50, 50, 50, 50 } },
    { "B.Lemberger", "GER", { 50, 50, 50, 50, 50 } },
    { "M.Recchia", "ITA", { 50, 50, 50, 50, 50 } },
    { "N.Fortkord", "SWE", { 50, 50, 50, 50, 50 } },
    { "I.Koirala", "IND", { 50, 50, 50, 50, 50 } },
    { "C.Horrocks", "GBR", { 50, 50, 50, 50, 50 } },
    { "V.Syms", "GBR", { 50, 50, 50, 50, 50 } },
    { "A.Gillain", "BEL", { 50, 50, 50, 50, 50 } },
    { "S.Regnier", "BEL", { 50, 50, 50, 50, 50 } },
    { "G.Montenegro", "BRA", { 50, 50, 50, 50, 50 } },
    { "I.Paredes", "ESP", { 50, 50, 50, 50, 50 } },
    { "F.Cruz", "ESP", { 50, 50, 50, 50, 50 } },
    { "B.Blanchett", "AUS", { 50, 50, 50, 50, 50 } },
    { "E.Bogdana", "RUS", { 50, 50, 50, 50, 50 } },
    { "N.Karenina", "RUS", { 50, 50, 50, 50, 50 } },
    { "F.Alvarez", "ESP", { 50, 50, 50, 50, 50 } },
    { "R.Karalya", "RUS", { 50, 50, 50, 50, 50 } }
};

// The calendar: month from 0, week, rounds, name, country (nation_name in game_mnu.c), type of court (CORT_GetSurface), and
// the prize money in thousands. Each week has one tournament, though the code can do with three; -1 ends the table
static GameTourSchedule game_tour_sche_men[] = {
    { 0, 0, 3, "LONDON", 12, 5, 400 },
    { 0, 1, 3, "MUNICH", 13, 0, 200 },
    { 1, 0, 3, "PARIS", 11, 1, 300 },
    { 1, 1, 3, "ROME", 17, 8, 600 },
    { 2, 0, 3, "MADRID", 10, 5, 400 },
    { 2, 1, 3, "VIENNA", 2, 5, 1100 },
    { 3, 0, 3, "STOCKHOLM", 31, 4, 700 },
    { 3, 1, 3, "COPENHAGEN", 9, 0, 300 },
    { 3, 2, 3, "ZURICH", 29, 1, 1200 },
    { 4, 0, 3, "BRUSSELS", 3, 1, 295 },
    { 4, 1, 3, "GLASGOW", 12, 1, 400 },
    { 4, 2, 3, "MOSCOW", 28, 1, 800 },
    { 5, 0, 3, "PRAGUE", 26, 1, 350 },
    { 5, 1, 3, "BUDAPEST", 14, 6, 450 },
    { 5, 2, 3, "DUBLIN", 26, 7, 700 },
    { 6, 0, 3, "CARDIFF", 12, 2, 900 },
    { 6, 1, 3, "OSLO", 26, 2, 700 },
    { 7, 0, 3, "HELSINKI", 26, 1, 600 },
    { 7, 1, 3, "WARSAW", 25, 1, 800 },
    { 8, 0, 3, "AMSTERDAM", 36, 4, 1480 },
    { 8, 1, 3, "LISBON", 24, 4, 400 },
    { 9, 0, 3, "MONTECARLO", 12, 5, 800 },
    { 9, 1, 3, "ATHENS", 26, 3, 1000 },
    { 10, 0, 3, "LUXEMBURG", 19, 3, 1460 },
    { -1, 0, 0, NULL, 0, 0, 0 }
};

static GameTourSchedule game_tour_sche_women[] = {
    { 0, 0, 3, "LONDON", 12, 5, 400 },
    { 0, 1, 3, "MUNICH", 13, 0, 200 },
    { 1, 0, 3, "PARIS", 11, 1, 300 },
    { 1, 1, 3, "ROME", 17, 8, 600 },
    { 2, 0, 3, "MADRID", 10, 5, 400 },
    { 2, 1, 3, "VIENNA", 2, 5, 1100 },
    { 3, 0, 3, "STOCKHOLM", 31, 4, 700 },
    { 3, 1, 3, "COPENHAGEN", 9, 0, 300 },
    { 3, 2, 3, "ZURICH", 29, 1, 1200 },
    { 4, 0, 3, "BRUSSELS", 3, 1, 295 },
    { 4, 1, 3, "GLASGOW", 12, 1, 400 },
    { 4, 2, 3, "MOSCOW", 28, 1, 800 },
    { 5, 0, 3, "PRAGUE", 26, 1, 350 },
    { 5, 1, 3, "BUDAPEST", 14, 6, 450 },
    { 5, 2, 3, "DUBLIN", 26, 7, 700 },
    { 6, 0, 3, "CARDIFF", 12, 2, 900 },
    { 6, 1, 3, "OSLO", 26, 2, 700 },
    { 7, 0, 3, "HELSINKI", 26, 1, 600 },
    { 7, 1, 3, "WARSAW", 25, 1, 800 },
    { 8, 0, 3, "AMSTERDAM", 36, 4, 1480 },
    { 8, 1, 3, "LISBON", 24, 4, 400 },
    { 9, 0, 3, "MONTECARLO", 12, 5, 800 },
    { 9, 1, 3, "ATHENS", 26, 3, 1000 },
    { 10, 0, 3, "LUXEMBURG", 19, 3, 1460 },
    { -1, 0, 0, NULL, 0, 0, 0 }
};

static float footwork_max[] = { 0.9f, 0.8f, 1.0f };    // forwards, backwards, sideways

/*
================
game_InitWorldTour

Starts a season: week 0, and a ranking without money, in which the user's player stands first, then the seven real players of
the same tour (without the one the user plays), then the others. tour_end 2 is the second season, on the other sex's tour
================
*/
void game_InitWorldTour(Game *game)
{
    PLYR *plyr;
    BOOL is_atp;
    BOOL is_org;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int cn;
    int face;
    int cmp_i;
    int i;
    int j;
    int k;

    game->wt.month = game->wt.week = 0;
    game->wt.trnmnt_no = -1;
    plyr = game->plyr;
    is_atp = PLYR_IsMale(plyr);
    face = game->plyr[0].save.face;
    if (face == 15 || face == 7) {
        face = -1;
    } else {
        if (!is_atp) {
            face -= 8;
        }
    }
    cmp_i = 7;
    if (game->wt.tour_end == 2) {
        is_atp ^= 1;
    } else {
        game->wt.final_ranking = -1;
    }
    game->wt.is_atp = is_atp;

    for (i = j = 0; i < 46; i++) {
        if (i == 0) {
            cn = 16;
        } else {
            k = i - 1;
            if (k == face && game->wt.tour_end == 0) {
                continue;
            } else if (k < cmp_i) {
                cn = k + (!is_atp ? 8 : 0);
            } else {
                cn = k - cmp_i;
                if (cn >= 30) {
                    break;
                }
                cn += is_atp ? 20 : 60;
            }
        }
        game->wt.rnk_chr_no[j] = cn;
        game->wt.rnk_money[j] = 0;
        j++;
    }

    for (; j < 46; j++) {
        game->wt.rnk_chr_no[j] = -1;
        game->wt.rnk_money[j] = -1;
    }
}

/*
================
game_ContinueWorldTour

Returns TRUE if there is a season to go on with. Who finished the first one as number 1 gets a second, on the other tour
================
*/
BOOL game_ContinueWorldTour(Game *game)
{
    if (game->plyr[0].save.growing) {
        return TRUE;
    } else if (game->wt.tour_end == 1 && game->wt.final_ranking == 0) {
        game->wt.tour_end = 2;
        game_InitWorldTour(game);
        return TRUE;
    } else if (game->wt.tour_end == 2) {
        return TRUE;
    } else {
        return FALSE;
    }
}

/*
================
game_InitTournament

Fills wt.tournament with this week's tournaments, three at most. If the calendar has nothing for the week, goes to the first of
the next month that has
================
*/
void game_InitTournament(Game *game)
{
    GameTourSchedule *sche;
    GameTourSchedule *sche_top;
    GameTournament *trnmnt;
    PLYR *plyr;
    int month;
    int week;
    int i;
    int j;
    int n;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int no;
    BOOL is_atp;

    plyr = game->plyr;

    is_atp = game->wt.is_atp;
    sche = is_atp ? game_tour_sche_men : game_tour_sche_women;

    month = game->wt.month;
    week = game->wt.week;

    for (no = 0;; no++, sche++) {
        if (sche->month < 0) {
            DBG_FatalErr("World Tour Tbl Search Failed.", (void *) month, (void *) week, sche);
            sche--;
            break;
        }

        if (sche->month > month) {
            game->wt.month = month = sche->month;
            game->wt.week = week = 0;
            break;
        } else if (sche->month == month) {
            if (sche->week > week) {
                DBG_FatalErr("World Tour Week Illegal.", (void *) sche->week, (void *) week, sche);
            } else if (sche->week == week) {
                break;
            }
        }
    }
    sche_top = sche;

    for (i = 0; i < 3; i++, sche++) {
        trnmnt = &game->wt.tournament[i];
        if (sche->month == sche_top->month && sche->week == sche_top->week) {
            trnmnt->is_atp = is_atp;
            trnmnt->trnmnt_no = no + i;
            trnmnt->draw = 1 << sche->round_num;
            trnmnt->total_round = sche->round_num;
            trnmnt->round = 0;
            for (j = 0; j < 32; j++) {
                trnmnt->chr_no[j] = trnmnt->chr_rslt[j] = -1;
            }
        } else {
            trnmnt->trnmnt_no = -1;
        }
    }
}

/*
================
game_MakeTournamentTable

Makes the draws of the week. In the user's tournament the real players stand at 1, 2 and 4, for 32 players also at 8, 12 and
16, so that the user meets one of them in each round. The other places go to made-up players. From August on, the first three of
the ranking are moved to where the user meets them, but only with two tournaments a week, which this calendar doesn't have
================
*/
void game_MakeTournamentTable(Game *game)
{
    int i;
    int j;
    int k;
    int n;
    int cn;
    int pl_face;
    int pl_tnmnt_no;
    int s1;
    int s2;
    int z;
    int rnk;
    GameTournament *trnmnt;
    static char buf[8];
    PLYR *plyr = game->plyr;
    static char cn_tbl_men[] = { 0, 1, 2, 3, 4, 5, 6 };
    static char cn_tbl_women[] = { 8, 9, 10, 11, 12, 13, 14 };

    pl_face = plyr->save.face;
    for (i = j = 0; i < 7; i++) {
        if (game->wt.is_atp) {
            cn = cn_tbl_men[i];
        } else {
            cn = cn_tbl_women[i];
        }

        if (cn != pl_face) {
            buf[j++] = cn;
        }
    }
    if (j < 6) {
        DBG_FatalErr("Opponent Plyr Sort Failed.", (void *) j, NULL, NULL);
    }
    for (i = 0; i < 100; i++) {
        s1 = RANDOM() % j;
        s2 = RANDOM() % j;
        if (s1 != s2) {
            cn = buf[s1];
            buf[s1] = buf[s2];
            buf[s2] = cn;
        }
    }
    n = game_GetSmltnsHoldingNum(game);
    if (game->wt.month >= 7 && n >= 2) {
        for (i = 3; i < j; i++) {
            rnk = game_GetWTRanking(game, buf[i]);
            if (rnk >= 3) {
                continue;
            }
            for (k = 0; k < 3; k++) {
                rnk = game_GetWTRanking(game, buf[k]);
                if (rnk >= 3) {
                    cn = buf[i];
                    buf[i] = buf[k];
                    buf[k] = cn;
                }
            }
        }
    }

    j = 0;
    z = 0;
    pl_tnmnt_no = game->wt.trnmnt_no;
    trnmnt = game->wt.tournament;
    if (trnmnt->draw >= 32) {
        trnmnt->chr_no[0] = 16;
        trnmnt->chr_no[1] = buf[j++];
        trnmnt->chr_no[2] = buf[j++];
        trnmnt->chr_no[4] = buf[j++];
        trnmnt->chr_no[8] = buf[j++];
        trnmnt->chr_no[12] = buf[j++];
        trnmnt->chr_no[16] = buf[j++];
        for (k = 0; k < trnmnt->draw; k++) {
            if (trnmnt->chr_no[k] < 0) {
                trnmnt->chr_no[k] = z++ + (trnmnt->is_atp ? 20 : 60);
            }
            trnmnt->chr_rslt[k] = 0;
        }
    } else {
        for (i = 0; i < n; i++, trnmnt++) {
            if (trnmnt->trnmnt_no == pl_tnmnt_no) {
                trnmnt->chr_no[0] = 16;
                trnmnt->chr_no[1] = buf[j++];
                trnmnt->chr_no[2] = buf[j++];
                trnmnt->chr_no[4] = buf[j++];
            } else {
                if (n == 2) {
                    trnmnt->chr_no[0] = buf[j++];
                    trnmnt->chr_no[2] = buf[j++];
                    trnmnt->chr_no[4] = buf[j++];
                } else if (n == 3) {
                    trnmnt->chr_no[0] = buf[j++];
                    if (i < 2) {
                        if (i == 0 || trnmnt->trnmnt_no > pl_tnmnt_no) {
                            trnmnt->chr_no[4] = buf[j++];
                        }
                    }
                } else {
                    DBG_FatalErr("SmltnsHoldingNum Error.", (void *) n, NULL, NULL);
                }
            }
            for (k = 0; k < trnmnt->draw; k++) {
                if (trnmnt->chr_no[k] < 0) {
                    trnmnt->chr_no[k] = z++ + (trnmnt->is_atp ? 20 : 60);
                }
                trnmnt->chr_rslt[k] = 0;
            }
        }
    }
}

/*
================
game_GetTournamentOpponent

Returns whom the user's player meets next: the first of the others who has won as often
================
*/
int game_GetTournamentOpponent(Game *game)
{
    GameTournament *trnmnt;
    int i;
    int cn;

    trnmnt = game_GetPlyrEntryTournament(game);
    for (i = 1; i < trnmnt->draw; i++) {
        cn = trnmnt->chr_no[i];
        if (cn >= 0) {
            if (trnmnt->chr_rslt[i] == trnmnt->round) {
                if (cn >= 20) {
                    DBG_FatalErr("GetTournamentOpponent Error(1).", (void *) cn, NULL, NULL);
                }
                return cn;
            }
        }
    }
    DBG_FatalErr("GetTournamentOpponent Error(2).", NULL, NULL, NULL);
    return 0;
}

/*
================
game_SetPlyrMatchResult

Counts a win for the user's player, or for the opponent
================
*/
void game_SetPlyrMatchResult(Game *game, BOOL won)
{
    GameTournament *trnmnt;
    int i;
    int j;

    trnmnt = game_GetPlyrEntryTournament(game);
    if (won) {
        i = 0;
    } else {
        for (i = j = 0; i < trnmnt->draw; i++) {
            if (trnmnt->chr_rslt[i] == trnmnt->round) {
                if (j == 0) {
                    j = 1;
                } else {
                    break;
                }
            }
        }

        if (i >= trnmnt->draw) {
            DBG_FatalErr("SetPlyrMatchResult Error.", NULL, NULL, NULL);
            return;
        }
    }

    trnmnt->chr_rslt[i]++;
}

/*
================
game_CalcOtherMatchResult

Plays one round of every tournament of the week. A real player always beats a made-up one; else the surface, the ranking and
chance decide. Pairs with different results have played already. Returns FALSE when all tournaments are over
================
*/
BOOL game_CalcOtherMatchResult(Game *game)
{
    GameTournament *trnmnt;
    int i;
    int j;
    int k;
    int idx[2];
    int cn[2];
    int sc[2];
    int win;
    int rnk;
    int bns;
    int surface;
    int cnt;
    BOOL proc;

    proc = FALSE;
    trnmnt = game->wt.tournament;
    for (k = 0; k < 3; k++, trnmnt++) {
        if (trnmnt->trnmnt_no < 0) {
            continue;
        }
        if (trnmnt->round >= trnmnt->total_round) {
            continue;
        }
        for (i = cnt = 0; i < trnmnt->draw; i++) {
            cn[0] = trnmnt->chr_no[i];
            if (cn[0] < 0) {
                continue;
            }
            if (trnmnt->chr_rslt[i] < trnmnt->round) {
                continue;
            }

            idx[0] = i;

            for (i++; i < trnmnt->draw; i++) {
                cn[1] = trnmnt->chr_no[i];
                if (cn[1] < 0) {
                    continue;
                }
                if (trnmnt->chr_rslt[i] < trnmnt->round) {
                    continue;
                }
                break;
            }

            if (i >= trnmnt->draw) {
                DBG_FatalErr("CalcOtherMatchResult Error.", (void *) trnmnt->trnmnt_no, (void *) cn[0], trnmnt);
            }
            idx[1] = i;

            if (trnmnt->chr_rslt[idx[0]] != trnmnt->chr_rslt[idx[1]]) {
                continue;
            }
            surface = CORT_GetSurface(game_GetTourSchedule(trnmnt)->cort_type);

            if (cn[0] < 20) {
                if (cn[1] >= 20) {
                    win = 0;
                } else {
                    for (j = 0; j < 2; j++) {
                        rnk = game_GetWTRanking(game, cn[j]);
                        bns = game_GetCharaSurfaceBonus(game, cn[j], surface);
                        sc[j] = bns - rnk * 4 + RANDOM() % 50;
                    }
                    win = sc[0] < sc[1];
                }
            } else if (cn[1] < 20) {
                win = 1;
            } else {
                for (j = 0; j < 2; j++) {
                    rnk = game_GetWTRanking(game, cn[j]);
                    bns = game_GetCharaSurfaceBonus(game, cn[j], surface);
                    sc[j] = bns - rnk + RANDOM() % 30;
                }
                win = sc[0] < sc[1];
            }
            trnmnt->chr_rslt[idx[win]]++;
        }
        trnmnt->round++;
        proc = TRUE;
    }
    return proc;
}

/*
================
game_GetTourSchedule
================
*/
GameTourSchedule *game_GetTourSchedule(GameTournament *trnmnt)
{
    return &(trnmnt->is_atp ? game_tour_sche_men : game_tour_sche_women)[trnmnt->trnmnt_no];
}

/*
================
game_CalcPrizeMoney

The prize for round wins in a tournament of total_round rounds: 36% of the money for the winner, 16% for the finalist, and half as
much for each round less. Nothing without a win
================
*/
int game_CalcPrizeMoney(Game *game, int total_money, int total_round, int round)
{
    int i;

    if (round == 0) {
        return 0;
    }
    i = total_round - round;
    if (i < 0) {
        DBG_FatalErr("CalcPrizeMoney Error.", (void *) total_money, (void *) total_round, (void *) round);
        return 0;
    } else if (i == 0) {
        return total_money * 0.36f;
    } else {
        return total_money * 0.16f / (1 << (i - 1));
    }
}

/*
================
game_AllotPrizeMoney

Gives everybody their prize money and sorts the ranking by it. With the same money the user's player comes first
================
*/
void game_AllotPrizeMoney(Game *game)
{
    GameTournament *trnmnt;
    GameTourSchedule *sche;
    int money;
    int i;
    int j;
    int r;
    int cn;
    int max_money;
    int max_idx;

    trnmnt = game->wt.tournament;
    for (j = 0; j < 3; j++, trnmnt++) {
        if (trnmnt->trnmnt_no < 0) {
            break;
        }
        sche = game_GetTourSchedule(trnmnt);
        for (r = 0; r <= trnmnt->total_round; r++) {
            money = game_CalcPrizeMoney(game, sche->prize_money, trnmnt->total_round, r);
            for (i = 0; i < trnmnt->draw; i++) {
                if (trnmnt->chr_rslt[i] != r) {
                    continue;
                }
                cn = trnmnt->chr_no[i];
                game_AddPrizeMoney(game, cn, money);
            }
        }
    }

    for (i = 0; i < 46; i++) {
        max_idx = i;
        max_money = game->wt.rnk_money[max_idx];
        for (j = i + 1; j < 46; j++) {
            if (game->wt.rnk_money[j] > max_money
                    || (game->wt.rnk_money[j] == max_money && game->wt.rnk_chr_no[j] == 16)) {
                max_idx = j;
                max_money = game->wt.rnk_money[max_idx];
            }
        }
        if (max_idx != i) {
            j = game->wt.rnk_chr_no[max_idx];
            game->wt.rnk_chr_no[max_idx] = game->wt.rnk_chr_no[i];
            game->wt.rnk_chr_no[i] = j;

            game->wt.rnk_money[max_idx] = game->wt.rnk_money[i];
            game->wt.rnk_money[i] = max_money;
        }
    }
}

/*
================
game_WtNextWeek

Goes on to the next week of the calendar. Returns 1 when the season is over: after the tournament of month 10, the last one
================
*/
int game_WtNextWeek(Game *game)
{
    GameTourSchedule *sche;
    PLYR *plyr;
    int month;
    int week;
    int i;
    int j;
    int n;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int no;
    BOOL is_atp;

    plyr = game->plyr;
    i = game_GetWTRanking(game, 16);
    j = 0;
    if (game->wt.month >= 10) {
        j = 1;
    }
    if (j) {
        game->wt.month = game->wt.week = 0;
        game->wt.final_ranking = i;
        game->wt.final_ranking = game_GetWTRanking(game, 16);
        game->wt.tour_end = MIN(3, game->wt.tour_end + 1);
        plyr->save.growing = FALSE;
    } else {
        game->wt.week++;

        is_atp = game->wt.is_atp;
        sche = is_atp ? game_tour_sche_men : game_tour_sche_women;

        month = game->wt.month;
        week = game->wt.week;

        for (no = 0;; no++, sche++) {
            if (sche->month < 0) {
                DBG_FatalErr("World Tour Tbl Search Failed(2).", (void *) month, (void *) week, sche);
                sche--;
                break;
            }

            if (sche->month > month) {
                game->wt.month = month = sche->month;
                game->wt.week = week = 0;
                break;
            } else if (sche->month == month) {
                if (sche->week > week) {
                    DBG_FatalErr("World Tour Week Illegal(2).", (void *) sche->week, (void *) week, sche);
                } else if (sche->week == week) {
                    break;
                }
            }
        }
    }
    return j;
}

/*
================
game_GetSmltnsHoldingNum

Returns how many tournaments there are this week
================
*/
int game_GetSmltnsHoldingNum(Game *game)
{
    int i;

    for (i = 0; i < 3; i++) {
        if (game->wt.tournament[i].trnmnt_no < 0) {
            break;
        }
    }
    return i;
}

/*
================
game_GetZakoData

Returns the entry of a made-up player: 20 to 49 men, 60 to 89 women
================
*/
GameZako *game_GetZakoData(Game *game, int chr_no)
{
    int i;

    if (chr_no < 20) {
        DBG_FatalErr("GetZakoData Error.", (void *) chr_no, NULL, NULL);
        return NULL;
    } else if (chr_no < 60) {
        i = chr_no - 20;
        if (i < 0 || i >= 30) {
            DBG_FatalErr("GetZakoData Error.", (void *) chr_no, NULL, NULL);
            return NULL;
        }
        return &zako_tbl_man[i];
    } else {
        i = chr_no - 60;
        if (i < 0 || i >= 30) {
            DBG_FatalErr("GetZakoData Error.", (void *) chr_no, NULL, NULL);
            return NULL;
        }
        return &zako_tbl_woman[i];
    }
}

/*
================
game_GetCharaSurfaceBonus

Returns how good somebody is on a surface, 0 to 99
================
*/
int game_GetCharaSurfaceBonus(Game *game, int chr_no, int surface)
{
    GameZako *zk;
    static int bonus[16][5] = {
        { 60, 30, 80, 70, 60 },
        { 90, 80, 40, 40, 40 },
        { 60, 90, 20, 40, 50 },
        { 80, 30, 90, 70, 60 },
        { 80, 20, 90, 90, 50 },
        { 70, 40, 60, 70, 60 },
        { 70, 70, 60, 70, 70 },
        { 70, 70, 70, 70, 70 },
        { 70, 40, 30, 80, 40 },
        { 60, 50, 30, 50, 50 },
        { 60, 90, 20, 40, 50 },
        { 60, 40, 50, 50, 50 },
        { 70, 70, 30, 60, 60 },
        { 70, 20, 90, 80, 40 },
        { 50, 50, 50, 50, 50 },
        { 50, 50, 50, 50, 50 }
    };

    if (chr_no == 16) {
        return 50;
    } else if (chr_no >= 20) {
        zk = game_GetZakoData(game, chr_no);
        return zk->level[surface];
    } else {
        return bonus[chr_no][surface];
    }
}

/*
================
game_GetWTRanking

Returns the place in the ranking, from 0. The same money gives the same place
================
*/
int game_GetWTRanking(Game *game, int chr_no)
{
    int i;
    int rnk;
    int money = -1;

    for (i = 0; i < 46; i++) {
        if (game->wt.rnk_money[i] != money) {
            money = game->wt.rnk_money[i];
            rnk = i;
        }
        if (game->wt.rnk_chr_no[i] == chr_no) {
            return rnk;
        }
    }
    DBG_FatalErr("GetWTRanking Error.", (void *) chr_no, NULL, NULL);
    return 0;
}

/*
================
game_GetPrizeMoney
================
*/
int game_GetPrizeMoney(Game *game, int chr_no)
{
    int i;

    for (i = 0; i < 46; i++) {
        if (game->wt.rnk_chr_no[i] == chr_no) {
            return game->wt.rnk_money[i];
        }
    }
    DBG_FatalErr("GetWTPrizeMoney Error.", (void *) chr_no, NULL, NULL);
    return 0;
}

/*
================
game_AddPrizeMoney
================
*/
int game_AddPrizeMoney(Game *game, int chr_no, int add_money)
{
    int i;

    for (i = 0; i < 46; i++) {
        if (game->wt.rnk_chr_no[i] == chr_no) {
            game->wt.rnk_money[i] += add_money;
            return game->wt.rnk_money[i];
        }
    }
    DBG_FatalErr("AddWTPrizeMoney Error.", (void *) chr_no, NULL, NULL);
    return 0;
}

/*
================
game_GetPlyrEntryTournament
================
*/
GameTournament *game_GetPlyrEntryTournament(Game *game)
{
    GameTournament *trnmnt;
    int i;

    trnmnt = game->wt.tournament;
    for (i = 0; i < 3; i++, trnmnt++) {
        if (game->wt.trnmnt_no == trnmnt->trnmnt_no) {
            return trnmnt;
        }
    }
    DBG_Err("game_GetPlyrEntryTournament Error.", NULL, NULL, NULL);

    return NULL;
}

/*
================
game_IsZakoChara

Is it one of the made-up players?
================
*/
BOOL game_IsZakoChara(int chr_no)
{
    if (chr_no >= 20) {
        return TRUE;
    }
    return FALSE;
}

/*
================
game_GetPointToLevelAbs

Returns the points that a level of skill begins with. There are five, 0 to 4
================
*/
int game_GetPointToLevelAbs(int level)
{
    static int tbl[6] = { 0, 200, 400, 600, 800, -1 };

    if (level >= 5) {
        return 9999;
    }
    return tbl[level];
}

/*
================
game_GetLevel
================
*/
int game_GetLevel(int point)
{
    int i;
    int j;

    for (i = 0;; i++) {
        j = game_GetPointToLevelAbs(i + 1);
        if (j < 0) {
            return i;
        }
        if (point < j) {
            return i;
        }
    }
}

/*
================
game_WtInitCharaParam

Makes the user's player, with the skills that PLYR_InitSkillParam gives. In Hard Hitter 2 a loop lowers them to 60%, for a beginner
================
*/
void game_WtInitCharaParam(Game *game)
{
    PLYR *plyr;
    PLYR_SAVE *save;
    PLYR_SKILL_PARAM *skill;
    int a1;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int a2;    // unused as well
    int a3;    // unused as well
    int a4;    // unused as well

    plyr = game->plyr;
    save = &plyr->save;
    skill = &save->skill;

    PLYR_Init(plyr, 0);
    save->growing = TRUE;
    PLYR_InitSkillParam(plyr);
    PLYR_SetConcentrationSkill(plyr);

    PLYR_AdjustConcentrationSkill(plyr);
    save->src_chara_no = plyr->chara_no;
    plyr->chara_no = 16;
    game_SetGrowthInfo(game, 0);
    game->wt.tour_end = 0;
}

/*
================
game_SetWtExsistingCharaParam

For one of the game's own characters who starts in the world tour
================
*/
void game_SetWtExsistingCharaParam(Game *game)
{
    game_WtInitCharaParam(game);
}

/*
================
game_SetNewCharaParam

For a player whom the user has made
================
*/
void game_SetNewCharaParam(Game *game)
{
    static float ck_tbl[4] = { 1.0f, 0.6f, 0.8f, 0.4f };
    PLYR *plyr;
    PLYR_SAVE *save;

    plyr = game->plyr;
    save = &plyr->save;

    plyr->chara_no = 16;
    save->return_wait_form = RANDOM() % 8;
    save->weak_side_sgn = -1;
    save->concentration_k = ck_tbl[save->type];
    game_WtInitCharaParam(game);
    game_MakePowDistTbl(game, plyr);
    game->wt.tour_end = 0;
}

/*
================
game_InitPlyr0Save

Not called in this release
================
*/
void game_InitPlyr0Save(Game *game)
{
    PLYR_SAVE *save;
    int i;

    save = &game->plyr[0].save;
    memset(save, 0, sizeof(*save));

    save->weak_side_sgn = -1;
    save->growing = TRUE;
    save->height = 1.8f;
    save->concentration_k = 0.5f;
    for (i = 0; i < 28; i++) {
        save->concentration_skill[i] = 0.6f;
    }
    game->wt.tour_end = 0;
}

/*
================
game_SetGrowthInfo

Works out six values from 0 to 1000 from the skills, for the display and for game_GetLevel: serve, forehand, backhand, volley, smash
and footwork. idx says when: 0 at the start of the career, 1 and 2 before and after a week's growth
================
*/
void game_SetGrowthInfo(Game *game, int idx)
{
    PLYR_SKILL_PARAM *skl;
    GameGrowth *g;
    float s;
    float s1;
    float s2;
    float s3;
    float n;
    float *pf;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    float f;
    int a1;
    int a2;
    int a3;
    int a4;
    int i;    // unused as well

    g = &game->growth[idx];
    skl = &game->plyr[0].save.skill;

    s = n = 0.0f;
    for (a1 = 0; a1 < 2; a1++) {
        for (a2 = 0; a2 < 2; a2++) {
            for (a3 = 0; a3 < 3; a3++) {
                for (a4 = 0; a4 < 3; a4++) {
                    s1 = MAX(0.0f, MIN(1.0f, (skl->serve[a1][a2][a3][a4].speed - 0.45f) / (0.8f - 0.45f)));
                    s2 = MAX(0.0f, MIN(1.0f, (skl->serve[a1][a2][a3][a4].spin - 0.45f) / (0.8f - 0.45f)));
                    s3 = MAX(0.0f, MIN(1.0f, (skl->serve[a1][a2][a3][a4].accuracy - 0.4f) / (0.8f - 0.4f)));
                    if (a4 == 0) {
                        f = s1 * 0.3f + s3 * 0.7f;
                    } else {
                        f = s1 * 0.2f + s2 * 0.1f + s3 * 0.7f;
                    }
                    s += f;
                    n += 1.0f;
                }
            }
        }
    }
    g->serve = s * 1000.0f / n;
    skl->_point[0] = g->serve;

    s = n = 0.0f;
    for (a2 = 0; a2 < 2; a2++) {
        for (a3 = 0; a3 < 3; a3++) {
            for (a4 = 0; a4 < 5; a4++) {
                s1 = MAX(0.0f, MIN(1.0f, (skl->stroke[0][a2][a3][a4].speed - 0.5f) / (0.8f - 0.5f)));
                s2 = MAX(0.0f, MIN(1.0f, (skl->stroke[0][a2][a3][a4].spin - 0.5f) / (0.8f - 0.5f)));
                s3 = MAX(0.0f, MIN(1.0f, (skl->stroke[0][a2][a3][a4].accuracy - 0.5f) / (0.8f - 0.5f)));
                if (a4 == 1 || a4 == 2) {
                    f = s1 * 0.3f + s2 * 0.1f + s3 * 0.6f;
                } else if (a4 == 0) {
                    f = s1 * 0.3f + s3 * 0.7f;
                } else {
                    f = s3;
                }
                s += f;
                n += 1.0f;
            }
        }
    }
    g->fore = s * 1000.0f / n;
    skl->_point[1] = g->fore;

    s = n = 0.0f;
    for (a2 = 0; a2 < 2; a2++) {
        for (a3 = 0; a3 < 3; a3++) {
            for (a4 = 0; a4 < 5; a4++) {
                s1 = MAX(0.0f, MIN(1.0f, (skl->stroke[1][a2][a3][a4].speed - 0.5f) / (0.8f - 0.5f)));
                s2 = MAX(0.0f, MIN(1.0f, (skl->stroke[1][a2][a3][a4].spin - 0.5f) / (0.8f - 0.5f)));
                s3 = MAX(0.0f, MIN(1.0f, (skl->stroke[1][a2][a3][a4].accuracy - 0.5f) / (0.8f - 0.5f)));
                if (a4 == 1 || a4 == 2) {
                    f = s1 * 0.3f + s2 * 0.1f + s3 * 0.6f;
                } else if (a4 == 0) {
                    f = s1 * 0.3f + s3 * 0.7f;
                } else {
                    f = s3;
                }
                s += f;
                n += 1.0f;
            }
        }
    }
    g->back = s * 1000.0f / n;
    skl->_point[2] = g->back;

    s = n = 0.0f;
    for (a1 = 0; a1 < 2; a1++) {
        for (a2 = 0; a2 < 2; a2++) {
            for (a3 = 0; a3 < 3; a3++) {
                for (a4 = 0; a4 < 3; a4++) {
                    f = MAX(0.0f, MIN(1.0f, (skl->volley[a1][a2][a3][a4].accuracy - 0.3f) / (0.8f - 0.3f)));
                    s += f;
                    n += 1.0f;
                }
            }
        }
    }
    g->volley = s * 1000.0f / n;
    skl->_point[3] = g->volley;

    s = n = 0.0f;
    for (a1 = 0; a1 < 2; a1++) {
        for (a2 = 0; a2 < 3; a2++) {
            s1 = MAX(0.0f, MIN(1.0f, (skl->smash[a1][a2].speed - 0.4f) / (0.8f - 0.4f)));
            s3 = MAX(0.0f, MIN(1.0f, (skl->smash[a1][a2].accuracy - 0.3f) / (0.8f - 0.3f)));
            f = s1 * 0.2f + s3 * 0.8f;
            s += f;
            n += 1.0f;
        }
    }
    g->smash = s * 1000.0f / n;
    skl->_point[4] = g->smash;

    s = n = 0.0f;
    for (a1 = 0; a1 < 3; a1++) {
        f = footwork_max[a1];
        s1 = skl->footwork[a1].top_speed / f;
        s2 = skl->footwork[a1].acceleration / f;
        s1 = MAX(0.0f, MIN(1.0f, (s1 - 0.4f) / (0.9f - 0.4f)));
        s2 = MAX(0.0f, MIN(1.0f, (s2 - 0.4f) / (0.9f - 0.4f)));
        f = s1 * 0.4f + s2 * 0.6f;
        s += f * f;
        n += 1.0f;
    }
    g->footwork = s * 1000.0f / n;
    skl->_point[5] = g->footwork;
}

/*
================
game_SkillUpSub

Improves one shot by how often it was played, with full effect from 5 times on, and less the better it is. Speed and spin end at
1.2 times those of src_param. The accuracy grows more if 80% were good. Returns what related shots get of it. The empty loops stop
the game if a value falls
================
*/
float game_SkillUpSub(PLYR_SHOT_PARAM *param, PLYR_SHOT_PARAM *src_param, float pow_k, float accu_k, float accu_k2)
{
    float k;
    float f;
    float ff;
    float ff2;
    float ret_f;
    float spd;
    float spn;
    float acc;
    float cnt;
    float max;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    ret_f = 0.0f;
    if (param->total_shot_cnt > 0.0f) {
        cnt = MIN(5.0f, param->total_shot_cnt) / 5.0f;

        f = sqrtf(cnt) * pow_k;

        spd = param->speed / 2.0f;
        ff = MIN(0.1f, MAX(0.01f, 1.0f - spd * spd));
        spd = MIN(src_param->speed * 1.2f, param->speed + MIN(0.2f, ff * f));
        if (spd < param->speed) {
            for (;;) {
            }
        }
        param->speed = MAX(param->speed, spd);

        spn = param->spin / 2.0f;
        ff2 = MIN(0.1f, MAX(0.01f, 1.0f - spn * spn));
        spn = MIN(src_param->spin * 1.2f, param->spin + MIN(0.2f, ff2 * f));
        if (spn < param->spin) {
            for (;;) {
            }
        }
        param->spin = MAX(param->spin, spn);

        if (pow_k == 0.0f) {
            ret_f = MAX(0.0f, MIN(0.05f, (ff2 - 0.01f) * f) * 0.3f);
        } else {
            ret_f = MAX(0.0f, MIN(0.05f, (ff - 0.01f) * f) * 0.3f);
        }

        f = sqrtf(cnt) * accu_k;
        acc = param->accuracy;
        ff = MIN(0.1f, MAX(0.0f, 1.01f - acc * acc) / 1.01f);
        if (ff * f < 0.0f) {
            for (;;) {
            }
        }
        param->accuracy += MIN(0.05f, ff * f);
        if (param->total_shot_cnt >= 3.0f) {
            k = param->success_shot_cnt / param->total_shot_cnt;
            if (k >= 0.8f) {
                param->accuracy += ff * accu_k2;
            }
        }
        param->accuracy = MIN(1.0f, param->accuracy);
    }
    return ret_f;
}

/*
================
game_FootWorkUp

Takes *dst by the part k nearer to limit
================
*/
void game_FootWorkUp(float *dst, float limit, float k)
{
    float f;

    f = MAX(0.0f, MIN(limit, *dst));
    f += (limit - f) * k;
    *dst = MAX(0.0f, MIN(limit, f));
}

/*
================
game_SkillUp

The growth after a week: each shot by its use in the matches, and a little for the same shot in other situations; rising shots, half
volleys, footwork, and the concentration, by the points won in each of its 28 situations

BUG: for the serves the inner loop runs over _a1 but changes serve[a1]. guess: _a1 was meant
================
*/
void game_SkillUp(Game *game, PLYR *plyr)
{
    float k;
    float f;
    int a1;
    int a2;
    int a3;
    int a4;
    int _a1;
    int _a2;
    int _a3;
    int i;
    int j;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    PLYR_SHOT_PARAM *param;
    PLYR_SKILL_PARAM *skill;
    PLYR_SKILL_PARAM *src_skill;
    PLYR_FOOT_PARAM *fw;

    skill = &plyr->save.skill;
    src_skill = PLYR_GetSrcSkillTbl(plyr);

    for (a1 = 0; a1 < 2; a1++) {
        for (a2 = 0; a2 < 2; a2++) {
            for (a3 = 0; a3 < 3; a3++) {
                for (a4 = 0; a4 < 5; a4++) {
                    f = game_SkillUpSub(&skill->stroke[a1][a2][a3][a4], &src_skill->stroke[a1][a2][a3][a4], 0.4f, 0.5f,
                            0.4f);
                    for (_a2 = 0; _a2 < 2; _a2++) {
                        for (_a3 = 0; _a3 < 3; _a3++) {
                            if (_a2 != a2 && _a3 != a3) {
                                param = &skill->stroke[a1][_a2][_a3][a4];
                                param->speed = MIN(2.0f, param->speed + f);
                                param->spin = MIN(2.0f, param->spin + f);
                                param->speed = MIN(param->speed, src_skill->stroke[a1][_a2][_a3][a4].speed * 1.2f);
                                param->spin = MIN(param->spin, src_skill->stroke[a1][_a2][_a3][a4].spin * 1.2f);
                            }
                        }
                    }
                }
                for (a4 = 0; a4 < 3; a4++) {
                    f = game_SkillUpSub(&skill->volley[a1][a2][a3][a4], &src_skill->volley[a1][a2][a3][a4], 0.0f, 0.4f,
                            0.4f);
                    for (_a2 = 0; _a2 < 2; _a2++) {
                        for (_a3 = 0; _a3 < 3; _a3++) {
                            if (_a2 != a2 && _a3 != a3) {
                                param = &skill->volley[a1][_a2][_a3][a4];
                                param->speed = MIN(2.0f, param->speed + f);
                                param->spin = MIN(2.0f, param->spin + f);
                                param->speed = MIN(param->speed, src_skill->volley[a1][_a2][_a3][a4].speed * 1.2f);
                                param->spin = MIN(param->spin, src_skill->volley[a1][_a2][_a3][a4].spin * 1.2f);
                            }
                        }
                    }
                }
                for (a4 = 0; a4 < 3; a4++) {
                    f = game_SkillUpSub(&skill->serve[a1][a2][a3][a4], &src_skill->serve[a1][a2][a3][a4], 0.2f, 0.3f,
                            0.4f);
                    for (_a1 = 0; _a1 < 2; _a1++) {
                        for (_a2 = 0; _a2 < 2; _a2++) {
                            for (_a3 = 0; _a3 < 3; _a3++) {
                                if (_a1 != a1 && _a2 != a2 && _a3 != a3) {
                                    param = &skill->serve[a1][_a2][_a3][a4];
                                    param->speed = MIN(2.0f, param->speed + f);
                                    param->spin = MIN(2.0f, param->spin + f);
                                    param->speed = MIN(param->speed, src_skill->serve[a1][_a2][_a3][a4].speed * 1.2f);
                                    param->spin = MIN(param->spin, src_skill->serve[a1][_a2][_a3][a4].spin * 1.2f);
                                }
                            }
                        }
                    }
                }
            }
        }
        for (a2 = 0; a2 < 3; a2++) {
            f = game_SkillUpSub(&skill->smash[a1][a2], &src_skill->smash[a1][a2], 0.4f, 0.25f, 0.4f);
            for (_a2 = 0; _a2 < 3; _a2++) {
                if (_a2 != a2) {
                    param = &skill->smash[a1][_a2];
                    param->speed = MIN(2.0f, param->speed + f);
                    param->spin = MIN(2.0f, param->spin + f);
                    param->speed = MIN(param->speed, src_skill->smash[a1][_a2].speed * 1.2f);
                    param->spin = MIN(param->spin, src_skill->smash[a1][_a2].spin * 1.2f);
                }
            }
        }
    }

    f = 1.5f - skill->rising_shot;
    f *= MIN(0.02f, skill->rising_shot_count / 300.0f);
    skill->rising_shot += f;

    f = 1.5f - skill->half_volley;
    f *= MIN(0.03f, skill->half_volley_count / 100.0f);
    skill->half_volley += f;

    fw = skill->footwork;
    k = MIN(0.04f, skill->girigiri_count / 1200.0f);
    game_FootWorkUp(&fw[0].top_speed, 0.9f, k);
    game_FootWorkUp(&fw[2].top_speed, 1.0f, k);
    game_FootWorkUp(&fw[1].top_speed, 0.8f, k * 0.5f);

    k = MIN(0.04f, skill->quick_response_count / 1200.0f);
    game_FootWorkUp(&fw[0].acceleration, 0.9f, k);
    game_FootWorkUp(&fw[2].acceleration, 1.0f, k);
    game_FootWorkUp(&fw[1].acceleration, 0.8f, k * 0.5f);
    game_FootWorkUp(&fw[0].top_speed, 0.9f, k * 0.2f);
    game_FootWorkUp(&fw[2].top_speed, 1.0f, k * 0.2f);
    game_FootWorkUp(&fw[1].top_speed, 0.8f, k * 0.1f);

    for (i = 0; i < 3; i++) {
        k = MIN(0.04f, fw[i].run_count / 200000.0f);
        f = footwork_max[i];

        game_FootWorkUp(&fw[i].top_speed, f, k);
        game_FootWorkUp(&fw[i].acceleration, f, k);
    }

    for (i = 0; i < 28; i++) {
        if (i == 3 || i == 5) {
            f = plyr->save.concentration_skill[14];
        } else if (i == 4 || i == 6) {
            f = plyr->save.concentration_skill[15];
        } else {
            f = plyr->save.concentration_skill[i];
            k = plyr->concentration_total_point[i];
            if (k > 0.0f) {
                k = plyr->concentration_won_point[i] / k;
                if (k > 0.6f) {
                    f += 0.2f;
                } else if (k < 0.4f) {
                    f -= 0.2f;
                }
            } else if (i != 9 && i != 23 && i != 24 && i != 25 && i != 26 && i != 7 && i != 8) {
                if (i < 19) {
                    f -= 0.02f;
                } else {
                    f -= 0.05f;
                }
            }
        }
        f = (f - 0.5f) * 0.6f + 0.5f;
        plyr->save.concentration_skill[i] = MAX(0.2f, MIN(0.8f, f));
    }

    PLYR_AdjustConcentrationSkill(plyr);
}

/*
================
game_InitSkillShotCnt

Clears the counts of a point
================
*/
void game_InitSkillShotCnt(Game *game)
{
    int a1;
    int a2;
    int a3;
    int a4;
    int i;
    PLYR *plyr;
    PLYR_SKILL_PARAM *skill;

    for (i = 0; i < game->plyr_num; i++) {
        plyr = &game->plyr[i];
        skill = &plyr->save.skill;
        for (a1 = 0; a1 < 2; a1++) {
            for (a2 = 0; a2 < 2; a2++) {
                for (a3 = 0; a3 < 3; a3++) {
                    for (a4 = 0; a4 < 5; a4++) {
                        skill->stroke[a1][a2][a3][a4].cur_shot_cnt = skill->stroke[a1][a2][a3][a4].cur_success_cnt = 0;
                    }

                    for (a4 = 0; a4 < 3; a4++) {
                        skill->volley[a1][a2][a3][a4].cur_shot_cnt = skill->volley[a1][a2][a3][a4].cur_success_cnt =
                                skill->serve[a1][a2][a3][a4].cur_shot_cnt =
                                skill->serve[a1][a2][a3][a4].cur_success_cnt = 0;
                    }
                }
            }

            for (a2 = 0; a2 < 3; a2++) {
                skill->smash[a1][a2].cur_shot_cnt = skill->smash[a1][a2].cur_success_cnt = 0;
            }
        }

        skill->cur_rising_shot_count = 0;
        skill->cur_half_volley_count = 0;
        skill->cur_girigiri_count = 0;
        skill->cur_quick_response_count = 0;
    }
}

/*
================
game_AddSkillShotCnt

Adds the counts of a point to those of the week. The side that won it gets twice as much. In a long rally each shot counts less,
and a second serve more
================
*/
void game_AddSkillShotCnt(Game *game)
{
    int a1;
    int a2;
    int a3;
    int a4;
    float d;
    float d_st;
    float d_sv;
    float k;
    int i;
    PLYR *plyr;
    PLYR_SKILL_PARAM *skill;

    if (game->last_shot_param) {
        game->last_shot_param->cur_success_cnt += 2;
        if (game->last_shot_param->cur_success_cnt > game->last_shot_param->cur_shot_cnt) {
            game->last_shot_param->cur_shot_cnt = game->last_shot_param->cur_success_cnt;
        }
    }
    for (i = 0; i < game->plyr_num; i++) {
        plyr = &game->plyr[i];
        if (!plyr->save.growing) {
            continue;
        }
        skill = &plyr->save.skill;
        d = MAX(1, (game->shot_cnt - 1) / 2);
        d_sv = game->score.second_service ? 0.5f : 1.0f;
        k = plyr->team == game->get_team ? 2.0f : 1.0f;
        for (a1 = 0; a1 < 2; a1++) {
            for (a2 = 0; a2 < 2; a2++) {
                for (a3 = 0; a3 < 3; a3++) {
                    for (a4 = 0; a4 < 5; a4++) {
                        d_st = a2 ? d : 1.0f;
                        skill->stroke[a1][a2][a3][a4].total_shot_cnt += skill->stroke[a1][a2][a3][a4].cur_shot_cnt * k
                                / d_st;

                        skill->stroke[a1][a2][a3][a4].success_shot_cnt += skill->stroke[a1][a2][a3][a4].cur_success_cnt
                                * k / d_st;
                    }

                    for (a4 = 0; a4 < 3; a4++) {
                        skill->volley[a1][a2][a3][a4].total_shot_cnt += skill->volley[a1][a2][a3][a4].cur_shot_cnt * k
                                / d;

                        skill->volley[a1][a2][a3][a4].success_shot_cnt += skill->volley[a1][a2][a3][a4].cur_success_cnt
                                * k / d;

                        skill->serve[a1][a2][a3][a4].total_shot_cnt += skill->serve[a1][a2][a3][a4].cur_shot_cnt * k
                                / d_sv;

                        skill->serve[a1][a2][a3][a4].success_shot_cnt += skill->serve[a1][a2][a3][a4].cur_success_cnt
                                * k / d_sv;
                    }
                }
            }

            for (a2 = 0; a2 < 3; a2++) {
                skill->smash[a1][a2].total_shot_cnt += skill->smash[a1][a2].cur_shot_cnt * k;

                skill->smash[a1][a2].success_shot_cnt += skill->smash[a1][a2].cur_success_cnt * k;
            }
        }

        skill->rising_shot_count += skill->cur_rising_shot_count * k;
        skill->half_volley_count += skill->cur_half_volley_count * k;
        skill->girigiri_count += skill->cur_girigiri_count * k;
        skill->quick_response_count += skill->cur_quick_response_count * k;
        if (skill->cur_girigiri_count > 0 || skill->cur_quick_response_count) {
            // nothing under this test in the release
        }
    }
}

/*
================
game_WtClearShotCnt

Clears the counts of the week
================
*/
void game_WtClearShotCnt(Game *game, int idx)
{
    PLYR *plyr;
    PLYR_SKILL_PARAM *skill;
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int j;
    int a1;
    int a2;
    int a3;
    int a4;

    plyr = &game->plyr[idx];
    skill = &plyr->save.skill;

    for (j = 0; j < 3; j++) {
        skill->footwork[j].run_count = 0;
    }
    for (a1 = 0; a1 < 2; a1++) {
        for (a2 = 0; a2 < 2; a2++) {
            for (a3 = 0; a3 < 3; a3++) {
                for (a4 = 0; a4 < 5; a4++) {
                    skill->stroke[a1][a2][a3][a4].total_shot_cnt = skill->stroke[a1][a2][a3][a4].success_shot_cnt =
                            0.0f;
                }

                for (a4 = 0; a4 < 3; a4++) {
                    skill->volley[a1][a2][a3][a4].total_shot_cnt = skill->volley[a1][a2][a3][a4].success_shot_cnt =
                            skill->serve[a1][a2][a3][a4].total_shot_cnt =
                            skill->serve[a1][a2][a3][a4].success_shot_cnt = 0.0f;
                }
            }
        }

        for (a2 = 0; a2 < 3; a2++) {
            skill->smash[a1][a2].total_shot_cnt = skill->smash[a1][a2].success_shot_cnt = 0.0f;
        }
    }

    skill->rising_shot_count = skill->half_volley_count = skill->girigiri_count = skill->quick_response_count = 0;
}

/*
================
game_WtSetCpuLevel

Sets the computer's level, 0 to 8. It is higher for a richer tournament, later in the year and in the tournament, for the Masters,
for a high place of either player in the ranking, and on the other sex's tour
================
*/
void game_WtSetCpuLevel(Game *game)
{
    GameTournament *trnmnt;
    float level;
    int i;
    int j;

    trnmnt = game->wt.tournament;
    j = -1;
    for (i = 0; i < 3; i++, trnmnt++) {
        if (trnmnt->trnmnt_no < 0) {
            break;
        }
        if (game->wt.trnmnt_no == trnmnt->trnmnt_no) {
            j = i;
        }
    }
    if (i == 0 || j < 0) {
        DBG_FatalErr("WtSetCpuLevel Error(i, j)", (void *) i, (void *) j, NULL);
    }
    trnmnt = &game->wt.tournament[j];
    level = i - (j + 1);
    i = MIN(1000, game_GetTourSchedule(trnmnt)->prize_money);
    level += i / 250.0f;
    level += game->wt.month / 6.0f;
    if (trnmnt->draw >= 32) {
        level -= 1.0f;
    }
    if (PLYR_IsMale(game->plyr) != trnmnt->is_atp) {
        level += 2.0f;
    }

    if (game->wt.month == 0 && game->wt.week == 0) {
        level += 2.0f;
    } else {
        j = game_GetWTRanking(game, game->plyr[1].chara_no);
        level += MAX(0.0f, (9 - j) * 3.0f / 9.0f);

        j = game_GetWTRanking(game, 16);
        level += MAX(0.0f, (9 - j) * 2.0f / 9.0f);
    }
    level = MAX(-1.0f, level - 5.0f);
    level += trnmnt->round;
    j = MIN(8, MAX(0, (int) (level + 0.5f)));
    for (i = 0; i < game->plyr_num; i++) {
        game->cpu_level[i] = j;
    }
}
