#ifndef RP_SPORTS_TNS_CAMERA_RESULT_H
#define RP_SPORTS_TNS_CAMERA_RESULT_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPTnsScene/RPTnsCameraBase.h>

//! @addtogroup rp_tns
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Camera for the results of a match, which jumps between fixed views
 */
class RPTnsCameraResult : public RPTnsCameraBase {
public:
    enum { cViewNum = 5 };

    //! Frames for each view
    static const int VIEW_TIME = 480;

public:
    RPTnsCameraResult();

    virtual void OnReset();    // at 0xC
    virtual void Calc();       // at 0x10
    virtual void OnEnter();    // at 0x14
    virtual void OnCalcView(); // at 0x1C

private:
    void SetView(int view);

private:
    int mTimer;                         // at 0x60, frames left for this view
    int mView;                          // at 0x64, 0 to cViewNum - 1
    const nw4r::math::VEC3* mpPositions; // at 0x68, by view
    const RPUtlDir* mpDirs;             // at 0x6C, by view
};

//! @}

#endif
