#ifndef RP_GRAPHICS_VIEW_H
#define RP_GRAPHICS_VIEW_H
#include <Pack/types_pack.h>

#include <nw4r/math.h>

#include <revolution/GX.h>

//! @addtogroup rp_graphics
//! @{

// Forward declarations
class RPGrpCamera;
class RPGrpScreen;

/**
 * @brief Base class of a view: an area of the screen, with a camera and
 * settings for what is drawn there
 *
 * RPGrpRenderer creates the views for a scene and draws them in the order of
 * their IDs. Views may overlap: a later one draws over an earlier one. After
 * the scene has calculated its objects, the renderer calls Calc. In each frame
 * that it draws, it calls PrepareDraw and Draw, and PrepareDrawGX before each
 * render pass that needs a projection.
 *
 * RPGrpViewRender3D draws a model scene. RPGrpViewRender2D is for layouts,
 * which the renderer and its draw objects draw themselves.
 */
class RPGrpView {
public:
    /**
     * @brief View class type
     */
    enum EType {
        EType_Render3D, //!< RPGrpViewRender3D
        EType_Render2D, //!< RPGrpViewRender2D
    };

    /**
     * @brief Projection type
     */
    enum EProjType {
        EProjType_Persp, //!< Perspective
        EProjType_Ortho, //!< Orthographic
        EProjType_Max,
    };

    /**
     * @brief Tests whether objects are outside of the view of a perspective
     * camera
     *
     * All views share one instance. Its planes belong to the perspective view
     * that ran Calc or PrepareDraw last. So a perspective view has its own
     * planes from its PrepareDraw until the next view.
     */
    class Clipper {
    private:
        // Side planes in view-space. All go through the camera, so a normal is
        // enough. The normals point out of the view.
        nw4r::math::VEC3 mLeft;   // at 0x0
        nw4r::math::VEC3 mTop;    // at 0xC
        nw4r::math::VEC3 mRight;  // at 0x18
        nw4r::math::VEC3 mBottom; // at 0x24

        //! Not used. As large as two more planes, maybe near and far (guess).
        char unk30[0x48 - 0x30];

    public:
        /**
         * @brief Destructor
         */
        virtual ~Clipper() {} // at 0x8

        void Calc(const RPGrpScreen* pScreen) DECOMP_DONT_INLINE;

        bool Clip(const RPGrpScreen* pScreen, const nw4r::math::VEC3& rPos,
                  f32 radius);
    };

    /**
     * @brief Blur and color effect over the area of a view
     *
     * ClearBuffer draws it, before the view's own contents. So it changes what
     * the earlier views have drawn. The default settings change nothing.
     */
    class ScreenEffect {
    private:
        //! Color that the screen is multiplied by (white: no change)
        GXColor mColorMultiply; // at 0x0
        //! Color that is added to the screen (black: no change)
        GXColor mColorAdd; // at 0x4
        //! Color that is blended over the screen (alpha 0: no change)
        GXColor mColorBlend; // at 0x8

        //! How far the two copies of the screen are moved to the left and to
        //! the right, in pixels of the half-size capture
        f32 mBlurOffset; // at 0xC
        //! Opacity of the blurred screen (0: no blur)
        u8 mBlurAlpha; // at 0x10

    public:
        ScreenEffect();

        /**
         * @brief Destructor
         */
        virtual ~ScreenEffect() {} // at 0x8

        void Draw(const RPGrpScreen* pScreen);

        /**
         * @brief Sets the color that the screen is multiplied by
         */
        void SetColorMultiply(const GXColor& rColor) {
            mColorMultiply = rColor;
        }

        /**
         * @brief Sets the color that is added to the screen
         */
        void SetColorAdd(const GXColor& rColor) {
            mColorAdd = rColor;
        }

        /**
         * @brief Sets the color that is blended over the screen
         */
        void SetColorBlend(const GXColor& rColor) {
            mColorBlend = rColor;
        }

        /**
         * @brief Sets how far the blur moves its two copies of the screen
         *
         * @param offset Distance, in pixels of the half-size capture
         */
        void SetBlurOffset(f32 offset) {
            mBlurOffset = offset;
        }

        /**
         * @brief Sets the opacity of the blurred screen
         */
        void SetBlurAlpha(u8 alpha) {
            mBlurAlpha = alpha;
        }

        /**
         * @brief Tests whether the multiply or blend color changes the screen
         *
         * @note The name is a guess. The original tests green twice and never
         * blue. That does no harm in Boxing, the only user: its multiply color
         * is a grey.
         */
        BOOL IsColor() const {
            return mColorMultiply.r != 255 || mColorMultiply.g != 255 ||
                   mColorMultiply.g != 255 || mColorBlend.a != 0;
        }
    };

protected:
    /**
     * @brief Renderer view flags
     */
    enum {
        //! The view is on. The renderer skips a view without this flag.
        EFlag_SysCalc = 1 << 0,
        //! ClearBuffer clears the color
        EFlag_FillBufferColor = 1 << 1,
        //! ClearBuffer clears the alpha
        EFlag_FillBufferAlpha = 1 << 2,
        //! ClearBuffer clears the depth
        EFlag_FillBufferDepth = 1 << 3,
        //! Draw the model scene (3D view), or the layouts and effects (2D view)
        EFlag_SysDraw = 1 << 4,

        //! Draw the effects that sample the framebuffer
        EFlag_CaptureEfb = 1 << 5,

        //! Draw the effects in the model scene of a 3D view
        EFlag_DrawEffect = 1 << 9,
    };

protected:
    //! View ID, which is also its place in the drawing order
    u8 mViewNo; // at 0x0
    //! ID of the model scene (3D view) and of the effects that the view draws
    u8 mDrawScene; // at 0x1
    char unk2[0x4 - 0x2]; // not used

    //! Renderer view flags
    u16 mFlags; // at 0x4

    //! Projection type
    EProjType mProjType; // at 0x8
    //! Framebuffer clear color
    GXColor mClearColor; // at 0xC

    //! Area and projection of the view (NULL: the root screen)
    RPGrpScreen* mpScreen; // at 0x10
    //! Next view in the renderer's list
    RPGrpView* mpNext; // at 0x14
    //! Effect over the earlier views (NULL: none)
    ScreenEffect* mpScreenEffect; // at 0x18

private:
    //! Clipper of all views
    static Clipper sClipper;

    //! Number of model scene IDs. Set by the renderer, but not read.
    static u8 sDrawSceneMax;

public:
    explicit RPGrpView(u8 no);

    /**
     * @brief Destructor
     */
    virtual ~RPGrpView() {} // at 0x8

    /**
     * @brief Gets the type of this view
     */
    virtual EType GetType() const = 0; // at 0xC

    /**
     * @brief Attaches a new camera to this view
     *
     * @param pCamera New camera
     * @return Previously attached camera
     */
    virtual RPGrpCamera* AttachCamera(RPGrpCamera* /* pCamera */) { // at 0x10
        return NULL;
    }

    /**
     * @brief Gets the camera currently attached to this view
     */
    virtual RPGrpCamera* GetCamera() const { // at 0x14
        return NULL;
    }

    virtual void Configure();   // at 0x18
    virtual void Calc();        // at 0x1C
    virtual void PrepareDraw(); // at 0x20

    /**
     * @brief Draws the contents of the view
     */
    virtual void Draw() = 0; // at 0x24

    virtual void PrepareDrawGX(); // at 0x28

    void CreateScreenEffect();
    void ClearBuffer();

    RPGrpScreen* AttachScreen(RPGrpScreen* pScreen);

    void SetProjectionGX() const;

    void GetWorldToScreen(nw4r::math::VEC3* pScreenPos,
                          const nw4r::math::VEC3& rWorldPos) const;
    void GetScreenToWorld(nw4r::math::VEC3* pWorldPos,
                          const nw4r::math::VEC2& rScreenPos) const;

    RPGrpScreen* GetEnableScreen() const;
    RPGrpCamera* GetEnableCamera() const;

    bool Clip(const nw4r::math::VEC3& rPos, f32 radius) const;

    /**
     * @brief Sets the model scene and the effects that the view draws
     *
     * @param scene Model scene ID
     */
    void SetDrawScene(u8 scene) {
        mDrawScene = scene;
    }

    // NOTE: Names are guesses (RPSportsWipeText3D).
    void EnableSysCalc() {
        mFlags |= EFlag_SysCalc;
    }
    void DisableSysCalc() {
        mFlags &= ~EFlag_SysCalc;
    }

    // NOTE: Name is a guess (RPSportsLogoModel).
    void EnableFillBufferDepth() {
        mFlags |= EFlag_FillBufferDepth;
    }

    // NOTE: Names are guesses (RPBoxScene).
    void DisableSysDraw() {
        mFlags &= ~EFlag_SysDraw;
    }
    void EnableCaptureEfb() {
        mFlags |= EFlag_CaptureEfb;
    }
    void DisableDrawEffect() {
        mFlags &= ~EFlag_DrawEffect;
    }

    // NOTE: Names are guesses (RPBsbDrawManager).
    void EnableDrawEffect() {
        mFlags |= EFlag_DrawEffect;
    }
    void DisableCaptureEfb() {
        mFlags &= ~EFlag_CaptureEfb;
    }
    void EnableFillBufferColor() {
        mFlags |= EFlag_FillBufferColor;
    }
    void SetClearColor(GXColor color) {
        mClearColor = color;
    }

    // NOTE: Names below are guesses (RPGrpRenderer).

    /**
     * @brief Tests whether the view draws effects that sample the framebuffer
     */
    bool IsCaptureEfb() const {
        return mFlags & EFlag_CaptureEfb;
    }
    /**
     * @brief Tests whether the model scene of a 3D view draws effects
     */
    bool IsDrawEffect() const {
        return mFlags & EFlag_DrawEffect;
    }

    /**
     * @brief Gets the ID of this view
     */
    u8 GetViewNo() const {
        return mViewNo;
    }
    /**
     * @brief Gets the ID of the model scene and the effects
     */
    u8 GetDrawScene() const {
        return mDrawScene;
    }

    RPGrpView* GetNext() const {
        return mpNext;
    }
    void SetNext(RPGrpView* pView) {
        mpNext = pView;
    }

    /**
     * @brief Tests whether the view is on
     */
    bool IsSysCalc() const {
        return mFlags & EFlag_SysCalc;
    }

    /**
     * @brief Tests whether the view draws its model scene or its layouts
     */
    bool IsSysDraw() const {
        return mFlags & EFlag_SysDraw;
    }

    /**
     * @brief Gets this view's projection type
     */
    EProjType GetProjType() const {
        return mProjType;
    }

    /**
     * @brief Sets this view's projection type
     */
    void SetProjType(EProjType type) {
        mProjType = type;
    }

    /**
     * @brief Gets this view's framebuffer clear color
     */
    GXColor GetClearColor() const {
        return mClearColor;
    }

    /**
     * @brief Gets the screen attached to this view (or NULL)
     */
    RPGrpScreen* GetScreen() const {
        return mpScreen;
    }

    /**
     * @brief Gets the effect over the earlier views (or NULL)
     */
    ScreenEffect* GetScreenEffect() const {
        return mpScreenEffect;
    }

    /**
     * @brief Sets the number of model scene IDs, which nothing reads
     */
    static void SetDrawSceneMax(u8 max) {
        sDrawSceneMax = max;
    }
};

//! @}

#endif
