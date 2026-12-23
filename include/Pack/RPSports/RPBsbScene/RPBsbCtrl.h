#ifndef RP_SPORTS_BSB_CTRL_H
#define RP_SPORTS_BSB_CTRL_H
#include <Pack/types_pack.h>

//! @addtogroup rp_bsb
//! @{

// Forward declarations
class RPBsbBall;
class RPBsbBatter;
class RPBsbConfig;
class RPBsbJudge;
class RPBsbPitcher;
class RPBsbRemote;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.


/**
 * @brief Base class of the controllers (player and CPU)
 */
class RPBsbCtrl {
public:
    virtual ~RPBsbCtrl() {}   // at 0x8
    virtual void Reset() = 0; // at 0xC

    virtual void Calc(f32 step) = 0;      // at 0x10
    virtual void CalcPitch(f32 step) = 0; // at 0x14
    virtual void VF_0x18() = 0;           // at 0x18
    virtual BOOL VF_0x1C() = 0;           // at 0x1C
    virtual void VF_0x20() = 0;           // at 0x20
    /**
     * @brief Throws a slow ball
     */
    virtual void StartGuidePitch() = 0;   // at 0x24
    // TODO: The virtual functions from 0x28 on are not named yet.

    void SetPitcher(RPBsbPitcher* pPitcher);
    /**
     * @param isPitch Whether the team is in the field
     */
    void SetRole(int isPitch);

public:
    RPBsbConfig* mpConfig;    // at 0x4
    RPBsbPitcher* mpPitcher;  // at 0x8
    RPBsbBatter* mpBatter;    // at 0xC
    RPBsbPitcher* mpRival;    // at 0x10, pitcher that the batter faces
    RPBsbBall* mpBall;        // at 0x14
    f32 unk18;                // at 0x18
    int unk1C;                // at 0x1C
    int unk20;                // at 0x20
    bool unk24;               // at 0x24
    bool mIsLeftHanded;       // at 0x25
    bool mIsSideThrow;        // at 0x26
    char UNK_0x27[0x2C - 0x27];
    int unk2C;                // at 0x2C
    char UNK_0x30[0x34 - 0x30];
    int mTeam;                // at 0x34
    int mIsPitch;             // at 0x38
    bool mIsReleased;         // at 0x3C
};

/**
 * @brief Player with a Wii Remote
 */
class RPBsbPlayerCtrl : public RPBsbCtrl {
public:
    RPBsbPlayerCtrl(RPBsbRemote* pRemote);
    virtual ~RPBsbPlayerCtrl();            // at 0x8
    virtual void Reset();                  // at 0xC
    virtual void Calc(f32 step);           // at 0x10
    virtual void CalcPitch(f32 step);      // at 0x14
    virtual void VF_0x18();                // at 0x18
    virtual BOOL VF_0x1C();                // at 0x1C
    virtual void VF_0x20();                // at 0x20
    virtual void StartGuidePitch();        // at 0x24

private:
    char UNK_0x3D[0x4C - 0x3D];

public:
    bool mIsPro; // at 0x4C
};

/**
 * @brief Computer player
 */
class RPBsbCpuCtrl : public RPBsbCtrl {
public:
    RPBsbCpuCtrl();
    virtual ~RPBsbCpuCtrl();               // at 0x8
    virtual void Reset();                  // at 0xC
    virtual void Calc(f32 step);           // at 0x10
    virtual void CalcPitch(f32 step);      // at 0x14
    virtual void VF_0x18();                // at 0x18
    virtual BOOL VF_0x1C();                // at 0x1C
    virtual void VF_0x20();                // at 0x20
    virtual void StartGuidePitch();        // at 0x24

    /**
     * @brief Chooses the next pitch of the training
     */
    void SelectPitch(u8 isLeftHanded, int level);
    /**
     * @brief Chooses the next pitch of the swing control training
     *
     * @param progress From 0 to 1
     */
    void SelectPitchRenzoku(f32 progress);
    /**
     * @brief Chooses the next pitch of the batting practice
     */
    void SelectPitchUchiwake();

private:
    char UNK_0x3D[0x44 - 0x3D];

public:
    RPBsbJudge* mpJudge; // at 0x44

private:
    char UNK_0x48[0x88 - 0x48];
};

//! @}

#endif
