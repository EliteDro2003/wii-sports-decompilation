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

    // NOTE: The meaning of the two model fields is not known. The names come
    // from the units that use each value.

    /**
     * @name Values of RPGrpModel::SetUnk3
     */
    /**@{*/
    static const u8 UNK3_FIELD;
    static const u8 UNK3_TREE;
    static const u8 UNK3_BALLOON;
    static const u8 UNK3_DEFAULT;
    /**@}*/

    /**
     * @name Values of RPGrpModel::SetUnk4
     */
    /**@{*/
    static const u8 UNK4_TARGET0;
    static const u8 UNK4_TARGET1;
    static const u8 UNK4_SKY;
    static const u8 UNK4_DEFAULT;
    static const u8 UNK4_TARGET4;
    static const u8 UNK4_PIN;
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
     * @brief Sets the camera of the map view
     */
    void SetMapCamera(const RPGolCameraBase* pCamera);
    void fn_802949D0(const RPGolCameraBase* pCamera); // static camera
    void fn_802949B4(const RPGolCameraBase* pCamera); // tilt camera

    // NOTE: These two set the angle of a view to the angle of the camera.
    void fn_80294900(const RPGolCameraBase* pCamera); // main view
    void fn_8029484C(const RPGolCameraBase* pCamera); // tilt camera

    /**
     * @brief Gets the scale at which an area fits in the map screen
     *
     * @param width Width of the area
     * @param height Height of the area
     * @param margin Factor for the size of the area
     * @param min Lower limit
     */
    f32 GetMapScale(f32 width, f32 height, f32 margin, f32 min);
    void SetMapScale(f32 scale);

    /**
     * @brief Makes the next update set the alpha at once
     */
    void ResetAlpha();

    RPGrpScreen* GetMainScreen() const {
        return mpMainScreen;
    }
    RPGrpScreen* GetSmallScreen() const {
        return mpSmallScreen;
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
