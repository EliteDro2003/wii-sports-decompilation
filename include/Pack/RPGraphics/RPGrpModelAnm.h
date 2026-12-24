#ifndef RP_GRAPHICS_MODEL_ANM_H
#define RP_GRAPHICS_MODEL_ANM_H
#include <Pack/types_pack.h>

#include <Pack/RPGraphics/RPGrpModelResManager.h>

#include <egg/prim.h>

#include <nw4r/g3d.h>

//! @addtogroup rp_graphics
//! @{

// Forward declarations
class RPGrpModel;

/**
 * @brief Animations of a model, and which of them play
 *
 * RPGrpModel owns it, RPGrpModelAnmG3D is the implementation. For each type of
 * animation the user calls CreateBuffer with the number of animations, Regist
 * or RegistFromResFile for each of them, and then one of the Start functions.
 *
 * Joint and shape animations play through a blender with eight slots. Each slot
 * holds an animation and its weight.
 */
class RPGrpModelAnm {
public:
    /**
     * @brief Animation types
     */
    enum Anm {
        Anm_Chr,    //!< Joints
        Anm_Clr,    //!< Material colors
        Anm_TexPat, //!< Change of textures
        Anm_TexSrt, //!< Movement of textures
        Anm_Vis,    //!< Visibility of joints
        Anm_Shp,    //!< Vertices of shapes
        Anm_6,      //!< Not used by the game. Handled like Anm_Vis.
        Anm_7,      //!< Not used by the game. Handled like Anm_Vis.

        Anm_Max,
    };

    //! Animation index
    typedef u16 AnmIdx;

    /**
     * @brief What an animation does after its last frame
     */
    enum AnmPlayPolicy {
        AnmPlayPolicy_OneTime,
        AnmPlayPolicy_Loop,

        // The meaning of these is unknown. NW4R only has the first two.
        AnmPlayPolicy_2,
        AnmPlayPolicy_3,
        AnmPlayPolicy_4,

        AnmPlayPolicy_Max
    };

    /**
     * @brief Joints that an animation is bound to or released from
     */
    enum BindType {
        BindType_One,     //!< One joint
        BindType_Partial, //!< A joint and all joints below it

        BindType_Max
    };

protected:
    //! State flags
    u8 mFlags; // at 0x0

    //! Number of animations per type
    u16 mAnmNum[Anm_Max]; // at 0x2

    //! Animation of each type that was started last (-1 if none)
    s16 mPlayIndex[Anm_Max]; // at 0x12
    //! Animation of each type that was started before that (-1 if none)
    s16 mPrevPlayIndex[Anm_Max]; // at 0x22

    //! State of each animation (AnmFlag bits), per type
    u8* mpAnmFlags[Anm_Max]; // at 0x34

    u8 unk54; // set to 1, not read
    //! Index of the blender that each joint animation uses. It is always 0,
    //! because there is only one blender.
    u8* mpBlendIndices; // at 0x58
    u32 unk5C;          // set to 0, not read
    //! Frames left of the blend from the previous joint animation. Each update
    //! takes off the update rate of the new animation.
    f32 mBlendFrameRemain; // at 0x60
    //! Length of that blend (in frames)
    f32 mBlendFrameMax; // at 0x64

public:
    virtual void Configure(); // at 0x8

    // Callers pass a fourth argument (always 0 so far). Its use is unknown.
    virtual void Regist(Anm anm, u16 idx, RPGrpHandle handle,
                        u32 arg3 = 0) = 0; // at 0xC

    // Callers pass a fifth argument (always 0 so far). Its use is unknown.
    virtual void RegistFromResFile(Anm anm, u16 idx, RPGrpHandle handle,
                                   const char* pName,
                                   u32 arg4 = 0) = 0; // at 0x10

    virtual void RegistFromResFile(Anm anm, u16 idx, RPGrpHandle handle,
                                   u32 id) = 0; // at 0x14

    // In these functions the blender index has to be 0: there is only one.

    virtual s16 SetBlendAnm(Anm anm, u8 slot, u16 idx); // at 0x18

    /**
     * @brief Empties a slot of the blender
     *
     * @return Animation that was in the slot (-1 if none)
     */
    virtual s16 RemoveBlendAnm(Anm anm, u8 slot, u8 blender) = 0; // at 0x1C

    virtual void SetBlendWeight(Anm anm, u8 slot, f32 weight,
                                u8 blender) = 0; // at 0x20

    /**
     * @brief Gets the animation in a slot of the blender (-1 if none)
     */
    virtual s16 GetBlendAnm(Anm anm, u8 slot, u8 blender) = 0; // at 0x24

    virtual f32 GetBlendWeight(Anm anm, u8 slot, u8 blender) = 0; // at 0x28

    /**
     * @brief Limits a joint animation to one joint, or to a joint and all
     * joints below it
     */
    virtual void ReBindChrAnmNode(u16 idx, u16 nodeIdx,
                                  BindType type) = 0; // at 0x2C

    /**
     * @brief Takes one joint, or a joint and all joints below it, out of a
     * joint animation
     */
    virtual void ReleaseChrAnmNode(u16 idx, u16 nodeIdx,
                                   BindType type) = 0; // at 0x30

    virtual bool StartNoBlend(Anm anm, u16 idx, f32 frame = 0.0f); // at 0x34

    virtual bool StartBlend(Anm anm, u16 idx, f32 blendFrames = 0.0f,
                            f32 frame = 0.0f); // at 0x38

    virtual bool Cancel(Anm anm, u16 idx); // at 0x3C

    virtual bool Start(Anm anm, u16 idx, f32 frame = 0.0f); // at 0x40

    // The purpose of these two is unknown: they return 0 in RPGrpModelAnmG3D,
    // and nothing calls them.
    virtual f32 VF_0x44(UNKTYPE) = 0;
    virtual f32 VF_0x48(UNKTYPE) = 0;

    virtual int GetNumFrame(Anm anm, u16 idx) const = 0; // at 0x4C

    virtual AnmPlayPolicy GetAnmPlayPolicy(Anm anm,
                                           u16 idx) const = 0; // at 0x50

    virtual void SetFrame(Anm anm, u16 idx, f32 frame) = 0; // at 0x54

    virtual f32 GetFrame(Anm anm, u16 idx) const = 0; // at 0x58

    virtual void SetUpdateRate(Anm anm, u16 idx, f32 rate) = 0; // at 0x5C

    virtual f32 GetUpdateRate(Anm anm, u16 idx) const = 0; // at 0x60

    /**
     * @brief Sets whether joint rotations are blended as quaternions
     */
    virtual void SetEnableQuaternionBlend(bool enable) { // at 0x64
        if (enable) {
            mFlags |= Flag_EnableQuaternionBlend;
        } else {
            mFlags &= ~Flag_EnableQuaternionBlend;
        }
    }

#if defined(VERSION_RSPE01_00)
    virtual void Calc();
#elif defined(VERSION_RSPE01_01)
    void Calc();
#endif

    /**
     * @brief Sets whether the joint animations move the model
     */
    virtual void SetEnableChrAnm(bool enable) { // at 0x68
        if (!enable) {
            mFlags |= Flag_DisableChrAnm;
        } else {
            mFlags &= ~Flag_DisableChrAnm;
        }
    }

    /**
     * @brief Advances the blend from the previous joint animation. The frames
     * of the animations themselves are advanced by the scene object.
     */
    virtual void UpdateFrame() = 0; // at 0x6C

    // The purpose of these two is unknown: they are empty in RPGrpModelAnmG3D,
    // and nothing calls them.
    virtual void VF_0x70(UNKTYPE) = 0; // at 0x70
    virtual void VF_0x74(UNKTYPE) = 0; // at 0x74

    virtual nw4r::g3d::AnmObj* GetAnmObj(Anm anm, u16 idx) const = 0; // at 0x78

    void CreateBuffer(Anm anm, u16 num);

    s8 GetBlendIndex(Anm anm, AnmIdx idx, u8 blender);

    void InternalRegist(Anm anm, u16 idx);

    /**
     * @brief Gets the animation that was started last (negative if none)
     */
    s16 GetPlayIndex(Anm anm) const {
        return mPlayIndex[anm];
    }

    /**
     * @brief Starts an animation, unless it is already the current one
     *
     * @return Whether the animation was started
     */
    bool StartNoSame(Anm anm, AnmIdx idx, f32 frame = 0.0f) {
        if (mPlayIndex[anm] != idx) {
            return StartNoBlend(anm, idx, frame);
        }

        return false;
    }

    /**
     * @brief Blends over to an animation, unless it is already the current one
     *
     * @param blendFrames Length of the blend (in frames)
     * @return Whether the animation was started
     */
    bool StartBlendNoSame(Anm anm, AnmIdx idx, f32 blendFrames = 0.0f) {
        if (mPlayIndex[anm] != idx) {
            return StartBlend(anm, idx, blendFrames);
        }

        return false;
    }

    bool IsEnableQuaternionBlend() const {
        return mFlags & Flag_EnableQuaternionBlend;
    }

    // NOTE: Name is a guess (RPSportsWipeText3D).
    bool HasAnm(Anm anm) const {
        return mAnmNum[anm] != 0;
    }

    bool IsEnableChrAnm() const {
        return !(mFlags & Flag_DisableChrAnm);
    }

    /**
     * @brief Tests whether the blend from the previous animation still runs
     * (only joint animations have one)
     */
    bool IsBlending(Anm anm) const {
        if (anm == Anm_Chr) {
            return mBlendFrameRemain > 0.0f;
        }

        return false;
    }

protected:
    /**
     * @brief Bitflags
     */
    enum {
        Flag_EnableQuaternionBlend = 1 << 0,
        Flag_DisableChrAnm = 1 << 1,
    };

    /**
     * @brief State of one animation
     */
    enum {
        AnmFlag_PlayingG3D = 1 << 0, //!< Attached to the NW4R model
        AnmFlag_Playing = 1 << 1,    //!< Started, and not cancelled since
        AnmFlag_Regist = 1 << 2,     //!< Registered. Not read.
    };

protected:
    RPGrpModelAnm();
    virtual ~RPGrpModelAnm() {} // at 0x7C

    virtual void SetAnmObj(Anm anm,
                           nw4r::g3d::AnmObj** ppAnmObjs) = 0; // at 0x80
    virtual void InternalCalc() = 0;                           // at 0x84

    u16 GetAnmNum(Anm anm) const {
        return mAnmNum[anm];
    }
};

//! @}

#endif
