#ifndef RP_UTILITY_OBJECT_H
#define RP_UTILITY_OBJECT_H
#include <Pack/types_pack.h>

//! @addtogroup rp_utility
//! @{

// NOTE: No official symbols exist for this file. Names are guesses.

/**
 * @brief Pointer of the main camera, stored as a number
 */
// MATCH: A struct of its own, which RPUtlObjectConfig needs to copy right.
struct RPUtlObjectConfigInner {
    u32 value; // at 0x0
};

/**
 * @brief Cameras, screens and views that every RPUtlObject can look up
 * @details The views are numbers of the renderer. The pointers are stored as
 * numbers.
 */
struct RPUtlObjectConfig {
    RPUtlObjectConfig() {
        layoutView = 0;
        mainCamera.value = 0;
        mainScreen = 0;
        mainView = 0;
        mainLayoutView = 0;
        subCamera = 0;
        subScreen = 0;
        subView = 0;
        subLayoutView = 0;
    }

    RPUtlObjectConfigInner mainCamera; // at 0x0, RPGrpCamera
    u32 subCamera;                     // at 0x4, RPGrpCamera
    u32 mainScreen;                    // at 0x8, RPGrpScreen
    u32 subScreen;                     // at 0xC, RPGrpScreen
    u8 mainView;                       // at 0x10
    u8 subView;                        // at 0x11
    u8 mainLayoutView;                 // at 0x12, 2D view on the main view
    u8 subLayoutView;                  // at 0x13, 2D view on the sub view
    u8 layoutView;                     // at 0x14, 2D view on the whole screen
};

/**
 * @brief Base of the objects and layouts of the Baseball scene
 * @details The class keeps a list of the active objects below a root object,
 * sorted by priority. In each frame RPBsbScene updates and draws all of them.
 * The other virtual functions are called by the owner of the object.
 *
 * An object gets into the list with Insert. After Remove it stays in the list
 * until the next update, but it is not updated or drawn any more.
 */
class RPUtlObject {
public:
    enum EState {
        STATE_NONE,     //!< Not in the list
        STATE_ACTIVE,   //!< In the list
        STATE_REMOVING, //!< Leaves the list in the next update
    };

    static void ClearRoot();
    static void DebugDrawAll();
    static void UserDrawAll();
    static bool UpdateAll();
    static void RemoveAll();

    static void SetConfig(const RPUtlObjectConfig& rConfig);
    static void Init(void* pOwner, RPUtlObject* pRoot);

    RPUtlObject();
    virtual ~RPUtlObject(); // at 0x8

    static void* GetOwner() {
        return spOwner;
    }
    static const RPUtlObjectConfig& GetConfig() {
        return sConfig;
    }

    // They have the names of the scene functions that call them (guesses).
    // The return values are not used.
    virtual void OnConfigure();    // at 0xC, creates parts
    virtual void OnLoadResource(); // at 0x10
    virtual void OnReset();        // at 0x14
    virtual BOOL OnCalculate();    // at 0x18, updates the object
    virtual BOOL OnUserDraw();     // at 0x1C, runs for each view
    virtual BOOL OnDebugDraw();    // at 0x20
    virtual void OnExit();         // at 0x24

    bool Insert(s32 priority, RPUtlObject* pAfter);
    void SetName(const char* pName);
    bool Remove();
    bool IsRegistered() const;

private:
    /**
     * @brief Puts this object into the list, behind another one
     */
    void InsertAfter(RPUtlObject* pPrev) {
        mpPrev = pPrev;
        mpNext = pPrev->mpNext;

        if (pPrev->mpNext != NULL) {
            pPrev->mpNext->mpPrev = this;
        }

        pPrev->mpNext = this;
    }

    /**
     * @brief Takes this object out of the list
     */
    void Unlink() {
        if (mpPrev != NULL) {
            mpPrev->mpNext = mpNext;
        }

        if (mpNext != NULL) {
            mpNext->mpPrev = mpPrev;
        }

        mpNext = NULL;
        mpPrev = NULL;
        mState = STATE_NONE;
    }

private:
    RPUtlObject* mpPrev; // at 0x4
    RPUtlObject* mpNext; // at 0x8
    s32 mPriority;       // at 0xC, higher values come first
    s32 mState;          // at 0x10, see EState

    static RPUtlObject* spRoot; //!< Start of the list, not updated itself
    static void* spOwner;       //!< The scene
    static RPUtlObjectConfig sConfig;
};

//! @}

#endif
