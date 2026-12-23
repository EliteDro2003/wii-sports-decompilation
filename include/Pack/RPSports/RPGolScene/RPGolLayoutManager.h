#ifndef RP_SPORTS_GOL_LAYOUT_MANAGER_H
#define RP_SPORTS_GOL_LAYOUT_MANAGER_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolDebugObject.h>

#include <egg/core.h>

#include <nw4r/math.h>

//! @addtogroup rp_gol
//! @{

// Forward declarations
class RPSysMessage;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Owner of every golf layout
 */
class RPGolLayoutManager : public RPGolDebugObject {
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
     */
    void Create(u8, u8, int, int, u8, int);
    void Reset();
    void Calc();
    void UserDraw(u8 view, int pass);

    /**
     * @name Panes that hold the map and the small view
     */
    /**@{*/
    int GetSmallWidth();
    int GetSmallHeight();
    nw4r::math::VEC2 GetSmallPos();
    nw4r::math::VEC2 GetMapPos();
    /**@}*/

private:
    virtual ~RPGolLayoutManager(); // at 0x8

    // TODO: not mapped yet
    char unk4[0xCC - 0x4]; // at 0x4

    static RPGolLayoutManager* spInstance;
};

//! @}

#endif
