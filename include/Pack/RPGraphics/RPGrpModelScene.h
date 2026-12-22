#ifndef RP_GRAPHICS_MODEL_SCENE_H
#define RP_GRAPHICS_MODEL_SCENE_H
#include <Pack/types_pack.h>

#include <Pack/RPGraphics/RPGrpModel.h>

#include <egg/gfxe.h>

//! @addtogroup rp_graphics
//! @{

// Forward declarations
class RPGrpCamera;
class RPGrpDrawPathManager;
class RPGrpFogManager;
class RPGrpLightManager;
class RPGrpProjectionObject;
class RPGrpScreen;

/**
 * @brief Model rendering scene
 *
 * @note Most member names are guesses.
 */
class RPGrpModelScene {
public:
    //! Maximum number of projection objects (one for each renderer view)
    static const int MAX_PROJECTION = 32;

private:
    /**
     * @brief Draw group timing
     */
    enum EDrawGroup {
        EDrawGroup_0,
        EDrawGroup_1,
        EDrawGroup_2,
        EDrawGroup_Max
    };

    /**
     * @brief Scene flags
     */
    enum EFlag {
        EFlag_HasModel = 1 << 0,  //!< The scene has at least one model
        EFlag_Dither = 1 << 2,    //!< Use dithering
        EFlag_3 = 1 << 3,         // TODO: Set but never read here
        EFlag_ListEmpty = 1 << 4, //!< The draw lists are empty
    };

    /**
     * @brief Linked list of models to draw
     */
    struct DrawList {
        RPGrpModel* pHead; // at 0x0
        RPGrpModel* pTail; // at 0x4

        void Clear() {
            pTail = NULL;
            pHead = NULL;
        }

        void Append(RPGrpModel* pModel) {
            if (pTail != NULL) {
                pTail->SetEntryNext(pModel);
            } else {
                pHead = pModel;
            }

            pTail = pModel;
        }
    };

private:
    //! Number of draw lists
    u8 mDrawListNum; // at 0x0
    //! Number of renderer views
    u8 mViewNum; // at 0x1
    //! Index of the next camera to use
    u8 mCameraIdx; // at 0x2
    //! Scene flags
    u8 mFlags; // at 0x3

    //! Opaque priority of each draw group
    u8* mpPriorityOpa; // at 0x4
    //! Translucent priority of each draw group
    u8* mpPriorityXlu; // at 0x8

    //! Light manager
    RPGrpLightManager* mpLightManager; // at 0xC
    //! Fog manager
    RPGrpFogManager* mpFogManager; // at 0x10
    //! Draw path manager
    RPGrpDrawPathManager* mpDrawPathManager; // at 0x14

    //! Projection objects
    RPGrpProjectionObject* mpProjectionObjects[MAX_PROJECTION]; // at 0x18

    //! NW4R scene root
    nw4r::g3d::ScnRoot* mpScnRoot; // at 0x98
    //! Scene renderer
    EGG::ScnRenderer* mpScnRenderer; // at 0x9C
    //! Draw lists
    DrawList* mpDrawLists; // at 0xA0

    //! Allocator used for model scenes
    static EGG::Allocator* spAllocator;

public:
    /**
     * @brief Does nothing in this version
     */
    static void CalculateBackgroundAll();

    /**
     * @brief Sets the allocator used for model scenes
     */
    static void SetAllocator(EGG::Allocator* pAllocator) {
        spAllocator = pAllocator;
    }

    /**
     * @brief Constructor
     *
     * @param pathFlags Draw paths to create (see RPGrpDrawPathManager)
     * @param viewNum Number of renderer views
     * @param pLightManager Light manager (or NULL to create a new one)
     * @param pFogManager Fog manager (or NULL to create a new one)
     */
    RPGrpModelScene(u32 pathFlags, u8 viewNum, RPGrpLightManager* pLightManager,
                    RPGrpFogManager* pFogManager);

    /**
     * @brief Destructor
     */
    virtual ~RPGrpModelScene(); // at 0x8

    /**
     * @brief Calculates the animation and world matrices of this scene
     */
    virtual void CalcView(); // at 0xC
    /**
     * @brief Builds the NW4R scene from this scene's draw lists
     */
    virtual void CalcDrawList(); // at 0x10
    /**
     * @brief Draws this scene
     */
    virtual void Draw(); // at 0x14
    /**
     * @brief Finishes drawing this scene
     */
    virtual void DrawFinish(); // at 0x18
    /**
     * @brief Sets up the projection matrix, ambient lights, and fog
     */
    virtual void setupEnvironment() const; // at 0x1C
    /**
     * @brief Applies a model's draw group and priority
     *
     * @param pModel Target model
     */
    virtual void setDrawPriority(RPGrpModel* pModel); // at 0x20

    /**
     * @brief Empties the draw lists
     */
    void ClearDrawList();

    /**
     * @brief Calculates the vertices and materials of this scene
     */
    void g_calc_background();

    /**
     * @brief Calculates this scene for a renderer view
     *
     * @param pCamera View camera
     * @param pScreen View screen
     */
    void DrawPrepare(const RPGrpCamera* pCamera, const RPGrpScreen* pScreen);

    /**
     * @brief Attaches a projection object to its view
     */
    void AttachProjectionObject(RPGrpProjectionObject* pObject);
    /**
     * @brief Detaches a projection object from its view
     */
    void DetachProjectionObject(RPGrpProjectionObject* pObject);

    /**
     * @brief Appends a model to the draw list
     */
    void AppendModel(RPGrpModel* pModel);

    RPGrpLightManager* GetLightManager() const {
        return mpLightManager;
    }
    RPGrpFogManager* GetFogManager() const {
        return mpFogManager;
    }
    RPGrpDrawPathManager* GetDrawPathManager() const {
        return mpDrawPathManager;
    }
    EGG::ScnRenderer* GetScnRenderer() const {
        return mpScnRenderer;
    }

private:
    /**
     * @brief Clears the draw lists for the first time
     */
    void InitDrawList();
};

//! @}

#endif
