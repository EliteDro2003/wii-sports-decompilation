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
 * @brief Shows the score during a match
 */
class RPBsbVsScore2D : public RPUtlObject {
public:
    enum { cCountNum = 3 };

    enum {
        ECount_Ball,
        ECount_Strike,
        ECount_Out,
    };

    /**
     * @brief Updates one group of lamps after a delay
     */
    class Count : public RPUtlObject {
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

        void Start(int num) {
            if (mNum != num) {
                mStep = 1;
                mTimer = 0.0f;
                mNum = num;
            }
        }

    public:
        int mStep;             // at 0x14
        int mType;             // at 0x18
        int mNum;              // at 0x1C
        f32 mTimer;            // at 0x20
        f32 mDelay;            // at 0x24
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
    /**
     * @brief Shows the name of the current inning
     */
    void UpdateInning();
    void SetLyt(RPBsbLytVsGame* pLyt);
    void StartScore(int team, int score);

private:
    BOOL mIsShown;         // at 0x14
    int mScoreStep;        // at 0x18
    int mScoreTeam;        // at 0x1C
    int mScore;            // at 0x20
    f32 unk24;             // at 0x24
    RPBsbScore* mpScore;   // at 0x28
    RPBsbLytVsGame* mpLyt; // at 0x2C
    Count* mpCounts[cCountNum]; // at 0x30
};

//! @}

#endif
