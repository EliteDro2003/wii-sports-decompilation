#ifndef RP_UTILITY_LYT_FRAME_BASE_H
#define RP_UTILITY_LYT_FRAME_BASE_H
#include <Pack/types_pack.h>

//! @addtogroup rp_utility
//! @{

// Forward declarations
class RPSysLytResAccessor;
namespace EGG {
class Archive;
}

// NOTE: No official symbols exist for this class. Names are guesses.

/**
 * @brief Base for simple layout objects, such as cursors and player tags
 * @details Load creates the layout from the archive. The owner calls Reset,
 * then Calc and Draw once per frame. RPUtlLayoutSimpleBase.cpp has the empty
 * default functions.
 */
class RPUtlLytFrameBase {
public:
    RPUtlLytFrameBase();

    virtual void Load(EGG::Archive* pArchive) = 0; // at 0x8
    virtual void Reset();                         // at 0xC
    virtual void Calc();                          // at 0x10
    virtual void Draw();                          // at 0x14
    virtual void VF_0x18();                       // at 0x18, empty
    // The last vtable word (0x1C) is alignment padding, not a slot.

protected:
    RPSysLytResAccessor* mpAccessor; // at 0x4
};

//! @}

#endif
