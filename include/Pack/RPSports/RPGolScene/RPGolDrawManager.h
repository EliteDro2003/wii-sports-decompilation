#ifndef RP_SPORTS_GOL_DRAW_MANAGER_H
#define RP_SPORTS_GOL_DRAW_MANAGER_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolDebugObject.h>

//! @addtogroup rp_gol
//! @{

// Forward declarations
class RPGolCameraBase;
class RPGrpScreen;
class RPGrpShadowTexture;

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
     * @name Values of RPGrpModel::SetPriorityOpa
     */
    /**@{*/
    static const u8 UNK3_FIELD;
    static const u8 UNK3_TREE;
    static const u8 UNK3_BALLOON;
    static const u8 UNK3_DEFAULT;
    /**@}*/

    /**
     * @name Values of RPGrpModel::SetPriorityXlu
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
     * @brief Loads the material settings (the name is a wrong early guess)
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
     * @name Cameras of the other views
     */
    /**@{*/
    void SetMapCamera(const RPGolCameraBase* pCamera);
    void SetBaseCamera(const RPGolCameraBase* pCamera);
    void SetSmallCamera(const RPGolCameraBase* pCamera);
    /**@}*/
    /**
     * @brief Copies the field of view of a camera to the main view
     */
    void SetFovy(RPGolCameraBase* pCamera);
    /**
     * @brief Copies the field of view of a camera to the small view
     */
    void SetSmallFovy(RPGolCameraBase* pCamera);

    /**
     * @brief Sets a shadow texture of the main view
     */
    void SetShadowTexture(int idx, RPGrpShadowTexture* pTexture);

    /**
     * @brief Gets the scale at which an area fits into the map
     *
     * @param width Width of the area
     * @param height Height of the area
     * @param scale Factor for both sizes
     * @param min Smallest result
     */
    f32 CalcMapScale(f32 width, f32 height, f32 scale, f32 min);
    void SetMapScale(f32 scale);
    /**
     * @brief Moves the map view to its layout pane
     */
    void PlaceMap();
    /**
     * @brief Moves the small view to its layout pane
     */
    void PlaceSmall();

    /**
     * @brief Tests whether the map and the small view are hidden
     */
    BOOL IsHideMap() const;

    /**
     * @brief Makes the next update set the alpha at once
     */
    void ResetAlpha();

    // NOTE: Name is a guess (RPGolTree).
    /**
     * @brief Lowers the target alpha of this frame
     *
     * @param alpha Highest alpha to allow
     */
    void LimitAlpha(int alpha) {
        if (alpha < mTargetAlpha) {
            mTargetAlpha = alpha;
        }
    }

    RPGrpScreen* GetMainScreen() const {
        return mpMainScreen;
    }
    // NOTE: Name is a guess.
    RPGrpScreen* GetMapScreen() const {
        return mpMapScreen;
    }
    // NOTE: Name is a guess.
    RPGrpScreen* GetBase2Screen() const {
        return mpBase2Screen;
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
