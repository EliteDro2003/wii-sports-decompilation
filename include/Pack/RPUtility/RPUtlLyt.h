#ifndef RP_UTILITY_LYT_H
#define RP_UTILITY_LYT_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel/RPSysLayout.h>
#include <Pack/RPKernel/RPSysLytAnmObj.h>
#include <Pack/RPKernel/RPSysLytResAccessor.h>
#include <Pack/RPUtility/RPUtlObject.h>

#include <nw4r/lyt.h>

//! @addtogroup rp_utility
//! @{

// NOTE: No official symbols exist for these classes. Every name below is a
// guess based on behavior.

/**
 * @brief Layout animation with play controls
 */
class RPUtlLytAnm {
public:
    /**
     * @brief Entry of a table that is never used
     * @details CreateAnm can allocate the table, but every caller passes -1.
     */
    struct Entry {
        u32 unk0;
        u32 unk4;
        u32 unk8;
    };

public:
    RPUtlLytAnm();
    virtual ~RPUtlLytAnm(); // at 0x8

    void Bind(const char* pName);
    void Bind(nw4r::lyt::Pane* pPane);
    void Unbind(nw4r::lyt::Pane* pPane);
    void ForceBind(const char* pName);
    void ForceBind(nw4r::lyt::Pane* pPane);

    void PlayLoop();
    void Play();
    void PlayReverse();
    void Reset();
    void JumpToEnd();
    void Stop();

    bool IsFinished() const {
        return mpAnmObj != NULL ? mpAnmObj->isFinished() : true;
    }

private:
    void PlayLastFrame() {
        RPSysLytAnmObj* pAnmObj = mpAnmObj;
        pAnmObj->play(pAnmObj->getFrameMax() - 1.0f);
    }

    void Rewind() {
        RPSysLytAnmObj* pAnmObj = mpAnmObj;
        pAnmObj->setFrame(pAnmObj->getStartFrame());
        pAnmObj->setFlags(0);
        pAnmObj->setEnabled(1);
    }

public:
    RPSysLytAnmObj* mpAnmObj; // at 0x4
    RPSysLayout* mpLayout;    // at 0x8
    Entry* mpEntries;         // at 0xC
    int mEntryNum;            // at 0x10, entries in mpEntries
};

/**
 * @brief Layout object with a table of animations and a table of panes
 * @details The Baseball layouts derive from it. Each one fills the tables with
 * its own indices.
 */
class RPUtlLyt : public RPUtlObject {
public:
    RPUtlLyt();
    virtual ~RPUtlLyt(); // at 0x8

    virtual void OnConfigure();    // at 0xC
    virtual void OnLoadResource(); // at 0x10
    virtual void OnReset();        // at 0x14
    virtual BOOL OnCalculate();    // at 0x18
    virtual BOOL OnUserDraw();     // at 0x1C
    virtual void OnExit();         // at 0x24
    virtual void FindPanes();        // at 0x28

    void Load(const char* pArcName, const char* pLytName);

    void InitTables(int anmNum, int paneNum);

    RPUtlLytAnm* CreateAnm(int idx, const char* pName, int entryNum);

    RPUtlLytAnm* GetAnm(int idx);
    nw4r::lyt::Pane* GetPane(int idx);
    void SetPane(int idx, nw4r::lyt::Pane* pPane);

    void SetPaneVisible(int idx, bool visible);
    bool IsAnmFinished(int idx);

protected:
    RPSysLytResAccessor* mpAccessor; // at 0x14
    RPSysLayout* mpLayout;           // at 0x18
    RPUtlLytAnm* mpAnms;             // at 0x1C
    int mAnmNum;                     // at 0x20
    nw4r::lyt::Pane** mppPanes;      // at 0x24
    int mPaneNum;                    // at 0x28
};

//! @}

#endif
