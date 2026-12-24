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
        EType_Splitter,  //!< In a match it slows down on the way
        EType_Curveball, //!< Breaks to the left of a right-handed pitcher
        EType_Screwball, //!< Breaks to the other side

        EType_Max
    };

    //! Side of the home plate that the ball goes to, as the pitcher sees it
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

    // From 0 to 1 for a player. The CPU goes up to 1.4 in a match, and uses it
    // for the level (0 to 5) in the home run training.
    f32 speed;             // at 0x0
    int type;              // at 0x4, EType
    int course;            // at 0x8, ECourse
    u8 isBatterLeftHanded; // at 0xC, only for the home run training
    u8 isLeftHanded;       // at 0xD, the pitcher
    bool isSideThrow;      // at 0xE
    f32 curve;             // at 0x10, extra break in percent, 0 for a player
};

/**
 * @brief Decides how one team pitches and bats
 * @details The sequence owns two controllers, one per team. Each is a player
 * with a Wii Remote (RPBsbPlayerCtrl) or the CPU (RPBsbCpuCtrl). In the
 * training the second one is the CPU, which throws the balls.
 *
 * In a match, SetRole says who pitches. PreparePitch gets both controllers
 * ready for the next pitch, and Calc runs once per frame:
 * - The one that pitches chooses an RPBsbPitchParam, starts the motion of the
 *   pitcher and gives the ball the result of CreatePitch.
 * - The one that bats does not touch the batter. RPBsbBatter asks it for the
 *   start of the swing, the power and the height error. The fielders ask for
 *   their speed and their chance of an error.
 */
class RPBsbCtrl {
public:
    /**
     * @brief First values of mState, for both kinds of controllers
     */
    enum EState {
        EState_Idle,
        EState_Ready, //!< A pitch can start

        EState_Max
    };

public:
    RPBsbCtrl()
        : mpConfig(NULL),
          mpPitcher(NULL),
          mpBatter(NULL),
          mpRival(NULL),
          mpBall(NULL),
          mState(EState_Idle),
          unk30(0),
          mTeam(0),
          mIsPitch(0),
          mIsPitchStarted(false),
          mIsMistake(false),
          mTimer(0.0f) {}

    virtual ~RPBsbCtrl();   // at 0x8
    virtual void Reset();   // at 0xC

    /**
     * @brief Updates the controller. Only a match calls it.
     */
    virtual void Calc(f32 step) = 0; // at 0x10
    /**
     * @brief Called in each frame of the guide, but empty in both controllers
     */
    virtual void CalcPitch(f32 step) = 0; // at 0x14
    virtual void VF_0x18() {} // at 0x18, never called, purpose unknown
    virtual BOOL IsCpu() = 0; // at 0x1C
    virtual void PreparePitch(); // at 0x20
    /**
     * @brief Gets ready for a pitch during the guide
     * @details Only a player reacts to it. The CPU does not pitch in the guide.
     */
    virtual void StartGuidePitch() = 0; // at 0x24
    /**
     * @brief Tells the controller that the batter starts to swing
     *
     * @param rLimit The swing is over when Z of the acceleration is below Z of
     * this
     */
    virtual void StartSwing(const RPUtlVec3& rLimit) = 0; // at 0x28
    /**
     * @brief Gets the acceleration of a sample
     *
     * @param age How many samples ago (0 = newest)
     */
    virtual RPUtlVec3 GetAcc(int age) = 0; // at 0x2C
    /**
     * @brief Gets the acceleration at a time within the frame
     *
     * @param time From 0 (oldest sample of the frame) to 1 (newest)
     */
    virtual RPUtlVec3 GetAccAt(f32 time) = 0; // at 0x30
    /**
     * @brief Gets when the swing starts within this frame
     *
     * @param limit Acceleration (Z) that starts a swing
     * @return Time from 0 to 1, or 99.9 for no swing
     */
    virtual f32 GetSwingStart(f32 limit) = 0; // at 0x34
    /**
     * @brief Gets the power of the swing
     *
     * @return From 0 to 1 for a player, from 0.4 to 1.2 for the CPU
     */
    virtual f32 GetPower() = 0;       // at 0x38
    virtual f32 GetAverageAccY() = 0; // at 0x3C, never called
    /**
     * @brief Gets how far the bat passes above (positive) or below the ball
     *
     * @param offset Z minus X of the ball at the bat. It is 0 for a ball over
     * the middle of the home plate.
     */
    virtual f32 GetHeightError(f32 offset) = 0; // at 0x40
    /**
     * @brief Gets the basic chance that a fielder drops the ball, from 0 to 1
     *
     * @param speed Speed of the ball, from 0 to 1
     * @param dist How far the fielder reaches for the ball, from 0 to 1
     */
    virtual f32 GetErrorChance(f32 speed, f32 dist) = 0; // at 0x44
    /**
     * @brief Gets the speed of the fielders, 1 is normal
     */
    virtual f32 GetFielderSpeed() = 0; // at 0x48
    /**
     * @brief Gets how much the pitcher sweats, from 0 to 1
     */
    virtual f32 GetSweat() = 0; // at 0x4C
    virtual RPBsbPitch CreatePitch(const RPBsbPitchParam& rParam); // at 0x50
    /**
     * @brief Tests whether the acceleration can be used (guess)
     * @details TRUE in both controllers. Without it, a player cannot swing or
     * pitch, and the batter uses a fixed acceleration.
     */
    virtual bool IsAccEnabled() = 0;        // at 0x54
    virtual void StartRumble(int time) = 0; // at 0x58
    /**
     * @brief Turns the pitch into a bad one from time to time
     */
    virtual BOOL TryMistake(RPBsbPitchParam* pParam) = 0; // at 0x5C

    void SetPitcher(RPBsbPitcher* pPitcher);
    /**
     * @param isPitch Whether the team is in the field
     */
    void SetRole(int isPitch);

public:
    RPBsbConfig* mpConfig;   // at 0x4
    RPBsbPitcher* mpPitcher; // at 0x8, pitcher of this team
    RPBsbBatter* mpBatter;   // at 0xC, only set in a match
    RPBsbPitcher* mpRival;   // at 0x10, pitcher that the batter faces
    RPBsbBall* mpBall;       // at 0x14, set before each pitch
    RPBsbPitchParam mPitch;  // at 0x18, last pitch, or the one to throw next
    int mState;              // at 0x2C, EState or a value of the derived class
    int unk30;               // at 0x30, set by StartGuidePitch, never read
    int mTeam;               // at 0x34
    int mIsPitch;            // at 0x38, whether the team is in the field
    bool mIsPitchStarted;    // at 0x3C, the pitcher has started the motion
    bool mIsMistake;         // at 0x3D, the pitcher looks shocked by the pitch
    f32 mTimer;              // at 0x40, in frames
};

/**
 * @brief Player with a Wii Remote
 * @details A fast motion of the remote starts the pitch, and its power gives
 * the speed. The remote also gives the start and the power of a swing, but not
 * the height of the bat, which is mostly random (GetHeightError).
 */
class RPBsbPlayerCtrl : public RPBsbCtrl {
private:
    enum {
        //! Measures the throw, then gives the ball its velocity
        EState_Throw = EState_Max
    };

public:
    RPBsbPlayerCtrl(RPBsbRemote* pRemote);
    virtual ~RPBsbPlayerCtrl();       // at 0x8
    virtual void Calc(f32 step);      // at 0x10
    virtual void CalcPitch(f32 step); // at 0x14
    virtual BOOL IsCpu() {            // at 0x1C
        return FALSE;
    }
    virtual void StartGuidePitch();                      // at 0x24
    virtual void StartSwing(const RPUtlVec3& rLimit);    // at 0x28
    virtual RPUtlVec3 GetAcc(int age);                   // at 0x2C
    virtual RPUtlVec3 GetAccAt(f32 time);                // at 0x30
    virtual f32 GetSwingStart(f32 limit);                // at 0x34
    virtual f32 GetPower();                              // at 0x38
    virtual f32 GetAverageAccY();                        // at 0x3C
    virtual f32 GetHeightError(f32 offset);              // at 0x40
    virtual f32 GetErrorChance(f32 speed, f32 dist);     // at 0x44
    virtual f32 GetFielderSpeed();                       // at 0x48
    virtual f32 GetSweat() {                             // at 0x4C
        return 0.0f;
    }
    virtual bool IsAccEnabled();                      // at 0x54
    virtual void StartRumble(int time);               // at 0x58
    virtual BOOL TryMistake(RPBsbPitchParam* pParam); // at 0x5C

    virtual int SelectPitch(); // at 0x60

private:
    void CalcPitchSpeed(RPBsbPitchParam* pParam) DECOMP_DONT_INLINE;

private:
    RPBsbRemote* mpRemote; // at 0x44
    int unk48;             // at 0x48, set to 0, never read

public:
    bool mIsPro; // at 0x4C, only set in a match, never read
};

/**
 * @brief Computer player
 * @details In a match everything depends on RPBsbConfig::mSkill and on chance:
 * - Pitching: it draws a type, a speed and a course. After many pitches it gets
 *   tired and throws easy balls (GetTiredness).
 * - Batting: it decides on a swing when the ball leaves the pitcher's hand
 *   (CalcBatting). It counts the pitches of the player and guesses the next
 *   one. A right guess gives a better chance for a good swing. Each swing costs
 *   concentration.
 * - It plays worse on purpose when it leads by two runs or more (GetLead).
 *
 * In the training it only throws the balls, with the SelectPitch functions.
 */
class RPBsbCpuCtrl : public RPBsbCtrl {
private:
    /**
     * @brief States of the batting, after EState_Ready
     */
    enum {
        EState_Decided = EState_Max, //!< It will swing, lasts one frame
        EState_SwingWait,            //!< Waits until mTimer ends
        EState_SwingEnd,             //!< The frame after the swing has started
    };

public:
    RPBsbCpuCtrl();
    virtual ~RPBsbCpuCtrl();          // at 0x8
    virtual void Reset();             // at 0xC
    virtual void Calc(f32 step);      // at 0x10
    virtual void CalcPitch(f32 step); // at 0x14
    virtual void VF_0x18();           // at 0x18
    virtual BOOL IsCpu() {            // at 0x1C
        return TRUE;
    }
    virtual void PreparePitch();                      // at 0x20
    virtual void StartGuidePitch();                   // at 0x24
    virtual void StartSwing(const RPUtlVec3& rLimit); // at 0x28
    virtual RPUtlVec3 GetAcc(int age);                // at 0x2C
    virtual RPUtlVec3 GetAccAt(f32 time);             // at 0x30
    virtual f32 GetSwingStart(f32 limit);             // at 0x34
    virtual f32 GetPower();                           // at 0x38
    virtual f32 GetAverageAccY();                     // at 0x3C
    virtual f32 GetHeightError(f32 offset);           // at 0x40
    virtual f32 GetErrorChance(f32 speed, f32 dist);  // at 0x44
    virtual f32 GetFielderSpeed();                    // at 0x48
    virtual f32 GetSweat();                           // at 0x4C
    virtual bool IsAccEnabled();                      // at 0x54
    virtual void StartRumble(int time);               // at 0x58
    virtual BOOL TryMistake(RPBsbPitchParam* pParam); // at 0x5C

    void SelectPitchHomerun(u8 isLeftHanded, int level);
    void SelectPitchRenzoku(f32 progress);
    void SelectPitchUchiwake();

public:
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
    f32 GetSkill() const;
    f32 GetConcentration() const;
    f32 GetTiredness() const;
    int GetLead() const;

    void CalcPitching(f32 step);
    void CalcBatting(f32 step);

    int ChooseCount(int first, int num);
    RPBsbPitchParam PredictPitch();
    void CountPitch(const RPBsbPitchParam& rParam);
    BOOL IsInsideBreakingPitch();
    void CalcHeightError(BOOL isMiss);
    BOOL PredictStrike();
    BOOL IsTake(BOOL isStrike, const RPBsbPitchParam& rParam);

    void ChooseCourse(RPBsbPitchParam* pParam);
    void ChooseType(RPBsbPitchParam* pParam);
    void ChooseSpeed(RPBsbPitchParam* pParam);
    void ChooseCurve(RPBsbPitchParam* pParam) DECOMP_DONT_INLINE;

    RPBsbPitch CreateHomerunPitch(const RPBsbPitchParam& rParam);
    RPBsbPitch CreateRenzokuPitch(const RPBsbPitchParam& rParam);
    RPBsbPitch CreateUchiwakePitch(const RPBsbPitchParam& rParam);

public:
    RPBsbJudge* mpJudge; // at 0x44, only set in a match

private:
    RPBsbBall* mpPredictBall; // at 0x48, copy that shows where the pitch goes
    int mCounts[ECount_Max];  // at 0x4C, pitches of the other team in this game
    int mPitchNum;            // at 0x74, pitches of this team in this game
    int mSwingNum;            // at 0x78, swings of this team in this game
    f32 mSwingStart;          // at 0x7C, result of GetSwingStart
    f32 unk80;                // at 0x80, set to 0, never read
    f32 mHeightError;         // at 0x84, random part of GetHeightError
};

//! @}

#endif
