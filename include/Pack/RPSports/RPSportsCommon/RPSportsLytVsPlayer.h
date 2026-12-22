#ifndef RP_SPORTS_COMMON_LYT_VS_PLAYER_H
#define RP_SPORTS_COMMON_LYT_VS_PLAYER_H
#include <Pack/types_pack.h>

#include <egg/core.h>
#include <nw4r/lyt.h>

//! @addtogroup rp_sports
//! @{

// Forward declarations
class RPSysLayout;
class RPSysLytAnmObj;
class RPSysMessage;

// NOTE: Only the class name is official (from upstream's unit name). The
// other names are guesses.

/**
 * @brief "Player versus player" introduction (spVsPlayer_00.brlyt)
 * @details RPSportsBaseScene creates it (0x78 bytes). Baseball and Boxing open
 * it before a match. It shows both players' names, skill levels and remote
 * lamps until a player presses the A button.
 */
class RPSportsLytVsPlayer {
public:
    enum EState {
        EState_Closed, //!< Hidden
        EState_Open,   //!< Setting up the text and starting the animation
        EState_Wait,   //!< Waiting for the A button
        EState_End,    //!< The A button was pressed
    };

    enum EPane {
        EPane_Unk0,
        EPane_Unk1,
        EPane_LampL,    //!< N_lampL_00
        EPane_LampL0,   //!< P_lampL_00
        EPane_LampL1,   //!< P_lampL_01
        EPane_LampL2,   //!< P_lampL_02
        EPane_LampL3,   //!< P_lampL_03
        EPane_LampR,    //!< N_lampR_00
        EPane_LampR0,   //!< P_lampR_00
        EPane_LampR1,   //!< P_lampR_01
        EPane_LampR2,   //!< P_lampR_02
        EPane_LampR3,   //!< P_lampR_03
        EPane_BaseR0,   //!< P_baseR_00
        EPane_BaseR1,   //!< P_baseR_01
        EPane_WBaseR,   //!< P_wbaseR_00
        EPane_LevelR,   //!< T_levelR_00

        EPane_Max
    };

    //! Number of remote lamps for each player
    static const int LAMP_NUM = 4;

public:
    /**
     * @brief Constructor
     */
    RPSportsLytVsPlayer();

    /**
     * @brief Loads the layout from spVsPlayer.arc
     *
     * @param pArchive Archive holding spVsPlayer.arc
     * @param pMessage Message resource
     */
    void Init(EGG::Archive* pArchive, RPSysMessage* pMessage);

    /**
     * @brief Hides the layout
     */
    void Reset();

    /**
     * @brief Updates the layout
     */
    void Calc();

    /**
     * @brief Draws the layout if it is shown
     */
    void Draw();

    /**
     * @brief Opens the layout if it is closed
     */
    void Open();

    /**
     * @brief Tests whether a player has pressed the A button
     */
    bool IsEnd() const;

    /**
     * @brief Sets the opponent for a one-player game
     *
     * @param cpu Index in RPSportsCpuData (negative for the second player)
     */
    void SetCpu(int cpu);

    /**
     * @brief Sets how long the layout stays on screen after the A button
     *
     * @param time Time, in frames
     */
    void SetEndTime(f32 time) {
        mEndTime = time;
    }

private:
    /**
     * @brief Sets up one player's remote lamps
     *
     * @param player Player index
     * @param pane Pane that holds the player's lamps
     * @param show Whether to show the lamps
     */
    void SetLamp(int player, int pane, bool show);

    /**
     * @brief Sets the players' names
     *
     * @param skill Skill level of the right player
     */
    void SetName(f32 skill);

    /**
     * @brief Sets the players' skill levels
     *
     * @return Skill level of the right player
     */
    f32 SetLevel();

private:
    RPSysMessage* mpMessage;            // at 0x0
    RPSysLayout* mpLayout;              // at 0x4
    RPSysLytAnmObj* mpAnmIn;            // at 0x8
    RPSysLytAnmObj* mpAnmOn;            // at 0xC
    RPSysLytAnmObj* mpAnmOff;           // at 0x10
    RPSysLytAnmObj* mpAnmP2;            // at 0x14
    RPSysLytAnmObj* mpAnmCpu;           // at 0x18
    nw4r::lyt::Pane* mpPanes[EPane_Max]; // at 0x1C
    u8 _5C[0x64 - 0x5C];                // at 0x5C
    int mState;                         // at 0x64
    int mCpu;                           // at 0x68
    f32 mTimer;                         // at 0x6C
    f32 mEndTime;                       // at 0x70
    bool mIsDraw;                       // at 0x74
};

//! @}

#endif
