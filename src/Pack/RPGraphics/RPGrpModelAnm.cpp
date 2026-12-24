#include <Pack/RPGraphics.h>

RPGrpModelAnm::RPGrpModelAnm()
    : mFlags(0),
      unk54(1),
      mpBlendIndices(NULL),
      unk5C(0),
      mBlendFrameRemain(0.0f),
      mBlendFrameMax(0.0f) {}

/**
 * @brief Clears the animation state of all types
 */
void RPGrpModelAnm::Configure() {
    for (int i = 0; i < Anm_Max; i++) {
        mAnmNum[i] = 0;
        mPrevPlayIndex[i] = -1;
        mPlayIndex[i] = -1;
        mpAnmFlags[i] = 0;
    }
}

/**
 * @brief Makes room for the animations of a type
 *
 * @param anm Animation type
 * @param num Number of animations
 */
void RPGrpModelAnm::CreateBuffer(Anm anm, u16 num) {
    nw4r::g3d::AnmObj** ppAnmObjs = new nw4r::g3d::AnmObj*[num];
    mpAnmFlags[anm] = new u8[num];

    for (int i = 0; i < num; i++) {
        ppAnmObjs[i] = NULL;
        mpAnmFlags[anm][i] = 0;
    }

    mAnmNum[anm] = num;
    SetAnmObj(anm, ppAnmObjs);

    if (anm == Anm_Chr) {
        mpBlendIndices = new u8[num];

        for (int i = 0; i < num; i++) {
            mpBlendIndices[i] = 0;
        }
    }
}

void RPGrpModelAnm::Calc() {
    InternalCalc();
}

/**
 * @brief Makes an animation the current one of its type
 *
 * A joint or shape animation goes into slot 0 of the blender with full weight.
 * Another slot that held this animation is emptied, the rest stay as they are.
 *
 * This also ends the blend of the joint animations, whatever the type is. An
 * animation of another type leaves their weights at the last value.
 *
 * @param anm Animation type
 * @param idx Animation index
 * @param frame First frame
 * @return Always true
 */
bool RPGrpModelAnm::Start(Anm anm, u16 idx, f32 frame) {
    mPrevPlayIndex[anm] = mPlayIndex[anm];
    mPlayIndex[anm] = idx;

    mpAnmFlags[anm][idx] |= AnmFlag_Playing;

    SetFrame(anm, idx, frame);
    SetUpdateRate(anm, idx, 1.0f);

    mBlendFrameMax = 0.0f;
    mBlendFrameRemain = 0.0f;

    if (anm == Anm_Chr) {
        u8 blender = mpBlendIndices[idx];

        SetBlendAnm(anm, 0, idx);
        SetBlendWeight(anm, 0, 1.0f, blender);
    } else if (anm == Anm_Shp) {
        SetBlendAnm(anm, 0, idx);
        SetBlendWeight(anm, 0, 1.0f, 0);
    }

    return true;
}

/**
 * @brief Starts an animation at once, without a blend from the previous one
 *
 * @param anm Animation type
 * @param idx Animation index
 * @param frame First frame
 * @return Whether the animation was started
 */
bool RPGrpModelAnm::StartNoBlend(Anm anm, u16 idx, f32 frame) {
    bool success = Start(anm, idx, frame);

    if (anm == Anm_Chr) {
        RemoveBlendAnm(anm, 1, mpBlendIndices[idx]);
    }

    return success;
}

/**
 * @brief Starts an animation. A joint animation blends over from the previous
 * one.
 *
 * The new animation is in slot 0 of the blender and the previous one in slot 1.
 * UpdateFrame moves the weight from one to the other.
 *
 * @param anm Animation type
 * @param idx Animation index
 * @param blendFrames Length of the blend (in frames of the new animation, so
 * its update rate counts), or 0 for no blend
 * @param frame First frame
 * @return Whether the previous animation was a different one
 */
bool RPGrpModelAnm::StartBlend(Anm anm, u16 idx, f32 blendFrames, f32 frame) {
    StartNoBlend(anm, idx, frame);

    s16 prevIdx = mPrevPlayIndex[anm];

    if (idx != prevIdx) {
        mBlendFrameMax = blendFrames;
        mBlendFrameRemain = blendFrames;

        switch (anm) {
        case Anm_Chr: {
            if (blendFrames > 0.0f && prevIdx != -1) {
                SetBlendAnm(anm, 1, prevIdx);
                SetBlendWeight(anm, 1, 1.0f, 0);
            }

            break;
        }

        default: {
            break;
        }
        }

        return true;
    }

    return false;
}

/**
 * @brief Marks an animation as stopped
 *
 * @param anm Animation type
 * @param idx Animation index
 * @return Whether the animation was playing
 */
bool RPGrpModelAnm::Cancel(Anm anm, u16 idx) {
    bool success = mpAnmFlags[anm][idx] & AnmFlag_Playing;
    mpAnmFlags[anm][idx] &= ~AnmFlag_Playing;
    return success;
}

/**
 * @brief Prepares a slot of the blender for an animation. The implementation
 * then attaches the animation.
 *
 * An animation can only be in one slot, so it leaves the one that it was in.
 *
 * @param anm Animation type
 * @param slot Slot of the blender
 * @param idx Animation index
 * @return Animation that was in the slot (-1 if none)
 */
s16 RPGrpModelAnm::SetBlendAnm(Anm anm, u8 slot, u16 idx) {
    s16 prevIdx = GetBlendAnm(anm, slot, 0);

    if (prevIdx != idx) {
        s8 oldSlot = GetBlendIndex(anm, idx, 0);

        if (oldSlot != -1) {
            RemoveBlendAnm(anm, oldSlot, 0);
        }

        if (prevIdx != -1) {
            RemoveBlendAnm(anm, slot, 0);
        }

        mpAnmFlags[anm][idx] |= AnmFlag_PlayingG3D;
    }

    return prevIdx;
}

/**
 * @brief Finds the slot of the blender that holds an animation
 *
 * @param anm Animation type
 * @param idx Animation index
 * @param blender Index of the blender
 * @return Slot (-1 if the animation is in none)
 */
s8 RPGrpModelAnm::GetBlendIndex(Anm anm, AnmIdx idx, u8 blender) {
    for (int i = 0; i < 8; i++) {
        s16 blendAnm = GetBlendAnm(anm, i, blender);

        if (idx == blendAnm) {
            return i;
        }
    }

    return -1;
}

/**
 * @brief Marks an animation as registered
 */
void RPGrpModelAnm::InternalRegist(Anm anm, u16 idx) {
    mpAnmFlags[anm][idx] |= AnmFlag_Regist;
}
