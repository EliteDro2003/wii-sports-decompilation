#ifndef RP_SPORTS_BSB_SEQUENCE_VS_H
#define RP_SPORTS_BSB_SEQUENCE_VS_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPBsbScene/RPBsbSequenceBase.h>
#include <Pack/RPUtility/RPUtlObject.h>

#include <revolution/GX.h>

//! @addtogroup rp_bsb
//! @{

// Forward declarations
class RPBsbBatterManager;
class RPBsbFielder;
class RPBsbFielderManager;
class RPBsbJudgeSequence;
class RPBsbLytCommon;
class RPBsbLytGameResult;
class RPBsbLytPlayerInfo;
class RPBsbLytVsGame;
class RPBsbRunner2D;
class RPBsbRunnerManager;
class RPBsbSequenceVs;
class RPBsbVsScore2D;

// NOTE: Only the name of RPBsbSequenceVs is official (from the unit name). The
// rest are guesses.

/**
 * @brief Match against another team
 */
class RPBsbSequenceVs : public RPBsbSequenceBase {
public:
    typedef RPUtlSequenceState<RPBsbSequenceVs> VsState;

    enum { cPlayerNum = 9 };

public:
    RPBsbSequenceVs();
    virtual ~RPBsbSequenceVs(); // at 0x8

    virtual void CalcInit(); // at 0x14

    virtual void Configure(RPBsbConfig* pConfig); // at 0x18
    virtual void LoadResource();                  // at 0x1C
    virtual void Reset();                         // at 0x20
    virtual BOOL Update(f32 step);                // at 0x24
    virtual void CalcView();                      // at 0x28
    virtual void DrawBefore();                    // at 0x30
    virtual void DrawShadow();                    // at 0x3C
    virtual void Draw2D();                        // at 0x40
    virtual void DrawSubView();                   // at 0x44
    virtual void Exit();                          // at 0x48

    /**
     * @brief Counts the runs of the inning and shows the new score
     */
    virtual void OnRunScored(); // at 0x54

    virtual void EnterReady(); // at 0x6C
    virtual void CalcReady();  // at 0x70
    virtual void EnterEnd();   // at 0x84
    virtual void CalcEnd();    // at 0x88

    virtual void SetJudgeInput(RPBsbJudge::Input* pInput); // at 0x90

    // Names of both teams
    virtual void EnterVsIntro(); // at 0x94
    virtual void CalcVsIntro();  // at 0x98
    // "Play ball!"
    virtual void EnterPlayBall(); // at 0x9C
    virtual void CalcPlayBall();  // at 0xA0
    // Both teams stand in a line
    virtual void EnterLineUp(); // at 0xA4
    virtual void CalcLineUp();  // at 0xA8
    // The match, in mpJudgeSequence
    virtual void EnterGame(); // at 0xAC
    virtual void CalcGame();  // at 0xB0
    // "Game set!", then the table with the runs
    virtual void EnterGameSet(); // at 0xB4
    virtual void CalcGameSet();  // at 0xB8
    // Skill level
    virtual void EnterResult(); // at 0xBC
    virtual void CalcResult();  // at 0xC0

    /**
     * @brief Brings the next batter in
     *
     * @param keepBat Whether to leave the bat of the last batter visible
     * @param isFirst Whether to use the first batter of the team
     */
    void NextBatter(BOOL keepBat, BOOL isFirst);
    /**
     * @brief Shows the runs of the current inning on the scoreboard
     */
    void ShowInningScore();
    /**
     * @brief Changes the team at bat
     *
     * @param isStart Whether the match starts
     */
    void ChangeSide(BOOL isStart);
    void PlaceFielders();
    void SetupCameras();
    void HidePitcherFielder0();
    void HidePitcherFielder1();
    void StartRunCamera();
    void EndPlay();
    /**
     * @brief Chooses between the pitcher and the fielder on the mound
     */
    void ShowPitcher(BOOL pitcher, BOOL fielder);
    void ShowPitchGuide();
    void HidePitchGuide();

private:
    /**
     * @brief Chooses the CPU players of both teams
     */
    void SetupCpu(RPBsbConfig* pConfig);
    void CreateBatters(RPBsbConfig* pConfig);
    void CreatePitchers(RPBsbConfig* pConfig);
    void CreateFielders(RPBsbConfig* pConfig);

    /**
     * @brief Moves everybody except the batter
     */
    inline void CalcPlayers(f32 step);

    // Defined in the source file
    inline RPBsbBatter* GetBatter(int team, int no);
    inline RPBsbFielder* GetFielder(int team, int no);

private:
    VsState mVsIntroState;                // at 0x144
    VsState mLineUpState;                 // at 0x164
    VsState mPlayBallState;               // at 0x184
    VsState mGameState;                   // at 0x1A4
    VsState mGameSetState;                // at 0x1C4
    VsState mResultState;                 // at 0x1E4
    VsState mVsEndState;                  // at 0x204

    // Nested after the states, because the vtables come out in this order

    /**
     * @brief Introduces the next batter between two plays
     */
    class ChangeDemo : public RPUtlObject {
    public:
        ChangeDemo()
            : mStep(cStep_None), mTimer(0.0f), mpCamera(NULL), mpSequence(NULL) {}
        virtual ~ChangeDemo(); // at 0x8

        virtual void OnReset();     // at 0x14
        virtual BOOL OnCalculate(); // at 0x18

        /**
         * @param isNext Whether the next batter comes in
         */
        void Start(bool isNext);
        bool IsEnd() const;
        bool IsPlaying() const;

    private:
        enum EStep {
            cStep_None,

            cStep_FadeOut = 10,
            cStep_Setup,
            cStep_WaitText,
            cStep_WaitText2,
            cStep_WaitEnd,

            cStep_FadeOut2 = 20,
            cStep_ResetCamera,

            cStep_End = 30,
        };

    private:
        int mStep;      // at 0x14
        f32 mTimer;     // at 0x18
        f32 mTextDelay; // at 0x1C, random
        bool mIsNext;   // at 0x20

    public:
        RPBsbCamera* mpCamera;       // at 0x24
        RPBsbSequenceVs* mpSequence; // at 0x28
    };

    friend class ChangeDemo;
    // Runs the plays of the match
    friend class RPBsbJudgeSequence;

    int mBatTeam;                         // at 0x224
    int mScoreTeam;                       // at 0x228
    int mCpuID[cTeamNum][cPlayerNum];     // at 0x22C
    bool mIsChampion;                     // at 0x274, the best CPU player
    RPBsbJudgeSequence* mpJudgeSequence;  // at 0x278
    RPBsbSpeed2D* mpSpeed;                // at 0x27C
    RPBsbVsScore2D* mpScore2D;            // at 0x280
    RPBsbRunner2D* mpRunner2D;            // at 0x284
    RPBsbLytCommon* mpLytCommon;          // at 0x288
    RPBsbLytVsGame* mpLytVsGame;          // at 0x28C
    RPBsbLytGameResult* mpLytGameResult;  // at 0x290
    RPBsbLytPlayerInfo* mpLytPlayerInfo;  // at 0x294
    RPBsbPitcher* mpPitchers[cTeamNum];   // at 0x298
    RPBsbBatter* mpBatters0;              // at 0x2A0, array
    RPBsbBatter* mpBatters1;              // at 0x2A4, array
    RPBsbFielder* mpFielders0;            // at 0x2A8, array
    RPBsbFielder* mpFielders1;            // at 0x2AC, array
    RPBsbFielderManager* mpFielderManager; // at 0x2B0
    RPBsbRunnerManager* mpRunnerManager;  // at 0x2B4
    RPBsbBatterManager* mpBatterManager;  // at 0x2B8
    ChangeDemo* mpChangeDemo;        // at 0x2BC
};

//! @}

#endif
