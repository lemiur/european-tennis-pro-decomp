// dbg_font.c -- text for error messages and debug displays
//
// There are two fonts. The one in use is a texture with characters of 8 by 16 pixels: DBG_FontInitialize loads it and
// DBG_FontPrint draws with it. The other is a character set of RenderWare in a DbgFont, for the functions that end in 2
// and those for colours. Nothing draws with that one. Where a DbgFont is NULL, dbg_font_info is used.

#include "common.h"

DbgFont dbg_font_info;
RwTexture *dbg_font_tex;

/*
================
DBG_FontInitialize2

Makes the character set in light grey on black
================
*/
void DBG_FontInitialize2(DbgFont *font)
{
    if (!font) {
        font = &dbg_font_info;
    }

    font->fore.red = 160;
    font->fore.green = 160;
    font->fore.blue = 160;
    font->fore.alpha = 160;
    font->back.red = 0;
    font->back.green = 0;
    font->back.blue = 0;
    font->back.alpha = 128;

    Mem_SetType(-10);
    font->font = RtCharsetCreate(&font->fore, &font->back);
    Mem_ReturnType();
}

/*
================
DBG_FontInitialize

Loads the texture
================
*/
void DBG_FontInitialize(DbgFont *font)
{
    dbg_font_tex = UTL_LoadTim2Tex("cdrom0:/", "font", 0, 0.0f, 1);
}

/*
================
DBG_FontFinalize2
================
*/
void DBG_FontFinalize2(DbgFont *font)
{
    if (!font) {
        font = &dbg_font_info;
    }

    RtCharsetDestroy(font->font);
}

/*
================
DBG_FontFinalize
================
*/
void DBG_FontFinalize(DbgFont *font)
{
    RwRasterDestroy(dbg_font_tex->raster);
    RwTextureDestroy(dbg_font_tex);
}

/*
================
DBG_FontPrint

Draws white text at x, y, with the format of printf. It always reads 12 arguments, given or not, and they have to be
integers or pointers. The font isn't used
================
*/
void DBG_FontPrint(DbgFont *font, RwInt32 x, RwInt32 y, RwChar *format, ...)
{
    static RwChar buffer[128];
    static long args[12];
    static RwIm2DVertex v2d[4];
    va_list ap;
    RwInt32 i;
    char *p;
    float ras_w;
    float ras_h;
    RwRaster *ras;
    int c;
    float u;
    float v;
    float w;
    float h;

    Mem_SetType(-14);

    va_start(ap, format);
    for (i = 0; i < 12; i++) {
        args[i] = va_arg(ap, long);
    }
    sprintf(buffer, format, args[0], args[1], args[2], args[3], args[4], args[5], args[6], args[7], args[8], args[9],
        args[10], args[11]);

    ras = dbg_font_tex->raster;
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, ras);
    ras_w = RwRasterGetWidth(ras);
    ras_h = RwRasterGetHeight(ras);
    w = 8.0f / ras_w;
    h = 16.0f / ras_h;
    for (i = 0; i < 4; i++) {
        RwIm2DVertexSetIntRGBA(&v2d[i], 255, 255, 255, 255);
    }

    p = buffer;
    while (*p) {
        SET_VECTOR(&v2d[0].u.els.scrVertex, x, y, 0.0f);
        SET_VECTOR(&v2d[1].u.els.scrVertex, x + 8, y, 0.0f);
        SET_VECTOR(&v2d[2].u.els.scrVertex, x + 8, y + 16, 0.0f);
        SET_VECTOR(&v2d[3].u.els.scrVertex, x, y + 16, 0.0f);

        c = *p;
        if (c >= 128) {    // BUG: never true, because char is signed. Such characters come out negative, and so does v
            c = ' ';
        }

        u = (c & 0x1F) * 8.0f / ras_w;
        v = (c >> 5) * 16.0f / ras_h;
        v2d[0].u.els.u = u;
        v2d[0].u.els.v = v;
        v2d[0].u.els.recipZ = 1.0f;
        v2d[1].u.els.u = u + w;
        v2d[1].u.els.v = v;
        v2d[1].u.els.recipZ = 1.0f;
        v2d[2].u.els.u = u + w;
        v2d[2].u.els.v = v + h;
        v2d[2].u.els.recipZ = 1.0f;
        v2d[3].u.els.u = u;
        v2d[3].u.els.v = v + h;
        v2d[3].u.els.recipZ = 1.0f;

        RwIm2DRenderPrimitive(rwPRIMTYPETRIFAN, v2d, 4);
        x += 8;
        p++;
    }
    Mem_ReturnType();
}

/*
================
DBG_FontSetColor
================
*/
void DBG_FontSetColor(DbgFont *font, RwRGBA *fore)
{
    if (!font) {
        font = &dbg_font_info;
    }

    font->fore = *fore;

    RtCharsetSetColors(font->font, &font->fore, &font->back);
}

/*
================
DBG_FontSetColors
================
*/
void DBG_FontSetColors(DbgFont *font, RwRGBA *fore, RwRGBA *back)
{
    if (!font) {
        font = &dbg_font_info;
    }

    font->fore = *fore;
    font->back = *back;

    RtCharsetSetColors(font->font, &font->fore, &font->back);
}

/*
================
DBG_FontGetCharset
================
*/
RtCharset *DBG_FontGetCharset(DbgFont *font)
{
    if (!font) {
        font = &dbg_font_info;
    }
    return font->font;
}

/*
================
DBG_FontGetForegroundColor
================
*/
RwRGBA *DBG_FontGetForegroundColor(DbgFont *font)
{
    if (!font) {
        font = &dbg_font_info;
    }
    return &font->fore;
}

/*
================
DBG_FontGetBackgroundColor
================
*/
RwRGBA *DBG_FontGetBackgroundColor(DbgFont *font)
{
    if (!font) {
        font = &dbg_font_info;
    }
    return &font->back;
}

/*
================
DBG_FontGetInfoAdr
================
*/
DbgFont *DBG_FontGetInfoAdr(void)
{
    return &dbg_font_info;
}
