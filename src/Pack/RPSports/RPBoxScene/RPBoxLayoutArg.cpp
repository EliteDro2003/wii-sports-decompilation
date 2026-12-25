#include <Pack/RPSports/RPBoxScene/RPBoxLayoutArg.h>

/**
 * @brief Creates an empty command
 *
 * The results, the kind of the score and the names stay unset.
 */
RPBoxLayoutArg::RPBoxLayoutArg() {
    layout = ELayout_None;
    command = 0;
    frame = -1;
    pos[0] = 0.0f;
    pos[1] = 0.0f;
    round = 0;
    timeRatio = 0.0f;
    score = 0;
    icon0 = NULL;
    icon1 = NULL;
    unk40 = 0;
    playMode = EPlay_Single;
}
