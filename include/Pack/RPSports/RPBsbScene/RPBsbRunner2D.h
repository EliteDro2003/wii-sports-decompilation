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
 * @brief Shows which bases are taken
 */
class RPBsbRunner2D : public RPUtlObject {
public:
    enum { cMarkerNum = 6, cBaseNum = 4 };

public:
    RPBsbRunner2D();
    virtual ~RPBsbRunner2D(); // at 0x8

    virtual void VF_0xC();  // at 0xC
    virtual void VF_0x10(); // at 0x10
    virtual void VF_0x14(); // at 0x14
    virtual BOOL VF_0x18(); // at 0x18
    virtual void VF_0x24(); // at 0x24

    /**
     * @brief Removes all runners
     */
    void Clear();
    /**
     * @brief Adds a runner at the home base and moves the other runners
     *
     * @param num Number of bases to run
     * @param forced Whether only the runners in front of the new one move
     */
    void Start(int num, BOOL forced);

private:
    /**
     * @brief Runner on the way around the bases
     */
    struct Marker {
        enum EState {
            cState_None,
            cState_Run,
            cState_Base, // Stands on a base
            cState_Home, // Came back to the home base
        };

        Marker();

        RPUtlVec3 pos; // at 0x0
        int state;     // at 0xC
        int base;      // at 0x10, last base
        int num;       // at 0x14, bases left to run
        f32 timer;     // at 0x18
    };

    // The original keeps the call to this one
    void Calc() DECOMP_DONT_INLINE;
    void Move(f32 step);
    /**
     * @brief Moves the runner on the base in front of another runner
     */
    void Push(Marker* pMarker);

private:
    int unk14;                     // at 0x14
    Marker* mpMarkers;             // at 0x18, array
    RPUtlVec3 mCorners[cBaseNum];  // at 0x1C
    RPUtlVec3 mBasePos[cBaseNum];  // at 0x4C

public:
    RPBsbLytVsGame* mpLyt; // at 0x7C
};

//! @}

#endif
