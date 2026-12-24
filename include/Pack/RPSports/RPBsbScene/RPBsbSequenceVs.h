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
 * @brief Match of three innings, against the CPU or between two players
 * @details RPBsbSequenceManager creates it. Each team has nine players: the
 * player and eight CPU players, or nine CPU players. Every one of them has a
 * batter object and a fielder object, which is also the runner. Each team also
 * has a pitcher object, which stands on the mound during a pitch.
 *
 * The states go from VsIntro (Guide and Ready only for new players) over LineUp
 * and PlayBall to Game. In Game, mpJudgeSequence runs the plays. GameSet and
 * Result follow, and then the result sequence of the scene takes over. So the
 * end state is never used, and Update never returns TRUE.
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
    virtual void OnRunScored();                   // at 0x54

    // Short wait after the guide
    virtual void EnterReady(); // at 0x6C
    virtual void CalcReady();  // at 0x70
    // Never used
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

    void NextBatter(BOOL keepTrail, BOOL isFirst);
    void ShowInningScore();
    void ChangeSide(BOOL isStart);
    void PlaceFielders();
    void SetupCameras();
    void ShowPitcherForPitch();
    void ShowPitcherForZoom();
    void StartRunCamera();
    void EndPlay();
    void ShowPitcher(BOOL pitcher, BOOL fielder);
    void ShowPitchGuide();
    void HidePitchGuide();

private:
    void SetupCpu(RPBsbConfig* pConfig);
    void CreateBatters(RPBsbConfig* pConfig);
    void CreatePitchers(RPBsbConfig* pConfig);
    void CreateFielders(RPBsbConfig* pConfig);

    // Defined in the source file
    inline void CalcPlayers(f32 step);
    inline RPBsbBatter* GetBatter(int team, int no);
    inline RPBsbFielder* GetFielder(int team, int no);

private:
    VsState mVsIntroState;  // at 0x144
    VsState mLineUpState;   // at 0x164
    VsState mPlayBallState; // at 0x184
    VsState mGameState;     // at 0x1A4
    VsState mGameSetState;  // at 0x1C4
    VsState mResultState;   // at 0x1E4
    VsState mVsEndState;    // at 0x204, never used

    // MATCH: Nested after the states, the vtables come out in this order

    /**
     * @brief Introduces the batter at the start and between two plays
     * @details Fades to a view of the batter, shows RPBsbLytPlayerInfo, then
     * fades to the view for a pitch. RPBsbJudgeSequence waits for the end.
     */
    class ChangeDemo : public RPUtlObject {
    public:
        ChangeDemo()
            : mStep(cStep_None),
              mTimer(0.0f),
              mpCamera(NULL),
              mpSequence(NULL) {}
        virtual ~ChangeDemo(); // at 0x8

        virtual void VF_0x14(); // at 0x14
        virtual BOOL VF_0x18(); // at 0x18

        void Start(bool isNext);
        bool IsEnd() const;
        bool IsPlaying() const;

    private:
        /**
         * @brief Values of mStep
         */
        enum EStep {
            cStep_None,

            cStep_FadeOut = 10, //!< Waits, then starts the first fade
            cStep_Setup,        //!< Shows the batter
            cStep_WaitText,     //!< These two waits have no effect, because
            cStep_WaitText2,    //!< cStep_WaitEnd takes longer
            cStep_WaitEnd,      //!< Waits until the layout closes

            cStep_FadeOut2 = 20, //!< Starts the second fade
            cStep_ResetCamera,

            cStep_End = 30,
        };

    private:
        int mStep;      // at 0x14, EStep
        f32 mTimer;     // at 0x18, in frames
        f32 mTextDelay; // at 0x1C, random, for cStep_WaitText2
        bool mIsNext;   // at 0x20, bring the next batter in

    public:
        RPBsbCamera* mpCamera;       // at 0x24, never read
        RPBsbSequenceVs* mpSequence; // at 0x28
    };

    friend class ChangeDemo;
    // Runs the plays of the match
    friend class RPBsbJudgeSequence;

    int mBatTeam;                          // at 0x224
    int mScoreTeam;                        // at 0x228, same as mBatTeam
    int mCpuID[cTeamNum][cPlayerNum];      // at 0x22C, RPBsbAvatar::mCpuID
    bool mIsChampion;                      // at 0x274, the CPU team has CPU 0
    RPBsbJudgeSequence* mpJudgeSequence;   // at 0x278
    RPBsbSpeed2D* mpSpeed;                 // at 0x27C
    RPBsbVsScore2D* mpScore2D;             // at 0x280
    RPBsbRunner2D* mpRunner2D;             // at 0x284
    RPBsbLytCommon* mpLytCommon;           // at 0x288
    RPBsbLytVsGame* mpLytVsGame;           // at 0x28C
    RPBsbLytGameResult* mpLytGameResult;   // at 0x290
    RPBsbLytPlayerInfo* mpLytPlayerInfo;   // at 0x294
    RPBsbPitcher* mpPitchers[cTeamNum];    // at 0x298
    RPBsbBatter* mpBatters0;               // at 0x2A0, array, first team
    RPBsbBatter* mpBatters1;               // at 0x2A4, array, second team
    RPBsbFielder* mpFielders0;             // at 0x2A8, array, first team
    RPBsbFielder* mpFielders1;             // at 0x2AC, array, second team
    RPBsbFielderManager* mpFielderManager; // at 0x2B0
    RPBsbRunnerManager* mpRunnerManager;   // at 0x2B4
    RPBsbBatterManager* mpBatterManager;   // at 0x2B8
    ChangeDemo* mpChangeDemo;              // at 0x2BC
};

//! @}

#endif
