#ifndef RP_SPORTS_BSB_FIELD_H
#define RP_SPORTS_BSB_FIELD_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPBsbScene/RPBsbKCol.h>
#include <Pack/RPUtility/RPUtlModelDebug.h>
#include <Pack/RPUtility/RPUtlVec.h>

//! @addtogroup rp_bsb
//! @{

// Forward declarations
class RPBsbSoundActor;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.


/**
 * @brief Stadium
 */
class RPBsbField : public RPBsbKCol, public RPUtlModelDebug {
public:
    RPBsbField();
    virtual ~RPBsbField(); // at 0x8

    virtual BOOL Check(Result* pResult, const nw4r::math::VEC3* pPos,
                       f32 radius); // at 0xC
    virtual void Create();          // at 0x10

    virtual void LoadResource(); // at 0x20
    virtual void Reset();        // at 0x24
    virtual void Calc();         // at 0x28
    virtual void CalcView();     // at 0x2C
    virtual void Draw();         // at 0x30

    /**
     * @brief Gets where the batter stands
     */
    nw4r::math::VEC3 GetBatterPos(int team) const;

public:
    nw4r::math::VEC3 mScale;       // at 0x10
    nw4r::math::MTX34 mMtx;        // at 0x1C
    RPBsbSoundActor* mpSound;      // at 0x4C
    void* unk50;                   // at 0x50
    void* unk54;                   // at 0x54
    f32 unk58;                     // at 0x58
    bool unk5C;                    // at 0x5C
    int unk60;                     // at 0x60
    int unk64;                     // at 0x64
    int unk68;                     // at 0x68
    // TODO: The members below come in pairs (one per view?)
    int unk6C[2];                  // at 0x6C
    int unk74[2];                  // at 0x74
    int unk7C[2];                  // at 0x7C
};

//! @}

#endif
