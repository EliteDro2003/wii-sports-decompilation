#ifndef RP_SPORTS_BSB_BATTING_2D_H
#define RP_SPORTS_BSB_BATTING_2D_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlLyt.h>

//! @addtogroup rp_bsb
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Shows the counters of the swing control training
 */
class RPBsbBatting2D : public RPUtlLyt {
public:
    enum { ENum_Ball, ENum_Hit };

    /**
     * @brief Changes a number in the middle of its animation
     */
    class NumAnm : public RPUtlObject {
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

        virtual BOOL VF_0x18(); // at 0x18

        void Start(int num) {
            if (!IsRegistered()) {
                mStep = 0;
                mTimer = 0.0f;
                mNum = num;
                Insert(0x4000, NULL);
            }
        }

    public:
        int mStep;               // at 0x14
        f32 mTimer;              // at 0x18
        int mNum;                // at 0x1C
        int mType;               // at 0x20
        RPUtlLytAnm* mpAnm;      // at 0x24
        nw4r::lyt::Pane* mpPane; // at 0x28
        RPBsbBatting2D* mpLyt;   // at 0x2C
    };

    /**
     * @brief Shows the hits in a row, then loops their animation
     */
    class ComboAnm : public RPUtlObject {
    public:
        ComboAnm()
            : mStep(0),
              mpAnmIn(NULL),
              mpAnmLoop(NULL),
              mpPaneMark(NULL),
              mpPaneCount(NULL) {}
        virtual ~ComboAnm(); // at 0x8

        virtual BOOL VF_0x18(); // at 0x18

        void Start() {
            if (!IsRegistered()) {
                mStep = 0;
                Insert(0x4000, NULL);
            }
        }

    public:
        int mStep;                    // at 0x14
        RPUtlLytAnm* mpAnmIn;         // at 0x18
        RPUtlLytAnm* mpAnmLoop;       // at 0x1C
        nw4r::lyt::Pane* mpPaneMark;  // at 0x20
        nw4r::lyt::Pane* mpPaneCount; // at 0x24
    };

public:
    RPBsbBatting2D();
    virtual ~RPBsbBatting2D(); // at 0x8

    virtual void VF_0xC();  // at 0xC
    virtual void VF_0x10(); // at 0x10
    virtual void VF_0x14(); // at 0x14
    virtual BOOL VF_0x18(); // at 0x18
    virtual void VF_0x24(); // at 0x24
    virtual void VF_0x28(); // at 0x28

    void StartIn();
    void StartOut();

    /**
     * @brief Changes the number of balls that are left, with an animation
     */
    void PlayBallNum(int num);
    /**
     * @brief Changes the number of hits, with an animation
     */
    void PlayHitNum(int num);

    void StartComboIn();
    void StartComboOut();
    /**
     * @brief Changes the number of hits in a row
     */
    void PlayCombo(int num);

    void SetBallNum(int num);
    void SetHitNum(int num);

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
    f32 unk38;            // at 0x38
};

//! @}

#endif
