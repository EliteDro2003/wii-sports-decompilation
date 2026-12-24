#ifndef RP_SPORTS_COMMON_LAYOUT_CURSOR_BASE_H
#define RP_SPORTS_COMMON_LAYOUT_CURSOR_BASE_H
#include <Pack/types_pack.h>

#include <egg/core.h>
#include <egg/math.h>

//! @addtogroup rp_sports
//! @{

// Forward declarations
class RPSportsLytButton;
class RPUtlLytFrameCursor;

// NOTE: Only the class name is official (from upstream's unit name). The
// other names are guesses.

/**
 * @brief Selects one of several buttons with the pointer or the D-pad
 * @details The skill graph and the training ranking and result use it. The
 * buttons form a linked list, and each one knows its neighbors for the D-pad. A
 * frame marks the current button. It is hidden after the pointer selected a
 * button, until the next press of the D-pad.
 */
class RPSportsLayoutCursorBase {
public:
    RPSportsLayoutCursorBase();

    virtual void OnDecide(RPSportsLytButton* pButton); // at 0x8

    void Load(EGG::Archive* pArchive);
    void AddButton(RPSportsLytButton* pButton);
    void Reset();
    void Calc(EGG::Vector2f pos, int forceBind);
    void Draw();

    int IsEnable() const {
        return mIsEnable;
    }
    int IsAcceptInput() const {
        return mIsAcceptInput;
    }
    void SetAcceptInput(int accept) {
        mIsAcceptInput = accept;
    }

    /**
     * @brief Gets the pressed button, once its decide animation has finished
     *
     * @return Button ID, or -1 if there is none. It stays set until Reset
     */
    s32 GetDecidedID() const {
        return mDecidedID;
    }
    void SetEnable(int enable) {
        mIsEnable = enable;
    }

private:
    RPSportsLytButton* mpHead;          // at 0x4, first button of the list
    RPSportsLytButton* mpCurrent;       // at 0x8, selected button
    int mIsPointed;                     // at 0xC, true: pointer, false: D-pad
    s32 mDecidedID;                     // at 0x10, see GetDecidedID
    RPUtlLytFrameCursor* mpFrameCursor; // at 0x14
    int mIsEnable;                      // at 0x18
    int mIsAcceptInput;                 // at 0x1C, false after a press
};

//! @}

#endif
