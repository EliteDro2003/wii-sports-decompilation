#ifndef RP_SPORTS_BOX_GLOVE_H
#define RP_SPORTS_BOX_GLOVE_H
#include <Pack/types_pack.h>

#include <nw4r/math.h>

//! @addtogroup rp_box
//! @{

// Forward declarations
class RPBoxBoxer;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Models of a boxer
 */
class RPBoxGlove {
public:
    RPBoxGlove(RPBoxBoxer* pBoxer);
    virtual ~RPBoxGlove(); // at 0x8

    virtual void VF_0xC();  // at 0xC
    virtual void VF_0x10(); // at 0x10
    virtual void VF_0x14(); // at 0x14
    virtual void VF_0x18(); // at 0x18

    // NOTE: The names of these are guesses from what RPBoxBoxer does
    void LoadResource();
    void CreateModel();
    void Reset();
    void Calc();
    void CalcMtx();

    /**
     * @brief Gets the matrix of a joint near the head (guess)
     */
    void GetMtx(nw4r::math::MTX34* pMtx) const;

    void StoreReplay(u16 index);
    void ApplyReplay(f32 index);

    /**
     * @brief Draws into the face shadow texture (guess)
     */
    void DrawShadow();
    void UserDraw();

public:
    RPBoxBoxer* mpBoxer; // at 0x4
    char unk8[0x28 - 0x8];
    u8 unk28;            // at 0x28, index for RPBoxMiiManager::GetBoxId
    char unk29[0x84 - 0x29];
};

// TODO: Name this. An arm stores the number of the sandbag that it hit here.
extern "C" u16 lbl_804BF978;

//! @}

#endif
