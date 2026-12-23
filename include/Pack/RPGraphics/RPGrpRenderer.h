#ifndef RP_GRAPHICS_RENDERER_H
#define RP_GRAPHICS_RENDERER_H
#include <Pack/types_pack.h>

#include <Pack/RPGraphics/RPGrpCamera.h>
#include <Pack/RPGraphics/RPGrpViewRender3D.h>

#include <egg/core.h>

#include <nw4r/math.h>

#include <revolution/GX.h>

//! @addtogroup rp_graphics
//! @{

// Forward declarations
class IRPGrpDrawObject;
class RPGrpCamera;
class RPGrpModelManager;
class RPGrpScreen;
class RPGrpView;

/**
 * @brief Rendering engine
 */
class RPGrpRenderer {
public:
    enum RenderPassState {
        RENDERPASS_SYSCALC,
        RENDERPASS_SYSDRAW,
        RENDERPASS_DRAWBEFORE,
        RENDERPASS_DRAW,
        RENDERPASS_DRAWDONE,
        RENDERPASS_DRAW2D,
        RENDERPASS_3DOPA,
        RENDERPASS_3DXLU,
        RENDERPASS_SVBEFORE,
        RENDERPASS_SV,
        RENDERPASS_EFFECT_2,
        RENDERPASS_BEGIN,
        RENDERPASS_END,
        RENDERPASS_NULL,
    };

    //! Maximum number of renderer views
    static const int MAX_VIEW = 32;
    //! Model scene ID for views which don't draw one
    static const u8 DRAW_SCENE_NONE = 255;

    //! Number of times rendering has started this frame
    static u8 sRendering;
    static RenderPassState sRenderPass;

private:
    // NOTE: Names below are guesses.
    /**
     * @brief Renderer flags
     */
    enum EFlag {
        EFlag_Calc = 1 << 0, //!< Calculate models
    };

    /**
     * @brief Renderer state flags
     */
    enum EStateFlag {
        EStateFlag_Configured = 1 << 0, //!< The view list has been created
        EStateFlag_DoneDraw = 1 << 1,   //!< Rendering has finished
    };

private:
    //! Renderer ID
    u16 mID; // at 0x0
    //! Renderer state flags
    u16 mStateFlags; // at 0x2
    //! Renderer flags
    u16 mFlags; // at 0x4
    //! Default color
    GXColor mColor; // at 0x6

    //! First object in the draw list
    IRPGrpDrawObject* mpDrawObjHead; // at 0xC
    //! Last object in the draw list
    IRPGrpDrawObject* mpDrawObjTail; // at 0x10

    //! Renderer views
    RPGrpView* mpDrawViews[MAX_VIEW]; // at 0x14
    //! First view in the view list
    RPGrpView* mpViewHead; // at 0x94

    //! Model manager
    RPGrpModelManager* mpModelManager; // at 0x98

public:
    /**
     * @brief Gets the currently active manager instance
     */
    static RPGrpRenderer* GetCurrent() {
        return spCurrent;
    }

    /**
     * @brief Gets the view currently being rendered to
     */
    static RPGrpView* GetCurrentView() {
        return spCurrentView;
    }

    RPGrpView* GetView(int idx) const {
        return mpDrawViews[idx];
    }

    /**
     * @brief Gets the screen currently being rendered to
     */
    static RPGrpScreen* GetCurrentScreen() {
        return spCurrentScreen;
    }

    /**
     * @brief Gets the camera currently being rendered with
     */
    static RPGrpCamera* GetCurrentCamera() {
        return spCurrentCamera;
    }

    static u8 GetCurrentViewID() {
        return sCurrentViewID;
    }
    static s32 GetDrawPass() {
        return sRenderPass;
    }

    /**
     * @brief Initializes the graphics system
     *
     * @param width Framebuffer width
     * @param height Framebuffer height
     */
    static void Initialize(u16 width, u16 height);

    /**
     * @brief Sets the color used to clear the display
     *
     * @param r Red channel
     * @param g Green channel
     * @param b Blue channel
     */
    static void SetClearColor(u8 r, u8 g, u8 b);

    /**
     * @brief Sets up a GX context for rendering
     */
    static void Begin();
    static void End();

    static void StartDebugDraw();

    /**
     * @brief Resets the GX state before drawing 2D layouts
     */
    static void BeginDraw2D();

    static RPGrpRenderer* Construct(EGG::Allocator* pAllocator, u16 id);

    /**
     * @brief Destructor
     */
    virtual ~RPGrpRenderer() {} // at 0x8

    void Rendering();
    void Destruct();
    void BecomeCurrent();

    void AppendDrawObject(IRPGrpDrawObject* pObject);
    void AppendDrawObject(IRPGrpDrawObject& rObject) {
        AppendDrawObject(&rObject);
    }

    /**
     * @brief Creates a view of a 3D scene
     *
     * @param viewNo View ID
     * @param pCamera View camera (or NULL to use the default camera)
     * @param pScreen View screen (or NULL to use the root screen)
     */
    void CreateView3D(u8 viewNo, RPGrpCamera* pCamera, RPGrpScreen* pScreen);
    /**
     * @brief Creates a view for 2D layouts
     *
     * @param viewNo View ID
     * @param pScreen View screen (or NULL to use the root screen)
     */
    void CreateView2D(u8 viewNo, RPGrpScreen* pScreen);

    /**
     * @brief Links all views once they have been created
     */
    void Configure();

    void PreCalculate();
    void PostCalculate();
    void CalculateInPause();
    void CalculateBackground();

    /**
     * @brief Runs the last render pass, after the frame has been drawn
     */
    void DrawDone();

    // NOTE: Name is a guess.
    void SetColor(const GXColor& rColor) {
        mColor = rColor;
    }

    /**
     * @brief Draws all objects
     *
     * @param pass Render pass
     */
    void DrawObjects(RenderPassState pass) const;
    /**
     * @brief Sets up the current view and draws all objects
     *
     * @param pass Render pass
     */
    void DrawObjectsGX(RenderPassState pass) const;

private:
    /**
     * @brief Constructor
     *
     * @param pAllocator Allocator for the model manager
     * @param id Renderer ID
     */
    RPGrpRenderer(EGG::Allocator* pAllocator, u16 id);

private:
    //! Color used to clear the display
    static GXColor sClearColor;

    //! Allocator used for model-related allocations
    static RPGrpRenderer* spCurrent;

    //! View currently being rendered to
    static RPGrpView* spCurrentView;
    //! Screen currently being rendered to
    static RPGrpScreen* spCurrentScreen;
    //! Camera currently being rendered with
    static RPGrpCamera* spCurrentCamera;

    // NOTE: Name is a guess.
    //! ID of the view currently being drawn
    static u8 sCurrentViewID;

public:
    // NOTE: Name is a guess.
    //! View matrix of the view currently being drawn
    static nw4r::math::MTX34 sViewMtx;
};

//! @}

#endif
