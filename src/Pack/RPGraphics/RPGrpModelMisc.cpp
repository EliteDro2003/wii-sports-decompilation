#include <Pack/RPGraphics.h>

#include <egg/core.h>

// This file is not linked. The original has these definitions at the end of
// RPGrpModelManager.cpp, which has a copy of them.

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
