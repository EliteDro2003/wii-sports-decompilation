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
 * @brief Layouts for the result of a training game (results.arc)
 * @details RPBsbSequenceUchiwake creates and loads it, and RPBsbResult2D would
 * play it. But nothing puts RPBsbResult2D into the list of objects, so the game
 * does not show these layouts. No code sets their texts either.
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
    BOOL mIsPlaying;          // at 0x8
    RPSysLayout* mpLytWindow; // at 0xC, window and title (resultsW_00)
    RPSysLytAnmObj* mpAnmMc;  // at 0x10, color animation of mpLytWindow
    RPSysLytAnmObj* mpAnmPa;  // at 0x14, movement of mpLytWindow
    RPSysLytAnmObj* mpAnmVi;  // at 0x18, visibility in mpLytWindow
    RPSysLayout* mpLyt;       // at 0x1C, lines of the result (results_00)
    RPSysLytAnmObj* mpAnm;    // at 0x20, color animation of mpLyt
};

//! @}

#endif
