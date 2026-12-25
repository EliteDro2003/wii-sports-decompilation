#ifndef RP_SPORTS_BSB_RUNNER_2D_H
#define RP_SPORTS_BSB_RUNNER_2D_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlObject.h>
#include <Pack/RPUtility/RPUtlVec.h>

//! @addtogroup rp_bsb
//! @{

// Forward declarations
class RPBsbLytVsGame;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Runners on the small diamond of the match layout
 * @details RPBsbSequenceVs owns it. It moves its own markers around the bases
 * and does not look at the players on the field (RPBsbRunnerManager).
 *
 * The markers are not drawn. In each update the class only tells RPBsbLytVsGame
 * on which of the three bases a marker stands, and the layout shows that.
 */
class RPBsbRunner2D : public RPUtlObject {
public:
    //! The home base counts as a base
    enum { cMarkerNum = 6, cBaseNum = 4 };

public:
    RPBsbRunner2D();
    virtual ~RPBsbRunner2D(); // at 0x8

    virtual void OnConfigure();    // at 0xC
    virtual void OnLoadResource(); // at 0x10
    virtual void OnReset();        // at 0x14
    virtual BOOL OnCalculate();    // at 0x18
    virtual void OnExit();         // at 0x24

    void Clear();
    void Start(int num, BOOL forced);

private:
    /**
     * @brief Runner on the way around the bases
     */
    struct Marker {
        enum EState {
            cState_None, // Not in use
            cState_Run,  // On the way to the next base
            cState_Base, // Stands on a base
            cState_Home, // Back at the home base, for one update
        };

        Marker();

        RPUtlVec3 pos; // at 0x0, on the screen, never drawn
        int state;     // at 0xC, EState
        int base;      // at 0x10, last base, 0 = home base
        int num;       // at 0x14, bases left to run
        f32 timer;     // at 0x18, frames since the last base
    };

    // MATCH: The original keeps the call to this one
    void Calc() DECOMP_DONT_INLINE;
    void Move(f32 step);
    void Push(Marker* pMarker);

private:
    int unk14;                    // at 0x14, set to 0, never read
    Marker* mpMarkers;            // at 0x18, array of cMarkerNum
    RPUtlVec3 mCorners[cBaseNum]; // at 0x1C, corners of the diamond, not used
    RPUtlVec3 mBasePos[cBaseNum]; // at 0x4C, where a marker stands on a base

public:
    RPBsbLytVsGame* mpLyt; // at 0x7C, set by the sequence
};

//! @}

#endif
