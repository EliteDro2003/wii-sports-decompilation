#ifndef RP_SPORTS_COMMON_BODY_MANAGER_H
#define RP_SPORTS_COMMON_BODY_MANAGER_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>

//! @addtogroup rp_sports
//! @{

/**
 * @brief Bodies and clothes of the Miis in the Sports Pack
 * @details RPSysResourceManager creates one and gives it to
 * RPSysKokeshiManager. RPSysKokeshi asks it for the files and texture names
 * when it creates a Mii, and for the joints that hold the head and the hands.
 *
 * The user of a Mii picks a body type and a clothes type. The tables in the
 * source file show what each type is.
 */
class RPSportsBodyManager : public IRPSysKokeshiBodyManager {
public:
    RPSportsBodyManager();

    virtual ~RPSportsBodyManager(); // at 0x2C

    virtual u16 GetFriendClothesStartIndex(); // at 0x8
    virtual u16 GetFriendClothesIndexRange(); // at 0xC

    virtual const char* GetBodyFileName(u16 bodyType,
                                        RFLSex sex); // at 0x10

    virtual u16 GetBodyModelIndex(u16 bodyType, RFLSex sex, u32 height,
                                  u32 build); // at 0x14

    virtual const char* GetClothesFileName(); // at 0x18

    virtual void GetClothesName(u16 clothesType, RFLSex sex,
                                const char** ppNameA,
                                const char** ppNameB); // at 0x1C

    virtual void GetHeadJointMtx(u16 bodyType, RPGrpModel* pBodyModel,
                                 EGG::Matrix34f* pMtx); // at 0x20

    virtual void GetLeftHandJointMtx(u16 bodyType, RPGrpModel* pBodyModel,
                                     EGG::Matrix34f* pMtx); // at 0x24
    virtual void GetRightHandJointMtx(u16 bodyType, RPGrpModel* pBodyModel,
                                      EGG::Matrix34f* pMtx); // at 0x28

private:
    //! First clothes type of the friends. All types from here on are for them
    static const u16 FRIEND_CLOTHES_START;
};

//! @}

#endif
