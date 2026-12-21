#include <Pack/RPGraphics.h>

#include <egg/core.h>

// NOTE: RPGrpModelMisc's out-of-line members open this translation unit, and
// its weak EGG::IBinary members close it, so they are defined here.

/**
 * @brief File extension for RPGrpModelMisc binaries
 */
template <> const char* EGG::IBinary<RPGrpModelMisc>::spExtension = "pmmisc";

/**
 * @brief Gets the binary signature of this object
 */
const char* RPGrpModelMisc::GetBinaryType() const {
    return "MMSC";
}
