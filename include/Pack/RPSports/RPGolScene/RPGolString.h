#ifndef RP_SPORTS_GOL_STRING_H
#define RP_SPORTS_GOL_STRING_H
#include <Pack/types_pack.h>

//! @addtogroup rp_gol
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Buffers for formatted strings
 */
class RPGolString {
public:
    enum { BUFFER_SIZE = 0x30, POOL_NUM = 32, FIXED_NUM = 2 };

public:
    static void CreateInstance();
    static void DestroyInstance();
    static RPGolString* GetInstance() {
        return spInstance;
    }

    /**
     * @brief Formats a string into the next buffer of the pool
     * @details The buffers are free again on the next frame.
     */
    const char* Format(const char* pFmt, ...);
    /**
     * @brief Formats a string into one of the fixed buffers
     *
     * @param index Buffer index
     */
    const char* FormatFixed(int index, const char* pFmt, ...);

    /**
     * @brief Frees every buffer of the pool
     */
    void Clear() {
        mPoolNum = 0;
    }

private:
    RPGolString() : mPoolNum(0) {}
    virtual ~RPGolString(); // at 0x8

    char mPool[POOL_NUM][BUFFER_SIZE];   // at 0x4
    int mPoolNum;                        // at 0x604
    char mFixed[FIXED_NUM][BUFFER_SIZE]; // at 0x608

    static RPGolString* spInstance;
};

//! @}

#endif
