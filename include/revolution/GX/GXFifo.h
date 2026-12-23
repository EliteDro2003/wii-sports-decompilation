#ifndef RVL_SDK_GX_FIFO_H
#define RVL_SDK_GX_FIFO_H
#include <types.h>

#include <revolution/GX/GXInternal.h>

#include <revolution/OS.h>
#ifdef __cplusplus
extern "C" {
#endif

GX_PUBLIC_STRUCT_DECL(GXFifoObj, 128);

void GXGetGPStatus(GXBool* overhi, GXBool* underlow, GXBool* readIdle,
                   GXBool* cmdIdle, GXBool* brkpt);

typedef void (*GXBreakPtCallback)(void);

void GXInitFifoBase(GXFifoObj*, void* base, u32 size);

void GXSetCPUFifo(GXFifoObj*);
void GXSetGPFifo(GXFifoObj*);
void __GXSaveFifo(void);
BOOL GXGetCPUFifo(GXFifoObj*);
BOOL GXGetGPFifo(GXFifoObj*);

void GXGetFifoPtrs(const GXFifoObj*, void** readPtr, void** writePtr);

GXBool __GXIsGPFifoReady(void);
void __GXFifoInit(void);
void __GXCleanGPFifo(void);

u32 GXGetFifoCount(GXFifoObj*);
u8 GXGetFifoWrap(GXFifoObj*);

GXBreakPtCallback GXSetBreakPtCallback(GXBreakPtCallback callback);
void GXEnableBreakPt(void* writePtr);
void GXDisableBreakPt(void);

OSThread* GXGetCurrentGXThread(void);

#ifdef __cplusplus
}
#endif
#endif
