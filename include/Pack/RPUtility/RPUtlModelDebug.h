#ifndef RP_UTILITY_MODEL_DEBUG_H
#define RP_UTILITY_MODEL_DEBUG_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel/RP_DEBUG_STUB_1.h>
#include <Pack/RPUtility/RPUtlResourceManager.h>

#include <nw4r/math.h>

//! @addtogroup rp_utility
//! @{

// Forward declarations
class RPGrpModel;

// NOTE: No official symbols exist for this class. Names are guesses.

/**
 * @brief Model loaded from an RPUtlResourceManager archive
 */
class RPUtlModelDebug : public RP_DEBUG_STUB_1 {
public:
    RPUtlModelDebug();
    virtual ~RPUtlModelDebug(); // at 0x8

    /**
     * @brief Loads the model resource and constructs the model
     *
     * @param pFileName Resource file name
     * @param pModelName Model name in the resource file
     * @param archive Archive containing the resource file
     * @param typeOption Model type option
     * @param bufferOption Model buffer option
     * @return Resource handle
     */
    u16 Load(const char* pFileName, const char* pModelName,
             RPUtlResourceManager::EArchive archive, u32 typeOption,
             u32 bufferOption);

    /**
     * @brief Creates the model's bounding info
     */
    void CreateBoundingInfo();

    /**
     * @brief Sets the model's local matrix and base scale
     *
     * @param rScale Base scale
     * @param rMtx Local matrix
     */
    void SetMtx(const nw4r::math::VEC3& rScale,
                const nw4r::math::MTX34& rMtx);

    void UpdateFrame();
    void Calc();
    void Entry();

    RPGrpModel* GetModel() const {
        return mpModel;
    }

protected:
    RPGrpModel* mpModel; // at 0x4
};

//! @}

#endif
