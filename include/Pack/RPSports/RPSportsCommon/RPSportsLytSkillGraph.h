#ifndef RP_SPORTS_COMMON_LYT_SKILL_GRAPH_H
#define RP_SPORTS_COMMON_LYT_SKILL_GRAPH_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel/RPSysEffectBase.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLayoutCursorBase.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayer.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayerMgr.h>

#include <egg/core.h>
#include <nw4r/lyt.h>
#include <nw4r/math.h>

//! @addtogroup rp_sports
//! @{

// Forward declarations
class RPSysLayout;
class RPSysLytAnmObj;
class RPSysLytResAccessor;
class RPSysLytTextBox;
class RPSysMessage;

// NOTE: Only the class name RPSportsLytSkillGraph is official (from upstream's
// unit name). The other names are guesses.

/**
 * @brief One player's name plate and line in the skill graph
 * @details RPSportsLytSkillGraph owns four and places the plates by rank. The
 * plate (skill_01.brlyt) shows the name, the skill level, its change with an
 * arrow, and the Mii icon. The name ends with a mark if the player is a pro.
 */
class RPSportsLytSkillGraphPlayer {
    friend class RPSportsLytSkillGraph;

public:
    //! Skill level from which on a player is a pro
    static const int PRO_LEVEL = 1000;

public:
    explicit RPSportsLytSkillGraphPlayer(int player);

    void Load(RPSysLytResAccessor* pAccessor, RPSysMessage* pMessage);
    void Reset();
    void Calc(u8 alpha, const nw4r::math::VEC3& rPos);
    void Draw(u8 alpha);
    void DrawGraph(GXColor color, f32 x, f32 y, f32 width, f32 height,
                   int num);

    void SetSkillLevel(f32 level);
    BOOL StartProChange(int delay);

    f32 GetSkillLevel() const {
        return RPSportsPlayerMgr::GetInstance()
            ->GetPlayer(mPlayer)
            ->GetSkillLevel(0);
    }

    /**
     * @brief Gets the skill level before the last change
     */
    int GetOldSkillLevel() const {
        return static_cast<int>(GetSkillLevel()) - mSkillDiff;
    }

    /**
     * @brief Sets the position of the newest point, for the effect on it
     */
    void SetPointPos(f32 x, f32 y) {
        mPointPos.x = x;
        mPointPos.y = y;
        mPointPos.z = 0.0f;
    }

    void CreateLightEffect();

private:
    RPSysLayout* mpLayout;        // at 0x0
    RPSysLytAnmObj* mpUpAnm;      // at 0x4, turns the arrow
    RPSysLytAnmObj* mpEvenAnm;    // at 0x8, turns the arrow
    RPSysLytAnmObj* mpDownAnm;    // at 0xC, turns the arrow
    nw4r::lyt::Pane* mpRootPane;  // at 0x10
    nw4r::lyt::Pane* mpArrowPane; // at 0x14
    nw4r::lyt::Pane* mpIconPane;  // at 0x18
    RPSysLytTextBox* mpNameText;  // at 0x1C
    RPSysLytTextBox* mpScoreText; // at 0x20, skill level
    RPSysLytTextBox* mpDiffText;  // at 0x24, change in skill
    RPSysLytTextBox* mpBlankText; // at 0x28, "----" until SetSkillLevel

    int mPlayer;                // at 0x2C
    int mSkillDiff;             // at 0x30, last change in skill
    wchar_t mDiffString[128];   // at 0x34
    wchar_t mScoreString[128];  // at 0x134
    int mRank;                  // at 0x234, 0 for the highest skill
    int mProTimer;              // at 0x238, frames until the pro mark changes
    BOOL mIsProUp;              // at 0x23C, whether the player became a pro
    RPSysEffect* mpEffect;      // at 0x240, on the newest point of a new pro
    nw4r::math::VEC3 mPointPos; // at 0x244, newest point
};

/**
 * @brief Skill level graph shown after a normal game (skill_00.brlyt)
 * @details RPSportsBaseScene owns it, only in the normal mode. The sport calls
 * SetSkillLevel at the end of the game. Then RPSportsResultSequence calls Open
 * and waits for the button.
 *
 * The graph has the newest levels of each player, and a name plate for each on
 * the right, sorted by level. When players become a pro or stop being one,
 * their marks change one after the other. The buttons appear after that.
 * Nothing closes the graph again, it stays until the scene changes.
 */
class RPSportsLytSkillGraph : public RPSportsLayoutCursorBase {
public:
    /**
     * @brief Button IDs, for GetDecidedID
     */
    enum EButton {
        EButton_Again, //!< "Play again"
        EButton_Quit,  //!< "Quit"
    };

public:
    RPSportsLytSkillGraph();

    virtual void OnDecide(RPSportsLytButton* pButton); // at 0x8

    void Load(EGG::Archive* pArchive, RPSysMessage* pMessage);

    void Reset();
    void Calc();
    void Draw();

    void Open();

    f32 GetSkillLevel(int player);
    void SetSkillLevel(int player, f32 level);

private:
    enum {
        cFlag_Open = 1 << 0,     //!< The graph should be open
        cFlag_Opened = 1 << 1,   //!< The open animation was started
        cFlag_Finished = 1 << 2, //!< The open or close animation has ended
        cFlag_Button = 1 << 3,   //!< The button animation was started
    };

    static const int PLAYER_MAX = 4;

    /**
     * @brief Animations besides the open and close animations
     */
    enum EAnm {
        EAnm_InButton, //!< Buttons fade in
        // Heights of the name plates, by number of players
        EAnm_1Player,
        EAnm_2Player,
        EAnm_3Player,
        EAnm_4Player,

        EAnm_Max
    };

    /**
     * @brief Panes of the buttons
     */
    enum EButtonPane {
        EButtonPane_Again, //!< Never used
        EButtonPane_Quit,  //!< Never used
        EButtonPane_Both,  //!< Parent of the two buttons

        EButtonPane_Max
    };

    //! Frames before the first pro mark changes, and between two of them
    static const int PRO_CHANGE_DELAY = 60;
    //! Frames before the buttons appear, after the window has opened and the
    //! last mark has changed
    static const int BUTTON_DELAY = 60;

private:
    void SortRank() DECOMP_DONT_INLINE;
    inline void StartProChange();

    /**
     * @brief Tests whether the graph is closed
     * @details It is after Reset, until Open is called.
     */
    BOOL IsHidden() {
        return !(mFlags & cFlag_Opened) && (mFlags & cFlag_Finished);
    }

    /**
     * @brief Tests whether no player waits for the pro mark to change
     */
    BOOL IsProChangeEnd() const {
        int i = 0;
        do {
            if (mpPlayers[i]->mProTimer > 0) {
                return FALSE;
            }
        } while (++i < mPlayerNum);
        return TRUE;
    }

private:
    RPSysMessage* mpMessage;                     // at 0x20
    RPSysLayout* mpLayout;                       // at 0x24
    RPSysLytAnmObj* mpInAnm;                     // at 0x28
    RPSysLytAnmObj* mpOutAnm;                    // at 0x2C, never played
    RPSysLytAnmObj* mpAnms[EAnm_Max];            // at 0x30
    nw4r::lyt::Pane* mpScenePane;                // at 0x44, window with graph
    nw4r::lyt::Pane* mpButtonPanes[EButtonPane_Max]; // at 0x48
    // Corners of the area for the lines
    nw4r::lyt::Pane* mpLeftTopPane;              // at 0x54, level 1000
    nw4r::lyt::Pane* mpRightBottomPane;          // at 0x58
    nw4r::lyt::Pane* mpLeftBottomPane;           // at 0x5C
    nw4r::lyt::Pane* mpPlayerPane;               // at 0x60, parent of the next
    nw4r::lyt::Pane* mpRankPanes[PLAYER_MAX];    // at 0x64, name plates
    RPSysLytTextBox* mpSkillText;                // at 0x74
    RPSysLytTextBox* mpProText;                  // at 0x78
    RPSysLytTextBox* mpButtonTexts[2];           // at 0x7C, by EButton
    u32 mFlags;                                  // at 0x84
    RPSportsLytSkillGraphPlayer* mpPlayers[PLAYER_MAX]; // at 0x88
    int mPlayerNum;                              // at 0x98
    int mPointNum;                               // at 0x9C, points of each line
    int mTimer;                                  // at 0xA0, see BUTTON_DELAY
};

//! @}

#endif
