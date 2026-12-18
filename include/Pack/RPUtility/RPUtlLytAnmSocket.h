#ifndef RP_UTILITY_LYT_ANM_SOCKET_H
#define RP_UTILITY_LYT_ANM_SOCKET_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel/IRPSysHostIOSocket.h>

//! @addtogroup rp_utility
//! @{

// Forward declarations
class RPSysLytAnmObj;

// NOTE: No official symbols exist for these classes. Names are guesses.

/**
 * @brief Intermediate host I/O socket base with an inline destructor
 */
class RPUtlHostIOSocketBase : public IRPSysHostIOSocket {
public:
    virtual ~RPUtlHostIOSocketBase() {} // at 0x8
};


/**
 * @brief Host I/O socket that rewinds a layout animation on first use
 * @details RPUtlLytBase and the Bowling scene use it. Its debug parts are
 * stubbed for release.
 */
class RPUtlLytAnmSocket : public RPUtlHostIOSocketBase {
public:
    RPUtlLytAnmSocket(s32 arg0, u32 arg1, u32 arg2);
    virtual ~RPUtlLytAnmSocket(); // at 0x8

    virtual BOOL VF_0x14(); // at 0x14

    /**
     * @brief Registers a debug value (stubbed for release)
     */
    void Register(s32 arg0, const char* pName, void* pValue, s32 arg3);

    /**
     * @brief Rewinds the animation to its start frame the first time it is
     * called
     */
    void Start();

private:
    u32 unk4;                // at 0x4
    BOOL mIsStarted;         // at 0x8
    u32 unkC;                // at 0xC
    RPSysLytAnmObj* mpAnmObj; // at 0x10
};

//! @}

#endif
