#include <Pack/RPUtility/RPUtlLytAnmSocket.h>

// NOTE: No official symbols exist for this translation unit. Names are guesses.

// The final game keeps only empty stubs of this class. The unit name suggests
// that it shared the spreadsheet data of Bowling with a development PC. See
// RPUtlLytAnmSocket.h for the class name.

RPUtlLytAnmSocket::~RPUtlLytAnmSocket() {}

RPUtlLytAnmSocket::RPUtlLytAnmSocket(s32 /* arg0 */, u32 /* arg1 */,
                                     u32 /* arg2 */) {}

/**
 * @brief Registers a data file. Bowling passes an index, the file name, the
 * data and its size.
 */
void RPUtlLytAnmSocket::Register(s32 /* arg0 */, const char* /* pName */,
                                 void* /* pValue */, s32 /* arg3 */) {
    // Stubbed for release
}

/**
 * @brief Always returns FALSE. No call is known
 */
BOOL RPUtlLytAnmSocket::VF_0x14() {
    return FALSE;
}
