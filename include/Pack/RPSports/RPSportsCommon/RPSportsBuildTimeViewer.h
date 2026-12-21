#ifndef RP_SPORTS_COMMON_BUILD_TIME_VIEWER_H
#define RP_SPORTS_COMMON_BUILD_TIME_VIEWER_H
#include <Pack/types_pack.h>

//! @addtogroup rp_sports
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses based on behavior.

// Forward declarations
class RPSportsPadCommand;

/**
 * @brief Holds the button sequence watcher. The original's vtable sits at 0x4,
 * after this member, so it comes from a non-polymorphic base.
 */
struct RPSportsBuildTimeViewerBase {
    RPSportsPadCommand* mpCommand; // at 0x0
};

/**
 * @brief Shows the build time stamp on the title screen after a button
 * sequence is entered on the first controller
 * (RPSportsBuildTimeViewer.cpp)
 */
class RPSportsBuildTimeViewer : private RPSportsBuildTimeViewerBase {
public:
    RPSportsBuildTimeViewer();
    virtual ~RPSportsBuildTimeViewer(); // at 0x8

    bool IsVisible() const;
    void Calc();

    // vtable at 0x4
};

//! @}

#endif
