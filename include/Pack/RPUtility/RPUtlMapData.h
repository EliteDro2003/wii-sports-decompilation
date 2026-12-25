#ifndef RP_UTILITY_MAP_DATA_H
#define RP_UTILITY_MAP_DATA_H
#include <Pack/types_pack.h>

#include <egg/core.h>

//! @addtogroup rp_utility
//! @{

// NOTE: No official symbols exist for this class. Every name below is a guess
// based on behavior.

/**
 * @brief View of a map file: placed objects, paths and path points
 * @details The view shows only the objects of one group, and those of group 0.
 * The file itself belongs to the caller. Golf uses it for its courses and reads
 * only the objects.
 */
class RPUtlMapData {
public:
    /**
     * @brief Path point
     */
    struct Point {
        char unk0[0x14]; // at 0x0
    };

    /**
     * @brief Path
     */
    struct Path {
        char unk0[0x18]; // at 0x0
        //! First point (file offset is an index)
        Point* pPoints; // at 0x18
        char unk1C[0x20 - 0x1C]; // at 0x1C
    };

    /**
     * @brief Placed object
     */
    struct Object {
        //! Kind of object (each game has its own values)
        u32 type; // at 0x0
        //! Group the object belongs to (0 for every group)
        u8 group; // at 0x4
        //! Holds the place from 0x8 on, see RPGolModel::Placement
        char unk5[0x44 - 0x5]; // at 0x5
        //! Path the object follows (file offset is an index, -1 for none)
        Path* pPath; // at 0x44
        //! Parameters (their use depends on the type)
        s16 params[2]; // at 0x48
        char unk4C[0x58 - 0x4C]; // at 0x4C

        /**
         * @brief Whether a view of a group shows this object
         */
        bool IsInGroup(u16 viewGroup) const {
            bool in = false;
            if (group == 0 || group == viewGroup) {
                in = true;
            }
            return in;
        }
    };

    /**
     * @brief File header
     */
    struct Header {
        char unk0[0x8]; // at 0x0
        //! See EFlag
        u16 flags; // at 0x8
        char unkA[0x10 - 0xA]; // at 0xA
        //! Number of objects
        u16 objectNum; // at 0x10
        //! Number of paths
        u16 pathNum; // at 0x12
        //! Number of points
        u16 pointNum; // at 0x14
        char unk16[0x40 - 0x16]; // at 0x16
        //! Objects (file offset)
        Object* pObjects; // at 0x40
        //! Paths (file offset)
        Path* pPaths; // at 0x44
        //! Points (file offset)
        Point* pPoints; // at 0x48
    };

    enum EFlag {
        EFlag_Relocated = 1 << 0, //!< The file holds pointers, not offsets
    };

public:
    static RPUtlMapData* Create(void* pData, u16 group, EGG::Heap* pHeap);

    u16 GetObjectNum() const;
    Object* GetObject(u16 idx) const;
    inline Object* FindObjectIn(Header* pHeader, u16 num, u16 idx) const;

private:
    RPUtlMapData(void* pData, u16 group)
        : mpHeader(static_cast<Header*>(pData)), mGroup(group) {}

    void Relocate();

private:
    Header* mpHeader; // at 0x0
    u16 mGroup;       // at 0x4
};

//! @}

#endif
