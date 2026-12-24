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
 * @brief Drawing setup of golf: the screens, the views and the model scenes
 *
 * RPGolMain creates and owns it. The main view shows the course. The gauge,
 * the wind and the map have a view and a model scene each. The layouts use two
 * of the three 2D views. The map and the wind follow their panes in the layout.
 *
 * Models that can block the view (the player and the near trees) are in a layer
 * that is drawn with one common alpha. They lower it with LimitAlpha(), and
 * Calc() fades the layer to the lowest limit of the frame.
 */
class RPGolDrawManager : public RPGolDebugObject {
public:
    static void CreateInstance();
    static void DestroyInstance();
    static RPGolDrawManager* GetInstance() {
        return spInstance;
    }

    /**
     * @name Draw priorities of the opaque materials of a model
     * @details Values of RPGrpModel::SetPriorityOpa. In a draw group, lower
     * values are drawn first.
     */
    /**@{*/
    static const u8 OPA_FIELD;
    static const u8 OPA_TREE;
    static const u8 OPA_BALLOON;
    static const u8 OPA_DEFAULT;
    /**@}*/

    /**
     * @name Draw priorities of the translucent materials of a model
     * @details Values of RPGrpModel::SetPriorityXlu. Lower values are drawn
     * first.
     */
    /**@{*/
    static const u8 XLU_TARGET_WATER;
    static const u8 XLU_TARGET;
    static const u8 XLU_SKY;
    static const u8 XLU_DEFAULT;
    static const u8 XLU_TARGET_WAVE;
    static const u8 XLU_PIN;
    /**@}*/

    void LoadResource();
    void LoadModelMisc();
    void Calc();
    void UserDraw();
    void CreateLayout();

    /**
     * @name Cameras of the views
     */
    /**@{*/
    void SetCamera(const RPGolCameraBase* pCamera);
    void SetMapCamera(const RPGolCameraBase* pCamera);
    void SetGaugeCamera(const RPGolCameraBase* pCamera);
    void SetSmallCamera(const RPGolCameraBase* pCamera);
    /**@}*/
    void SetFovy(RPGolCameraBase* pCamera);
    void SetSmallFovy(RPGolCameraBase* pCamera);

    void SetShadowTexture(int idx, RPGrpShadowTexture* pTexture);

    f32 CalcMapScale(f32 width, f32 height, f32 scale, f32 min);
    void SetMapScale(f32 scale);
    void PlaceMap();
    void PlaceSmall();

    BOOL IsHideMap() const;

    void ResetAlpha();

    /**
     * @brief Limits the alpha of the player and the trees in this frame
     *
     * @param alpha Highest alpha to allow (0-255)
     */
    void LimitAlpha(int alpha) {
        if (alpha < mTargetAlpha) {
            mTargetAlpha = alpha;
        }
    }

    RPGrpScreen* GetMainScreen() const {
        return mpMainScreen;
    }
    RPGrpScreen* GetMapScreen() const {
        return mpMapScreen;
    }
    RPGrpScreen* GetGaugeScreen() const {
        return mpGaugeScreen;
    }
    RPGrpScreen* GetSmallScreen() const {
        return mpSmallScreen;
    }

private:
    virtual ~RPGolDrawManager(); // at 0x8

    RPGolDrawManager();

    void CreateScreen();
    void CreateView();

    RPGrpScreen* mpBaseScreen;  // at 0x4, screen of EView_Layout0
    RPGrpScreen* mpMainScreen;  // at 0x8
    RPGrpScreen* mpMapScreen;   // at 0xC
    RPGrpScreen* mpGaugeScreen; // at 0x10
    RPGrpScreen* mpSmallScreen; // at 0x14, screen of the wind
    int mAlpha;                 // at 0x18, alpha of the player and the trees
    int mTargetAlpha;           // at 0x1C, lowest limit of this frame
    bool mAlphaInit;            // at 0x20, false to skip the fade once

    static RPGolDrawManager* spInstance;
};

//! @}

#endif
