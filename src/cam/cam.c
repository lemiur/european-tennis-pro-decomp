// cam.c -- cameras: a pool of RenderWare cameras that share one frame buffer and one z buffer

#include "common.h"

static void cam_SetNearClip(RwCamera *rwcam, float f);
static void cam_SetFarClip(RwCamera *rwcam, float f);
static void cam_SetFog(RwCamera *rwcam, float dist);
static void cam_SetFocus(RwCamera *rwcam, float fx, float fy);

static RwCamera *cam_rw_ary[256];
static int cam_rw_use[256];
static Cam *cam_current;
static int cam_num;
static int cam_enable;
static RwRaster *cam_image_raster;
static RwRaster *cam_zbuf_raster;
static int cam_width;
static int cam_height;

/*
================
CAM_InitMdul

Creates the frame buffer, the z buffer and num cameras, at most 255. The first camera owns the two buffers, the
others get sub-rasters of them. Returns how many cameras there are
================
*/
int CAM_InitMdul(RpWorld *world, int num, int width, int height)
{
    RwCamera *rwcam;
    RwRaster *sub_raster;
    RwRaster *sub_z_raster;
    int n;
    RwRect rect;

    if (num >= 256) {
        num = 255;
    }
    cam_current = NULL;
    cam_image_raster = RwRasterCreate(width, height, 0, rwRASTERTYPECAMERA);
    cam_zbuf_raster = RwRasterCreate(width, height, 0, rwRASTERTYPEZBUFFER);
    rect.x = 0;
    rect.y = 0;
    rect.w = width;
    rect.h = height;
    for (n = 0; n < num; n++) {
        rwcam = cam_rw_ary[n] = RwCameraCreate();
        if (!rwcam) {
            break;
        }
        RwCameraSetFrame(rwcam, RwFrameCreate());
        if (n == 0) {
            RwCameraSetRaster(rwcam, cam_image_raster);
            RwCameraSetZRaster(rwcam, cam_zbuf_raster);
            sub_raster = RwCameraGetRaster(rwcam);
            sub_z_raster = RwCameraGetZRaster(rwcam);
        } else {
            RwCameraSetRaster(rwcam, RwRasterCreate(0, 0, 0, rwRASTERTYPECAMERA));
            RwRasterSubRaster(RwCameraGetRaster(rwcam), sub_raster, &rect);
            RwCameraSetZRaster(rwcam, RwRasterCreate(0, 0, 0, rwRASTERTYPEZBUFFER));
            RwRasterSubRaster(RwCameraGetZRaster(rwcam), sub_z_raster, &rect);
        }
        cam_SetNearClip(rwcam, 0.5f);
        cam_SetFarClip(rwcam, 100.0f);
        cam_SetFog(rwcam, 5.0f);
        cam_SetFocus(rwcam, 4.5f, 4.5f * 1.3f);
        if (world) {
            RpWorldAddCamera(world, rwcam);
        }
        cam_rw_use[n] = 0;
    }
    cam_num = n;
    cam_enable = 0;
    cam_width = width;
    cam_height = height;

    return cam_num;
}

/*
================
CAM_TermMdul

Destroys the cameras. Returns 1 if one of them could not be destroyed, otherwise 0
================
*/
int CAM_TermMdul(void)
{
    int i;
    int err;

    err = 0;
    for (i = cam_num - 1; i >= 0; i--) {
        if (!RwCameraDestroy(cam_rw_ary[i])) {
            err = 1;
        }
    }
    return err;
}

/*
================
CAM_Init

Takes camera no of the pool for cam and gives it the default settings. Returns -1 if it is in use or does not exist
================
*/
int CAM_Init(Cam *cam, int no)
{
    if (cam_rw_use[no]) {
        return -1;
    }
    if (no < cam_num) {
        cam_rw_use[no] = 1;
        cam->rw_cam = cam_rw_ary[no];
        cam->far_clip = 100.0f;
        cam->near_clip = 0.5f;
        cam->fog_dist = 50.0f;
        cam->fx = 4.5f;
        cam->fy = 4.5f * 1.3f;
        CAM_SetRwParam(cam);
        return 0;
    } else {
        return -1;
    }
}

/*
================
CAM_Term

Gives cam's camera back to the pool. Returns -1 if it is not one of the pool's
================
*/
int CAM_Term(Cam *cam)
{
    int i;

    for (i = 0; i < 256; i++) {
        if (cam->rw_cam == cam_rw_ary[i]) {
            break;
        }
    }
    if (i < 256) {
        cam_rw_use[i] = 0;
        cam->rw_cam = NULL;
        return 0;
    } else {
        return -1;
    }
}

/*
================
CAM_SetCurrent

Makes cam the camera that the functions without a camera parameter use. Ends an update that is still open
================
*/
int CAM_SetCurrent(Cam *cam)
{
    if (cam_current != cam) {
        if (cam_enable) {
            RwCameraEndUpdate(cam_current->rw_cam);
            cam_enable = 0;
        }
        cam_current = cam;
    }
    return 0;
}

/*
================
CAM_Clear

Clears the image and the z buffer
================
*/
int CAM_Clear(void)
{
    static RwRGBA col = { 1, 1, 1, 0 };

    if (!RwCameraClear(cam_current->rw_cam, &col, rwCAMERACLEARIMAGE | rwCAMERACLEARZ)) {
        return -1;
    } else {
        return 0;
    }
}

/*
================
CAM_ClearZ

Clears the z buffer only
================
*/
int CAM_ClearZ(void)
{
    if (!RwCameraClear(cam_current->rw_cam, NULL, rwCAMERACLEARZ)) {
        return -1;
    } else {
        return 0;
    }
}

/*
================
CAM_Begin

Starts drawing with the current camera
================
*/
int CAM_Begin(void)
{
    if (cam_enable) {
        CAM_End();
    }
    CAM_SetRwCamera(cam_current);
    if (!cam_enable) {
        RwCameraBeginUpdate(cam_current->rw_cam);
        cam_enable = 1;
    }

    return 0;
}

/*
================
CAM_End

Ends drawing. Returns -1 if it had not been started
================
*/
int CAM_End(void)
{
    if (!cam_enable) {
        return -1;
    }
    RwCameraEndUpdate(cam_current->rw_cam);
    cam_enable = 0;

    return 0;
}

/*
================
CAM_ShowRaster

Ends drawing if necessary and shows the picture at the next vertical sync
================
*/
void CAM_ShowRaster(void)
{
    if (cam_enable) {
        CAM_End();
    }
    RwCameraShowRaster(cam_current->rw_cam, NULL, rwRASTERFLIPWAITVSYNC);
}

/*
================
CAM_GetCurrent
================
*/
Cam *CAM_GetCurrent(void)
{
    return cam_current;
}

/*
================
CAM_SetRwCamera

Moves the RenderWare camera to cam's position and angles, and works out inv_mtx, which goes the other way
================
*/
void CAM_SetRwCamera(Cam *cam)
{
    RwFrame *frame;
    RwMatrix *mtx;
    RwV3d *worg;
    RwV3d v;
    RwReal rot;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    frame = RwCameraGetFrame(cam->rw_cam);
    mtx = RwFrameGetMatrix(frame);
    worg = RpWorldGetOrigin(RwCameraGetWorld(cam->rw_cam));
    Magmtx_InitMatrix(mtx);
    v.x = worg->x + cam->p.x;
    v.y = worg->y + cam->p.y;
    v.z = worg->z + cam->p.z;
    Magmtx_Translate(mtx, &v);
    Magmtx_RotateZXY(mtx, &cam->r);
    RwMatrixUpdate(mtx);
    RwFrameUpdateObjects(frame);

    RwV3dScale(&v, &v, -1.0f);
    Magmtx_InitMatrix(&cam->inv_mtx);
    Magmtx_RotateZ(&cam->inv_mtx, -cam->r.z);
    Magmtx_RotateX(&cam->inv_mtx, -cam->r.x);
    Magmtx_RotateY(&cam->inv_mtx, -cam->r.y);
    Magmtx_Translate(&cam->inv_mtx, &v);
}

/*
================
cam_SetWindow

Not called. RwRasterSubRaster takes the sub-raster first, so both calls have their rasters the wrong way round, and
the second one asks for the image raster where the z raster belongs
================
*/
static void cam_SetWindow(RwCamera *rwcam, int x, int y, int w, int h)
{
    RwRect rect;

    rect.x = x;
    rect.y = y;
    rect.w = w;
    rect.h = h;
    RwRasterSubRaster(cam_image_raster, RwCameraGetRaster(rwcam), &rect);
    RwRasterSubRaster(cam_zbuf_raster, RwCameraGetRaster(rwcam), &rect);
}

/*
================
cam_SetNearClip
================
*/
static void cam_SetNearClip(RwCamera *rwcam, float f)
{
    RwCameraSetNearClipPlane(rwcam, f);
}

/*
================
cam_SetFarClip
================
*/
static void cam_SetFarClip(RwCamera *rwcam, float f)
{
    RwCameraSetFarClipPlane(rwcam, f);
}

/*
================
cam_SetFog
================
*/
static void cam_SetFog(RwCamera *rwcam, float dist)
{
    RwCameraSetFogDistance(rwcam, dist);
}

/*
================
cam_SetFocus

The view window is 1 / focus
================
*/
static void cam_SetFocus(RwCamera *rwcam, float fx, float fy)
{
    RwV2d win;

    win.x = 1.0f / fx;
    win.y = 1.0f / fy;
    RwCameraSetViewWindow(rwcam, &win);
}

/*
================
CAM_SetRwParam

Copies cam's settings to its RenderWare camera
================
*/
void CAM_SetRwParam(Cam *cam)
{
    cam_SetFarClip(cam->rw_cam, cam->far_clip);
    cam_SetNearClip(cam->rw_cam, cam->near_clip);
    cam_SetFog(cam->rw_cam, cam->fog_dist);
    cam_SetFocus(cam->rw_cam, cam->fx, cam->fy);
}

/*
================
CAM_SetNearClip
================
*/
void CAM_SetNearClip(Cam *cam, float f)
{
    cam->near_clip = f;
    cam_SetNearClip(cam->rw_cam, f);
}

/*
================
CAM_SetFarClip
================
*/
void CAM_SetFarClip(Cam *cam, float f)
{
    cam->far_clip = f;
    cam_SetFarClip(cam->rw_cam, f);
}

/*
================
CAM_SetFog

Unlike the functions above, does not store the value in cam
================
*/
void CAM_SetFog(Cam *cam, float dist)
{
    cam_SetFog(cam->rw_cam, dist);
}

/*
================
CAM_SetFocusXY
================
*/
void CAM_SetFocusXY(Cam *cam, float fx, float fy)
{
    cam->fx = fx;
    cam->fy = fy;
    cam_SetFocus(cam->rw_cam, fx, fy);
}

/*
================
CAM_SetDefaultFocus
================
*/
void CAM_SetDefaultFocus(Cam *cam)
{
    CAM_SetFocusXY(cam, 4.5f, 4.5f * 1.3f);
}

/*
================
CAM_SetFocus

Sets both from one value. The defaults have the same ratio: 5.85 is 4.5 * 1.3
================
*/
void CAM_SetFocus(Cam *cam, float f)
{
    CAM_SetFocusXY(cam, f, f * 1.3f);
}

/*
================
CAM_ChangeWorld

Moves the cameras that are in old_world to new_world
================
*/
void CAM_ChangeWorld(RpWorld *old_world, RpWorld *new_world)
{
    int i;

    for (i = 0; i < cam_num; i++) {
        if (RwCameraGetWorld(cam_rw_ary[i]) == old_world) {
            RpWorldAddCamera(new_world, cam_rw_ary[i]);
        }
    }
}

/*
================
CAM_WatchPnt

Turns cam towards the point p
================
*/
void CAM_WatchPnt(Cam *cam, MagVec *p)
{
    MagVec v;
    float xz;

    RwV3dSub(&v, p, &cam->p);
    xz = Magvec_GetSizeVectorXZ(&v);
    cam->r.x = -RAD2DEG(atan2f(v.y, xz));
    cam->r.y = RAD2DEG(atan2f(v.x, v.z));
    cam->r.z = 0.0f;
}

/*
================
CAM_TransRWCoord

Transforms a position into cam's coordinates
================
*/
void CAM_TransRWCoord(Cam *cam, MagVec *dst, MagVec *pos)
{
    RpWorld *world;

    world = RwCameraGetWorld(cam->rw_cam);
    RwV3dAdd(dst, pos, RpWorldGetOrigin(world));
    Magmtx_Transform(&cam->inv_mtx, dst, dst);
}

/*
================
CAM_Trans2D

Projects src, a position in cam's coordinates, to pixels from the middle of the screen; z is kept
================
*/
void CAM_Trans2D(Cam *cam, MagVec *dst, MagVec *src)
{
    RwCamera *rw_cam;
    RwV2d *v;

    rw_cam = cam->rw_cam;
    v = RwCameraGetViewWindow(rw_cam);
    if (fabsf(src->z) == 0.0f) {
        dst->x = dst->y = 0.0f;
    } else {
        dst->x = cam_width * 0.5f * src->x / (-src->z * v->x);
        dst->y = cam_height * 0.5f * src->y / (-src->z * v->y);
    }
    dst->z = src->z;
}

/*
================
CAM_DirectToCam

Rotates src by cam's angles
================
*/
void CAM_DirectToCam(Cam *cam, MagVec *dst, MagVec *src)
{
    MagMtx mtx;

    Magmtx_InitMatrix(&mtx);
    Magmtx_RotateZXY(&mtx, &cam->r);
    Magmtx_TransformRot(&mtx, dst, src);
}
