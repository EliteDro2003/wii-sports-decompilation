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
 * @details RPBsbSequenceManager creates one of the derived classes and calls
 * it. The sequence owns the players, the ball, the judge, the cameras and the
 * layouts, and decides what happens next.
 *
 * Each state is a pair of an enter and a calc function. The base class has the
 * states from the introduction to the end. The derived classes add their own
 * for the pitch and what follows it, from 0x144.
 */
class RPBsbSequenceBase : public RPUtlBaseSequence {
public:
    typedef RPUtlSequenceState<RPBsbSequenceBase> State;

    //! There is one batter for each player who can take part in a training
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
    virtual void CalcView();       // at 0x28
    virtual void SysDraw();        // at 0x2C
    virtual void DrawBefore();     // at 0x30
    virtual void DrawOpa();        // at 0x34
    virtual void DrawXlu();        // at 0x38
    virtual void DrawShadow();     // at 0x3C
    virtual void Draw2D();         // at 0x40
    virtual void DrawSubView();    // at 0x44
    virtual void Exit();           // at 0x48

    /**
     * @brief Gets the score for the fitness test
     */
    virtual u32 GetPhysicalScore() { // at 0x4C
        return 0;
    }
    /**
     * @brief Gives the score of a training to RPSportsPlayerMgr
     */
    virtual void StoreResult() {} // at 0x50
    /**
     * @brief Called by the judge in the frame in which a runner scores
     */
    virtual void OnRunScored() {} // at 0x54
    // Never called, purpose unknown
    virtual BOOL VF_0x58() { // at 0x58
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

    // Introduction of the player, only in a training
    virtual void EnterIntro(); // at 0x5C
    virtual void CalcIntro();  // at 0x60
    // Pictures that explain how to bat, for new players
    virtual void EnterGuide(); // at 0x64
    virtual void CalcGuide();  // at 0x68
    // Start caption
    virtual void EnterReady(); // at 0x6C
    virtual void CalcReady();  // at 0x70
    // Starts the first ball, only in a training
    virtual void EnterMain(); // at 0x74
    virtual void CalcMain();  // at 0x78
    // Finish caption, only in a training
    virtual void EnterFinish(); // at 0x7C
    virtual void CalcFinish();  // at 0x80
    // Update returns whether this is the current state
    virtual void EnterEnd(); // at 0x84
    virtual void CalcEnd();  // at 0x88

    virtual void CalcPlay(f32 step); // at 0x8C
    virtual void SetJudgeInput(RPBsbJudge::Input* pInput); // at 0x90

    /**
     * @brief Sets the scene, which the match uses for its fades
     */
    void SetOwner(void* pOwner) {
        mpOwner = pOwner;
    }

    f32 GetScoreTextY();

    bool IsNoCpu();
    bool IsNeedGuide();
    bool IsNeedAdvice();

    void CreatePitcher();
    void StartPlay();
    void SetBatter(int no);

    void ShowSpeed(RPBsbSpeed2D* pSpeed, RPBsbBall* pBall, int type);
    void ShowFeet(RPBsbFeet2D* pFeet, RPBsbBall* pBall);
    RPUtlVec3 GetSpeedPos();
    f32 GetMeterScale();

    void ResetBallTime(RPBsbBall* pBall);
    void CalcTime(f32 step);

    void SetPitcherPos(RPBsbAvatar* pPitcher);
    void SetBatterPos(RPBsbAvatar* pBatter);

    void CalcCtrls(f32 step);
    void CalcBatter(f32 step);
    void CalcPitchBall(RPBsbBall* pBall, f32 step);
    void CalcHitBall(RPBsbBall* pBall, f32 step);
    void CalcBall(RPBsbBall* pBall, f32 step);

    BOOL IsFoul(RPBsbBall* pBall, BOOL landing);
    bool IsBelowGround(const nw4r::math::VEC3& rPos);

    void StartSound(u32 id);
    void StartHitSound(int num);
    void StartHomerunSound(BOOL isBig);
    void StartStream(int type);
    void StopStream(int frames);
    void StartFanfare(u32 id);
    void StartSystemSe(u32 id);

    void StartTextHomerun();
    void StartTextBigHomerun();
    void StartTextPlayBall();
    void StartTextGameSet();
    void StartTextResult(int view, int result, bool sound);

protected:
    State mIntroState;  // at 0x2C
    State mGuideState;  // at 0x4C
    State mReadyState;  // at 0x6C
    State mMainState;   // at 0x8C
    State mFinishState; // at 0xAC
    State mEndState;    // at 0xCC

    // MATCH: Nested after the states, the vtables come out in this order

public:
    /**
     * @brief Tells the player whether a swing was too early or too late
     * @details For players with a low level (IsNeedAdvice). Start is called for
     * each pitch. The advice comes when the batter misses the ball or hits it
     * backwards. There is no advice for a splitter.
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
              mTextId(3) {} // RPBsbGameText2D::EText_EarlyMiss
        virtual ~SwingAdvice(); // at 0x8

        virtual void OnReset();     // at 0x14
        virtual BOOL OnCalculate(); // at 0x18

        void Start(RPBsbBatter* pBatter, RPBsbBall* pBall, RPBsbCtrl* pCtrl);
        void Stop();

    private:
        BOOL IsHitForward() const;

    private:
        /**
         * @brief Values of mStep
         */
        enum EStep {
            cStep_None,
            cStep_Pitch, // Waiting for the swing or the end of the pitch
            cStep_Early, // The bat came around before the ball arrived
            cStep_Late,  // The bat came around late, or it has hit the ball
            cStep_Text,  // Showing the advice after a delay
            cStep_Wait,  // Waiting for the text to close
            cStep_End,
        };

    private:
        int mStep;  // at 0x14, EStep
        f32 mTimer; // at 0x18, frames until the text

    public:
        RPBsbJudge* mpJudge; // at 0x1C

    private:
        RPBsbBatter* mpBatter; // at 0x20
        RPBsbBall* mpBall;     // at 0x24
        RPBsbCtrl* mpCtrl;     // at 0x28, of the pitcher

    public:
        RPBsbField* mpField;         // at 0x2C
        RPBsbGameText2D* mpGameText; // at 0x30

    private:
        int mTextId; // at 0x34, RPBsbGameText2D::EText
    };

    /**
     * @brief Shows the pictures that explain how to bat and how to pitch
     * @details One or two pages of RPBsbLytGuide, each for a fixed time, with
     * their own music. It takes itself out of the object list at the end.
     */
    class Guide2D : public RPUtlObject {
    public:
        Guide2D();
        virtual ~Guide2D(); // at 0x8

        virtual void OnConfigure();    // at 0xC
        virtual void OnLoadResource(); // at 0x10
        virtual void OnReset();        // at 0x14
        virtual BOOL OnCalculate();    // at 0x18
        virtual BOOL OnUserDraw();     // at 0x1C
        virtual void OnExit();         // at 0x24

        void Start(int page, int nextPage);
        void Skip();

        bool IsEnd() const {
            return mStep == cStep_End;
        }

    private:
        /**
         * @brief Values of mStep
         */
        enum EStep {
            cStep_Start,
            cStep_Play,      // First page, before the music starts
            cStep_Wait,      // Waiting for the first page to close
            cStep_StartNext,
            cStep_WaitNext,  // Waiting for the second page to close
            cStep_Skip,      // Fading out after Skip
            cStep_End,
        };

        void StartPage(int page);
        void StopBgm();

    private:
        RPBsbLytGuide* mpLyt; // at 0x14
        int mStep;            // at 0x18, EStep
        int mPage;            // at 0x1C, RPBsbLytGuide::EPage, or -1
        int mNextPage;        // at 0x20, RPBsbLytGuide::EPage, or -1
        int mCurrentPage;     // at 0x24, set but never read
        bool mIsBgm;          // at 0x28, the music is playing
        f32 mTimer;           // at 0x2C, frames since Start
        f32 mLength;          // at 0x30, frames for all pages
    };

    /**
     * @brief Shows the picture "Swing to pitch."
     * @details For new players while the CPU bats (RPBsbSequenceVs).
     */
    class PitchGuide2D : public RPUtlObject {
    public:
        PitchGuide2D();
        virtual ~PitchGuide2D(); // at 0x8

        virtual void OnConfigure();    // at 0xC
        virtual void OnLoadResource(); // at 0x10
        virtual void OnReset();        // at 0x14
        virtual BOOL OnCalculate();    // at 0x18
        virtual BOOL OnUserDraw();     // at 0x1C
        virtual void OnExit();         // at 0x24

        void Show();
        void Hide();

    private:
        /**
         * @brief Values of mStep
         */
        enum EStep {
            cStep_None,
            cStep_StartIn,
            cStep_Shown,
            cStep_StartOut,
            cStep_Out, // Waiting for the layout to close
        };

    private:
        RPBsbLytPitchGuide* mpLyt; // at 0x14
        int mStep;                 // at 0x18, EStep
        int unk1C;                 // at 0x1C, set to -1, never read
    };

protected:
    SwingAdvice* mpAdvice;            // at 0xEC
    f32 mFrameStep;                   // at 0xF0, frames per update
    f32 mBallTime;                    // at 0xF4, counted but never used
    f32 mTimer;                       // at 0xF8, frames, for the current state
    int mStep;                        // at 0xFC, step in the current state
    RPBsbConfig* mpConfig;            // at 0x100
    RPBsbGameText2D* mpGameText;      // at 0x104
    RPBsbCamera* mpCameras[cViewNum]; // at 0x108
    RPBsbRemote* mpRemotes[cTeamNum]; // at 0x110, of the manager
    RPBsbJudge* mpJudge;              // at 0x118
    RPBsbPitcher* mpPitcher;          // at 0x11C
    RPBsbBatter* mpBatter;            // at 0x120, batter in play
    RPBsbBatter* mpBatters;           // at 0x124, array, training only
    RPBsbBall* mpBall;                // at 0x128
    RPBsbCtrl* mpCtrls[cTeamNum];     // at 0x12C, training: 1 is the pitcher
    RPBsbSoundActor* mpSound;         // at 0x134
    Guide2D* mpGuide;                 // at 0x138
    PitchGuide2D* mpPitchGuide;       // at 0x13C
    void* mpOwner;                    // at 0x140, the scene
};

//! @}

#endif
