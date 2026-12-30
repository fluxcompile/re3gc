#ifndef HSD_FUNC_H
#define HSD_FUNC_H

#include "gx_types.h"
#include "os_types.h"

struct MEM_INFO;

typedef struct HSD_COBJ HSD_CObj;
typedef void (*HSD_VIRetraceCallback)(u32);

/* DebugItem.type */
#define DEBUG_ITEM_TEXT 0
#define DEBUG_ITEM_BARS 1
#define DEBUG_ITEM_GRADIENT 2

/* A bar with count marks. A count of 0 or less ends the list. */
typedef struct DebugBar {
  int count;              /* 0x0 */
  GXColor color;          /* 0x4 */
} DebugBar;

/* The line up to pos (0 to 1) has this color. A negative pos ends the list. */
typedef struct DebugGradient {
  float pos;              /* 0x0 */
  GXColor color;          /* 0x4 */
} DebugGradient;

/* One line of the debug display. */
typedef struct DebugItem {
  struct DebugItem *next; /* 0x00 */
  int type;               /* 0x04 */
  union {
    char text[0x80];
    DebugBar bars[16];
    DebugGradient gradient[16];
  } u;                    /* 0x08 */
} DebugItem;

typedef DebugItem *(*DebugItemFunc)(void);

extern ulong HSD_RandMax;
extern ulong *HSD_RandSeedPtr;

extern VI_DATA HSD_VIData;

GXFifoObj *HSD_AllocateFifo(u32 size);
void *HSD_AllocateXFB(long a, void *pMode);
HSD_CObj *HSD_CObjAlloc(void);
void HSD_CObjEndCurrent(void);
HSD_CObj *HSD_CObjGetCurrent(void);
void HSD_CObjGetScissor(HSD_CObj *c, ushort *sc);
void HSD_CObjGetViewingMtx(HSD_CObj *cobj, Mtx mtx);
void HSD_CObjGetViewportf(HSD_CObj *c, float *vp);
int HSD_CObjSetCurrent(HSD_CObj *c);
void HSD_CObjSetEyePosition(HSD_CObj *c, Vec *v);
void HSD_CObjSetFar(HSD_CObj *c, float f);
void HSD_CObjSetFlags(HSD_CObj *c, ulong f);
void HSD_CObjSetInterest(HSD_CObj *c, Vec *v);
void HSD_CObjSetNear(HSD_CObj *c, float n);
void HSD_CObjSetOrtho(HSD_CObj *c, float t, float b, float l, float r);
void HSD_CObjSetProjectionType(HSD_CObj *cobj, u32 proj_type);
void HSD_CObjSetRoll(HSD_CObj *c, float r);
void HSD_CObjSetScissorx4(HSD_CObj *cobj, u16 left, u16 right, u16 top, u16 bottom);
void HSD_CObjSetViewportfx4(HSD_CObj *c, float l, float r, float t, float b);
void HSD_ClearVtxDesc(void);
void HSD_DebugDispAddFunc(DebugItemFunc func);
void HSD_DebugDispDraw(void);
void HSD_DebugDispRemoveFunc(DebugItemFunc func);
DebugItem *HSD_DebugPerfGetItems(void);
void HSD_DebugPerfSetDisp(int frames, int text, int max);
void HSD_DebugPerfUpdate(void);
void HSD_GXSetFifoObj(void);
OSHeapHandle HSD_GetHeap(void);
struct MEM_INFO *HSD_GetMemReport(void);
void HSD_InitComponent(void);
void HSD_Init_803755A8(void);
int HSD_LeakCheck(u32 indent);
ulong HSD_ObjAllocGetFreeSize(void);
ulong HSD_ObjAllocGetTotalSize(void);
ulong HSD_ObjAllocGetUsedSize(void);
void HSD_ObjDumpStat(void);
void HSD_ObjGetHeapInfo(ulong *a, ulong *b);
long HSD_ObjGetHeapRemain(void);
void HSD_PadFlushQueue(int ftype);
u8 HSD_PadGetRawQueueCount(void);
void HSD_PadInit(long n, void *a, long b, void *c);
void HSD_PadRenewCopyStatus(void);
void HSD_PadRenewMasterStatus(void);
void HSD_PadRenewRawStatus(void);
void HSD_PadReset(void);
void HSD_PadRumbleOffN(u8 no);
void HSD_PadRumbleOn(u8 no);
void HSD_PadRumbleRemoveAll(void);
void HSD_PadSetQueueType(u8 qtype);
void HSD_PerfInitStat(void);
void HSD_PerfSetCPUTime(void);
void HSD_PerfSetDrawTime(void);
void HSD_PerfSetStartTime(void);
void HSD_PerfSetTotalTime(void);
long HSD_Rand(void);
void HSD_Rumble_80378524(int max);
int HSD_SetInitParameter(int param, ...);
void HSD_SetupRenderMode(u32);
void HSD_StartRender(int pass);
void HSD_StateInvalidate(int mask);
void HSD_StateSetLineWidth(u8, int);
void HSD_StateSetPointSize(u8, int);
void HSD_VICopyXFBAsync(int rpass);
int HSD_VIGetEFBDrawEnable(void);
void HSD_VISetBlack(int black);
void HSD_VISetConfigure(GXRenderModeObj *rmode);
void HSD_VISetEFBDrawDone(void);
void HSD_VISetUserPostRetraceCallback(void (*Func)(void));
HSD_VIRetraceCallback HSD_VISetUserPreRetraceCallback(HSD_VIRetraceCallback cb);
void HSD_VISetXFBDrawDone(void);
void HSD_ZListSetSortMode(int listing, int sorting);
void hsdDumpClassStat(long a, long b, long c);

#endif
