#ifndef RP_SPORTS_GOL_DRAW_MANAGER_H
#define RP_SPORTS_GOL_DRAW_MANAGER_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolDebugObject.h>

//! @addtogroup rp_gol
//! @{

// Forward declarations
class RPGolCameraBase;
class RPGrpScreen;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Screens, views and draw passes of golf
 */
class RPGolDrawManager : public RPGolDebugObject {
public:
    static void CreateInstance();
    static void DestroyInstance();
    static RPGolDrawManager* GetInstance() {
        return spInstance;
    }

    /**
     * @name Draw priorities
     */
    /**@{*/
    static const u8 PRIO_3F74;
    static const u8 PRIO_3F75;
    static const u8 PRIO_3F76;
    static const u8 PRIO_3F77;
    static const u8 PRIO_3F78;
    static const u8 PRIO_3F79;
    static const u8 PRIO_3F7A;
    static const u8 PRIO_3F7B;
    static const u8 PRIO_3F7C;
    static const u8 PRIO_3F7D;
    /**@}*/

    void LoadResource();
    /**
     * @brief Loads the bloom settings
     */
    void LoadBloom();
    void Calc();
    void UserDraw();
    /**
     * @brief Creates the golf layouts (does not use the instance)
     */
    void CreateLayout();

    /**
     * @brief Sets the camera of the main view
     */
    void SetCamera(const RPGolCameraBase* pCamera);
    /**
     * @brief Makes the next update set the alpha at once
     */
    void ResetAlpha();

    RPGrpScreen* GetMainScreen() const {
        return mpMainScreen;
    }

private:
    virtual ~RPGolDrawManager(); // at 0x8

    RPGolDrawManager();

    /**
     * @brief Creates the screens
     */
    void CreateScreen();
    /**
     * @brief Creates the views
     */
    void CreateView();

    RPGrpScreen* mpBaseScreen;  // at 0x4
    RPGrpScreen* mpMainScreen;  // at 0x8
    RPGrpScreen* mpMapScreen;   // at 0xC
    RPGrpScreen* mpBase2Screen; // at 0x10
    RPGrpScreen* mpSmallScreen; // at 0x14, 80x64
    int mAlpha;                 // at 0x18
    int mTargetAlpha;           // at 0x1C
    bool mAlphaInit;            // at 0x20

    static RPGolDrawManager* spInstance;
};

//! @}

#endif
