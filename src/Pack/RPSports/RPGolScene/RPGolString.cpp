#include <Pack/RPSports/RPGolScene/RPGolString.h>

#include <cstdarg>
#include <cstdio>

RPGolString* RPGolString::spInstance;

void RPGolString::CreateInstance() {
    spInstance = new RPGolString();
}

void RPGolString::DestroyInstance() {
    delete spInstance;
    spInstance = NULL;
}

RPGolString::~RPGolString() {}

const char* RPGolString::Format(const char* pFmt, ...) {
    if (mPoolNum >= POOL_NUM) {
        // "Not enough buffers"
        return "バッファが足りません";
    }

    va_list args;
    va_start(args, pFmt);
    vsnprintf(mPool[mPoolNum], BUFFER_SIZE, pFmt, args);
    va_end(args);

    return mPool[mPoolNum++];
}

const char* RPGolString::FormatFixed(int index, const char* pFmt, ...) {
    va_list args;
    va_start(args, pFmt);
    vsnprintf(mFixed[index], BUFFER_SIZE, pFmt, args);
    va_end(args);

    return mFixed[index];
}
