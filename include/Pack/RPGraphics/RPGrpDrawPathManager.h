#ifndef RP_GRAPHICS_DRAW_PATH_MANAGER_H
#define RP_GRAPHICS_DRAW_PATH_MANAGER_H
#include <Pack/types_pack.h>

#include <egg/gfxe.h>

//! @addtogroup rp_graphics
//! @{

// Forward declarations
class RPGrpDrawPathBloom;
class RPGrpDrawPathDOF;
class RPGrpDrawPathHDR;
class RPGrpDrawPathLightMap;
class RPGrpDrawPathShadowTexture;
class RPGrpDrawPathSV;
class RPGrpDrawPathXluSnap;
class RPGrpModelScene;

/**
 * @brief Creates the draw paths of a model scene and gives access to them
 *
 * A draw path is an extra step in the rendering of a scene, such as shadow
 * volumes or bloom. RPGrpModelScene owns the manager. The manager also puts
 * itself into the draw order of the scene, once per timing, so that the
 * renderer can draw objects without a model in between (see ICallback).
 */
class RPGrpDrawPathManager : public EGG::IScnProc {
public:
    /**
     * @brief Flags to enable draw path types with Construct
     */
    enum {
        EFlag_DrawPathLightMap = 1 << 0,
        EFlag_DrawPathShadowTexture = 1 << 1,
        EFlag_DrawPathXluSnap = 1 << 2,
        EFlag_DrawPathSV = 1 << 3,
        EFlag_DrawPathHDR = 1 << 4,
        EFlag_DrawPathBloom = 1 << 5,
        EFlag_DrawPathDOF = 1 << 6,
    };

    // NOTE: Names are guesses.
    /**
     * @brief Timings at which the callback draws
     *
     * They are indices into the table of the constructor, which gives the place
     * of each timing in the draw order.
     */
    enum {
        //! Objects draw their shadow volumes here. The shadow volume path has
        //! one step just before and one after. Skipped when it is off.
        ETiming_SV = 4,

        ETiming_Max = 6
    };

public:
    // NOTE: Names are guesses (RPGrpRenderer).
    /**
     * @brief Interface called for each timing, implemented by RPGrpRenderer
     */
    class ICallback {
    public:
        /**
         * @brief Destructor
         */
        virtual ~ICallback() {} // at 0x8

        /**
         * @brief Draws a timing
         *
         * @param idx Timing index
         */
        virtual void DrawProc(u16 idx) = 0; // at 0xC

        //! Empty in RPGrpRenderer and not called. Its purpose is unknown.
        virtual void VF_0x10() = 0; // at 0x10
    };

public:
    static RPGrpDrawPathManager* Construct(u32 pathFlags,
                                           RPGrpModelScene* pModelScene);

    virtual ~RPGrpDrawPathManager() override {} // at 0x8

    virtual void scnProcDraw(u16 idx) override; // at 0xC

    RPGrpDrawPathLightMap* GetDrawPathLightMap() const {
        return mpDrawPathLightMap;
    }

    void SetCallback(ICallback* pCallback) {
        mpCallback = pCallback;
    }

    RPGrpDrawPathShadowTexture* GetDrawPathShadowTexture() const {
        return mpDrawPathShadowTexture;
    }

    RPGrpDrawPathXluSnap* GetDrawPathXluSnap() const {
        return mpDrawPathXluSnap;
    }

    // NOTE: Names below are guesses (RPTnsDrawManager, RPGolPhaseBase).
    RPGrpDrawPathSV* GetDrawPathSV() const {
        return mpDrawPathSV;
    }
    RPGrpDrawPathBloom* GetDrawPathBloom() const {
        return mpDrawPathBloom;
    }
    RPGrpDrawPathDOF* GetDrawPathDOF() const {
        return mpDrawPathDOF;
    }

private:
    RPGrpDrawPathManager(u32 pathFlags, RPGrpModelScene* pModelScene);

// MATCH: Not private, because RPBoxGlove::UserDraw has to read
// mpDrawPathXluSnap without a getter.
public:
    u16 unkA;                                            // not used
    u16 unkC;                                            // set to 1, not read
    RPGrpModelScene* mpModelScene;                       // at 0x10
    ICallback* mpCallback;                               // at 0x14
    RPGrpDrawPathLightMap* mpDrawPathLightMap;           // at 0x18
    RPGrpDrawPathShadowTexture* mpDrawPathShadowTexture; // at 0x1C
    RPGrpDrawPathXluSnap* mpDrawPathXluSnap;             // at 0x20
    RPGrpDrawPathSV* mpDrawPathSV;                       // at 0x24
    RPGrpDrawPathHDR* mpDrawPathHDR;                     // at 0x28
    RPGrpDrawPathBloom* mpDrawPathBloom;                 // at 0x2C
    RPGrpDrawPathDOF* mpDrawPathDOF;                     // at 0x30
};

//! @}

#endif
