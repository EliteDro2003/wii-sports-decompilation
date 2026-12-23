#ifndef RP_SPORTS_BSB_SEQUENCE_BASE_H
#define RP_SPORTS_BSB_SEQUENCE_BASE_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPBsbScene/RPBsbJudge.h>
#include <Pack/RPUtility/RPUtlBaseSequence.h>
#include <Pack/RPUtility/RPUtlObject.h>
#include <Pack/RPUtility/RPUtlVec.h>

#include <nw4r/math.h>

//! @addtogroup rp_bsb
//! @{

// Forward declarations
class RPBsbAvatar;
class RPBsbBall;
class RPBsbBatter;
class RPBsbCamera;
class RPBsbConfig;
class RPBsbCtrl;
class RPBsbFeet2D;
class RPBsbField;
class RPBsbGameText2D;
class RPBsbLytGuide;
class RPBsbLytPitchGuide;
class RPBsbPitcher;
class RPBsbRemote;
class RPBsbSoundActor;
class RPBsbSpeed2D;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Base class of the game sequences (match and training modes)
 * @details The states are pairs of an enter and a calc function. Derived
 * classes add their own from 0x144.
 */
class RPBsbSequenceBase : public RPUtlBaseSequence {
public:
    typedef RPUtlSequenceState<RPBsbSequenceBase> State;

    enum { cViewNum = 2, cTeamNum = 2, cBatterNum = 4 };

public:
    RPBsbSequenceBase();
    virtual ~RPBsbSequenceBase(); // at 0x8

    virtual void Configure(RPBsbConfig* pConfig); // at 0x18
    virtual void LoadResource();                  // at 0x1C
    virtual void Reset();                         // at 0x20
    /**
     * @brief Updates the game
     *
     * @return Whether the game is over
     */
    virtual BOOL Update(f32 step); // at 0x24
    virtual void CalcView();      // at 0x28
    virtual void SysDraw();       // at 0x2C
    virtual void DrawBefore();    // at 0x30
    virtual void DrawOpa();       // at 0x34
    virtual void DrawXlu();       // at 0x38
    virtual void DrawShadow();    // at 0x3C
    virtual void Draw2D();        // at 0x40
    virtual void DrawSubView();   // at 0x44
    virtual void Exit();          // at 0x48

    virtual u32 GetPhysicalScore() { // at 0x4C
        return 0;
    }
    virtual void StoreResult() {}    // at 0x50
    virtual void VF_0x54() {}        // at 0x54
    virtual BOOL VF_0x58() {         // at 0x58
        return FALSE;
    }

    // NOTE: Name is a guess (RPBsbJudge).
    RPBsbConfig* GetConfig() const {
        return mpConfig;
    }
    // NOTE: Name is a guess (RPBsbJudgeSequence).
    RPBsbJudge* GetJudge() const {
        return mpJudge;
    }

    // Introduction of the player
    virtual void EnterIntro(); // at 0x5C
    virtual void CalcIntro();  // at 0x60
    // Pictures that explain how to bat, for new players
    virtual void EnterGuide(); // at 0x64
    virtual void CalcGuide();  // at 0x68
    // Start caption
    virtual void EnterReady(); // at 0x6C
    virtual void CalcReady();  // at 0x70
    virtual void EnterMain();  // at 0x74
    virtual void CalcMain();   // at 0x78
    virtual void EnterFinish(); // at 0x7C
    virtual void CalcFinish();  // at 0x80
    // Update returns whether this is the current state
    virtual void EnterEnd(); // at 0x84
    virtual void CalcEnd();  // at 0x88

    /**
     * @brief Moves the ball, the batter and the pitcher, then judges the play
     */
    virtual void CalcPlay(f32 step); // at 0x8C
    /**
     * @brief Tells the judge which objects are in play
     */
    virtual void SetJudgeInput(RPBsbJudge::Input* pInput); // at 0x90

    void SetOwner(void* pOwner) {
        mpOwner = pOwner;
    }

    f32 GetReadyTime();

    bool IsNoCpu();
    bool IsNeedGuide();
    bool IsNeedAdvice();

    void CreatePitcher();
    void StartPlay();
    void SetBatter(int no);

    /**
     * @brief Shows the speed when the pitch passes GetSpeedPos
     *
     * @param type Pitch type
     */
    void ShowSpeed(RPBsbSpeed2D* pSpeed, RPBsbBall* pBall, int type);
    /**
     * @brief Shows the distance once the ball has flown for a while
     */
    void ShowFeet(RPBsbFeet2D* pFeet, RPBsbBall* pBall);
    RPUtlVec3 GetSpeedPos();
    f32 GetFeetScale();

    void ResetBallTime(RPBsbBall* pBall);
    void CalcTime(f32 step);

    void SetPitcherPos(RPBsbAvatar* pPitcher);
    void SetBatterPos(RPBsbAvatar* pBatter);

    void CalcCtrls(f32 step);
    /**
     * @brief Moves the batter without a ball
     */
    void CalcBatter(f32 step);
    /**
     * @brief Moves a pitched ball together with the batter
     */
    void CalcPitchBall(RPBsbBall* pBall, f32 step);
    /**
     * @brief Moves a batted ball
     */
    void CalcHitBall(RPBsbBall* pBall, f32 step);
    void CalcBall(RPBsbBall* pBall, f32 step);

    /**
     * @brief Tests whether a ball is in foul territory
     *
     * @param landing Whether to use the test for a ball on the ground
     */
    BOOL IsFoul(RPBsbBall* pBall, BOOL landing);
    bool IsBelowGround(const nw4r::math::VEC3& rPos);

    void StartSound(u32 id);
    void StartOutSound(int num);
    /**
     * @brief Plays the sounds of a home run
     *
     * @param normal Whether the ball stayed in the stadium
     */
    void StartHomerunSound(BOOL normal);
    void StartStream(int type);
    void StopStream(int frames);
    void StartFanfare(u32 id);
    void StartSystemSe(u32 id);

    void StartTextHomerun0();
    void StartTextHomerun1();
    void StartTextPlayBall();
    void StartTextGameSet();
    /**
     * @brief Shows the win, lose or tie text
     *
     * @param view View of the player
     * @param result 1 = win, 0 = tie, -1 = lose
     */
    void StartTextResult(int view, int result, bool sound);

protected:
    State mIntroState;                // at 0x2C
    State mGuideState;                // at 0x4C
    State mReadyState;                // at 0x6C
    State mMainState;                 // at 0x8C
    State mFinishState;               // at 0xAC
    State mEndState;                  // at 0xCC

    // Nested after the states, because the vtables come out in this order

public:
    /**
     * @brief Tells the player whether a swing was too early or too late
     */
    class SwingAdvice : public RPUtlObject {
    public:
        SwingAdvice()
            : mStep(cStep_None),
              mTimer(0.0f),
              mpJudge(NULL),
              mpBatter(NULL),
              mpBall(NULL),
              mpCtrl(NULL),
              mpGameText(NULL),
              mTextId(3) {}
        virtual ~SwingAdvice(); // at 0x8

        virtual void VF_0x14(); // at 0x14
        virtual BOOL VF_0x18(); // at 0x18

        /**
         * @brief Watches the next pitch
         *
         * @param pCtrl Controller of the pitcher
         */
        void Start(RPBsbBatter* pBatter, RPBsbBall* pBall, RPBsbCtrl* pCtrl);
        void Stop();

    private:
        /**
         * @brief Tests whether the ball goes into the field
         */
        BOOL IsInField() const;

    private:
        enum EStep {
            cStep_None,
            cStep_Pitch, // Waiting for the swing or the end of the pitch
            cStep_Early, // Swing before the ball arrived
            cStep_Late,  // Swing after the ball passed
            cStep_Text,  // Showing the advice after a delay
            cStep_Wait,  // Waiting for the text to close
            cStep_End,
        };

    private:
        int mStep;      // at 0x14
        f32 mTimer;     // at 0x18, frames until the text

    public:
        RPBsbJudge* mpJudge; // at 0x1C

    private:
        RPBsbBatter* mpBatter; // at 0x20
        RPBsbBall* mpBall;     // at 0x24
        RPBsbCtrl* mpCtrl;     // at 0x28

    public:
        RPBsbField* mpField;         // at 0x2C
        RPBsbGameText2D* mpGameText; // at 0x30

    private:
        int mTextId; // at 0x34
    };

    /**
     * @brief Shows the pictures that explain how to bat
     */
    class Guide2D : public RPUtlObject {
    public:
        Guide2D();
        virtual ~Guide2D(); // at 0x8

        virtual void VF_0xC();  // at 0xC
        virtual void VF_0x10(); // at 0x10
        virtual void VF_0x14(); // at 0x14
        virtual BOOL VF_0x18(); // at 0x18
        virtual BOOL VF_0x1C(); // at 0x1C
        virtual void VF_0x24(); // at 0x24

        /**
         * @brief Shows one or two pages
         *
         * @param page First page
         * @param nextPage Second page, or -1
         */
        void Start(int page, int nextPage);
        void Skip();

        bool IsEnd() const {
            return mStep == cStep_End;
        }

    private:
        enum EStep {
            cStep_Start,
            cStep_Play,
            cStep_Wait,
            cStep_StartNext,
            cStep_WaitNext,
            cStep_Skip,
            cStep_End,
        };

        void StartPage(int page);
        void StopBgm();

    private:
        RPBsbLytGuide* mpLyt; // at 0x14
        int mStep;            // at 0x18
        int mPage;            // at 0x1C
        int mNextPage;        // at 0x20
        int mCurrentPage;     // at 0x24
        bool mIsBgm;          // at 0x28
        f32 mTimer;           // at 0x2C
        f32 mLength;          // at 0x30, frames for all pages
    };

    /**
     * @brief Shows how to choose a pitch
     */
    class PitchGuide2D : public RPUtlObject {
    public:
        PitchGuide2D();
        virtual ~PitchGuide2D(); // at 0x8

        virtual void VF_0xC();  // at 0xC
        virtual void VF_0x10(); // at 0x10
        virtual void VF_0x14(); // at 0x14
        virtual BOOL VF_0x18(); // at 0x18
        virtual BOOL VF_0x1C(); // at 0x1C
        virtual void VF_0x24(); // at 0x24

        void Show();
        void Hide();

    private:
        enum EStep {
            cStep_None,
            cStep_StartIn,
            cStep_Shown,
            cStep_StartOut,
            cStep_Out,
        };

    private:
        RPBsbLytPitchGuide* mpLyt; // at 0x14
        int mStep;                 // at 0x18
        int unk1C;                 // at 0x1C
    };

protected:
    SwingAdvice* mpAdvice;       // at 0xEC
    f32 mFrameStep;                   // at 0xF0, frames per update
    f32 mBallTime;                    // at 0xF4
    f32 mTimer;                       // at 0xF8
    int mStep;                        // at 0xFC, step in the current state
    RPBsbConfig* mpConfig;            // at 0x100
    RPBsbGameText2D* mpGameText;      // at 0x104
    RPBsbCamera* mpCameras[cViewNum]; // at 0x108
    RPBsbRemote* mpRemotes[cTeamNum]; // at 0x110
    RPBsbJudge* mpJudge;              // at 0x118
    RPBsbPitcher* mpPitcher;          // at 0x11C
    RPBsbBatter* mpBatter;            // at 0x120, batter in play
    RPBsbBatter* mpBatters;           // at 0x124, array
    RPBsbBall* mpBall;                // at 0x128
    RPBsbCtrl* mpCtrls[cTeamNum];     // at 0x12C
    RPBsbSoundActor* mpSound;         // at 0x134
    Guide2D* mpGuide;            // at 0x138
    PitchGuide2D* mpPitchGuide;  // at 0x13C
    void* mpOwner;                    // at 0x140
};

//! @}

#endif
