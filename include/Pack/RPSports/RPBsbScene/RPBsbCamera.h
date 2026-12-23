#ifndef RP_SPORTS_BSB_CAMERA_H
#define RP_SPORTS_BSB_CAMERA_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlBaseSequence.h>
#include <Pack/RPUtility/RPUtlObject.h>
#include <nw4r/math.h>

//! @addtogroup rp_bsb
//! @{

// Forward declarations
class RPBsbBall;
class RPBsbBatter;
class RPBsbCameraData;
class RPBsbFielderManager;
class RPBsbSequenceVs;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.


/**
 * @brief Moves the camera of one view
 */
class RPBsbCamera : public RPUtlBaseSequence, public RPUtlObject {
public:
    RPBsbCamera(RPBsbCameraData* pData, const nw4r::math::VEC3& rPos, int view);
    virtual ~RPBsbCamera(); // at 0x8

    virtual void CalcInit(); // at 0x14

    virtual void VF_0xC();  // at 0x40
    virtual void VF_0x10(); // at 0x44
    virtual void VF_0x14(); // at 0x48
    virtual BOOL VF_0x18(); // at 0x4C
    virtual BOOL VF_0x20(); // at 0x50
    virtual void VF_0x24(); // at 0x54

    // TODO: The virtual functions from 0x58 on are pairs of state functions.
    // They are not named yet.

    void SetMode(int mode);
    /**
     * @brief Tests whether the view of the side change is over (guessed name)
     */
    BOOL IsChangeSideEnd() const;
    // NOTE: The two functions below ignore their arguments. What they do is not
    // known yet.
    void SetPath0(int view, BOOL unk);
    void SetPath1(int view, BOOL unk);
    void SetShadowEnable(bool enable);

public:
    char UNK_0x40[0x204 - 0x40];
    int mMode;                 // at 0x204
    char UNK_0x208[0x20D - 0x208];
    bool unk20D;               // at 0x20D
    bool unk20E;               // at 0x20E
    bool mIsNoCpu;             // at 0x20F
    char UNK_0x210[0x270 - 0x210];
    RPBsbBall* mpBall;         // at 0x270
    RPBsbBatter* mpBatter;     // at 0x274
    char UNK_0x278[0x27C - 0x278];
    RPBsbSequenceVs* mpSequence; // at 0x27C
    RPBsbFielderManager* mpFielderManager; // at 0x280
    char UNK_0x284[0x3B4 - 0x284];
};

//! @}

#endif
