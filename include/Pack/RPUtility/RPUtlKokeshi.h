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
    explicit RPUtlKokeshi(const RPSysKokeshiGenInfo* pGenInfo);
    virtual ~RPUtlKokeshi(); // at 0x8

    void Load(const RPSysKokeshiOverloadInfo* pOverloadInfo);
    void CreateBoundingInfo();

    RPGrpModel* GetLeftHand();
    RPGrpModel* GetRightHand();
    void SetReverseCulling(BOOL reverse);

private:
    //! Scale of all the bounds that CreateBoundingInfo makes
    static f32 sBoundingScale;
};

//! @}

#endif
