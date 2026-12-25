#ifndef RP_SPORTS_BSB_VS_SCORE_2D_H
#define RP_SPORTS_BSB_VS_SCORE_2D_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlObject.h>

//! @addtogroup rp_bsb
//! @{

// Forward declarations
class RPBsbLytVsGame;
class RPBsbScore;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Shows the score, the inning and the counts during a match
 * @details RPBsbSequenceVs owns it, RPBsbLytVsGame is the layout. The counts of
 * balls, strikes and outs follow RPBsbScore by themselves, with a delay.
 * RPBsbSequenceVs and RPBsbJudgeSequence start the other changes.
 */
class RPBsbVsScore2D : public RPUtlObject {
public:
    enum { cCountNum = 3 };

    /**
     * @brief Index in mpCounts
     */
    enum {
        ECount_Ball,
        ECount_Strike,
        ECount_Out,
    };

    /**
     * @brief Updates the lamps of one count after a delay
     * @details Another change during the delay starts it again.
     */
    class Count : public RPUtlObject {
    private:
        /**
         * @brief Values of mStep
         */
        enum EStep {
            EStep_None,
            EStep_Wait, //!< Waits for the delay, then changes the lamps
        };

    public:
        Count()
            : mStep(0),
              mType(0),
              mNum(-1),
              mTimer(0.0f),
              mDelay(0.0f),
              mpLyt(NULL) {}
        virtual ~Count(); // at 0x8

        virtual void OnReset();     // at 0x14
        virtual BOOL OnCalculate(); // at 0x18

        /**
         * @brief Sets the count to show. Does nothing if it is the same.
         */
        void Start(int num) {
            if (mNum != num) {
                mStep = EStep_Wait;
                mTimer = 0.0f;
                mNum = num;
            }
        }

    public:
        int mStep;             // at 0x14, EStep
        int mType;             // at 0x18, ECount_*
        int mNum;              // at 0x1C
        f32 mTimer;            // at 0x20, frames since the change
        f32 mDelay;            // at 0x24, in frames
        RPBsbLytVsGame* mpLyt; // at 0x28
    };

public:
    RPBsbVsScore2D(RPBsbScore* pScore);
    virtual ~RPBsbVsScore2D(); // at 0x8

    virtual void OnConfigure();    // at 0xC
    virtual void OnLoadResource(); // at 0x10
    virtual void OnReset();        // at 0x14
    virtual BOOL OnCalculate();    // at 0x18
    virtual BOOL OnUserDraw();     // at 0x1C
    virtual void OnExit();         // at 0x24

    void Show();
    void Hide();
    void UpdateInning();
    void SetLyt(RPBsbLytVsGame* pLyt);
    void StartScore(int team, int score);

private:
    /**
     * @brief Values of mScoreStep
     */
    enum EScoreStep {
        EScoreStep_None,
        EScoreStep_Play, //!< Starts the animation of the score
        EScoreStep_Wait, //!< Waits for its end, then changes the number
    };

    BOOL mIsShown;              // at 0x14
    int mScoreStep;             // at 0x18, EScoreStep
    int mScoreTeam;             // at 0x1C, team of the score that changes
    int mScore;                 // at 0x20, new score of that team
    f32 unk24;                  // at 0x24, set to 0, never read
    RPBsbScore* mpScore;        // at 0x28, of the judge
    RPBsbLytVsGame* mpLyt;      // at 0x2C
    Count* mpCounts[cCountNum]; // at 0x30
};

//! @}

#endif
