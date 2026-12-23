// game_tbl.c -- tables of textures, court models and lights, and the functions that hand them out

#include "common.h"

// clothing textures: men, women. The rest of each row is NULL
static char *wear_tbl[2][12] = {
    {
        "a_band", "a_botan", "a_eri1", "a_eri2", "a_fuku1", "a_fuku2", "a_sita", "a_zubon1", "a_zubon2", "a_kutu1",
        "a_kutu2"
    },
    { "d_band", "d_eri1", "d_fuku1", "d_fuku2", "d_sita", "d_skart1", "d_kutu1", "d_kutu2" }
};
static char *racket_tbl[] = { "a_rkt4", "a_rkt5", NULL };

// textures of each character. The rest of each row is NULL
char *chara_tex_tbl[16][32] = {
    {
        "b_128", "b_asi", "b_ban3", "b_eye", "b_eye2", "b_ha", "b_hada2", "b_hair", "b_hairb", "b_kao", "b_te",
        "b_ude"
    },
    {
        "a_128", "a_asi", "a_atama", "a_ban3", "a_ban4", "a_eye1", "a_eye2", "a_face1", "a_ha", "a_hada2",
        "a_hair4", "a_kubi", "a_te", "a_ude"
    },
    {
        "c_128", "c_asi2", "c_atama2", "c_cap", "c_eye4", "c_eye5", "c_face22", "c_hada2", "c_hair1", "c_hair1b",
        "c_te3", "c_ude2"
    },
    { "s_128", "s_asi", "s_eye1", "s_eye22", "s_ha", "s_hada", "s_hair", "s_hairb", "s_kao", "s_te", "s_ude" },
    {
        "m_128", "m_asi1", "m_eye1", "m_eye2", "m_hada1", "m_hair1", "m_hair1b", "m_hair2", "m_kao7", "m_te1",
        "m_ude1"
    },
    {
        "l_128", "l_asi1", "l_cap", "l_eye1", "l_ha", "l_hada1", "l_hair", "l_hairb", "l_hair1", "l_kao5",
        "l_neck1", "l_te1", "l_ude1"
    },
    { "n_128", "n_asi1", "n_eye", "n_face", "n_hada", "n_hair", "n_hairb", "n_te1", "n_touhi", "n_ude" },
    {
        "r_128", "r_asi", "r_atama", "r_eye1", "r_eye2", "r_face1", "r_ha", "r_hada", "r_hair1", "r_hair1b",
        "r_te", "r_ude"
    },
    {
        "d_128", "d_asi1", "d_eye", "d_eye2", "d_face", "d_ha", "d_hada1", "d_hada2", "d_hair1", "d_hair1b",
        "d_hair3", "d_hair3b", "d_matu1", "d_matu1b", "d_te1", "d_ude1"
    },
    {
        "o_128", "o_asi1", "o_ban3", "o_eye", "o_face", "o_ha", "o_hada1", "o_hada2", "o_hair1", "o_hair2",
        "o_hair2b", "o_hair3", "o_hair3b", "o_matu1", "o_matu1b", "o_te1", "o_ude1"
    },
    {
        "p_128", "p_asi1", "p_cap", "p_eye", "p_face", "p_hada1", "p_hada2", "p_hair2", "p_hair2m", "p_hair3",
        "p_hair3m", "p_hair4", "p_hair4m", "p_matu1", "p_matu1m", "p_te1", "p_ude1"
    },
    {
        "j_128", "j_asi1", "j_cap", "j_eye", "j_face", "j_ha", "j_hada1", "j_hada2", "j_hada3", "j_hair",
        "j_hairb", "j_hair2", "j_hair2b", "j_hair3", "j_hair3b", "j_hband", "j_matu1", "j_matu1b", "j_te1",
        "j_ude1"
    },
    {
        "y_128", "y_asi1", "y_balett", "y_eye", "y_face", "y_hada1", "y_hada2", "y_hair1", "y_hair1b", "y_hair2",
        "y_hair3", "y_hair3b", "y_hair4", "y_hair4b", "y_matu1", "y_matu1b", "y_pin", "y_te1", "y_ude1"
    },
    {
        "k_128", "k_asi1", "k_eri1", "k_eye", "k_face", "k_ha", "k_hada1", "k_hada2", "k_hair1", "k_hair2",
        "k_hair2b", "k_hair3", "k_hair3b", "k_hair4", "k_hair4b", "k_hair5", "k_hair5b", "k_matu1", "k_matu1b",
        "k_te1", "k_ude1"
    },
    {
        "g_128", "g_asi1", "g_eye", "g_face", "g_ha", "g_hada1", "g_hada2", "g_hair1", "g_hair2", "g_hair2b",
        "g_hair3", "g_hair3b", "g_hband", "g_matu1", "g_matu1b", "g_te1", "g_ude1"
    },
    {
        "h_128", "h_asi1", "h_eye", "h_face", "h_ha", "h_hada1", "h_hada2", "h_hair1", "h_hair2", "h_hair2b",
        "h_hair3", "h_hair3b", "h_hair4", "h_hair4b", "h_matu1", "h_matu1b", "h_te1", "h_ude1"
    }
};

static GameCourtTex court_tex[] = {
    { "bg_sky", rwFILTERLINEAR, 0.0f },
    { "cou_00", rwFILTERLINEAR, 0.0f },
    { "cou_03", rwFILTERLINEARMIPLINEAR, -8.5f },
    { "cou_05", rwFILTERLINEAR, 0.0f },
    { "cou_051", rwFILTERLINEAR, 0.0f },
    { "cou_052", rwFILTERLINEAR, 0.0f },
    { "cou_053", rwFILTERLINEAR, 0.0f },
    { "cou_054", rwFILTERLINEAR, 0.0f },
    { "cou_055", rwFILTERLINEAR, 0.0f },
    { "cou_sha", rwFILTERLINEAR, 0.0f },
    { "enkin", rwFILTERLINEAR, 0.0f },
    { "hana", rwFILTERLINEAR, 0.0f },
    { "kabe", rwFILTERLINEAR, 0.0f },
    { "komono", rwFILTERLINEAR, 0.0f },
    { "sinpan", rwFILTERLINEAR, 0.0f },
    { "stand", rwFILTERLINEAR, 0.0f },
    { "hansya", rwFILTERLINEAR, 0.0f },
    { NULL, rwFILTERLINEAR, 0.0f }
};

static GameCourtDff court_dff[] = {
    { "cou00", rwBLENDSRCALPHA, rwBLENDINVSRCALPHA, 0, 0 },
    { "cou02", rwBLENDSRCALPHA, rwBLENDINVSRCALPHA, 0, 0 },
    { "cousha", rwBLENDSRCALPHA, rwBLENDINVSRCALPHA, 0, 0 },
    { "kabe1", rwBLENDSRCALPHA, rwBLENDINVSRCALPHA, 1, 1 },
    { "kabe2", rwBLENDSRCALPHA, rwBLENDINVSRCALPHA, 1, 1 },
    { "moji1", rwBLENDSRCALPHA, rwBLENDINVSRCALPHA, 0, 0 },
    { "moji2", rwBLENDSRCALPHA, rwBLENDINVSRCALPHA, 0, 0 },
    { "kabe3", rwBLENDSRCALPHA, rwBLENDINVSRCALPHA, 1, 1 },
    { "cou03", rwBLENDSRCALPHA, rwBLENDINVSRCALPHA, 1, 1 },
    { "cou13", rwBLENDSRCALPHA, rwBLENDINVSRCALPHA, 1, 1 },
    { "netline", rwBLENDSRCALPHA, rwBLENDINVSRCALPHA, 0, 1 },
    { "sinpan1", rwBLENDSRCALPHA, rwBLENDINVSRCALPHA, 1, 1 },
    { "sinpan2", rwBLENDSRCALPHA, rwBLENDINVSRCALPHA, 1, 1 },
    { "sinpan3", rwBLENDSRCALPHA, rwBLENDINVSRCALPHA, 1, 1 },
    { "ballboy", rwBLENDSRCALPHA, rwBLENDINVSRCALPHA, 1, 1 },
    { "ballboy2", rwBLENDSRCALPHA, rwBLENDINVSRCALPHA, 1, 1 },
    { "cou05", rwBLENDSRCALPHA, rwBLENDINVSRCALPHA, 1, 1 },
    { "cou15", rwBLENDSRCALPHA, rwBLENDINVSRCALPHA, 1, 1 },
    { "enkin1", rwBLENDSRCALPHA, rwBLENDINVSRCALPHA, 1, 1 },
    { "enkin2", rwBLENDSRCALPHA, rwBLENDINVSRCALPHA, 1, 1 },
    { "hana1", rwBLENDSRCALPHA, rwBLENDINVSRCALPHA, 1, 1 },
    { "net00", rwBLENDSRCALPHA, rwBLENDINVSRCALPHA, 1, 1 },
    { "net10", rwBLENDSRCALPHA, rwBLENDINVSRCALPHA, 1, 1 },
    { "komono1", rwBLENDSRCALPHA, rwBLENDINVSRCALPHA, 1, 1 },
    { "komono2", rwBLENDSRCALPHA, rwBLENDINVSRCALPHA, 1, 1 },
    { "cou09", rwBLENDSRCALPHA, rwBLENDINVSRCALPHA, 1, 0 },
    { "stand1", rwBLENDSRCALPHA, rwBLENDINVSRCALPHA, 1, 1 },
    { "stand2", rwBLENDSRCALPHA, rwBLENDINVSRCALPHA, 1, 1 },
    { "stand3", rwBLENDSRCALPHA, rwBLENDINVSRCALPHA, 1, 1 },
    { "light1", rwBLENDSRCALPHA, rwBLENDONE, 1, 1 },
    { "light01", rwBLENDSRCALPHA, rwBLENDONE, 1, 1 },
    { "light2", rwBLENDSRCALPHA, rwBLENDONE, 1, 1 },
    { "light02", rwBLENDSRCALPHA, rwBLENDONE, 1, 1 },
    { NULL }
};

// The lights on the players, one row for each court: the colours of chara_lgt[0] to [5], of which [0] is the ambient light,
// then the directions of [1] to [3]
static MagVec chara_lgt_tbl[13][9] = {
    {
        { 30.0f, 26.0f, 40.0f },
        { 183.0f, 176.0f, 86.0f },
        { 98.0f, 82.0f, 51.0f },
        { 76.0f, 62.0f, 50.0f },
        { 64.0f, 64.0f, 64.0f },
        { 209.0f, 209.0f, 209.0f },
        { -0.982408f, -0.069756f, 0.173226f },
        { -0.406734f, 0.0f, 0.913542f },
        { 0.984803f, 0.0f, -0.173645f }
    },
    {
        { 30.0f, 30.0f, 30.0f },
        { 255.0f, 255.0f, 255.0f },
        { 96.0f, 96.0f, 96.0f },
        { 62.0f, 36.0f, 0.0f },
        { 64.0f, 64.0f, 64.0f },
        { 209.0f, 209.0f, 209.0f },
        { 0.697965f, -0.694655f, -0.174019f },
        { -0.898792f, 0.0f, 0.438371f },
        { 0.0f, 0.999391f, 0.034899f }
    },
    {
        { 32.0f, 32.0f, 32.0f },
        { 255.0f, 255.0f, 255.0f },
        { 64.0f, 84.0f, 32.0f },
        { 255.0f, 255.0f, 255.0f },
        { 80.0f, 80.0f, 80.0f },
        { 209.0f, 209.0f, 209.0f },
        { -0.601406f, -0.743143f, 0.293325f },
        { 0.882404f, 0.469469f, 0.03082f },
        { -0.72855f, -0.642787f, -0.236721f }
    },
    {
        { 34.0f, 34.0f, 34.0f },
        { 235.0f, 235.0f, 231.0f },
        { 235.0f, 235.0f, 231.0f },
        { 40.0f, 40.0f, 40.0f },
        { 64.0f, 64.0f, 64.0f },
        { 209.0f, 209.0f, 209.0f },
        { -0.708412f, -0.694655f, -0.12491f },
        { 0.55885f, -0.829037f, 0.019517f },
        { -0.014194f, 0.999394f, -0.031879f }
    },
    {
        { 34.0f, 34.0f, 50.0f },
        { 221.0f, 221.0f, 221.0f },
        { 224.0f, 224.0f, 224.0f },
        { 44.0f, 38.0f, 16.0f },
        { 64.0f, 64.0f, 64.0f },
        { 209.0f, 209.0f, 209.0f },
        { -0.363476f, -0.92718f, 0.090624f },
        { 0.307324f, -0.951057f, -0.032299f },
        { -0.112591f, 0.587769f, 0.801121f }
    },
    {
        { 34.0f, 30.0f, 24.0f },
        { 255.0f, 255.0f, 255.0f },
        { 80.0f, 80.0f, 80.0f },
        { 44.0f, 34.0f, 6.0f },
        { 64.0f, 64.0f, 64.0f },
        { 209.0f, 209.0f, 209.0f },
        { -0.784984f, -0.587785f, 0.195719f },
        { 0.81092f, 0.207912f, -0.546972f },
        { 0.0f, 0.999391f, 0.034899f }
    },
    {
        { 34.0f, 28.0f, 26.0f },
        { 255.0f, 255.0f, 255.0f },
        { 80.0f, 80.0f, 78.0f },
        { 88.0f, 64.0f, 26.0f },
        { 64.0f, 64.0f, 64.0f },
        { 209.0f, 209.0f, 209.0f },
        { 0.5026f, -0.829037f, -0.245134f },
        { -0.863975f, 0.275637f, 0.42139f },
        { 0.0f, 0.999391f, 0.034899f }
    },
    {
        { 32.0f, 30.0f, 26.0f },
        { 255.0f, 255.0f, 255.0f },
        { 96.0f, 96.0f, 96.0f },
        { 46.0f, 72.0f, 16.0f },
        { 64.0f, 64.0f, 64.0f },
        { 209.0f, 209.0f, 209.0f },
        { -0.462379f, -0.694654f, 0.551045f },
        { 0.844589f, 0.34202f, -0.411934f },
        { 0.069587f, 0.866028f, -0.495134f }
    },
    {
        { 40.0f, 40.0f, 40.0f },
        { 255.0f, 255.0f, 255.0f },
        { 255.0f, 255.0f, 255.0f },
        { 58.0f, 70.0f, 162.0f },
        { 94.0f, 82.0f, 68.0f },
        { 209.0f, 209.0f, 209.0f },
        { 0.030579f, -0.898793f, 0.437302f },
        { 0.0f, -0.866025f, -0.500001f },
        { 0.0f, 0.999391f, 0.034899f }
    },
    {
        { 28.0f, 24.0f, 12.0f },
        { 255.0f, 255.0f, 255.0f },
        { 44.0f, 42.0f, 42.0f },
        { 40.0f, 60.0f, 22.0f },
        { 64.0f, 64.0f, 64.0f },
        { 209.0f, 209.0f, 209.0f },
        { -0.684132f, -0.694657f, 0.222289f },
        { 0.703064f, 0.529919f, -0.474222f },
        { 0.356272f, 0.927184f, -0.11576f }
    },
    {
        { 28.0f, 24.0f, 12.0f },
        { 255.0f, 255.0f, 255.0f },
        { 44.0f, 42.0f, 42.0f },
        { 40.0f, 60.0f, 22.0f },
        { 64.0f, 64.0f, 64.0f },
        { 209.0f, 209.0f, 209.0f },
        { -0.684132f, -0.694657f, 0.222289f },
        { 0.703064f, 0.529919f, -0.474222f },
        { 0.356272f, 0.927184f, -0.11576f }
    },
    {
        { 28.0f, 24.0f, 12.0f },
        { 255.0f, 255.0f, 255.0f },
        { 44.0f, 42.0f, 42.0f },
        { 40.0f, 60.0f, 22.0f },
        { 64.0f, 64.0f, 64.0f },
        { 209.0f, 209.0f, 209.0f },
        { -0.684132f, -0.694657f, 0.222289f },
        { 0.703064f, 0.529919f, -0.474222f },
        { 0.356272f, 0.927184f, -0.11576f }
    },
    {
        { 28.0f, 24.0f, 12.0f },
        { 255.0f, 255.0f, 255.0f },
        { 44.0f, 42.0f, 42.0f },
        { 40.0f, 60.0f, 22.0f },
        { 64.0f, 64.0f, 64.0f },
        { 209.0f, 209.0f, 209.0f },
        { -0.684132f, -0.694657f, 0.222289f },
        { 0.703064f, 0.529919f, -0.474222f },
        { 0.356272f, 0.927184f, -0.11576f }
    }
};

static MagVec chara_lgt_tbl_emt[13][9] = {
    {
        { 50.0f, 50.0f, 50.0f },
        { 255.0f, 243.0f, 223.0f },
        { 98.0f, 82.0f, 51.0f },
        { 76.0f, 62.0f, 50.0f },
        { 64.0f, 64.0f, 64.0f },
        { 209.0f, 209.0f, 209.0f },
        { -0.757362f, -0.406736f, 0.510848f },
        { 0.847101f, -0.207912f, -0.489074f },
        { 0.0f, -0.207912f, -0.978148f }
    },
    {
        { 48.0f, 48.0f, 48.0f },
        { 129.0f, 129.0f, 129.0f },
        { 129.0f, 129.0f, 129.0f },
        { 129.0f, 129.0f, 129.0f },
        { 96.0f, 96.0f, 96.0f },
        { 209.0f, 209.0f, 209.0f },
        { 0.033859f, -0.999383f, -0.008442f },
        { -0.275636f, 0.0f, 0.961259f },
        { 0.207405f, -0.069756f, -0.975766f }
    },
    {
        { 32.0f, 32.0f, 32.0f },
        { 129.0f, 129.0f, 129.0f },
        { 128.0f, 128.0f, 128.0f },
        { 129.0f, 129.0f, 129.0f },
        { 64.0f, 64.0f, 64.0f },
        { 209.0f, 209.0f, 209.0f },
        { 0.031369f, -0.999387f, -0.0153f },
        { -0.139178f, 1e-06f, 0.990259f },
        { -0.138833f, -0.069757f, -0.987854f }
    },
    {
        { 34.0f, 34.0f, 34.0f },
        { 127.0f, 127.0f, 127.0f },
        { 127.0f, 127.0f, 127.0f },
        { 128.0f, 128.0f, 128.0f },
        { 64.0f, 64.0f, 64.0f },
        { 209.0f, 209.0f, 209.0f },
        { 0.034366f, -0.999388f, 0.00606f },
        { -4e-06f, -0.275639f, 0.961258f },
        { -2.1e-05f, -0.275634f, -0.961266f }
    },
    {
        { 48.0f, 48.0f, 48.0f },
        { 129.0f, 129.0f, 129.0f },
        { 128.0f, 128.0f, 128.0f },
        { 128.0f, 128.0f, 128.0f },
        { 64.0f, 64.0f, 64.0f },
        { 209.0f, 209.0f, 209.0f },
        { 0.033864f, -0.999388f, -0.008443f },
        { 0.069084f, -0.139174f, -0.987855f },
        { 0.069075f, -0.139169f, 0.987828f }
    },
    {
        { 48.0f, 48.0f, 48.0f },
        { 129.0f, 129.0f, 129.0f },
        { 255.0f, 255.0f, 255.0f },
        { 255.0f, 255.0f, 255.0f },
        { 64.0f, 64.0f, 64.0f },
        { 209.0f, 209.0f, 209.0f },
        { 0.033864f, -0.999388f, -0.008443f },
        { 0.069084f, -0.139174f, -0.987855f },
        { 0.069075f, -0.139169f, 0.987828f }
    },
    {
        { 48.0f, 46.0f, 48.0f },
        { 129.0f, 129.0f, 129.0f },
        { 128.0f, 128.0f, 128.0f },
        { 128.0f, 128.0f, 128.0f },
        { 64.0f, 64.0f, 64.0f },
        { 209.0f, 209.0f, 209.0f },
        { -0.031366f, -0.999389f, 0.015299f },
        { 1e-06f, -0.207911f, 0.978146f },
        { 1e-06f, -0.20791f, -0.978148f }
    },
    {
        { 48.0f, 48.0f, 48.0f },
        { 129.0f, 129.0f, 129.0f },
        { 128.0f, 128.0f, 128.0f },
        { 128.0f, 128.0f, 128.0f },
        { 64.0f, 64.0f, 64.0f },
        { 209.0f, 209.0f, 209.0f },
        { 0.033864f, -0.999388f, -0.008443f },
        { 0.069084f, -0.139174f, -0.987855f },
        { 0.069075f, -0.139169f, 0.987828f }
    },
    {
        { 48.0f, 48.0f, 48.0f },
        { 129.0f, 129.0f, 129.0f },
        { 128.0f, 128.0f, 128.0f },
        { 128.0f, 128.0f, 128.0f },
        { 64.0f, 64.0f, 64.0f },
        { 209.0f, 209.0f, 209.0f },
        { 0.033864f, -0.999388f, -0.008443f },
        { 0.069084f, -0.139174f, -0.987855f },
        { 0.069075f, -0.139169f, 0.987828f }
    },
    {
        { 48.0f, 48.0f, 48.0f },
        { 129.0f, 129.0f, 129.0f },
        { 128.0f, 128.0f, 128.0f },
        { 128.0f, 128.0f, 128.0f },
        { 64.0f, 64.0f, 64.0f },
        { 209.0f, 209.0f, 209.0f },
        { 0.033864f, -0.999388f, -0.008443f },
        { 0.069084f, -0.139174f, -0.987855f },
        { 0.069075f, -0.139169f, 0.987828f }
    },
    {
        { 48.0f, 48.0f, 48.0f },
        { 129.0f, 129.0f, 129.0f },
        { 128.0f, 128.0f, 128.0f },
        { 128.0f, 128.0f, 128.0f },
        { 64.0f, 64.0f, 64.0f },
        { 209.0f, 209.0f, 209.0f },
        { 0.033864f, -0.999388f, -0.008443f },
        { 0.069084f, -0.139174f, -0.987855f },
        { 0.069075f, -0.139169f, 0.987828f }
    },
    {
        { 48.0f, 48.0f, 48.0f },
        { 129.0f, 129.0f, 129.0f },
        { 128.0f, 128.0f, 128.0f },
        { 128.0f, 128.0f, 128.0f },
        { 64.0f, 64.0f, 64.0f },
        { 209.0f, 209.0f, 209.0f },
        { 0.033864f, -0.999388f, -0.008443f },
        { 0.069084f, -0.139174f, -0.987855f },
        { 0.069075f, -0.139169f, 0.987828f }
    },
    {
        { 48.0f, 48.0f, 48.0f },
        { 129.0f, 129.0f, 129.0f },
        { 128.0f, 128.0f, 128.0f },
        { 128.0f, 128.0f, 128.0f },
        { 64.0f, 64.0f, 64.0f },
        { 209.0f, 209.0f, 209.0f },
        { 0.033864f, -0.999388f, -0.008443f },
        { 0.069084f, -0.139174f, -0.987855f },
        { 0.069075f, -0.139169f, 0.987828f }
    }
};

static MagVec chara_lgt_tbl_doubles[13][9] = {
    {
        { 62.0f, 54.0f, 64.0f },
        { 225.0f, 211.0f, 134.0f },
        { 98.0f, 82.0f, 51.0f },
        { 76.0f, 62.0f, 50.0f },
        { 64.0f, 64.0f, 64.0f },
        { 209.0f, 209.0f, 209.0f },
        { -0.975223f, -0.139173f, 0.171959f },
        { -0.406734f, 0.0f, 0.913542f },
        { 0.984803f, 0.0f, -0.173645f }
    },
    {
        { 46.0f, 46.0f, 46.0f },
        { 255.0f, 255.0f, 255.0f },
        { 102.0f, 102.0f, 102.0f },
        { 62.0f, 36.0f, 0.0f },
        { 64.0f, 64.0f, 64.0f },
        { 209.0f, 209.0f, 209.0f },
        { 0.697965f, -0.694655f, -0.174019f },
        { -0.898792f, 0.0f, 0.438371f },
        { 0.0f, 0.999391f, 0.034899f }
    },
    {
        { 42.0f, 42.0f, 42.0f },
        { 255.0f, 255.0f, 255.0f },
        { 64.0f, 84.0f, 32.0f },
        { 255.0f, 255.0f, 255.0f },
        { 80.0f, 80.0f, 80.0f },
        { 209.0f, 209.0f, 209.0f },
        { -0.601406f, -0.743143f, 0.293325f },
        { 0.882404f, 0.469469f, 0.03082f },
        { -0.72855f, -0.642787f, -0.236721f }
    },
    {
        { 42.0f, 42.0f, 42.0f },
        { 235.0f, 235.0f, 231.0f },
        { 235.0f, 235.0f, 231.0f },
        { 62.0f, 62.0f, 66.0f },
        { 64.0f, 64.0f, 64.0f },
        { 209.0f, 209.0f, 209.0f },
        { -0.708412f, -0.694655f, -0.12491f },
        { 0.55885f, -0.829037f, 0.019517f },
        { -0.014194f, 0.999394f, -0.031879f }
    },
    {
        { 58.0f, 58.0f, 60.0f },
        { 255.0f, 255.0f, 255.0f },
        { 255.0f, 255.0f, 255.0f },
        { 44.0f, 38.0f, 16.0f },
        { 64.0f, 64.0f, 64.0f },
        { 209.0f, 209.0f, 209.0f },
        { -0.363476f, -0.92718f, 0.090624f },
        { 0.307324f, -0.951057f, -0.032299f },
        { -0.112591f, 0.587769f, 0.801121f }
    },
    {
        { 62.0f, 66.0f, 56.0f },
        { 255.0f, 255.0f, 255.0f },
        { 80.0f, 80.0f, 80.0f },
        { 44.0f, 34.0f, 6.0f },
        { 64.0f, 64.0f, 64.0f },
        { 209.0f, 209.0f, 209.0f },
        { -0.784984f, -0.587785f, 0.195719f },
        { 0.972782f, 0.207912f, -0.102241f },
        { 0.0f, 0.999391f, 0.034899f }
    },
    {
        { 66.0f, 64.0f, 62.0f },
        { 255.0f, 255.0f, 255.0f },
        { 80.0f, 80.0f, 78.0f },
        { 88.0f, 64.0f, 26.0f },
        { 64.0f, 64.0f, 64.0f },
        { 209.0f, 209.0f, 209.0f },
        { 0.601411f, -0.743144f, -0.293327f },
        { -0.863975f, 0.275637f, 0.42139f },
        { 0.0f, 0.999391f, 0.034899f }
    },
    {
        { 58.0f, 56.0f, 56.0f },
        { 255.0f, 255.0f, 255.0f },
        { 96.0f, 96.0f, 96.0f },
        { 46.0f, 72.0f, 16.0f },
        { 64.0f, 64.0f, 64.0f },
        { 209.0f, 209.0f, 209.0f },
        { -0.66341f, -0.642784f, 0.383022f },
        { 0.822856f, 0.529919f, -0.205161f },
        { 0.069587f, 0.866028f, -0.495134f }
    },
    {
        { 40.0f, 40.0f, 40.0f },
        { 255.0f, 255.0f, 255.0f },
        { 255.0f, 255.0f, 255.0f },
        { 58.0f, 70.0f, 162.0f },
        { 94.0f, 82.0f, 68.0f },
        { 209.0f, 209.0f, 209.0f },
        { 0.030579f, -0.898793f, 0.437302f },
        { 0.0f, -0.866025f, -0.500001f },
        { 0.0f, 0.999391f, 0.034899f }
    },
    {
        { 50.0f, 50.0f, 50.0f },
        { 255.0f, 255.0f, 255.0f },
        { 76.0f, 70.0f, 70.0f },
        { 40.0f, 60.0f, 22.0f },
        { 64.0f, 64.0f, 64.0f },
        { 209.0f, 209.0f, 209.0f },
        { -0.684132f, -0.694657f, 0.222289f },
        { 0.76942f, 0.587785f, -0.249999f },
        { 0.356272f, 0.927184f, -0.11576f }
    },
    {
        { 50.0f, 50.0f, 50.0f },
        { 255.0f, 255.0f, 255.0f },
        { 76.0f, 70.0f, 70.0f },
        { 40.0f, 60.0f, 22.0f },
        { 64.0f, 64.0f, 64.0f },
        { 209.0f, 209.0f, 209.0f },
        { -0.684132f, -0.694657f, 0.222289f },
        { 0.76942f, 0.587785f, -0.249999f },
        { 0.356272f, 0.927184f, -0.11576f }
    },
    {
        { 50.0f, 50.0f, 50.0f },
        { 255.0f, 255.0f, 255.0f },
        { 76.0f, 70.0f, 70.0f },
        { 40.0f, 60.0f, 22.0f },
        { 64.0f, 64.0f, 64.0f },
        { 209.0f, 209.0f, 209.0f },
        { -0.684132f, -0.694657f, 0.222289f },
        { 0.76942f, 0.587785f, -0.249999f },
        { 0.356272f, 0.927184f, -0.11576f }
    },
    {
        { 50.0f, 50.0f, 50.0f },
        { 255.0f, 255.0f, 255.0f },
        { 76.0f, 70.0f, 70.0f },
        { 40.0f, 60.0f, 22.0f },
        { 64.0f, 64.0f, 64.0f },
        { 209.0f, 209.0f, 209.0f },
        { -0.684132f, -0.694657f, 0.222289f },
        { 0.76942f, 0.587785f, -0.249999f },
        { 0.356272f, 0.927184f, -0.11576f }
    }
};

static MagVec chara_lgt_tbl_emt_doubles[13][9] = {
    {
        { 22.0f, 22.0f, 22.0f },
        { 255.0f, 224.0f, 126.0f },
        { 255.0f, 224.0f, 123.0f },
        { 86.0f, 62.0f, 94.0f },
        { 48.0f, 48.0f, 48.0f },
        { 209.0f, 209.0f, 209.0f },
        { -0.604021f, -0.342019f, 0.719845f },
        { -0.698324f, -0.342019f, -0.628772f },
        { 0.984803f, 0.0f, -0.173645f }
    },
    {
        { 24.0f, 24.0f, 24.0f },
        { 227.0f, 227.0f, 227.0f },
        { 229.0f, 227.0f, 225.0f },
        { 82.0f, 68.0f, 44.0f },
        { 64.0f, 64.0f, 64.0f },
        { 209.0f, 209.0f, 209.0f },
        { -3e-06f, -0.743141f, 0.669122f },
        { 0.053435f, -0.642784f, -0.764173f },
        { -0.034705f, 0.999391f, 0.003648f }
    },
    {
        { 24.0f, 24.0f, 24.0f },
        { 255.0f, 255.0f, 255.0f },
        { 255.0f, 255.0f, 255.0f },
        { 67.0f, 65.0f, 68.0f },
        { 58.0f, 58.0f, 58.0f },
        { 209.0f, 209.0f, 209.0f },
        { -0.29258f, -0.694657f, 0.657144f },
        { -0.359118f, -0.469468f, -0.806609f },
        { 0.784983f, 0.587786f, -0.195717f }
    },
    {
        { 22.0f, 20.0f, 20.0f },
        { 233.0f, 233.0f, 233.0f },
        { 233.0f, 233.0f, 233.0f },
        { 70.0f, 70.0f, 70.0f },
        { 64.0f, 64.0f, 64.0f },
        { 209.0f, 209.0f, 209.0f },
        { -0.428708f, -0.587783f, 0.686085f },
        { 0.359636f, -0.642788f, -0.676372f },
        { -0.014194f, 0.999394f, -0.031879f }
    },
    {
        { 22.0f, 20.0f, 20.0f },
        { 233.0f, 233.0f, 233.0f },
        { 233.0f, 233.0f, 233.0f },
        { 70.0f, 70.0f, 70.0f },
        { 64.0f, 64.0f, 64.0f },
        { 209.0f, 209.0f, 209.0f },
        { -0.428708f, -0.587783f, 0.686085f },
        { 0.359636f, -0.642788f, -0.676372f },
        { -0.014194f, 0.999394f, -0.031879f }
    },
    {
        { 36.0f, 36.0f, 36.0f },
        { 233.0f, 233.0f, 233.0f },
        { 233.0f, 233.0f, 233.0f },
        { 78.0f, 78.0f, 78.0f },
        { 64.0f, 64.0f, 64.0f },
        { 209.0f, 209.0f, 209.0f },
        { -0.587215f, -0.406737f, -0.699814f },
        { -0.484104f, -0.406734f, 0.774727f },
        { 0.912989f, 0.406738f, -0.031882f }
    },
    {
        { 24.0f, 24.0f, 24.0f },
        { 255.0f, 255.0f, 255.0f },
        { 255.0f, 255.0f, 255.0f },
        { 88.0f, 80.0f, 74.0f },
        { 64.0f, 64.0f, 64.0f },
        { 209.0f, 209.0f, 209.0f },
        { 0.056434f, -0.587784f, 0.807045f },
        { 0.233751f, -0.529917f, -0.815192f },
        { 0.034709f, 0.99939f, -0.003648f }
    },
    {
        { 20.0f, 20.0f, 20.0f },
        { 255.0f, 255.0f, 255.0f },
        { 255.0f, 255.0f, 255.0f },
        { 72.0f, 80.0f, 66.0f },
        { 64.0f, 64.0f, 64.0f },
        { 209.0f, 209.0f, 209.0f },
        { 2e-06f, -0.529916f, 0.848044f },
        { 0.176319f, -0.529918f, -0.829515f },
        { -0.033864f, 0.999392f, -0.008443f }
    },
    {
        { 22.0f, 20.0f, 20.0f },
        { 233.0f, 233.0f, 233.0f },
        { 233.0f, 233.0f, 233.0f },
        { 70.0f, 70.0f, 70.0f },
        { 64.0f, 64.0f, 64.0f },
        { 209.0f, 209.0f, 209.0f },
        { -0.428708f, -0.587783f, 0.686085f },
        { 0.359636f, -0.642788f, -0.676372f },
        { -0.014194f, 0.999394f, -0.031879f }
    },
    {
        { 24.0f, 24.0f, 24.0f },
        { 255.0f, 255.0f, 255.0f },
        { 255.0f, 255.0f, 255.0f },
        { 67.0f, 65.0f, 68.0f },
        { 58.0f, 58.0f, 58.0f },
        { 209.0f, 209.0f, 209.0f },
        { -0.29258f, -0.694657f, 0.657144f },
        { -0.359118f, -0.469468f, -0.806609f },
        { 0.784983f, 0.587786f, -0.195717f }
    },
    {
        { 24.0f, 24.0f, 24.0f },
        { 255.0f, 255.0f, 255.0f },
        { 255.0f, 255.0f, 255.0f },
        { 67.0f, 65.0f, 68.0f },
        { 58.0f, 58.0f, 58.0f },
        { 209.0f, 209.0f, 209.0f },
        { -0.29258f, -0.694657f, 0.657144f },
        { -0.359118f, -0.469468f, -0.806609f },
        { 0.784983f, 0.587786f, -0.195717f }
    },
    {
        { 24.0f, 24.0f, 24.0f },
        { 255.0f, 255.0f, 255.0f },
        { 255.0f, 255.0f, 255.0f },
        { 67.0f, 65.0f, 68.0f },
        { 58.0f, 58.0f, 58.0f },
        { 209.0f, 209.0f, 209.0f },
        { -0.29258f, -0.694657f, 0.657144f },
        { -0.359118f, -0.469468f, -0.806609f },
        { 0.784983f, 0.587786f, -0.195717f }
    },
    {
        { 24.0f, 24.0f, 24.0f },
        { 255.0f, 255.0f, 255.0f },
        { 255.0f, 255.0f, 255.0f },
        { 67.0f, 65.0f, 68.0f },
        { 58.0f, 58.0f, 58.0f },
        { 209.0f, 209.0f, 209.0f },
        { -0.29258f, -0.694657f, 0.657144f },
        { -0.359118f, -0.469468f, -0.806609f },
        { 0.784983f, 0.587786f, -0.195717f }
    }
};

/*
================
game_SetArcadeEnemy
================
*/
void game_SetArcadeEnemy(Game *game)
{
    int i;

    i = game->plyr[0].save.face;
    if (i < 0 || i >= 16) {
        game->plyr[1].chara_no = 63;
        return;
    }
    game->plyr[1].chara_no = 5;
    game->cort.type = 2;
}

/*
================
game_GetWearTbl
================
*/
char **game_GetWearTbl(int sex)
{
    return wear_tbl[sex];
}

/*
================
game_GetRacketTbl
================
*/
char **game_GetRacketTbl(void)
{
    return racket_tbl;
}

/*
================
game_IsWear

Returns TRUE if name is a piece of clothing for that face's sex. The first letter of name doesn't count
================
*/
BOOL game_IsWear(int face, char *name)
{
    int sex;
    int j;
    char **wt;
    char str[16];

    sex = !PLYR_IsMaleFace(face);
    wt = game_GetWearTbl(sex);
    strcpy(str, name);
    str[0] = "ad"[sex];

    for (j = 0;; j++) {
        if (!wt[j]) {
            break;
        }
        if (!strcmp(str, wt[j])) {
            return TRUE;
        }
    }
    return FALSE;
}

/*
================
game_GetCharaTexTbl
================
*/
char **game_GetCharaTexTbl(int chara_no)
{
    return chara_tex_tbl[chara_no];
}

/*
================
game_GetCourtTexTbl
================
*/
GameCourtTex *game_GetCourtTexTbl(Game *game)
{
    return court_tex;
}

/*
================
game_GetCourtDffTbl
================
*/
GameCourtDff *game_GetCourtDffTbl(Game *game)
{
    return court_dff;
}

/*
================
game_GetCharaLightTbl

Returns the court's lights for the players. In phase 33 they are different while camera 4 is close to
the player rply_plyr_no
================
*/
MagVec *game_GetCharaLightTbl(Game *game)
{
    int court;
    MagVec p;
    float d;

    p = game->plyr[game->rply_plyr_no].p;
    p.y += 1.75f;
    d = Magvec_GetDistance(&game->calg[4].cam->p, &p);
    court = game->cort.type;
    if (game->phase == 33 && d < 7.5f) {
        if (game->is_singles) {
            return chara_lgt_tbl_emt[court];
        } else {
            return chara_lgt_tbl_emt_doubles[court];
        }
    } else if (game->is_singles) {
        return chara_lgt_tbl[court];
    } else {
        return chara_lgt_tbl_doubles[court];
    }
}
