#ifndef RP_SPORTS_GOL_SEQUENCE_MANAGER_H
#define RP_SPORTS_GOL_SEQUENCE_MANAGER_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolDebugObject.h>
#include <Pack/RPSports/RPGolScene/RPGolTypes.h>

//! @addtogroup rp_gol
//! @{

// Forward declarations
class RPGolPhaseBase;
class RPGolSequenceDebug;
class RPGolSequenceNearpin;
class RPGolSequenceOnepat;
class RPGolSequenceStroke;
class RPGolSequenceTarget;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Owner of the sequence of every golf mode
 */
class RPGolSequenceManager : public RPGolDebugObject {
public:
    static void CreateInstance();
    static void DestroyInstance();
    static RPGolSequenceManager* GetInstance() {
        return spInstance;
    }

    void LoadResource();
    void Reset();
    void Calc();

    /**
     * @brief Changes to another phase on the next frame
     */
    static void SetNext(RPGolPhaseBase* pPhase);
    /**
     * @brief Sets the points of a shot in the target practice
     *
     * @param rPos Position of the ball
     * @param score Points
     * @param target Index of the target
     */
    static void HitTarget(const RPGolVec3& rPos, int score, int target);

    /**
     * @name Guide
     * @details Message about the controls. It opens at the start of a shot for
     * new players, or when the player holds nothing for a while.
     */
    /**@{*/
    /**
     * @brief Starts to wait for the player
     *
     * @param open Whether to open the message at once for new players
     */
    // NOTE: The compiler would inline this into Reset
    static void StartGuide(bool open) DECOMP_DONT_INLINE;
    static void CalcGuide();
    static BOOL IsGuideEnd();
    static BOOL IsGuideIdle();
    /**@}*/

    /**
     * @name Frames since the last shot has ended
     */
    /**@{*/
    static void ResetFrame();
    static int GetFrame();
    /**@}*/

    // NOTE: The accessors have no symbols. Names are guesses.
    RPGolSequenceDebug* GetDebug() const {
        return mpDebug;
    }
    RPGolSequenceStroke* GetStroke() const {
        return mpStroke;
    }
    RPGolSequenceOnepat* GetOnepat() const {
        return mpOnepat;
    }
    RPGolSequenceNearpin* GetNearpin() const {
        return mpNearpin;
    }
    RPGolSequenceTarget* GetTarget() const {
        return mpTarget;
    }

private:
    /**
     * @brief State of the guide
     */
    enum EGuide {
        EGuide_Idle,    //!< Counts the frames without a button
        EGuide_AButton, //!< The A Button is shown in the layout
        EGuide_Release, //!< The A Button was held and released once
        EGuide_Open,    //!< The message opens on this frame
        EGuide_Message, //!< The message is open
        EGuide_End,     //!< The message closes
    };

private:
    virtual ~RPGolSequenceManager(); // at 0x8

    RPGolSequenceManager();

    RPGolSequenceDebug* mpDebug;     // at 0x4
    RPGolSequenceStroke* mpStroke;   // at 0x8
    RPGolSequenceOnepat* mpOnepat;   // at 0xC
    RPGolSequenceNearpin* mpNearpin; // at 0x10
    RPGolSequenceTarget* mpTarget;   // at 0x14
    RPGolPhaseBase* mpCurrent;       // at 0x18
    RPGolPhaseBase* mpNext;          // at 0x1C
    int mFrame;                      // at 0x20
    int mGuideTimer;                 // at 0x24
    bool mIsGuideOpen;               // at 0x28, argument of StartGuide
    int mGuideState;                 // at 0x2C, see EGuide

    static RPGolSequenceManager* spInstance;
};

//! @}

#endif
