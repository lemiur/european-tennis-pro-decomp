// game_emt.c -- emotions: what the players do between two points, and whom the camera shows
//
// After a point each player gets an animation (emotion_anm_no). game_PhaseEmotion shows one of them, rply_plyr_no, with the
// camera that belongs to their animation. In four animations they play with the ball.

#include "common.h"

int emtidx = 0;    // not used

// the animations: number; occasions; camera (game_calg_tbl, game_cam.c); the frame at which it stops; and for each of the 16
// faces, whether they do it. The occasions are bits: 1 won by one's own shot, 2 won by the opponent's error, 4 lost by one's
// own error, 8 lost by the opponent's shot. Every face has at least one for each
static int emotion_anm_tbl[][20] = {
    { 246, 1, 70, 60, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 247, 1, 71, 60, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 248, 1, 72, 55, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 249, 3, 73, 120, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1 },
    { 250, 1, 74, 70, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 251, 1, 76, 65, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1 },
    { 252, 3, 77, 90, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 253, 12, 78, 90, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1 },
    { 254, 12, 79, 90, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1 },
    { 255, 12, 80, 90, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 },
    { 256, 1, 81, 65, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0 },
    { 257, 4, 82, 60, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 },
    { 258, 4, 83, 120, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1 },
    { 259, 12, 84, 80, 0, 0, 0, 0, 0, 1, 0, 1, 1, 1, 1, 1, 1, 1, 0, 1 },
    { 261, 6, 85, 90, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 },
    { 262, 6, 86, 80, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 },
    { 263, 4, 87, 90, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 },
    { 264, 8, 88, 80, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 265, 7, 89, 90, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 },
    { 266, 6, 90, 90, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 },
    { 268, 6, 91, 100, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 },
    { 269, 6, 92, 90, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 },
    { 270, 5, 93, 90, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 0, 1, 1, 0, 1 },
    { 271, 4, 94, 100, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1 },
    { 272, 6, 95, 75, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 },
    { 273, 4, 96, 90, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1 },
    { 274, 4, 97, 120, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 },
    { 280, 1, 98, 80, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1 },
    { 281, 1, 99, 90, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0 },
    { 314, 1, 100, 115, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 1 },
    { 315, 1, 101, 128, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 0, 1 },
    { 316, 1, 102, 90, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1, 0, 0, 1, 1 },
    { 317, 1, 103, 145, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 0, 1 },
    { 318, 1, 104, 120, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 0, 1, 1 },
    { 275, 0, 105, 90, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 },
    { 276, 0, 106, 90, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 },
    { 277, 0, 107, 30, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 },
    { -1, -1 }
};

// by face, at the end of the match: the winner's and the loser's animation
static int match_end_anm[][2] = {
    { 280, 253 },
    { 250, 254 },
    { 246, 253 },
    { 251, 255 },
    { 251, 259 },
    { 280, 253 },
    { 246, 255 },
    { 252, 254 },
    { 280, 255 },
    { 280, 254 },
    { 315, 259 },
    { 316, 253 },
    { 280, 249 },
    { 280, 253 },
    { 316, 255 },
    { 280, 253 },
    { 246, 253 }
};

// where the ball is in the animations 269, 268, 262 and 261, by frame, seen from the player. They are right-handed, at the
// near end, and (guess) 2.292 high as they are drawn, which is 1.15 times save.height
static MagVec ptbl200[] = {
    { 0.605f, 0.11f, -9.1445f },
    { 0.605f, 1.77f, -9.1445f },
    { 0.605f, 1.62f, -9.1445f },
    { 0.605f, 1.615f, -9.1445f },
    { 0.605f, 1.895f, -9.1445f },
    { 0.605f, 2.02f, -9.1445f },
    { 0.605f, 2.02f, -9.1445f },
    { 0.605f, 2.335f, -9.1445f },
    { 0.605f, 1.635f, -8.8095f },
    { 0.605f, 1.56f, -8.2996f },
    { 0.605f, 1.32f, -7.9497f },
    { 0.605f, 1.405f, -7.8397f },
    { 0.605f, 1.43f, -7.2447f },
    { 0.605f, 1.625f, -6.6547f },
    { 0.605f, 1.775f, -6.1098f },
    { 0.605f, 1.515f, -5.7498f },
    { 0.605f, 0.91f, -5.0898f },
    { 0.605f, 0.585f, -4.6798f },
    { 0.605f, 0.375f, -4.2499f },
    { 0.605f, 0.25f, -3.8899f },
    { 0.605f, 0.79f, -3.4449f },
    { 0.605f, 0.93f, -3.2749f },
    { 0.605f, 1.085f, -3.0749f },
    { 0.605f, 1.545f, -2.9099f },
    { 0.605f, 1.55f, -2.7849f },
    { 0.605f, 1.59f, -2.6249f },
    { 0.605f, 1.64f, -2.4349f },
    { 0.605f, 1.68f, -2.2149f },
    { 0.605f, 1.69f, -2.0049f },
    { 0.605f, 1.675f, -1.7798f },
    { 0.605f, 1.65f, -1.5698f },
    { 0.605f, 1.595f, -1.3648f },
    { 0.605f, 1.52f, -1.1548f },
    { 0.65f, 1.435f, -0.9398f },
    { 0.65f, 1.41f, -0.9048f },
    { 0.585f, 1.27f, -0.8948f },
    { 0.54f, 1.05f, -0.8498f },
    { 0.475f, 0.805f, -0.8348f },
    { 0.405f, 0.485f, -0.8048f },
    { 0.335f, 0.17f, -0.7698f },
    { 0.29f, 0.045f, -0.7348f },
    { 0.27f, 0.17f, -0.7048f },
    { 0.235f, 0.325f, -0.6698f },
    { 0.205f, 0.545f, -0.6198f },
    { 0.18f, 0.76f, -0.5748f },
    { 0.14f, 0.91f, -0.5348f },
    { 0.12f, 1.07f, -0.4798f },
    { 0.075f, 1.17f, -0.4248f },
    { 0.115f, 1.19f, -0.4548f },
    { 0.155f, 1.215f, -0.4698f },
    { 0.175f, 1.25f, -0.4648f },
    { 0.175f, 1.25f, -0.4498f },
    { 0.18f, 1.22f, -0.4648f },
    { 0.18f, 1.2f, -0.4698f },
    { 0.175f, 1.18f, -0.4848f },
    { 0.165f, 1.155f, -0.5048f },
    { 0.155f, 1.115f, -0.5248f },
    { 0.15f, 1.1f, -0.5298f },
    { 0.13f, 1.065f, -0.5298f },
    { 0.12f, 1.045f, -0.5298f },
    { 0.12f, 0.995f, -0.5348f },
    { 0.11f, 0.975f, -0.5298f },
    { 0.1f, 0.955f, -0.5298f },
    { 0.085f, 0.945f, -0.5398f },
    { 0.07f, 0.93f, -0.5548f },
    { 0.075f, 0.92f, -0.5748f },
    { 0.075f, 0.915f, -0.5698f },
    { 0.08f, 0.915f, -0.5898f },
    { 0.085f, 0.915f, -0.6098f },
    { 0.095f, 0.915f, -0.6248f },
    { 0.11f, 0.915f, -0.6498f },
    { 0.145f, 0.915f, -0.6698f },
    { 0.155f, 0.94f, -0.6848f },
    { 0.185f, 0.94f, -0.7098f },
    { 0.205f, 0.945f, -0.7498f },
    { 0.2f, 0.965f, -0.7898f },
    { 0.195f, 0.99f, -0.8248f },
    { 0.205f, 1.015f, -0.8448f },
    { 0.215f, 1.04f, -0.8648f },
    { 0.21f, 1.07f, -0.8698f },
    { 0.2f, 1.105f, -0.8748f },
    { 0.215f, 1.125f, -0.9148f },
    { 0.215f, 1.14f, -0.9248f },
    { 0.215f, 1.16f, -0.9348f },
    { 0.215f, 1.17f, -0.9398f },
    { 0.21f, 1.19f, -0.9398f },
    { 0.21f, 1.2f, -0.9398f },
    { 0.21f, 1.205f, -0.9398f },
    { 0.21f, 1.215f, -0.9398f },
    { 0.21f, 1.22f, -0.9398f },
    { 0.21f, 1.23f, -0.9398f },
    { 0.21f, 1.23f, -0.9398f },
    { 0.21f, 1.23f, -0.9398f },
    { 0.21f, 1.23f, -0.9398f },
    { 0.21f, 1.23f, -0.9398f },
    { 0.21f, 1.23f, -0.9398f },
    { 0.2f, 1.23f, -0.9398f },
    { 0.2f, 1.23f, -0.9398f },
    { 0.2f, 1.23f, -0.9398f },
    { 0.2f, 1.23f, -0.9398f }
};
static MagVec ptbl199[] = {
    { 0.0f, 0.0f, 0.0f },
    { 0.19f, 1.42f, -0.74f },
    { 0.19f, 1.485f, -0.755f },
    { 0.195f, 1.58f, -0.775f },
    { 0.195f, 1.63f, -0.805f },
    { 0.19f, 1.675f, -0.85f },
    { 0.19f, 1.715f, -0.895f },
    { 0.195f, 1.76f, -0.915f },
    { 0.195f, 1.805f, -0.94f },
    { 0.2f, 1.85f, -0.975f },
    { 0.205f, 1.87f, -1.02f },
    { 0.21f, 1.89f, -1.08f },
    { 0.21f, 1.9f, -1.145f },
    { 0.215f, 1.92f, -1.19f },
    { 0.225f, 1.925f, -1.22f },
    { 0.235f, 1.86f, -1.26f },
    { 0.245f, 1.8f, -1.27f },
    { 0.245f, 1.71f, -1.305f },
    { 0.25f, 1.635f, -1.325f },
    { 0.26f, 1.55f, -1.345f },
    { 0.27f, 1.47f, -1.37f },
    { 0.275f, 1.57f, -1.445f },
    { 0.28f, 1.665f, -1.465f },
    { 0.285f, 1.725f, -1.485f },
    { 0.29f, 1.79f, -1.51f },
    { 0.29f, 1.84f, -1.53f },
    { 0.29f, 1.895f, -1.555f },
    { 0.29f, 1.915f, -1.59f },
    { 0.285f, 1.92f, -1.65f },
    { 0.285f, 1.93f, -1.69f },
    { 0.285f, 1.905f, -1.72f },
    { 0.28f, 1.875f, -1.78f },
    { 0.28f, 1.81f, -1.8f },
    { 0.28f, 1.735f, -1.84f },
    { 0.28f, 1.66f, -1.885f },
    { 0.275f, 1.585f, -1.925f },
    { 0.26f, 1.51f, -1.955f },
    { 0.255f, 1.43f, -1.975f },
    { 0.25f, 1.51f, -2.015f },
    { 0.245f, 1.58f, -2.065f },
    { 0.24f, 1.65f, -2.09f },
    { 0.24f, 1.7f, -2.125f },
    { 0.24f, 1.79f, -2.14f },
    { 0.24f, 1.84f, -2.17f },
    { 0.24f, 1.865f, -2.215f },
    { 0.24f, 1.89f, -2.255f },
    { 0.24f, 1.905f, -2.285f },
    { 0.235f, 1.865f, -2.325f },
    { 0.24f, 1.75f, -2.36f },
    { 0.24f, 1.665f, -2.375f },
    { 0.24f, 1.58f, -2.43f },
    { 0.245f, 1.485f, -2.495f },
    { 0.25f, 1.42f, -2.54f },
    { 0.255f, 1.32f, -2.56f },
    { 0.255f, 1.36f, -2.61f },
    { 0.25f, 1.505f, -2.665f },
    { 0.24f, 1.62f, -2.73f },
    { 0.24f, 1.68f, -2.79f },
    { 0.245f, 1.74f, -2.83f },
    { 0.24f, 1.785f, -2.875f },
    { 0.225f, 1.83f, -2.925f },
    { 0.22f, 1.865f, -2.985f },
    { 0.21f, 1.89f, -3.025f },
    { 0.2f, 1.91f, -3.06f },
    { 0.19f, 1.88f, -3.105f },
    { 0.185f, 1.835f, -3.115f },
    { 0.175f, 1.79f, -3.185f },
    { 0.17f, 1.745f, -3.255f },
    { 0.17f, 1.7f, -3.315f },
    { 0.17f, 1.665f, -3.34f },
    { 0.165f, 1.62f, -3.39f },
    { 0.165f, 1.56f, -3.42f },
    { 0.165f, 1.5f, -3.46f },
    { 0.16f, 1.385f, -3.51f },
    { 0.14f, 1.475f, -3.55f },
    { 0.13f, 1.53f, -3.6f },
    { 0.145f, 1.57f, -3.665f },
    { 0.145f, 1.615f, -3.71f },
    { 0.15f, 1.66f, -3.75f },
    { 0.155f, 1.7f, -3.795f },
    { 0.16f, 1.745f, -3.86f },
    { 0.16f, 1.785f, -3.9199f },
    { 0.175f, 1.8f, -4.0299f },
    { 0.18f, 1.78f, -4.0999f },
    { 0.19f, 1.72f, -4.1549f },
    { 0.205f, 1.685f, -4.2049f },
    { 0.22f, 1.635f, -4.2849f },
    { 0.225f, 1.58f, -4.3349f },
    { 0.235f, 1.53f, -4.3699f },
    { 0.25f, 1.485f, -4.4299f },
    { 0.26f, 1.42f, -4.4949f },
    { 0.255f, 1.53f, -4.5449f },
    { 0.245f, 1.635f, -4.5999f },
    { 0.225f, 1.665f, -4.6299f },
    { 0.205f, 1.695f, -4.6399f },
    { 0.18f, 1.735f, -4.6949f },
    { 0.14f, 1.765f, -4.7148f },
    { 0.11f, 1.77f, -4.7398f },
    { 0.085f, 1.725f, -4.7748f },
    { 0.055f, 1.665f, -4.8098f },
    { 0.03f, 1.595f, -4.8548f },
    { -0.005f, 1.54f, -4.8948f },
    { -0.02f, 1.495f, -4.9148f },
    { -0.045f, 1.39f, -4.9449f },
    { -0.08f, 1.3f, -4.9799f },
    { -0.115f, 1.355f, -4.9849f }
};
static MagVec ptbl193[] = {
    { 0.77f, 0.045f, -1.045f },
    { 0.605f, 0.11f, -0.36f },
    { 0.605f, 0.175f, -0.31f },
    { 0.605f, 0.23f, -0.28f },
    { 0.615f, 0.28f, -0.245f },
    { 0.61f, 0.345f, -0.22f },
    { 0.615f, 0.41f, -0.19f },
    { 0.625f, 0.54f, -0.145f },
    { 0.63f, 0.63f, -0.115f },
    { 0.625f, 0.71f, -0.085f },
    { 0.625f, 0.765f, -0.065f },
    { 0.625f, 0.8f, -0.05f },
    { 0.635f, 0.635f, -0.14f },
    { 0.645f, 0.43f, -0.245f },
    { 0.665f, 0.26f, -0.325f },
    { 0.67f, 0.19f, -0.37f },
    { 0.655f, 0.04f, -0.45f },
    { 0.66f, 0.145f, -0.545f },
    { 0.67f, 0.19f, -0.595f },
    { 0.675f, 0.26f, -0.685f },
    { 0.68f, 0.325f, -0.74f },
    { 0.68f, 0.465f, -0.84f },
    { 0.69f, 0.57f, -0.955f },
    { 0.69f, 0.7f, -1.035f },
    { 0.7f, 0.785f, -1.13f },
    { 0.71f, 0.835f, -1.19f },
    { 0.705f, 0.85f, -1.26f },
    { 0.715f, 0.725f, -1.265f },
    { 0.71f, 0.595f, -1.27f },
    { 0.7f, 0.475f, -1.275f },
    { 0.695f, 0.39f, -1.28f },
    { 0.685f, 0.28f, -1.295f },
    { 0.665f, 0.155f, -1.31f },
    { 0.64f, 0.055f, -1.315f },
    { 0.67f, 0.18f, -1.3f },
    { 0.685f, 0.295f, -1.3f },
    { 0.705f, 0.425f, -1.295f },
    { 0.72f, 0.535f, -1.285f },
    { 0.74f, 0.65f, -1.275f },
    { 0.755f, 0.75f, -1.27f },
    { 0.77f, 0.81f, -1.275f },
    { 0.75f, 0.675f, -1.375f },
    { 0.725f, 0.555f, -1.5f },
    { 0.71f, 0.44f, -1.59f },
    { 0.685f, 0.325f, -1.655f },
    { 0.67f, 0.22f, -1.725f },
    { 0.645f, 0.125f, -1.795f },
    { 0.62f, 0.06f, -1.855f },
    { 0.62f, 0.125f, -1.905f },
    { 0.625f, 0.225f, -1.98f },
    { 0.64f, 0.33f, -2.07f },
    { 0.66f, 0.455f, -2.17f },
    { 0.695f, 0.585f, -2.295f },
    { 0.73f, 0.7f, -2.35f },
    { 0.775f, 0.815f, -2.505f },
    { 0.81f, 0.8f, -2.5f },
    { 0.78f, 0.685f, -2.51f },
    { 0.75f, 0.49f, -2.49f },
    { 0.72f, 0.33f, -2.48f },
    { 0.695f, 0.18f, -2.48f },
    { 0.66f, 0.055f, -2.505f },
    { 0.67f, 0.12f, -2.51f },
    { 0.68f, 0.255f, -2.5f },
    { 0.68f, 0.35f, -2.5f },
    { 0.685f, 0.445f, -2.5f },
    { 0.69f, 0.53f, -2.49f },
    { 0.705f, 0.595f, -2.49f },
    { 0.72f, 0.67f, -2.5f },
    { 0.725f, 0.695f, -2.495f },
    { 0.755f, 0.75f, -2.485f },
    { 0.775f, 0.78f, -2.485f },
    { 0.81f, 0.705f, -2.665f },
    { 0.775f, 0.57f, -2.825f },
    { 0.755f, 0.455f, -2.975f },
    { 0.725f, 0.345f, -3.105f },
    { 0.725f, 0.195f, -3.27f },
    { 0.73f, 0.055f, -3.425f },
    { 0.715f, 0.22f, -3.545f },
    { 0.73f, 0.33f, -3.63f },
    { 0.73f, 0.4f, -3.685f },
    { 0.725f, 0.495f, -3.78f },
    { 0.72f, 0.55f, -3.8399f },
    { 0.725f, 0.64f, -3.92f },
    { 0.705f, 0.72f, -4.0249f },
    { 0.725f, 0.64f, -3.92f },
    { 0.725f, 0.64f, -3.92f },
    { 0.725f, 0.64f, -3.92f },
    { 0.725f, 0.64f, -3.92f },
    { 0.725f, 0.64f, -3.92f },
    { 0.725f, 0.64f, -3.92f },
    { 0.725f, 0.64f, -3.92f },
    { 0.725f, 0.64f, -3.92f },
    { 0.725f, 0.64f, -3.92f },
    { 0.725f, 0.64f, -3.92f },
    { 0.725f, 0.64f, -3.92f },
    { 0.725f, 0.64f, -3.92f },
    { 0.725f, 0.64f, -3.92f },
    { 0.725f, 0.64f, -3.92f },
    { 0.725f, 0.64f, -3.92f },
    { 0.725f, 0.64f, -3.92f }
};
static MagVec ptbl192[] = {
    { 0.77f, 0.045f, -1.045f },
    { 0.77f, 0.045f, -1.045f },
    { 0.77f, 0.045f, -1.045f },
    { 0.77f, 0.045f, -1.045f },
    { 0.77f, 0.045f, -1.045f },
    { 0.77f, 0.045f, -1.045f },
    { 0.77f, 0.045f, -1.045f },
    { 0.77f, 0.045f, -1.045f },
    { 0.77f, 0.045f, -1.045f },
    { 0.77f, 0.045f, -1.045f },
    { 0.77f, 0.045f, -1.045f },
    { 0.77f, 0.045f, -1.045f },
    { 0.77f, 0.045f, -1.045f },
    { 0.77f, 0.045f, -1.045f },
    { 0.77f, 0.045f, -1.045f },
    { 0.77f, 0.045f, -1.045f },
    { 0.77f, 0.045f, -1.045f },
    { 0.77f, 0.045f, -1.045f },
    { 0.77f, 0.045f, -1.045f },
    { 0.77f, 0.045f, -1.045f },
    { 0.77f, 0.045f, -1.045f },
    { 0.77f, 0.045f, -1.045f },
    { 0.77f, 0.045f, -1.045f },
    { 0.77f, 0.045f, -1.045f },
    { 0.77f, 0.045f, -1.045f },
    { 0.77f, 0.045f, -1.045f },
    { 0.77f, 0.045f, -1.045f },
    { 0.77f, 0.045f, -1.045f },
    { 0.77f, 0.045f, -1.045f },
    { 0.77f, 0.045f, -1.045f },
    { 0.77f, 0.045f, -1.045f },
    { 0.77f, 0.045f, -1.045f },
    { 0.77f, 0.045f, -1.045f },
    { 0.77f, 0.045f, -1.045f },
    { 0.77f, 0.045f, -1.045f },
    { 0.77f, 0.045f, -1.045f },
    { 0.77f, 0.045f, -1.045f },
    { 0.77f, 0.045f, -1.045f },
    { 0.77f, 0.045f, -1.045f },
    { 0.77f, 0.055f, -1.045f },
    { 0.77f, 0.115f, -1.045f },
    { 0.77f, 0.185f, -1.045f },
    { 0.77f, 0.095f, -1.045f },
    { 0.77f, 0.05f, -1.045f },
    { 0.77f, 0.025f, -1.045f },
    { 0.77f, 0.085f, -1.045f },
    { 0.77f, 0.195f, -1.045f },
    { 0.77f, 0.29f, -1.045f },
    { 0.77f, 0.135f, -1.045f },
    { 0.77f, 0.065f, -1.045f },
    { 0.77f, 0.025f, -1.045f },
    { 0.77f, 0.27f, -1.045f },
    { 0.77f, 0.4f, -1.045f },
    { 0.77f, 0.565f, -1.045f },
    { 0.77f, 0.66f, -1.045f },
    { 0.77f, 0.715f, -1.045f },
    { 0.77f, 0.71f, -1.045f },
    { 0.77f, 0.685f, -1.045f },
    { 0.77f, 0.67f, -1.045f },
    { 0.735f, 0.785f, -1.045f },
    { 0.695f, 0.915f, -1.045f },
    { 0.635f, 1.025f, -1.045f },
    { 0.565f, 1.1f, -1.045f },
    { 0.5f, 1.135f, -1.045f },
    { 0.435f, 1.155f, -1.045f },
    { 0.345f, 1.145f, -1.045f },
    { 0.305f, 1.115f, -0.905f },
    { 0.27f, 1.08f, -0.875f },
    { 0.3f, 1.14f, -0.875f },
    { 0.31f, 1.185f, -0.875f },
    { 0.31f, 1.235f, -0.875f },
    { 0.31f, 1.285f, -0.875f },
    { 0.31f, 1.335f, -0.86f },
    { 0.31f, 1.345f, -0.8f },
    { 0.29f, 1.375f, -0.81f },
    { 0.295f, 1.39f, -0.755f },
    { 0.29f, 1.39f, -0.745f },
    { 0.285f, 1.36f, -0.725f },
    { 0.285f, 1.345f, -0.68f },
    { 0.285f, 1.325f, -0.645f },
    { 0.285f, 1.29f, -0.61f },
    { 0.285f, 1.27f, -0.61f },
    { 0.31f, 1.27f, -0.59f },
    { 0.335f, 1.27f, -0.59f },
    { 0.32f, 1.255f, -0.57f },
    { 0.33f, 1.245f, -0.58f },
    { 0.335f, 1.245f, -0.555f },
    { 0.345f, 1.245f, -0.555f },
    { 0.365f, 1.245f, -0.555f },
    { 0.36f, 1.245f, -0.555f },
    { 0.395f, 1.245f, -0.555f },
    { 0.385f, 1.245f, -0.555f }
};

static int emotion_anm_record[20];    // the last ones chosen, the newest at the end

/*
================
game_InitEmotionAnmRecord
================
*/
void game_InitEmotionAnmRecord(void)
{
    int j;

    for (j = 0; j < 20; j++) {
        emotion_anm_record[j] = -1;
    }
}

/*
================
game_GetEmtAnmStopTime

Returns the frame at which an animation stops, 60 for those that aren't in the table
================
*/
int game_GetEmtAnmStopTime(int anm_no)
{
    int i;
    int no;

    for (i = 0;; i++) {
        no = emotion_anm_tbl[i][0];
        if (no < 0) {
            break;
        }
        if (no == anm_no) {
            return emotion_anm_tbl[i][3];
        }
    }

    return 60;
}

/*
================
game_SetEmotionAnim

Chooses a player's animation. After a point it is one of those that fit the occasion and the face, by chance; those that
were used lately, by anyone, and the one that the player did last have a smaller chance
================
*/
void game_SetEmotionAnim(Game *game, int plyr_idx)
{
    int no;
    int i;
    int j;
    int type;
    int h_no;
    int h_sc;
    int h_idx;
    int sc;
    int cn;
    PLYR *plyr;
    int tmp_ary[4];    // unused in the original as well: the debug info lists it and the stack frame has room for it

    plyr = &game->plyr[plyr_idx];

    if (game->game_mode == 0) {
        type = 1;
    } else if (game->game_mode == 5) {
        if (game->msc_rslt == 1) {
            type = 1;
        } else {
            type = 4;
        }
    } else if (game->game_mode == 3) {
        if (game->shooting_result == 1) {
            type = 1;
        } else {
            type = 4;
        }
    } else {
        if (game->score_result == 3) {
            type = plyr->team != game->get_team;

            game->emotion_anm_no[plyr_idx] = match_end_anm[plyr->save.face][type];
            game->emotion_anm_stop_time[plyr_idx] = game_GetEmtAnmStopTime(game->emotion_anm_no[plyr_idx]);
            return;
        }

        if (plyr->team == game->get_team) {
            if (game->turn != plyr->team) {
                type = 1;
            } else {
                type = 2;
            }
        } else {
            if (game->turn == plyr->team) {
                type = 8;
            } else {
                type = 4;
            }
        }
    }
    h_sc = -1;
    h_no = 0;
    cn = plyr->save.face;

    for (i = 0;; i++) {
        no = emotion_anm_tbl[i][0];
        if (no < 0) {
            break;
        } else if ((emotion_anm_tbl[i][1] & type) && emotion_anm_tbl[i][cn + 4]) {
            if (no == 249 || no == 317) {
                if (fabsf(plyr->p.z) > 7.0f) {
                    continue;
                }
            } else if (no == 266) {
                if (game->cort.type != 1) {
                    continue;
                }
            } else if (no == 262 || no == 268) {
                // with the ball, when the ends change: only the next server, who is the other player after a game
                if (plyr->no != game->rply_plyr_no || !game->change_end || !game->is_singles
                        || (game->score.tie_break && !plyr->is_server) || (!game->score.tie_break && plyr->is_server)) {
                    continue;
                }
            } else if (no == 261 || no == 269) {
                // with the ball, between two points of a game: only the server
                if (plyr->no != game->rply_plyr_no || !game->is_singles || !plyr->is_server
                        || game->score.tie_break || game->score_result) {
                    continue;
                }
            }

            sc = RANDOM() % 1000 + 8000;
            if (no == 262 || no == 268) {
                sc += 500;
            } else if (no == 261 || no == 269) {
                sc += 200;
            }
            for (j = 0; j < 20; j++) {
                if (emotion_anm_record[j] == no) {
                    sc = MAX(0, sc - 1000);
                }
            }
            if (no == game->emotion_anm_no[plyr_idx]) {
                sc = MAX(0, sc - 3000);
            }
            if (sc > h_sc) {
                h_no = no;
                h_sc = sc;
                h_idx = i;
            }
        }
    }

    game->emotion_anm_stop_time[plyr_idx] = emotion_anm_tbl[h_idx][3];
    game->emotion_anm_no[plyr_idx] = h_no;
    for (j = 1; j < 20; j++) {
        emotion_anm_record[j - 1] = emotion_anm_record[j];
    }
    emotion_anm_record[j - 1] = h_no;
}

/*
================
game_SetEmotionPlyrNo

Chooses whom the camera shows. At the end of the match that is a user who has won, or else any user, or else anyone. After a
point it is the last hitter, whether they won or lost it; but for 1 winner in 10 it is an opponent, and after an error in
singles with a change of ends it is the next server
================
*/
void game_SetEmotionPlyrNo(Game *game)
{
    int i;
    int j;
    int tmp_ary[4];

    if (game->game_mode == 0 || game->game_mode == 5 || game->game_mode == 3) {
        game->rply_plyr_no = 0;
        return;
    } else if (game->game_mode == 4) {
        game->rply_plyr_no = 3;
        return;
    }

    if (game->score_result == 3) {
        if (game->plyr_num - game->cpu_num > 0) {
            for (i = j = 0; i < game->plyr_num; i++) {
                if (!game->plyr[i].is_cpu && game->plyr[i].team == game->get_team) {
                    tmp_ary[j++] = i;
                }
            }
            if (j == 0) {
                for (i = j = 0; i < game->plyr_num; i++) {
                    if (!game->plyr[i].is_cpu) {
                        tmp_ary[j++] = i;
                    }
                }
            }
            game->rply_plyr_no = tmp_ary[RANDOM() % j];
        } else {
            game->rply_plyr_no = RANDOM() % game->plyr_num;
        }
    } else {
        i = game->is_singles ? game->get_team : game->get_team * 2;
        if (game->get_team == game->plyr[game->last_hitter].team) {
            if (RANDOM() % 100 < 90) {
                game->rply_plyr_no = game->last_hitter;
            } else {
                game->rply_plyr_no = game->plyr[i].opp_plyr->no;
            }
        } else if (game->is_singles && game->change_end) {
            if (game->score.tie_break) {
                game->rply_plyr_no = game->score.server;
            } else {
                game->rply_plyr_no = game->score.server ^ 1;
            }
        } else {
            game->rply_plyr_no = game->last_hitter;
        }
    }
}

/*
================
game_SetEmotionCalg

Chooses the camera for that player's animation

BUG: if the animation isn't in the table, everyone gets number 265. But i, the number to look for, has been used as the
counter by then, so the loop never ends
================
*/
void game_SetEmotionCalg(Game *game)
{
    int i;
    int j;
    Cam *cam;
    Calg *calg;

    game_CamSetCurIdx(game, 4);
    calg = game->cur_calg;
    cam = calg->cam;
    CAM_SetDefaultFocus(cam);
    CAM_SetNearClip(cam, 1.0f);

    i = game->emotion_anm_no[game->rply_plyr_no];

    for (j = 0;; j++) {
        if (emotion_anm_tbl[j][0] < 0) {
            j = 18;
            for (i = 0; i < game->plyr_num; i++) {
                game->emotion_anm_no[i] = emotion_anm_tbl[j][0];
            }
        } else if (emotion_anm_tbl[j][0] == i) {
            break;
        }
    }
    calg->next_alg_no = emotion_anm_tbl[j][2];
}

/*
================
game_MoveEmotionBall

Moves the ball along with the animation. It is drawn as antcp_ball[0], from fp, the place where the player stood at first
================
*/
void game_MoveEmotionBall(Game *game)
{
    MagVec *p;
    MagVec tmp_p;
    MagVec *ptbl;
    PLYR *plyr;
    static MagVec fp;
    int btn;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int i;

    if (game->emotion_ball_stat == 0) {
        return;
    }
    if (game->anm_stop[game->rply_plyr_no]) {
        return;
    }
    i = game->emotion_anm_no[game->rply_plyr_no];
    switch (i) {
    case 261:
        ptbl = ptbl192;
        break;
    case 262:
        ptbl = ptbl193;
        break;
    case 268:
        ptbl = ptbl199;
        break;
    case 269:
        ptbl = ptbl200;
        break;
    default:
        return;
    }

    plyr = &game->plyr[game->rply_plyr_no];
    if (game->emotion_ball_stat == 1) {
        SET_VECTOR(&game->antcp_ball->r, 0.0f, 0.0f, 0.0f);
        fp = plyr->p;
        game->emotion_ball_stat = 2;
    }
    p = &ptbl[game->timer];

    tmp_p = *p;
    RwV3dScale(&tmp_p, &tmp_p, plyr->save.height * 1.15f / 2.292f);
    tmp_p.x *= HAND_SIGN(plyr);
    if (plyr->end) {
        tmp_p.x *= -1.0f;
        tmp_p.z *= -1.0f;
    }
    RwV3dAdd(&game->antcp_ball->p, &tmp_p, &fp);
}

/*
================
game_IsEmtUseBall

Returns 1 if the player that the camera shows plays with the ball
================
*/
BOOL game_IsEmtUseBall(Game *game)
{
    int i;

    i = game->emotion_anm_no[game->rply_plyr_no];
    if (i == 261 || i == 262 || i == 268 || i == 269) {
        return 1;
    }
    return 0;
}
