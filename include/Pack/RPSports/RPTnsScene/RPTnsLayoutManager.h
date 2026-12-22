#ifndef RP_SPORTS_TNS_LAYOUT_MANAGER_H
#define RP_SPORTS_TNS_LAYOUT_MANAGER_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RP_DEBUG_STUB_2.h>

//! @addtogroup rp_tns
//! @{

// Forward declarations
class RPTnsBallScore2D;
class RPTnsLytBase;
class RPTnsLytCamera;
class RPTnsLytPosSelect;
class RPTnsLytText;
class RPTnsLytTrainingPoint;
class RPTnsLytTrainingRemains;
class RPTnsLytVsScore;
class RPTnsMiss2D;
class RPTnsNameIcon2D;
class RPTnsServerIcon2D;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Owner of the tennis layouts and 2D icons
 */
class RPTnsLayoutManager : public RP_DEBUG_STUB_2 {
public:
    RPTnsLayoutManager();
    virtual ~RPTnsLayoutManager(); // at 0x8

    void LoadResource();
    void Reset();
    void Calc();
    /**
     * @brief Updates the layouts with the models (also while paused)
     */
    void CalcView();
    void UserDraw();
    void PauseCallBack(bool enter);

    RPTnsLytPosSelect* GetLytPosSelect() const {
        return mpLytPosSelect;
    }
    RPTnsServerIcon2D* GetServerIcon() const {
        return mpServerIcon;
    }
    RPTnsMiss2D* GetMiss() const {
        return mpMiss;
    }
    RPTnsBallScore2D* GetBallScore() const {
        return mpBallScore;
    }
    RPTnsNameIcon2D* GetNameIcon() const {
        return mpNameIcon;
    }
    RPTnsLytVsScore* GetLytVsScore() const {
        return mpLytVsScore;
    }
    RPTnsLytText* GetLytText() const {
        return mpLytText;
    }

public:
    void* mpLayouts; // at 0x4, ring list (0x14, 11 slots) of RPTnsLytBase*
    RPTnsServerIcon2D* mpServerIcon;             // at 0x8
    RPTnsMiss2D* mpMiss;                         // at 0xC
    RPTnsBallScore2D* mpBallScore;               // at 0x10
    RPTnsLytVsScore* mpLytVsScore;               // at 0x14
    RPTnsLytPosSelect* mpLytPosSelect;           // at 0x18
    RPTnsLytTrainingPoint* mpLytTrainingPoint;   // at 0x1C
    RPTnsLytTrainingRemains* mpLytTrainingRemains; // at 0x20
    RPTnsLytText* mpLytText;                     // at 0x24
    RPTnsNameIcon2D* mpNameIcon;                 // at 0x28
    RPTnsLytCamera* mpLytCamera;                 // at 0x2C
};

//! @}

#endif
