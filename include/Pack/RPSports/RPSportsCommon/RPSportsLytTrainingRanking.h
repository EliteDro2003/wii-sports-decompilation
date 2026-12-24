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
 * @details RPSportsBaseScene owns it. RPSportsResultSequence opens it after the
 * result of the last player, and waits for one of the two buttons: 0 plays the
 * game again, 1 quits to the training menu. A new scene follows both, so
 * nothing closes the ranking.
 */
class RPSportsLytTrainingRanking : public RPSportsLayoutCursorBase {
public:
    //! Maximum number of players
    static const int PLAYER_MAX = 4;

    /**
     * @brief One player's row (trainingResult_02.brlyt)
     * @details The rows go from the best player to the worst.
     */
    class Item {
        friend class RPSportsLytTrainingRanking;

    public:
        Item(RPSportsLytTrainingRanking* pOwner, int idx);

        void Load(RPSysLytResAccessor* pAccessor, RPSysMessage* pMessage);
        void Reset();
        void Update();

        void SetScore(RPSportsScore score);

        void CalcEffect();

        void Calc(const nw4r::math::VEC3& rPos, u8 alpha);
        void Draw(u8 alpha);

    private:
        enum {
            Anm_BlinkIcon, //!< Icon with blinking dots behind rank 1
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
            Text_Score,    //!< Score with one value
            Text_ScoreSub, //!< Score with two values
            Text_Max
        };
        enum {
            BUFFER_NUM = 2,
            BUFFER_LEN = 128,
        };

        RPSysLayout* mpLayout;                    // at 0x0
        RPSysLytAnmObj* mpAnms[Anm_Max];          // at 0x4
        nw4r::lyt::Pane* mpPanes[Pane_Max];       // at 0x8
        RPSysLytPicture* mpPictures[Picture_Max]; // at 0x14
        RPSysLytWindow* mpWindows[Window_Max];    // at 0x1C
        RPSysLytTextBox* mpTexts[Text_Max];       // at 0x20
        RPSysEffect* mpEffect;                    // at 0x34, for the winner
        RPSportsLytTrainingRanking* mpOwner;      // at 0x38
        int mIndex;                               // at 0x3C, row number
        //! Score of the player in this row. Its mUnk20 is the player number
        RPSportsScore mScore; // at 0x40
        //! Text of each value of the score
        wchar_t mBuffers[BUFFER_NUM][BUFFER_LEN]; // at 0x64
    };

public:
    RPSportsLytTrainingRanking();

    virtual void OnDecide(RPSportsLytButton* pButton); // at 0x8

    void Load(EGG::Archive* pArchive, RPSysMessage* pMessage);

    void Reset();
    void Calc();
    void Draw();
    void Open();

private:
    enum {
        Anm_InOutScene,
        Anm_InButton,
        // Places of the rows. The number of players is the index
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
        EFlag_Open = 1 << 0,       //!< Set by Open, until Reset
        EFlag_Started = 1 << 1,    //!< The in animation has started
        EFlag_Finished = 1 << 2,   //!< The in or out animation is over
        EFlag_ShowButton = 1 << 3, //!< The button animation has started
    };

    void UpdateScores();

    /**
     * @brief Tests whether the ranking is not shown
     */
    bool IsClosed() const {
        return !(mFlags & EFlag_Started) && (mFlags & EFlag_Finished);
    }

private:
    RPSysMessage* mpMessage;            // at 0x20
    RPSysLayout* mpLayout;              // at 0x24
    RPSysLytAnmObj* mpAnms[Anm_Max];    // at 0x28
    nw4r::lyt::Pane* mpPanes[Pane_Max]; // at 0x3C
    RPSysLytTextBox* mpTexts[Text_Max]; // at 0x60
    u32 mFlags;                         // at 0x6C
    Item* mpItems[PLAYER_MAX];          // at 0x70
    int mPlayerNum;                     // at 0x80, at least 2
    int mTimer; // at 0x84, frames between the in animation and the buttons
};

//! @}

#endif
