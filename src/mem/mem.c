// mem.c -- the memory of the game: allocates blocks from everything between the program and the stack
//
// A MemMng describes a block. Each is in one of three lists: blocks in use, free blocks, and MemMngs without a block.
// The first two are in the order of the addresses. Sizes and addresses are multiples of 64. To find a block in use
// quickly, the memory is divided into 50 parts, each with a bookmark: some block in use there.
//
// A block has two types, which say who allocated it and allow Mem_FreeAll to free blocks by type. Negative ones belong
// to the engine. The names in Mem_DispInfo: 0 game, -1 default, -2 mem, -3 file read, -4 sprite, -5 3D engine,
// -6 model, -7 texture, -8 light, -9 camera, -10 init font, -11 temporary buffer, -12 2D render, -13 3D render,
// -14 font, -15 camera clear, -16 3D motion, -17 clone model, -18 image texture, -19 texture work, -20 BMP work,
// -21 TIM2 work, -22 texture dictionary, -23 skeleton. -99 stands for all of them.

#include "common.h"

static MemMng *mem_FindMemInfo(void *adr);
static MemMng *mem_DynAlloc(int size);
static MemMng *mem_DynReAlloc(MemMng *u, int size);
static MemMng *mem_DynSizeReduce(MemMng *u, int size);
static int mem_DynFree(MemMng *u);
static void mem_DynUnLink(MemMng *p, MemMng **top);
static void mem_DynLinkEmpty(MemMng *p);
static void mem_DynLinkResource(MemMng *p);
static void mem_DynLinkUse(MemMng *p);

void *__end = &_end;
void *__stack = &_stack;
char *Mem_dyn_adr = NULL;
int Mem_dyn_size = 0;
char *Mem_stack_adr = NULL;
MemMng Mem_info[5000];
MemMng *Mem_use_top;
MemMng *Mem_resource_top;
MemMng *Mem_empty_top;
MemMng *mem_bookmark[50];
int mem_bookmark_interval;
static int mem_type;
static int mem_type2;
static int pre_mem_type;
static int pre_mem_type2;
static void *mem_cb_adr;
static MemCbFunc *mem_cb_func;
static MemCbFunc *mem_bor_cb_func;
static int mem_backward_search_sw;

/*
================
Mem_Init

Puts all memory from 32 KB after the program up to the stack into one free block
================
*/
void Mem_Init(void)
{
    MemMng *mem;
    int i;

    Mem_dyn_adr = (char *) __end + 32 * 1024;
    Mem_dyn_adr = (char *) (((int) Mem_dyn_adr + 63) & ~63);
    Mem_stack_adr = __stack;
    Mem_dyn_size = Mem_stack_adr - Mem_dyn_adr;
    mem_bookmark_interval = Mem_dyn_size / 50;

    for (i = 0; i < 5000; i++) {
        mem = &Mem_info[i];
        mem->type = mem->type2 = -1;
        mem->adr = NULL;
        mem->size = 0;
        if (i == 0) {
            mem->prev = mem->next = NULL;
        } else {
            if (i == 1) {
                mem->prev = NULL;
            } else {
                mem->prev = &Mem_info[i - 1];
            }
            mem->next = &Mem_info[i + 1];
        }
    }
    Mem_info[4999].next = NULL;

    for (i = 0; i < 50; i++) {
        mem_bookmark[i] = NULL;
    }

    Mem_use_top = NULL;
    Mem_resource_top = &Mem_info[0];
    Mem_resource_top->adr = Mem_dyn_adr;
    Mem_resource_top->size = Mem_dyn_size;
    Mem_resource_top->next = NULL;
    Mem_empty_top = &Mem_info[1];

    mem_type = -1;
    mem_type2 = 0;
    mem_cb_func = Mem_CbFunc;
    mem_cb_adr = NULL;
    mem_bor_cb_func = Mem_BORCbFunc;
    mem_backward_search_sw = 0;
}

/*
================
mem_DispMemInfoInError

Lists the memory by type. The release prints nothing
================
*/
void mem_DispMemInfoInError(void)
{
    int i;

    for (i = -23; i <= 0; i++) {
        Mem_DispInfo(i, -99, 0, 0, NULL, NULL);
    }

    Mem_DispSeparateInfo(0);
}

/*
================
mem_SetBookmark

Makes p_new the bookmark of its part of the memory, in place of p_old. If p_old is in another part, the bookmark there
is cleared instead and p_new gets none
================
*/
void mem_SetBookmark(MemMng *p_old, MemMng *p_new)
{
    int i;
    int j;

    i = (p_new->adr - Mem_dyn_adr) / mem_bookmark_interval;
    if (!p_old) {
        j = i;
    } else {
        j = (p_old->adr - Mem_dyn_adr) / mem_bookmark_interval;
    }
    if (j == i) {
        mem_bookmark[j] = p_new;
    } else {
        mem_bookmark[j] = NULL;
    }
}

/*
================
mem_GetBookmark

Returns the bookmark for an address: the nearest one at or before its part of the memory, or NULL
================
*/
MemMng *mem_GetBookmark(void *adr)
{
    int i;

    i = ((int) adr - (int) Mem_dyn_adr) / mem_bookmark_interval;
    while (i > 0 && !mem_bookmark[i]) {
        i--;
    }
    return mem_bookmark[i];
}

/*
================
Mem_Alloc

Returns a block with the types set by Mem_SetType and Mem_SetType2
================
*/
void *Mem_Alloc(int size)
{
    MemMng *mem;

    if (size == 0) {
        return NULL;
    }

    size = (size + 63) & ~63;
    mem = mem_DynAlloc(size);
    if (!mem) {
        mem_DispMemInfoInError();
    }

    if (!mem->adr) {    // BUG: mem is NULL when there is no memory left
        mem->type = mem->type2 = -1;
    } else {
        mem->type = mem_type;
        mem->type2 = mem_type2;
    }
    if (mem->adr == mem_cb_adr && mem_cb_func) {
        mem_cb_func(mem);
    }

    return mem->adr;
}

/*
================
Mem_ReAlloc

Changes the size of a block and returns its new address, or NULL. A block that has to move doesn't keep its types
================
*/
void *Mem_ReAlloc(void *adr, int size)
{
    int old_size;
    MemMng *nsp;
    MemMng *mem;
    void *np;

    if (size == 0) {
        Mem_Free(adr);
        return NULL;
    }
    if (!adr) {
        return Mem_Alloc(size);
    }
    mem = mem_FindMemInfo(adr);
    if (mem) {
        old_size = mem->size;
        size = (size + 63) & ~63;
        if (old_size == size) {
            return mem->adr;
        }
        if (old_size > size) {
            mem_DynSizeReduce(mem, size);
            return mem->adr;
        }

        if (!mem_DynReAlloc(mem, size)) {
            nsp = mem_DynAlloc(size);
            if (nsp) {
                np = nsp->adr;
                if (np != adr) {
                    memmove(np, adr, MIN(size, old_size));
                }
            } else {
                return NULL;
            }
            mem_DynFree(mem);
            mem = nsp;
        } else {
            np = mem->adr;
        }
        if (np == mem_cb_adr && mem_cb_func) {
            mem_cb_func(mem);
        }

        return np;
    }

    return NULL;
}

/*
================
Mem_Free

Always returns 0
================
*/
int Mem_Free(void *adr)
{
    MemMng *mem;

    if (!adr) {
        return 0;
    }
    mem = mem_FindMemInfo(adr);
    if (mem) {
        if (adr == mem_cb_adr && mem_cb_func) {
            mem_cb_func(mem);
        }

        mem_DynFree(mem);
        mem->type = mem->type2 = -1;
        return 0;
    }
    return 0;
}

/*
================
Mem_Term

Frees all blocks
================
*/
void Mem_Term(void)
{
    int i;

    for (i = 0; i < 5000; i++) {
        if (Mem_info[i].adr) {
            Mem_Free(Mem_info[i].adr);
        }
    }

    Mem_dyn_size = 0;
    Mem_dyn_adr = NULL;
}

/*
================
Mem_Calloc

Allocates num elements and fills them with zeros
================
*/
void *Mem_Calloc(int num, int size)
{
    void *p;

    p = Mem_Alloc(num * size);
    if (p) {
        memset(p, 0, num * size);
    }
    return p;
}

/*
================
mem_FindMemInfo

Returns the block in use that starts at adr, or NULL
================
*/
static MemMng *mem_FindMemInfo(void *adr)
{
    MemMng *mem;

    if (!adr) {
        return NULL;
    }
    mem = mem_GetBookmark(adr);
    if (!mem) {
        mem = Mem_use_top;
    } else {
        while (mem->prev && mem->adr > adr) {
            mem = mem->prev;
        }
    }
    while (mem) {
        if (mem->adr > adr) {
            break;
        } else if (mem->adr == adr) {
            return mem;
        }
        mem = mem->next;
    }
    return NULL;
}

/*
================
mem_DynAlloc

Cuts a block from a free one and returns it, or NULL. Takes the first free block that is large enough, or a later one
that is smaller than that and less than a quarter larger than needed. Looks at 1000 free blocks at most, and only one
half of the memory if there is a block in it.

After Mem_BackwardSearchSw(1), blocks of 512 KB and more come from the end of the memory instead
================
*/
static MemMng *mem_DynAlloc(int size)
{
    MemMng *e;
    MemMng *best_e;
    MemMng *mem;
    int i;
    int backward;
    char *adr;

    if (!Mem_resource_top) {
        return NULL;
    }
    size = (size + 63) & ~63;
    if (mem_backward_search_sw == 0 || size < 512 * 1024) {
        backward = 0;
        e = Mem_resource_top;
        best_e = NULL;
        for (i = 0; i < 1000; i++) {
            if (!e) {
                break;
            }
            if (best_e && (int) e->adr > (int) Mem_dyn_adr + Mem_dyn_size / 2) {
                break;
            }
            if (e->size >= size) {
                if (e->size == size) {
                    best_e = e;
                    break;
                } else if (!best_e) {
                    best_e = e;
                } else if (e->size < best_e->size && e->size < size * 5 / 4) {
                    best_e = e;
                }
            }
            e = e->next;
        }
    } else {
        backward = 1;
        e = Mem_resource_top;
        while (e->next) {
            e = e->next;
        }
        best_e = NULL;
        for (i = 0; i < 1000; i++) {
            if (!e) {
                break;
            }
            if (best_e && (int) e->adr < (int) Mem_dyn_adr + Mem_dyn_size / 2) {
                break;
            }
            if (e->size >= size) {
                if (e->size == size) {
                    best_e = e;
                    break;
                } else if (!best_e) {
                    best_e = e;
                } else if (e->size < best_e->size && e->size < size * 5 / 4) {
                    best_e = e;
                }
            }
            e = e->prev;
        }
    }

    if (!best_e) {
        return NULL;
    }
    e = best_e;

    mem = Mem_empty_top;
    if (!mem) {
        return NULL;
    }
    Mem_empty_top = mem->next;
    Mem_empty_top->prev = NULL;
    mem->next = mem->prev = NULL;

    if (!backward) {
        adr = e->adr;
        e->size -= size;
        if (e->size == 0) {
            mem_DynUnLink(e, &Mem_resource_top);
            mem_DynLinkEmpty(e);
        } else {
            e->adr += size;
        }
    } else {
        e->size -= size;
        adr = e->adr + e->size;
        if (e->size == 0) {
            mem_DynUnLink(e, &Mem_resource_top);
            mem_DynLinkEmpty(e);
        }
    }
    mem->adr = adr;
    mem->size = size;
    mem_DynLinkUse(mem);

    return mem;
}

/*
================
mem_DynReAlloc

Changes the size of a block where it is, with the free block that follows it. Returns NULL if that can't be done
================
*/
static MemMng *mem_DynReAlloc(MemMng *u, int size)
{
    MemMng *e;
    int just;
    int d;

    if (!u) {
        return NULL;
    }
    e = Mem_resource_top;
    just = 0;
    while (e) {
        if (e->adr > u->adr) {
            break;
        }
        e = e->next;
    }
    if (e) {
        if (e->adr == u->adr + u->size) {
            just = 1;
        }
    } else {
        just = 0;
    }
    if (u->size > size) {
        if (just) {
            e->adr -= u->size - size;
            e->size += u->size - size;
        } else {
            mem_DynSizeReduce(u, size);
        }
    } else {
        if (!e) {
            return NULL;
        }
        d = size - u->size;
        if (just && d <= e->size) {
            e->adr += d;
            e->size -= d;
            u->size = size;
            if (e->size == 0) {
                mem_DynUnLink(e, &Mem_resource_top);
                mem_DynLinkEmpty(e);
            }
        } else {
            return NULL;
        }
    }
    return u;
}

/*
================
mem_DynSizeReduce

Makes a block smaller. The rest becomes a free block of its own, even in front of another one. Returns NULL if there is
nothing to do, no free block at all, or no MemMng left
================
*/
static MemMng *mem_DynSizeReduce(MemMng *u, int size)
{
    MemMng *e;
    MemMng *ee;
    MemMng *mem;
    int d;

    if (!u) {
        return NULL;
    }
    d = u->size - size;
    if (d <= 0) {
        return NULL;
    }
    ee = NULL;
    e = Mem_resource_top;
    if (!e) {
        return NULL;
    }
    while (e) {
        if ((int) e->adr >= (int) u->adr + u->size) {
            break;
        }
        ee = e;
        e = e->next;
    }

    mem = Mem_empty_top;
    if (!mem) {
        return NULL;
    }
    Mem_empty_top = mem->next;
    Mem_empty_top->prev = NULL;
    u->size -= d;
    mem->prev = ee;
    mem->next = e;
    if (!ee) {
        Mem_resource_top = mem;
    } else {
        ee->next = mem;
        if (e) {
            e->prev = mem;
        }
    }

    mem->size = d;
    mem->adr = u->adr + u->size;

    return u;
}

/*
================
mem_DynFree

Frees a block and joins it with the free blocks before and after it. Returns 0, or -1 without a block
================
*/
static int mem_DynFree(MemMng *u)
{
    MemMng *prev;
    MemMng *prev_next;
    int flag;

    if (!u) {
        return -1;
    }
    mem_DynUnLink(u, &Mem_use_top);
    mem_DynLinkResource(u);
    flag = 0;

    if (u->prev) {
        if (u->prev->adr + u->prev->size == u->adr) {
            u->prev->size += u->size;
            flag = 1;
        }
    }

    if (u->next) {
        if (u->adr + u->size == u->next->adr) {
            if (!flag) {
                u->next->size += u->size;
                u->next->adr = u->adr;
                flag = 1;
            } else {
                prev = u->prev;
                u->size = 0;
                u->adr = NULL;
                mem_DynUnLink(u, &Mem_resource_top);
                mem_DynLinkEmpty(u);
                prev_next = prev->next;
                prev->size += prev_next->size;
                prev_next->size = 0;
                prev_next->adr = NULL;
                mem_DynUnLink(prev_next, &Mem_resource_top);
                mem_DynLinkEmpty(prev_next);
                return 0;
            }
        }
    }
    if (flag) {
        u->size = 0;
        u->adr = NULL;
        mem_DynUnLink(u, &Mem_resource_top);
        mem_DynLinkEmpty(u);
    }
    return 0;
}

/*
================
mem_DynUnLink

Takes a block out of a list
================
*/
static void mem_DynUnLink(MemMng *p, MemMng **top)
{
    MemMng *prev;
    MemMng *next;

    prev = p->prev;
    next = p->next;
    if (*top == Mem_use_top) {
        if (mem_GetBookmark(p->adr) == p) {
            mem_SetBookmark(p, prev);    // BUG: prev is NULL when p is the first block
        }
    }
    if (!prev) {
        *top = next;
        if (next) {
            next->prev = NULL;
        }
    } else {
        prev->next = next;
        if (next) {
            next->prev = prev;
        }
    }
    p->prev = p->next = NULL;
}

/*
================
mem_DynLinkEmpty

Puts a MemMng that isn't used any more at the front of its list
================
*/
static void mem_DynLinkEmpty(MemMng *p)
{
    if (Mem_empty_top) {
        Mem_empty_top->prev = p;
    }
    p->prev = NULL;
    p->next = Mem_empty_top;
    Mem_empty_top = p;
}

/*
================
mem_DynLinkResource

Puts a block into the list of free blocks
================
*/
static void mem_DynLinkResource(MemMng *p)
{
    MemMng **top;
    MemMng *prev;
    MemMng *next;
    int pos;

    top = &Mem_resource_top;
    pos = 1;
    if (!*top) {
        pos = 0;
    } else if ((*top)->adr > p->adr) {
        pos = 0;
    }
    if (pos == 0) {
        if (*top) {
            (*top)->prev = p;
        }
        p->prev = NULL;
        p->next = *top;
        *top = p;
    } else {
        prev = *top;
        if (prev->next) {
            while (prev->next->adr < p->adr) {
                prev = prev->next;
                if (!prev->next) {
                    break;
                }
            }
        }
        if (!prev->next) {
            prev->next = p;
            p->prev = prev;
            p->next = NULL;
        } else {
            next = prev->next;
            p->next = next;
            p->prev = prev;
            prev->next = p;
            next->prev = p;
        }
    }
}

/*
================
mem_DynLinkUse

Puts a block into the list of blocks in use. NOTE: the original sets no bookmark if it becomes the first one
================
*/
static void mem_DynLinkUse(MemMng *p)
{
    MemMng **top;
    MemMng *prev;
    MemMng *next;
    int pos;

    top = &Mem_use_top;
    pos = 1;
    if (!*top) {
        pos = 0;
    } else if ((*top)->adr > p->adr) {
        pos = 0;
    }
    if (pos == 0) {
        if (*top) {
            (*top)->prev = p;
        }
        p->prev = NULL;
        p->next = *top;
        *top = p;
    } else {
        prev = mem_GetBookmark(p->adr);
        if (!prev) {
            prev = *top;
        } else {
            while (prev->prev && prev->adr > p->adr) {
                prev = prev->prev;
            }
        }
        if (prev->next) {
            while (prev->next->adr < p->adr) {
                prev = prev->next;
                if (!prev->next) {
                    break;
                }
            }
        }
        if (!prev->next) {
            prev->next = p;
            p->prev = prev;
            p->next = NULL;
        } else {
            next = prev->next;
            p->next = next;
            p->prev = prev;
            prev->next = p;
            next->prev = p;
        }
        mem_SetBookmark(NULL, p);
    }
}

/*
================
Mem_GetFree

Returns the size of all free blocks together
================
*/
int Mem_GetFree(void)
{
    int size;
    MemMng *p;

    p = Mem_resource_top;
    size = 0;
    while (p) {
        size += p->size;
        p = p->next;
    }
    return size;
}

/*
================
Mem_GetMaxFree

Returns the size of the largest free block
================
*/
int Mem_GetMaxFree(void)
{
    int maxsize;
    MemMng *p;

    p = Mem_resource_top;
    maxsize = 0;
    while (p) {
        if (maxsize < p->size) {
            maxsize = p->size;
        }
        p = p->next;
    }
    return maxsize;
}

/*
================
Mem_SetType

Sets the type for the blocks to come, until Mem_ReturnType, and returns the one before. Only that one is remembered, so
the pairs can't be nested
================
*/
int Mem_SetType(int type)
{
    pre_mem_type = mem_type;
    mem_type = type;
    return pre_mem_type;
}

/*
================
Mem_ReturnType

Goes back to the type before Mem_SetType
================
*/
void Mem_ReturnType(void)
{
    mem_type = pre_mem_type;
}

/*
================
Mem_SetType2

The same for the second type
================
*/
int Mem_SetType2(int type)
{
    pre_mem_type2 = mem_type2;
    mem_type2 = type;

    return pre_mem_type2;
}

/*
================
Mem_ReturnType2
================
*/
void Mem_ReturnType2(void)
{
    mem_type2 = pre_mem_type2;
}

/*
================
Mem_FreeAll

Frees the blocks with these types and returns their number
================
*/
int Mem_FreeAll(int type, int type2)
{
    MemMng *mem;
    int n;

    n = 0;
    mem = Mem_use_top;
    while (mem) {
        if ((type == -99 || mem->type == type) && (type2 == -99 || mem->type2 == type2)) {
            Mem_Free(mem->adr);
            n++;
        }
        mem = mem->next;
    }
    return n;
}

/*
================
Mem_CbFunc

The callback until Mem_SetCbFunc sets another. Does nothing in the release
================
*/
void Mem_CbFunc(MemMng *mem_info)
{
}

/*
================
Mem_SetCbFunc

Sets the function that is called when a block is allocated, moved or freed at the address given to Mem_SetCbPtr
================
*/
void Mem_SetCbFunc(MemCbFunc *func)
{
    mem_cb_func = func;
}

/*
================
Mem_SetCbPtr
================
*/
void Mem_SetCbPtr(void *ptr)
{
    mem_cb_adr = ptr;
}

/*
================
Mem_BORCbFunc

Does nothing in the release, and nothing calls it
================
*/
void Mem_BORCbFunc(MemMng *mem_info)
{
}

/*
================
Mem_SetBORCbFunc
================
*/
void Mem_SetBORCbFunc(MemCbFunc *func)
{
    mem_bor_cb_func = func;
}

/*
================
Mem_BackwardSearchSw

Turns the search from the end of the memory on or off (see mem_DynAlloc). Returns the setting before
================
*/
int Mem_BackwardSearchSw(int sw)
{
    int old_sw;

    old_sw = mem_backward_search_sw;
    mem_backward_search_sw = sw;

    return old_sw;
}

/*
================
Mem_AllocWithType
================
*/
void *Mem_AllocWithType(int type, int size)
{
    void *p;

    Mem_SetType(type);
    p = Mem_Alloc(size);
    Mem_ReturnType();

    return p;
}

/*
================
Mem_DispSeparateInfo

Looks for gaps of at least size bytes between the blocks in use. The release doesn't print them
================
*/
void Mem_DispSeparateInfo(int size)
{
    MemMng *p;
    int s;
    MemMng *m1;
    MemMng *m2;

    if (size <= 0) {
        size = 0x20000;
    }
    p = Mem_use_top;
    while (p) {
        if (p->next) {
            s = p->next->adr - &p->adr[p->size];
            if (s >= size) {
                m1 = mem_FindMemInfo(p->adr);
                m2 = mem_FindMemInfo(p->next->adr);
            }
        }

        p = p->next;
    }
}

/*
================
mem_Wait

Wastes time, so that the debug prints of Mem_DispInfo aren't lost
================
*/
void mem_Wait(int count)
{
    int i;

    for (i = 0; i < count; i++) {
        ;
    }
}

/*
================
Mem_DispInfo

Sums up the blocks with these types (-99: any) of at least size bytes. str_tbl and str_tbl2 have the names of the game's
own types. The release prints nothing, but still waits where the prints were
================
*/
void Mem_DispInfo(int type, int type2, int size, int detail, char **str_tbl, char **str_tbl2)
{
    MemMng *mem;
    int s;
    int sum;
    int num;
    char *str1;
    char *str2;
    static char *mem_type_str[25] = {
        "GAME     ", "DEFAULT  ", "MEM      ", "FILEREAD ", "SPRITE   ", "3D_ENGINE", "MODEL    ", "TEXTURE  ",
        "LIGHT    ", "CAMERA   ", "INIT FONT", "TMPBUF   ", "2D RENDER", "3D RENDER", "FONT     ", "CAM_CLEAR",
        "3D_MOTION", "CLONE_MDL", "IMAGE_TEX", "TEX_WORK ", "BMP_WORK", "TM2_WORK", "TEX_DIC", "SKELETON", "???"
    };

    num = 0;
    sum = 0;
    for (mem = Mem_use_top; mem; mem = mem->next) {
        if (mem->size) {
            s = mem->size;
            if ((type == -99 || mem->type == type) && (type2 == -99 || mem->type2 == type2) && mem->size >= size) {
                sum += s;
                if (detail) {
                    mem_Wait(100000);
                }
                num++;
            }
        }
    }

    if (type == -99) {
        str1 = "---";
    } else if (type < 0) {
        str1 = mem_type_str[-type];
    } else if (str_tbl) {
        str1 = str_tbl[type];
    } else {
        str1 = mem_type_str[0];
    }
    str2 = "---";
    if (str_tbl2 && type2 >= 0) {
        str2 = str_tbl2[type2];
    }
    if (detail) {
        mem_Wait(100000);
        mem_Wait(100000);
    } else if (sum > 0) {
        // nothing under this test in the release; 2001, line 1148: a line, and the total without detail
    }
}

/*
================
malloc

This and the next three replace the functions of the C library, so the libraries use this memory as well
================
*/
void *malloc(size_t __size)
{
    void *__ptr;

    __ptr = Mem_Alloc(__size);
    if (!__ptr) {
        printf("\n\n\n\n\n\n\n\n\n\n\n\n< < < < < < < < malloc error > > > > > > > > > > \n\n\n\n");
        Mem_DispInfo(-99, -99, 0, 1, NULL, NULL);
        printf("\n\n\n\n\n");
        printf("Mem Free = %x\n", Mem_GetFree());
        printf("Max Free = %x\n", Mem_GetMaxFree());
        printf("\n\n\n\n\n");
    }

    return __ptr;
}

/*
================
free
================
*/
void free(void *__ptr)
{
    Mem_Free(__ptr);
}

/*
================
realloc
================
*/
void *realloc(void *__r, size_t __size)
{
    void *__ptr;

    __ptr = Mem_ReAlloc(__r, __size);
    if (!__ptr) {
        printf("\n\n\n\n\n\n\n\n\n\n\n\n< < < < < < < < realloc error > > > > > > > > > > \n\n\n\n");
        Mem_DispInfo(-99, -99, 0, 1, NULL, NULL);
        printf("\n\n\n\n\n");
    }

    return __ptr;
}

/*
================
calloc

BUG: doesn't check that it got memory
================
*/
void *calloc(size_t __nmemb, size_t __size)
{
    void *__ptr;

    __ptr = Mem_Alloc(__nmemb * __size);
    memset(__ptr, 0, __nmemb * __size);

    return __ptr;
}
