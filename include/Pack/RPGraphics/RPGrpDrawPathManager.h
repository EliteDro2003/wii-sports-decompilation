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
 * @brief Draw path manager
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
     */
    enum {
        ETiming_AfterSV = 4, // only used when the shadow volumes are enabled

        ETiming_Max = 6
    };

public:
    // NOTE: Names are guesses (RPGrpRenderer).
    /**
     * @brief Interface called for each draw path timing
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

    /**
     * @brief Gets the shadow texture draw path
     */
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

// NOTE: Not private, RPBoxGlove::UserDraw only matches when it reads the member
// without a getter.
public:
    u16 unkA;
    u16 unkC;
    RPGrpModelScene* mpModelScene; // at 0x10
    ICallback* mpCallback;         // at 0x14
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
