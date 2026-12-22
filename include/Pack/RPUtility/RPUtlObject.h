#ifndef RP_UTILITY_OBJECT_H
#define RP_UTILITY_OBJECT_H
#include <Pack/types_pack.h>

//! @addtogroup rp_utility
//! @{

// NOTE: No official symbols exist for this file. Names are guesses.

/**
 * @brief Settings shared by every RPUtlObject
 */
struct RPUtlObjectConfigInner {
    u32 value;
};

struct RPUtlObjectConfig {
    RPUtlObjectConfig() {
        unk0.value = 0;
        unk14 = 0;
        unk8 = 0;
        unk10 = 0;
        unk12 = 0;
        unk4 = 0;
        unkC = 0;
        unk11 = 0;
        unk13 = 0;
    }

    RPUtlObjectConfigInner unk0; // at 0x0
    u32 unk4; // at 0x4
    u32 unk8; // at 0x8
    u32 unkC; // at 0xC
    u8 unk10; // at 0x10
    u8 unk11; // at 0x11
    u8 unk12; // at 0x12
    u8 unk13; // at 0x13
    u8 unk14; // at 0x14
};

/**
 * @brief Object kept in a priority-sorted list under a root object
 * @details The Baseball scene uses it for its scene objects.
 */
class RPUtlObject {
public:
    enum EState {
        STATE_NONE,
        STATE_ACTIVE,
        STATE_REMOVING,
    };

    /**
     * @brief Clears the root object
     */
    static void ClearRoot();

    /**
     * @brief Calls VF_0x20 on every active object
     */
    static void DrawAll();

    /**
     * @brief Calls VF_0x1C on every active object
     */
    static void CalcAll();

    /**
     * @brief Calls VF_0x18 on every active object and unlinks the objects
     * that are being removed
     */
    static bool UpdateAll();

    /**
     * @brief Unlinks every object
     */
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

    virtual void VF_0xC();  // at 0xC
    virtual void VF_0x10(); // at 0x10
    virtual void VF_0x14(); // at 0x14
    virtual BOOL VF_0x18(); // at 0x18
    virtual BOOL VF_0x1C(); // at 0x1C
    virtual BOOL VF_0x20(); // at 0x20
    virtual void VF_0x24(); // at 0x24

    /**
     * @brief Adds this object to the list
     *
     * @param priority Sort priority (higher values come first)
     * @param pAfter Object to insert after, or NULL to sort by priority
     * @return Success
     */
    bool Insert(s32 priority, RPUtlObject* pAfter);

    /**
     * @brief Sets the object's debug name (stubbed for release)
     */
    void SetName(const char* pName);

    /**
     * @brief Marks this object for removal
     * @return Whether the object was active
     */
    bool Remove();

    /**
     * @brief Tests whether this object is in the list
     */
    bool IsRegistered() const;

private:
    void InsertAfter(RPUtlObject* pPrev) {
        mpPrev = pPrev;
        mpNext = pPrev->mpNext;

        if (pPrev->mpNext != NULL) {
            pPrev->mpNext->mpPrev = this;
        }

        pPrev->mpNext = this;
    }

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
    s32 mPriority;       // at 0xC
    s32 mState;          // at 0x10

    static RPUtlObject* spRoot;
    static void* spOwner;
    static RPUtlObjectConfig sConfig;
};

//! @}

#endif
