#ifndef RP_SPORTS_COMMON_KOKESHI_MGR_H
#define RP_SPORTS_COMMON_KOKESHI_MGR_H
#include <Pack/types_pack.h>

#include <Pack/RPGraphics.h>
#include <Pack/RPKernel.h>
#include <Pack/RPKernel/IRPSysCoreconDBLoader.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsKokeshiHead.h>

#include <egg/core.h>
#include <egg/math.h>
#include <nw4r/lyt.h>
#include <nw4r/math.h>

//! @addtogroup rp_sports
//! @{

// Forward declarations
class RPSysConKokeStoreManager;

/**
 * @brief Manager for the Mii heads of the player select screen
 * @details The heads are drawn over layout panes. Remote Miis are created
 * through the IRPSysCoreconDBLoader callbacks.
 *
 * NOTE: Only the class name is official (from upstream's unit name). The
 * other names are guesses.
 */
class RPSportsKokeshiMgr : public IRPSysHostIOSocket,
                           public IRPSysCoreconDBLoader {
public:
    //! Where the heads come from
    enum EGroup {
        EGroup_Official,    //!< Miis of the console
        EGroup_Default,     //!< Guest Miis
        EGroup_Controller1, //!< Miis of the first remote
        EGroup_Controller2, //!< Miis of the second remote
        EGroup_Controller3, //!< Miis of the third remote
        EGroup_Controller4, //!< Miis of the fourth remote

        EGroup_Max
    };

    //! Player select layouts
    enum ELayout {
        ELayout_Icon, //!< Small icons
        ELayout_1,
        ELayout_2, //!< The offset depends on the page
    };

    //! Maximum number of selected Miis
    static const int ENTRY_MAX = 4;
    //! Body model used by all heads
    static const u16 BODY_TYPE = 9;
    //! Size of the heap for the Miis of the remotes
    static const u32 STORE_HEAP_SIZE = 0x100000;
    //! Opacity change per frame
    static const int ALPHA_STEP = 30;

    //! Mii selected by a player
    struct Entry {
        RPSportsKokeshiHead* pHead; // at 0x0
        int group;                  // at 0x4
        u16 index;                  // at 0x8
        s8 dataSource;              // at 0xA
        u16 dbIndex;                // at 0xC
    };

public:
    RPSportsKokeshiMgr(u8 viewNo, u8 scene);

    virtual void createKokeshi(s32 chan, u8 index) override;  // at 0x8
    virtual ~RPSportsKokeshiMgr();                            // at 0x8
    virtual void releaseKokeshi(s32 chan, u8 index) override; // at 0xC

    void LoadResource(EGG::Archive* pArchive);
    void Sort() DECOMP_DONT_INLINE;
    void Reset();
    void Calc();
    void SetLayout(int layout, int page);

    void Show(nw4r::lyt::Pane* pPosPane, nw4r::lyt::Pane* pScalePane, int group,
              int index);
    void Hide(int group, int index);
    void HideGroup(int group);

    void SetEntry(int group, u16 index, int entry);
    void SetEntry(s8 dataSource, u16 dbIndex, int entry);
    Entry* GetEntry(int entry);
    bool IsSelected(int group, u16 index, u16 num);
    void UpdateHighlight(int num) DECOMP_DONT_INLINE;

    void RequestLoad(s32 chan);
    bool IsFinish(s32 chan);
    void RequestCreate(s32 chan);
    BOOL IsErrorOccured(s32 chan);

    bool IsErased();
    void ClearErased();
    void EraseSportsData() DECOMP_DONT_INLINE;
    void ErasePartyData() DECOMP_DONT_INLINE;

    void SetVisible(bool visible);
    u8 GetAlpha();
    const wchar_t* GetName(int group, int index);

    //! Gets the number of Miis in a group
    u8 GetHeadNum(int group) const {
        return mHeadNum[group];
    }

private:
    //! Panes that the heads follow
    struct PaneSet {
        nw4r::lyt::Pane** ppPosPanes;   // at 0x0
        nw4r::lyt::Pane** ppScalePanes; // at 0x4
    };

private:
    u16 GetHeadIndex(int index) const {
        return mppHeads[EGroup_Official][index]
            ->GetGenInfo()
            .GetLocation()
            .GetIndex();
    }

    void SwapHead(int lhs, int rhs) {
        RPSportsKokeshiHead* pHead = mppHeads[EGroup_Official][lhs];
        mppHeads[EGroup_Official][lhs] = mppHeads[EGroup_Official][rhs];
        mppHeads[EGroup_Official][rhs] = pHead;
    }

    EGG::Vector3f CalcScale(const nw4r::lyt::Pane* pPane) DECOMP_DONT_INLINE;
    EGG::Matrix34f CalcMtx(const nw4r::lyt::Pane* pPane) DECOMP_DONT_INLINE;

private:
    Entry mEntries[ENTRY_MAX];                // at 0x8
    bool mIsVisible;                          // at 0x48
    int mAlpha;                               // at 0x4C
    bool mIsErased;                           // at 0x50
    u8 mViewNo;                               // at 0x51
    u8 mScene;                                // at 0x52
    u8 mHeadNum[EGroup_Max];                  // at 0x53
    GXColor mHighlightColor;                  // at 0x59
    f32 mOffsetY;                             // at 0x60
    f32 mScale;                               // at 0x64
    RPGrpCamera* mpCamera;                    // at 0x68
    PaneSet mPaneSets[EGroup_Max];            // at 0x6C
    RPSportsKokeshiHead** mppHeads[EGroup_Max]; // at 0x9C
    RPSysConKokeStoreManager* mpStoreManager; // at 0xB4
};

//! @}

#endif
