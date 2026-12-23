#ifndef RP_SPORTS_BSB_DRAW_MANAGER_H
#define RP_SPORTS_BSB_DRAW_MANAGER_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlBaseSequence.h>
#include <Pack/RPUtility/RPUtlObject.h>

//! @addtogroup rp_bsb
//! @{

// Forward declarations
class RPGrpCamera;
class RPGrpScreen;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.


/**
 * @brief Cameras, screens and lights of the scene
 */
class RPBsbDrawManager : public RPUtlBaseSequence, public RPUtlObject {
public:
    enum { cViewNum = 2 };

    /**
     * @brief Rectangle of a view on the screen
     */
    struct Rect {
        Rect() : x(0), y(0), w(0), h(0) {}

        s16 x; // at 0x0
        s16 y; // at 0x2
        u16 w; // at 0x4
        u16 h; // at 0x6
    };

public:
    static void CreateInstance();
    static void DestroyInstance();
    static RPBsbDrawManager* GetInstance() {
        return spInstance;
    }

    RPBsbDrawManager();
    virtual ~RPBsbDrawManager(); // at 0x8

    virtual void CalcInit(); // at 0x14

    virtual void VF_0xC();  // at 0x40
    virtual void VF_0x10(); // at 0x44
    virtual void VF_0x14(); // at 0x48
    virtual BOOL VF_0x18(); // at 0x4C
    virtual BOOL VF_0x1C(); // at 0x50
    virtual void VF_0x24(); // at 0x54

    // NOTE: What the three states do is not known yet
    virtual void EnterState0(); // at 0x58
    virtual void CalcState0();  // at 0x5C
    virtual void EnterState1(); // at 0x60
    virtual void CalcState1();  // at 0x64
    virtual void EnterState2(); // at 0x68
    virtual void CalcState2();  // at 0x6C

    void ResetScreens();
    RPUtlObjectConfig GetObjectConfig() const;
    void SetViewEnable(bool view0, bool view1);
    /**
     * @brief Turns four screens of the renderer on or off
     */
    void SetScreenEnable(bool screens01, bool screens23);
    void SetSplitView();

    void SetUnkAC(bool enable) {
        unkAC = enable;
    }

    RPGrpCamera* GetCamera(int view) const {
        return mpCameras[view];
    }

private:
    typedef RPUtlSequenceState<RPBsbDrawManager> State;

    State mState0;                       // at 0x40
    State mState1;                       // at 0x60
    State mState2;                       // at 0x80
    int unkA0;                           // at 0xA0
    f32 mTimer;                          // at 0xA4
    int mSubView;                        // at 0xA8
    bool unkAC;                          // at 0xAC
    RPGrpCamera* mpCameras[cViewNum];    // at 0xB0
    RPGrpScreen* mpScreens[cViewNum];    // at 0xB8
    RPGrpScreen* mpScreen2D;             // at 0xC0
    Rect mStartRect;                     // at 0xC4
    Rect mEndRect;                       // at 0xCC

    static RPBsbDrawManager* spInstance;
};

//! @}

#endif
