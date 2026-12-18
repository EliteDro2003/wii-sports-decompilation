#ifndef RP_UTILITY_KOKESHI_H
#define RP_UTILITY_KOKESHI_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel/RPSysKokeshi.h>

//! @addtogroup rp_utility
//! @{

// NOTE: No official symbols exist for this class. Names are guesses.

/**
 * @brief Mii avatar with helpers for sports scenes
 */
class RPUtlKokeshi : public RPSysKokeshi {
public:
    /**
     * @brief Constructor
     *
     * @param pGenInfo Mii generation parameters
     */
    explicit RPUtlKokeshi(const RPSysKokeshiGenInfo* pGenInfo);

    /**
     * @brief Destructor
     */
    virtual ~RPUtlKokeshi(); // at 0x8

    /**
     * @brief Loads the avatar's assets and applies the lightmap textures
     *
     * @param pOverloadInfo Overload parameters
     */
    void Load(const RPSysKokeshiOverloadInfo* pOverloadInfo);

    /**
     * @brief Creates bounding info for every part of the avatar
     */
    void CreateBoundingInfo();

    RPGrpModel* GetLeftHand();
    RPGrpModel* GetRightHand();

    /**
     * @brief Sets whether the body model uses reverse culling
     */
    void SetReverseCulling(BOOL reverse);

private:
    static f32 sBoundingScale;
};

//! @}

#endif
