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
 * @brief Adds an inline destructor to the host I/O socket
 */
class RPUtlHostIOSocketBase : public IRPSysHostIOSocket {
public:
    virtual ~RPUtlHostIOSocketBase() {} // at 0x8
};

/**
 * @brief Host I/O socket of two units
 * @details This declaration covers two classes that are probably separate in
 * the original:
 * - RPUtlExcelDataHostIO.cpp defines a class without members. Bowling
 *   registers its data files with it.
 * - RPUtlLayoutSimpleAnm.cpp defines Start. It starts a layout animation once,
 *   for RPUtlLayoutSimpleInOut.
 */
class RPUtlLytAnmSocket : public RPUtlHostIOSocketBase {
public:
    RPUtlLytAnmSocket(s32 arg0, u32 arg1, u32 arg2);
    virtual ~RPUtlLytAnmSocket(); // at 0x8

    virtual BOOL VF_0x14(); // at 0x14

    void Register(s32 arg0, const char* pName, void* pValue, s32 arg3);

    /**
     * @brief Rewinds the animation to its start frame the first time it is
     * called
     */
    void Start();

private:
    u32 unk4;                 // at 0x4
    BOOL mIsStarted;          // at 0x8
    u32 unkC;                 // at 0xC
    RPSysLytAnmObj* mpAnmObj; // at 0x10
};

//! @}

#endif
