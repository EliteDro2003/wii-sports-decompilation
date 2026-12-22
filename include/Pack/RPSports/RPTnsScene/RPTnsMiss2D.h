#ifndef RP_SPORTS_TNS_MISS_2D_H
#define RP_SPORTS_TNS_MISS_2D_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPTnsScene/RPTnsLytBase.h>
#include <Pack/RPSports/RPTnsScene/RPTnsObjPool.h>

#include <nw4r/math.h>

//! @addtogroup rp_tns
//! @{

// NOTE: Only the class name RPTnsMiss2D is official (from the unit name). The
// other names are guesses.

/**
 * @brief Text that points at a position on the court, in one view
 */
class RPTnsMiss2DItem : public RPTnsLytBase {
public:
    RPTnsMiss2DItem();

    virtual void OnLoadResource() override; // at 0xC
    virtual void OnReset() override;        // at 0x10
    virtual void OnUpdate() override;       // at 0x18
    virtual void OnDraw() override;         // at 0x1C

    /**
     * @brief Resets the text and sets its position
     *
     * @param viewNo View number
     * @param rPos Position to point at
     * @param pTarget Position to follow, or NULL to stay at the first one
     * @param message Index of the text
     * @param time Frames to show the text for, or a negative number to keep it
     */
    inline void Setup(int viewNo, const nw4r::math::VEC3& rPos,
                      const nw4r::math::VEC3* pTarget, int message, int time);

    void Show() {
        mFlags |= EFlag_Show;
    }
    void Hide() {
        mFlags &= ~EFlag_Show;
    }

    void SetPool(RPTnsObjPool<RPTnsMiss2DItem>* pPool) {
        mpPool = pPool;
    }

private:
    enum {
        EFlag_Show = 1 << 0,     //!< The text should be visible
        EFlag_Finished = 1 << 2, //!< Set on reset, never tested
    };

    RPSysLayout* mpLayout;                 // at 0x8
    nw4r::lyt::Pane* mpPaneRoot;           // at 0xC
    RPSysLytTextBox* mpTexts[2];           // at 0x10
    nw4r::math::VEC3 mPos;                 // at 0x18
    int mViewNo;                           // at 0x24
    u32 mFlags;                            // at 0x28
    RPTnsObjPool<RPTnsMiss2DItem>* mpPool; // at 0x2C
    int mTime;                             // at 0x30
    const nw4r::math::VEC3* mpTarget;      // at 0x34
};

/**
 * @brief Text that tells why a point ended, such as a ball that was out
 */
class RPTnsMiss2D : public RPTnsLytBase {
public:
    RPTnsMiss2D();

    virtual void OnLoadResource() override; // at 0xC
    virtual void OnReset() override;        // at 0x10
    virtual void OnUpdate() override;       // at 0x18
    virtual void OnDraw() override;         // at 0x1C

    /**
     * @brief Shows a text at a fixed position in every view
     */
    void Show(const nw4r::math::VEC3& rPos, int message, int time);
    /**
     * @brief Shows a text that follows a position in every view
     */
    void Show(const nw4r::math::VEC3* pTarget, int message, int time);

private:
    inline void Hide();

    static const int ITEM_MAX = 4;

    RPTnsObjPool<RPTnsMiss2DItem>* mpPool; // at 0x8
};

//! @}

#endif
