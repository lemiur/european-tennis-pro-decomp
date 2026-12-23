// bmp.c -- the parts of a BMP file in memory. The file has a header of 14 bytes, one of 40 with the size of the picture, the colours
// if there are at most 256, and then the picture

#include "common.h"

/*
================
Bmp_GetFileHeader

Not used. The structure has two bytes of padding behind bfType that the file doesn't have, so only bfType is right in it
================
*/
BmpFileHeader *Bmp_GetFileHeader(void *adrs)
{
    return adrs;
}

/*
================
Bmp_GetInfoHeader

Makes a copy, because the header isn't aligned in the file. The caller has to free it
================
*/
BmpInfoHeader *Bmp_GetInfoHeader(void *adrs)
{
    BmpInfoHeader *bmih = Mem_Alloc(sizeof(*bmih));

    memcpy(bmih, (char *) adrs + 14, sizeof(*bmih));
    return bmih;
}

/*
================
Bmp_CheckFileHeader

Returns whether this is a BMP file
================
*/
int Bmp_CheckFileHeader(void *adrs)
{
    BmpFileHeader *bmfh = adrs;

    if (memcmp(bmfh, "BM", 2)) {
        return 0;
    }
    return 1;
}

/*
================
Bmp_GetClut
================
*/
void *Bmp_GetClut(void *adrs)
{
    return (char *) adrs + 54;
}

/*
================
Bmp_GetImage
================
*/
void *Bmp_GetImage(void *adrs)
{
    BmpMagFileHeader header;

    // bfType is two bytes in the file and four in this structure: with the copy two bytes further on, all other members are in place
    memcpy((char *) &header + 2, adrs, 14);
    return (char *) adrs + header.bfOffBits;
}
