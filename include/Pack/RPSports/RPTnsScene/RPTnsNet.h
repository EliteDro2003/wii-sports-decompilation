#ifndef RP_SPORTS_TNS_NET_H
#define RP_SPORTS_TNS_NET_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPTnsScene/RPTnsObjBase.h>

//! @addtogroup rp_tns
//! @{

// Forward declarations
class RPUtlModel;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Tennis net with its two posts
 *
 * @details RPTnsObjManager owns the nets: one for the court of the game, and on
 * the training court one more for the court on each side. The wall practice has
 * none.
 *
 * The net hangs over Z = 0. Only its animation moves: for a collision it is a
 * plane that is lower in the middle.
 */
class RPTnsNet : public RPTnsObjBase {
public:
    /**
     * @brief Part of the net that a ball touches
     */
    enum EPart {
        EPart_None,
        EPart_Top,  //!< The upper edge
        EPart_Side, //!< The front or the back
    };

    /**
     * @brief Animations, named after their resources
     */
    enum EAnm {
        EAnm_Back,  //!< Hit by a ball from the far end
        EAnm_Front, //!< Hit by a ball from the near end

        EAnm_Max
    };

public:
    RPTnsNet(int idx);
    virtual ~RPTnsNet(); // at 0x8

    virtual void LoadResource();                            // at 0x10
    virtual void Calc();                                    // at 0x1C
    virtual void CalcModel();                               // at 0x24
    virtual void CollideBall(RPTnsBall* pBall, int isReal); // at 0x34

    void StartAnm(int end, f32 rate);

    int CollideNet(const nw4r::math::VEC3* pPos, f32 radius,
                   nw4r::math::VEC3* pNormal, f32* pDepth) const;

private:
    BOOL CollidePost(const nw4r::math::VEC3* pPostPos,
                     const nw4r::math::VEC3* pPos, f32 radius,
                     nw4r::math::VEC3* pNormal, f32* pDepth) const;

private:
    RPUtlModel* mpModel; // at 0x8
    f32 mPosX;           // at 0xC, center of the court
    int mType;           // at 0x10, RPTnsConfig::EFieldType
};

//! @}

#endif
