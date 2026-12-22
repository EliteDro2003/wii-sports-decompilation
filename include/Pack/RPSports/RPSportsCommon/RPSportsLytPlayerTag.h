#ifndef RP_SPORTS_COMMON_LYT_PLAYER_TAG_H
#define RP_SPORTS_COMMON_LYT_PLAYER_TAG_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPSportsCommon/RPSportsStateMachine.h>
#include <Pack/RPUtility/RPUtlLytFrameBase.h>

#include <egg/math.h>

//! @addtogroup rp_sports
//! @{

// Forward declarations
class RPSysLayout;
class RPSysLytAnmObj;
namespace nw4r {
namespace lyt {
class Pane;
}
} // namespace nw4r

// NOTE: Only the class name is official (from upstream's unit name). The
// other names are guesses.

/**
 * @brief Player name tag on the player select screen
 * (playerSelect_03.brlyt)
 * @details RPSportsLytPlayerNumSelect creates one for each player.
 */
class RPSportsLytPlayerTag : public RPUtlLytFrameBase {
public:
    enum EState {
        EState_Hidden, //!< Not drawn
        EState_Shown,  //!< Drawn and updated
    };

public:
    /**
     * @brief Constructor
     *
     * @param player Player index
     */
    RPSportsLytPlayerTag(int player);

    virtual void Load(EGG::Archive* pArchive); // at 0x8
    virtual void Reset();                       // at 0xC
    virtual void Calc();                        // at 0x10
    virtual void Draw();                        // at 0x14

    /**
     * @brief Shows (true) or hides (false) the tag
     */
    void SetShow(bool show);

    /**
     * @brief Sets the position of the tag
     */
    void SetPosition(const EGG::Vector2f& rPos) {
        mPos = rPos;
    }

    /**
     * @brief Gets the pane that marks where the player's Mii is drawn
     */
    nw4r::lyt::Pane* Get3DPane() const {
        return mp3DPane;
    }

private:
    void EnterShown();
    void CalcShown();

private:
    RPSportsStateMachine<RPSportsLytPlayerTag>* mpStateMachine; // at 0x8
    EGG::Vector2f mPos;                                         // at 0xC
    int mPlayer;                                                // at 0x14
    RPSysLayout* mpLayout;                                      // at 0x18
    RPSysLytAnmObj* mpLampAnm[4];                               // at 0x1C
    nw4r::lyt::Pane* mpNamePane;                                // at 0x2C
    nw4r::lyt::Pane* mp3DPane;                                  // at 0x30
};

//! @}

#endif
