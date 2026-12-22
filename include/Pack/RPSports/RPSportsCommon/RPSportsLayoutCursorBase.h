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
 * @brief Moves a frame cursor between buttons with the pointer or the D-pad
 */
class RPSportsLayoutCursorBase {
public:
    /**
     * @brief Constructor
     */
    RPSportsLayoutCursorBase();

    /**
     * @brief Called when a button's decide animation has finished
     *
     * @param pButton Pressed button
     */
    virtual void OnDecide(RPSportsLytButton* pButton); // at 0x8

    /**
     * @brief Loads the frame cursor
     *
     * @param pArchive Archive holding the cursor layout
     */
    void Load(EGG::Archive* pArchive);

    /**
     * @brief Adds a button to the front of the list
     *
     * @param pButton Button
     */
    void AddButton(RPSportsLytButton* pButton);

    /**
     * @brief Resets the cursor and its buttons
     */
    void Reset();

    /**
     * @brief Updates the cursor and its buttons
     *
     * @param pos Unused (the callers pass the pointer position)
     * @param forceBind Whether buttons bind animations by name prefix
     */
    void Calc(EGG::Vector2f pos, int forceBind);

    /**
     * @brief Draws the frame cursor
     */
    void Draw();

    /**
     * @brief Tests whether the cursor is enabled
     */
    int IsEnable() const {
        return mIsEnable;
    }

    /**
     * @brief Tests whether the cursor accepts input
     */
    int IsAcceptInput() const {
        return mIsAcceptInput;
    }

    /**
     * @brief Sets whether the cursor accepts input
     */
    void SetAcceptInput(int accept) {
        mIsAcceptInput = accept;
    }

    /**
     * @brief Gets the ID of the pressed button (-1 if none)
     */
    s32 GetDecidedID() const {
        return mDecidedID;
    }

    /**
     * @brief Enables or disables the cursor
     */
    void SetEnable(int enable) {
        mIsEnable = enable;
    }

private:
    RPSportsLytButton* mpHead;          // at 0x4
    RPSportsLytButton* mpCurrent;       // at 0x8
    int mIsPointed;                     // at 0xC
    s32 mDecidedID;                     // at 0x10
    RPUtlLytFrameCursor* mpFrameCursor; // at 0x14
    int mIsEnable;                      // at 0x18
    int mIsAcceptInput;                 // at 0x1C
};

//! @}

#endif
