#ifndef RP_SPORTS_COMMON_LYT_TRAINING_RANKING_H
#define RP_SPORTS_COMMON_LYT_TRAINING_RANKING_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPSportsCommon/RPSportsLayoutCursorBase.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsScore.h>

#include <egg/core.h>
#include <nw4r/math.h>

//! @addtogroup rp_sports
//! @{

// Forward declarations
class RPSysEffect;
class RPSysLayout;
class RPSysLytAnmObj;
class RPSysLytPicture;
class RPSysLytResAccessor;
class RPSysLytTextBox;
class RPSysLytWindow;
class RPSysMessage;
namespace nw4r {
namespace lyt {
class Pane;
}
} // namespace nw4r

// NOTE: Only the class name is official (from upstream's unit name). The
// other names are guesses.

/**
 * @brief Ranking shown after a training game with more than one player
 * (trainingResult_01.brlyt)
 */
class RPSportsLytTrainingRanking : public RPSportsLayoutCursorBase {
public:
    //! Maximum number of players
    static const int PLAYER_MAX = 4;

    /**
     * @brief One player's row (trainingResult_02.brlyt)
     */
    class Item {
        friend class RPSportsLytTrainingRanking;

    public:
        Item(RPSportsLytTrainingRanking* pOwner, int idx);

        void Load(RPSysLytResAccessor* pAccessor, RPSysMessage* pMessage);
        void Reset();

        /**
         * @brief Shows the player and score
         */
        void Update();

        void SetScore(RPSportsScore score);

        void CalcEffect();

        /**
         * @brief Places the row and updates its layout
         *
         * @param rPos Position of the row's pane in the main layout
         * @param alpha Row alpha
         */
        void Calc(const nw4r::math::VEC3& rPos, u8 alpha);
        void Draw(u8 alpha);

    private:
        enum {
            Anm_BlinkIcon,
            Anm_Max
        };
        enum {
            Pane_Player,
            Pane_Rank,
            Pane_Icon,
            Pane_Max
        };
        enum {
            Picture_Bg,
            Picture_Line,
            Picture_Max
        };
        enum {
            Window_Face,
            Window_Max
        };
        enum {
            Text_RankShadow,
            Text_Rank,
            Text_Name,
            Text_Score,
            Text_ScoreSub,
            Text_Max
        };
        enum {
            BUFFER_NUM = 2,
            BUFFER_LEN = 128,
        };

        RPSysLayout* mpLayout;                  // at 0x0
        RPSysLytAnmObj* mpAnms[Anm_Max];        // at 0x4
        nw4r::lyt::Pane* mpPanes[Pane_Max];     // at 0x8
        RPSysLytPicture* mpPictures[Picture_Max]; // at 0x14
        RPSysLytWindow* mpWindows[Window_Max];  // at 0x1C
        RPSysLytTextBox* mpTexts[Text_Max];     // at 0x20
        RPSysEffect* mpEffect;                  // at 0x34
        RPSportsLytTrainingRanking* mpOwner;    // at 0x38
        int mIndex;                             // at 0x3C
        RPSportsScore mScore;                   // at 0x40
        wchar_t mBuffers[BUFFER_NUM][BUFFER_LEN]; // at 0x64
    };

public:
    RPSportsLytTrainingRanking();

    virtual void OnDecide(RPSportsLytButton* pButton); // at 0x8

    /**
     * @brief Loads the layouts and creates the buttons
     *
     * @param pArchive Archive that holds trainingResult.arc
     * @param pMessage Sports message resource
     */
    void Load(EGG::Archive* pArchive, RPSysMessage* pMessage);

    void Reset();
    void Calc();
    void Draw();

    /**
     * @brief Starts showing the ranking
     */
    void Open();

private:
    enum {
        Anm_InOutScene,
        Anm_InButton,
        Anm_2Play,
        Anm_3Play,
        Anm_4Play,
        Anm_Max
    };
    enum {
        Pane_Scene,
        Pane_Button,
        Pane_Button0,
        Pane_Button1,
        Pane_Player,
        Pane_1P,
        Pane_2P,
        Pane_3P,
        Pane_4P,
        Pane_Max
    };
    enum {
        Text_GameTitle,
        Text_Button0,
        Text_Button1,
        Text_Max
    };
    enum {
        EFlag_Open = 1 << 0,       //!< The ranking should be shown
        EFlag_Started = 1 << 1,    //!< The in animation has started
        EFlag_Finished = 1 << 2,   //!< The current in or out animation has finished
        EFlag_ShowButton = 1 << 3, //!< The button animation has started
    };

    void UpdateScores();

    bool IsClosed() const {
        return !(mFlags & EFlag_Started) && (mFlags & EFlag_Finished);
    }

private:
    RPSysMessage* mpMessage;              // at 0x20
    RPSysLayout* mpLayout;                // at 0x24
    RPSysLytAnmObj* mpAnms[Anm_Max];      // at 0x28
    nw4r::lyt::Pane* mpPanes[Pane_Max];   // at 0x3C
    RPSysLytTextBox* mpTexts[Text_Max];   // at 0x60
    u32 mFlags;                           // at 0x6C
    Item* mpItems[PLAYER_MAX];            // at 0x70
    int mPlayerNum;                       // at 0x80
    int mTimer;                           // at 0x84
};

//! @}

#endif
