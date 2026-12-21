#ifndef RP_SPORTS_COMMON_KOKESHI_HEAD_H
#define RP_SPORTS_COMMON_KOKESHI_HEAD_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>

#include <egg/math.h>
#include <nw4r/math.h>

//! @addtogroup rp_sports
//! @{

/**
 * @brief Mii (kokeshi) that is drawn from a free transform, as in the menus
 * @details RPSysMenuKokeshiMgr creates these (0xF8 bytes each).
 */
class RPSportsKokeshiHead : public RPSysKokeshi, public IRPSysHostIOSocket {
public:
    enum {
        EFlag_Entry = 1 << 0, //!< Queue the models for drawing in Calc
    };

public:
    /**
     * @brief Constructor
     *
     * @param pGenInfo Mii generation parameters
     */
    explicit RPSportsKokeshiHead(const RPSysKokeshiGenInfo* pGenInfo);

    /**
     * @brief Destructor
     */
    virtual ~RPSportsKokeshiHead(); // at 0x8

    /**
     * @brief Resets the transform to identity and unit scale
     */
    void Reset();

    /**
     * @brief Positions the models and queues them for drawing
     *
     * @param front Whether to use the front draw group
     */
    void Calc(bool front);

    /**
     * @brief Sets the body transform and model scale
     *
     * @param rMtx Body transform
     * @param rScale Model scale
     */
    void SetMtx(const EGG::Matrix34f& rMtx, const nw4r::math::VEC3& rScale);

private:
    u32 mFlags;                // at 0xB8
    nw4r::math::VEC3 mScale;   // at 0xBC
    EGG::Matrix34f mMtx;       // at 0xC8
};

//! @}

#endif
