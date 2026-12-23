#ifndef RP_SPORTS_GOL_LAYOUT_MANAGER_H
#define RP_SPORTS_GOL_LAYOUT_MANAGER_H
#include <Pack/types_pack.h>

#include <egg/core.h>

#include <nw4r/math.h>

//! @addtogroup rp_gol
//! @{

// Forward declarations
class RPGolLayoutArg;
class RPSportsLayoutBase;
class RPSysLytResAccessor;
class RPSysMessage;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Owner of every golf layout
 */
class RPGolLayoutManager {
public:
    enum ELayout {
        ELayout_PlayerChange,
        ELayout_PlayerRecord,
        ELayout_ShotInfo,
        ELayout_HoleOutText,
        ELayout_HoleDemo,
        ELayout_TargetPoint,
        ELayout_ShotNumber,
        ELayout_StartPoint,
        ELayout_GiveUp,
        ELayout_LiePinTA,
        ELayout_Scorecard,
        ELayout_BwgGlfScorecard,
        ELayout_Challenge,
        ELayout_Explain,
        ELayout_Max
    };

public:
    static void CreateInstance();
    static void DestroyInstance();
    static RPGolLayoutManager* GetInstance() {
        return spInstance;
    }

    void LoadResource(EGG::Archive* pLocalArchive, EGG::Archive* pStaticArchive,
                      RPSysMessage* pMessage);
    /**
     * @brief Creates the layouts
     *
     * @param view View that draws the layouts
     * @param unk5 Not used
     * @param unkC4 Not used
     * @param unkC8 Not used
     * @param frontView View that draws the parts over the map
     * @param effectView View that draws the effects of the layouts
     */
    void Create(u8 view, u8 unk5, int unkC4, int unkC8, u8 frontView,
                int effectView);
    void Reset();
    void Calc();
    void UserDraw(u8 view, int pass);

    /**
     * @brief Shows or hides a layout
     */
    void Show(int layout, bool show);
    /**
     * @brief Tests whether a layout has finished, and closes the pop-ups that
     * have
     *
     * @param layout Layout, or -1 for the last one shown
     */
    bool IsFinished(int layout);

    RPGolLayoutArg* GetArg() {
        return mpArg;
    }

    /**
     * @name Panes that hold the map and the small view
     */
    /**@{*/
    int GetSmallWidth() const;
    int GetSmallHeight() const;
    nw4r::math::VEC2 GetSmallPos() const;
    nw4r::math::VEC2 GetMapPos() const;
    /**@}*/

private:
    //! Layout and its state
    struct Entry {
        RPSportsLayoutBase* pLayout; // at 0x0
        bool isOpen;                 // at 0x4
        bool isActive;               // at 0x5
        int timer;                   // at 0x8
    };

    enum EAccessor {
        EAccessor_Golf,
        EAccessor_PlayerIntro,
        EAccessor_Scorecard,
        EAccessor_Max
    };

private:
    RPGolLayoutManager();
    virtual ~RPGolLayoutManager(); // at 0x8

    u8 mView;                                     // at 0x4
    u8 unk5;                                      // at 0x5
    u8 mFrontView;                                // at 0x6
    Entry mEntries[ELayout_Max];                  // at 0x8
    RPSysLytResAccessor* mpAccessors[EAccessor_Max]; // at 0xB0
    RPGolLayoutArg* mpArg;                        // at 0xBC
    int mCurrent;                                 // at 0xC0
    int unkC4;                                    // at 0xC4
    int unkC8;                                    // at 0xC8

    static RPGolLayoutManager* spInstance;
};

//! @}

#endif
