#ifndef RP_GRAPHICS_MODEL_MISC_H
#define RP_GRAPHICS_MODEL_MISC_H
#include <Pack/types_pack.h>

#include <egg/core.h>

//! @addtogroup rp_graphics
//! @{

/**
 * @brief Miscellaneous settings for model materials, from a pmmisc file
 *
 * RPGrpModelManager owns it. Baseball and Golf load a file into it, but that
 * has no effect, because SetBinaryInner is empty.
 */
class RPGrpModelMisc : public EGG::IBinary<RPGrpModelMisc> {
public:
    /**
     * @brief Material that the settings are for
     */
    struct MatTarget {
        char name[32]; // at 0x0
        bool unk20;    // at 0x20, unknown
        f32 unk24;     // at 0x24, unknown
    };

    /**
     * @brief Main binary file structure
     */
    struct BinData {
        u16 targetNum;       // at 0x10
        MatTarget targets[]; // at 0x14
    };

    // NOTE: The declaration order decides the order of the weak functions.

    virtual const char* GetBinaryType() const override; // at 0x10

    /**
     * @brief Gets the binary version of this object
     */
    virtual u8 GetVersion() const override { // at 0x18
        return VERSION;
    }

    virtual ~RPGrpModelMisc() {} // at 0x1C

    /**
     * @brief Deserializes this object from a binary file
     *
     * @param rBinary Binary file contents
     */
    virtual void SetBinaryInner(const Bin& /* rBinary */) override { // at 0x8
        // Stubbed out in revision 1
    }

    /**
     * @brief Serializes this object to a binary file
     *
     * @param[out] pBinary Binary file contents
     */
    virtual void GetBinaryInner(Bin* /* pBinary */) const override { // at 0xC
        // Stubbed out in revision 1
    }

    /**
     * @brief Gets the size of this object's binary file
     */
    virtual u32 GetBinarySize() const override { // at 0x14
        return sizeof(Bin);
    }

private:
    //! Version of this file's specification
    static const u8 VERSION = 0;
};

//! @}

#endif
