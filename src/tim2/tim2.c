// tim2.c -- pictures in Sony's TIM2 format: finding the parts of a file, reading and changing colors, sending the picture to
// the graphics chip (GS), and writing the screen to a file
//
// A file has a header and one or more pictures. Each picture has a header, perhaps a table of its smaller versions (mip maps)
// and free space for the user, then the texels and then the colors (CLUT). A "CLUT2" file has colors only.
// ImageType is one of the TIM2_ values. The lower 6 bits of ClutType are one, too. Its bit 6 says that the colors are in
// the order that the GS wants, bit 7 that they aren't stored in blocks (CSM2).

#include "common.h"

// the pixel formats of the GS, with the names of Sony's manual
#define PSMCT32  0
#define PSMCT24  1
#define PSMCT16  2
#define PSMCT16S 10
#define PSMT8    19
#define PSMT4    20
#define PSMT8H   27
#define PSMT4HL  36
#define PSMT4HH  44
#define PSMZ32   48
#define PSMZ24   49
#define PSMZ16   50
#define PSMZ16S  58

static void Tim2LoadTexture(int psm, u_int tbp, int tbw, int w, int h, u_long128 *pImage);
static int Tim2CalcBufWidth(int psm, int w);
static int Tim2CalcBufSize(int psm, int w, int h);
static int Tim2GetLog2(int n);

/*
================
Tim2CheckFileHeaer

Returns 1 for a TIM2 file, 2 for a CLUT2 file and 0 for anything else
================
*/
int Tim2CheckFileHeaer(void *pTim2)
{
    TIM2_FILEHEADER *pFileHdr = pTim2;
    int i;

    // BUG: with || one right letter is enough. All four must be right
    if (pFileHdr->FileId[0] == 'T' || pFileHdr->FileId[1] == 'I' || pFileHdr->FileId[2] == 'M' || pFileHdr->FileId[3] == '2') {
        i = 1;
    } else if (pFileHdr->FileId[0] == 'C' || pFileHdr->FileId[1] == 'L' || pFileHdr->FileId[2] == 'T' || pFileHdr->FileId[3] == '2') {
        i = 2;
    } else {
        printf("Tim2CheckFileHeaer: TIM2 is broken %02X,%02X,%02X,%02X\n", pFileHdr->FileId[0], pFileHdr->FileId[1],
               pFileHdr->FileId[2], pFileHdr->FileId[3]);
        return 0;
    }

    if (!(pFileHdr->FormatVersion == 3
        || (pFileHdr->FormatVersion == 4 && (pFileHdr->FormatId == 0 || pFileHdr->FormatId == 1)))) {
        printf("Tim2CheckFileHeaer: TIM2 is broken (2)\n");
        return 0;
    }
    return i;
}

/*
================
Tim2GetPictureHeader

Returns the header of picture imgno, or NULL when there are fewer
================
*/
TIM2_PICTUREHEADER *Tim2GetPictureHeader(void *pTim2, int imgno)
{
    TIM2_FILEHEADER *pFileHdr = pTim2;
    TIM2_PICTUREHEADER *pPictHdr;
    int i;

    if (imgno >= pFileHdr->Pictures) {
        printf("Tim2GetPictureHeader: Illegal image no.(%d)\n", imgno);
        return NULL;
    }

    // format 0 has everything on multiples of 16 bytes, format 1 of 128
    if (pFileHdr->FormatId == 0) {
        pPictHdr = (TIM2_PICTUREHEADER *) ((char *) pTim2 + sizeof(TIM2_FILEHEADER));
    } else {
        pPictHdr = (TIM2_PICTUREHEADER *) ((char *) pTim2 + 128);
    }

    for (i = 0; i < imgno; i++) {
        pPictHdr = (TIM2_PICTUREHEADER *) ((char *) pPictHdr + pPictHdr->TotalSize);
    }
    return pPictHdr;
}

/*
================
Tim2IsClut2

Tells whether the picture has colors only
================
*/
int Tim2IsClut2(TIM2_PICTUREHEADER *ph)
{
    if (ph->MipMapTextures == 0) {
        return 1;
    } else {
        return 0;
    }
}

/*
================
Tim2GetMipMapPictureSize

Stores the width and height of a mip map level, where the caller wants them. Returns its size in bytes, a multiple of 16
================
*/
int Tim2GetMipMapPictureSize(TIM2_PICTUREHEADER *ph, int mipmap, int *pWidth, int *pHeight)
{
    int w;
    int h;
    int n;

    w = ph->ImageWidth >> mipmap;
    h = ph->ImageHeight >> mipmap;
    if (pWidth) {
        *pWidth = w;
    }
    if (pHeight) {
        *pHeight = h;
    }

    n = w * h;
    switch (ph->ImageType) {
    case TIM2_RGB16:
        n *= 2;
        break;
    case TIM2_RGB24:
        n *= 3;
        break;
    case TIM2_RGB32:
        n *= 4;
        break;
    case TIM2_IDTEX4:
        n /= 2;
        break;
    case TIM2_IDTEX8:
        break;
    }

    n = (n + 15) & ~15;
    return n;
}

/*
================
Tim2GetMipMapHeader

Returns the table of the mip maps, or NULL when there are none, and stores its size
================
*/
TIM2_MIPMAPHEADER *Tim2GetMipMapHeader(TIM2_PICTUREHEADER *ph, int *pSize)
{
    TIM2_MIPMAPHEADER *pMmHdr;
    static const char mmsize[] = { 0, 0, 32, 32, 32, 48, 48, 48 };    // for each number of textures

    if (ph->MipMapTextures > 1) {
        pMmHdr = (TIM2_MIPMAPHEADER *) (ph + 1);
    } else {
        pMmHdr = NULL;
    }

    if (pSize) {
        *pSize = mmsize[ph->MipMapTextures];
    }
    return pMmHdr;
}

/*
================
Tim2GetUserSpace

Returns the user's space, or NULL when there is none, and stores its size
================
*/
void *Tim2GetUserSpace(TIM2_PICTUREHEADER *ph, int *pSize)
{
    void *pUserSpace;
    static const char mmsize[] = {    // the picture header and the mip map table, for each number of textures
        sizeof(TIM2_PICTUREHEADER), sizeof(TIM2_PICTUREHEADER), sizeof(TIM2_PICTUREHEADER) + 32,
        sizeof(TIM2_PICTUREHEADER) + 32, sizeof(TIM2_PICTUREHEADER) + 32, sizeof(TIM2_PICTUREHEADER) + 48,
        sizeof(TIM2_PICTUREHEADER) + 48, sizeof(TIM2_PICTUREHEADER) + 48
    };

    if (ph->HeaderSize == mmsize[ph->MipMapTextures]) {
        if (pSize) {
            *pSize = 0;
        }
        return NULL;
    }

    pUserSpace = (char *) ph + mmsize[ph->MipMapTextures];
    if (pSize) {
        TIM2_EXHEADER *pExHdr;

        pExHdr = pUserSpace;
        if (pExHdr->ExHeaderId[0] != 'e' || pExHdr->ExHeaderId[1] != 'X' || pExHdr->ExHeaderId[2] != 't'
            || pExHdr->ExHeaderId[3] != 0) {
            *pSize = ph->HeaderSize - mmsize[ph->MipMapTextures];
        } else {
            *pSize = pExHdr->UserSpaceSize;
        }
    }
    return pUserSpace;
}

/*
================
Tim2GetUserData

Returns the user's data, or NULL when there is none, and stores its size. It follows the extended header, if there is one
================
*/
void *Tim2GetUserData(TIM2_PICTUREHEADER *ph, int *pSize)
{
    void *pUserSpace;
    TIM2_EXHEADER *pExHdr;

    pUserSpace = Tim2GetUserSpace(ph, pSize);
    if (pUserSpace == NULL) {
        return NULL;
    }

    pExHdr = pUserSpace;
    if (pExHdr->ExHeaderId[0] != 'e' || pExHdr->ExHeaderId[1] != 'X' || pExHdr->ExHeaderId[2] != 't'
        || pExHdr->ExHeaderId[3] != 0) {
        return pUserSpace;
    }

    if (pSize) {
        *pSize = pExHdr->UserDataSize;
    }
    return (char *) pUserSpace + sizeof(TIM2_EXHEADER);
}

/*
================
Tim2GetComment

Returns the text after the user's data, or NULL when there is none
================
*/
char *Tim2GetComment(TIM2_PICTUREHEADER *ph)
{
    void *pUserSpace;
    TIM2_EXHEADER *pExHdr;

    pUserSpace = Tim2GetUserSpace(ph, NULL);
    if (pUserSpace == NULL) {
        return NULL;
    }

    pExHdr = pUserSpace;
    if (pExHdr->ExHeaderId[0] != 'e' || pExHdr->ExHeaderId[1] != 'X' || pExHdr->ExHeaderId[2] != 't'
        || pExHdr->ExHeaderId[3] != 0) {
        return NULL;
    }

    if (pExHdr->UserSpaceSize == sizeof(TIM2_EXHEADER) + pExHdr->UserDataSize) {
        return NULL;
    }

    return (char *) pUserSpace + sizeof(TIM2_EXHEADER) + pExHdr->UserDataSize;
}

/*
================
Tim2GetImage

Returns the texels of a mip map level, or NULL when it doesn't exist
================
*/
void *Tim2GetImage(TIM2_PICTUREHEADER *ph, int mipmap)
{
    void *pImage;
    TIM2_MIPMAPHEADER *pm;
    int i;

    if (mipmap >= ph->MipMapTextures) {
        return NULL;
    }

    pImage = (char *) ph + ph->HeaderSize;
    if (ph->MipMapTextures == 1) {
        return pImage;
    }

    pm = (TIM2_MIPMAPHEADER *) (ph + 1);
    for (i = 0; i < mipmap; i++) {
        pImage = (char *) pImage + pm->MMImageSize[i];
    }
    return pImage;
}

/*
================
Tim2GetClut

Returns the colors, or NULL when there are none
================
*/
void *Tim2GetClut(TIM2_PICTUREHEADER *ph)
{
    void *pClut;

    if (ph->ClutColors == 0) {
        pClut = NULL;
    } else {
        pClut = (char *) ph + ph->HeaderSize + ph->ImageSize;
    }
    return pClut;
}

/*
================
Tim2GetClutColor

Returns color no of table clut, or 0 when there is no such color. Red is in the lowest byte, then blue, green and alpha
================
*/
unsigned int Tim2GetClutColor(TIM2_PICTUREHEADER *ph, int clut, int no)
{
    unsigned char *pClut;
    int n;
    unsigned char r;
    unsigned char g;
    unsigned char b;
    unsigned char a;

    pClut = Tim2GetClut(ph);
    if (pClut == NULL) {
        return 0;
    }

    switch (ph->ImageType) {
    case TIM2_IDTEX4:
        n = clut * 16 + no;
        break;
    case TIM2_IDTEX8:
        n = clut * 256 + no;
        break;
    default:
        return 0;
    }
    if (n > ph->ClutColors) {    // BUG: n == ClutColors is one too many
        return 0;
    }

    // in the order of the GS, the second and third 8 of each 32 colors have changed places
    switch (ph->ClutType << 8 | ph->ImageType) {
    case TIM2_RGB16 << 8 | TIM2_IDTEX8:
    case TIM2_RGB24 << 8 | TIM2_IDTEX8:
    case TIM2_RGB32 << 8 | TIM2_IDTEX8:
    case (TIM2_RGB16 | 0x40) << 8 | TIM2_IDTEX4:
    case (TIM2_RGB24 | 0x40) << 8 | TIM2_IDTEX4:
    case (TIM2_RGB32 | 0x40) << 8 | TIM2_IDTEX4:
        if ((n & 31) >= 8) {
            if ((n & 31) < 16) {
                n += 8;
            } else if ((n & 31) < 24) {
                n -= 8;
            }
        }
        break;
    }

    switch (ph->ClutType & 0x3F) {
    case TIM2_RGB16:
        r = (pClut[n * 2 + 1] << 8 | pClut[n * 2]) << 3 & 0xF8;
        g = (pClut[n * 2 + 1] << 8 | pClut[n * 2]) >> 2 & 0xF8;
        b = (pClut[n * 2 + 1] << 8 | pClut[n * 2]) >> 7 & 0xF8;
        a = (pClut[n * 2 + 1] << 8 | pClut[n * 2]) >> 8 & 0x80;
        break;
    case TIM2_RGB24:
        r = pClut[n * 3];
        g = pClut[n * 3 + 1];
        b = pClut[n * 3 + 2];
        a = 0x80;
        break;
    case TIM2_RGB32:
        r = pClut[n * 4];
        g = pClut[n * 4 + 1];
        b = pClut[n * 4 + 2];
        a = pClut[n * 4 + 3];
        break;
    default:
        r = 0;
        g = 0;
        b = 0;
        a = 0;
        break;
    }
    return a << 24 | g << 16 | b << 8 | r;    // BUG: green and blue have changed places
}

/*
================
Tim2SetClutColor

Changes color no of table clut and returns the old one, as Tim2GetClutColor does. In newcolor, red is in the lowest byte,
then green, blue and alpha
================
*/
unsigned int Tim2SetClutColor(TIM2_PICTUREHEADER *ph, int clut, int no, unsigned int newcolor)
{
    unsigned char *pClut;
    unsigned char r;
    unsigned char g;
    unsigned char b;
    unsigned char a;
    int n;

    pClut = Tim2GetClut(ph);
    if (pClut == NULL) {
        return 0;
    }

    switch (ph->ImageType) {
    case TIM2_IDTEX4:
        n = clut * 16 + no;
        break;
    case TIM2_IDTEX8:
        n = clut * 256 + no;
        break;
    default:
        return 0;
    }
    if (n > ph->ClutColors) {    // BUG: the same as in Tim2GetClutColor
        return 0;
    }

    switch (ph->ClutType << 8 | ph->ImageType) {
    case TIM2_RGB16 << 8 | TIM2_IDTEX8:
    case TIM2_RGB24 << 8 | TIM2_IDTEX8:
    case TIM2_RGB32 << 8 | TIM2_IDTEX8:
    case (TIM2_RGB16 | 0x40) << 8 | TIM2_IDTEX4:
    case (TIM2_RGB24 | 0x40) << 8 | TIM2_IDTEX4:
    case (TIM2_RGB32 | 0x40) << 8 | TIM2_IDTEX4:
        if ((n & 31) >= 8) {
            if ((n & 31) < 16) {
                n += 8;
            } else if ((n & 31) < 24) {
                n -= 8;
            }
        }
        break;
    }

    switch (ph->ClutType & 0x3F) {
    case TIM2_RGB16:
        {
            unsigned char rr;
            unsigned char gg;
            unsigned char bb;
            unsigned char aa;

            r = (pClut[n * 2 + 1] << 8 | pClut[n * 2]) << 3 & 0xF8;
            g = (pClut[n * 2 + 1] << 8 | pClut[n * 2]) >> 2 & 0xF8;
            b = (pClut[n * 2 + 1] << 8 | pClut[n * 2]) >> 7 & 0xF8;
            a = (pClut[n * 2 + 1] << 8 | pClut[n * 2]) >> 8 & 0x80;

            rr = newcolor >> 3 & 0x1F;
            gg = newcolor >> 11 & 0x1F;
            bb = newcolor >> 19 & 0x1F;
            aa = newcolor >> 31 & 1;

            pClut[n * 2] = (aa << 15 | bb << 10 | gg << 5 | rr) & 0xFF;
            pClut[n * 2 + 1] = (aa << 15 | bb << 10 | gg << 5 | rr) >> 8 & 0xFF;
        }
        break;
    case TIM2_RGB24:
        r = pClut[n * 3];
        g = pClut[n * 3 + 1];
        b = pClut[n * 3 + 2];
        a = 0x80;
        pClut[n * 3] = newcolor & 0xFF;
        pClut[n * 3 + 1] = newcolor >> 8 & 0xFF;
        pClut[n * 3 + 2] = newcolor >> 16 & 0xFF;
        break;
    case TIM2_RGB32:
        r = pClut[n * 4];
        g = pClut[n * 4 + 1];
        b = pClut[n * 4 + 2];
        a = pClut[n * 4 + 3];
        pClut[n * 4] = newcolor & 0xFF;
        pClut[n * 4 + 1] = newcolor >> 8 & 0xFF;
        pClut[n * 4 + 2] = newcolor >> 16 & 0xFF;
        pClut[n * 4 + 3] = newcolor >> 24 & 0xFF;
        break;
    default:
        r = 0;
        g = 0;
        b = 0;
        a = 0;
        break;
    }
    return a << 24 | g << 16 | b << 8 | r;    // BUG: green and blue have changed places
}

/*
================
Tim2GetTexel

Returns the texel at x, y of a mip map level as it is stored: a color, or the number of one
================
*/
unsigned int Tim2GetTexel(TIM2_PICTUREHEADER *ph, int mipmap, int x, int y)
{
    unsigned char *pImage;
    int t;
    int w;
    int h;

    pImage = Tim2GetImage(ph, mipmap);
    if (pImage == NULL) {
        return 0;
    }
    Tim2GetMipMapPictureSize(ph, mipmap, &w, &h);
    if (x > w || y > h) {    // BUG: x == w and y == h are outside
        return 0;
    }

    t = y * w + x;
    switch (ph->ImageType) {
    case TIM2_RGB16:
        return pImage[t * 2 + 1] << 8 | pImage[t * 2];
    case TIM2_RGB24:
        return pImage[t * 3 + 2] << 16 | pImage[t * 3 + 1] << 8 | pImage[t * 3];
    case TIM2_RGB32:
        return pImage[t * 4 + 3] << 24 | pImage[t * 4 + 2] << 16 | pImage[t * 4 + 1] << 8 | pImage[t * 4];
    case TIM2_IDTEX4:
        if (x & 1) {
            return pImage[t / 2] >> 4;
        } else {
            return pImage[t / 2] & 0x0F;
        }
    case TIM2_IDTEX8:
        return pImage[t];
    }

    return 0;
}

/*
================
Tim2SetTexel

Changes the texel at x, y of a mip map level and returns the old one
================
*/
unsigned int Tim2SetTexel(TIM2_PICTUREHEADER *ph, int mipmap, int x, int y, unsigned int newtexel)
{
    unsigned char *pImage;
    int t;
    int w;
    int h;
    unsigned int oldtexel;

    pImage = Tim2GetImage(ph, mipmap);
    if (pImage == NULL) {
        return 0;
    }
    Tim2GetMipMapPictureSize(ph, mipmap, &w, &h);
    if (x > w || y > h) {    // BUG: the same as in Tim2GetTexel
        return 0;
    }

    t = y * w + x;
    switch (ph->ImageType) {
    case TIM2_RGB16:
        oldtexel = pImage[t * 2 + 1] << 8 | pImage[t * 2];
        pImage[t * 2] = newtexel & 0xFF;
        pImage[t * 2 + 1] = newtexel >> 8 & 0xFF;
        return oldtexel;
    case TIM2_RGB24:
        oldtexel = pImage[t * 3 + 2] << 16 | pImage[t * 3 + 1] << 8 | pImage[t * 3];
        pImage[t * 3] = newtexel & 0xFF;
        pImage[t * 3 + 1] = newtexel >> 8 & 0xFF;
        pImage[t * 3 + 2] = newtexel >> 16 & 0xFF;
        return oldtexel;
    case TIM2_RGB32:
        oldtexel = pImage[t * 4 + 3] << 24 | pImage[t * 4 + 2] << 16 | pImage[t * 4 + 1] << 8 | pImage[t * 4];
        pImage[t * 4] = newtexel & 0xFF;
        pImage[t * 4 + 1] = newtexel >> 8 & 0xFF;
        pImage[t * 4 + 2] = newtexel >> 16 & 0xFF;
        pImage[t * 4 + 3] = newtexel >> 24 & 0xFF;
        return oldtexel;
    case TIM2_IDTEX4:
        // BUG: both arms put the old texel back in the place of its neighbour, which is lost
        if (x & 1) {
            oldtexel = pImage[t / 2] >> 4;
            pImage[t / 2] = newtexel << 4 | oldtexel;
        } else {
            oldtexel = pImage[t / 2] & 0x0F;
            pImage[t / 2] = oldtexel << 4 | newtexel;
        }
        return oldtexel;
    case TIM2_IDTEX8:
        oldtexel = pImage[t];
        pImage[t] = newtexel;
        return oldtexel;
    }

    return 0;
}

/*
================
Tim2GetTextureColor

Returns the color at x, y, which are places in the full-size picture, of a mip map level
================
*/
unsigned int Tim2GetTextureColor(TIM2_PICTUREHEADER *ph, int mipmap, int clut, int x, int y)
{
    unsigned int t;

    if (Tim2GetImage(ph, mipmap) == NULL) {
        return 0;
    }
    t = Tim2GetTexel(ph, mipmap, x >> mipmap, y >> mipmap);
    switch (ph->ImageType) {
    case TIM2_RGB16: {
        unsigned char r;
        unsigned char g;
        unsigned char b;
        unsigned char a;

        r = t << 3 & 0xF8;
        g = t >> 2 & 0xF8;
        b = t >> 7 & 0xF8;
        a = t >> 8 & 0x80;
        return a << 24 | g << 16 | b << 8 | r;    // BUG: green and blue have changed places
    }
    case TIM2_RGB24:
        return 0x80 << 24 | (t & 0xFFFFFF);
    case TIM2_RGB32:
        return t;
    case TIM2_IDTEX4:
    case TIM2_IDTEX8:
        return Tim2GetClutColor(ph, clut, t);
    }
    return 0;
}

/*
================
Tim2LoadPicture

Sends texels and colors to the GS: see Tim2LoadImage and Tim2LoadClut. Returns the address after the texels
================
*/
unsigned int Tim2LoadPicture(TIM2_PICTUREHEADER *ph, unsigned int tbp, unsigned int cbp)
{
    tbp = Tim2LoadImage(ph, tbp);
    Tim2LoadClut(ph, cbp);
    return tbp;
}

/*
================
Tim2LoadImage

Sends the texels of all mip map levels to address tbp of the GS's memory, in units of 256 bytes, and keeps the addresses in
the headers. When tbp is -1, it takes the addresses from there. Returns the address after the texels
================
*/
unsigned int Tim2LoadImage(TIM2_PICTUREHEADER *ph, unsigned int tbp)
{
    if (ph->MipMapTextures > 0) {
        static const int psmtbl[] = { PSMCT16, PSMCT24, PSMCT32, PSMT4, PSMT8 };    // for ImageType - 1
        int i;
        int psm;
        u_long128 *pImage;
        int w;
        int h;
        int tbw;

        psm = psmtbl[ph->ImageType - 1];
        ((sceGsTex0 *) &ph->GsTex0)->PSM = psm;

        w = ph->ImageWidth;
        h = ph->ImageHeight;

        pImage = (u_long128 *) ((char *) ph + ph->HeaderSize);
        if (tbp == -1) {
            tbp = ((sceGsTex0 *) &ph->GsTex0)->TBP0;
            tbw = ((sceGsTex0 *) &ph->GsTex0)->TBW;

            Tim2LoadTexture(psm, tbp, tbw, w, h, pImage);
        } else {
            tbw = Tim2CalcBufWidth(psm, w);

            ((sceGsTex0 *) &ph->GsTex0)->TBP0 = tbp;
            ((sceGsTex0 *) &ph->GsTex0)->TBW = tbw;
            Tim2LoadTexture(psm, tbp, tbw, w, h, pImage);
            tbp += Tim2CalcBufSize(psm, w, h);
        }

        if (ph->MipMapTextures > 1) {
            TIM2_MIPMAPHEADER *pm;

            pm = (TIM2_MIPMAPHEADER *) (ph + 1);

            // BUG: tbp is never -1 here any more. With -1 the addresses in the table are lost, and the first mip map goes over
            // the texels sent above
            if (tbp != -1) {
                pm->GsMiptbp1 = 0;
                pm->GsMiptbp2 = 0;
            }

            pImage = (u_long128 *) ((char *) ph + ph->HeaderSize);

            for (i = 1; i < ph->MipMapTextures; i++) {
                w = w / 2;
                h = h / 2;

                pImage = (u_long128 *) ((char *) pImage + pm->MMImageSize[i - 1]);
                if (tbp == -1) {
                    int miptbp;

                    if (i < 4) {
                        miptbp = pm->GsMiptbp1 >> ((i - 1) * 20) & 0x3FFF;
                        tbw = pm->GsMiptbp1 >> ((i - 1) * 20 + 14) & 0x3F;
                    } else {
                        miptbp = pm->GsMiptbp2 >> ((i - 4) * 20) & 0x3FFF;
                        tbw = pm->GsMiptbp2 >> ((i - 4) * 20 + 14) & 0x3F;
                    }
                    Tim2LoadTexture(psm, miptbp, tbw, w, h, pImage);
                } else {
                    tbw = Tim2CalcBufWidth(psm, w);
                    if (i < 4) {
                        pm->GsMiptbp1 |= (TIM2_UINT64) tbp << ((i - 1) * 20);
                        pm->GsMiptbp1 |= (TIM2_UINT64) tbw << ((i - 1) * 20 + 14);
                    } else {
                        pm->GsMiptbp2 |= (TIM2_UINT64) tbp << ((i - 4) * 20);
                        pm->GsMiptbp2 |= (TIM2_UINT64) tbw << ((i - 4) * 20 + 14);
                    }
                    Tim2LoadTexture(psm, tbp, tbw, w, h, pImage);
                    tbp += Tim2CalcBufSize(psm, w, h);
                }
            }
        }
    }
    return tbp;
}

/*
================
Tim2LoadClut

Sends the colors to address cbp of the GS's memory and keeps the address in the header. When cbp is -1, it takes the address
from there. Returns 0 when it doesn't know the format, else 1
================
*/
unsigned int Tim2LoadClut(TIM2_PICTUREHEADER *ph, unsigned int cbp)
{
    int i;
    sceGsLoadImage li;
    u_long128 *pClut;
    int cpsm;

    if (ph->ClutType == TIM2_NONE) {
        return 1;
    } else if ((ph->ClutType & 0x3F) == TIM2_RGB16) {
        cpsm = PSMCT16;
    } else if ((ph->ClutType & 0x3F) == TIM2_RGB24) {
        cpsm = PSMCT24;
    } else {
        cpsm = PSMCT32;
    }
    ((sceGsTex0 *) &ph->GsTex0)->CPSM = cpsm;
    ((sceGsTex0 *) &ph->GsTex0)->CSM = 0;
    ((sceGsTex0 *) &ph->GsTex0)->CSA = 0;
    ((sceGsTex0 *) &ph->GsTex0)->CLD = 1;

    if (cbp == -1) {
        cbp = ((sceGsTex0 *) &ph->GsTex0)->CBP;
    } else {
        ((sceGsTex0 *) &ph->GsTex0)->CBP = cbp;
    }

    pClut = (u_long128 *) ((char *) ph + ph->HeaderSize + ph->ImageSize);

    switch (ph->ClutType << 8 | ph->ImageType) {
    case TIM2_RGB16 << 8 | TIM2_IDTEX8:
    case TIM2_RGB24 << 8 | TIM2_IDTEX8:
    case TIM2_RGB32 << 8 | TIM2_IDTEX8:
    case (TIM2_RGB16 | 0x40) << 8 | TIM2_IDTEX4:
    case (TIM2_RGB24 | 0x40) << 8 | TIM2_IDTEX4:
    case (TIM2_RGB32 | 0x40) << 8 | TIM2_IDTEX4:
        // the colors have the GS's order already
        Tim2LoadTexture(cpsm, cbp, 1, 16, ph->ClutColors / 16, pClut);
        break;

    case TIM2_RGB16 << 8 | TIM2_IDTEX4:
    case TIM2_RGB24 << 8 | TIM2_IDTEX4:
    case TIM2_RGB32 << 8 | TIM2_IDTEX4:
    case (TIM2_RGB16 | 0x80) << 8 | TIM2_IDTEX4:
    case (TIM2_RGB24 | 0x80) << 8 | TIM2_IDTEX4:
    case (TIM2_RGB32 | 0x80) << 8 | TIM2_IDTEX4:
    case (TIM2_RGB16 | 0x80) << 8 | TIM2_IDTEX8:
    case (TIM2_RGB24 | 0x80) << 8 | TIM2_IDTEX8:
    case (TIM2_RGB32 | 0x80) << 8 | TIM2_IDTEX8:
        // each 16 colors go to a block of 8 x 2
        for (i = 0; i < ph->ClutColors / 16; i++) {
            sceGsSetDefLoadImage(&li, cbp, 1, cpsm, (i & 1) * 8, (i >> 1) * 2, 8, 2);
            FlushCache(0);
            sceGsExecLoadImage(&li, pClut);
            sceGsSyncPath(0, 0);

            if ((ph->ClutType & 0x3F) == TIM2_RGB16) {
                pClut += 2;
            } else if ((ph->ClutType & 0x3F) == TIM2_RGB24) {
                pClut += 3;
            } else {
                pClut += 4;
            }
        }
        break;

    default:
        printf("Illegal clut and texture combination. ($%02X,$%02X)\n", ph->ClutType, ph->ImageType);
        return 0;
    }
    return 1;
}

/*
================
Tim2TakeSnapshot

Writes what is on the screen to a TIM2 file. d1 is for the odd lines of an interlaced picture, else it is NULL. Returns 0 when
the pixel format isn't known or the file can't be made, else 1
================
*/
int Tim2TakeSnapshot(sceGsDispEnv *d0, sceGsDispEnv *d1, char *pszFname)
{
    int i;
    int h;
    int nWidth;
    int nHeight;
    int nImageType;
    int psm;
    int nBytes;    // in one line

    nWidth = d0->display.DW / (d0->display.MAGH + 1);
    nHeight = d0->display.DH + 1;
    psm = d0->dispfb.PSM;

    switch (psm) {
    case PSMCT32:
        nBytes = nWidth * 4;
        nImageType = TIM2_RGB32;
        break;
    case PSMCT24:
        nBytes = nWidth * 3;
        nImageType = TIM2_RGB24;
        break;
    case PSMCT16:
        nBytes = nWidth * 2;
        nImageType = TIM2_RGB16;
        break;
    case PSMCT16S:
        nBytes = nWidth * 2;
        nImageType = TIM2_RGB16;
        break;
    default:
        printf("Illegal pixel format.\n");
        return 0;
    }

    h = sceOpen(pszFname, 0x202);    // a new file, for writing
    if (h == -1) {
        printf("file create failure.\n");
        return 0;
    }

    {
        TIM2_FILEHEADER fhdr;

        fhdr.FileId[0] = 'T';
        fhdr.FileId[1] = 'I';
        fhdr.FileId[2] = 'M';
        fhdr.FileId[3] = '2';
        fhdr.FormatVersion = 3;
        fhdr.FormatId = 0;
        fhdr.Pictures = 1;
        for (i = 0; i < 8; i++) {
            fhdr.pad[i] = 0;
        }

        sceWrite(h, &fhdr, sizeof(TIM2_FILEHEADER));
    }

    {
        TIM2_PICTUREHEADER phdr;
        int nImageSize;

        nImageSize = nBytes * nHeight;
        phdr.TotalSize = sizeof(TIM2_PICTUREHEADER) + nImageSize;
        phdr.ClutSize = 0;
        phdr.ImageSize = nImageSize;
        phdr.HeaderSize = sizeof(TIM2_PICTUREHEADER);
        phdr.ClutColors = 0;
        phdr.PictFormat = 0;
        phdr.MipMapTextures = 1;
        phdr.ClutType = TIM2_NONE;
        phdr.ImageType = nImageType;
        phdr.ImageWidth = nWidth;
        phdr.ImageHeight = nHeight;

        phdr.GsTex0 = 0;
        ((sceGsTex0 *) &phdr.GsTex0)->TBW = Tim2CalcBufWidth(psm, nWidth);
        ((sceGsTex0 *) &phdr.GsTex0)->PSM = psm;
        ((sceGsTex0 *) &phdr.GsTex0)->TW = Tim2GetLog2(nWidth);
        ((sceGsTex0 *) &phdr.GsTex0)->TH = Tim2GetLog2(nHeight);
        phdr.GsTex1 = 0;
        phdr.GsTexaFbaPabe = 0;
        phdr.GsTexClut = 0;

        sceWrite(h, &phdr, sizeof(TIM2_PICTUREHEADER));
    }

    for (i = 0; i < nHeight; i++) {
        u_char buf[4096];
        sceGsStoreImage si;

        if (d1) {
            if (!(i & 1)) {
                sceGsSetDefStoreImage(&si, d0->dispfb.FBP * 32, d0->dispfb.FBW, psm, d0->dispfb.DBX, d0->dispfb.DBY + i / 2,
                                      nWidth, 1);
            } else {
                sceGsSetDefStoreImage(&si, d1->dispfb.FBP * 32, d1->dispfb.FBW, psm, d1->dispfb.DBX, d1->dispfb.DBY + i / 2,
                                      nWidth, 1);
            }
        } else {
            sceGsSetDefStoreImage(&si, d0->dispfb.FBP * 32, d0->dispfb.FBW, psm, d0->dispfb.DBX, d0->dispfb.DBY + i, nWidth, 1);
        }

        FlushCache(0);

        sceGsExecStoreImage(&si, (u_long128 *) buf);
        sceGsSyncPath(0, 0);

        sceWrite(h, buf, nBytes);
    }

    sceClose(h);
    return 1;
}

/*
================
Tim2LoadTexture

Sends a rectangle of w x h texels to address tbp of the GS's memory. tbw is the width of the buffer there, in units of 64
================
*/
static void Tim2LoadTexture(int psm, u_int tbp, int tbw, int w, int h, u_long128 *pImage)
{
    sceGsLoadImage li;
    int i;
    int l;    // lines in one transfer
    int n;    // bytes in one line
    u_long128 *p;

    switch (psm) {
    case PSMZ32:
    case PSMCT32:
        n = w * 4;
        break;
    case PSMZ24:
    case PSMCT24:
        n = w * 3;
        break;
    case PSMZ16S:
    case PSMZ16:
    case PSMCT16S:
    case PSMCT16:
        n = w * 2;
        break;
    case PSMT8H:
    case PSMT8:
        n = w;
        break;
    case PSMT4HL:
    case PSMT4HH:
    case PSMT4:
        n = w / 2;
        break;
    default:
        return;
    }

    // one transfer can have at most 32,764 units of 16 bytes
    l = 32764 * 16 / n;
    for (i = 0; i < h; i += l) {
        p = (u_long128 *) ((char *) pImage + n * i);
        if (i + l > h) {
            l = h - i;
        }

        sceGsSetDefLoadImage(&li, tbp, tbw, psm, 0, i, w, l);
        FlushCache(0);
        sceGsExecLoadImage(&li, p);
        sceGsSyncPath(0, 0);
    }
    return;
}

/*
================
Tim2CalcBufWidth

Returns the width of the buffer for w texels, in units of 64. Formats of 8 and 4 bits need an even number
================
*/
static int Tim2CalcBufWidth(int psm, int w)
{
    switch (psm) {
    case PSMT8H:
    case PSMT4HL:
    case PSMT4HH:
    case PSMCT32:
    case PSMCT24:
    case PSMCT16:
    case PSMCT16S:
    case PSMZ32:
    case PSMZ24:
    case PSMZ16:
    case PSMZ16S:
        return (w + 63) / 64;

    case PSMT8:
    case PSMT4:
        w = (w + 63) / 64;
        if (w & 1) {
            w++;
        }
        return w;
    }
    return 0;
}

/*
================
Tim2CalcBufSize

Returns the size of w x h texels in units of 256 bytes. That is right for 32-bit texels; others need less
================
*/
static int Tim2CalcBufSize(int psm, int w, int h)
{
    return w * h / 64;
}

/*
================
Tim2GetLog2

Returns the least i with 2 to the power i not less than n
================
*/
static int Tim2GetLog2(int n)
{
    int i;

    for (i = 31; i > 0; i--) {
        if (n & 1 << i) {
            break;
        }
    }
    if (n > 1 << i) {
        i++;
    }
    return i;
}
