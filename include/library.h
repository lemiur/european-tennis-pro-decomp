// library.h -- the library functions the game calls: C library, Sony libraries, RenderWare
//
// Written by hand: the debug info has no prototypes for them, and no SDK header was at hand. They are written down from
// knowledge of the libraries' public interfaces, with the types of types.h. What a matching call confirms is the number of
// parameters and which are int, 64-bit, float or pointer; not const, not signedness, not what a pointer points to.
// Add a function here when a new one turns up.

#ifndef HH_LIBRARY_H
#define HH_LIBRARY_H

#include "types.h"

// C library
int printf(const char *format, ...);
int sprintf(char *buf, const char *format, ...);
int vsprintf(char *buf, const char *format, void *args);
void *memcpy(void *dst, const void *src, size_t n);
void *memmove(void *dst, const void *src, size_t n);
void *memset(void *dst, int c, size_t n);
int memcmp(const void *a, const void *b, size_t n);
void bzero(void *dst, size_t n);
char *strcpy(char *dst, const char *src);
char *strncpy(char *dst, const char *src, size_t n);
char *strcat(char *dst, const char *src);
int strcmp(const char *a, const char *b);
int strncmp(const char *a, const char *b, size_t n);
size_t strlen(const char *s);
int tolower(int c);
int toupper(int c);
int rand(void);
void exit(int status);
void qsort(void *base, size_t n, size_t size, int (*compare)(const void *, const void *));
void __assert(const char *file, int line, const char *expression);
double sin(double x);
double cos(double x);
double sqrt(double x);
float sinf(float x);
float cosf(float x);
float tanf(float x);
float asinf(float x);
float acosf(float x);
float atan2f(float y, float x);
float sqrtf(float x);
double fabs(double x);
float fabsf(float x);

// Sony kernel
int AddIntcHandler(int cause, int (*handler)(), int next);
int RemoveIntcHandler(int cause, int id);
int EnableIntc(int cause);
int DisableIntc(int cause);
int iDisableIntc(int cause);
int DIntr(void);
int EIntr(void);
int CreateSema(struct SemaParam *param);
int DeleteSema(int id);
int SignalSema(int id);
int WaitSema(int id);
int CreateThread(struct ThreadParam *param);
int DeleteThread(int id);
int StartThread(int id, void *arg);
int TerminateThread(int id);
int RotateThreadReadyQueue(int priority);
extern int _gp;    // set by the linker; its address is a thread's $gp
extern int _end;    // set by the linker; its address is the end of the program
extern int _stack;    // set by the linker; its address is the start of the stack's memory

// the end of an interrupt handler: waits for its writes and allows interrupts again
#define ExitHandler() __asm__ volatile("sync.l; ei")
void FlushCache(int operation);
u_long GsGetIMR(void);
u_long GsPutIMR(u_long imr);

// Sony files, IOP and RPC
int sceOpen(const char *name, int flags, ...);
int sceClose(int fd);
int sceRead(int fd, void *buf, int size);
int sceWrite(int fd, const void *buf, int size);
int sceFsReset(void);
void sceSifInitRpc(unsigned int mode);
int sceSifBindRpc(sceSifClientData *client, unsigned int id, unsigned int mode);
int sceSifCallRpc(sceSifClientData *client, unsigned int function, unsigned int mode, void *send, int ssize, void *receive, int rsize, sceSifEndFunc end, void *end_param);
unsigned int sceSifSetDma(sceSifDmaData *data, int n);
int sceSifDmaStat(unsigned int id);
int sceSifRebootIop(const char *image);
int sceSifSyncIop(void);
int sceSifInitIopHeap(void);
void *sceSifAllocIopHeap(unsigned int size);
int sceSifFreeIopHeap(void *addr);
int sceSifLoadIopHeap(const char *name, void *addr);
int sceSifLoadModule(const char *name, int args, const char *argp);

// Sony disc
int sceCdInit(int mode);
int sceCdMmode(int media);
int sceCdDiskReady(int mode);
int sceCdSearchFile(sceCdlFILE *fp, const char *name);
int sceCdRead(unsigned int lbn, unsigned int sectors, void *buf, sceCdRMode *mode);
int sceCdReadIOPm(unsigned int lbn, unsigned int sectors, void *buf, sceCdRMode *mode);
int sceCdSync(int mode);
int sceCdBreak(void);
int sceCdStatus(void);
int sceCdGetError(void);
int sceCdStInit(unsigned int bufmax, unsigned int bankmax, unsigned int iop_bufaddr);
int sceCdStStart(unsigned int lbn, sceCdRMode *mode);
int sceCdStStop(void);
int sceCdStSeek(unsigned int lbn);
int sceCdStRead(unsigned int sectors, unsigned int *buf, unsigned int mode, unsigned int *err);

// Sony graphics and DMA
void sceGsResetGraph(short mode, short inter, short omode, short ffmode);
void sceGsResetPath(void);
int sceGsSyncPath(int mode, unsigned short timeout);
int *sceGsSyncVCallback(int (*func)(int));
u_long sceGsPutIMR(u_long imr);
void sceGsSetDefDBuff(sceGsDBuff *dp, short psm, short w, short h, short ztest, short zpsm, short clear);
int sceGsSetDefLoadImage(sceGsLoadImage *lp, short dbp, short dbw, short dpsm, short x, short y, short w, short h);
int sceGsSetDefStoreImage(sceGsStoreImage *sp, short sbp, short sbw, short spsm, short x, short y, short w, short h);
int sceGsExecLoadImage(sceGsLoadImage *lp, u_long128 *srcaddr);
int sceGsExecStoreImage(sceGsStoreImage *sp, u_long128 *dstaddr);
sceDmaChan *sceDmaGetChan(int id);
int sceDmaReset(int mode);
int sceDmaSync(sceDmaChan *d, int mode, int timeout);
int sceDevVif0Reset(void);
int sceDevVu0Reset(void);
void sceVu0AddVector(sceVu0FVECTOR v0, sceVu0FVECTOR v1, sceVu0FVECTOR v2);
void sceVu0CopyVector(sceVu0FVECTOR v0, sceVu0FVECTOR v1);
void sceVu0ScaleVector(sceVu0FVECTOR v0, sceVu0FVECTOR v1, float s);
void sceVu0Normalize(sceVu0FVECTOR v0, sceVu0FVECTOR v1);
float sceVu0InnerProduct(sceVu0FVECTOR v0, sceVu0FVECTOR v1);
void sceVu0OuterProduct(sceVu0FVECTOR v0, sceVu0FVECTOR v1, sceVu0FVECTOR v2);

// Sony memory card
int sceMcInit(void);
int sceMcSync(int mode, int *cmd, int *result);
int sceMcOpen(int port, int slot, const char *name, int mode);
int sceMcClose(int fd);
int sceMcRead(int fd, void *buf, int size);
int sceMcWrite(int fd, const void *buf, int size);
int sceMcFlush(int fd);
int sceMcMkdir(int port, int slot, const char *name);
int sceMcFormat(int port, int slot);
int sceMcGetInfo(int port, int slot, int *type, int *free, int *format);
int sceMcGetDir(int port, int slot, const char *name, unsigned int mode, int maxent, sceMcTblGetDir *table);

// Sony movies
int sceMpegInit(void);
int sceMpegCreate(sceMpeg *mp, u_char *work, int size);
int sceMpegDelete(sceMpeg *mp);
int sceMpegReset(sceMpeg *mp);
int sceMpegIsEnd(sceMpeg *mp);
int sceMpegIsRefBuffEmpty(sceMpeg *mp);
int sceMpegGetPicture(sceMpeg *mp, sceIpuRGB32 *rgb32, int mbcount);
int sceMpegDemuxPssRing(sceMpeg *mp, u_char *pss, int size, u_char *top, int ring_size);
sceMpegCallback sceMpegAddCallback(sceMpeg *mp, sceMpegCbType type, sceMpegCallback callback, void *anyData);
sceMpegCallback sceMpegAddStrCallback(sceMpeg *mp, sceMpegStrType type, int ch, sceMpegCallback callback, void *anyData);

// Sony pads, sound and clock
int scePadInit(int mode);
int scePadPortOpen(int port, int slot, u_long128 *addr);
int scePadPortClose(int port, int slot);
int scePadRead(int port, int slot, unsigned char *rdata);
int scePadGetState(int port, int slot);
int scePadGetReqState(int port, int slot);
int scePadInfoMode(int port, int slot, int term, int offs);
int scePadSetMainMode(int port, int slot, int offs, int lock);
int scePadSetActAlign(int port, int slot, const unsigned char *data);
int scePadSetActDirect(int port, int slot, const unsigned char *data);
int scePadInfoPressMode(int port, int slot);
int scePadEnterPressMode(int port, int slot);
int sceMtapInit(void);
int sceMtapPortOpen(int port);
int sceMtapPortClose(int port);
int sceMtapGetConnection(int port);
int sceSdRemoteInit(void);
int sceSdRemote(int mode, ...);
void sceScfGetLocalTimefromRTC(sceCdCLOCK *rtc);

// RenderWare core. Its macros have their public names, from knowledge of the library: the debug info doesn't have them
#define FALSE 0
#define TRUE 1
#define rwObjectGetParent(object) (((const RwObject *) (object))->parent)
#define RwMatrixGetPos(matrix) (&(matrix)->pos)
#define RwMatrixSetIdentity(m) \
    do { \
        (m)->right.x = (m)->up.y = (m)->at.z = 1.0f; \
        (m)->right.y = (m)->right.z = (m)->up.x = 0.0f; \
        (m)->up.z = (m)->at.x = (m)->at.y = 0.0f; \
        (m)->pos.x = (m)->pos.y = (m)->pos.z = 0.0f; \
        (m)->flags |= rwMATRIXINTERNALIDENTITY | rwMATRIXTYPEORTHONORMAL; \
    } while (0)
#define RpGeometrySetFlags(geometry, f) \
    do { \
        (geometry)->object.flags = (f); \
    } while (0)
#define RwV3dAdd(o, a, b) ((o)->x = (a)->x + (b)->x, (o)->y = (a)->y + (b)->y, (o)->z = (a)->z + (b)->z)
#define RwV3dSub(o, a, b) ((o)->x = (a)->x - (b)->x, (o)->y = (a)->y - (b)->y, (o)->z = (a)->z - (b)->z)
#define RwV3dScale(o, a, s) ((o)->x = (a)->x * (s), (o)->y = (a)->y * (s), (o)->z = (a)->z * (s))
// the same as statements. By the release of 2001, rwutl/rwutl.c and anm/rhsknanm.c (from RenderWare's skin toolkit) had these
#define RwV3dAddMacro(o, a, b) \
    do { \
        (o)->x = (a)->x + (b)->x; \
        (o)->y = (a)->y + (b)->y; \
        (o)->z = (a)->z + (b)->z; \
    } while (0)
#define RwV3dSubMacro(o, a, b) \
    do { \
        (o)->x = (a)->x - (b)->x; \
        (o)->y = (a)->y - (b)->y; \
        (o)->z = (a)->z - (b)->z; \
    } while (0)
#define RwV3dScaleMacro(o, a, s) \
    do { \
        (o)->x = (a)->x * (s); \
        (o)->y = (a)->y * (s); \
        (o)->z = (a)->z * (s); \
    } while (0)
#define RwV3dDotProduct(a, b) ((a)->x * (b)->x + (a)->y * (b)->y + (a)->z * (b)->z)
#define RwV3dCrossProduct(o, a, b) \
    ((o)->x = (a)->y * (b)->z - (a)->z * (b)->y, \
     (o)->y = (a)->z * (b)->x - (a)->x * (b)->z, \
     (o)->z = (a)->x * (b)->y - (a)->y * (b)->x)
#define RwIm2DVertexSetIntRGBA(v, r, g, b, a) \
    do { \
        (v)->u.els.color.red = (r); \
        (v)->u.els.color.green = (g); \
        (v)->u.els.color.blue = (b); \
        (v)->u.els.color.alpha = (a); \
    } while (0)
extern RwGlobals ourGlobals;    // reached through macros such as rwstrcmp in RenderWare's headers
RwBool RwEngineInit(RwMemoryFunctions *memFuncs, RwUInt32 initFlags);
RwBool RwEngineOpen(RwEngineOpenParams *initParams);
RwBool RwEngineStart(void);
RwBool RwEngineStop(void);
RwBool RwEngineClose(void);
RwBool RwEngineTerm(void);
RwBool RwEngineSetVideoMode(RwInt32 modeIndex);
RwFileFunctions *RwOsGetFileInterface(void);
RwMemoryFunctions *RwOsGetMemoryInterface(void);
RwBool RwResourcesEmptyArena(void);
RwInt32 RwResourcesGetArenaUsage(void);
RwBool RwResourcesSetArenaSize(RwUInt32 size);
RwBool RwRenderStateSet(RwRenderState state, void *value);
RwBool RwIm2DRenderPrimitive(RwPrimitiveType primType, RwIm2DVertex *vertices, RwInt32 numVertices);
// The names _packed and _col are recorded in the functions that use these two. game_DrwSpecGround shows the do-while
#define RwIm3DVertexSetPos(vert, px, py, pz) \
    do { \
        RwV3d _packed; \
        _packed.x = (px); \
        _packed.y = (py); \
        _packed.z = (pz); \
        (vert)->objVertex = _packed; \
    } while (0)
#define RwIm3DVertexSetRGBA(vert, r, g, b, a) \
    do { \
        RwRGBA *_col = &(vert)->c.preLitColor; \
        _col->red = (r); \
        _col->green = (g); \
        _col->blue = (b); \
        _col->alpha = (a); \
    } while (0)
#define RwIm3DVertexSetU(vert, val) ((vert)->u = (val))
#define RwIm3DVertexSetV(vert, val) ((vert)->v = (val))
void *RwIm3DTransform(RwIm3DVertex *pVerts, RwUInt32 numVerts, RwMatrix *ltm, RwUInt32 flags);
RwBool RwIm3DRenderPrimitive(RwPrimitiveType primType);
RwBool RwIm3DEnd(void);
RwStream *RwStreamOpen(RwStreamType type, RwStreamAccessType accessType, const void *pData);
RwBool RwStreamClose(RwStream *stream, void *pData);
RwBool RwStreamFindChunk(RwStream *stream, RwUInt32 type, RwUInt32 *lengthOut, RwUInt32 *versionOut);
RwV3d *RwV3dTransformPoints(RwV3d *pointsOut, const RwV3d *pointsIn, RwInt32 numPoints, const RwMatrix *matrix);
RwV3d *RwV3dTransformVectors(RwV3d *vectorsOut, const RwV3d *vectorsIn, RwInt32 numPoints, const RwMatrix *matrix);
RwMatrix *RwMatrixUpdate(RwMatrix *matrix);
RwMatrix *RwMatrixMultiply(RwMatrix *matrixOut, const RwMatrix *matrixIn1, const RwMatrix *matrixIn2);
RwMatrix *RwMatrixInvert(RwMatrix *matrixOut, const RwMatrix *matrixIn);
RwMatrix *RwMatrixRotate(RwMatrix *matrix, const RwV3d *axis, RwReal angle, RwOpCombineType combineOp);
RwMatrix *RwMatrixScale(RwMatrix *matrix, const RwV3d *scale, RwOpCombineType combineOp);
RwMatrix *RwMatrixTranslate(RwMatrix *matrix, const RwV3d *translation, RwOpCombineType combineOp);
RwMatrix *RwMatrixTransform(RwMatrix *matrix, const RwMatrix *transform, RwOpCombineType combineOp);
RwFrame *RwFrameCreate(void);
RwBool RwFrameDestroy(RwFrame *frame);
RwMatrix *RwFrameGetMatrix(RwFrame *frame);
RwMatrix *RwFrameGetLTM(RwFrame *frame);
RwFrame *RwFrameUpdateObjects(RwFrame *frame);
RwFrame *RwFrameSetIdentity(RwFrame *frame);
RwFrame *RwFrameTransform(RwFrame *frame, const RwMatrix *m, RwOpCombineType combine);
RwFrame *RwFrameTranslate(RwFrame *frame, const RwV3d *v, RwOpCombineType combine);

// RenderWare camera
RwCamera *RwCameraCreate(void);
RwBool RwCameraDestroy(RwCamera *camera);
RwCamera *RwCameraBeginUpdate(RwCamera *camera);
RwCamera *RwCameraEndUpdate(RwCamera *camera);
RwCamera *RwCameraClear(RwCamera *camera, RwRGBA *colour, RwInt32 clearMode);
RwCamera *RwCameraShowRaster(RwCamera *camera, void *pDev, RwUInt32 flags);
RwCamera *RwCameraGetCurrentCamera(void);
RwFrame *RwCameraGetFrame(const RwCamera *camera);
RwCamera *RwCameraSetFrame(RwCamera *camera, RwFrame *frame);
RwRaster *RwCameraGetRaster(const RwCamera *camera);
RwCamera *RwCameraSetRaster(RwCamera *camera, RwRaster *raster);
RwRaster *RwCameraGetZRaster(const RwCamera *camera);
RwCamera *RwCameraSetZRaster(RwCamera *camera, RwRaster *zRaster);
const RwV2d *RwCameraGetViewWindow(const RwCamera *camera);
RwCamera *RwCameraSetViewWindow(RwCamera *camera, const RwV2d *viewWindow);
RwCamera *RwCameraSetNearClipPlane(RwCamera *camera, RwReal nearClip);
RwCamera *RwCameraSetFarClipPlane(RwCamera *camera, RwReal farClip);
RwCamera *RwCameraSetFogDistance(RwCamera *camera, RwReal fogDistance);
RwFrustumTestResult RwCameraFrustumTestSphere(const RwCamera *camera, const RwSphere *sphere);
RpWorld *RwCameraGetWorld(const RwCamera *camera);

// RenderWare rasters, images and textures
RwRaster *RwRasterCreate(RwInt32 width, RwInt32 height, RwInt32 depth, RwInt32 flags);
RwBool RwRasterDestroy(RwRaster *raster);
RwInt32 RwRasterGetWidth(const RwRaster *raster);
RwInt32 RwRasterGetHeight(const RwRaster *raster);
RwInt32 RwRasterGetDepth(const RwRaster *raster);
RwInt32 RwRasterGetStride(const RwRaster *raster);
RwUInt8 *RwRasterLock(RwRaster *raster, RwUInt8 level, RwInt32 lockMode);
RwRaster *RwRasterUnlock(RwRaster *raster);
RwUInt8 *RwRasterLockPalette(RwRaster *raster, RwInt32 lockMode);
RwRaster *RwRasterUnlockPalette(RwRaster *raster);
RwBool RwRasterClear(RwInt32 pixelValue);
RwRaster *RwRasterPushContext(RwRaster *raster);
RwRaster *RwRasterPopContext(void);
RwRaster *RwRasterRenderScaled(RwRaster *raster, RwRect *rect);
RwRaster *RwRasterSubRaster(RwRaster *subRaster, RwRaster *raster, RwRect *rect);
RwRaster *RwRasterSetFromImage(RwRaster *raster, RwImage *image);
RwImage *RwImageRead(const RwChar *imageName);
RwImage *RwImageReadMaskedImage(const RwChar *imageName, const RwChar *maskname);
RwBool RwImageDestroy(RwImage *image);
RwInt32 RwImageGetWidth(const RwImage *image);
RwInt32 RwImageGetHeight(const RwImage *image);
RwInt32 RwImageGetDepth(const RwImage *image);
const RwChar *RwImageSetPath(const RwChar *path);
RwImage *RwImageFindRasterFormat(RwImage *ipImage, RwInt32 nRasterType, RwInt32 *npWidth, RwInt32 *npHeight, RwInt32 *npDepth, RwInt32 *npFormat);
RwImage *RwImageReadPNG(const RwChar *imageName);
RwImage *RwImageReadBMP(const RwChar *imageName);
RwBool RwImageRegisterImageFormat(const RwChar *extension, RwImageCallBackRead imageRead, RwImageCallBackWrite imageWrite);
RwTexture *RwTextureCreate(RwRaster *raster);
RwBool RwTextureDestroy(RwTexture *texture);
RwTexture *RwTextureRead(const RwChar *name, const RwChar *maskName);
RwChar *RwTextureGetName(RwTexture *texture);
RwTexture *RwTextureSetName(RwTexture *texture, const RwChar *name);
RwTexture *RwTextureSetMaskName(RwTexture *texture, const RwChar *maskName);
RwTexture *RwTextureSetFilterMode(RwTexture *texture, RwTextureFilterMode filtering);
RwTexDictionary *RwTexDictionaryCreate(void);
RwBool RwTexDictionaryDestroy(RwTexDictionary *dict);
RwTexture *RwTexDictionaryAddTexture(RwTexDictionary *dict, RwTexture *texture);
RwTexture *RwTexDictionaryRemoveTexture(RwTexture *texture);
RwTexture *RwTexDictionaryFindNamedTexture(RwTexDictionary *dict, const RwChar *name);
RwTexDictionary *RwTexDictionaryForAllTextures(RwTexDictionary *dict, RwTextureCallBack fpCallBack, void *pData);
RwTexDictionary *RwTexDictionaryGetCurrent(void);
RwTexDictionary *RwTexDictionarySetCurrent(RwTexDictionary *dict);
RwBool RpSkyTextureSetMipmapK(RwTexture *texture, RwReal K);
RwBool RpSkyTextureSetMipmapL(RwTexture *texture, RwInt32 L);

// RenderWare world
RpWorld *RpWorldCreate(RwBBox *boundingBox);
RwBool RpWorldPluginAttach(void);
const RwV3d *RpWorldGetOrigin(const RpWorld *world);
RpWorld *RpWorldAddCamera(RpWorld *world, RwCamera *camera);
RpWorld *RpWorldAddLight(RpWorld *world, RpLight *light);
RpWorld *RpWorldRemoveLight(RpWorld *world, RpLight *light);
RpWorld *RpWorldForAllWorldSectors(RpWorld *world, RpWorldSectorCallBack fpCallBack, void *pData);
RpWorld *RpWorldSectorGetWorld(const RpWorldSector *sector);
RpClump *RpClumpStreamRead(RwStream *stream);
#define RpClumpGetFrame(clump) ((RwFrame *) rwObjectGetParent(clump))
RwBool RpClumpDestroy(RpClump *clump);
RpClump *RpClumpRender(RpClump *clump);
RpClump *RpClumpForAllAtomics(RpClump *clump, RpAtomicCallBack callback, void *pData);
#define RpAtomicGetFrame(atomic) ((RwFrame *) rwObjectGetParent(atomic))
#define RpAtomicRender(atomic) ((atomic)->renderCallBack(atomic))
RpAtomic *RpAtomicSetFrame(RpAtomic *atomic, RwFrame *frame);
const RpGeometry *RpGeometryForAllMaterials(const RpGeometry *geometry, RpMaterialCallBack fpCallBack, void *pData);
RpMaterial *RpGeometryGetMaterial(const RpGeometry *geometry, RwInt32 matNum);
RpMaterial *RpMaterialSetSurfaceProperties(RpMaterial *material, const RwSurfaceProperties *surfaceProperties);
const RwSurfaceProperties *RpMaterialGetSurfaceProperties(const RpMaterial *material);
RpGeometry *_rpGeometrySetSurfaceProperties(RpGeometry *geometry, const RwSurfaceProperties *surfProps);
const RwSurfaceProperties *_rpGeometryGetSurfaceProperties(const RpGeometry *geometry);
RpLight *RpLightCreate(RwInt32 type);
RwBool RpLightDestroy(RpLight *light);
RpLight *RpLightSetColor(RpLight *light, const RwRGBAReal *color);
RpLight *RpLightSetFlags(RpLight *light, RwUInt32 flags);
RpLight *RpLightSetFrame(RpLight *light, RwFrame *frame);
RpWorld *RpLightGetWorld(const RpLight *light);

// RenderWare skin plug-in and toolkits
RwBool RpSkinPluginAttach(void);
RwBool RpSkinInitPipeline(void);
RpSkin *RpSkinAtomicGetSkin(RpAtomic *atomic);
RwBool RpSkinSetSkeleton(RpSkin *skin, RpSkinSkeleton *skeleton);
RpSkinSkeleton *RpSkinGetSkeleton(RpSkin *skin);
RpSkinSkeleton *RpSkinSkeletonCreate(RpSkin *skin);
RpSkinSkeleton *RpSkinSkeletonDestroy(RpSkin *skin);
RwBool RpSkeletonDestroy(RpSkinSkeleton *skeleton);
RwBool RpSkinSkeletonSetCurrentAnim(RpSkinSkeleton *skeleton, RpSkinAnim *anim);
RwBool RpSkinSetCurrentAnim(RpSkin *skin, RpSkinAnim *anim);
RwBool RpSkinSkeletonSetCurrentAnimTime(RpSkinSkeleton *skeleton, RwReal time);
RwBool RpSkinSkeletonAddAnimTime(RpSkinSkeleton *skeleton, RwReal time);
RwBool RpSkinSkeletonSubAnimTime(RpSkinSkeleton *skeleton, RwReal time);
RwBool RpSkinAddAnimTime(RpSkin *skin, RwReal time);
RwBool RpSkinSubAnimTime(RpSkin *skin, RwReal time);
RwBool RpSkinSkeletonBlend(RpSkinSkeleton *out, RpSkinSkeleton *in1, RpSkinSkeleton *in2, RwReal alpha);
void RpSkinFrameBlend(RpSkinFrame *out, RpSkinFrame *in1, RpSkinFrame *in2, RwReal alpha);
RwBool RpSkinUpdateMatrices(RpSkin *skin);
RwBool RpSkinAttachFrameToBone(RpSkin *skin, RwInt32 boneIndex, RwFrame *frame);
RwInt32 RpSkinBoneTagToBoneIndex(RpSkin *skin, RwInt32 tag);
RpSkinAnim *RpSkinAnimRead(const RwChar *filename);
RwBool RpSkinAnimDestroy(RpSkinAnim *anim);
RtQuat *RtQuatRotate(RtQuat *quat, const RwV3d *axis, RwReal angle, RwOpCombineType combineOp);
RtCharset *RtCharsetCreate(const RwRGBA *foreGround, const RwRGBA *backGround);
RwBool RtCharsetDestroy(RtCharset *charSet);
RtCharset *RtCharsetSetColors(RtCharset *charSet, const RwRGBA *foreGround, const RwRGBA *backGround);

// <stdarg.h>, for the three functions of the game with "..."
#define va_start(ap, last) __builtin_stdarg_start(ap, last)
#define va_arg(ap, type) __builtin_va_arg(ap, type)
#define va_end(ap)

// The steps of the memory card (mc.focus). The names are the original's: game_MCprintSeq has them as text, in this order. The debug
// info has no enum with them, so they were probably #defines; that they are an enum here is our choice
enum {
    FOCUS_INIT = 0,
    FOCUS_SELECT_SLOT,
    FOCUS_SELECT_FILE,
    FOCUS_CHECK_INCARD,
    FOCUS_CHECK_SLOT,
    FOCUS_CHECK_DIR,
    FOCUS_CHECK_ICON,
    FOCUS_CHECK_FILE,
    FOCUS_CHECK_FILE_EXIST,
    FOCUS_CHECK_END_SAVE,
    FOCUS_CHECK_CARDCHANGE,
    FOCUS_CONFIRM_EXIT_SAVE,
    FOCUS_CONFIRM_EXIT_LOAD,
    FOCUS_CONFIRM_FORMAT,
    FOCUS_CONFIRM_NEW_SYSFILE,
    FOCUS_CONFIRM_NEWFILE,
    FOCUS_CONFIRM_OVERWRITE_SYSFILE,
    FOCUS_CONFIRM_OVERWRITE,
    FOCUS_CONFIRM_LOAD,
    FOCUS_ERR_NOCARD,
    FOCUS_ERR_NOFORMAT,
    FOCUS_ERR_NOSPACE_FILE,
    FOCUS_ERR_NOSPACE,
    FOCUS_ERR_NOFILE,
    FOCUS_ERR_BADCARD,
    FOCUS_ERR_FORMAT,
    FOCUS_ERR_SYNC,
    FOCUS_ERR_MAKENEWDATA,
    FOCUS_ERR_SAVE,
    FOCUS_ERR_LOAD,
    FOCUS_ERR_CANNOT_SYSLOAD,
    FOCUS_IN_FORMAT,
    FOCUS_IN_SAVE,
    FOCUS_IN_LOAD,
    FOCUS_IN_MAKENEWDATA,
    FOCUS_END_FORMAT,
    FOCUS_END_MAKENEWDATA,
    FOCUS_END_SAVE,
    FOCUS_END_LOAD,
    FOCUS_FINISH,
    FOCUS_CHECK_NOCARD_BOOT,
    FOCUS_ERR_NOCARD_BOOT,
    FOCUS_CONFIRM_NOCARD_BOOT,
    FOCUS_CHECK_NOSPACE_BOOT,
    FOCUS_ERR_NOSPACE_BOOT,
    FOCUS_CONFIRM_NOSPACE_BOOT,
    FOCUS_CHECKING_CARDCHANGE,
    FOCUS_CONFIRM_NOCARD,
    FOCUS_CONFIRM_NOSPACE,
    FOCUS_ERR_NOSYSFILE,
    FOCUS_ERR_CANNOT_LOAD,
    FOCUS_CONFIRM_INVALID_CARD_BOOT
};

// The game's own macros: expressions that repeat so often, and so exactly, that there must have been one. The names are ours;
// the original's aren't recorded. MIN and MAX compare with <= and >=, and the game puts the limit first:
// MIN(1.0f, MAX(0.0f, x))
#define MIN(a, b) ((a) <= (b) ? (a) : (b))
#define MAX(a, b) ((a) >= (b) ? (a) : (b))

// The sign of a float: -1, 0 or 1. ai/ also turns a sign into the course that ai_SetCheckParam takes: 1 for plus, 2 for minus
#define SIGN(x) ((x) < 0 ? -1 : (x) > 0 ? 1 : 0)
#define SIGN2COURSE(s) ((s) == 0 ? 0 : (s) < 0 ? 2 : 1)

// For floats only in ai/, where the rest of the game calls fabsf; for ints in game_drw.c and game_boy.c
#define ABS(x) ((x) > 0 ? (x) : -(x))

#define DEG2RAD(x) ((x) * 3.1415927f / 180.0f)
#define RAD2DEG(x) ((x) * 180.0f / 3.1415927f)

// The value of a hexadecimal digit, or 0; and a colour as the word that the graphics memory has
#define HEX2INT(c) \
    ((c) >= '0' && (c) <= '9' ? (c) - '0' \
        : (c) >= 'a' && (c) <= 'f' ? (c) - 'a' + 10 : (c) >= 'A' && (c) <= 'F' ? (c) - 'A' + 10 : 0)
#define COLOR2INT(c) ((c)->red | ((c)->green << 8) | ((c)->blue << 16) | ((c)->alpha << 24))

// A number of two digits to and from the form of the clock, one digit in four bits. Only in SetPanelField, 6 times each
#define INT2BCD(x) ((((x) / 10 % 10) << 4) + (x) % 10)
#define BCD2INT(x) (((x) >> 4) % 10 * 10 + ((x) & 0xF))

// The game never uses the lowest five bits of a random number: RANDOM() % n
#define RANDOM() (RND_Generate(0) >> 5)

// Only in ai/, where it fits every random number: 0 to n, both included
#define RANDOM_TO(n) (RANDOM() % (int) ((n) + 1))

// Of a PLYR: which way they face, 1 at the near end and -1 at the other, and the side of the racket hand, 1 right and -1 left.
// 0.05f * END_SIGN(plyr) gives the `? 0.05f : -0.05f` that the compiler makes of it
#define END_SIGN(plyr) ((plyr)->end == 0 ? 1 : -1)
#define HAND_SIGN(plyr) ((plyr)->save.lefty ? -1 : 1)

// The zoom for an angle of view in degrees
#define FOV2FOCUS(deg) (1.0f / tanf(DEG2RAD((deg) * 0.5f)))

// Of a ScoreInfo: 1 if the next point is played from the left (advantage) court, and the index of the current set
#define ADVANTAGE_COURT(s) (((s)->point[0] + (s)->point[1]) & 1)
#define CURRENT_SET(s) ((s)->set_cnt[0] + (s)->set_cnt[1])

// The animation is a shot: a stroke, volley or smash, or 241 to 245. 233 to 240 are the services. Only in game_anm.c, 9 times
#define IS_SHOT_ANIM(i) ((i) >= 70 && (i) < 246 && ((i) < 233 || (i) >= 241))

// The rally is over. Only in game_trn.c, 22 times, four of them behind a test of bound_cnt that makes its last part pointless
#define BALL_DEAD(game) ((game)->ball.wall_reflect || (game)->ball.stat == 5 || (game)->ball.bound_cnt >= 3)

#define SET_VECTOR(v, vx, vy, vz) ((v)->x = (vx), (v)->y = (vy), (v)->z = (vz))
#define SET_COLOR(c, r, g, b, a) ((c)->red = (r), (c)->green = (g), (c)->blue = (b), (c)->alpha = (a))

// assert() with the line it was on in the original file, which the code contains
#define assert_line(e, line) ((e) ? (void) 0 : __assert(__FILE__, line, #e))

// This release runs at 50 frames a second, the American one of Hard Hitter 2 at 60. What was a frame count or a speed for each frame there stands
// here scaled, all through the tables of the animations and shots: 1600.0f became 1919.9999f, which the product gives with this compiler, as it cuts
// off, and frame counts are cut off too (117 became 97). So the original had something like these two. Their names are ours.
#define PAL_FRAMES(n) ((n) * 50 / 60)
#define PAL_SPEED(x) ((x) * (60.0f / 50.0f))

#endif
