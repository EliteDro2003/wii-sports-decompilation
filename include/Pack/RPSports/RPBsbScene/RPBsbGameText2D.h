#ifndef RP_SPORTS_BSB_GAME_TEXT_2D_H
#define RP_SPORTS_BSB_GAME_TEXT_2D_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlLyt.h>

//! @addtogroup rp_bsb
//! @{

// Forward declarations
class RPSysMessage;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.


/**
 * @brief Messages in the middle of the screen
 */
class RPBsbGameText2D : public RPUtlLyt {
public:
    enum { cItemNum = 10 };

    /**
     * @brief Entry of the message table
     */
    struct Entry {
        int id;      // at 0x0
        int type;    // at 0x4
        u32 group;   // at 0x8
        u32 idx;     // at 0xC
        f32 delay;   // at 0x10
        f32 hold;    // at 0x14
        bool lower;  // at 0x18
    };

    /**
     * @brief One message
     */
    class Item : public RPUtlObject {
    public:
        Item();
        virtual ~Item(); // at 0x8

        virtual void VF_0x14(); // at 0x14
        virtual BOOL VF_0x18(); // at 0x18
        virtual BOOL VF_0x1C(); // at 0x1C
        virtual void VF_0x24(); // at 0x24

    public:
        int mStep;              // at 0x14
        f32 mTimer;             // at 0x18
        bool mIsHold;           // at 0x1C
        wchar_t mText[30];      // at 0x1E
        char UNK_0x5A[0x60 - 0x5A];
        const Entry* mpEntry;   // at 0x60
        RPUtlLytAnm* mpAnm;     // at 0x64
        RPSysMessage* mpMessage; // at 0x68
    };

public:
    static void CreateInstance();
    static void DestroyInstance();
    static RPBsbGameText2D* GetInstance() {
        return spInstance;
    }

    RPBsbGameText2D();
    virtual ~RPBsbGameText2D(); // at 0x8

    virtual void VF_0xC();  // at 0xC
    virtual void VF_0x10(); // at 0x10
    virtual void VF_0x14(); // at 0x14
    virtual BOOL VF_0x18(); // at 0x18
    virtual void VF_0x28(); // at 0x28

    RPSysMessage* GetMessage() const;

    /**
     * @brief Shows a message
     *
     * @param id Message ID (in the table)
     * @param hold Whether the message stays on the screen
     */
    void Show(int id, bool hold);
    bool IsShown(int id);
    bool IsAnyShown();

private:
    RPSysMessage* mpMessage; // at 0x2C
    Item* mpItems[cItemNum]; // at 0x30
    int unk58;               // at 0x58

    static RPBsbGameText2D* spInstance;
};

//! @}

#endif
