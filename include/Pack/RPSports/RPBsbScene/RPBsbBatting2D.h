#ifndef RP_SPORTS_BSB_BATTING_2D_H
#define RP_SPORTS_BSB_BATTING_2D_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlLyt.h>

//! @addtogroup rp_bsb
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Shows the counters of the batting practice (training)
 * @details RPBsbSequenceRenzoku owns it. The layout has three numbers: the
 * balls that are left, the hits, and the hits in a row. NumAnm and ComboAnm are
 * helpers that are in the list of objects only while they work.
 */
class RPBsbBatting2D : public RPUtlLyt {
public:
    /**
     * @brief Numbers for SetNum
     */
    enum { ENum_Ball, ENum_Hit };

    /**
     * @brief Changes a number in the middle of its animation
     * @details Ends when the number has changed.
     */
    class NumAnm : public RPUtlObject {
    private:
        enum EStep {
            EStep_Start,
            EStep_Change, //!< Waits 10 frames, then changes the number
            EStep_End,
        };

    public:
        NumAnm()
            : mStep(0),
              mTimer(0.0f),
              mNum(0),
              mType(0),
              mpAnm(NULL),
              mpPane(NULL),
              mpLyt(NULL) {}
        virtual ~NumAnm(); // at 0x8

        virtual BOOL OnCalculate(); // at 0x18

        /**
         * @brief Plays the animation and changes the number
         * @details Does nothing while the last change is not done.
         */
        void Start(int num) {
            if (!IsRegistered()) {
                mStep = 0;
                mTimer = 0.0f;
                mNum = num;
                Insert(0x4000, NULL);
            }
        }

    public:
        int mStep;               // at 0x14, EStep
        f32 mTimer;              // at 0x18, frames since the start
        int mNum;                // at 0x1C, new number
        int mType;               // at 0x20, ENum_Ball or ENum_Hit
        RPUtlLytAnm* mpAnm;      // at 0x24
        nw4r::lyt::Pane* mpPane; // at 0x28, never read
        RPBsbBatting2D* mpLyt;   // at 0x2C
    };

    /**
     * @brief Shows the hits in a row, then loops the animation of their mark
     * @details Ends when the loop has started. The loop goes on.
     */
    class ComboAnm : public RPUtlObject {
    private:
        enum EStep {
            EStep_Start,
            EStep_In, //!< Waits for the end of mpAnmIn, then starts the loop
            EStep_End,
        };

    public:
        ComboAnm()
            : mStep(0),
              mpAnmIn(NULL),
              mpAnmLoop(NULL),
              mpPaneMark(NULL),
              mpPaneCount(NULL) {}
        virtual ~ComboAnm(); // at 0x8

        virtual BOOL OnCalculate(); // at 0x18

        /**
         * @brief Plays the animation from the start
         * @details Does nothing while the last start is not done.
         */
        void Start() {
            if (!IsRegistered()) {
                mStep = 0;
                Insert(0x4000, NULL);
            }
        }

    public:
        int mStep;                    // at 0x14, EStep
        RPUtlLytAnm* mpAnmIn;         // at 0x18
        RPUtlLytAnm* mpAnmLoop;       // at 0x1C
        nw4r::lyt::Pane* mpPaneMark;  // at 0x20
        nw4r::lyt::Pane* mpPaneCount; // at 0x24
    };

public:
    RPBsbBatting2D();
    virtual ~RPBsbBatting2D(); // at 0x8

    virtual void OnConfigure();    // at 0xC
    virtual void OnLoadResource(); // at 0x10
    virtual void OnReset();        // at 0x14
    virtual BOOL OnCalculate();    // at 0x18
    virtual void OnExit();         // at 0x24
    virtual void FindPanes();        // at 0x28

    void StartIn();
    void StartOut();

    void PlayBallNum(int num);
    void PlayHitNum(int num);

    void StartComboIn();
    void StartComboOut();
    void PlayCombo(int num);

    void SetBallNum(int num);
    void SetHitNum(int num);

    /**
     * @brief Changes one of the two numbers at once
     *
     * @param type ENum_Ball or ENum_Hit
     */
    void SetNum(int type, int num) {
        switch (type) {
        case ENum_Ball: {
            SetBallNum(num);
            break;
        }

        case ENum_Hit: {
            SetHitNum(num);
            break;
        }
        }
    }

private:
    NumAnm* mpBallNumAnm; // at 0x2C
    NumAnm* mpHitNumAnm;  // at 0x30
    ComboAnm* mpComboAnm; // at 0x34
    f32 unk38;            // at 0x38, set to 0, never read
};

//! @}

#endif
