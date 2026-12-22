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
 * @brief Tennis net
 */
class RPTnsNet : public RPTnsObjBase {
public:
    /**
     * @brief Part of the net that a ball touches
     */
    enum EPart {
        EPart_None,
        EPart_Top,
        EPart_Side,
    };

public:
    /**
     * @brief Constructor
     *
     * @param idx Which court the net is on (0 is the middle one)
     */
    RPTnsNet(int idx);
    virtual ~RPTnsNet(); // at 0x8

    virtual void LoadResource();                           // at 0x10
    virtual void Calc();                                   // at 0x1C
    virtual void CalcModel();                              // at 0x24
    virtual void CollideBall(RPTnsBall* pBall, int isReal); // at 0x34

    /**
     * @brief Moves the net like a ball hit it
     *
     * @param end End of the court that the ball came from
     * @param rate Speed of the animation
     */
    void StartAnm(int end, f32 rate);

    /**
     * @brief Tests a sphere against the net, without the posts
     *
     * @param pPos Position, relative to the center of the net
     * @param radius Radius
     * @param[out] pNormal Direction from the net to the sphere
     * @param[out] pDepth How deep the sphere is in the net
     * @return Part of the net (see EPart)
     */
    int CollideNet(const nw4r::math::VEC3* pPos, f32 radius,
                   nw4r::math::VEC3* pNormal, f32* pDepth) const;

private:
    /**
     * @brief Tests a sphere against one of the posts
     *
     * @param pPostPos Position of the top of the post
     * @param pPos Position of the sphere
     * @param radius Radius of the sphere
     * @param[out] pNormal Direction from the post to the sphere
     * @param[out] pDepth How deep the sphere is in the post
     * @return Whether they touch
     */
    BOOL CollidePost(const nw4r::math::VEC3* pPostPos,
                     const nw4r::math::VEC3* pPos, f32 radius,
                     nw4r::math::VEC3* pNormal, f32* pDepth) const;

private:
    RPUtlModel* mpModel; // at 0x8
    f32 mPosX;           // at 0xC
    int mType;           // at 0x10, RPTnsConfig::EFieldType
};

//! @}

#endif
