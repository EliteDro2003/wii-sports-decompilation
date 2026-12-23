#ifndef RP_SPORTS_BOX_LAYOUT_MANAGER_H
#define RP_SPORTS_BOX_LAYOUT_MANAGER_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBoxScene/RPBoxLayoutArg.h>

//! @addtogroup rp_box
//! @{

// Forward declarations
class RPBoxLytExplain;
class RPBoxLytFTest;
class RPBoxLytGauge;
class RPBoxLytJudge;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Owns the layouts of the scene and hands commands to them
 */
class RPBoxLayoutManager : public RP_DEBUG_STUB_1, public IRPSysHostIOSocket {
public:
    static void CreateInstance();
    static void DestroyInstance();

    static RPBoxLayoutManager* GetInstance() {
        return spInstance;
    }

    virtual ~RPBoxLayoutManager(); // at 0x8

    virtual void Configure();    // at 0x20
    virtual void LoadResource(); // at 0x24
    virtual void Reset();        // at 0x28
    virtual void UserDraw();     // at 0x2C
    virtual void Calc();         // at 0x30
    virtual void Exit();         // at 0x34

    /**
     * @brief Hands a command to one of the layouts
     */
    void Send(RPBoxLayoutArg arg);

    void SetGaugeTime(int frame);
    void SetFTestScale(f32 scale);
    bool IsExplainActive() const;
    int GetJudgeState() const;

    RPSysLytResAccessor* GetAccessor() const {
        return mpAccessor;
    }
    RPSysMessage* GetMessage() const {
        return mpMessage;
    }
    const RPBoxLayoutArg& GetArg() const {
        return mArg;
    }
    f32 GetUnk6C() const {
        return unk6C;
    }
    void SetUnk6C(f32 value) {
        unk6C = value;
    }

private:
    RPBoxLayoutManager() {}

    void SendJudge(const RPBoxLayoutArg& rArg);
    void SendFTest(const RPBoxLayoutArg& rArg);
    void SendExplain(const RPBoxLayoutArg& rArg);

private:
    RPSysLytResAccessor* mpAccessor; // at 0x8
    RPSysMessage* mpMessage;         // at 0xC
    RPBoxLayoutArg mArg;             // at 0x10, last command
    RPBoxLytGauge* mpGauge;          // at 0x58
    char unk5C[0x60 - 0x5C];
    RPBoxLytJudge* mpJudge;     // at 0x60
    RPBoxLytFTest* mpFTest;     // at 0x64
    RPBoxLytExplain* mpExplain; // at 0x68
    f32 unk6C;                  // at 0x6C
    char unk70[0x8C - 0x70];

    static RPBoxLayoutManager* spInstance;
};

//! @}

#endif
