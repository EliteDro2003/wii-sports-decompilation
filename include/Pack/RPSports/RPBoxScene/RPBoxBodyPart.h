#ifndef RP_SPORTS_BOX_BODY_PART_H
#define RP_SPORTS_BOX_BODY_PART_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPBoxScene/RPBoxStateMgr.h>

#include <nw4r/math.h>

//! @addtogroup rp_box
//! @{

// Forward declarations
class RPBoxBoxer;

// NOTE: No official symbols exist for these classes. They are in the unit of
// RPBoxBoxer. Every name is a guess, and most members are unknown.

/**
 * @brief Base of the parts of a boxer that can hit or be hit
 */
class RPBoxBodyPart {
protected:
    RPBoxBoxer* mpBoxer;         // at 0x0
    RPBoxStateMgr<int> unk4;     // at 0x4
    RPBoxStateMgr<int> unk24;    // at 0x24
    char unk44[0x144 - 0x44];

public:
    RPBoxBodyPart(RPBoxBoxer* pBoxer);
    virtual ~RPBoxBodyPart() {} // at 0x8
};

/**
 * @brief Arm
 */
class RPBoxArm : public RPBoxBodyPart {
public:
    //! Doing nothing in particular (guess)
    static const int ACTION_9 = 9;

private:
    int mSide; // at 0x148
    char unk14C[0x3E4 - 0x14C];

public:
    int unk3E4; // at 0x3E4, RPBoxDirector stores it when the arm hits

private:
    char unk3E8[0x4D4 - 0x3E8];
    int mAction; // at 0x4D4
    char unk4D8[0x68C - 0x4D8];

public:
    /**
     * @brief Gets the side of this arm, see gRPBoxSideSigns
     */
    int GetSide() const {
        return mSide;
    }
    int GetAction() const {
        return mAction;
    }
};

//! Direction of each side along the X axis
extern const s8 gRPBoxSideSigns[];

//! @}

#endif
