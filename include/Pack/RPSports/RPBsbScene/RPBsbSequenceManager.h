#ifndef RP_SPORTS_BSB_SEQUENCE_MANAGER_H
#define RP_SPORTS_BSB_SEQUENCE_MANAGER_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlBaseSequence.h>
#include <Pack/RPUtility/RPUtlObject.h>

//! @addtogroup rp_bsb
//! @{

// Forward declarations
class RPBsbConfig;
class RPBsbField;
class RPBsbRemote;
class RPBsbSequenceBase;
class RPUtlDohGraphSun;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Runs the game and owns the stadium, the remotes and the sun
 * @details RPBsbMain owns it. Setup creates the sequence for the type of the
 * game (match or one of the three trainings). This class updates it in each
 * frame and calls its draw functions in the passes of the renderer. When a
 * training is over, it passes the result on. A match does this by itself.
 */
class RPBsbSequenceManager : public RPUtlBaseSequence, public RPUtlObject {
public:
    RPBsbSequenceManager();
    virtual ~RPBsbSequenceManager(); // at 0x8

    virtual void CalcInit(); // at 0x14

    virtual void VF_0xC() {} // at 0x40
    virtual void VF_0x10();  // at 0x44
    virtual void VF_0x14();  // at 0x48
    virtual BOOL VF_0x18();  // at 0x4C
    virtual BOOL VF_0x1C();  // at 0x50
    virtual BOOL VF_0x20();  // at 0x54
    virtual void VF_0x24();  // at 0x58

    virtual void EnterMain(); // at 0x5C
    virtual void CalcMain();  // at 0x60
    virtual void EnterEnd();  // at 0x64
    virtual void CalcEnd();   // at 0x68

    void Setup(RPBsbConfig* pConfig);

private:
    typedef RPUtlSequenceState<RPBsbSequenceManager> State;

    enum { cRemoteNum = 2 };

    State mMainState;              // at 0x40, until the game is over
    State mEndState;               // at 0x60, until the scene changes
    f32 mStep;                     // at 0x80, frames per update, always 1
    RPBsbRemote* mpRemotes;        // at 0x84, array
    RPBsbSequenceBase* mpSequence; // at 0x88
    RPBsbField* mpField;           // at 0x8C
    RPUtlDohGraphSun* mpSun;       // at 0x90
};

//! @}

#endif
