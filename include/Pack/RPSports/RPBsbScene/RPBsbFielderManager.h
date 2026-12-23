#ifndef RP_SPORTS_BSB_FIELDER_MANAGER_H
#define RP_SPORTS_BSB_FIELDER_MANAGER_H
#include <Pack/types_pack.h>

#include <nw4r/math.h>

//! @addtogroup rp_bsb
//! @{

// Forward declarations
class RPBsbBall;
class RPBsbField;
class RPBsbFielder;
class RPBsbJudge;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Team in the field
 */
class RPBsbFielderManager {
public:
    enum { cFielderNum = 9 };

public:
    RPBsbFielderManager();
    virtual ~RPBsbFielderManager(); // at 0x8

    virtual void Calc(f32 step); // at 0xC
    virtual void CalcView();     // at 0x10

    void Configure(RPBsbField* pField);
    void SetFielder(int team, int no, RPBsbFielder* pFielder);
    void Reset();
    void ResetFielders();
    void ResetPosition();
    void SetHomePos();
    void HideFielders();
    void PlaceFielders();
    void SetSide(int side);

    // NOTE: Name is a guess.
    bool IsAnyVF_0x50(int* pPosition);
    RPBsbFielder* GetFielder(int no) const;
    /**
     * @brief Finds the fielder with a position number
     */
    RPBsbFielder* FindFielder(int position) const;

public:
    int unk4;                             // at 0x4
    int mTeam;                            // at 0x8
    int unkC;                             // at 0xC
    f32 unk10;                            // at 0x10
    RPBsbBall* mpBall;                    // at 0x14
    RPBsbBall* unk18;                     // at 0x18
    RPBsbBall* unk1C;                     // at 0x1C
    RPBsbFielder* mpFielders[cFielderNum]; // at 0x20
    RPBsbField* mpField;                  // at 0x44
    RPBsbJudge* mpJudge;                  // at 0x48
    char UNK_0x4C[0xD0 - 0x4C];
    nw4r::math::VEC3 mCameraPos;          // at 0xD0
    char UNK_0xDC[0xE0 - 0xDC];
};

//! @}

#endif
