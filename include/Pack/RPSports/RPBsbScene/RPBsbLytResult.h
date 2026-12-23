#ifndef RP_SPORTS_BSB_LYT_RESULT_H
#define RP_SPORTS_BSB_LYT_RESULT_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlLytFrameBase.h>

//! @addtogroup rp_bsb
//! @{

// Forward declarations
class RPSysLayout;
class RPSysLytAnmObj;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Result of a match
 */
class RPBsbLytResult : public RPUtlLytFrameBase {
public:
    RPBsbLytResult();

    bool IsFinished() const;

    virtual void Load(EGG::Archive* pArchive); // at 0x8
    virtual void Reset();                      // at 0xC
    virtual void Calc();                       // at 0x10
    virtual void Draw();                       // at 0x14

    // The base class has no virtual destructor
    virtual ~RPBsbLytResult(); // at 0x1C

    void Play();
    void Stop();

private:
    BOOL mIsPlaying;           // at 0x8
    RPSysLayout* mpLytWin;     // at 0xC
    RPSysLytAnmObj* mpAnmMc;   // at 0x10
    RPSysLytAnmObj* mpAnmPa;   // at 0x14
    RPSysLytAnmObj* mpAnmVi;   // at 0x18
    RPSysLayout* mpLyt;        // at 0x1C
    RPSysLytAnmObj* mpAnm;     // at 0x20
};

//! @}

#endif
