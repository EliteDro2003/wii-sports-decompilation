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
 * @brief Draws a scene: its views, model scenes and draw objects
 *
 * Each RPSysScene owns one. The scene creates the views (CreateView3D and
 * CreateView2D), then calls Configure. There are two draw objects: the scene
 * itself, which draws its own objects in UserDraw, and its RPSysCommonObject.
 *
 * Rendering draws the views in the order of their IDs. For each view it goes
 * through several render passes, and calls UserDraw of every draw object in
 * each of them. A draw object asks GetCurrentViewID and GetDrawPass whether it
 * has something to draw. Models are not draw objects: RPGrpModel::Entry adds
 * them to a model scene, which a 3D view draws between RENDERPASS_DRAWBEFORE
 * and RENDERPASS_DRAW.
 */
class RPGrpRenderer {
public:
    /**
     * @brief Render passes
     *
     * The order in a 3D view is SYSDRAW, DRAWBEFORE, EFFECT_2, SVBEFORE, SV,
     * 3DOPA, 3DXLU, DRAW. The five in the middle run inside the model scene.
     * The order in a 2D view is SYSDRAW, DRAWBEFORE, DRAW2D, DRAW.
     *
     * SYSCALC, SYSDRAW and DRAWDONE do not set up the projection of a view.
     */
    enum RenderPassState {
        //! Once at the start of a frame, after the materials are calculated
        RENDERPASS_SYSCALC,
        //! First pass of a view, before it may clear its framebuffer area
        RENDERPASS_SYSDRAW,
        //! Before the contents of a view are drawn
        RENDERPASS_DRAWBEFORE,
        //! Last pass of a view
        RENDERPASS_DRAW,
        //! Once near the end of a frame, after all views
        RENDERPASS_DRAWDONE,
        //! Layouts of a 2D view
        RENDERPASS_DRAW2D,
        //! After the opaque models
        RENDERPASS_3DOPA,
        //! After the translucent models
        RENDERPASS_3DXLU,
        //! After the opaque models of draw group 2, before the shadow volumes
        RENDERPASS_SVBEFORE,
        //! Shadow volumes. Skipped when the scene has none or they are off.
        RENDERPASS_SV,
        //! After the opaque models of draw group 1, which come first
        RENDERPASS_EFFECT_2,
        //! No pass runs: between Begin and End, outside of the views
        RENDERPASS_BEGIN,
        //! No pass runs: after End, until the next pass
        RENDERPASS_END,
        //! A step of the model scene without a pass. Never the current pass.
        RENDERPASS_NULL,
    };

    //! Maximum number of renderer views
    static const int MAX_VIEW = 32;
    //! Model scene ID for views which don't draw one
    static const u8 DRAW_SCENE_NONE = 255;

    //! Number of calls of Rendering since Begin. Not read.
    static u8 sRendering;
    //! Current render pass
    static RenderPassState sRenderPass;

private:
    // NOTE: Names below are guesses.
    /**
     * @brief Renderer flags
     */
    enum EFlag {
        EFlag_Calc = 1 << 0, //!< Calculate the models. Always set.
    };

    /**
     * @brief Renderer state flags. They are not read.
     */
    enum EStateFlag {
        EStateFlag_Configured = 1 << 0, //!< Configure has linked the views
        EStateFlag_DoneDraw = 1 << 1,   //!< Rendering has finished once
    };

private:
    //! ID of the scene that owns the renderer. Not read.
    u16 mID; // at 0x0
    //! Renderer state flags
    u16 mStateFlags; // at 0x2
    //! Renderer flags
    u16 mFlags; // at 0x4
    //! Not read, its purpose is unknown
    GXColor mColor; // at 0x6

    //! First object in the draw list
    IRPGrpDrawObject* mpDrawObjHead; // at 0xC
    //! Last object in the draw list
    IRPGrpDrawObject* mpDrawObjTail; // at 0x10

    //! Views, by view ID (NULL for an ID that is not used)
    RPGrpView* mpDrawViews[MAX_VIEW]; // at 0x14
    //! First view in the list of the views, which goes by view ID
    RPGrpView* mpViewHead; // at 0x94

    //! Model manager
    RPGrpModelManager* mpModelManager; // at 0x98

public:
    /**
     * @brief Gets the currently active instance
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

    /**
     * @brief Gets a view by its ID (or NULL if it does not exist)
     */
    RPGrpView* GetView(int viewNo) const {
        return mpDrawViews[viewNo];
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
    /**
     * @brief Gets the current render pass (RenderPassState)
     */
    static s32 GetDrawPass() {
        return sRenderPass;
    }

    static void Initialize(u16 width, u16 height);
    static void SetClearColor(u8 r, u8 g, u8 b);

    static void Begin();
    static void End();
    static void StartDebugDraw();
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

    void CreateView3D(u8 viewNo, RPGrpCamera* pCamera, RPGrpScreen* pScreen);
    void CreateView2D(u8 viewNo, RPGrpScreen* pScreen);

    void Configure();

    void PreCalculate();
    void PostCalculate();
    void CalculateInPause();
    void CalculateBackground();

    void DrawDone();

    // NOTE: Name is a guess. Nothing calls it.
    void SetColor(const GXColor& rColor) {
        mColor = rColor;
    }

    void DrawObjects(RenderPassState pass) const;
    void DrawObjectsGX(RenderPassState pass) const;

private:
    RPGrpRenderer(EGG::Allocator* pAllocator, u16 id);

private:
    //! Color that the framebuffer is cleared to
    static GXColor sClearColor;

    //! Currently active instance
    static RPGrpRenderer* spCurrent;

    //! View currently being drawn
    static RPGrpView* spCurrentView;
    //! Screen currently being rendered to
    static RPGrpScreen* spCurrentScreen;
    //! Camera currently being rendered with
    static RPGrpCamera* spCurrentCamera;

    // NOTE: Name is a guess.
    //! ID of the view currently being drawn. After Rendering it is the last one
    //! that was drawn.
    static u8 sCurrentViewID;

public:
    // NOTE: Name is a guess.
    //! View matrix of the view currently being drawn
    static nw4r::math::MTX34 sViewMtx;
};

//! @}

#endif
