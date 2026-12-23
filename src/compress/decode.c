// decode.c -- unpacks compressed data: stored, sliding window (LZSS) or run lengths
//
// There are three kinds of file:
//   version 0x200   "MGEN", the version as four digits, the unpacked size, 4 bytes that aren't read, then blocks up to an empty
//                   one. Each block has a header of its own: a byte each for the algorithm, the byte order and the mode, and an
//                   unused byte
//   version 0x100   "MGEN", the version, that header of 4 bytes once, the unpacked size, then the data
//   version 0       the old kind, without "MGEN": algorithm, byte order and mode in one byte, the unpacked size, an unused byte,
//                   then the data
// In the last two, modes 0 to 2 have one block of data and mode 3 has blocks up to an empty one. The byte order is noted but
// never used: numbers are read with the high byte first.

#include "common.h"

static DWORD read_2(void);
static DWORD read_4(void);
static void *DecodeNoCompress(int algo);
static void *DecodeSlide(int algo);
static void *DecodeRunLen(int algo);

// by algorithm
static void *(*functbl[10])() = {
    DecodeNoCompress,
    DecodeSlide, DecodeSlide, DecodeSlide, DecodeSlide, DecodeSlide,
    DecodeRunLen, DecodeRunLen, DecodeRunLen, DecodeRunLen
};

static CmprsBlockHeader block_header;    // not used
static DWORD cmprs_version;
static DWORD mode;
static DWORD endian;
static DWORD algo;
static DWORD length;
static BYTE *source;
static BYTE *dest;

/*
================
Cmprs_CheckSignature

Returns whether the data has one of the two newer headers
================
*/
int Cmprs_CheckSignature(void *adrs)
{
    if (!adrs) {
        return 0;
    }
    return memcmp(adrs, "MGEN", 4) == 0;
}

/*
================
Cmprs_GetVersion

Returns the version: "0100" is 0x100. 0 is the old kind, without a signature
================
*/
int Cmprs_GetVersion(void *adrs)
{
    CmprsFileHeader *header = adrs;
    int i;
    int cmprs_version;

    if (!Cmprs_CheckSignature(adrs)) {
        return 0;
    }
    cmprs_version = 0;
    for (i = 0; i < 4; i++) {
        cmprs_version *= 16;
        cmprs_version += header->version[i] - '0';
    }
    return cmprs_version;
}

/*
================
Compress_GetDecodeSize

Returns the unpacked size.
BUG: the old header has 4 bytes for the size, behind the one with the flags (Hard Hitter 2 reads them so). This gives the upper three
of them, the size divided by 256. It does no harm: nobody asks for the size of old data
================
*/
size_t Compress_GetDecodeSize(void *data)
{
    size_t size;
    void *next;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    BYTE flag;    // unused as well

    source = data;

    cmprs_version = Cmprs_GetVersion(source);
    switch (cmprs_version) {
    case 0:
        size = read_4() & 0xFFFFFF;
        break;
    case 0x100:
        source += 12;
        size = read_4();
        break;
    case 0x200:
        source += 8;
        size = read_4();
        break;
    }
    return size;
}

/*
================
Compress_DecodeDataHeap

Unpacks data into memory of its own, which the caller has to free
================
*/
void *Compress_DecodeDataHeap(void *s)
{
    void *buf;
    int size;

    size = Compress_GetDecodeSize(s);
    buf = Mem_Alloc(size);
    Compress_DecodeData(buf, s);
    return buf;
}

/*
================
Compress_DecodeData

Unpacks data from s to d and returns the unpacked size, which is wrong for old data (see Compress_GetDecodeSize)
================
*/
size_t Compress_DecodeData(void *d, void *s)
{
    size_t size;
    DWORD n;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    void *next;
    BYTE flag;

    source = s;
    dest = d;

    cmprs_version = Cmprs_GetVersion(s);
    switch (cmprs_version) {
    case 0:
        flag = *source;
        algo = (BYTE) (flag & 0x1F);
        endian = (BYTE) ((flag >> 5) & 1);
        mode = (BYTE) ((flag >> 6) & 3);
        size = read_4() & 0xFFFFFF;    // the first of these four bytes is flag
        source += 2;

        switch (mode) {
        case 0:
        case 1:
        case 2:
            next = functbl[algo](algo);
            break;
        case 3:
            while ((next = functbl[algo](algo)) != NULL) {
            }
            break;
        }
        break;
    case 0x100:
        source += 8;
        algo = *source++;
        endian = *source++;
        mode = *source++;
        source++;
        size = read_4();

        switch (mode) {
        case 0:
        case 1:
        case 2:
            next = functbl[algo](algo);
            break;
        case 3:
            while ((next = functbl[algo](algo)) != NULL) {
            }
            break;
        }
        break;
    case 0x200:
        source += 8;
        size = read_4();
        source += 4;

        for (;;) {
            algo = *source++;
            endian = *source++;
            mode = *source++;
            source++;
            next = functbl[algo](algo);
            if (!next) {
                break;
            }
        }
    }
    return size;
}

/*
================
read_2

Reads a 16-bit number, high byte first
================
*/
static DWORD read_2(void)
{
    DWORD n;

    n = *source++;
    n <<= 8;
    n |= *source++;

    return n;
}

/*
================
read_4

Reads a 32-bit number, high byte first
================
*/
static DWORD read_4(void)
{
    DWORD n;

    n = *source++;
    n <<= 8;
    n |= *source++;
    n <<= 8;
    n |= *source++;
    n <<= 8;
    n |= *source++;

    return n;
}

/*
================
DecodeNoCompress

Copies a block that isn't compressed. Returns the end of the unpacked data, or NULL if the block is empty
================
*/
static void *DecodeNoCompress(int algo)
{
    length = read_4();
    if ((length &= 0xFFFFFF) == 0) {
        return NULL;
    }
    while (length--) {
        *dest++ = *source++;
    }
    return dest;
}

// algorithms 1 to 5: how a 16-bit reference is divided into distance and length
static DWORD slidemasktbl[] = { 0x1FF, 0x3FF, 0x7FF, 0xFFF, 0x1FFF };
static DWORD slideshifttbl[] = { 9, 10, 11, 12, 13 };

/*
================
DecodeSlide

Unpacks a block of single bytes and references to earlier output. 32 flags at a time say which is which, starting at the
lowest bit. A reference has the distance in its low bits and the length less 3 above them. Returns the end of the
unpacked data, or NULL if the block is empty
================
*/
static void *DecodeSlide(int algo)
{
    BOOL done;
    DWORD flag;
    DWORD mask;
    DWORD n;
    DWORD match;
    BYTE *p;
    DWORD slidemask;
    DWORD slideshift;
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    BYTE c;    // unused as well

    length = read_4();
    if ((length &= 0xFFFFFF) == 0) {
        return NULL;
    }
    slidemask = slidemasktbl[algo - 1];
    slideshift = slideshifttbl[algo - 1];

    for (done = FALSE; !done;) {
        flag = read_4();
        length -= 4;
        for (mask = 1; mask; mask <<= 1) {
            if (flag & mask) {
                n = read_2();
                length -= 2;

                p = dest - (n & slidemask);
                match = (n >> slideshift) + 3;

                do {
                    *dest++ = *p++;
                } while (--match);
            } else {
                *dest++ = *source++;
                length--;
            }
            if (length == 0) {
                done = TRUE;
                break;
            }
        }
    }

    return dest;
}

// algorithms 6 to 9: whether counts have 16 bits, and whether the unit is 2 bytes
static BOOL rl_lmode[] = { FALSE, FALSE, TRUE, TRUE };
static BOOL rl_dmode[] = { FALSE, TRUE, FALSE, TRUE };

/*
================
DecodeRunLen

Unpacks a block of runs and stored stretches, told apart by flags as in DecodeSlide. Returns the end of the unpacked
data.
NOTE: unlike the other two, the original doesn't return NULL for an empty block, so data in several blocks can't end with this one
================
*/
static void *DecodeRunLen(int algo)
{
    BOOL done;
    DWORD flag;
    DWORD mask;
    DWORD count;
    BYTE data;
    BYTE data2;
    BOOL lmode;
    BOOL dmode;

    length = read_4();
    length &= 0xFFFFFF;

    lmode = rl_lmode[algo - 6];
    dmode = rl_dmode[algo - 6];

    for (done = FALSE; !done;) {
        flag = read_4();
        length -= 4;

        for (mask = 1; mask; mask <<= 1) {
            if (flag & mask) {
                count = *source++;
                length--;
                if (lmode) {
                    count <<= 8;
                    count |= *source++;
                    length--;
                }
                data = *source++;
                length--;
                if (dmode) {
                    data2 = *source++;
                    length--;

                    do {
                        *dest++ = data;
                        *dest++ = data2;
                    } while (--count);
                } else {
                    do {
                        *dest++ = data;
                    } while (--count);
                }
            } else {
                count = *source++;
                length--;
                if (lmode) {
                    count <<= 8;
                    count |= *source++;
                    length--;
                }
                if (dmode) {
                    count <<= 1;
                }
                length -= count;
                for (; count; count--) {
                    *dest++ = *source++;
                }
            }
            if (length == 0) {
                done = TRUE;
                break;
            }
        }
    }

    return dest;
}
