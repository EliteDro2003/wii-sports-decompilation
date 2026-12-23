#ifndef RP_SPORTS_BSB_CTRL_H
#define RP_SPORTS_BSB_CTRL_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPBsbScene/RPBsbBall.h>
#include <Pack/RPUtility/RPUtlVec.h>

//! @addtogroup rp_bsb
//! @{

// Forward declarations
class RPBsbBatter;
class RPBsbConfig;
class RPBsbJudge;
class RPBsbPitcher;
class RPBsbRemote;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Pitch that a player or the CPU chooses
 */
struct RPBsbPitchParam {
    //! Kinds of pitches. The player holds A, B or both to choose one.
    enum EType {
        EType_Fastball,
        EType_Splitter,
        EType_Curveball,
        EType_Screwball,

        EType_Max
    };

    enum ECourse {
        ECourse_Right,
        ECourse_Center,
        ECourse_Left,

        ECourse_Max
    };

    RPBsbPitchParam()
        : speed(0.0f),
          type(EType_Fastball),
          course(ECourse_Center),
          isBatterLeftHanded(false),
          isLeftHanded(false),
          isSideThrow(false),
          curve(0.0f) {}

    f32 speed;               // at 0x0, from 0 to 1
    int type;                // at 0x4
    int course;              // at 0x8
    u8 isBatterLeftHanded;   // at 0xC
    u8 isLeftHanded;         // at 0xD
    bool isSideThrow;        // at 0xE
    f32 curve;               // at 0x10, extra curve in percent
};

/**
 * @brief Base class of the controllers (player and CPU)
 */
class RPBsbCtrl {
public:
    RPBsbCtrl()
        : mpConfig(NULL),
          mpPitcher(NULL),
          mpBatter(NULL),
          mpRival(NULL),
          mpBall(NULL),
          mState(0),
          unk30(0),
          mTeam(0),
          mIsPitch(0),
          mIsReleased(false),
          mIsMistake(false),
          mTimer(0.0f) {}

    virtual ~RPBsbCtrl();   // at 0x8
    virtual void Reset();   // at 0xC

    virtual void Calc(f32 step) = 0;      // at 0x10
    virtual void CalcPitch(f32 step) = 0; // at 0x14
    virtual void VF_0x18() {}             // at 0x18
    virtual BOOL VF_0x1C() = 0;           // at 0x1C
    /**
     * @brief Gets ready for the next pitch
     */
    virtual void VF_0x20();               // at 0x20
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
    /**
     * @brief Gets the timing error of the swing
     *
     * @param offset Distance of the ball from the best place to hit it
     */
    virtual f32 VF_0x40(f32 offset) = 0; // at 0x40
    virtual f32 VF_0x44(f32, f32) = 0; // at 0x44
    virtual f32 VF_0x48() = 0;     // at 0x48
    /**
     * @brief Gets how much the pitcher sweats, from 0 to 1
     */
    virtual f32 GetSweat() = 0; // at 0x4C
    /**
     * @brief Calculates the velocity and the spin of a pitch
     */
    virtual RPBsbPitch CreatePitch(const RPBsbPitchParam& rParam); // at 0x50
    virtual bool VF_0x54() = 0;             // at 0x54
    virtual void StartRumble(int time) = 0; // at 0x58
    /**
     * @brief Turns the pitch into a bad one from time to time
     *
     * @return Whether the pitch changed
     */
    virtual BOOL TryMistake(RPBsbPitchParam* pParam) = 0; // at 0x5C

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
    RPBsbPitchParam mPitch;   // at 0x18
    int mState;               // at 0x2C
    int unk30;                // at 0x30
    int mTeam;                // at 0x34
    int mIsPitch;             // at 0x38
    bool mIsReleased;         // at 0x3C
    bool mIsMistake;          // at 0x3D
    f32 mTimer;               // at 0x40
};

/**
 * @brief Player with a Wii Remote
 */
class RPBsbPlayerCtrl : public RPBsbCtrl {
public:
    RPBsbPlayerCtrl(RPBsbRemote* pRemote);
    virtual ~RPBsbPlayerCtrl();            // at 0x8
    virtual void Calc(f32 step);           // at 0x10
    virtual void CalcPitch(f32 step);      // at 0x14
    virtual BOOL VF_0x1C() {               // at 0x1C
        return FALSE;
    }
    virtual void StartGuidePitch();        // at 0x24
    virtual void VF_0x28(const RPUtlVec3& rAcc); // at 0x28
    virtual RPUtlVec3 VF_0x2C(int idx);    // at 0x2C
    virtual RPUtlVec3 VF_0x30(f32 time);   // at 0x30
    virtual f32 VF_0x34(f32 time);         // at 0x34
    virtual f32 GetPower();                // at 0x38
    virtual f32 VF_0x3C();                 // at 0x3C
    virtual f32 VF_0x40(f32 offset);       // at 0x40
    virtual f32 VF_0x44(f32, f32);         // at 0x44
    virtual f32 VF_0x48();                 // at 0x48
    virtual f32 GetSweat() {               // at 0x4C
        return 0.0f;
    }
    virtual bool VF_0x54();                // at 0x54
    virtual void StartRumble(int time);    // at 0x58
    virtual BOOL TryMistake(RPBsbPitchParam* pParam); // at 0x5C

    /**
     * @brief Reads the buttons that choose the next pitch
     *
     * @return New course, or -1 when it stays the same
     */
    virtual int SelectPitch(); // at 0x60

private:
    /**
     * @brief Sets the speed of the pitch from the swing of the remote
     */
    void CalcPitchSpeed(RPBsbPitchParam* pParam) DECOMP_DONT_INLINE;

private:
    RPBsbRemote* mpRemote; // at 0x44
    int unk48;             // at 0x48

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
    virtual BOOL VF_0x1C() {               // at 0x1C
        return TRUE;
    }
    virtual void VF_0x20();                // at 0x20
    virtual void StartGuidePitch();        // at 0x24
    virtual void VF_0x28(const RPUtlVec3& rAcc); // at 0x28
    virtual RPUtlVec3 VF_0x2C(int idx);    // at 0x2C
    virtual RPUtlVec3 VF_0x30(f32 time);   // at 0x30
    virtual f32 VF_0x34(f32 time);         // at 0x34
    virtual f32 GetPower();                // at 0x38
    virtual f32 VF_0x3C();                 // at 0x3C
    virtual f32 VF_0x40(f32 offset);       // at 0x40
    virtual f32 VF_0x44(f32, f32);         // at 0x44
    virtual f32 VF_0x48();                 // at 0x48
    virtual f32 GetSweat();                // at 0x4C
    virtual bool VF_0x54();                // at 0x54
    virtual void StartRumble(int time);    // at 0x58
    virtual BOOL TryMistake(RPBsbPitchParam* pParam); // at 0x5C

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
    /**
     * @brief What the pitches of the other team are counted by
     */
    enum ECount {
        ECount_CourseLeft,
        ECount_CourseCenter,
        ECount_CourseRight,

        ECount_SpeedSlow,
        ECount_SpeedNormal,
        ECount_SpeedFast,

        ECount_Fastball,
        ECount_Splitter,
        ECount_Curveball,
        ECount_Screwball,

        ECount_Max
    };

private:
    /**
     * @brief Gets the skill of the CPU, from 0 to 1
     */
    f32 GetSkill() const;
    /**
     * @brief Gets how well the CPU still bats. It drops with every swing.
     */
    f32 GetConcentration() const;
    /**
     * @brief Gets how tired the pitcher is, from 0 to 1
     */
    f32 GetTiredness() const;
    /**
     * @brief Gets how many runs the team is ahead, from 0 to 4
     */
    int GetLead() const;

    void CalcPitching(f32 step);
    void CalcBatting(f32 step);

    int ChooseCount(int first, int num);
    /**
     * @brief Guesses the next pitch from the pitches so far
     */
    RPBsbPitchParam PredictPitch();
    void CountPitch(const RPBsbPitchParam& rParam);
    /**
     * @brief Tests whether the pitch curves out of reach of the batter
     */
    BOOL IsOutsidePitch();
    void CalcAim(BOOL isMiss);
    /**
     * @brief Tests whether the pitch will be a strike
     */
    BOOL PredictStrike();
    /**
     * @brief Decides whether to let the pitch pass
     */
    BOOL IsTake(BOOL isStrike, const RPBsbPitchParam& rParam);

    void ChooseCourse(RPBsbPitchParam* pParam);
    void ChooseType(RPBsbPitchParam* pParam);
    void ChooseSpeed(RPBsbPitchParam* pParam);
    void ChooseCurve(RPBsbPitchParam* pParam) DECOMP_DONT_INLINE;

    RPBsbPitch CreateGuidePitch(const RPBsbPitchParam& rParam);
    RPBsbPitch CreateRenzokuPitch(const RPBsbPitchParam& rParam);
    RPBsbPitch CreateUchiwakePitch(const RPBsbPitchParam& rParam);

public:
    RPBsbJudge* mpJudge; // at 0x44

private:
    RPBsbBall* mpPredictBall; // at 0x48, copy that shows where the pitch goes
    int mCounts[ECount_Max];  // at 0x4C
    int mPitchNum;            // at 0x74, pitches that this side threw
    int mSwingNum;            // at 0x78, pitches that this side faced
    f32 mSwingStart;          // at 0x7C, result of VF_0x34
    f32 unk80;                // at 0x80
    f32 mAim;                 // at 0x84, timing error of the next swing
};

//! @}

#endif
