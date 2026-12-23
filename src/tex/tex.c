// tex.c -- puts small textures together into larger ones, and gives models the larger texture with new coordinates
//
// A TexConvTbl says which part of the texture mrg_name holds the texture org_name. A table ends with an empty name. tex_info
// lists the large textures in memory. Its src_tex are the small ones they replaced, kept so that they can be destroyed.
// The game only calls TEX_InitMdul, TEX_ReInit and TEX_SetPath.

#include "common.h"

TexInfo tex_info[32];
static char tex_path[128];

/*
================
TEX_InitMdul
================
*/
void TEX_InitMdul(void)
{
    TEX_ReInit();
}

/*
================
TEX_ReInit

Empties the list. Doesn't destroy the textures
================
*/
void TEX_ReInit(void)
{
    int i;
    int j;

    for (i = 0; i < 32; i++) {
        tex_info[i].name[0] = '\0';
        tex_info[i].raster = NULL;
        tex_info[i].tex = NULL;
        for (j = 0; j < 32; j++) {
            tex_info[i].src_tex[j] = NULL;
        }
    }
}

/*
================
TEX_SetPath

Sets the folder that the textures are read from. The file names come right after it, so it needs the slash
================
*/
void TEX_SetPath(char *path)
{
    strcpy(tex_path, path);
}

/*
================
tex_SearchInfo

Returns the texture's entry in the list, or NULL. The search ends at the first entry without a raster
================
*/
TexInfo *tex_SearchInfo(char *name)
{
    TexInfo *info;
    int i;

    info = tex_info;
    for (i = 0; i < 32; i++) {
        if (!info->raster) {
            return NULL;
        }
        if (!strcmp(name, info->name)) {
            return info;
        }
        info++;
    }
    return NULL;
}

/*
================
TEX_ReadBmp

Reads the table's large textures from BMP files, some with a second file as mask, into the list, which has to be empty. Each
size is kept divided by scale. Returns -1 when one can't be read, else 0
================
*/
int TEX_ReadBmp(TexConvTbl *tbl, int filter_mode, float scale)
{
    TexInfo *info;
    char fname[128];
    char mask_fname[128];
    int i;
    int mt;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    info = tex_info;
    for (i = 0; tbl->mrg_name[0]; i++, tbl++) {
        if (tex_SearchInfo(tbl->mrg_name)) {
            continue;
        }
        strcpy(fname, tbl->mrg_name);
        strcat(fname, ".bmp");
        strcpy(info->name, tbl->mrg_name);
        RwImageSetPath(tex_path);
        if (tbl->mask_name[0]) {
            strcpy(mask_fname, tbl->mask_name);
            strcat(mask_fname, ".bmp");
            info->tex = RwTextureRead(fname, mask_fname);
        } else {
            info->tex = RwTextureRead(fname, NULL);
        }
        if (!info->tex) {
            return -1;
        }
        info->raster = info->tex->raster;
        if (!info->tex) {    // guess: info->raster was meant. tex was tested above
            return -1;
        }

        RwTextureSetFilterMode(info->tex, filter_mode);
        RwTextureSetName(info->tex, tbl->mrg_name);
        Rwutl_TexDictionaryAddTexture(info->tex);
        info->w = RwRasterGetWidth(info->raster) / scale;
        info->h = RwRasterGetHeight(info->raster) / scale;
        info++;
    }

    return 0;
}

/*
================
TEX_Read

The same as TEX_ReadBmp for TIM2 files, which have no mask. Takes a texture from the dictionary when it is there
================
*/
int TEX_Read(TexConvTbl *tbl, int filter_mode, float scale)
{
    TexInfo *info;
    int i;
    int mt;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    info = tex_info;
    for (i = 0; tbl->mrg_name[0]; i++, tbl++) {
        if (tex_SearchInfo(tbl->mrg_name)) {
            continue;
        }
        strcpy(info->name, tbl->mrg_name);

        info->tex = Rwutl_TexDictionaryFindNamedTexture(info->name);
        if (!info->tex) {
            info->tex = UTL_LoadTex(tex_path, info->name, 0, 0.0f, 0);
        }
        if (!info->tex) {
            return -1;
        }
        info->raster = info->tex->raster;
        if (!info->tex) {    // guess: info->raster was meant. tex was tested above
            return -1;
        }

        RwTextureSetFilterMode(info->tex, filter_mode);
        RwTextureSetName(info->tex, tbl->mrg_name);
        Rwutl_TexDictionaryAddTexture(info->tex);
        info->w = RwRasterGetWidth(info->raster) / scale;
        info->h = RwRasterGetHeight(info->raster) / scale;
        info++;
    }

    return 0;
}

/*
================
TEX_ReleaseVirtual

Destroys the small textures that the large ones have replaced
================
*/
void TEX_ReleaseVirtual(void)
{
    TexInfo *info;
    RwRaster *raster;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int i;
    int j;

    info = tex_info;
    for (i = 0; i < 32; i++, info++) {
        for (j = 0; info->src_tex[j]; j++) {
            if (!RwTextureDestroy(info->src_tex[j])) {
                DBG_FatalErr("Release Virtual Texture Error", NULL, NULL, NULL);
            }
            info->src_tex[j] = NULL;
        }
    }
}

/*
================
tex_ChangeUVWorldSector

Changes the coordinates of the vertices whose textures are in the table at data, so that they fit the large texture. Each
vertex is changed once: conv marks those that are done
================
*/
RpWorldSector *tex_ChangeUVWorldSector(RpWorldSector *sector, void *data)
{
    RpMaterialList *matList;
    RwTexCoords *uv;
    RwTexture *tex;
    TexConvTbl *tbl;
    TexInfo *info;
    int i;
    int j;
    int k;
    int n;
    int m;
    char *conv;
    double u;
    double v;

    n = sector->numVertices;
    if (n <= 0) {
        return sector;
    }
    matList = &RpWorldSectorGetWorld(sector)->matList;
    conv = Mem_AllocWithType(-7, n);
    memset(conv, 0, n);
    n = sector->numPolygons;
    for (i = 0; i < n; i++) {
        m = sector->matListWindowBase + sector->polygons[i].matIndex;
        tex = matList->materials[m]->texture;
        if (!tex) {
            continue;
        }
        tbl = data;
        for (k = 0; tbl->org_name[0]; k++, tbl++) {
            if (!strcmp(tbl->org_name, tex->name)) {
                break;
            }
        }
        if (tbl->org_name[0]) {
            info = tex_SearchInfo(tbl->mrg_name);
            if (info) {
                tex = info->tex;
                if (tex) {
                    for (j = 0; j < 3; j++) {
                        k = sector->polygons[i].vertIndex[j];
                        if (conv[k] == 0) {
                            uv = &sector->vertexTexCoords[k];
                            uv->u = MIN(1.0f, MAX(0.0f, uv->u));
                            uv->v = MIN(1.0f, MAX(0.0f, uv->v));

                            u = (tbl->src_x + (double) uv->u * tbl->src_w) / info->w;
                            v = (tbl->src_y + (double) uv->v * tbl->src_h) / info->h;
                            // a little inwards at the edges, away from the neighbour in the large texture
                            if (uv->u == 0.0f) {
                                u += 0.001;
                            } else if (uv->u == 1.0f) {
                                u -= 0.001;
                            }
                            if (uv->v == 0.0f) {
                                v += 0.001;
                            } else if (uv->v == 1.0f) {
                                v -= 0.001;
                            }
                            uv->u = u;
                            uv->v = v;

                            conv[k] = 1;
                        }
                    }
                }
            }
        }
    }
    Mem_Free(conv);

    return sector;
}

/*
================
tex_ChangeTexWorldSector

Gives the materials whose textures are in the table at data the large texture, and keeps the small one in src_tex
================
*/
RpWorldSector *tex_ChangeTexWorldSector(RpWorldSector *sector, void *data)
{
    RpMaterialList *matList;
    RwV3d *vtx;         // unused in the original as well: the debug info lists it and the stack frame has room for it
    RwTexCoords *uv;    // unused as well
    RwTexture *tex;
    RwTexture *src_tex;
    TexConvTbl *tbl;
    TexInfo *info;
    int i;
    int j;
    int k;
    int n;
    int m;

    matList = &RpWorldSectorGetWorld(sector)->matList;
    n = sector->numPolygons;
    for (i = 0; i < n; i++) {
        m = sector->matListWindowBase + sector->polygons[i].matIndex;
        tex = matList->materials[m]->texture;
        if (!tex) {
            continue;
        }
        tbl = data;
        for (k = 0; tbl->org_name[0]; k++, tbl++) {
            if (!strcmp(tbl->org_name, tex->name)) {
                break;
            }
        }
        if (tbl->org_name[0]) {
            info = tex_SearchInfo(tbl->mrg_name);
            if (info) {
                tex = info->tex;
                if (tex) {
                    src_tex = matList->materials[m]->texture;
                    for (j = 0; info->src_tex[j]; j++) {
                        if (j >= 32) {
                            DBG_FatalErr("Src Tex Num Over\n", info->src_tex, src_tex, NULL);
                        }
                    }
                    info->src_tex[j] = src_tex;
                    matList->materials[m]->texture = tex;
                }
            }
        }
    }

    return sector;
}

/*
================
TEX_ChangeBsp

Gives a level's sectors the large textures and destroys the small ones
================
*/
void TEX_ChangeBsp(RpWorld *bsp_world, TexConvTbl *tbl)
{
    if (tbl->org_name[0] == '\0') {
        return;
    }
    RpWorldForAllWorldSectors(bsp_world, tex_ChangeUVWorldSector, tbl);
    RpWorldForAllWorldSectors(bsp_world, tex_ChangeTexWorldSector, tbl);
    TEX_ReleaseVirtual();
}

/*
================
TEX_ChangeUVAtomic

The same as tex_ChangeUVWorldSector for a model
================
*/
RpAtomic *TEX_ChangeUVAtomic(RpAtomic *atomic, void *data)
{
    RpGeometry *geo;
    TexConvTbl *tbl;
    RwTexture *tex;
    TexInfo *info;
    RwTexCoords *uv;
    char *conv;
    int i;
    int j;
    int k;
    int n;
    int m;
    double u;
    double v;

    tbl = data;
    geo = atomic->geometry;

    n = geo->numVertices;
    conv = Mem_AllocWithType(-7, n);
    memset(conv, 0, n);
    n = geo->numTriangles;
    for (i = 0; i < n; i++) {
        m = geo->triangles[i].matIndex;
        tex = geo->matList.materials[m]->texture;
        if (!tex) {
            continue;
        }
        tbl = data;
        for (k = 0; tbl->org_name[0]; k++, tbl++) {
            if (!strcmp(tbl->org_name, tex->name)) {
                break;
            }
        }
        if (tbl->org_name[0]) {
            info = tex_SearchInfo(tbl->mrg_name);
            if (info) {
                tex = info->tex;
                if (tex) {
                    for (j = 0; j < 3; j++) {
                        k = geo->triangles[i].vertIndex[j];
                        if (conv[k] == 0) {
                            uv = &geo->vertexTexCoords[k];

                            uv->u = MIN(1.0f, MAX(0.0f, uv->u));
                            uv->v = MIN(1.0f, MAX(0.0f, uv->v));
                            u = (tbl->src_x + (double) uv->u * tbl->src_w) / info->w;
                            v = (tbl->src_y + (double) uv->v * tbl->src_h) / info->h;
                            // near an edge, inwards by a tenth of the reciprocal of the small texture's size
                            if (uv->u < 0.05) {
                                u += 0.1 / tbl->src_w;
                            } else if (uv->u > 0.95) {
                                u -= 0.1 / tbl->src_w;
                            }
                            if (uv->v < 0.05) {
                                v += 0.1 / tbl->src_h;
                            } else if (uv->v > 0.95) {
                                v -= 0.1 / tbl->src_h;
                            }
                            uv->u = u;
                            uv->v = v;

                            conv[k] = 1;
                        }
                    }
                }
            }
        }
    }
    Mem_Free(conv);

    return atomic;
}

/*
================
TEX_ChangeTexAtomic

The same as tex_ChangeTexWorldSector for a model
================
*/
RpAtomic *TEX_ChangeTexAtomic(RpAtomic *atomic, void *data)
{
    RpGeometry *geo;
    TexConvTbl *tbl;
    RwTexture *tex;
    RwTexture *src_tex;
    TexInfo *info;
    int i;
    int j;
    int k;
    int n;
    int m;

    tbl = data;
    geo = atomic->geometry;

    n = geo->numVertices;    // left from TEX_ChangeUVAtomic
    n = geo->numTriangles;
    for (i = 0; i < n; i++) {
        m = geo->triangles[i].matIndex;
        tex = geo->matList.materials[m]->texture;
        if (!tex) {
            continue;
        }
        tbl = data;
        for (k = 0; tbl->org_name[0]; k++, tbl++) {
            if (!strcmp(tbl->org_name, tex->name)) {
                break;
            }
        }
        if (tbl->org_name[0]) {
            info = tex_SearchInfo(tbl->mrg_name);
            if (info) {
                tex = info->tex;
                if (tex) {
                    src_tex = geo->matList.materials[m]->texture;
                    for (j = 0; info->src_tex[j]; j++) {
                        if (j >= 32) {
                            DBG_FatalErr("Src Tex Num Over2\n", info->src_tex, src_tex, NULL);
                        }
                    }
                    info->src_tex[j] = src_tex;
                    geo->matList.materials[m]->texture = tex;
                }
            }
        }
    }

    return atomic;
}

/*
================
TEX_ChangeClump

Gives a model's parts the large textures. The caller has to destroy the small ones with TEX_ReleaseVirtual
================
*/
void TEX_ChangeClump(RpClump *clump, TexConvTbl *tbl)
{
    if (tbl) {
        if (tbl->mrg_name[0]) {
            RpClumpForAllAtomics(clump, TEX_ChangeUVAtomic, tbl);
            RpClumpForAllAtomics(clump, TEX_ChangeTexAtomic, tbl);
        }
    }
}

/*
================
TEX_Release

Destroys the large texture name, or all of them when name is NULL
================
*/
void TEX_Release(char *name)
{
    TexInfo *info;
    char *tn;
    int i;

    info = tex_info;
    for (i = 0; i < 32; i++, info++) {
        if (info->tex) {
            tn = RwTextureGetName(info->tex);
            if (name) {
                if (strcmp(name, tn)) {
                    continue;
                }
            }

            Rwutl_TexDictionaryRemoveTexture(info->tex);
            RwTextureDestroy(info->tex);
            info->tex = NULL;
        }
        info->name[0] = '\0';
    }
}

/*
================
TEX_AddDmyFileList

Adds the files of the table's small textures to the list of UTL_AddDmyFileList. A mask has the name of its texture with an m
after it
================
*/
void TEX_AddDmyFileList(TexConvTbl *tbl, char *ext)
{
    char tmp[128];
    int k;

    for (k = 0; tbl->org_name[0]; k++, tbl++) {
        strcpy(tmp, tex_path);
        strcat(tmp, tbl->org_name);
        strcat(tmp, ext);
        Cdrom_ConvCdFname(tmp, 0);
        UTL_AddDmyFileList(tmp);
        if (tbl->mask_name[0]) {
            strcpy(tmp, tex_path);
            strcat(tmp, tbl->org_name);
            strcat(tmp, "m");
            strcat(tmp, ext);
            Cdrom_ConvCdFname(tmp, 0);
            UTL_AddDmyFileList(tmp);
        }
    }
}

/*
================
TEX_GetRaster
================
*/
RwRaster *TEX_GetRaster(char *name)
{
    TexInfo *info;

    info = tex_SearchInfo(name);
    if (info) {
        return info->raster;
    }
    return NULL;
}

/*
================
TEX_SaveUVAtomic

Copies a model part's texture coordinates to the pointer at data, and moves that pointer to their end
================
*/
RpAtomic *TEX_SaveUVAtomic(RpAtomic *atomic, void *data)
{
    RwTexCoords *dst;
    RpGeometry *geo;
    int n;

    dst = *(RwTexCoords **) data;
    geo = atomic->geometry;
    n = geo->numVertices;
    memcpy(dst, geo->vertexTexCoords, sizeof(RwTexCoords) * n);
    dst += n;
    *(RwTexCoords **) data = dst;
    return atomic;
}

/*
================
TEX_LoadUVAtomic

The other way round
================
*/
RpAtomic *TEX_LoadUVAtomic(RpAtomic *atomic, void *data)
{
    RwTexCoords *src;
    RpGeometry *geo;
    int n;

    src = *(RwTexCoords **) data;
    geo = atomic->geometry;
    n = geo->numVertices;
    memcpy(geo->vertexTexCoords, src, sizeof(RwTexCoords) * n);
    src += n;
    *(RwTexCoords **) data = src;
    return atomic;
}

/*
================
TEX_SaveTexAtomic

Copies the pointers to a model part's textures to the pointer at data, and moves that pointer to their end
================
*/
RpAtomic *TEX_SaveTexAtomic(RpAtomic *atomic, void *data)
{
    RwTexture **dst;
    RpGeometry *geo;
    int i;
    int n;

    dst = *(RwTexture ***) data;
    geo = atomic->geometry;
    n = geo->matList.numMaterials;
    for (i = 0; i < n; i++) {
        *dst++ = geo->matList.materials[i]->texture;
    }
    *(RwTexture ***) data = dst;
    return atomic;
}

/*
================
TEX_LoadTexAtomic

The other way round
================
*/
RpAtomic *TEX_LoadTexAtomic(RpAtomic *atomic, void *data)
{
    RwTexture **src;
    RpGeometry *geo;
    int i;
    int n;

    src = *(RwTexture ***) data;
    geo = atomic->geometry;
    n = geo->matList.numMaterials;
    for (i = 0; i < n; i++) {
        geo->matList.materials[i]->texture = *src++;
    }
    *(RwTexture ***) data = src;
    return atomic;
}

/*
================
TEX_ChangeOneTexAtomic

Gives the materials with the texture src_name the texture dst_tex. data is a OneTexConv
================
*/
RpAtomic *TEX_ChangeOneTexAtomic(RpAtomic *atomic, void *data)
{
    RpGeometry *geo;
    RwTexture *tex;
    OneTexConv *one_tex_conv;
    int i;
    int n;

    one_tex_conv = data;
    geo = atomic->geometry;

    n = geo->matList.numMaterials;
    for (i = 0; i < n; i++) {
        tex = geo->matList.materials[i]->texture;
        if (!tex) {
            continue;
        }
        if (!strcmp(one_tex_conv->src_name, tex->name)) {
            geo->matList.materials[i]->texture = one_tex_conv->dst_tex;
        }
    }

    return atomic;
}
