#include <Pack/RPUtility.h>

// NOTE: The class is all inline, so nothing here says what the original source
// held. The linker keeps the weak virtual table and destructor of the first
// unit that uses the class, so a stripped function must have used it here.
void RP_DEBUG_STUB_3_Stripped() {
    RP_DEBUG_STUB_3 stub;
}
