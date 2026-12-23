// utl.c -- helpers for everything: models and their materials, projection to the screen, textures from BMP, PNG and
// TIM2 files, screen shots, and rasters
//
// The textures of the UTL_PreLoad functions are also entered in utl_tex and utl_raster, so that UTL_ReleasePreLoadTex
// can free them all.

#include "common.h"

static void patch_mask(RwImage *image, int num);

float utl_cent_x;                               // half of the screen's width and height
float utl_cent_y;
char *utl_dmy_file_list_buf;
char *utl_dmy_file_list[256];                   // points into utl_dmy_file_list_buf, 128 characters each
int utl_dmy_file_num;
int utl_dmy_file_max;
static int utl_capture_no;
static char utl_tex_path[128];
static BOOL utl_capture_wait_flag;
static void *utl_image_buf;
static int utl_prelit_mem_num;
static void *utl_prelit_mem[64];
RwTexture *utl_tex[512];
RwRaster *utl_raster[512];
static int utl_tex_num;
static RwTexture *mat_tex_buf[256];             // what UTL_RemoveDffTex took away
static RwRGBA utl_mat_col_buf[256];             // the colours before UTL_AtomicColorChange
static int utl_mat_col_buf_idx;
static int utl_geo_flags;

/*
================
utl_AtomicAlphaChangeCallBack

data points to an int, of which the lowest byte is used
================
*/
RpMaterial *utl_AtomicAlphaChangeCallBack(RpMaterial *material, void *data)
{
    material->color.alpha = *(RwUInt8 *) data;
    return material;
}

/*
================
UTL_AtomicAlphaChange

Sets the alpha of all materials
================
*/
RpAtomic *UTL_AtomicAlphaChange(RpAtomic *atomic, int alpha)
{
    RpGeometry *geom;
    static int data;

    data = alpha;
    geom = atomic->geometry;
    RpGeometrySetFlags(geom, geom->object.flags | rpGEOMETRYMODULATEMATERIALCOLOR);
    RpGeometryForAllMaterials(geom, utl_AtomicAlphaChangeCallBack, &data);

    return atomic;
}

/*
================
utl_AtomicColorChangeCallBack

Sets the colour of a material and keeps the old one
================
*/
RpMaterial *utl_AtomicColorChangeCallBack(RpMaterial *material, void *data)
{
    utl_mat_col_buf[utl_mat_col_buf_idx++] = material->color;
    material->color = *(RwRGBA *) data;
    return material;
}

/*
================
UTL_AtomicColorChange

Sets the colour of all materials. data is an RwRGBA. UTL_RecoverAtomicColor puts the old ones back, but only for the
last atomic
================
*/
RpAtomic *UTL_AtomicColorChange(RpAtomic *atomic, void *data)
{
    RpGeometry *geo;

    geo = atomic->geometry;
    utl_mat_col_buf_idx = 0;
    utl_geo_flags = geo->object.flags;
    RpGeometrySetFlags(geo, utl_geo_flags | rpGEOMETRYMODULATEMATERIALCOLOR);
    RpGeometryForAllMaterials(geo, utl_AtomicColorChangeCallBack, data);

    return atomic;
}

/*
================
utl_RecoverAtomicColorCallBack
================
*/
RpMaterial *utl_RecoverAtomicColorCallBack(RpMaterial *material, void *data)
{
    material->color = utl_mat_col_buf[utl_mat_col_buf_idx++];
    return material;
}

/*
================
UTL_RecoverAtomicColor

Undoes UTL_AtomicColorChange
================
*/
RpAtomic *UTL_RecoverAtomicColor(RpAtomic *atomic)
{
    RpGeometry *geo;

    geo = atomic->geometry;
    utl_mat_col_buf_idx = 0;
    RpGeometrySetFlags(geo, utl_geo_flags);
    RpGeometryForAllMaterials(geo, utl_RecoverAtomicColorCallBack, NULL);

    return atomic;
}

/*
================
utl_AtomicSetSurfacePropertiesCallBack

data points to an RwSurfaceProperties
================
*/
RpMaterial *utl_AtomicSetSurfacePropertiesCallBack(RpMaterial *material, void *data)
{
    RpMaterialSetSurfaceProperties(material, data);
    return material;
}

/*
================
UTL_AtomicSetSurfaceProperties

Sets how all materials of an atomic reflect light. data points to an RwSurfaceProperties
================
*/
RpAtomic *UTL_AtomicSetSurfaceProperties(RpAtomic *atomic, void *data)
{
    RpGeometry *geo;

    geo = atomic->geometry;
    if (geo) {
        RpGeometryForAllMaterials(geo, utl_AtomicSetSurfacePropertiesCallBack, data);
    }
    return atomic;
}

/*
================
UTL_ClumpSetSurfaceProperties

The same for all atomics of a clump. Not used
================
*/
RpClump *UTL_ClumpSetSurfaceProperties(RpClump *clump, void *data)
{
    RpClumpForAllAtomics(clump, UTL_AtomicSetSurfaceProperties, data);

    return clump;
}

/*
================
UTL_AtomicGetSurfaceProperties

Returns those of the first material. Not used
================
*/
RwSurfaceProperties *UTL_AtomicGetSurfaceProperties(RpAtomic *atomic)
{
    RpGeometry *geo;

    geo = atomic->geometry;
    return (RwSurfaceProperties *) RpMaterialGetSurfaceProperties(RpGeometryGetMaterial(geo, 0));
}

/*
================
UTL_ChangeAlpha

Sets the alpha of all materials of a clump
================
*/
void UTL_ChangeAlpha(RpClump *clump, int alpha)
{
    RpClumpForAllAtomics(clump, UTL_AtomicAlphaChange, (void *) alpha);
}

/*
================
UTL_ChangeColor

Sets the colour of all materials of a clump
================
*/
void UTL_ChangeColor(RpClump *clump, MagCol *col)
{
    RpClumpForAllAtomics(clump, UTL_AtomicColorChange, col);
}

/*
================
UTL_ReadClump

Loads a clump from a DFF file. RenderWare looks for its textures in the folder of the file. Returns NULL if that fails
================
*/
RpClump *UTL_ReadClump(char *fname)
{
    RwStream *stream;
    RpClump *clump;
    int i;
    int j;

    stream = Cdrom_RwStreamOpen(rwSTREAMFILENAME, rwSTREAMREAD, fname);
    if (!stream) {
        return NULL;
    } else if (RwStreamFindChunk(stream, rwID_CLUMP, NULL, NULL)) {
        strcpy(utl_tex_path, fname);
        for (i = j = 0; utl_tex_path[i]; i++) {
            if (utl_tex_path[i] == '/' || utl_tex_path[i] == '\\') {
                j = i;
            }
        }

        if (j == 0) {
            utl_tex_path[j++] = '.';
        }
        utl_tex_path[j++] = '/';
        utl_tex_path[j] = '\0';
        RwImageSetPath(utl_tex_path);
        clump = RpClumpStreamRead(stream);
    } else {
        clump = NULL;
    }
    Cdrom_RwStreamClose(stream, fname);

    return clump;
}

/*
================
UTL_WorldTranslate

Moves a matrix by the origin of the world
================
*/
void UTL_WorldTranslate(MagMtx *matrix)
{
    RwMatrixTranslate(matrix, RpWorldGetOrigin(Rwutl_GetWorld()), rwCOMBINEPRECONCAT);
}

/*
================
UTL_RwCameraFrustumTestSphere

Tests a sphere of radius 1 at p against the current camera.
guess: a bug, because RenderWare takes a position in the world, and this gives it one in the coordinates of the camera
================
*/
RwFrustumTestResult UTL_RwCameraFrustumTestSphere(MagVec *p)
{
    RwCamera *camera;
    RwSphere Sphere;

    camera = RwCameraGetCurrentCamera();
    Sphere.radius = 1.0f;
    UTL_TransRWCoord(&Sphere.center, p);
    return RwCameraFrustumTestSphere(camera, &Sphere);
}

/*
================
UTL_TransRWCoord

Transforms a position in the world into the coordinates of the current camera
================
*/
void UTL_TransRWCoord(MagVec *dst, MagVec *pos)
{
    Cam *cam;
    RpWorld *world;

    cam = CAM_GetCurrent();
    world = RwCameraGetWorld(cam->rw_cam);
    RwV3dAdd(dst, pos, RpWorldGetOrigin(world));
    RwV3dTransformPoints(dst, dst, 1, &cam->inv_mtx);
}

/*
================
UTL_Trans2D

Projects a position in the coordinates of the camera to the screen. 0, 0 is the middle. z stays
================
*/
void UTL_Trans2D(MagVec *dst, MagVec *src)
{
    RwCamera *rw_cam;
    RwV2d *v;

    rw_cam = RwCameraGetCurrentCamera();
    if (!rw_cam) {
        rw_cam = CAM_GetCurrent()->rw_cam;
    }
    v = RwCameraGetViewWindow(rw_cam);
    if (fabsf(src->z) == 0.0f) {
        dst->x = dst->y = 0.0f;
    } else {
        dst->x = utl_cent_x * src->x / (-src->z * v->x);
        dst->y = utl_cent_y * src->y / (-src->z * v->y);
    }
    dst->z = src->z;
}

/*
================
UTL_GetCamScale

Returns the size on the screen, in pixels, of one unit at the distance z from the camera
================
*/
float UTL_GetCamScale(float z)
{
    RwCamera *rw_cam;
    RwV2d *v;

    rw_cam = RwCameraGetCurrentCamera();
    if (!rw_cam) {
        rw_cam = CAM_GetCurrent()->rw_cam;
    }
    v = RwCameraGetViewWindow(rw_cam);
    if (z == 0.0f) {
        return 0.0f;
    } else {
        return utl_cent_x / (fabsf(z) * v->x);
    }
}

/*
================
UTL_IsInScreen

Tests a sphere at p with radius r. Returns 3 if it is on the screen, 2 if its centre is, 1 if a part of it is, or 0. It
is also 0 if the centre is nearer than near_z
================
*/
int UTL_IsInScreen(MagVec *p, float r, float near_z)
{
    MagVec v;
    float x;
    float y;

    UTL_TransRWCoord(&v, p);
    UTL_Trans2D(&v, &v);
    x = fabsf(v.x);
    y = fabsf(v.y);
    r *= UTL_GetCamScale(v.z);
    if (v.z <= near_z) {
        return 0;
    } else if (x + r < utl_cent_x && y + r < utl_cent_y) {
        return 3;
    } else if (x < utl_cent_x && y < utl_cent_y) {
        return 2;
    } else if (x - r < utl_cent_x && y - r < utl_cent_y) {
        return 1;
    } else {
        return 0;
    }
}

/*
================
UTL_Adj180

Brings an angle in degrees into the range from -180 to 180, without 180
================
*/
float UTL_Adj180(float r)
{
    while (r >= 180.0f) {
        r -= 360.0f;
    }
    while (r < -180.0f) {
        r += 360.0f;
    }
    return r;
}

/*
================
UTL_Adj180XYZ
================
*/
void UTL_Adj180XYZ(MagVec *v)
{
    v->x = UTL_Adj180(v->x);
    v->y = UTL_Adj180(v->y);
    v->z = UTL_Adj180(v->z);
}

/*
================
UTL_SwapInt
================
*/
void UTL_SwapInt(int *a, int *b)
{
    int c;

    c = *a;
    *a = *b;
    *b = c;
}

/*
================
UTL_GetRotY

Returns the angle about the y axis of the direction x, z, in degrees
================
*/
float UTL_GetRotY(float x, float z)
{
    return -RAD2DEG(atan2f(x, -z));
}

/*
================
UTL_InitMdul

cent_x and cent_y are half of the screen's width and height
================
*/
void UTL_InitMdul(float cent_x, float cent_y)
{
    utl_cent_x = cent_x;
    utl_cent_y = cent_y;
    utl_tex_num = 0;
    utl_prelit_mem_num = 0;
    utl_capture_wait_flag = FALSE;
}

/*
================
UTL_GetPnt2LineDistance

Returns the distance of a point from the line through v0 and v1
================
*/
float UTL_GetPnt2LineDistance(MagVec *pnt, MagVec *v0, MagVec *v1)
{
    MagVec v;

    UTL_GetPnt2LineVertical(&v, pnt, v0, v1);
    return Magvec_GetSizeVector(&v);
}

/*
================
UTL_GetPnt2LineVertical

Gives the vector from a point to the nearest point on the line through v0 and v1
================
*/
void UTL_GetPnt2LineVertical(MagVec *dst, MagVec *pnt, MagVec *v0, MagVec *v1)
{
    MagVec b;
    MagVec v;
    MagVec v2;
    float bs;
    float f;

    RwV3dSub(&b, v1, v0);
    bs = b.x * b.x + b.y * b.y + b.z * b.z;
    RwV3dSub(&v2, pnt, v0);
    f = (v2.x * b.x + v2.y * b.y + v2.z * b.z) / bs;
    RwV3dScale(&v, &b, f);
    RwV3dAdd(&v, &v, v0);
    RwV3dSub(&v, &v, pnt);
    *dst = v;
}

/*
================
UTL_GetCrossPntOfLineAndCircle

Finds the points c1 and c2 where the line through pp and p crosses a circle, on the ground. Returns the distance of the
centre from the line. If it is larger than r, c1 and c2 aren't set
================
*/
float UTL_GetCrossPntOfLineAndCircle(MagVec *c1, MagVec *c2, MagVec *p, MagVec *pp, MagVec *center, float r)
{
    float ang;
    float dist;
    float x;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    MagVec v;
    MagVec v2;
    MagMtx mtx;

    ang = RAD2DEG(atan2f(p->z - pp->z, p->x - pp->x));

    Magmtx_InitMatrix(&mtx);
    Magmtx_RotateY(&mtx, -ang);
    SET_VECTOR(&v, -center->x, 0.0f, -center->z);
    Magmtx_Translate(&mtx, &v);
    SET_VECTOR(&v2, p->x, 0.0f, p->z);
    Magmtx_Transform(&mtx, &v2, &v2);

    dist = fabsf(v2.z);
    if (dist > r) {
        return dist;
    }
    SET_VECTOR(&v, sqrtf(r * r - dist * dist), 0.0f, 0.0f);

    Magmtx_InitMatrix(&mtx);
    SET_VECTOR(&v2, center->x, 0.0f, center->z);
    Magmtx_Translate(&mtx, &v2);
    Magmtx_RotateY(&mtx, ang);
    Magmtx_Transform(&mtx, c1, &v);
    v.x *= -1.0f;
    Magmtx_Transform(&mtx, c2, &v);

    return dist;
}

/*
================
UTL_Read16BitBmpTex

Loads a picture into a new raster, with its alpha from the picture mask_fname if there is one. The raster is NULL if
that fails
================
*/
void UTL_Read16BitBmpTex(RwRaster **raster, char *path, char *fname, char *mask_fname)
{
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int width;
    int height;
    int depth;
    int format;
    RwImage *image;

    RwImageSetPath(path);
    if (mask_fname) {
        image = RwImageReadMaskedImage(fname, mask_fname);
    } else {
        image = RwImageRead(fname);
    }

    if (!image) {
        *raster = NULL;
        return;
    }

    width = RwImageGetWidth(image);
    height = RwImageGetHeight(image);
    depth = RwImageGetDepth(image);
    image = RwImageFindRasterFormat(image, rwRASTERTYPETEXTURE, &width, &height, &depth, &format);
    *raster = RwRasterCreate(width, height, depth, rwRASTERTYPETEXTURE);
    *raster = RwRasterSetFromImage(*raster, image);

    if (!RwImageDestroy(image)) {
        DBG_FatalErr("image destroy error", NULL, NULL, NULL);
    }
}

/*
================
UTL_InitDmyFileList

Makes room for a list of up to 256 files for Cdrom_SetDummyFileList. Returns -1 if file_max is larger
================
*/
int UTL_InitDmyFileList(int file_max)
{
    int i;
    int mt;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    if (file_max > 256) {
        return -1;
    }
    utl_dmy_file_list_buf = Mem_AllocWithType(-3, file_max * 128);
    memset(utl_dmy_file_list_buf, 0, file_max * 128);
    for (i = 0; i < file_max; i++) {
        utl_dmy_file_list[i] = &utl_dmy_file_list_buf[i * 128];
    }
    utl_dmy_file_num = 0;
    utl_dmy_file_max = file_max;
    return 0;
}

/*
================
UTL_TermDmyFileList
================
*/
void UTL_TermDmyFileList(void)
{
    int i;

    Mem_Free(utl_dmy_file_list_buf);
    utl_dmy_file_list_buf = NULL;
    for (i = 0; i < utl_dmy_file_max; i++) {
        utl_dmy_file_list[i] = NULL;
    }
    utl_dmy_file_num = 0;
    Cdrom_SetDummyFileList(NULL);
}

/*
================
UTL_AddDmyFileList

Returns -1 if the list is full or the name has 128 characters or more
================
*/
int UTL_AddDmyFileList(char *str)
{
    if (utl_dmy_file_num < utl_dmy_file_max) {
        if (strlen(str) >= 128) {
            return -1;
        }
        strcpy(utl_dmy_file_list[utl_dmy_file_num], str);
        utl_dmy_file_num++;
        return 0;
    }
    return -1;
}

/*
================
UTL_SetDmyFileList

Ends the list with an empty name and passes it on.
BUG: a full list has no room for that name. The pointer behind it is NULL, or after 256 files belongs to another
variable
================
*/
void UTL_SetDmyFileList(void)
{
    if (utl_dmy_file_num > 0) {
        strcpy(utl_dmy_file_list[utl_dmy_file_num], "");
        Cdrom_SetDummyFileList(utl_dmy_file_list);
    } else {
        Cdrom_SetDummyFileList(NULL);
    }
}

/*
================
UTL_GetAlphaBlendStr

Returns the name of a blend mode of RenderWare
================
*/
char *UTL_GetAlphaBlendStr(int no)
{
    static char *blend_str[13] = {
        "BLENDNABLEND",
        "BLENDZERO          (0,    0,    0,    0   )",
        "BLENDONE           (1,    1,    1,    1   )",
        "BLENDSRCCOLOR      (Rs,   Gs,   Bs,   As  )",
        "BLENDINVSRCCOLOR   (1-Rs, -1Gs, 1-Bs, 1-As)",
        "BLENDSRCALPHA      (As,   As,   As,   As  )",
        "BLENDINVSRCALPHA   (1-As, 1-As, 1-As, 1-As)",
        "BLENDDESTALPHA     (Ad,   Ad,   Ad,   Ad  )",
        "BLENDINVDESTALPHA  (1-Ad, 1-Ad, 1-Ad, -1Ad)",
        "BLENDDESTCOLOR     (Rd,   Gd,   Bd,   Ad  )",
        "BLENDINVDESTCOLOR  (1-Rd, 1-Gd, 1-Bd, 1-Ad)",
        "BLENDSRCALPHASAT   (f,    f,    f,    1   )  f = min (As, 1-Ad)",
        ""
    };

    if (no >= 12) {
        no = 12;
    }
    return blend_str[no];
}

/*
================
UTL_InitCaptureNo

Sets the number in the name of the next screen shot
================
*/
void UTL_InitCaptureNo(int no)
{
    utl_capture_no = no;
}

/*
================
UTL_Capture

Writes a screen shot to the host computer as a BMP file, under the next number that isn't taken
================
*/
void UTL_Capture(void)
{
    static char bmp_header[54] = {
        'B', 'M',
        0x36, 0x20, 0x0D, 0x00,    // size of the file. BUG: this and the size below are for 448 lines
        0, 0, 0, 0,
        54, 0, 0, 0,               // where the picture starts
        40, 0, 0, 0,               // size of the rest of the header
        0x80, 0x02, 0, 0,          // 640
        0x00, 0x02, 0, 0,          // by 512
        1, 0,
        24, 0,                     // bits per pixel
        0, 0, 0, 0,
        0x00, 0x20, 0x0D, 0x00,    // size of the picture
        0x13, 0x0B, 0, 0,          // 2835 pixels per metre
        0x13, 0x0B, 0, 0,
        0, 0, 0, 0,
        0, 0, 0, 0
    };
    sceGsStoreImage sp;
    u_long128 *image_buf;
    char *write_buf;
    char *s;
    char *d;
    unsigned int m;
    int i;
    int j;
    int alloc;
    int fd;
    char fname[128];
    sceDmaChan *dmach;

    MAIN_WaitVSync(10);
    dmach = sceDmaGetChan(1);
    sceDmaSync(dmach, 0, 100000);
    alloc = 0;
    m = (unsigned int) Mem_AllocWithType(-11, 640 * 512 * 3 + 128);
    alloc = 1;
    if (m == 0) {
        return;
    }
    write_buf = Mem_AllocWithType(-11, 640 * 512 * 3 + 128);
    if (!write_buf) {
        Mem_Free((void *) m);
        return;
    }
    image_buf = (u_long128 *) (m & 0x7FFFFFF0);
    sceGsSetDefStoreImage(&sp, 0, 10, 1, 0, 0, 640, 512);
    MAIN_WaitVSync(10);
    FlushCache(0);
    MAIN_WaitVSync(10);
    sceGsExecStoreImage(&sp, image_buf);
    MAIN_WaitVSync(10);
    sceGsSyncPath(0, 0);

    for (;; utl_capture_no++) {
        sprintf(fname, "host0:shot%04d.bmp", utl_capture_no);
        fd = sceOpen(fname, 1);    // for reading
        if (fd < 0) {
            break;
        }
        sceClose(fd);
    }
    fd = sceOpen(fname, 0x602);    // for writing, as a new file
    if (fd < 0) {                  // BUG: the memory isn't freed here
        return;
    }

    memcpy(write_buf, bmp_header, 54);
    s = (char *) image_buf;
    d = write_buf + 54 + 640 * 3 * 511;    // the last line comes first in the file
    for (i = 0; i < 512; i++) {
        for (j = 0; j < 640; j++) {
            d[2] = s[0];
            d[1] = s[1];
            d[0] = s[2];
            s += 3;
            d += 3;
        }
        d -= 640 * 3 * 2;
    }
    sceWrite(fd, write_buf, 54 + 640 * 512 * 3);
    sceClose(fd);
    Mem_Free(write_buf);
    if (alloc) {
        Mem_Free((void *) m);
    }
    MAIN_WaitVSync(10);

    utl_capture_no++;
}

/*
================
UTL_CaptureRaw

Writes a screen shot to the host computer as it is in the graphics memory: 640 by 512 pixels of 3 bytes
================
*/
void UTL_CaptureRaw(void)
{
    sceGsStoreImage sp;
    u_long128 *image_buf;
    unsigned int m;
    u_int fd;
    char fname[128];
    sceDmaChan *dmach;

    MAIN_WaitVSync(10);
    dmach = sceDmaGetChan(1);
    sceDmaSync(dmach, 0, 100000);
    m = (unsigned int) Mem_AllocWithType(-11, 640 * 512 * 3 + 128);
    if (m == 0) {
        return;
    }
    image_buf = (u_long128 *) (m & 0x7FFFFFF0);
    sceGsSetDefStoreImage(&sp, 0, 10, 1, 0, 0, 640, 512);
    MAIN_WaitVSync(10);
    FlushCache(0);
    MAIN_WaitVSync(10);
    sceGsExecStoreImage(&sp, image_buf);
    MAIN_WaitVSync(10);
    sceGsSyncPath(0, 0);
    sprintf(fname, "host0:/home/tennis/tmp/capture/image%02d.raw", utl_capture_no);
    if ((fd = sceOpen(fname, 0x602)) == -1) {    // BUG: the memory isn't freed here
        return;
    }
    sceWrite(fd, image_buf, 640 * 512 * 3);
    sceClose(fd);
    Mem_Free((void *) m);
    MAIN_WaitVSync(10);
    utl_capture_no++;
}

/*
================
UTL_CaptureRawMem

Starts to copy the screen to buf. UTL_CaptureChk waits for the end. Returns -1 if the DMA is still busy after 3 frames
================
*/
int UTL_CaptureRawMem(void *buf)
{
    sceGsStoreImage sp;
    u_long128 *image_buf;
    sceDmaChan *dmach0;
    sceDmaChan *dmach1;
    sceDmaChan *dmach2;
    int i;
    int j;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    image_buf = (u_long128 *) ((int) buf & 0x7FFFFFF0);
    GsSetDefStoreImage(&sp, 0, 10, 1, 0, 0, 640, 512);
    dmach0 = sceDmaGetChan(0);
    dmach1 = sceDmaGetChan(1);
    dmach2 = sceDmaGetChan(2);
    for (i = 0; i < 3; i++) {
        MAIN_WaitVSync(1);
        if (!sceDmaSync(dmach0, 1, 0)) {
            if (!sceDmaSync(dmach1, 1, 0)) {
                if (!sceDmaSync(dmach2, 1, 0)) {
                    break;
                }
            }
        }
    }
    if (i < 3) {
        FlushCache(0);
        if (!GsExecStoreImage(&sp, image_buf)) {
            utl_capture_wait_flag = TRUE;
            utl_image_buf = image_buf;
            return 0;
        }
        utl_capture_wait_flag = FALSE;
        utl_image_buf = NULL;

        return -1;
    } else {
        return -1;
    }
}

/*
================
UTL_CaptureChk

Returns the picture of UTL_CaptureRawMem when it is there, or NULL
================
*/
void *UTL_CaptureChk(void)
{
    if (utl_capture_wait_flag) {
        utl_capture_wait_flag = FALSE;
        if (GsSyncStoreImage(0) < 0) {
            return NULL;
        }
        return utl_image_buf;
    } else {
        return NULL;
    }
}

/*
================
UTL_MemAlloc

Allocates memory with both types, which stay set. Stops the game if there is no memory left
================
*/
void *UTL_MemAlloc(int type, int type2, int size)
{
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    void *p;

    Mem_SetType(type);
    Mem_SetType2(type2);
    p = Mem_Alloc(size);
    if (!p) {
        Mem_DispInfo(-99, -99, 0, 1, NULL, NULL);

        while (1) {
        }
    }
    return p;
}

/*
================
UTL_DrwClumpSclV

Draws a clump at p, turned by r and scaled by s. Each may be NULL. sdw_mtx, if there is one, is applied after them.
Returns -1 if the clump is incomplete
================
*/
int UTL_DrwClumpSclV(RpClump *clump, MagVec *p, MagVec *r, MagVec *s, MagMtx *sdw_mtx)
{
    RwFrame *frame;
    MagMtx *mtx;

    if (clump) {
        frame = RpClumpGetFrame(clump);
        if (frame) {
            mtx = RwFrameGetMatrix(frame);
            if (mtx) {
                Magmtx_InitMatrix(mtx);
                if (sdw_mtx) {
                    Magmtx_Multiply(mtx, mtx, sdw_mtx);
                }
                UTL_WorldTranslate(mtx);
                if (p) {
                    Magmtx_Translate(mtx, p);
                }
                if (r) {
                    Magmtx_RotateZXY(mtx, r);
                }
                if (s) {
                    Magmtx_ScaleV(mtx, s);
                }
                RwMatrixUpdate(mtx);
                RwFrameUpdateObjects(frame);
                RpClumpRender(clump);
                return 0;
            }
        }
    }
    return -1;
}

/*
================
UTL_DrwClumpK

Draws a clump at p, turned by r and scaled by k. p and r may be NULL
================
*/
int UTL_DrwClumpK(RpClump *clump, MagVec *p, MagVec *r, float k)
{
    RwFrame *frame;
    MagMtx *mtx;

    if (clump) {
        frame = RpClumpGetFrame(clump);
        if (frame) {
            mtx = RwFrameGetMatrix(frame);
            if (mtx) {
                Magmtx_InitMatrix(mtx);
                UTL_WorldTranslate(mtx);
                if (p) {
                    Magmtx_Translate(mtx, p);
                }
                if (r) {
                    Magmtx_RotateZXY(mtx, r);
                }
                Magmtx_Scale(mtx, k);
                RwMatrixUpdate(mtx);
                RwFrameUpdateObjects(frame);
                RpClumpRender(clump);
                return 0;
            }
        }
    }
    return -1;
}

/*
================
UTL_DrwClump
================
*/
int UTL_DrwClump(RpClump *clump, MagVec *p, MagVec *r)
{
    return UTL_DrwClumpK(clump, p, r, 1.0f);
}

/*
================
UTL_DrwClumpDirectional

Draws a clump at p, turned into the direction dir and scaled by scl. p and dir may be NULL
================
*/
int UTL_DrwClumpDirectional(RpClump *clump, MagVec *p, MagVec *dir, float scl)
{
    RwFrame *frame;
    MagMtx *mtx;

    frame = RpClumpGetFrame(clump);
    if (frame) {
        mtx = RwFrameGetMatrix(frame);
        if (mtx) {
            Magmtx_InitMatrix(mtx);
            UTL_WorldTranslate(mtx);
            if (p) {
                Magmtx_Translate(mtx, p);
            }
            if (dir) {
                Magmtx_TurnVMatrix(mtx, dir);
            }
            Magmtx_Scale(mtx, scl);
            RwMatrixUpdate(mtx);
            RwFrameUpdateObjects(frame);
            RpClumpRender(clump);
            return 0;
        }
    }
    return -1;
}

/*
================
UTL_DispErrFunc

Shows the message of a fatal error (see DBG_SetErrCbFunc). NOTE: the original doesn't pass on the three arguments, so
numbers in the message are wrong
================
*/
void UTL_DispErrFunc(char *str, void *var1, void *var2, void *var3)
{
    CAM_Begin();
    DBG_FontPrint(NULL, 40, 40, str);
    CAM_End();
    CAM_ShowRaster();
}

/*
================
utl_ChangeBspTexFliterCB
================
*/
RpWorldSector *utl_ChangeBspTexFliterCB(RpWorldSector *sector, void *data)
{
    RpMaterialList *matList;
    RwTexture *tex;
    TexConvTbl *tbl;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int i;
    int n;
    int m;

    matList = &RpWorldSectorGetWorld(sector)->matList;
    n = sector->numPolygons;
    for (i = 0; i < n; i++) {
        m = sector->matListWindowBase + sector->polygons[i].matIndex;
        tex = matList->materials[m]->texture;
        if (tex) {
            RwTextureSetFilterMode(tex, (RwTextureFilterMode) data);
        }
    }

    return sector;
}

/*
================
UTL_ChangeBspTexFilter

Sets the filter mode of all textures of a world
================
*/
void UTL_ChangeBspTexFilter(RpWorld *bsp_world, int filter_mode)
{
    RpWorldForAllWorldSectors(bsp_world, utl_ChangeBspTexFliterCB, (void *) filter_mode);
}

/*
================
utl_ChangeDffTexFilterCB
================
*/
RpAtomic *utl_ChangeDffTexFilterCB(RpAtomic *atomic, void *data)
{
    RpGeometry *geo;
    TexConvTbl *tbl;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    RwTexture *tex;
    RwTexture *src_tex;    // unused as well
    int i;
    int j;    // unused as well
    int k;    // unused as well
    int n;
    int m;
    char *name;    // unused as well
    char *s;    // unused as well
    char *d;    // unused as well

    geo = atomic->geometry;
    n = geo->numTriangles;
    for (i = 0; i < n; i++) {
        m = geo->triangles[i].matIndex;
        tex = geo->matList.materials[m]->texture;
        if (tex) {
            RwTextureSetFilterMode(tex, (RwTextureFilterMode) data);
        }
    }

    return atomic;
}

/*
================
UTL_ChangeDffTexFilter

Sets the filter mode of all textures of a clump
================
*/
void UTL_ChangeDffTexFilter(RpClump *clump, int filter_mode)
{
    RpClumpForAllAtomics(clump, utl_ChangeDffTexFilterCB, (void *) filter_mode);
}

/*
================
utl_GetFirstAtomicCB

NULL ends the search
================
*/
RpAtomic *utl_GetFirstAtomicCB(RpAtomic *atomic, void *dst)
{
    *(RpAtomic **) dst = atomic;
    return NULL;
}

/*
================
UTL_GetFirstAtomic
================
*/
RpAtomic *UTL_GetFirstAtomic(RpClump *clump)
{
    RpAtomic *atomic;

    atomic = NULL;
    RpClumpForAllAtomics(clump, utl_GetFirstAtomicCB, &atomic);
    return atomic;
}

/*
================
UTL_ReleasePreLoadTex

Frees all textures of the UTL_PreLoad functions and returns their number
================
*/
int UTL_ReleasePreLoadTex(void)
{
    int i;
    int cnt = 0;

    for (i = 0; i < utl_tex_num; i++) {
        if (utl_tex[i]) {
            Rwutl_TexDictionaryRemoveTexture(utl_tex[i]);
            if (utl_tex[i]->refCount >= 2) {
                // nothing under this test in the release; in Hard Hitter 2 what is left of a debug print stands here
            }

            RwTextureDestroy(utl_tex[i]);
            RwRasterDestroy(utl_raster[i]);
            utl_raster[i] = NULL;
            utl_tex[i] = NULL;
            cnt++;
        }
    }
    utl_tex_num = 0;

    return cnt;
}

/*
================
UTL_ReleasePreLoadTexOne

Frees the texture with this name of the UTL_PreLoad functions. Returns -1 if there is none
================
*/
int UTL_ReleasePreLoadTexOne(char *name)
{
    char *s;
    int i;

    if (!name) {
        return -1;
    }
    for (i = 0; i < utl_tex_num; i++) {
        if (!utl_tex[i]) {
            continue;
        }
        s = RwTextureGetName(utl_tex[i]);
        if (s && !strcmp(name, s)) {
            Rwutl_TexDictionaryRemoveTexture(utl_tex[i]);
            if (utl_tex[i]->refCount >= 2) {
                // nothing under this test in the release; 2001, line 1271: "tex(%s) refCount = %d\n", name, refCount
            }
            RwTextureDestroy(utl_tex[i]);
            utl_raster[i] = NULL;
            utl_tex[i] = NULL;
            if (i == utl_tex_num - 1) {
                while (!utl_tex[i]) {
                    if (--i < 0) {
                        break;
                    }
                }
                utl_tex_num = i + 1;
            }
            return 0;
        }
    }
    return -1;
}

/*
================
utl_Size2Exp

Returns the smallest power of 2 that is n or more, but 0 for 1
================
*/
int utl_Size2Exp(int n)
{
    int mask;

    mask = 0x40000000;
    n--;
    while (mask) {
        if (n & mask) {
            break;
        }
        mask >>= 1;
    }
    return mask << 1;
}

/*
================
utl_GetTim2Format

Returns the format of a raster for the image type of a TIM2 file, or -1 for 24 bits per pixel. NOTE: the original
doesn't set a result for other types
================
*/
int utl_GetTim2Format(int type)
{
    int format;

    switch (type) {
    case TIM2_RGB16:
        format = rwRASTERFORMAT1555;
        break;
    case TIM2_RGB24:
        return -1;
    case TIM2_RGB32:
        format = rwRASTERFORMAT8888;
        break;
    case TIM2_IDTEX4:
        format = rwRASTERFORMAT8888 | rwRASTERFORMATPAL4;
        break;
    case TIM2_IDTEX8:
        format = rwRASTERFORMAT8888 | rwRASTERFORMATPAL8;
        break;
    }
    return format;
}

/*
================
utl_GetTim2Bpp

Returns the bits per pixel for the image type of a TIM2 file, or -1 for 24. NOTE: the original doesn't set a result for
other types
================
*/
int utl_GetTim2Bpp(int type)
{
    int bpp;

    switch (type) {
    case TIM2_RGB16:
        bpp = 16;
        break;
    case TIM2_RGB24:
        return -1;
    case TIM2_RGB32:
        bpp = 32;
        break;
    case TIM2_IDTEX4:
        bpp = 4;
        break;
    case TIM2_IDTEX8:
        bpp = 8;
        break;
    }
    return bpp;
}

/*
================
utl_GetPalNum

Returns the number of colours in the palette of a raster format
================
*/
int utl_GetPalNum(int format)
{
    int pal_num;

    if (format & rwRASTERFORMATPAL8) {
        pal_num = 256;
    } else if (format & rwRASTERFORMATPAL4) {
        pal_num = 16;
    } else {
        pal_num = 0;
    }
    return pal_num;
}

/*
================
utl_HalfAlpha

Halves the alpha of a picture with 32 bits per pixel: 128 is opaque for the graphics synthesizer
================
*/
void utl_HalfAlpha(unsigned char *d8, int w, int h)
{
    int i;
    int j;

    d8 += 3;
    for (i = 0; i < h; i++) {
        for (j = 0; j < w; j++) {
            *d8 = (*d8 >> 1) & 0x7F;
            d8 += 4;
        }
    }
}

/*
================
UTL_LoadTex

Makes a texture from a TIM2 file, or from a BMP file if that fails
================
*/
RwTexture *UTL_LoadTex(char *path, char *name, int mipmap, float mipmap_k, int half_alpha)
{
    RwTexture *tex;

    tex = UTL_LoadTim2Tex(path, name, mipmap, mipmap_k, half_alpha);
    if (tex) {
        return tex;
    }
    tex = UTL_LoadBmpTex(path, name, mipmap, mipmap_k, half_alpha);
    if (tex) {
        return tex;
    }
    return NULL;
}

/*
================
UTL_PreLoadTex

Returns the texture with this name. Loads it from a TIM2 or BMP file if it isn't in the dictionary yet. The second try here is
superfluous: UTL_PreLoadTim2Tex tries both kinds of file itself. Not used
================
*/
RwTexture *UTL_PreLoadTex(char *path, char *name, int mipmap, float mipmap_k, int half_alpha)
{
    RwTexture *tex;

    tex = UTL_PreLoadTim2Tex(path, name, mipmap, mipmap_k, half_alpha);
    if (tex) {
        return tex;
    }
    tex = UTL_PreLoadBmpTex(path, name, mipmap, mipmap_k, half_alpha);
    if (tex) {
        return tex;
    }
    return NULL;
}

/*
================
UTL_PreLoadTex2

The same, with a file that has another name than the texture. Not used
================
*/
RwTexture *UTL_PreLoadTex2(char *path, char *rname, char *fname, int mipmap, float mipmap_k, int half_alpha)
{
    RwTexture *tex;

    tex = UTL_PreLoadTim2Tex2(path, rname, fname, mipmap, mipmap_k, half_alpha);
    if (tex) {
        return tex;
    }
    tex = UTL_PreLoadBmpTex2(path, rname, fname, mipmap, mipmap_k, half_alpha);
    if (tex) {
        return tex;
    }
    return NULL;
}

/*
================
UTL_PreLoadBmpTex

Returns the texture with this name. Loads it from a BMP file if it isn't in the dictionary yet
================
*/
RwTexture *UTL_PreLoadBmpTex(char *path, char *name, int mipmap, float mipmap_k, int half_alpha)
{
    RwTexture *tex;

    tex = Rwutl_TexDictionaryFindNamedTexture(name);
    if (tex) {
        return tex;
    }
    tex = UTL_LoadBmpTex(path, name, mipmap, mipmap_k, half_alpha);
    if (tex) {
        Rwutl_TexDictionaryAddTexture(tex);
        if (utl_tex_num >= 512) {
            DBG_FatalErr("tex num over", "", (void *) utl_tex_num, (void *) 512);
        }
        utl_raster[utl_tex_num] = tex->raster;

        utl_tex[utl_tex_num++] = tex;
    }
    return tex;
}

/*
================
UTL_PreLoadBmpTex2

The same, with a file that has another name than the texture
================
*/
RwTexture *UTL_PreLoadBmpTex2(char *path, char *rname, char *fname, int mipmap, float mipmap_k, int half_alpha)
{
    RwTexture *tex;

    tex = Rwutl_TexDictionaryFindNamedTexture(rname);
    if (tex) {
        return tex;
    }
    tex = UTL_LoadBmpTex(path, fname, mipmap, mipmap_k, half_alpha);
    if (tex) {
        RwTextureSetName(tex, rname);
        Rwutl_TexDictionaryAddTexture(tex);
        if (utl_tex_num >= 512) {
            DBG_FatalErr("tex num over", "", (void *) utl_tex_num, (void *) 512);
        }
        utl_raster[utl_tex_num] = tex->raster;

        utl_tex[utl_tex_num++] = tex;
    }
    return tex;
}

/*
================
spr_GetBpp

Returns the bits per pixel of a SPR_TEX_PIXELFORMAT, or 0 for the two that BMP files don't have here
================
*/
int spr_GetBpp(int pixelformat)
{
    switch (pixelformat) {
    case SPR_TEX_PIXELFORMAT_ARGB1555:
        return 16;
    case SPR_TEX_PIXELFORMAT_RGB888:
        return 24;
    case SPR_TEX_PIXELFORMAT_ARGB8888:
        return 32;
    case SPR_TEX_PIXELFORMAT_INDEX8:
        return 8;
    case SPR_TEX_PIXELFORMAT_INDEX4:
        return 4;
    case SPR_TEX_PIXELFORMAT_INDEX1:
        return 1;
    }
    return 0;
}

/*
================
spr_HalfAlpha

Halves the alpha of a picture with 32 bits per pixel, as utl_HalfAlpha, but rounds up: 255 becomes 128
================
*/
void spr_HalfAlpha(unsigned char *d8, int w, int h)
{
    int i;
    int j;

    d8 += 3;
    for (i = 0; i < h; i++) {
        for (j = 0; j < w; j++) {
            *d8 = (*d8 + 1) >> 1;
            d8 += 4;
        }
    }
}

/*
================
spr_GetPalNum

Returns the number of colours in the palette of a SPR_TEX_PIXELFORMAT
================
*/
int spr_GetPalNum(int pixelformat)
{
    if (pixelformat == SPR_TEX_PIXELFORMAT_INDEX8) {
        return 256;
    } else if (pixelformat == SPR_TEX_PIXELFORMAT_INDEX4) {
        return 16;
    }
    return 0;
}

/*
================
spr_GetRwRasterFormat

Returns the format of a raster for a SPR_TEX_PIXELFORMAT, or -1. A picture with 24 bits per pixel gets 32
================
*/
int spr_GetRwRasterFormat(int pixelformat)
{
    int format;

    switch (pixelformat) {
    case SPR_TEX_PIXELFORMAT_ARGB1555:
        format = rwRASTERFORMAT1555;
        break;
    case SPR_TEX_PIXELFORMAT_RGB888:
        format = rwRASTERFORMAT8888;
        break;
    case SPR_TEX_PIXELFORMAT_ARGB8888:
        format = rwRASTERFORMAT8888;
        break;
    case SPR_TEX_PIXELFORMAT_INDEX4:
        format = rwRASTERFORMAT8888 | rwRASTERFORMATPAL4;
        break;
    case SPR_TEX_PIXELFORMAT_INDEX8:
        format = rwRASTERFORMAT8888 | rwRASTERFORMATPAL8;
        break;
    default:
        format = -1;
        break;
    }
    return format;
}

/*
================
spr_Size2Exp

Returns the smallest power of 2 that is n or more
================
*/
int spr_Size2Exp(int n)
{
    int val;

    for (val = 1; val < n; val *= 2) {
        continue;
    }
    return val;
}

/*
================
spr_GetBmpPixelFormat

Returns the SPR_TEX_PIXELFORMAT for the bits per pixel of a BMP file, or -1
================
*/
int spr_GetBmpPixelFormat(int type)
{
    switch (type) {
    case 24:
        return SPR_TEX_PIXELFORMAT_RGB888;
    case 4:
        return SPR_TEX_PIXELFORMAT_INDEX4;
    case 8:
        return SPR_TEX_PIXELFORMAT_INDEX8;
    }
    return -1;
}

/*
================
spr_SetBmpPalette

Copies count colours of a BMP file's palette, which has blue first. With mask, the colour that it points to becomes transparent
================
*/
void spr_SetBmpPalette(MagByte *d8, MagByte *s8, int alpha, int count, MagByte *mask)
{
    int i;

    if (mask) {
        for (i = 0; i < count; i++) {
            d8[0] = s8[2];
            d8[1] = s8[1];
            d8[2] = s8[0];
            if (s8[2] == mask[0] && s8[1] == mask[1] && s8[0] == mask[2]) {
                d8[3] = 0;
            } else {
                d8[3] = alpha;
            }

            d8 += 4;
            s8 += 4;
        }
    } else {
        for (i = 0; i < count; i++) {
            d8[0] = s8[2];
            d8[1] = s8[1];
            d8[2] = s8[0];
            d8[3] = alpha;

            d8 += 4;
            s8 += 4;
        }
    }
}

/*
================
spr_SetBmpPalette24

The same for count pixels of a picture with 24 bits per pixel, which get 32
================
*/
void spr_SetBmpPalette24(MagByte *d8, MagByte *s8, int alpha, int count, MagByte *mask)
{
    int i;

    if (mask) {
        for (i = 0; i < count; i++) {
            *d8++ = s8[2];
            *d8++ = s8[1];
            *d8++ = s8[0];
            if (s8[2] == mask[0] && s8[1] == mask[1] && s8[0] == mask[2]) {
                *d8++ = 0;
            } else {
                *d8++ = alpha;
            }

            s8 += 3;
        }
    } else {
        for (i = 0; i < count; i++) {
            *d8++ = s8[2];
            *d8++ = s8[1];
            *d8++ = s8[0];
            *d8++ = alpha;

            s8 += 3;
        }
    }
}

/*
================
UTL_LoadBmpTex

Makes a texture from a BMP file with 4, 8 or 24 bits per pixel: path + name + ".bmp", or ".bmc" if it is compressed. An extension of
name is left out. A file in the merged file in memory is preferred to one on the disc. Black becomes transparent.

The texture is filled up with zeros to a power of 2, and without mipmap originalWidth and originalHeight say how large the picture is.
There are never smaller pictures in it, whatever mipmap says. half_alpha makes 128 of the opaque 255. Returns NULL if that fails.

A second file, mask_name, could give the alpha of a picture with 24 bits, but mask_name is always NULL
================
*/
RwTexture *UTL_LoadBmpTex(char *path, char *name, int mipmap, float mipmap_k, int half_alpha)
{
    RwTexture *tex;
    unsigned char *s8;
    unsigned char *d8;
    unsigned char *m8;
    int i;
    int j;
    int src_w;
    int src_h;
    int dst_w;
    int dst_h;
    int trns_size;
    int fill_size;
    int pixelformat;
    int rasterformat;
    int bpp;
    int pal_num;
    RwRaster *raster;
    char *fadr;
    char *buf[2];
    char buf_alloc[2];
    MagBool texdic;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    BmpInfoHeader *bmih[2];
    static MagByte rgbmask[3][3] = {
        { 0, 0, 0 },
        { 255, 255, 255 }
    };
    MagByte *mask;
    char name2[2][32];
    char *p;
    char fn[128];
    char fn2[128];
    int src_num;
    int err;    // only set
    int raster_flag;
    int alpha;
    char *mask_name = NULL;

    if (mask_name && *mask_name == '\0') {
        mask_name = NULL;
    }
    if (mask_name) {
        src_num = 2;
        strcpy(name2[0], name);
        strcpy(name2[1], mask_name);
    } else {
        src_num = 1;
        strcpy(name2[0], name);
        strcpy(name2[1], "");
    }
    src_w = 1024;
    for (i = 0; i < 2; i++) {
        if (i < src_num) {
            buf[i] = Mem_AllocWithType(-11, src_w * src_w);
            bmih[i] = NULL;
            src_w /= 2;
            buf_alloc[i] = 1;

            for (p = name2[i]; *p; p++) {
                if (*p == '.') {
                    *p = '\0';
                    break;
                }
            }
        } else {
            buf[i] = NULL;
            bmih[i] = NULL;
            buf_alloc[i] = 0;
        }
    }

    for (i = 0; i < src_num; i++) {
        strcpy(fn, path);
        strcat(fn, name2[i]);
        strcpy(fn2, fn);
        strcat(fn, ".bmp");

        fadr = Cdrom_GetMrgFileAdr(fn);
        if (fadr) {
            Mem_Free(buf[i]);
            if (Cmprs_CheckSignature(fadr)) {
                buf[i] = Compress_DecodeDataHeap(fadr);
                buf_alloc[i] = 1;
            } else {
                buf[i] = fadr;
                buf_alloc[i] = 0;
            }
        } else {
            strcat(fn2, ".bmc");
            fadr = Cdrom_GetMrgFileAdr(fn2);
            if (fadr) {
                Compress_DecodeData(buf[i], fadr);
            } else if (Cdrom_LoadFile(fn2, buf[i], 1) <= 0) {
                if (Cdrom_LoadFile(fn, buf[i], 1) <= 0) {
                    Mem_Free(buf[i]);
                    buf[i] = NULL;
                }
            }
        }
    }

    if (!buf[0]) {
        for (i = 0; i < src_num; i++) {
            if (buf[i]) {
                Mem_Free(buf[i]);
            }
        }
        return NULL;
    }
    if (mask_name && !buf[1]) {
        if (buf[1] && buf_alloc[1]) {
            Mem_Free(buf[1]);
            buf[1] = NULL;
            buf_alloc[1] = 0;
        }
        src_num = 1;
    }

    for (i = 0; i < src_num; i++) {
        if (buf[i]) {
            if (!Bmp_CheckFileHeader(buf[i])) {
                for (j = 0; j < src_num; j++) {
                    Mem_Free(buf[j]);
                }

                return NULL;
            }
            bmih[i] = Bmp_GetInfoHeader(buf[i]);    // BUG: this copy is never freed
        }
    }

    src_w = bmih[0]->biWidth;
    src_h = bmih[0]->biHeight;
    if (src_w > 1024 || src_h > 1024) {
        for (j = 0; j < src_num; j++) {
            Mem_Free(buf[j]);
        }

        return NULL;
    }

    if (bmih[1]) {
        if (src_w != bmih[1]->biWidth && src_h != bmih[1]->biHeight) {    // BUG: one of the two is enough to go wrong. guess: || was meant
            for (j = 0; j < src_num; j++) {
                Mem_Free(buf[j]);
            }

            return NULL;
        }
    }

    dst_w = spr_Size2Exp(src_w);
    dst_h = spr_Size2Exp(src_h);

    pixelformat = spr_GetBmpPixelFormat(bmih[0]->biBitCount);
    rasterformat = spr_GetRwRasterFormat(pixelformat);
    if (rasterformat < 0) {
        for (j = 0; j < src_num; j++) {
            Mem_Free(buf[j]);
        }
        return NULL;
    }

    bpp = spr_GetBpp(pixelformat);

    raster_flag = rwRASTERTYPETEXTURE;
    Mem_SetType(-7);
    raster = RwRasterCreate(dst_w, dst_h, bpp != 24 ? bpp : 32, rasterformat | raster_flag);
    Mem_ReturnType();
    if (!raster) {
        return NULL;
    }

    pal_num = spr_GetPalNum(pixelformat);

    mask = rgbmask[0];

    if (pal_num > 0) {
        alpha = half_alpha ? 128 : 255;

        s8 = Bmp_GetClut(buf[0]);
        d8 = RwRasterLockPalette(raster, rwRASTERLOCKREAD | rwRASTERLOCKWRITE);

        switch (pal_num) {
        case 16:
            spr_SetBmpPalette(d8, s8, alpha, pal_num, mask);
            break;
        case 256:
            // the graphics synthesizer wants the second and third 8 of each 32 colours in the other order
            for (i = 0; i < 8; i++) {
                spr_SetBmpPalette(d8, s8, alpha, 8, mask);
                spr_SetBmpPalette(&d8[8 * 4], &s8[16 * 4], alpha, 8, mask);
                spr_SetBmpPalette(&d8[16 * 4], &s8[8 * 4], alpha, 8, mask);
                spr_SetBmpPalette(&d8[24 * 4], &s8[24 * 4], alpha, 8, mask);
                s8 += 32 * 4;
                d8 += 32 * 4;
            }
            break;
        }
        RwRasterUnlockPalette(raster);
    }

    err = 0;
    raster_flag = rwRASTERTYPETEXTURE;

    {
        unsigned char *org_d8;
        unsigned char alpha;
        int padding;
        int trns_size_s;
        int stride;

        // a BMP file starts with the last line, and fills each line up to a multiple of 4 bytes
        d8 = RwRasterLock(raster, 0, rwRASTERLOCKWRITE);
        s8 = Bmp_GetImage(buf[0]);
        org_d8 = d8;
        padding = (4 - ((src_w * bpp / 8) & 3)) & 3;
        if (pixelformat == SPR_TEX_PIXELFORMAT_RGB888) {
            trns_size_s = (src_w * 24 + 7) / 8;
            bpp = 32;
            stride = dst_w * bpp / 8;
            trns_size = (src_w * bpp + 7) / 8;
            fill_size = stride - trns_size;
            d8 += (src_h - 1) * stride;
            if (buf[1]) {
                unsigned char *ts8;
                unsigned char *td8;
                unsigned char *tm8;

                m8 = Bmp_GetImage(buf[1]);
                for (i = 0; i < src_h; i++) {
                    ts8 = s8;
                    td8 = d8;
                    tm8 = m8;
                    for (j = 0; j < src_w; j++) {
                        spr_SetBmpPalette24(td8, ts8, *tm8, 1, mask);
                        ts8 += 3;
                        tm8 += 3;
                        td8 += 4;
                    }

                    if (fill_size > 0) {
                        memset(d8 + trns_size, 0, fill_size);
                    }
                    s8 += trns_size_s + padding;
                    m8 += trns_size_s + padding;
                    d8 -= stride;
                }
            } else {
                alpha = 255;
                for (i = 0; i < src_h; i++) {
                    spr_SetBmpPalette24(d8, s8, alpha, src_w, mask);
                    if (fill_size > 0) {
                        memset(d8 + trns_size, 0, fill_size);
                    }
                    s8 += trns_size_s + padding;
                    d8 -= stride;
                }
            }
            if (dst_h - src_h > 0) {
                memset(org_d8 + stride * src_h, 0, (dst_h - src_h) * stride);
            }
            if (half_alpha) {
                spr_HalfAlpha(raster->cpPixels, dst_w, dst_h);
            }
        } else {
            stride = dst_w * bpp / 8;
            if (src_w == dst_w) {
                d8 += (src_h - 1) * stride;
                for (i = 0; i < src_h; i++) {
                    memcpy(d8, s8, stride);
                    s8 += stride;
                    d8 -= stride;
                }
                if (dst_h - src_h > 0) {
                    memset(org_d8 + stride * src_h, 0, (dst_h - src_h) * stride);
                }
            } else {
                trns_size = (src_w * bpp + 7) / 8;
                fill_size = stride - trns_size;
                d8 += (src_h - 1) * stride;
                for (i = 0; i < src_h; i++) {
                    memcpy(d8, s8, trns_size);
                    if (fill_size > 0) {
                        memset(d8 + trns_size, 0, fill_size);
                    }
                    s8 += trns_size + padding;
                    d8 -= stride;
                }
                if (dst_h - src_h > 0) {
                    memset(org_d8 + stride * src_h, 0, (dst_h - src_h) * stride);
                }
            }
        }
        RwRasterUnlock(raster);
    }

    Mem_SetType(-7);
    tex = RwTextureCreate(raster);
    Mem_ReturnType();
    RwTextureSetName(tex, name2[0]);
    for (i = 0; i < 2; i++) {
        if (buf_alloc[i] && buf[i]) {
            Mem_Free(buf[i]);
        }
    }
    if (mipmap) {
        if (mipmap_k < 0.0f) {
            RpSkyTextureSetMipmapK(tex, mipmap_k);
            RpSkyTextureSetMipmapL(tex, 1);
        }
        RwTextureSetFilterMode(tex, rwFILTERLINEARMIPLINEAR);
    } else {
        raster->originalWidth = src_w;
        raster->originalHeight = src_h;
    }
    return tex;
}

/*
================
UTL_LoadTim2Tex

Makes a texture from a TIM2 file: path + name + ".tm2", or ".t2c" if it is compressed. An extension of name is left out.
A file in the merged file in memory is preferred to one on the disc.

With mipmap, the smaller pictures come from files with "b", "c", "d" behind the name. If one is missing, there is no
mipmap. Without mipmap, the texture is filled up with zeros to a power of 2, and originalWidth and originalHeight say
how large the picture is. half_alpha is for files whose alpha goes up to 255 instead of 128. Returns NULL if that fails
================
*/
RwTexture *UTL_LoadTim2Tex(char *path, char *name, int mipmap, float mipmap_k, int half_alpha)
{
    unsigned char *s8;
    unsigned char *d8;
    unsigned char *dst_top;    // unused in the original as well: the debug info lists it, and the stack has room for it
    int i;
    int j;
    int k;    // unused as well
    int src_w;
    int src_h;
    int dst_w;
    int dst_h;
    int trns_size;
    int fill_size;
    int format;
    int bpp;
    int pal_num;
    RwRaster *raster;
    RwTexture *tex;
    char *fadr;
    char *buf[4];
    char buf_alloc[4];
    TIM2_PICTUREHEADER *ph[4];
    char name2[32];
    char fn[128];
    char fn2[128];
    int src_num;
    int err;
    int flag;
    int n;    // unused as well
    int size;    // unused as well
    static char *mipmap_str[4] = { "", "b", "c", "d" };

    if (mipmap) {
        src_num = 4;
    } else {
        src_num = 1;
    }
    src_w = 1024;
    for (i = 0; i < 4; i++) {
        if (i < src_num) {
            buf[i] = Mem_AllocWithType(-11, src_w * src_w);
            src_w /= 2;
            buf_alloc[i] = 1;
        } else {
            buf[i] = NULL;
            ph[i] = NULL;
            buf_alloc[i] = 0;
        }
    }
    strcpy(name2, name);
    for (i = 0; name2[i]; i++) {
        if (name2[i] == '.') {
            name2[i] = '\0';
            break;
        }
    }

    for (i = 0; i < src_num; i++) {
        strcpy(fn, path);
        strcat(fn, name2);
        strcat(fn, mipmap_str[i]);
        strcpy(fn2, fn);
        strcat(fn, ".tm2");
        fadr = Cdrom_GetMrgFileAdr(fn);
        if (fadr) {
            Mem_Free(buf[i]);
            if (Cmprs_CheckSignature(fadr)) {
                buf[i] = Compress_DecodeDataHeap(fadr);
                buf_alloc[i] = 1;
            } else {
                buf[i] = fadr;
                buf_alloc[i] = 0;
            }
        } else {
            strcat(fn2, ".t2c");
            fadr = Cdrom_GetMrgFileAdr(fn2);
            if (fadr) {
                Compress_DecodeData(buf[i], fadr);
            } else if (Cdrom_LoadFile(fn2, buf[i], 1) <= 0) {
                if (Cdrom_LoadFile(fn, buf[i], 1) <= 0) {
                    Mem_Free(buf[i]);
                    buf[i] = NULL;
                }
            }
        }
    }
    if (!buf[0]) {
        for (i = 0; i < src_num; i++) {
            if (buf[i]) {
                Mem_Free(buf[i]);
            }
        }
        return NULL;
    }
    if (mipmap && (!buf[1] || !buf[2] || !buf[3])) {
        mipmap = 0;
        for (i = 1; i < 4; i++) {
            if (buf[i] && buf_alloc[i]) {
                Mem_Free(buf[i]);
                buf[i] = NULL;
                buf_alloc[i] = 0;
            }
        }
        src_num = 1;
    }

    for (i = 0; i < src_num; i++) {
        if (buf[i]) {
            if (Tim2CheckFileHeaer(buf[i]) != 1) {
                for (j = 0; j < src_num; j++) {
                    Mem_Free(buf[j]);
                }

                return NULL;
            }
            ph[i] = Tim2GetPictureHeader(buf[i], 0);
        }
    }

    src_w = ph[0]->ImageWidth;
    src_h = ph[0]->ImageHeight;
    if (src_w > 1024 || src_h > 1024) {
        for (j = 0; j < src_num; j++) {
            Mem_Free(buf[j]);
        }

        return NULL;
    }
    dst_w = utl_Size2Exp(src_w);
    dst_h = utl_Size2Exp(src_h);
    if (mipmap) {
        if (src_w != dst_w || src_h != dst_h) {
            for (j = 0; j < src_num; j++) {
                Mem_Free(buf[j]);
            }

            return NULL;
        }
    }

    format = utl_GetTim2Format(ph[0]->ImageType);
    bpp = utl_GetTim2Bpp(ph[0]->ImageType);

    flag = mipmap ? rwRASTERTYPETEXTURE | rwRASTERFORMATMIPMAP : rwRASTERTYPETEXTURE;
    Mem_SetType(-7);
    raster = RwRasterCreate(dst_w, dst_h, bpp, format | flag);
    Mem_ReturnType();

    pal_num = utl_GetPalNum(format);
    if (pal_num > 0) {
        if ((ph[0]->ClutType & 0x3F) != TIM2_RGB32) {
            for (j = 0; j < src_num; j++) {
                Mem_Free(buf[j]);
            }
            return NULL;
        }
        s8 = Tim2GetClut(ph[0]);
        d8 = RwRasterLockPalette(raster, rwRASTERLOCKREAD | rwRASTERLOCKWRITE);
        for (i = 0; i < pal_num; i++) {
            d8[0] = s8[0];
            d8[1] = s8[1];
            d8[2] = s8[2];
            if (half_alpha) {
                d8[3] = s8[3] >> 1;
            } else {
                d8[3] = s8[3];
            }

            d8 += 4;
            s8 += 4;
        }
        RwRasterUnlockPalette(raster);
    }

    err = 0;
    flag = mipmap ? rwRASTERTYPETEXTURE | rwRASTERFORMATMIPMAP : rwRASTERTYPETEXTURE;

    d8 = RwRasterLock(raster, 0, rwRASTERLOCKWRITE);
    if (mipmap) {
        for (i = 0; i < 4; i++) {
            s8 = Tim2GetImage(ph[i], 0);
            if (buf[i]) {
                if (src_w != ph[i]->ImageWidth || src_h != ph[i]->ImageHeight) {
                    err = 1;
                    break;
                }
            }

            trns_size = src_w * src_h * (bpp / 8);
            memcpy(d8, s8, trns_size);
            if (ph[i]->ImageType == TIM2_RGB32 && half_alpha) {
                utl_HalfAlpha(d8, src_w, src_h);
            }
            d8 += src_w * src_h * (bpp / 8);
            src_w /= 2;
            src_h /= 2;
        }
    } else {
        s8 = Tim2GetImage(ph[0], 0);
        if (src_w == dst_w) {
            trns_size = dst_w * src_h * bpp / 8;
            memcpy(d8, s8, trns_size);
            if (dst_h > src_h) {
                d8 += trns_size;
                fill_size = (dst_h - src_h) * dst_w * bpp / 8;
                memset(d8, 0, fill_size);
            }
        } else {
            trns_size = src_w * bpp / 8;
            fill_size = (dst_w - src_w) * bpp / 8;
            for (i = 0; i < src_h; i++) {
                memcpy(d8, s8, trns_size);
                s8 += trns_size;
                d8 += trns_size;
                if (fill_size > 0) {
                    memset(d8, 0, fill_size);
                    d8 += fill_size;
                }
            }
            if (dst_h > src_h) {
                fill_size = (dst_h - src_h) * dst_w * bpp / 8;
                memset(d8, 0, fill_size);
            }
        }
        if (ph[0]->ImageType == TIM2_RGB32 && half_alpha) {
            utl_HalfAlpha(raster->cpPixels, dst_w, dst_h);
        }
    }
    RwRasterUnlock(raster);

    Mem_SetType(-7);
    tex = RwTextureCreate(raster);
    Mem_ReturnType();
    RwTextureSetName(tex, name2);
    for (i = 0; i < 4; i++) {
        if (buf_alloc[i] && buf[i]) {
            Mem_Free(buf[i]);
        }
    }
    if (mipmap) {
        if (mipmap_k < 0.0f) {
            RpSkyTextureSetMipmapK(tex, mipmap_k);
            RpSkyTextureSetMipmapL(tex, 1);
        }
        RwTextureSetFilterMode(tex, rwFILTERLINEARMIPLINEAR);
    } else {
        raster->originalWidth = src_w;
        raster->originalHeight = src_h;
    }

    return tex;
}

/*
================
UTL_PreLoadTim2Tex

Returns the texture with this name. Loads it if it isn't in the dictionary yet
================
*/
RwTexture *UTL_PreLoadTim2Tex(char *path, char *name, int mipmap, float mipmap_k, int half_alpha)
{
    RwTexture *tex;

    tex = Rwutl_TexDictionaryFindNamedTexture(name);
    if (tex) {
        return tex;
    }
    tex = UTL_LoadTex(path, name, mipmap, mipmap_k, half_alpha);
    if (tex) {
        Rwutl_TexDictionaryAddTexture(tex);
        if (utl_tex_num >= 512) {
            DBG_FatalErr("tex num over", "", (void *) utl_tex_num, (void *) 512);
        }
        utl_raster[utl_tex_num] = tex->raster;

        utl_tex[utl_tex_num++] = tex;
    }
    return tex;
}

/*
================
UTL_PreLoadTim2Tex2

The same, with a file that has another name than the texture
================
*/
RwTexture *UTL_PreLoadTim2Tex2(char *path, char *rname, char *fname, int mipmap, float mipmap_k, int half_alpha)
{
    RwTexture *tex;

    tex = Rwutl_TexDictionaryFindNamedTexture(rname);
    if (tex) {
        return tex;
    }
    tex = UTL_LoadTex(path, fname, mipmap, mipmap_k, half_alpha);
    if (tex) {
        RwTextureSetName(tex, rname);
        Rwutl_TexDictionaryAddTexture(tex);
        if (utl_tex_num >= 512) {
            DBG_FatalErr("tex num over", "", (void *) utl_tex_num, (void *) 512);
        }
        utl_raster[utl_tex_num] = tex->raster;

        utl_tex[utl_tex_num++] = tex;
    }
    return tex;
}

/*
================
UTL_RemoveDffTex

Takes the textures off an atomic. UTL_RecoverDffTex puts them back, but only for the last atomic
================
*/
void UTL_RemoveDffTex(RpAtomic *atomic)
{
    RpGeometry *geo;
    int i;
    int n;

    geo = atomic->geometry;
    n = geo->matList.numMaterials;
    for (i = 0; i < n; i++) {
        mat_tex_buf[i] = geo->matList.materials[i]->texture;
        geo->matList.materials[i]->texture = NULL;
    }
}

/*
================
UTL_RecoverDffTex

Undoes UTL_RemoveDffTex
================
*/
void UTL_RecoverDffTex(RpAtomic *atomic)
{
    RpGeometry *geo;
    int i;
    int n;

    geo = atomic->geometry;
    n = geo->matList.numMaterials;
    for (i = 0; i < n; i++) {
        geo->matList.materials[i]->texture = mat_tex_buf[i];
    }
}

/*
================
UTL_ChangeTexPtr

Puts new_tex in the place of old_tex, or of another texture with its name, in the materials of an atomic
================
*/
void UTL_ChangeTexPtr(RpAtomic *atomic, RwTexture *old_tex, RwTexture *new_tex)
{
    RpGeometry *geo;
    RwTexture *tex;
    char *old_name;
    int i;
    int n;

    if (!old_tex) {
        return;
    }
    old_name = RwTextureGetName(old_tex);
    if (!new_tex) {
        // nothing under this test in the release; 2001, line 1755: "---------- Tex '%s' Remove!! ------------\n", old_name
    }

    geo = atomic->geometry;
    n = geo->matList.numMaterials;
    for (i = 0; i < n; i++) {
        tex = geo->matList.materials[i]->texture;
        if (tex) {
            if (!strcmp(old_name, RwTextureGetName(tex))) {
                geo->matList.materials[i]->texture = new_tex;
                old_tex->refCount = MAX(0, old_tex->refCount - 1);
                new_tex->refCount++;
            }
        }
    }
}

/*
================
UTL_GetPtrInMrg

Returns the file with the number idx in a merged file. That has a header of 16 bytes and then 32 bytes for each file: 16
for the name, then its offset and size
================
*/
void *UTL_GetPtrInMrg(void *mrg, int idx)
{
    char *p;
    int n;

    n = ((int *) mrg)[2];    // the number of files, not used
    p = (char *) mrg + 16 + idx * 32;
    p = (char *) mrg + *(int *) (p + 16);

    return p;
}

/*
================
UTL_SetPreLightColor

Sets the colour of the vertices. With texname, only triangles with that texture get it, except the first time, when the
atomic has no colours yet
================
*/
void UTL_SetPreLightColor(RpAtomic *atomic, MagCol *col, char *texname)
{
    RpGeometry *geo;
    RpMaterialList *ml;
    RpMaterial *mat;
    RwRGBA *col_p;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    RpTriangle *tri;
    char *tn;
    int flags;
    int i;
    int j;
    int k;
    BOOL vert_create;

    geo = atomic->geometry;
    flags = geo->object.flags;
    flags |= rpGEOMETRYPRELIT | rpGEOMETRYLIGHT;
    RpGeometrySetFlags(geo, flags);
    ml = &geo->matList;
    if (!geo->preLitLum) {
        geo->preLitLum = Mem_Alloc(geo->numVertices * 4);
        utl_prelit_mem[utl_prelit_mem_num++] = geo->preLitLum;
        vert_create = TRUE;
    } else {
        vert_create = FALSE;
    }
    tri = geo->triangles;
    if (vert_create || !texname) {
        for (i = 0; i < geo->numVertices; i++) {
            geo->preLitLum[i] = *col;
        }
        return;
    }

    for (i = 0; i < geo->numTriangles; i++) {
        mat = ml->materials[tri[i].matIndex];
        if (mat->texture) {
            tn = RwTextureGetName(mat->texture);

            if (tn) {
                if (!strcmp(tn, texname)) {
                    for (j = 0; j < 3; j++) {
                        k = tri[i].vertIndex[j];
                        geo->preLitLum[k] = *col;
                    }
                }
            }
        }
    }
}

/*
================
UTL_ReleasePrelitBuf

Frees the colours made by UTL_SetPreLightColor and returns their number
================
*/
int UTL_ReleasePrelitBuf(void)
{
    int i;
    int cnt;

    for (i = cnt = 0; i < utl_prelit_mem_num; i++) {
        if (utl_prelit_mem[i]) {
            Mem_Free(utl_prelit_mem[i]);
            cnt++;
        }
    }
    utl_prelit_mem_num = 0;

    return cnt;
}

/*
================
UTL_DisablePreLit

Lets the lights set the colour of an atomic instead of its vertices
================
*/
RpAtomic *UTL_DisablePreLit(RpAtomic *atomic, void *data)
{
    RpGeometry *geo;

    geo = atomic->geometry;
    RpGeometrySetFlags(geo, (geo->object.flags & ~rpGEOMETRYPRELIT) | rpGEOMETRYLIGHT);

    return atomic;
}

/*
================
UTL_GetMrgPtr

The same as UTL_GetPtrInMrg
================
*/
void *UTL_GetMrgPtr(void *mrg, int idx)
{
    char *p;

    p = (char *) mrg + 16 + idx * 32;
    p = (char *) mrg + *(int *) (p + 16);

    return p;
}

/*
================
UTL_GetMrgSize

Returns the size of the file with the number idx in a merged file
================
*/
int UTL_GetMrgSize(void *mrg, int idx)
{
    int *p;

    p = (int *) ((char *) mrg + 16 + idx * 32 + 20);

    return *p;
}

/*
================
UTL_ReplaceRaster

Copies w * h pixels of parts to x, y of merge. Returns -1 if their depths differ or one can't be locked. name isn't used
================
*/
int UTL_ReplaceRaster(char *name, RwRaster *merge, RwRaster *parts, int x, int y, int w, int h)
{
    char *d;
    char *s;
    int bpp;
    int i;

    bpp = merge->depth;
    if (bpp != parts->depth) {
        return -1;
    }
    d = (char *) RwRasterLock(merge, 0, rwRASTERLOCKREAD | rwRASTERLOCKWRITE);
    if (!d) {
        return -1;
    }
    s = (char *) RwRasterLock(parts, 0, rwRASTERLOCKREAD);
    if (!s) {
        RwRasterUnlock(parts);    // BUG: merge is the one that is locked
        return -1;
    }

    d += x * bpp / 8 + merge->stride * y;
    for (i = 0; i < h; i++) {
        memcpy(d, s, w * bpp / 8);
        d += merge->stride;
        s += parts->stride;
    }

    RwRasterUnlock(parts);
    RwRasterUnlock(merge);

    return 0;
}

/*
================
UTL_ReplaceRasterTc

The same, with the place and size from the row of tc_tbl for the texture name. Returns -1 if there is none
================
*/
int UTL_ReplaceRasterTc(TexConvTbl *tc_tbl, char *name, RwRaster *merge, RwRaster *parts)
{
    int x;
    int y;
    int w;
    int h;
    int j;

    for (j = 0;; j++) {
        if (tc_tbl[j].mrg_name[0] == '\0') {    // the end of the table
            return -1;
        }
        if (!strcmp(tc_tbl[j].org_name, name)) {
            break;
        }
    }
    x = tc_tbl[j].src_x;
    y = tc_tbl[j].src_y;
    w = tc_tbl[j].src_w;
    h = tc_tbl[j].src_h;

    return UTL_ReplaceRaster(name, merge, parts, x, y, w, h);
}

/*
================
patch_mask

Makes black transparent in a palette
================
*/
static void patch_mask(RwImage *image, int num)
{
    int i;
    RwRGBA *rgba;
    RwRGBA col;

    rgba = image->palette;
    for (i = 0; i < num; i++) {
        memcpy(&col, rgba, 4);
        if (col.red == 0 && col.green == 0 && col.blue == 0) {
            col.alpha = 0;
        }
        memcpy(rgba, &col, 4);
        rgba++;
    }
}

/*
================
UTL_SpriteTexFromRaster

Returns a copy of a raster, with its sizes rounded up to powers of 2. Tries for ever if it can't be made
================
*/
RwRaster *UTL_SpriteTexFromRaster(RwRaster *pras)
{
    RwRaster *raster;
    RwInt32 w;
    RwInt32 h;
    RwInt32 d;
    RwInt32 tw;
    RwInt32 th;
    RwInt32 src_stride;
    RwInt32 dst_stride;
    RwInt32 wsize;
    RwInt32 i;
    RwUInt8 *srcp;
    RwUInt8 *dstp;
    RwRect rect;
    RwTexture *texture;    // unused in the original as well: the debug info lists it, and the stack has room for it

    w = RwRasterGetWidth(pras);
    h = RwRasterGetHeight(pras);
    d = RwRasterGetDepth(pras);
    rect.x = rect.y = 0;
    rect.w = w;
    rect.h = h;

    for (tw = 1; tw < w; tw <<= 1) {
    }
    for (th = 1; th < h; th <<= 1) {
    }

    for (;;) {
        switch (d) {
        case 4:
            raster = RwRasterCreate(tw, th, 0, rwRASTERTYPETEXTURE | rwRASTERFORMAT8888 | rwRASTERFORMATPAL4);
            memcpy(raster->palette, pras->palette, 64);
            break;
        case 8:
            raster = RwRasterCreate(tw, th, 0, rwRASTERTYPETEXTURE | rwRASTERFORMAT8888 | rwRASTERFORMATPAL8);
            memcpy(raster->palette, pras->palette, 1024);
            break;
        case 16:
        case 32:
            raster = RwRasterCreate(tw, th, d, rwRASTERTYPETEXTURE);
            break;
        }

        if (raster) {
            break;
        }
        printf("SpriteTexFromRaster raster failed...\n");
    }

    srcp = RwRasterLock(pras, 0, rwRASTERLOCKREAD);
    src_stride = RwRasterGetStride(pras);
    dstp = RwRasterLock(raster, 0, rwRASTERLOCKWRITE);
    dst_stride = RwRasterGetStride(raster);
    wsize = w * d / 8;
    for (i = 0; i < h; i++) {
        memcpy(dstp, srcp, wsize);
        srcp += src_stride;
        dstp += dst_stride;
    }
    RwRasterUnlock(raster);
    RwRasterUnlock(pras);

    return raster;
}

/*
================
RasterCreateFromImage

Makes a raster from an image, with black transparent if it has a palette. Tries for ever if it can't be made
================
*/
RwRaster *RasterCreateFromImage(RwImage *image)
{
    RwRaster *raster;
    RwInt32 w;
    RwInt32 h;
    RwInt32 d;

    w = RwImageGetWidth(image);
    h = RwImageGetHeight(image);
    d = RwImageGetDepth(image);

    for (;;) {
        switch (d) {
        case 4:
            patch_mask(image, 16);
            raster = RwRasterCreate(w, h, 0, rwRASTERTYPETEXTURE | rwRASTERFORMAT8888 | rwRASTERFORMATPAL4);
            break;
        case 8:
            patch_mask(image, 256);
            raster = RwRasterCreate(w, h, 0, rwRASTERTYPETEXTURE | rwRASTERFORMAT8888 | rwRASTERFORMATPAL8);
            break;
        case 16:
        case 32:
            raster = RwRasterCreate(w, h, d, rwRASTERTYPETEXTURE);
            break;
        }
        if (raster) {
            break;
        }
        printf("RasterCreateFromImage raster failed...\n");
    }
    while (!RwRasterSetFromImage(raster, image)) {
    }

    return raster;
}

/*
================
UTL_LoadPng2Tex

Makes a texture from the PNG file path + name + ".png". NOTE: the original doesn't give it the name. Tries for ever if
the file can't be read
================
*/
RwTexture *UTL_LoadPng2Tex(char *path, char *name)
{
    RwTexDictionary *tex_dic;
    RwImage *image;
    RwRaster *raster;
    RwRaster *nraster;
    RwTexture *texture;
    char filename[256];

    strcpy(filename, path);
    strcat(filename, name);
    strcat(filename, ".png");

    for (;;) {
        image = RwImageRead(filename);
        if (image) {
            break;
        }
        printf("SpriteTexRead image failed...[%s]\n", filename);
    }

    raster = RasterCreateFromImage(image);
    nraster = UTL_SpriteTexFromRaster(raster);
    RwRasterDestroy(raster);

    texture = RwTextureCreate(nraster);

    tex_dic = RwTexDictionaryGetCurrent();
    if (tex_dic) {
        RwTexDictionaryAddTexture(tex_dic, texture);
    }
    if (utl_tex_num >= 512) {
        DBG_FatalErr("tex num over", "", (void *) utl_tex_num, (void *) 512);
    }
    utl_raster[utl_tex_num] = nraster;
    utl_tex[utl_tex_num++] = texture;

    return texture;
}

/*
================
UTL_ChangeTexAtomicOne

Meant to put another texture in the place of the one with a name: data has the name and the new texture.
BUG: the loop uses the variable of the new texture for the old one, so nothing changes
================
*/
RpAtomic *UTL_ChangeTexAtomicOne(RpAtomic *atomic, void *data)
{
    RpGeometry *geo;
    RwTexture *tex;
    char *name;
    int i;
    int n;

    geo = atomic->geometry;
    name = ((char **) data)[0];
    tex = ((RwTexture **) data)[1];

    n = geo->matList.numMaterials;
    for (i = 0; i < n; i++) {
        tex = geo->matList.materials[i]->texture;
        if (!tex) {
            continue;
        }
        if (!strcmp(tex->name, name)) {
            geo->matList.materials[i]->texture = tex;
        }
    }

    return atomic;
}

/*
================
UTL_ChangeTexClumpOne

Meant to put the texture new_name in the place of old_name in a clump (see UTL_ChangeTexAtomicOne)
================
*/
void UTL_ChangeTexClumpOne(RpClump *clump, char *old_name, char *new_name)
{
    static void *tbl[2];

    tbl[0] = old_name;
    tbl[1] = Rwutl_TexDictionaryFindNamedTexture(new_name);
    RpClumpForAllAtomics(clump, UTL_ChangeTexAtomicOne, tbl);
}
