#ifndef RP_SPORTS_BOW_LAYOUT_MANAGER_H
#define RP_SPORTS_BOW_LAYOUT_MANAGER_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBowScene/RPBowLytBase.h>

class RPGrpCaptureTexture;
class RPGrpScreen;
struct SceneContext;

//! @addtogroup rp_bow
//! @{

// NOTE: No official symbols exist for this class. Names are guesses.

/**
 * @brief Layout and its state
 */
struct RPBowLayoutEntry {
    RPSportsLayoutBase* pLayout; // at 0x0
    //! The layout should open. It should close when this is false
    bool isOpen;                 // at 0x4
    //! The layout is updated and drawn: it is open, opens or closes
    bool isActive;               // at 0x5
    u8 pad_0x6[2];               // at 0x6
    //! Frames since the layout became active
    int timer;                   // at 0x8
};

/**
 * @brief Owner of every Bowling layout
 * @details RPBowScene creates it, and calls its Calc and UserDraw functions.
 * RPBowDirector decides each frame which layouts are open, and passes them a
 * SceneContext with what they show.
 *
 * Most functions are not members, but take the manager as their first argument.
 * They are in RPBowLayoutManager.cpp.
 */
class RPBowLayoutManager {
public:
    enum ELayout {
        ELayout_Score,            //!< RPBowLytScore
        ELayout_Pin,              //!< RPBowLytPin
        ELayout_PlayerChange,     //!< RPSportsLytPlayerChange
        ELayout_PlayerRecord,     //!< RPSportsLytPlayerRecord
        ELayout_PinNagitaoshi,    //!< RPBowLytPinNagitaoshi
        ELayout_Guidance,         //!< RPBowGuidanceLayout
        ELayout_EventText,        //!< RPBowEventTextLayout
        ELayout_Count,            //!< RPBowLytCount
        ELayout_CountNagitaoshi,  //!< RPBowLytCountNagitaoshi
        ELayout_MoveExplain,      //!< RPBowLytMoveExplain
        ELayout_TrainingStage,    //!< RPBowTrainingStageLayout
        ELayout_PowerThrowsStage, //!< RPBowPowerThrowsStageLayout
        ELayout_Challenge,        //!< RPSportsLytChallenge
        ELayout_BwgGlfScorecard,  //!< RPSportsLytBwgGlfScorecard
        ELayout_GameOver,         //!< RPBowGameOverLayout
        ELayout_Strike,           //!< RPBowStrikeLayout
        ELayout_Perfect,          //!< RPBowLytPerfect
        ELayout_Tutorial,         //!< RPBowTutorialLayout
        ELayout_Max
    };

    enum EView {
        EView_Main,    //!< Draws the layouts
        EView_Debug,   //!< Not used here
        EView_Capture, //!< Draws the frames of the score, to capture them
        EView_Strike,  //!< Draws only the strike layout
        EView_Front,   //!< Draws the DrawFrontView parts of the layouts
        EView_Max = 8
    };

    enum EAccessor {
        EAccessor_Bowling,
        EAccessor_PlayerIntro,
        EAccessor_Scorecard,
        EAccessor_Max
    };

    //! Capture of the frames of the full score card
    enum ECapture {
        ECapture_Off,       //!< The frames are drawn directly
        ECapture_Requested, //!< The next draw captures them
        ECapture_Done,      //!< The texture is drawn instead of the frames
    };

public:
    static void CreateInstance();
    static void DestroyInstance();

    RPBowLayoutManager() : pContext(NULL) {}
    virtual ~RPBowLayoutManager();

    //! IDs of the views (EView)
    u8 viewIds[EView_Max];                          // at 0x4
    RPBowLayoutEntry entries[ELayout_Max];          // at 0xC
    RPSysLytResAccessor* pAccessors[EAccessor_Max]; // at 0xE4
    //! What the layouts show. RPBowDirector sets it
    SceneContext* pContext;                         // at 0xF0
    //! Last layout that was shown, or -1
    int current;                                    // at 0xF4
    //! Screen of the capture, half as high as the TV screen
    RPGrpScreen* pScreen;                           // at 0xF8
    RPGrpCaptureTexture* pCapture;                  // at 0xFC
    int captureState;                               // at 0x100 (ECapture)
};

//! The only instance
extern "C" RPBowLayoutManager* gBowLayoutManager;

//! @}

#endif
