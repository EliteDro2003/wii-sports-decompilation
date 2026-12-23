#ifndef EGG_GFXE_I_SCN_PROC_H
#define EGG_GFXE_I_SCN_PROC_H
#include <egg/types_egg.h>

#include <egg/gfxe/eggIDrawGX.h>

#include <egg/prim.h>

#include <nw4r/g3d.h>

#include <revolution/MEM.h>

namespace EGG {

// NOTE: Name is a guess. The vtable of IScnProc starts with the destructor, but
// the thunks of DrawPathBase show that IScnProc declares scnProcDraw before its
// destructor. The destructor slot must then come from a base class. IDrawGX is
// not polymorphic (ScnRootEx has its vtable pointer after its members).
class IScnProcBase {
public:
    virtual ~IScnProcBase() {} // at 0x8
};

class IScnProc : public IScnProcBase, public IDrawGX {
public:
    struct ProcData {
        IScnProc* mpThis;              // at 0x0
        nw4r::g3d::ScnProc* mpScnProc; // at 0x4
        u16 mStep;                     // at 0x8
        bool mOpa;                     // at 0xA
    };

public:
    IScnProc();
    virtual void scnProcDraw(u16 idx) = 0; // at 0xC
    virtual ~IScnProc();                   // at 0x8

    void createScnProc(u16 procNum, MEMAllocator* pAllocator);
    void setPriorityScnProc(u16 procIndex, u8 priority, bool opa);

    void pushBackToScnGroup(nw4r::g3d::ScnGroup* pScnGroup);
    void removeFromScnGroup(nw4r::g3d::ScnGroup* pScnGroup);

    ProcData* getData(u16 procIndex) {
#line 86
        EGG_ASSERT(procIndex < getNumScnProc());
        return &mpDataSet[procIndex];
    }
    u16 getNumScnProc() const {
        return mNumScnProc;
    }

private:
    static void drawProcFunc(nw4r::g3d::ScnProc* pScnProc, bool opa);

private:
    ProcData* mpDataSet; // at 0x4
    u16 mNumScnProc;     // at 0x8
};

} // namespace EGG

#endif
