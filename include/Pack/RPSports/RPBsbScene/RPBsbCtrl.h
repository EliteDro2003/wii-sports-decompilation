#ifndef RP_SPORTS_BSB_CTRL_H
#define RP_SPORTS_BSB_CTRL_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlVec.h>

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
    /**
     * @brief Called with the acceleration that starts the swing
     */
    virtual void VF_0x28(const RPUtlVec3& rAcc) = 0; // at 0x28
    virtual RPUtlVec3 VF_0x2C(int idx) = 0; // at 0x2C, an acceleration
    virtual RPUtlVec3 VF_0x30(f32 time) = 0; // at 0x30, an acceleration
    virtual f32 VF_0x34(f32 time) = 0;    // at 0x34
    /**
     * @brief Gets the power of the swing, from 0 to 1
     */
    virtual f32 GetPower() = 0;    // at 0x38
    virtual f32 VF_0x3C() = 0;     // at 0x3C
    virtual f32 VF_0x40(f32) = 0;  // at 0x40
    virtual f32 VF_0x44(f32, f32) = 0; // at 0x44
    virtual f32 VF_0x48() = 0;     // at 0x48
    /**
     * @brief Gets how much the pitcher sweats, from 0 to 1
     */
    virtual f32 GetSweat() = 0; // at 0x4C
    virtual void VF_0x50(); // at 0x50, the arguments are not known yet
    virtual bool VF_0x54() = 0;             // at 0x54
    virtual void StartRumble(int time) = 0; // at 0x58
    // TODO: The virtual functions from 0x5C on are not declared yet.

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
    bool mIsMistake;          // at 0x3D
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
    virtual void VF_0x28(const RPUtlVec3& rAcc); // at 0x28
    virtual RPUtlVec3 VF_0x2C(int idx);    // at 0x2C
    virtual RPUtlVec3 VF_0x30(f32 time);   // at 0x30
    virtual f32 VF_0x34(f32 time);         // at 0x34
    virtual f32 GetPower();                // at 0x38
    virtual f32 VF_0x3C();                 // at 0x3C
    virtual f32 VF_0x40(f32);              // at 0x40
    virtual f32 VF_0x44(f32, f32);         // at 0x44
    virtual f32 VF_0x48();                 // at 0x48
    virtual f32 GetSweat();                // at 0x4C
    virtual bool VF_0x54();                // at 0x54
    virtual void StartRumble(int time);    // at 0x58

private:
    char UNK_0x3E[0x4C - 0x3E];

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
    virtual void VF_0x28(const RPUtlVec3& rAcc); // at 0x28
    virtual RPUtlVec3 VF_0x2C(int idx);    // at 0x2C
    virtual RPUtlVec3 VF_0x30(f32 time);   // at 0x30
    virtual f32 VF_0x34(f32 time);         // at 0x34
    virtual f32 GetPower();                // at 0x38
    virtual f32 VF_0x3C();                 // at 0x3C
    virtual f32 VF_0x40(f32);              // at 0x40
    virtual f32 VF_0x44(f32, f32);         // at 0x44
    virtual f32 VF_0x48();                 // at 0x48
    virtual f32 GetSweat();                // at 0x4C
    virtual bool VF_0x54();                // at 0x54
    virtual void StartRumble(int time);    // at 0x58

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
    char UNK_0x3E[0x44 - 0x3E];

public:
    RPBsbJudge* mpJudge; // at 0x44

private:
    char UNK_0x48[0x88 - 0x48];
};

//! @}

#endif
