// layout.c -- layouts: screens made of sprites, laid out in data files
//
// A file (lbn) holds up to 16 layouts, and a layout is a list of parts: sprites, or other layouts by name. All layouts and
// parts are kept in one list of objects, each with a pointer to the layout it belongs to. A layout's id is the number of its
// file times 16 plus its place in the file.

#include "common.h"

typedef struct {
    int lbn_num;             // files in data
    int disp[12];            // 1 to show what is in the file
    char data[12][6144];     // copies of the files; each starts with a Layout
    int obj_num;
    LayObj obj[640];
    short index[640];        // numbers of the objects in the order they are drawn
} LOCALWORK;

static int layout_SearchLayoutId(char *name);
static LayoutData *layout_SearchLayoutData(char *name);
static LayObj *layout_SearchLayObj(char *name);

static LOCALWORK localwork;
static LOCALWORK *lw = &localwork;

/*
================
Layout_Init
================
*/
void Layout_Init(void)
{
    memset(&localwork, 0, sizeof(localwork));
    lw->obj_num = 0;
}

/*
================
Layout_InitData
================
*/
int Layout_InitData(void *data, char *name)
{
    return Layout_SetData(data, name);
}

/*
================
Layout_SetData

Copies a file into the table and makes objects of the layout called name in it. Returns the number of the file.
BUG: both checks only print a message, "bad address of the layout data" and "more layout data than can be registered". The
second one comes after the 13th file has been copied behind the table
================
*/
int Layout_SetData(void *data, char *name)
{
    int tmp;

    if (!data) {
        printf("レイアウトデータのアドレスが不正です.\n");
    }

    tmp = lw->lbn_num;
    memcpy(lw->data[tmp], data, sizeof(lw->data[tmp]));

    if (++lw->lbn_num > 12) {
        printf("レイアウトデータ 登録数を越しました.[%d]\n", lw->lbn_num);
    }
    Layout_SetLayout(name, tmp);
    return tmp;
}

/*
================
layout_SearchLayoutId

Returns the id of the layout called name, or 0 with a message if there is none
================
*/
static int layout_SearchLayoutId(char *name)
{
    int j;
    int i;
    Layout *layout;

    for (j = 0; j < lw->lbn_num; j++) {
        layout = (Layout *) lw->data[j];
        for (i = 0; i < 16; i++) {
            if (!strcmp(layout->header.layout_info[i].name, name)) {
                return j * 16 + i;
            }
        }
    }
    printf("指定名のレイアウトデータが見つかりません[%s].\n", name);
    return 0;
}

/*
================
layout_SearchLayoutData
================
*/
static LayoutData *layout_SearchLayoutData(char *name)
{
    int tmp;
    int gid;
    int no;
    Layout *layout;

    tmp = layout_SearchLayoutId(name);
    gid = tmp / 16;
    no = tmp % 16;
    layout = (Layout *) lw->data[gid];

    return (LayoutData *) ((char *) layout + (int) layout->header.layout_info[no].offset);
}

/*
================
layout_SearchLayObj
================
*/
static LayObj *layout_SearchLayObj(char *name)
{
    int i;

    for (i = 0; i < lw->obj_num; i++) {
        if (!strcmp(lw->obj[i].name, name)) {
            return &lw->obj[i];
        }
    }
    printf("指定名のオブジェクトが見つかりません[%s].\n", name);
    return NULL;
}

/*
================
layout_SetObj

Makes objects of the parts of a layout, and of the parts of the layouts among them. A part that has a size of its own is
scaled to it
================
*/
int layout_SetObj(LayoutData *data, LayObj *parent, int id)
{
    int i;
    LayoutDataParts *parts;
    LayObj *obj;
    SprInfo *spr;

    parts = data->parts;

    for (i = 0; i < data->parts_num; i++) {
        obj = &lw->obj[lw->obj_num];

        strcpy(obj->name, parts->name);

        obj->parent = parent;

        obj->disp = 1;
        obj->type = parts->type;
        obj->id = id;
        obj->no = i;
        obj->x = parts->x0;
        obj->y = parts->y0;
        obj->offx = 0.0f;
        obj->offy = 0.0f;

        obj->kx = 1.0f;
        obj->ky = 1.0f;
        if (parts->x1 && parts->y1) {
            SprInfo *spr;

            spr = Spr_GetSprInfoByName(obj->name);
            if (spr) {
                obj->kx = parts->x1 / spr->w;
                obj->ky = parts->y1 / spr->h;
            }
        }
        obj->prio = parts->prio;
        obj->col.red = obj->col.blue = obj->col.green = 255;
        obj->col.alpha = 255;
        obj->rot = 0.0f;

        lw->obj_num++;

        switch (parts->type) {
        case 0:
            spr = Spr_GetSprInfoByName(obj->name);
            if (!spr) {
                obj->disp = 0;
                obj->cx = 0.0f;
                obj->cy = 0.0f;
                obj->rot_cx = 0.0f;
                obj->rot_cy = 0.0f;
            } else {
                obj->cx = 0.0f;
                obj->cy = 0.0f;
                obj->rot_cx = spr->w / 2.0f;
                obj->rot_cy = spr->h / 2.0f;
            }
            break;
        case 1:
            obj->disp = 1;
            layout_SetObj(layout_SearchLayoutData(obj->name), obj, layout_SearchLayoutId(obj->name));
            break;
        }
        parts++;
    }

    return 0;
}

/*
================
Layout_SetLayout

Makes objects of the layout called name. Returns -1 if file gno isn't loaded
================
*/
int Layout_SetLayout(char *name, int gno)
{
    LayObj *obj;

    if (lw->data[gno][0] == '\0') {
        return -1;
    }
    obj = &lw->obj[lw->obj_num];

    obj->parent = NULL;

    strcpy(obj->name, name);
    obj->disp = 1;
    obj->type = 1;

    obj->id = gno * 16;
    obj->no = -1;

    obj->x = 0.0f;
    obj->y = 0.0f;
    obj->offx = 0.0f;
    obj->offy = 0.0f;
    obj->prio = 0;
    obj->col.red = obj->col.blue = obj->col.green = 255;
    obj->col.alpha = 255;
    obj->kx = 1.0f;
    obj->ky = 1.0f;
    obj->rot = 0.0f;

    lw->obj_num++;
    layout_SetObj(layout_SearchLayoutData(name), obj, layout_SearchLayoutId(name));

    printf("disp layout : %s\n", name);

    return 0;
}

/*
================
Layout_SetDispGroup

These four show or hide everything in a file
================
*/
void Layout_SetDispGroup(int gid)
{
    lw->disp[gid] = 1;
}

/*
================
Layout_SetDisp
================
*/
void Layout_SetDisp(int no)
{
    lw->disp[no] = 1;
}

/*
================
Layout_SetUndispGroup
================
*/
void Layout_SetUndispGroup(int gid)
{
    lw->disp[gid] = 0;
}

/*
================
Layout_SetUndisp
================
*/
void Layout_SetUndisp(int no)
{
    lw->disp[no] = 0;
}

/*
================
layout_LayerCmpr

For qsort: puts the higher prio first
================
*/
int layout_LayerCmpr(void *p1, void *p2)
{
    int layer1;
    int layer2;

    layer1 = lw->obj[*(short *) p1].prio;
    layer2 = lw->obj[*(short *) p2].prio;
    if (layer1 == layer2) {
        return 0;
    } else if (layer1 < layer2) {
        return 1;
    } else {
        return -1;
    }
}

/*
================
layout_QsortPrio
================
*/
void layout_QsortPrio(void)
{
    int i;

    for (i = 0; i < lw->obj_num; i++) {
        lw->index[i] = i;
    }

    qsort(lw->index, lw->obj_num, sizeof(short), layout_LayerCmpr);
}

/*
================
Layout_DispAll

Draws the sprites of all files that are shown, the highest prio first. A part is hidden along with the layout it is in
================
*/
int Layout_DispAll(void)
{
    LayObj *obj;
    int i;

    Spr_SetDefaultRenderState();

    layout_QsortPrio();

    for (i = 0; i < lw->obj_num; i++) {
        SprInfo *spr;
        float x;
        float y;
        float z;
        int index;
        int disp;

        index = lw->index[i];
        obj = &lw->obj[index];

        if (lw->disp[obj->id >> 4]) {
            x = obj->x + obj->offx;
            y = obj->y + obj->offy;
            z = obj->z;

            disp = obj->disp;
            while (obj->parent) {
                if (obj->disp && !obj->parent->disp) {
                    disp = 0;
                }
                x += obj->parent->x + obj->parent->offx;
                y += obj->parent->y + obj->parent->offy;
                obj = obj->parent;
            }

            obj = &lw->obj[index];
            switch (obj->type) {
            case 0:
                if (disp) {
                    spr = Spr_GetSprInfoByName(obj->name);
                    if (spr) {
                        spr->col.red = obj->col.red;
                        spr->col.green = obj->col.green;
                        spr->col.blue = obj->col.blue;

                        if (obj->kx == 1.0f && obj->ky == 1.0f && obj->rot == 0.0f) {
                            if (obj->vc4f) {
                                Spr_NormSpr_4col(spr, x, y, z, obj->col.alpha, obj->vc);
                            } else {
                                Spr_NormSpr(spr, x, y, z, obj->col.alpha);
                            }
                        } else {
                            Spr_RotScaleSpr(spr, x, y, z, obj->cx, obj->cy, obj->kx, obj->ky, obj->rot_cx, obj->rot_cy, -obj->rot, 0, obj->col.alpha);
                        }
                    }
                }
                break;
            case 1:
                break;
            }
        }
    }

    return 0;
}

/*
================
Layout_DispAll2

Layout_DispAll for one file
================
*/
int Layout_DispAll2(int gid)
{
    LayObj *obj;
    int i;

    Spr_SetDefaultRenderState();

    layout_QsortPrio();

    for (i = 0; i < lw->obj_num; i++) {
        SprInfo *spr;
        float x;
        float y;
        float z;
        int index;
        int disp;
        int flag;

        index = lw->index[i];
        obj = &lw->obj[index];

        flag = obj->id >> 4;

        if (lw->disp[flag] && flag == gid) {
            x = obj->x + obj->offx;
            y = obj->y + obj->offy;
            z = obj->z;

            disp = obj->disp;
            while (obj->parent) {
                if (obj->disp && !obj->parent->disp) {
                    disp = 0;
                }
                x += obj->parent->x + obj->parent->offx;
                y += obj->parent->y + obj->parent->offy;
                obj = obj->parent;
            }

            obj = &lw->obj[index];
            switch (obj->type) {
            case 0:
                if (disp) {
                    spr = Spr_GetSprInfoByName(obj->name);
                    if (spr) {
                        spr->col.red = obj->col.red;
                        spr->col.green = obj->col.green;
                        spr->col.blue = obj->col.blue;

                        if (obj->kx == 1.0f && obj->ky == 1.0f && obj->rot == 0.0f) {
                            if (obj->vc4f) {
                                Spr_NormSpr_4col(spr, x, y, z, obj->col.alpha, obj->vc);
                            } else {
                                Spr_NormSpr(spr, x, y, z, obj->col.alpha);
                            }
                        } else {
                            Spr_RotScaleSpr(spr, x, y, z, obj->cx, obj->cy, obj->kx, obj->ky, obj->rot_cx, obj->rot_cy, -obj->rot, 0, obj->col.alpha);
                        }
                    }
                }
                break;
            case 1:
                break;
            }
        }
    }

    return 0;
}

/*
================
Layout_TermData
================
*/
int Layout_TermData(void)
{
    memset(&localwork, 0, sizeof(localwork));
    lw->obj_num = 0;

    return 0;
}

/*
================
Layout_GetLayObj

These functions find an object, with a message if there is none:
  Layout_GetLayObj       part no of the layout called name
  Layout_GetLayObj_P     part no of parent
  Layout_GetLayObj_NN    of the parts called pname in the layout called lname, number pno
  Layout_GetLayObj_PN    of the parts called pname in parent, number pno
================
*/
LayObj *Layout_GetLayObj(char *name, int no)
{
    int i;
    int id;

    id = layout_SearchLayoutId(name);

    for (i = 0; i < lw->obj_num; i++) {
        if (lw->obj[i].id == id && lw->obj[i].no == no) {
            return &lw->obj[i];
        }
    }

    printf("該当する LayObjがありません.[%s %d]\n", name, no);
    return NULL;
}

/*
================
Layout_GetLayObj_P
================
*/
LayObj *Layout_GetLayObj_P(LayObj *parent, int no)
{
    int i;
    LayObj *obj;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    for (i = 0; i < lw->obj_num; i++) {
        if (lw->obj[i].parent == parent && lw->obj[i].no == no) {
            return &lw->obj[i];
        }
    }

    printf("該当する LayObjがありません _P[%s %d].\n", parent->name, no);
    return NULL;
}

/*
================
Layout_GetLayObj_NN
================
*/
LayObj *Layout_GetLayObj_NN(char *lname, char *pname, int pno)
{
    LayObj *obj;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int id;
    int i;
    int c;

    id = layout_SearchLayoutId(lname);
    c = 0;

    for (i = 0; i < lw->obj_num; i++) {
        if (lw->obj[i].id == id) {
            if (!strcmp(lw->obj[i].name, pname)) {
                if (pno == c) {
                    return &lw->obj[i];
                }
                c++;
            }
        }
    }

    printf("該当する LayObjがありません _NN[%s %s %d番].\n", lname, pname, pno);
    return NULL;
}

/*
================
Layout_GetLayObj_PN
================
*/
LayObj *Layout_GetLayObj_PN(LayObj *parent, char *pname, int pno)
{
    LayObj *obj;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int i;
    int c;

    c = 0;

    for (i = 0; i < lw->obj_num; i++) {
        if (lw->obj[i].parent == parent) {
            if (!strcmp(lw->obj[i].name, pname)) {
                if (pno == c) {
                    return &lw->obj[i];
                }
                c++;
            }
        }
    }

    printf("該当する LayObjがありません _PN[%s %s %d番].\n", parent->name, pname, pno);
    return NULL;
}

/*
================
Layout_GetLayoutData

Finds in the data of the layout called lname number pno of the parts called pname
================
*/
LayoutDataParts *Layout_GetLayoutData(char *lname, char *pname, int pno)
{
    LayoutData *ldata;
    LayoutDataParts *parts;
    int id;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int i;
    int c;

    ldata = layout_SearchLayoutData(lname);
    parts = ldata->parts;

    c = 0;
    for (i = 0; i < ldata->parts_num; i++) {
        if (!strcmp(parts->name, pname)) {
            if (pno == c) {
                return parts;
            }
            c++;
        }
        parts++;
    }

    printf("該当する LayoutDataがありません\n");
    return NULL;
}

/*
================
Layout_GetLayObj_APos

The position on the screen: with those of all layouts around it. The object's own offset is read, but not added
================
*/
void Layout_GetLayObj_APos(LayObj *obj, float *xx, float *yy)
{
    LayObj *obj2;
    float x;
    float y;
    float offx;
    float offy;

    obj2 = obj;
    x = obj->x;
    y = obj->y;
    offx = obj->offx;
    offy = obj->offy;

    while (obj2->parent) {
        x += obj2->parent->x + obj2->parent->offx;
        y += obj2->parent->y + obj2->parent->offy;
        obj2 = obj2->parent;
    }

    *xx = x;
    *yy = y;
}

/*
================
Layout_ChangeParts_Col
================
*/
void Layout_ChangeParts_Col(LayObj *lay, MagCol col)
{
    SprInfo *spr;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    lay->col.red = col.red;
    lay->col.green = col.green;
    lay->col.blue = col.blue;
    lay->col.alpha = col.alpha;
}

/*
================
Layout_ChangeLayout_Parts

Gives an object another name, and with that another sprite
================
*/
void Layout_ChangeLayout_Parts(LayObj *lay, char *name)
{
    int i;

    for (i = 0; i < 12; i++) {
        lay->name[i] = name[i];
        if (name[i] == '\0') {
            break;
        }
    }
}

/*
================
Layout_SetDisp_Parts
================
*/
void Layout_SetDisp_Parts(LayObj *lay, int disp)
{
    lay->disp = disp;
}

/*
================
Layout_ChangeLayout_Pos
================
*/
void Layout_ChangeLayout_Pos(LayObj *lay, int x, int y)
{
    lay->x = x;
    lay->y = y;
}

/*
================
Layout_UndispAll

Hides all objects one by one; Layout_UndispAll_Parts only the sprites
================
*/
int Layout_UndispAll(void)
{
    LayObj *obj;
    int i;

    for (i = 0; i < lw->obj_num; i++) {
        int disp;    // unused in the original as well: the debug info lists it and the stack frame has room for it

        obj = &lw->obj[i];

        switch (obj->type) {
        case 0:
            obj->disp = 0;
            break;
        case 1:
            obj->disp = 0;
            break;
        }
    }
    return 0;
}

/*
================
Layout_UndispAll_Parts
================
*/
int Layout_UndispAll_Parts(void)
{
    LayObj *obj;
    int i;

    for (i = 0; i < lw->obj_num; i++) {
        int disp;    // unused in the original as well: the debug info lists it and the stack frame has room for it

        obj = &lw->obj[i];

        switch (obj->type) {
        case 0:
            obj->disp = 0;
            break;
        case 1:
            break;
        }
    }

    return 0;
}

/*
================
Layout_SetDispLayout

Shows lay, everything in it and the layouts it is in
================
*/
int Layout_SetDispLayout(LayObj *lay)
{
    LayObj *obj;
    LayObj *parent_buf[128];
    int parent_buf_count;
    int i;
    int j;

    for (i = 0; i < lw->obj_num; i++) {
        int flag;

        obj = &lw->obj[i];
        parent_buf_count = 0;
        flag = 0;
        while (obj) {
            parent_buf[parent_buf_count] = obj;
            parent_buf_count++;
            if (obj == lay) {
                flag = 1;
            }
            obj = obj->parent;
        }
        if (flag) {
            for (j = 0; j < parent_buf_count; j++) {
                parent_buf[j]->disp = 1;
            }
        }
    }
    return 0;
}

/*
================
Layout_SetUndispLayout

Hides the same objects
================
*/
int Layout_SetUndispLayout(LayObj *lay)
{
    LayObj *obj;
    LayObj *parent_buf[128];
    int parent_buf_count;
    int i;
    int j;

    for (i = 0; i < lw->obj_num; i++) {
        int flag;

        obj = &lw->obj[i];
        parent_buf_count = 0;
        flag = 0;
        while (obj) {
            parent_buf[parent_buf_count] = obj;
            parent_buf_count++;
            if (obj == lay) {
                flag = 1;
            }
            obj = obj->parent;
        }
        if (flag) {
            for (j = 0; j < parent_buf_count; j++) {
                parent_buf[j]->disp = 0;
            }
        }
    }
    return 0;
}

/*
================
Layout_SetUndispLayout_Parts

Hides only the sprites among them
================
*/
int Layout_SetUndispLayout_Parts(LayObj *lay)
{
    LayObj *obj;
    LayObj *parent_buf[128];
    int parent_buf_count;
    int i;
    int j;

    for (i = 0; i < lw->obj_num; i++) {
        int flag;

        obj = &lw->obj[i];
        parent_buf_count = 0;
        flag = 0;
        while (obj) {
            parent_buf[parent_buf_count] = obj;
            parent_buf_count++;
            if (obj == lay) {
                flag = 1;
            }
            obj = obj->parent;
        }
        if (flag) {
            for (j = 0; j < parent_buf_count; j++) {
                if (parent_buf[j]->type == 0) {
                    parent_buf[j]->disp = 0;
                }
            }
        }
    }
    return 0;
}

/*
================
Layout_SetScaleLayout_Parts

Scales the sprites among them
================
*/
int Layout_SetScaleLayout_Parts(LayObj *lay, float kx, float ky)
{
    LayObj *obj;
    LayObj *parent_buf[128];
    int parent_buf_count;
    int i;
    int j;

    for (i = 0; i < lw->obj_num; i++) {
        int flag;

        obj = &lw->obj[i];
        parent_buf_count = 0;
        flag = 0;
        while (obj) {
            parent_buf[parent_buf_count] = obj;
            parent_buf_count++;
            if (obj == lay) {
                flag = 1;
            }
            obj = obj->parent;
        }
        if (flag) {
            for (j = 0; j < parent_buf_count; j++) {
                if (parent_buf[j]->type == 0) {
                    parent_buf[j]->kx = kx;
                    parent_buf[j]->ky = ky;
                }
            }
        }
    }

    return 0;
}
