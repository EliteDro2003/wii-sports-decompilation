#ifndef RP_SPORTS_BSB_GAME_TEXT_2D_H
#define RP_SPORTS_BSB_GAME_TEXT_2D_H
#include <Pack/types_pack.h>

#include <Pack/RPSingleton.h>
#include <Pack/RPUtility/RPUtlLyt.h>

#include <cwchar>

//! @addtogroup rp_bsb
//! @{

// Forward declarations
class RPSysMessage;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Messages in the middle of the screen, such as the result of a pitch
 * @details RPBsbMain creates it. Show starts an Item, which plays the animation
 * of the message and ends on its own.
 *
 * There are five types of messages. Each type has its own animation and its own
 * text boxes in the layout, so two messages of one type cannot be shown at the
 * same time.
 *
 * Other layouts use GetMessage for the texts of the same file.
 */
class RPBsbGameText2D : public RPUtlLyt {
    RP_SINGLETON_DECL(RPBsbGameText2D);

public:
    enum { cItemNum = 10 };

    /**
     * @brief Messages
     * @details The names follow the English texts in sports_message.bmg and the
     * places that show them. "Not used" means that nothing shows the message.
     */
    enum EText {
        EText_10Balls = 1, //!< Not used
        EText_30Balls,     //!< Not used
        EText_EarlyMiss,   //!< Advice: missed, the swing was too early
        EText_EarlyFoul,   //!< Advice: hit backwards, the swing was too early
        EText_LateMiss,    //!< Advice: missed, the swing was too late
        EText_LateFoul,    //!< Advice: hit backwards, the swing was too late
        EText_Foul,
        EText_Single,
        EText_Double,      //!< Also when the ball bounces out of the field
        EText_Triple,
        EText_Homerun,     //!< Only in the home run training
        EText_BigHomerun,  //!< Only in the home run training
        EText_Strike,
        EText_Ball,
        EText_Walk,
        EText_StrikeOut,
        EText_Out,         //!< Any out except a strikeout
        EText_DoublePlay,  //!< Not used
        EText_Error,       //!< Not used
        EText_Change,      //!< The teams change sides
        EText_Called,      //!< The game ends early, one team is too far ahead
    };

    /**
     * @brief Entry of the message table
     */
    struct Entry {
        Entry(int id_, int type_, u32 group_, u32 idx_, f32 delay_, f32 hold_,
              bool lower_)
            : id(id_),
              type(type_),
              group(group_),
              idx(idx_),
              delay(delay_),
              hold(hold_),
              lower(lower_) {}

        int id;     // at 0x0, EText, or 0 at the end of the table
        int type;   // at 0x4, chooses the animation and the text boxes
        u32 group;  // at 0x8, group in the message file
        u32 idx;    // at 0xC, index in the group
        f32 delay;  // at 0x10, frames before the animation, 0 in every entry
        f32 hold;   // at 0x14, frames that the animation stops in the middle
        bool lower; // at 0x18, whether to show it lower on the screen
    };

    /**
     * @brief Plays one message
     * @details It is in the object list while the message is shown.
     */
    class Item : public RPUtlObject {
    private:
        /**
         * @brief Values of mStep
         */
        enum EStep {
            EStep_Delay,
            EStep_In,   //!< The first part of the animation
            EStep_Hold, //!< The animation stops
            EStep_Out,  //!< The rest of the animation
        };

    public:
        Item() : mStep(0), mTimer(0.0f), mIsHold(false), mpEntry(NULL),
                 mpAnm(NULL), mpMessage(NULL) {
            // Never read
            std::swprintf(mText, LENGTHOF(mText), L"no message");
        }
        virtual ~Item(); // at 0x8

        /**
         * @brief Gets the EText, or 0 before the first message
         */
        int GetID() const {
            return mpEntry != NULL ? mpEntry->id : 0;
        }

        virtual void OnReset();     // at 0x14
        virtual BOOL OnCalculate(); // at 0x18
        virtual BOOL OnUserDraw();  // at 0x1C
        virtual void OnExit();      // at 0x24

    public:
        int mStep;         // at 0x14, EStep
        f32 mTimer;        // at 0x18, frames in the step
        bool mIsHold;      // at 0x1C, whether to stay in EStep_Hold
        wchar_t mText[30]; // at 0x1E, never read
        char UNK_0x5A[0x60 - 0x5A];
        Entry* mpEntry;          // at 0x60
        RPUtlLytAnm* mpAnm;      // at 0x64
        RPSysMessage* mpMessage; // at 0x68, never read
    };

public:
    virtual void OnConfigure();    // at 0xC
    virtual void OnLoadResource(); // at 0x10
    virtual void OnReset();        // at 0x14
    virtual BOOL OnCalculate();    // at 0x18
    virtual void OnExit();         // at 0x24
    virtual void FindPanes();        // at 0x28

    RPSysMessage* GetMessage() const;

    void Show(int id, bool hold);
    bool IsShown(int id);
    bool IsAnyShown();

private:
    void ShowEntry(Entry* pEntry, bool hold);
    void SetText(Entry* pEntry);

    static Entry* FindEntry(int id);
    const wchar_t* GetText(int id);
    RPUtlLytAnm* GetEntryAnm(Entry* pEntry);

private:
    RPSysMessage* mpMessage; // at 0x2C, texts of all sports
    Item* mpItems[cItemNum]; // at 0x30
    int unk58;               // at 0x58, set to 0, never read
};

//! @}

#endif
