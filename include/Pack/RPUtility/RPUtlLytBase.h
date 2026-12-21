#ifndef RP_UTILITY_LYT_BASE_H
#define RP_UTILITY_LYT_BASE_H

#include <Pack/types_pack.h>

#include <revolution/GX.h>

class RPUtlLytBase {

public:
    /**
     * @brief Starts a line strip in a 0xAARRGGBB color
     */
    static void beginDrawLine(u32 argb, int num, u8 width);
};

#endif
