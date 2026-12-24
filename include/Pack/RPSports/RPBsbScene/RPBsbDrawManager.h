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
 * @brief Cameras, screens and lights of the baseball scene
 * @details RPBsbScene creates it. There are two views of the field:
 * - The main view fills the screen.
 * - The sub view is only on in a two-player match. It is small and drawn first,
 *   and RPBsbField copies its picture to the big screen of the stadium.
 *
 * The states can slide a screen up and back again, but nothing starts them, so
 * the manager stays in the idle state.
 */
class RPBsbDrawManager : public RPUtlBaseSequence, public RPUtlObject {
    RP_SINGLETON_DECL(RPBsbDrawManager);

public:
    //! Index 0 is the main view, 1 is the sub view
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

    virtual void OnConfigure();    // at 0x40
    virtual void OnLoadResource(); // at 0x44
    virtual void OnReset();        // at 0x48
    virtual BOOL OnCalculate();    // at 0x4C
    virtual BOOL OnUserDraw();     // at 0x50
    virtual void OnExit();         // at 0x54

    virtual void EnterIdle();     // at 0x58
    virtual void CalcIdle();      // at 0x5C
    virtual void EnterSlideOut(); // at 0x60
    virtual void CalcSlideOut();  // at 0x64
    virtual void EnterSlideIn();  // at 0x68
    virtual void CalcSlideIn();   // at 0x6C

    RPUtlObjectConfig GetObjectConfig();
    void SetScreenEnable(bool main, bool sub);
    void SetupSubView();

    /**
     * @brief Turns the bloom, the shadows and the screen effects of the main
     * view on or off
     */
    void SetEffectEnable(bool enable) {
        mIsEffectEnabled = enable;
    }

    RPGrpCamera* GetCamera(int view) const {
        return mpCameras[view];
    }

    // MATCH: Some callers need this function, others need mpScreens itself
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

    State mIdleState;                 // at 0x40
    State mSlideOutState;             // at 0x60, never started
    State mSlideInState;              // at 0x80, never started
    int unkA0;                        // at 0xA0, set to 0, never read
    f32 mTimer;                       // at 0xA4, frames since a slide began
    int mSlideScreen;                 // at 0xA8, index in mpScreens, always 0
    bool mIsEffectEnabled;            // at 0xAC
    RPGrpCamera* mpCameras[cViewNum]; // at 0xB0
    RPGrpScreen* mpScreens[cViewNum]; // at 0xB8
    RPGrpScreen* mpScreen2D;          // at 0xC0, for EView_Layout2
    Rect mStartRect;                  // at 0xC4, where a slide starts
    Rect mEndRect;                    // at 0xCC, where a slide ends
};

//! @}

#endif
