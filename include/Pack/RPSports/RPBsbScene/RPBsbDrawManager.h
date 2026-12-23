#ifndef RP_SPORTS_BSB_DRAW_MANAGER_H
#define RP_SPORTS_BSB_DRAW_MANAGER_H
#include <Pack/types_pack.h>

#include <Pack/RPSingleton.h>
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
    RP_SINGLETON_DECL(RPBsbDrawManager);

public:
    enum { cViewNum = 2 };

    /**
     * @brief Center and size of a view on the screen
     */
    struct Rect {
        Rect() : x(0), y(0), w(0), h(0) {}

        void Set(s16 left, s16 top, u16 width, u16 height) {
            x = left + width / 2;
            y = top + height / 2;
            w = width;
            h = height;
        }

        s16 x; // at 0x0
        s16 y; // at 0x2
        u16 w; // at 0x4
        u16 h; // at 0x6
    };

public:
    virtual void CalcInit(); // at 0x14

    virtual void VF_0xC();  // at 0x40
    virtual void VF_0x10(); // at 0x44
    virtual void VF_0x14(); // at 0x48
    virtual BOOL VF_0x18(); // at 0x4C
    virtual BOOL VF_0x1C(); // at 0x50
    virtual void VF_0x24(); // at 0x54

    /**
     * @brief Nothing moves
     */
    virtual void EnterState0(); // at 0x58
    virtual void CalcState0();  // at 0x5C
    /**
     * @brief Moves the screen of the sub view up
     */
    virtual void EnterState1(); // at 0x60
    virtual void CalcState1();  // at 0x64
    /**
     * @brief Moves the screen of the sub view back
     */
    virtual void EnterState2(); // at 0x68
    virtual void CalcState2();  // at 0x6C

    void ResetScreens();
    RPUtlObjectConfig GetObjectConfig();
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

    // Reading the member through this decides registers in the callers
    RPGrpScreen* GetScreen(int view) const {
        return mpScreens[view];
    }

private:
    void SetFullScreen();
    void SetScreenRect(RPGrpScreen* pScreen, s16 x, s16 y, u16 w, u16 h);
    void SetScreenRect(RPGrpScreen* pScreen, Rect rect);
    Rect CalcRect(f32 ratio) const;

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
};

//! @}

#endif
