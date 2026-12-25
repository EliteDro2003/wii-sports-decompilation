#ifndef RP_SPORTS_BOW_DEBUG_RECORD_H
#define RP_SPORTS_BOW_DEBUG_RECORD_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>

//! @addtogroup rp_bow
//! @{

/**
 * @brief The ball's RPSportsUtlModelRigid, seen as plain values to copy
 */
struct BallPhysicsState {
    // total size: 0x118
    u8 pad_00[0x10];     // offset 0x0, size 0x10
    f32 modelValues[19]; // offset 0x10, size 0x4C, position to scale
    f32 field_5C;        // offset 0x5C, size 0x4, really the model pointer
    u32 unk_60;          // offset 0x60, size 0x4, first word of mParam
    f32 rigidValues[38]; // offset 0x64, size 0x98, mass to previous position
    u8 pad_FC[0x18];     // offset 0xFC, size 0x18
    u8 flag_114;         // offset 0x114, size 0x1
    u8 pad_115[3];       // offset 0x115, size 0x3
};

/**
 * @brief The ball just before one physics step, and what touched it then
 */
struct RPBowBallHistoryEntry {
    // total size: 0x118
    RPBowBallHistoryEntry();
    ~RPBowBallHistoryEntry();

    u32 unk_0;           // offset 0x0, size 0x4
    f32 rigidValues[38]; // offset 0x4, size 0x98, see BallPhysicsState
    f32 modelValues[19]; // offset 0x9C, size 0x4C, see BallPhysicsState
    u32 firstContact;    // offset 0xE8, size 0x4, index in pContacts
    u32 contactCount;    // offset 0xEC, size 0x4

    // Changes that the last pin near the ball caused
    nw4r::math::VEC3 posChange;      // offset 0xF0, size 0xC
    nw4r::math::VEC3 velocityChange; // offset 0xFC, size 0xC
    nw4r::math::VEC3 spinChange;     // offset 0x108, size 0xC
    u8 hasPinContact;                // offset 0x114, size 0x1, a pin was near
    u8 pad_115[3];                   // offset 0x115, size 0x3
};

/**
 * @brief One contact of the ball with something other than a pin
 * @details The same as RPSportsUtlModelRigidContact, and the lanes pass it to
 * the ball as one.
 *
 * MATCH: the copy of the first member must be an integer, so it is a union. A
 * float copies with a float register.
 */
struct RPBowBallContact {
    // total size: 0x20
    union {
        f32 restitution;     // offset 0x0, size 0x4
        u32 restitutionBits; // offset 0x0, size 0x4
    };
    f32 staticFriction;   // offset 0x4, size 0x4
    f32 kineticFriction;  // offset 0x8, size 0x4
    EGG::Vector3f normal; // offset 0xC, size 0xC
    f32 depth;            // offset 0x18, size 0x4
    // Spin around the normal that a step takes away
    f32 spinFriction;     // offset 0x1C, size 0x4
};

/**
 * @brief Something that the game did to the ball during a throw
 */
struct RPBowBallEvent {
    // total size: 0x20
    RPBowBallEvent();

    u32 entryIndex;        // offset 0x0, size 0x4, entry count at the event
    u8 type;               // offset 0x4, size 0x1, ERPBowBallEvent
    u8 pad_5[3];           // offset 0x5, size 0x3
    nw4r::math::VEC3 vec1; // offset 0x8, size 0xC
    nw4r::math::VEC3 vec2; // offset 0x14, size 0xC
};

/**
 * @brief Types of RPBowBallEvent
 */
enum ERPBowBallEvent {
    ERPBowBallEvent_Throw,        // vec1 = contact point, vec2 = push
    ERPBowBallEvent_SpinPush,     // vec1 = contact point, vec2 = push
    ERPBowBallEvent_SpinFlip,     // vec1 = new spin
    ERPBowBallEvent_StraightSpin, // vec1 = new spin
};

/**
 * @brief Debug recorder for the movement of the ball
 * @details Each lane owns one. It keeps the state of the ball for each physics
 * step, its contacts and the events of the throw. The lane allocates it with a
 * count of 0, so nothing is recorded in the released game.
 */
class RPBowDebugRecord {
public:
    // total size: 0x2C
    u32 unk00;                           // offset 0x0, size 0x4
    RPBowBallContact* pContacts;         // offset 0x4, size 0x4
    u32 maxCount;                        // offset 0x8, size 0x4, of pEntries
    RPBowBallHistoryEntry* pEntries;     // offset 0xC, size 0x4
    u32 currentIndex;                    // offset 0x10, size 0x4, next entry
    RPBowBallHistoryEntry* pActiveEntry; // offset 0x14, size 0x4, last entry
    u32 maxContacts;                     // offset 0x18, size 0x4
    u32 contactIndex;                    // offset 0x1C, size 0x4, next contact
    u32 maxEvents;                       // offset 0x20, size 0x4
    u32 eventIndex;                      // offset 0x24, size 0x4, next event
    RPBowBallEvent* pEvents;             // offset 0x28, size 0x4

    void allocate(u32 count);
    void reset();
    void recordState(BallPhysicsState* pSrc);
    void setPinContact(nw4r::math::VEC3* pPosChange,
                       nw4r::math::VEC3* pVelocityChange,
                       nw4r::math::VEC3* pSpinChange);
    void addContacts(RPBowBallContact* pSrcArr, int count);
    void addEvent(u8 type, nw4r::math::VEC3* pVec1, nw4r::math::VEC3* pVec2);
};

//! @}

#endif
