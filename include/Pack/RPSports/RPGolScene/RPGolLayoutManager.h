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
 * @brief Owner of the layouts that are shown during a game of Golf
 * @details A singleton of RPGolMain. The sequences open and close the layouts
 * with Show, and write the values to show into the shared RPGolLayoutArg
 * (GetArg). Each entry has two flags:
 * - isOpen: the wish of the game. The layout plays its in or out animation.
 * - isActive: the layout is updated and drawn. It stays set after isOpen is
 *   cleared, until the layout has closed.
 *
 * RPGolDrawManager also asks for the panes that hold the map and the wind.
 */
class RPGolLayoutManager {
public:
    //! Layouts, in the order in which they are updated and drawn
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
    void Create(u8 view, u8 unk5, int unkC4, int unkC8, u8 frontView,
                int effectScene);
    void Reset();
    void Calc();
    void UserDraw(u8 view, int pass);

    void Show(int layout, bool show);
    bool IsFinished(int layout);

    RPGolLayoutArg* GetArg() {
        return mpArg;
    }

    /**
     * @name Panes that hold the map and the small view with the wind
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
        bool isOpen;                 // at 0x4, whether it should be open
        bool isActive;               // at 0x5, whether it is updated and drawn
        int timer;                   // at 0x8, updates since it became active
    };

    //! Archives of the layouts
    enum EAccessor {
        EAccessor_Golf,
        EAccessor_PlayerIntro,
        EAccessor_Scorecard,
        EAccessor_Max
    };

private:
    RPGolLayoutManager();
    virtual ~RPGolLayoutManager(); // at 0x8

    u8 mView;                                        // at 0x4
    u8 unk5;                                         // at 0x5, never read
    u8 mFrontView;                                   // at 0x6
    Entry mEntries[ELayout_Max];                     // at 0x8
    RPSysLytResAccessor* mpAccessors[EAccessor_Max]; // at 0xB0
    RPGolLayoutArg* mpArg;                           // at 0xBC
    int mCurrent; // at 0xC0, layout that was opened last, or -1
    int unkC4;    // at 0xC4, never read
    int unkC8;    // at 0xC8, never read

    static RPGolLayoutManager* spInstance;
};

//! @}

#endif
