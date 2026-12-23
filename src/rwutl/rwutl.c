// rwutl.c -- the world and the texture dictionary that the game uses, and helpers for clumps

#include "common.h"

static RpAtomic *rwutl_GetFirstAtomicCallBack(RpAtomic *atomic, void *data);

RpWorld *rwutl_world;
RwTexDictionary *rwutl_tex_dic;
static RpAtomic *first_atomic;

/*
================
Rwutl_WorldCreate

Makes the world: a cube that reaches size to every side of the origin
================
*/
RpWorld *Rwutl_WorldCreate(float size)
{
    RwBBox bbox;

    bbox.inf.x = bbox.inf.y = bbox.inf.z = -size;
    bbox.sup.x = bbox.sup.y = bbox.sup.z = size;
    rwutl_world = RpWorldCreate(&bbox);

    return rwutl_world;
}

/*
================
Rwutl_GetWorld
================
*/
RpWorld *Rwutl_GetWorld(void)
{
    return rwutl_world;
}

/*
================
Rwutl_WorldTranslate

Moves a matrix by the origin of the world
================
*/
void Rwutl_WorldTranslate(RwMatrix *mtx)
{
    RwMatrixTranslate(mtx, RpWorldGetOrigin(rwutl_world), rwCOMBINEPRECONCAT);
}

/*
================
Rwutl_WorldTransform

Turns a position relative to the origin of the world into an absolute one
================
*/
void Rwutl_WorldTransform(RwV3d *dst, RwV3d *src)
{
    RwV3dAddMacro(dst, src, RpWorldGetOrigin(rwutl_world));
}

/*
================
Rwutl_LocalTransform

The reverse of Rwutl_WorldTransform
================
*/
void Rwutl_LocalTransform(RwV3d *dst, RwV3d *src)
{
    RwV3dSubMacro(dst, src, RpWorldGetOrigin(rwutl_world));
}

/*
================
Rwutl_TexDictionaryCreate

Makes the texture dictionary and has RenderWare use it
================
*/
void Rwutl_TexDictionaryCreate(void)
{
    rwutl_tex_dic = RwTexDictionaryCreate();
    RwTexDictionarySetCurrent(rwutl_tex_dic);
}

/*
================
Rwutl_TexDictionaryDestroy
================
*/
void Rwutl_TexDictionaryDestroy(void)
{
    RwTexDictionarySetCurrent(NULL);
    RwTexDictionaryDestroy(rwutl_tex_dic);
    rwutl_tex_dic = NULL;
}

/*
================
Rwutl_TexDictionaryAddTexture
================
*/
void Rwutl_TexDictionaryAddTexture(RwTexture *tex)
{
    RwTexDictionaryAddTexture(rwutl_tex_dic, tex);
}

/*
================
Rwutl_TexDictionaryFindNamedTexture
================
*/
RwTexture *Rwutl_TexDictionaryFindNamedTexture(char *name)
{
    return RwTexDictionaryFindNamedTexture(rwutl_tex_dic, name);
}

/*
================
Rwutl_TexDictionaryRemoveTexture
================
*/
void Rwutl_TexDictionaryRemoveTexture(RwTexture *tex)
{
    RwTexDictionaryRemoveTexture(tex);
}

/*
================
rwutl_GetFirstAtomicCallBack

NULL ends the search
================
*/
static RpAtomic *rwutl_GetFirstAtomicCallBack(RpAtomic *atomic, void *data)
{
    if (!first_atomic) {
        first_atomic = atomic;
    }
    return NULL;
}

/*
================
Rwutl_GetFirstAtomic
================
*/
RpAtomic *Rwutl_GetFirstAtomic(RpClump *clump)
{
    first_atomic = NULL;
    RpClumpForAllAtomics(clump, rwutl_GetFirstAtomicCallBack, NULL);

    return first_atomic;
}

/*
================
Rwutl_ClumpDestroy

clump may be NULL. Returns the pointer to the clump, which is gone by then
================
*/
RpClump *Rwutl_ClumpDestroy(RpClump *clump)
{
    if (clump) {
        RpClumpDestroy(clump);
    }
    return clump;
}
