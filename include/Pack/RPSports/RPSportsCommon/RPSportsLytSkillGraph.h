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
 */
class RPSportsLytSkillGraphPlayer {
    friend class RPSportsLytSkillGraph;

public:
    /**
     * @brief Constructor
     *
     * @param player Player index
     */
    RPSportsLytSkillGraphPlayer(int player) {
        mPlayer = player;

        const char* effectNames[4] = {
            "Scm_skillgraph_blue",
            "Scm_skillgraph_red",
            "Scm_skillgraph_green",
            "Scm_skillgraph_yellow",
        };
        mpEffect = new RPSysEffect(effectNames[mPlayer], 0, 0);
    }

    /**
     * @brief Loads the name plate's layout
     *
     * @param pAccessor Layout resource accessor
     * @param pMessage Unused
     */
    void Load(RPSysLytResAccessor* pAccessor, RPSysMessage* pMessage);

    /**
     * @brief Clears the change in skill and hides the old score
     */
    void Reset();

    /**
     * @brief Updates the text, the pro effects and the layout
     *
     * @param alpha Alpha of the name plate
     * @param rPos Position of the name plate
     */
    void Calc(u8 alpha, const nw4r::math::VEC3& rPos);

    /**
     * @brief Draws the name plate and the player's icon
     *
     * @param alpha Alpha of the icon
     */
    void Draw(u8 alpha);

    /**
     * @brief Draws the skill history as a line with a drop shadow
     *
     * @param color Line color
     * @param x X position of the oldest point
     * @param y Y position of skill 0
     * @param width Width of the graph
     * @param height Height of 1000 skill points
     * @param num Number of points
     */
    void DrawGraph(GXColor color, f32 x, f32 y, f32 width, f32 height,
                   int num);

    /**
     * @brief Changes the skill level and shows the difference
     *
     * @param level New skill level
     */
    void SetSkillLevel(f32 level);

    /**
     * @brief Starts the timer that flips the "Pro" title if it changed
     *
     * @param delay Time before the title changes, in frames
     * @return Whether the title changed
     */
    BOOL StartProChange(int delay);

    /**
     * @brief Gets the current skill level
     */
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
     * @brief Sets the position of the newest point
     */
    void SetPointPos(f32 x, f32 y) {
        mPointPos.x = x;
        mPointPos.y = y;
        mPointPos.z = 0.0f;
    }

    /**
     * @brief Creates the highlight effect at the name plate
     */
    void CreateLightEffect();

private:
    RPSysLayout* mpLayout;       // at 0x0
    RPSysLytAnmObj* mpUpAnm;     // at 0x4
    RPSysLytAnmObj* mpEvenAnm;   // at 0x8
    RPSysLytAnmObj* mpDownAnm;   // at 0xC
    nw4r::lyt::Pane* mpRootPane; // at 0x10
    nw4r::lyt::Pane* mpArrowPane; // at 0x14
    nw4r::lyt::Pane* mpIconPane; // at 0x18
    RPSysLytTextBox* mpNameText; // at 0x1C
    RPSysLytTextBox* mpScoreText; // at 0x20
    //! Change in skill
    RPSysLytTextBox* mpDiffText; // at 0x24
    //! Shown until the skill changes
    RPSysLytTextBox* mpBlankText; // at 0x28

    int mPlayer;                // at 0x2C
    int mSkillDiff;             // at 0x30
    wchar_t mDiffString[128];   // at 0x34
    wchar_t mScoreString[128];  // at 0x134
    int mRank;                  // at 0x234
    int mProTimer;              // at 0x238
    BOOL mIsProUp;              // at 0x23C
    RPSysEffect* mpEffect;      // at 0x240
    nw4r::math::VEC3 mPointPos; // at 0x244
};

/**
 * @brief Skill level graph shown after a game
 * (RPSportsLytSkillGraph.cpp)
 */
class RPSportsLytSkillGraph : public RPSportsLayoutCursorBase {
public:
    /**
     * @brief Constructor
     */
    RPSportsLytSkillGraph();

    virtual void OnDecide(RPSportsLytButton* pButton); // at 0x8

    /**
     * @brief Loads the layouts from skill.arc
     *
     * @param pArchive Archive that holds skill.arc
     * @param pMessage Message resource
     */
    void Load(EGG::Archive* pArchive, RPSysMessage* pMessage);

    void Reset();
    void Calc();
    void Draw();

    /**
     * @brief Requests the graph to open
     */
    void Open();

    /**
     * @brief Gets a player's current skill level
     */
    f32 GetSkillLevel(int player);

    /**
     * @brief Changes a player's skill level
     */
    void SetSkillLevel(int player, f32 level);

private:
    enum {
        cFlag_Open = 1 << 0,     //!< The graph should be open
        cFlag_Opened = 1 << 1,   //!< The open animation was started
        cFlag_Finished = 1 << 2, //!< The current animation has finished
        cFlag_Button = 1 << 3,   //!< The button animation was started
    };

    static const int PLAYER_MAX = 4;

private:
    /**
     * @brief Ranks the players by skill level
     */
    void SortRank() DECOMP_DONT_INLINE;

    /**
     * @brief Tests whether the close animation has finished
     */
    BOOL IsHidden() {
        return !(mFlags & cFlag_Opened) && (mFlags & cFlag_Finished);
    }

    /**
     * @brief Tests whether no player is waiting for the title to change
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
    RPSysMessage* mpMessage;                 // at 0x20
    RPSysLayout* mpLayout;                   // at 0x24
    RPSysLytAnmObj* mpInAnm;                 // at 0x28
    RPSysLytAnmObj* mpOutAnm;                // at 0x2C
    //! Button fade-in, then the pane positions for 1 to 4 players
    RPSysLytAnmObj* mpButtonAnms[1 + PLAYER_MAX]; // at 0x30
    nw4r::lyt::Pane* mpScenePane;            // at 0x44
    nw4r::lyt::Pane* mpButtonPanes[3];       // at 0x48
    nw4r::lyt::Pane* mpLeftTopPane;          // at 0x54
    nw4r::lyt::Pane* mpRightBottomPane;      // at 0x58
    nw4r::lyt::Pane* mpLeftBottomPane;       // at 0x5C
    nw4r::lyt::Pane* mpPlayerPane;           // at 0x60
    nw4r::lyt::Pane* mpRankPanes[PLAYER_MAX]; // at 0x64
    RPSysLytTextBox* mpSkillText;            // at 0x74
    RPSysLytTextBox* mpProText;              // at 0x78
    RPSysLytTextBox* mpButtonTexts[2];       // at 0x7C
    u32 mFlags;                              // at 0x84
    RPSportsLytSkillGraphPlayer* mpPlayers[PLAYER_MAX]; // at 0x88
    int mPlayerNum;                          // at 0x98
    int mPointNum;                           // at 0x9C
    int mTimer;                              // at 0xA0
};

//! @}

#endif
