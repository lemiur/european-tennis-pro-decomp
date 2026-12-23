// spr_main.c -- sprites: a table of named rectangles in rasters, and drawing them

#include "common.h"

static int spr_CheckSpriteName(char *name);

float spr_cent_x;
float spr_cent_y;
static SprInfo spr_info[1280];
static char spr_mrg_name[256][15];

/*
================
Spr_InitModule

Empties both tables
================
*/
void Spr_InitModule(float cent_x, float cent_y)
{
    int i;

    spr_cent_x = cent_x;
    spr_cent_y = cent_y;
    for (i = 0; i < 1280; i++) {
        spr_info[i].name[0] = '\0';
        spr_info[i].raster = NULL;
    }
    for (i = 0; i < 256; i++) {
        spr_mrg_name[i][0] = '\0';
    }
}

/*
================
spr_Str2Int

Reads a number from three characters; those that are not digits count as 0
================
*/
int spr_Str2Int(char *p)
{
    int val;
    int c;
    int i;

    val = 0;
    for (i = 0; i < 3; i++) {
        val *= 10;
        c = *p++;
        if (c >= '0' && c <= '9') {
            val += c - '0';
        }
    }
    return val;
}

/*
================
spr_GetMapInfo

Reads one line of a sprite map and moves *map to the next one. A line has '(' in its first column, the four numbers in
fixed columns and then a path. The name is the last part of the path without the extension; the slash before it stays.
At the start of the map, looks for the first '('. Returns -1 where there is no such line
================
*/
int spr_GetMapInfo(SprMapInfo *mi, char *map_top, char **map)
{
    char c;
    char *p;
    int i;
    int j;

    p = *map;
    if (p == map_top) {
        while (1) {
            c = *p;
            // by its lines, the original has an empty branch for a line break here, where Hard Hitter 2 skips two characters
            if (c != '\r' && c != '\n') {
                if (c == '(') {
                    break;
                } else if (c == '_' || c < ' ') {
                    return -1;
                }
            }
            p++;
        }
    } else {
        c = *p;
        if (c != '(') {
            return -1;
        }
    }

    mi->u = spr_Str2Int(p + 2);
    mi->v = spr_Str2Int(p + 7);
    mi->w = spr_Str2Int(p + 14);
    mi->h = spr_Str2Int(p + 19);
    p += 25;

    for (i = j = 0; i < 15; i++) {
        c = p[i];
        if (c == '.' || c == '\r' || c == '\n' || !c) {
            break;
        } else if (c == '/' || c == '\\') {
            j = i;
        }
    }

    p += j;

    for (i = 0; i < 15; i++) {
        c = *p;
        if (c == '.' || c == '\r' || c == '\n' || !c) {
            break;
        }

        mi->name[i] = c;
        p++;
    }
    if (i < 15) {
        mi->name[i] = '\0';
    }
    c = *p;
    while (c != '\r' && c != '\n' && c) {
        c = *++p;
    }
    while (c == '\r' || c == '\n') {
        c = *++p;
    }
    *map = p;

    return 0;
}

/*
================
Spr_SetSprite

Makes a sprite of a whole raster. Returns NULL if there is no raster or the table is full
================
*/
SprInfo *Spr_SetSprite(RwRaster *raster, char *name)
{
    int raster_no;    // raster_no and i are unused in the original as well: the debug info lists them and the stack
    int i;            // frame has room for them
    int spr_no;

    if (!raster) {
        return NULL;
    }
    for (spr_no = 0; spr_no < 1280; spr_no++) {
        if (!spr_info[spr_no].raster) {
            break;
        }
    }
    if (spr_no >= 1280) {
        return NULL;
    }

    spr_CheckSpriteName(name);

    spr_info[spr_no].mrg_id = 0;
    spr_info[spr_no].raster = raster;
    spr_info[spr_no].u = spr_info[spr_no].v = 0.0f;
    spr_info[spr_no].w = RwRasterGetWidth(raster);
    spr_info[spr_no].h = RwRasterGetHeight(raster);
    SET_COLOR(&spr_info[spr_no].col, 255, 255, 255, 255);
    strncpy(spr_info[spr_no].name, name, 15);

    return &spr_info[spr_no];
}

/*
================
Spr_GetMrgId

Returns the number of a merged raster, counted from 1, or 0 if the name is unknown
================
*/
int Spr_GetMrgId(char *mrg_name)
{
    int i;

    if (mrg_name) {
        for (i = 0; i < 256; i++) {
            if (!strcmp(spr_mrg_name[i], mrg_name)) {
                return i + 1;
            }
        }
    }
    return 0;
}

/*
================
Spr_RegisterMrgId

Gives the name the first free number. Returns -3 if there is none
================
*/
int Spr_RegisterMrgId(char *mrg_name)
{
    int i;

    if (!mrg_name) {
        return 0;
    }
    for (i = 0; i < 256; i++) {
        if (spr_mrg_name[i][0] == '\0') {
            strcpy(spr_mrg_name[i], mrg_name);
            return i + 1;
        }
    }
    return -3;
}

/*
================
Spr_SetMergeSprite

Makes a sprite of every line of map, all in one raster. Returns how many it made, -1 without a raster or map, or -2 when
the table is full
================
*/
int Spr_SetMergeSprite(RwRaster *raster, char *map, char *mrg_name)
{
    SprMapInfo mi;
    int n;
    int i;
    int spr_no;
    int mrg_id;
    char *p;

    if (!raster || !map) {
        return -1;
    }
    mrg_id = Spr_GetMrgId(mrg_name);
    if (mrg_id == 0) {
        mrg_id = Spr_RegisterMrgId(mrg_name);
    }

    p = map;
    n = spr_no = 0;

    for (i = 0;; i++) {
        if (spr_GetMapInfo(&mi, map, &p)) {
            break;
        }
        if (spr_info[spr_no].raster) {
            for (spr_no = 0; spr_no < 1280; spr_no++) {
                if (!spr_info[spr_no].raster) {
                    break;
                }
            }
            if (spr_no >= 1280) {
                return -2;
            }
        }

        spr_CheckSpriteName(mi.name);

        spr_info[spr_no].mrg_id = mrg_id;
        spr_info[spr_no].raster = raster;
        spr_info[spr_no].u = mi.u;
        spr_info[spr_no].v = mi.v;
        spr_info[spr_no].w = mi.w;
        spr_info[spr_no].h = mi.h;
        SET_COLOR(&spr_info[spr_no].col, 255, 255, 255, 255);
        strncpy(spr_info[spr_no].name, mi.name, 15);
        spr_no++;
        n++;
    }
    return n;
}

/*
================
Spr_DeleteMergeSprite

Deletes the sprites in raster, or only those of mrg_name if that is known. Returns how many
================
*/
int Spr_DeleteMergeSprite(RwRaster *raster, char *mrg_name)
{
    SprInfo *spr;
    int n;
    int i;
    int mrg_id;

    if (!raster) {
        return -1;
    }
    mrg_id = Spr_GetMrgId(mrg_name);
    n = 0;
    spr = spr_info;
    for (i = 0; i < 1280; i++, spr++) {
        if (spr->raster == raster) {
            if (mrg_id) {
                if (spr->mrg_id != mrg_id) {
                    continue;
                }
            }
            spr->mrg_id = 0;
            spr->raster = NULL;
            spr->name[0] = '\0';
            n++;
        }
    }
    return n;
}

/*
================
Spr_Delete
================
*/
int Spr_Delete(SprInfo *spr)
{
    if (!spr) {
        return -1;
    }
    if (spr->raster) {
        spr->raster = NULL;
        spr->name[0] = '\0';
        return 0;
    } else {
        return -1;
    }
}

/*
================
Spr_DeleteAll
================
*/
void Spr_DeleteAll(void)
{
    int i;

    for (i = 0; i < 1280; i++) {
        spr_info[i].raster = NULL;
        spr_info[i].name[0] = '\0';
    }
}

/*
================
Spr_GetSprInfoByName

Returns the sprite, or NULL if there is none with that name
================
*/
SprInfo *Spr_GetSprInfoByName(char *name)
{
    int i;

    if (!name) {
        return NULL;
    }
    for (i = 0; i < 1280; i++) {
        if (!strncmp(spr_info[i].name, name, 15)) {
            break;
        }
    }
    if (i < 1280) {
        return &spr_info[i];
    } else {
        return NULL;
    }
}

/*
================
Spr_NormSpr

Draws a sprite at its own size, with x and y at its top left corner
================
*/
void Spr_NormSpr(SprInfo *spr, float x, float y, float z, int alpha)
{
    RwIm2DVertex v2d[4];
    float uvbox[4];
    float ras_w;
    float ras_h;
    int i;

    if (!spr) {
        return;
    }
    Mem_SetType(-12);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, spr->raster);
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void *) rwFILTERNEAREST);
    SET_VECTOR(&v2d[0].u.els.scrVertex, x, y, z);
    SET_VECTOR(&v2d[1].u.els.scrVertex, x + spr->w, y, z);
    SET_VECTOR(&v2d[2].u.els.scrVertex, x + spr->w, y + spr->h, z);
    SET_VECTOR(&v2d[3].u.els.scrVertex, x, y + spr->h, z);
    ras_w = RwRasterGetWidth(spr->raster);
    ras_h = RwRasterGetHeight(spr->raster);
    uvbox[0] = spr->u / ras_w;
    uvbox[1] = (spr->u + spr->w) / ras_w;
    uvbox[2] = spr->v / ras_h;
    uvbox[3] = (spr->v + spr->h) / ras_h;
    v2d[0].u.els.u = uvbox[0];
    v2d[0].u.els.v = uvbox[2];
    v2d[0].u.els.recipZ = 1.0f;
    v2d[1].u.els.u = uvbox[1];
    v2d[1].u.els.v = uvbox[2];
    v2d[1].u.els.recipZ = 1.0f;
    v2d[2].u.els.u = uvbox[1];
    v2d[2].u.els.v = uvbox[3];
    v2d[2].u.els.recipZ = 1.0f;
    v2d[3].u.els.u = uvbox[0];
    v2d[3].u.els.v = uvbox[3];
    v2d[3].u.els.recipZ = 1.0f;
    for (i = 0; i < 4; i++) {
        RwIm2DVertexSetIntRGBA(&v2d[i], spr->col.red, spr->col.green, spr->col.blue, alpha);
    }
    RwIm2DRenderPrimitive(rwPRIMTYPETRIFAN, v2d, 4);
    Mem_ReturnType();
}

/*
================
Spr_NormSpr_4col

Like Spr_NormSpr, with a colour for each corner in place of the sprite's own
================
*/
void Spr_NormSpr_4col(SprInfo *spr, float x, float y, float z, int alpha, MagCol *col)
{
    RwIm2DVertex v2d[4];
    float uvbox[4];
    float ras_w;
    float ras_h;
    int i;

    if (!spr) {
        return;
    }
    Mem_SetType(-12);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, spr->raster);
    SET_VECTOR(&v2d[0].u.els.scrVertex, x, y, z);
    SET_VECTOR(&v2d[1].u.els.scrVertex, x + spr->w, y, z);
    SET_VECTOR(&v2d[2].u.els.scrVertex, x + spr->w, y + spr->h, z);
    SET_VECTOR(&v2d[3].u.els.scrVertex, x, y + spr->h, z);
    ras_w = RwRasterGetWidth(spr->raster);
    ras_h = RwRasterGetHeight(spr->raster);
    uvbox[0] = spr->u / ras_w;
    uvbox[1] = (spr->u + spr->w) / ras_w;
    uvbox[2] = spr->v / ras_h;
    uvbox[3] = (spr->v + spr->h) / ras_h;
    v2d[0].u.els.u = uvbox[0];
    v2d[0].u.els.v = uvbox[2];
    v2d[0].u.els.recipZ = 1.0f;
    v2d[1].u.els.u = uvbox[1];
    v2d[1].u.els.v = uvbox[2];
    v2d[1].u.els.recipZ = 1.0f;
    v2d[2].u.els.u = uvbox[1];
    v2d[2].u.els.v = uvbox[3];
    v2d[2].u.els.recipZ = 1.0f;
    v2d[3].u.els.u = uvbox[0];
    v2d[3].u.els.v = uvbox[3];
    v2d[3].u.els.recipZ = 1.0f;
    for (i = 0; i < 4; i++) {
        RwIm2DVertexSetIntRGBA(&v2d[i], col[i].red, col[i].green, col[i].blue, alpha);
    }
    RwIm2DRenderPrimitive(rwPRIMTYPETRIFAN, v2d, 4);
    Mem_ReturnType();
}

/*
================
Spr_RotScaleSpr

Draws a sprite scaled by kx and ky, so that its point (cx, cy) lies at (x, y), and then turned by rot degrees around its
point (rot_cx, rot_cy). round_off moves the texture's edges half a texel inwards
================
*/
void Spr_RotScaleSpr(SprInfo *spr, float x, float y, float z, float cx, float cy, float kx, float ky,
                     float rot_cx, float rot_cy, float rot, BOOL round_off, int alpha)
{
    RwIm2DVertex v2d[4];
    float uvbox[4];
    float ras_w;
    float ras_h;
    float cs;
    float sn;
    float x0;
    float y0;
    float x1;
    float y1;
    int i;

    if (!spr) {
        return;
    }
    Mem_SetType(-12);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, spr->raster);
    if (rot == 180.0f || rot == -180.0f) {
        cs = -1.0f;
        sn = 0.0f;
    } else {
        cs = cosf(DEG2RAD(-rot));
        sn = sinf(DEG2RAD(-rot));
    }
    x0 = -rot_cx * kx;
    y0 = -rot_cy * ky;
    x1 = (spr->w - rot_cx) * kx;
    y1 = (spr->h - rot_cy) * ky;

    x += (rot_cx - cx) * kx;
    y += (rot_cy - cy) * ky;

    SET_VECTOR(&v2d[0].u.els.scrVertex, x + x0 * cs - y0 * sn, y + x0 * sn + y0 * cs, z);
    SET_VECTOR(&v2d[1].u.els.scrVertex, x + x1 * cs - y0 * sn, y + x1 * sn + y0 * cs, z);
    SET_VECTOR(&v2d[2].u.els.scrVertex, x + x1 * cs - y1 * sn, y + x1 * sn + y1 * cs, z);
    SET_VECTOR(&v2d[3].u.els.scrVertex, x + x0 * cs - y1 * sn, y + x0 * sn + y1 * cs, z);

    ras_w = RwRasterGetWidth(spr->raster);
    ras_h = RwRasterGetHeight(spr->raster);
    if (round_off) {
        uvbox[0] = (spr->u + 0.5f) / ras_w;
        uvbox[1] = (spr->u - 0.5f + spr->w) / ras_w;
        uvbox[2] = (spr->v + 0.5f) / ras_h;
        uvbox[3] = (spr->v - 0.5f + spr->h) / ras_h;
    } else {
        uvbox[0] = spr->u / ras_w;
        uvbox[1] = (spr->u + spr->w) / ras_w;
        uvbox[2] = spr->v / ras_h;
        uvbox[3] = (spr->v + spr->h) / ras_h;
    }
    v2d[0].u.els.u = uvbox[0];
    v2d[0].u.els.v = uvbox[2];
    v2d[0].u.els.recipZ = 1.0f;
    v2d[1].u.els.u = uvbox[1];
    v2d[1].u.els.v = uvbox[2];
    v2d[1].u.els.recipZ = 1.0f;
    v2d[2].u.els.u = uvbox[1];
    v2d[2].u.els.v = uvbox[3];
    v2d[2].u.els.recipZ = 1.0f;
    v2d[3].u.els.u = uvbox[0];
    v2d[3].u.els.v = uvbox[3];
    v2d[3].u.els.recipZ = 1.0f;
    for (i = 0; i < 4; i++) {
        RwIm2DVertexSetIntRGBA(&v2d[i], spr->col.red, spr->col.green, spr->col.blue, alpha);
    }
    RwIm2DRenderPrimitive(rwPRIMTYPETRIFAN, v2d, 4);
    Mem_ReturnType();
}

/*
================
Spr_ScaleSpr

Spr_RotScaleSpr without the rotation
================
*/
void Spr_ScaleSpr(SprInfo *spr, float x, float y, float z, float cx, float cy, float kx, float ky, BOOL round_off, int alpha)
{
    Spr_RotScaleSpr(spr, x, y, z, cx, cy, kx, ky, cx, cy, 0.0f, round_off, alpha);
}

/*
================
Spr_SetDefaultRenderState

Alpha blending on; fog, z test and z write off; nearest filter
================
*/
void Spr_SetDefaultRenderState(void)
{
    Mem_SetType(-12);
    RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void *) FALSE);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *) rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDINVSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *) TRUE);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *) FALSE);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *) FALSE);
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void *) rwFILTERNEAREST);
    Mem_ReturnType();
}

/*
================
Spr_SetBoxVert

Sets the corners of a rectangle. A fifth vertex closes the outline
================
*/
void Spr_SetBoxVert(RwIm2DVertex *v, float x, float y, float z, float w, float h, int num)
{
    SET_VECTOR(&v[0].u.els.scrVertex, x, y, z);
    SET_VECTOR(&v[1].u.els.scrVertex, x + w, y, z);
    SET_VECTOR(&v[2].u.els.scrVertex, x + w, y + h, z);
    SET_VECTOR(&v[3].u.els.scrVertex, x, y + h, z);
    if (num >= 5) {
        SET_VECTOR(&v[4].u.els.scrVertex, x, y, z);
    }
}

/*
================
Spr_SetBoxCol

Gives num vertices the same colour
================
*/
void Spr_SetBoxCol(RwIm2DVertex *v, int red, int green, int blue, int alpha, int num)
{
    int k;

    for (k = 0; k < num; k++) {
        RwIm2DVertexSetIntRGBA(&v[k], red, green, blue, alpha);
    }
}

/*
================
Spr_DrawBox

Draws an outline that is thin pixels wide, as that many rectangles inside each other
================
*/
void Spr_DrawBox(float x, float y, float z, float w, float h, int thin, int red, int green, int blue, int alpha)
{
    int k;
    RwIm2DVertex v2d[5];

    Mem_SetType(-12);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
    thin = MAX(1, MIN(255, thin));
    Spr_SetBoxCol(v2d, red, green, blue, alpha, 5);
    w -= 1.0f;
    h -= 1.0f;
    for (k = 0; k < thin; k++) {
        Spr_SetBoxVert(v2d, x, y, z, w, h, 5);
        RwIm2DRenderPrimitive(rwPRIMTYPEPOLYLINE, v2d, 5);
        x += 1.0f;
        y += 1.0f;
        w -= 2.0f;
        h -= 2.0f;
    }
    Mem_ReturnType();
}

/*
================
Spr_DrawBoxFill

Draws a filled rectangle
================
*/
void Spr_DrawBoxFill(float x, float y, float z, float w, float h, int red, int green, int blue, int alpha)
{
    int k;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    RwIm2DVertex v2d[4];

    Mem_SetType(-12);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
    Spr_SetBoxCol(v2d, red, green, blue, alpha, 4);
    Spr_SetBoxVert(v2d, x, y, z, w, h, 4);
    RwIm2DRenderPrimitive(rwPRIMTYPETRIFAN, v2d, 4);
    Mem_ReturnType();
}

/*
================
spr_CheckSpriteName

Prints a warning (the sprite name is already taken) if there is a sprite with that name
================
*/
static int spr_CheckSpriteName(char *name)
{
    int i;

    for (i = 0; i < 1280; i++) {
        if (spr_info[i].raster) {
            if (!strcmp(spr_info[i].name, name)) {
                printf("Spr名がかぶっていいます[%s %s]\n", spr_info[i].name, name);
            }
        }
    }

    return 0;
}

/*
================
Spr_DebugPrintName

Prints the names of all sprites
================
*/
void Spr_DebugPrintName(void)
{
    int i;

    printf("■■■■■■■■■■■■■■■■■■■■\n");

    for (i = 0; i < 1280; i++) {
        if (spr_info[i].raster) {
            printf("[%s]\n", spr_info[i].name);
        }
    }
    printf("■■■■■■■■■■■■■■■■■■■■\n");
}

/*
================
TXDTexNamePrint

Prints the names of all textures of a dictionary. Not used
================
*/
RwBool TXDTexNamePrint(RwTexDictionary *txd)
{
    printf("□□□□□□□□□□□□□□□□□□□□\n");
    RwTexDictionaryForAllTextures(txd, TXDTexNamePrintCB, NULL);
    printf("□□□□□□□□□□□□□□□□□□□□\n");

    return TRUE;
}

/*
================
TXDTexNamePrintCB
================
*/
RwTexture *TXDTexNamePrintCB(RwTexture *texture, void *data)
{
    if (texture) {
        printf("%s\n", RwTextureGetName(texture));
    }

    return texture;
}
