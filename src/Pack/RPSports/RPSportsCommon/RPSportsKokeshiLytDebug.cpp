#include <Pack/RPKernel.h>

// TODO: The destructor matches, but this unit does not link yet:
// - Nothing references the vtable (the constructor was stripped from the
//   game), so the linker strips the vtable, the destructor and its thunk.
// - The original vtable is 0x18 bytes: one (0, 0) header, the thunk, the two
//   socket virtuals and the destructor. MWCC gives this class a 0x20-byte
//   vtable with a second, empty header in front.
// Both suggest this code is really the weak tail of RPSportsKokeshiLyt.cpp
// (an implicit destructor and vtable emitted there), not its own file.

/**
 * @brief Unknown data base class
 * @details The class below keeps a host I/O socket after 0xC bytes of
 * non-polymorphic data.
 */
struct RPSportsKokeshiLytDebugData {
    u32 unk0;
    u32 unk4;
    u32 unk8;
};

/**
 * @brief Debug socket left over from a stripped class
 */
class RPSportsKokeshiLytDebug : public RPSportsKokeshiLytDebugData,
                                public IRPSysHostIOSocket {
public:
    virtual ~RPSportsKokeshiLytDebug();
};

RPSportsKokeshiLytDebug::~RPSportsKokeshiLytDebug() {}
