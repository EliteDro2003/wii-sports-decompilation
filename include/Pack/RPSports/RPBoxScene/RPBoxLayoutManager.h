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
 * @brief Owns the 2D layouts of the scene and hands commands to them
 *
 * RPBoxMain creates it, sends the commands (RPBoxLayoutArg), and calls Calc and
 * UserDraw. The layouts are the gauge of a match, the points at the end of a
 * match, the score of a training and the explanation of the controls.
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

    void Send(RPBoxLayoutArg arg);

    void SetGaugeTime(int frame);
    void SetFTestTimeRatio(f32 ratio);
    bool IsExplainActive() const;
    int GetJudgeState() const;

    RPSysLytResAccessor* GetAccessor() const {
        return mpAccessor;
    }
    RPSysMessage* GetMessage() const {
        return mpMessage;
    }
    /**
     * @brief Gets the last command
     */
    const RPBoxLayoutArg& GetArg() const {
        return mArg;
    }
    f32 GetFrameStep() const {
        return mFrameStep;
    }
    void SetFrameStep(f32 step) {
        mFrameStep = step;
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
    char unk5C[0x60 - 0x5C];         // unknown, not used by this class
    RPBoxLytJudge* mpJudge;     // at 0x60
    RPBoxLytFTest* mpFTest;     // at 0x64
    RPBoxLytExplain* mpExplain; // at 0x68
    //! Frames of the game per real frame, below 1 in slow motion. Only
    //! RPBoxLytGauge asks for it, and does not use it.
    f32 mFrameStep; // at 0x6C
    char unk70[0x8C - 0x70]; // unknown, not used by this class

    static RPBoxLayoutManager* spInstance;
};

//! @}

#endif
