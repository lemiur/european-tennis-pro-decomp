// prtkanji.c -- text windows: strings drawn into a texture with a font from the disc
//
// A character takes two bytes: its code and one that isn't used (the messages have 0x80 there). The code less 32 is the number
// of the picture in the font file. The half-width katakana in msg.c stand for the pad's buttons: 0xA4 square, 0xBC circle,
// 0xBD triangle, 0xD7 cross. That follows from what the messages say and the game does with those buttons, not from the font.
//
// kwin->attribute: 1 and 2 are the font size, 0xF0000 is the writing direction (0 across, 1 down), and 0x80000000 says that the
// texture has to be drawn again. In a window with a palette, color n * 4 + 1 is the letters' in palette n, + 2 the
// background's and + 3 the shadow's.

#include "common.h"

static RwUInt32 getColorFromString(RwChar *strp);
static int render_raster(MrpKwanWindow *kwin, RwRaster *raster);
static RwBool renderKfontV(FontRenderParam *frp, RwInt32 idx);
static RwBool renderKfont(FontRenderParam *frp, RwInt32 idx);
static RwBool renderKfont_index8(FontRenderParam *frp, RwInt32 idx);
static RwBool renderKfont_index4(FontRenderParam *frp, RwInt32 idx, int len);

static char *strFilenameFontData[] = { "cdrom0:/rodin16.dat", "cdrom0:/font24.dat" };
static BYTE *byteFontPat12 = NULL;
static BYTE *byteFontPat24 = NULL;
static RwRGBA default_palette[4][4] = {
    {
        { 0, 0, 0, 0 },
        { 255, 255, 255, 255 },
        { 0, 0, 0, 0 },
        { 255, 255, 255, 32 }
    },
    {
        { 0, 0, 0, 0 },
        { 255, 255, 0, 255 },
        { 0, 0, 0, 0 },
        { 255, 255, 0, 32 }
    },
    {
        { 0, 0, 0, 0 },
        { 0, 0, 255, 255 },
        { 255, 255, 255, 255 },
        { 128, 128, 255, 32 }
    }
};
static BYTE pixelbuf[1024];

/*
================
MrpKwanInit

Loads the fonts: bit 0 the small one, bit 1 the big one. Returns FALSE if there is no memory
================
*/
RwBool MrpKwanInit(RwUInt32 loadkfont)
{
    if ((loadkfont & 1) && !byteFontPat12) {
        byteFontPat12 = Mem_Alloc(257536);
        if (!byteFontPat12) {
            MrpKwanTerm();
            return FALSE;
        }

        Cdrom_LoadFile(strFilenameFontData[0], byteFontPat12, 1);
    }

    if ((loadkfont & 2) && !byteFontPat24) {
        byteFontPat24 = Mem_Alloc(576896);
        if (!byteFontPat24) {
            MrpKwanTerm();
            return FALSE;
        }

        Cdrom_LoadFile(strFilenameFontData[1], byteFontPat24, 1);
    }

    return TRUE;
}

/*
================
MrpKwanTerm
================
*/
void MrpKwanTerm(void)
{
    if (byteFontPat12) {
        Mem_Free(byteFontPat12);
        byteFontPat12 = NULL;
    }

    if (byteFontPat24) {
        Mem_Free(byteFontPat24);
        byteFontPat24 = NULL;
    }
}

/*
================
MrpKwanWinCreate

Sets a window up. fontsize has the font in its lowest bits (1 small, 2 big), and
  0xF00     the colors: 0 32 bits, 1 16 bits, 2 a palette of 256, 3 a palette of 16
  0xF000    where to draw: 0 into the window's sprite, 1 into a raster of its own
  0xF0000   the writing direction
Returns NULL if the font isn't loaded
================
*/
MrpKwanWindow *MrpKwanWinCreate(MrpKwanWindow *kwin, RwUInt32 fontsize)
{
    if (!kwin) {
        return NULL;
    }
    kwin->mode = (fontsize & 0xF000) >> 12;
    kwin->colmode = (fontsize & 0xF00) >> 8;

    kwin->width = 0;
    kwin->height = 0;
    kwin->raster = NULL;

    kwin->sprite.raster = NULL;
    SET_COLOR(&kwin->sprite.col, 255, 255, 255, 255);

    kwin->attribute = fontsize | 0x80000000;

    SET_COLOR(&kwin->fcolor, 255, 255, 255, 128);
    SET_COLOR(&kwin->bcolor, 0, 0, 0, 0);
    SET_COLOR(&kwin->scolor, 0, 0, 0, 0);

    memcpy(kwin->palette, default_palette, sizeof(kwin->palette));

    kwin->xscale = 16;
    kwin->yscale = 16;
    kwin->xpitch = 0;
    kwin->ypitch = 0;

    kwin->bufsize = 128;
    kwin->string = Mem_Alloc(128);
    if (!kwin->string) {
        MrpKwanWinDestroy(kwin);
        return NULL;
    }
    *kwin->string = '\0';

    if ((fontsize & 1) && byteFontPat12) {
        kwin->attribute |= 1;
        return kwin;
    }

    if ((fontsize & 2) && byteFontPat24) {
        kwin->attribute |= 2;
        return kwin;
    }
    MrpKwanWinDestroy(kwin);
    return NULL;
}

/*
================
MrpKwanWinDestroy
================
*/
void MrpKwanWinDestroy(MrpKwanWindow *kwin)
{
    if (!kwin) {
        return;
    }

    if (kwin->string) {
        Mem_Free(kwin->string);
    }
}

/*
================
MrpKwan_SetMode
================
*/
void MrpKwan_SetMode(MrpKwanWindow *kwin, int mode)
{
    if (!kwin) {
        return;
    }
    kwin->mode = mode;
}

/*
================
MrpKwanSetZoom

16 is the original size
================
*/
RwBool MrpKwanSetZoom(MrpKwanWindow *kwin, RwUInt8 xscale, RwUInt8 yscale)
{
    if (!kwin) {
        return FALSE;
    }
    kwin->xscale = xscale;
    kwin->yscale = yscale;
    kwin->attribute |= 0x80000000;
    return TRUE;
}

/*
================
MrpKwanSetSize

Changes the font: 1 small, 2 big. Returns FALSE if it isn't loaded.
BUG: the mask keeps the old size and clears everything else, the writing direction as well. After the big font, the small one
has no effect
================
*/
RwBool MrpKwanSetSize(MrpKwanWindow *kwin, RwUInt32 fontsize)
{
    if (!kwin) {
        return FALSE;
    }

    if ((fontsize & 1) && byteFontPat12) {
        kwin->attribute &= 0xFF;
        kwin->attribute |= 0x80000001;
        return TRUE;
    }

    if ((fontsize & 2) && byteFontPat24) {
        kwin->attribute &= 0xFF;
        kwin->attribute |= 0x80000002;
        return TRUE;
    }
    return FALSE;
}

/*
================
MrpKwanSetColor
================
*/
RwBool MrpKwanSetColor(MrpKwanWindow *kwin, RwRGBA *fcolor, RwRGBA *bcolor, RwRGBA *scolor)
{
    if (!kwin) {
        return FALSE;
    }
    if (fcolor && (fcolor->red != kwin->fcolor.red || fcolor->green != kwin->fcolor.green
        || fcolor->blue != kwin->fcolor.blue || fcolor->alpha != kwin->fcolor.alpha)) {
        kwin->fcolor = *fcolor;
        kwin->attribute |= 0x80000000;
    }
    if (bcolor && (bcolor->red != kwin->bcolor.red || bcolor->green != kwin->bcolor.green
        || bcolor->blue != kwin->bcolor.blue || bcolor->alpha != kwin->bcolor.alpha)) {
        kwin->bcolor = *bcolor;
        kwin->attribute |= 0x80000000;
    }
    if (scolor && (scolor->red != kwin->scolor.red || scolor->green != kwin->scolor.green
        || scolor->blue != kwin->scolor.blue || scolor->alpha != kwin->scolor.alpha)) {
        kwin->scolor = *scolor;
        kwin->attribute |= 0x80000000;
    }
    return TRUE;
}

/*
================
MrpKwanSetPitch
================
*/
RwBool MrpKwanSetPitch(MrpKwanWindow *kwin, RwUInt8 xpitch, RwUInt8 ypitch)
{
    if (!kwin) {
        return FALSE;
    }
    if (xpitch != kwin->xpitch) {
        kwin->xpitch = xpitch;
        kwin->attribute |= 0x80000000;
    }
    if (ypitch != kwin->ypitch) {
        kwin->ypitch = ypitch;
        kwin->attribute |= 0x80000000;
    }

    return TRUE;
}

/*
================
MrpKwanSetWindow

Makes a texture of width by height points, or with 0 deletes it. Returns FALSE if that fails.
BUG: with mode 1 a raster that already has the right size is replaced without being destroyed
================
*/
RwBool MrpKwanSetWindow(MrpKwanWindow *kwin, RwUInt16 width, RwUInt16 height)
{
    RwRaster *raster;
    RwInt32 tw;
    RwInt32 th;
    RwRect rect;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    if (!kwin) {
        return FALSE;
    }

    if (width == kwin->sprite.w && height == kwin->sprite.h) {
        return TRUE;
    }
    if (width == 0 || height == 0) {
        if (kwin->sprite.raster) {
            RwRasterDestroy(kwin->sprite.raster);
            kwin->sprite.raster = NULL;
        }
        kwin->sprite.w = 0.0f;
        kwin->sprite.h = 0.0f;
        return TRUE;
    }

    for (tw = 1; tw < width; tw <<= 1) {
    }
    for (th = 1; th < height; th <<= 1) {
    }
    switch (kwin->mode) {
    case 0:
        if (kwin->sprite.raster) {
            raster = kwin->sprite.raster;
            if (tw != RwRasterGetWidth(raster) || th != RwRasterGetHeight(raster)) {
                RwRasterDestroy(raster);

                switch (kwin->colmode) {
                case 0:
                    raster = RwRasterCreate(tw, th, 32, rwRASTERTYPETEXTURE);
                    break;
                case 1:
                    raster = RwRasterCreate(tw, th, 16, rwRASTERTYPETEXTURE);
                    break;
                case 2:
                    raster = RwRasterCreate(tw, th, 0, rwRASTERTYPETEXTURE | rwRASTERFORMAT8888 | rwRASTERFORMATPAL8);
                    break;
                case 3:
                    raster = RwRasterCreate(tw, th, 0, rwRASTERTYPETEXTURE | rwRASTERFORMAT8888 | rwRASTERFORMATPAL4);
                    break;
                }
                if (!raster) {
                    kwin->sprite.raster = NULL;
                    kwin->sprite.w = 0.0f;
                    kwin->sprite.h = 0.0f;
                    return FALSE;
                }
            }
        } else {
            switch (kwin->colmode) {
            case 0:
                raster = RwRasterCreate(tw, th, 32, rwRASTERTYPETEXTURE);
                break;
            case 1:
                raster = RwRasterCreate(tw, th, 16, rwRASTERTYPETEXTURE);
                break;
            case 2:
                raster = RwRasterCreate(tw, th, 0, rwRASTERTYPETEXTURE | rwRASTERFORMAT8888 | rwRASTERFORMATPAL8);
                break;
            case 3:
                raster = RwRasterCreate(tw, th, 0, rwRASTERTYPETEXTURE | rwRASTERFORMAT8888 | rwRASTERFORMATPAL4);
                break;
            }
            if (!raster) {
                kwin->sprite.w = 0.0f;
                kwin->sprite.h = 0.0f;
                return FALSE;
            }
        }
        kwin->sprite.u = kwin->sprite.v = 0.0f;
        kwin->sprite.w = width;
        kwin->sprite.h = height;
        kwin->sprite.raster = raster;
        break;
    case 1:
        if (kwin->raster) {
            if (tw != RwRasterGetWidth(kwin->raster) || th != RwRasterGetHeight(kwin->raster)) {
                RwRasterDestroy(kwin->raster);
            }
        }
        switch (kwin->colmode) {
        case 0:
            kwin->raster = RwRasterCreate(tw, th, 32, rwRASTERTYPETEXTURE);
            break;
        case 1:
            kwin->raster = RwRasterCreate(tw, th, 16, rwRASTERTYPETEXTURE);
            break;
        case 2:
            kwin->raster = RwRasterCreate(tw, th, 0, rwRASTERTYPETEXTURE | rwRASTERFORMAT8888 | rwRASTERFORMATPAL8);
            break;
        case 3:
            kwin->raster = RwRasterCreate(tw, th, 0, rwRASTERTYPETEXTURE | rwRASTERFORMAT8888 | rwRASTERFORMATPAL4);
            break;
        }
        if (!kwin->raster) {
            kwin->width = 0;
            kwin->height = 0;
            return FALSE;
        }
        kwin->width = tw;
        kwin->height = th;
    }
    kwin->attribute |= 0x80000000;

    return TRUE;
}

/*
================
MrpKwanPrint

printf into a window. The texture is drawn by MrpKwanRender
================
*/
int MrpKwanPrint(MrpKwanWindow *kwin, char *fmt, ...)
{
    char buf[1024];
    va_list ap;

    if (!kwin) {
        return 0;
    }
    va_start(ap, fmt);
    vsprintf(buf, fmt, ap);

    return MrpKwanSetString(kwin, buf);
}

/*
================
MrpKwanPrint_Raster

printf into a window with a raster of its own, which is drawn at once
================
*/
int MrpKwanPrint_Raster(MrpKwanWindow *kwin, char *fmt, ...)
{
    int res;
    char buf[1024];
    va_list ap;

    if (!kwin) {
        return 0;
    }
    va_start(ap, fmt);
    vsprintf(buf, fmt, ap);

    if (!kwin) {    // tested twice in the original as well
        return 0;
    }
    res = MrpKwanSetString(kwin, buf);
    if (res) {
        MrpKwanRender_Raster(kwin);
        return 1;
    }
    return 0;
}

/*
================
MrpKwanSetString

Copies the string into the window, and makes room for it if necessary
================
*/
RwBool MrpKwanSetString(MrpKwanWindow *kwin, RwChar *string)
{
    int len;

    if (!kwin) {
        return FALSE;
    }
    if (!string || *string == '\0') {
        *kwin->string = '\0';
        kwin->attribute |= 0x80000000;
        return TRUE;
    }

    if (kwin->string) {
        if (!ourGlobals.stringFuncs.vecStrcmp(string, kwin->string)) {
            return TRUE;
        }
    }

    len = ourGlobals.stringFuncs.vecStrlen(string);
    if (len >= kwin->bufsize) {
        if (kwin->string) {
            Mem_Free(kwin->string);
        }
        kwin->bufsize = (len + 16) & ~0xF;
        kwin->string = Mem_Alloc(kwin->bufsize);
        if (!kwin->string) {
            kwin->attribute |= 0x80000000;
            kwin->bufsize = 0;
            return FALSE;
        }
    }
    ourGlobals.stringFuncs.vecStrcpy(kwin->string, string);
    kwin->count = -1;
    kwin->attribute |= 0x80000000;

    return TRUE;
}

/*
================
MrpKwanSetCount

Meant to show only the first count characters. render_raster doesn't count them, so only 0 has an effect: no text
================
*/
RwBool MrpKwanSetCount(MrpKwanWindow *kwin, RwInt16 count)
{
    if (!kwin) {
        return FALSE;
    }
    kwin->count = count;
    kwin->attribute |= 0x80000000;

    return TRUE;
}

/*
================
getColorFromString

Reads a color from eight hexadecimal digits, red first. Other characters count as 0
================
*/
static RwUInt32 getColorFromString(RwChar *strp)
{
    RwChar hc;
    RwChar lc;
    RwUInt32 r;
    RwUInt32 g;
    RwUInt32 b;
    RwUInt32 a;

    hc = *strp;
    lc = strp[1];
    r = HEX2INT(hc) * 16 + HEX2INT(lc);
    hc = strp[2];
    lc = strp[3];
    g = HEX2INT(hc) * 16 + HEX2INT(lc);
    hc = strp[4];
    lc = strp[5];
    b = HEX2INT(hc) * 16 + HEX2INT(lc);
    hc = strp[6];
    lc = strp[7];
    a = HEX2INT(hc) * 16 + HEX2INT(lc);

    return (r & 0xFF) | ((g & 0xFF) << 8) | ((b & 0xFF) << 16) | ((a & 0xFF) << 24);
}

/*
================
MrpKwanRender

Draws the window's text into its sprite if something has changed, and gives the sprite its size
================
*/
RwBool MrpKwanRender(MrpKwanWindow *kwin)
{
    RwRaster *raster;
    SprInfo *spr;

    spr = &kwin->sprite;

    if (!kwin) {
        return FALSE;
    }
    if (!kwin->sprite.raster) {
        return FALSE;
    }
    if (kwin->attribute & 0x80000000) {
        raster = kwin->sprite.raster;
        if (!raster) {
            return FALSE;
        }
        kwin->width = kwin->sprite.w;
        kwin->height = kwin->sprite.h;

        if (!render_raster(kwin, raster)) {
            return FALSE;
        }
        spr->w = kwin->width * kwin->xscale / 16;
        spr->h = kwin->height * kwin->yscale / 16;
    }
    return TRUE;
}

/*
================
MrpKwanRender_Raster
================
*/
int MrpKwanRender_Raster(MrpKwanWindow *kwin)
{
    if (!kwin) {
        return 0;
    }
    return render_raster(kwin, kwin->raster);
}

/*
================
kanji_TokenLen

Counts the characters up to the next space or control code
================
*/
int kanji_TokenLen(char *strp)
{
    int len = 0;
    char c;

    while (1) {
        c = *strp;
        switch (c) {
        case '\0':
        case 7:
        case 8:
        case 9:
        case '\n':
        case 17:
        case ' ':
        case '$':
        case '<':
        case '>':
            return len;
        }
        len++;
        strp += 2;
    }
}

/*
================
render_raster

Draws the window's text into raster. Returns 0 if that fails. The control codes in the text take one byte:
  7, 8, 9    and eight digits: the color of the letters, the background and the shadow, without a palette
  17         and a digit: the palette
  $          changes how spaces are treated: skipped, half a letter wide, as at first, or drawn like letters
  < >        letters of half or full width, with a palette
  \n         a new line
================
*/
static int render_raster(MrpKwanWindow *kwin, RwRaster *raster)
{
    int res;
    RwInt32 idx;
    RwInt16 cnt;
    RwChar *strp;
    RwUInt8 hc;
    RwUInt8 lc;
    FontRenderParam frp;
    int i;
    int j;
    int len;
    BOOL vflag;    // gets a value, but nothing uses it

    if (!kwin) {
        return 0;
    }
    assert_line(raster, 836);

    frp.half = 1;
    frp.full = 0;
    frp.shadow = 1;
    frp.palette_base = 0;

    strp = kwin->string;
    if (!strp || *strp == '\0') {
        frp.bc = COLOR2INT(&kwin->bcolor);

        RwRasterPushContext(raster);
        RwRasterClear(frp.bc);
        RwRasterPopContext();
        kwin->attribute &= ~0x80000000;
        return 1;
    }

    if (kwin->attribute & 2) {
        frp.fnth = 24;
        frp.fntw = 24;
    } else {
        frp.fntw = 16;
        frp.fnth = 12;
    }
    if (frp.fntw > kwin->width || frp.fnth > kwin->height) {
        kwin->attribute &= ~0x80000000;
        return 1;
    }

    frp.dir = (kwin->attribute & 0xF0000) >> 16;
    frp.winw = kwin->width;
    frp.winh = kwin->height;
    frp.curx = frp.cury = 0;
    frp.xpitch = kwin->xpitch;
    frp.ypitch = kwin->ypitch;

    switch (kwin->colmode) {
    case 3: {
        BYTE *buf;

        frp.buf = (RwUInt32 *) RwRasterLock(raster, 0, rwRASTERLOCKWRITE);
        assert_line(frp.buf, 882);
        frp.stride = RwRasterGetStride(raster);
        assert_line(frp.stride, 884);

        buf = (BYTE *) frp.buf;
        for (i = 0; i < frp.winh; i++) {
            BYTE *p = buf;

            for (j = 0; j < frp.winw / 2; j++) {
                *p++ = 0x22;    // two points of color 2
            }
            buf += frp.stride;
        }
        break;
    }
    case 2: {
        BYTE *buf;

        frp.buf = (RwUInt32 *) RwRasterLock(raster, 0, rwRASTERLOCKWRITE);
        assert_line(frp.buf, 901);
        frp.stride = RwRasterGetStride(raster);
        assert_line(frp.stride, 903);

        buf = (BYTE *) frp.buf;
        for (i = 0; i < frp.winh; i++) {
            for (j = 0; j < frp.winw; j++) {
                buf[i * frp.stride + j] = 2;
            }
        }
        break;
    }
    default:
        frp.buf = (RwUInt32 *) RwRasterLock(raster, 0, rwRASTERLOCKWRITE);
        assert_line(frp.buf, 918);
        frp.stride = RwRasterGetStride(raster) / sizeof(RwUInt32);
        assert_line(frp.stride, 920);
        frp.fc = COLOR2INT(&kwin->fcolor);
        frp.bc = COLOR2INT(&kwin->bcolor);
        frp.sc = COLOR2INT(&kwin->scolor);

        for (i = 0; i < frp.winh; i++) {
            for (j = 0; j < frp.winw; j++) {
                frp.buf[i * frp.stride + j] = frp.bc;
            }
        }
    }
    frp.flag_nl = 0;
    cnt = 0;
    if (kwin->count < 0) {
        kwin->count = 32767;
    }

    vflag = frp.fntw * 2 + 1 + frp.xpitch > frp.winw;

    // BUG: cnt stays 0
    while (*strp && cnt < kwin->count) {
        len = kanji_TokenLen(strp);
        switch (*strp) {
        case 7:
            frp.fc = getColorFromString(&strp[1]);
            strp += 9;
            continue;
        case 8:
            frp.bc = getColorFromString(&strp[1]);
            strp += 9;
            continue;
        case 9:
            frp.sc = getColorFromString(&strp[1]);
            strp += 9;
            continue;
        case 17:
            frp.palette_base = (*++strp - '0') * 4;
            strp++;
            continue;
        case '$':
            frp.full ^= 1;
            strp++;
            continue;
        case '<':
            frp.half = 1;
            strp++;
            continue;
        case '>':
            frp.half = 0;
            strp++;
            continue;
        case '\n':
            switch (frp.dir) {
            case 0:
                if (!frp.flag_nl) {
                    frp.cury += frp.fnth + frp.ypitch;
                }
                frp.curx = 0;
                if (frp.cury + frp.fnth + 1 > frp.winh) {
                    goto done;
                }
                break;
            case 1:
                if (!frp.flag_nl) {
                    frp.curx += frp.fntw + frp.xpitch;
                }
                frp.cury = 0;
                if (frp.curx + frp.fntw + 1 > frp.winw) {
                    goto done;
                }
            }
            frp.flag_nl = 0;
            strp++;
            continue;
        case ' ':
            if (frp.full) {
                break;
            }
            switch (frp.dir) {
            case 0:
                if (frp.curx) {
                    frp.curx += frp.fntw / 2;
                }
                break;
            case 1:
                frp.cury += frp.fnth / 2;
                break;
            }
            strp += 2;
            continue;
        }

        hc = *strp;
        lc = strp[1];

        if (hc == 0xFF && lc == 0xFE) {    // guess: the byte order mark of UTF-16
            strp += 2;
            continue;
        }

        idx = hc - 32;
        if (idx >= 0) {
            switch (kwin->colmode) {
            case 2:
                res = renderKfont_index8(&frp, idx);
                break;
            case 3:
                res = renderKfont_index4(&frp, idx, len);
                break;
            default:
                res = renderKfont(&frp, idx);
            }
            if (!res) {
                kwin->count = -1;
                goto done;
            }
        }

        strp += 2;

        continue;
    }

done:
    if (*strp == '\0') {
        kwin->count = -1;
    }

    if (!RwRasterUnlock(raster)) {
        return 0;
    }

    {    // the original's lines show this block
        RwRGBA *col;

        switch (kwin->colmode) {
        case 2:
        case 3:
            col = (RwRGBA *) RwRasterLockPalette(raster, rwRASTERLOCKWRITE);

            for (i = 0; i < 4; i++) {
                for (j = 0; j < 4; j++) {
                    *col++ = kwin->palette[i][j];
                }
            }
            if (!RwRasterUnlockPalette(raster)) {
                return 0;
            }
        }
    }

    kwin->attribute &= ~0x80000000;
    return 1;
}

/*
================
renderKfontV

Meant to draw a character turned a quarter to the right, with 32 bits a point. Nothing calls it.
BUG: every line of the character goes into the same column of the texture
================
*/
static RwBool renderKfontV(FontRenderParam *frp, RwInt32 idx)
{
    RwUInt32 *dstp0;
    RwUInt32 *dstp1;
    RwUInt32 p;
    RwUInt8 *srcp;
    RwInt32 x;
    RwInt32 y;
    RwInt32 s;
    RwInt32 dd;

    if (frp->fntw == 16) {
        srcp = &byteFontPat12[(idx + 1) * 32] - 1;
    } else if (frp->fntw == 24) {
        srcp = &byteFontPat24[(idx + 1) * 72] - 1;
    } else {
        return FALSE;
    }

    dstp0 = dstp1 = frp->buf + frp->cury * frp->stride + frp->curx;
    dd = frp->stride - frp->fntw;
    for (y = 0; y < frp->fnth; y++) {
        for (x = 0; x < frp->fntw; x++) {
            *dstp1 = frp->bc;
            dstp1++;
        }
        dstp1 += dd;
    }

    dstp0 += (frp->fnth - 1) * frp->stride;

    if (frp->sc & 0xFF000000) {
        dstp1 = dstp0 + frp->stride + 1;
    } else {
        dstp1 = NULL;
    }
    p = *srcp;
    s = 8;

    dd = frp->stride * frp->fnth;
    for (y = 0; y < frp->fnth; y++) {
        for (x = 0; x < frp->fntw; x++) {
            if (p & 1) {
                if (dstp1) {
                    *dstp1 = frp->sc;
                }
                *dstp0 = frp->fc;
            }

            dstp0 -= frp->stride;
            if (dstp1) {
                dstp1 -= frp->stride;
            }

            p >>= 1;
            if (--s == 0) {
                srcp--;
                p = *srcp;
                s = 8;
            }
        }
        dstp0 += dd;
        if (dstp1) {
            dstp1 += dd;
        }
    }

    frp->flag_nl = 0;
    frp->cury += frp->ypitch + frp->fnth;
    if (frp->cury + frp->fnth + 1 > frp->winh) {
        return FALSE;
    }
    return TRUE;
}

/*
================
renderKfont

Draws a character with 32 bits a point. Returns FALSE at the end of the window
================
*/
static RwBool renderKfont(FontRenderParam *frp, RwInt32 idx)
{
    RwUInt32 *dstp0;
    RwUInt32 *dstp1;
    RwUInt32 p;
    RwUInt8 *srcp;
    RwInt32 x;
    RwInt32 y;
    RwInt32 s;
    RwInt32 dd;

    if (frp->fntw == 16) {
        srcp = &byteFontPat12[idx * 32];
    } else if (frp->fntw == 24) {
        srcp = &byteFontPat24[idx * 72];
    } else {
        return FALSE;
    }

    dstp0 = dstp1 = frp->buf + frp->cury * frp->stride + frp->curx;
    dd = frp->stride - frp->fntw;
    for (y = 0; y < frp->fnth; y++) {
        for (x = 0; x < frp->fntw; x++) {
            *dstp1 = frp->bc;
            dstp1++;
        }
        dstp1 += dd;
    }

    if (frp->sc & 0xFF000000) {
        dstp1 = dstp0 + frp->stride + 1;
    } else {
        dstp1 = NULL;
    }
    p = *srcp;
    s = 8;

    dd = frp->stride - frp->fntw;
    for (y = 0; y < frp->fnth; y++) {
        for (x = 0; x < frp->fntw; x++) {
            if (p & 0x80) {
                if (dstp1) {
                    *dstp1 = frp->sc;
                }
                *dstp0 = frp->fc;
            }

            dstp0++;
            if (dstp1) {
                dstp1++;
            }

            p <<= 1;
            if (--s == 0) {
                srcp++;
                p = *srcp;
                s = 8;
            }
        }
        dstp0 += dd;
        if (dstp1) {
            dstp1 += dd;
        }
    }

    frp->flag_nl = 0;
    frp->curx += frp->xpitch + frp->fntw;
    if (frp->curx + frp->fntw + 1 > frp->winw) {
        frp->curx = 0;
        frp->cury += frp->ypitch + frp->fnth;
        frp->flag_nl = 1;
        if (frp->cury + frp->fnth + 1 > frp->winh) {
            return FALSE;
        }
    }
    return TRUE;
}

/*
================
renderKfont_index8

Draws a character with 8 bits a point. Returns FALSE at the end of the window
================
*/
static RwBool renderKfont_index8(FontRenderParam *frp, RwInt32 idx)
{
    BYTE *dstp0;
    BYTE *dstp1;
    DWORD p;
    BYTE *srcp;
    int x;
    int y;
    int s;
    int dd;
    int w;
    int h;
    int shift;
    int count;
    BYTE mask;
    BYTE fcol;
    BYTE bcol;
    BYTE scol;

    fcol = frp->palette_base + 1;
    bcol = frp->palette_base + 2;
    scol = frp->palette_base + 3;

    if (frp->fntw == 16) {
        srcp = &byteFontPat12[idx * 32];
    } else if (frp->fntw == 24) {
        srcp = &byteFontPat24[idx * 72];
    } else {
        return FALSE;
    }
    if (frp->half) {
        dd = frp->stride - frp->fntw / 2;
        shift = 2;
        count = 4;
        mask = 0xC0;    // two points of the font are one on the screen
        w = frp->fntw / 2;
        h = frp->fnth;
    } else {
        dd = frp->stride - frp->fntw;
        shift = 1;
        count = 8;
        mask = 0x80;
        w = frp->fntw;
        h = frp->fnth;
    }

    dstp0 = dstp1 = (BYTE *) frp->buf + frp->cury * frp->stride + frp->curx;
    for (y = 0; y < h; y++) {
        for (x = 0; x < w; x++) {
            *dstp1 = bcol;
            dstp1++;
        }
        dstp1 += dd;
    }

    if (frp->shadow) {
        dstp1 = dstp0 + frp->stride + 1;
    } else {
        dstp1 = NULL;
    }
    p = *srcp;
    s = count;

    for (y = 0; y < h; y++) {
        for (x = 0; x < w; x++) {
            if (p & mask) {
                if (dstp1) {
                    *dstp1 = scol;
                }
                *dstp0 = fcol;
            }

            dstp0++;
            if (dstp1) {
                dstp1++;
            }

            p <<= shift;
            if (--s == 0) {
                srcp++;
                p = *srcp;
                s = count;
            }
        }
        dstp0 += dd;
        if (dstp1) {
            dstp1 += dd;
        }
    }

    if (frp->dir == 0) {
        frp->flag_nl = 0;
        frp->curx += w + frp->xpitch;
        if (frp->curx + w + 1 > frp->winw) {
            frp->curx = 0;
            frp->cury += h + frp->ypitch;
            frp->flag_nl = 1;
            if (frp->cury + h + 1 > frp->winh) {
                return FALSE;
            }
        }
    } else {
        frp->flag_nl = 0;
        frp->cury += h + frp->ypitch;
        if (frp->cury + h + 1 > frp->winh) {
            frp->cury = 0;
            frp->curx += w + frp->xpitch;
            frp->flag_nl = 1;
            if (frp->curx + w + 1 > frp->winw) {
                return FALSE;
            }
        }
    }
    return TRUE;
}

// the character 0xFB61 of Shift-JIS in 24 by 24 points (guess: for a font without it). Nothing asks for it
static BYTE data_FB61[] = {
    0, 127, 252, 127, 96, 12, 127, 96, 12, 12, 96, 12, 12, 127, 252, 12, 127, 252, 12, 97, 128, 12, 97, 128, 127,
    97, 128, 127, 97, 128, 12, 127, 254, 12, 127, 254, 12, 127, 254, 12, 96, 192, 12, 96, 192, 12, 96, 96, 12, 96,
    96, 15, 96, 50, 127, 99, 58, 120, 111, 30, 1, 252, 14, 1, 240, 6, 0, 0, 0, 0, 0, 0
};

/*
================
renderKfont_index4

Draws a character with 4 bits a point, first into pixelbuf with one byte for each. Starts a new line if the len characters up
to the next space don't fit. Returns FALSE at the end of the window
================
*/
static RwBool renderKfont_index4(FontRenderParam *frp, RwInt32 idx, int len)
{
    BYTE *dstp0;
    DWORD p;
    BYTE *srcp;
    int x;
    int y;
    int s;
    int dd;
    int w;
    int h;
    int shift;
    int count;
    BYTE mask;
    BYTE fcol;
    BYTE bcol;
    BYTE scol;
    BYTE *tmpp0;
    BYTE *tmpp1;

    fcol = frp->palette_base + 1;
    bcol = frp->palette_base + 2;
    scol = frp->palette_base + 3;
    if (len <= 0) {
        len = 1;
    }

    if (idx >= 0) {
        if (frp->fntw == 16) {
            srcp = &byteFontPat12[idx * 32];
        } else if (frp->fntw == 24) {
            srcp = &byteFontPat24[idx * 72];
        } else {
            return FALSE;
        }
    } else {
        srcp = data_FB61;
    }

    if (frp->half) {
        dd = frp->stride - frp->fntw / 4;
        shift = 2;
        count = 4;
        mask = 0xC0;    // two points of the font are one on the screen
        w = frp->fntw / 2;
        h = frp->fnth;
    } else {
        dd = frp->stride - frp->fntw / 2;
        shift = 1;
        count = 8;
        mask = 0x80;
        w = frp->fntw;
        h = frp->fnth;
    }

    if (frp->dir == 0) {
        if (frp->curx + w * len + 2 > frp->winw) {
            frp->curx = 0;
            frp->cury += h + frp->ypitch;
            frp->flag_nl = 1;
            if (frp->cury + h + 1 > frp->winh) {
                return FALSE;
            }
        }
    } else {
        if (frp->cury + h * len + 1 > frp->winh) {
            frp->cury = 0;
            frp->curx += w + frp->xpitch;
            frp->flag_nl = 1;
            if (frp->curx + w + 2 > frp->winw) {
                return FALSE;
            }
        }
    }

    memset(pixelbuf, bcol, sizeof(pixelbuf));

    p = *srcp;
    s = count;

    tmpp0 = pixelbuf;
    tmpp1 = pixelbuf + w + 2;    // the shadow: one line down and one to the right. A line has w + 1 points
    for (y = 0; y < h; y++) {
        for (x = 0; x < w; x++) {
            if (p & mask) {
                *tmpp0 = fcol;
                *tmpp1 = scol;
            }

            tmpp0++;
            tmpp1++;

            p <<= shift;
            if (--s == 0) {
                srcp++;
                p = *srcp;
                s = count;
            }
        }
        tmpp0++;
        tmpp1++;
    }

    tmpp0 = pixelbuf;
    tmpp1 = pixelbuf + 1;
    dstp0 = (BYTE *) frp->buf + frp->cury * frp->stride + frp->curx / 2;

    for (y = 0; y < h; y++) {
        for (x = 0; x < w / 2; x++) {
            *dstp0 = (*tmpp1 << 4) | *tmpp0;    // the left point is in the low half

            dstp0++;
            tmpp0 += 2;
            tmpp1 += 2;
        }

        dstp0 += frp->stride - w / 2;
        tmpp0++;
        tmpp1++;
    }

    if (frp->dir == 0) {
        frp->flag_nl = 0;
        frp->curx += w + frp->xpitch;
        if (frp->curx + w + 2 > frp->winw) {
            frp->curx = 0;
            frp->cury += h + frp->ypitch;
            frp->flag_nl = 1;
            if (frp->cury + h + 1 > frp->winh) {
                return FALSE;
            }
        }
    } else {
        frp->flag_nl = 0;
        frp->cury += h + frp->ypitch;
        if (frp->cury + h + 1 > frp->winh) {
            frp->cury = 0;
            frp->curx += w + frp->xpitch;
            frp->flag_nl = 1;
            if (frp->curx + w + 2 > frp->winw) {
                return FALSE;
            }
        }
    }
    return TRUE;
}
