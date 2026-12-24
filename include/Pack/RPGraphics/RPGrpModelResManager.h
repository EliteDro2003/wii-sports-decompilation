#ifndef RP_GRAPHICS_MODEL_RES_MANAGER_H
#define RP_GRAPHICS_MODEL_RES_MANAGER_H
#include <Pack/types_pack.h>

#include <Pack/RPAssert.h>

#include <egg/gfx.h>
#include <egg/math.h>

#include <nw4r/g3d.h>

//! @addtogroup rp_graphics
//! @{

//! Index of a resource in the list of RPGrpModelResManager
typedef u16 RPGrpHandle;

/**
 * @brief List of the graphics resources of a scene, each known by a handle
 *
 * RPGrpModelManager owns it. The scene sets the size of the list once with
 * CreateResourceList. CreateData then adds a resource file (.brres) that is
 * already in memory, or a single model, texture or animation, and returns its
 * handle. GetData gets the NW4R object of a handle, or of a part of a file.
 *
 * The manager does not load files, and it does not free their memory.
 */
class RPGrpModelResManager {
public:
    /**
     * @brief Resource type
     *
     * Only Type_Image and the types from Type_ResFile on have an object that
     * GetData can return.
     */
    enum Type {
        Type_None,

        // TODO(kiwi) My best guess is raw data outside of ResFile
        Type_Mdl,
        Type_Pltt,
        Type_Tex,
        Type_AnmChr,
        Type_AnmVis,
        Type_AnmClr,
        Type_AnmTexPat,
        Type_AnmTexSrt,
        Type_AnmShp,
        Type_AnmScn,

        //! JSystem texture (.bti)
        Type_Image,

        Type_ResFile,
        Type_ResMdl,
        Type_ResPltt,
        Type_ResTex,
        Type_ResAnmChr,
        Type_ResAnmVis,
        Type_ResAnmClr,
        Type_ResAnmTexPat,
        Type_ResAnmTexSrt,
        Type_ResAnmShp,
        Type_ResAnmScn,

        Type_Max
    };

private:
    // Forward declarations
    struct Data;
    template <int N> struct Int2Type;
    template <Type E, typename TInt2Type = Int2Type<E> > struct ResType;

private:
    //! Resource list. The index is the handle.
    Data* mpData; // at 0x0
    //! Capacity of the resource list
    u16 mBufferMax; // at 0x4

public:
    /**
     * @brief Gets the currently active instance
     */
    static RPGrpModelResManager* GetCurrent() {
        return spCurrent;
    }

    RPGrpModelResManager();

    /**
     * @brief Destructor
     */
    virtual ~RPGrpModelResManager() {} // at 0x8

    /**
     * @brief Becomes the currently active instance
     */
    void BecomeCurrent() {
        spCurrent = this;
    }

    /**
     * @brief Clears the currently active instance
     */
    static void SetCurrentNull() {
        spCurrent = NULL;
    }

    void Configure();
    void CreateResourceList(u16 num);
    void Terminate(RPGrpHandle handle);
    void TerminateAll();

    int SearchData(void* pBinary) const;

    RPGrpHandle CreateData(Type type, void* pBinary, u32 userData = 0);

    /**
     * @brief Adds a part of a resource file to the list
     *
     * @param type Type of the part
     * @param fileHandle Handle of the file (Type_ResFile)
     * @param pName Name of the part
     * @return Handle of the part. It is the old one when the part is already in
     * the list.
     */
    RPGrpHandle CreateData(Type type, RPGrpHandle fileHandle,
                           const char* pName) {
        return CreateData(type, GetPtr(type, fileHandle, pName));
    }

    void* GetPtr(Type type, RPGrpHandle handle, const char* pName) const;
    void* GetPtr(Type type, RPGrpHandle handle, int index) const;

    bool HasFile(Type type, RPGrpHandle handle, const char* pName) const;

    void GetResultTransform(RPGrpHandle handle, u16 idx, f32 frame,
                            EGG::Matrix34f* pRotTrans, EGG::Vector3f* pTrans,
                            EGG::Vector3f* pRotate, EGG::Vector3f* pScale);

    inline void GetResultTransform(RPGrpHandle handle, const char* pName,
                                   u16 idx, f32 frame,
                                   EGG::Matrix34f* pRotTrans,
                                   EGG::Vector3f* pTrans,
                                   EGG::Vector3f* pRotate,
                                   EGG::Vector3f* pScale);

    /**
     * @brief Gets the type of a resource (Type_None for a free entry)
     */
    Type GetType(RPGrpHandle handle) const {
        RP_ASSERT(handle < mBufferMax);
        return mpData[handle].type;
    }

    /**
     * @brief Gets the NW4R object of a resource
     *
     * @tparam E Resource type. It has to be the type of the handle.
     * @param handle Resource handle
     */
    template <Type E>                //
    inline typename ResType<E>::TRes //
    GetData(RPGrpHandle handle) const;

    /**
     * @brief Gets a part of a resource file by its index
     *
     * @tparam E Type of the part
     * @param handle Handle of the file (Type_ResFile)
     * @param idx Index among the parts of this type
     */
    template <Type E>                //
    inline typename ResType<E>::TRes //
    GetData(RPGrpHandle handle, int idx) const;

    /**
     * @brief Gets a part of a resource file by its name
     *
     * @tparam E Type of the part
     * @param handle Handle of the file (Type_ResFile)
     * @param pName Name of the part
     */
    template <Type E>                //
    inline typename ResType<E>::TRes //
    GetData(RPGrpHandle handle, const char* pName) const;

    /**
     * @brief Tests whether a resource has valid data
     *
     * @tparam E Resource type. It has to be the type of the handle.
     * @param handle Resource handle
     */
    template <Type E> //
    inline bool HasFile(RPGrpHandle handle) const {
        return GetData<E>(handle).IsValid();
    }

    /**
     * @brief Tests whether a resource file has a part with an index
     *
     * @tparam E Type of the part
     * @param handle Handle of the file (Type_ResFile)
     * @param idx Index among the parts of this type
     */
    template <Type E> //
    inline bool HasFile(RPGrpHandle handle, int idx) const {
        return GetData<E>(handle, idx).IsValid();
    }

    /**
     * @brief Tests whether a resource file has a part with a name
     *
     * @tparam E Type of the part
     * @param handle Handle of the file (Type_ResFile)
     * @param pName Name of the part
     */
    template <Type E> //
    inline bool HasFile(RPGrpHandle handle, const char* pName) const {
        return GetData<E>(handle, pName).IsValid();
    }

private:
    /**
     * @brief Entry of the resource list
     */
    struct Data {
        //! Resource type (Type_None: the entry is free)
        Type type; // at 0x0
        //! Raw data of the resource
        void* pBinary; // at 0x4
        //! Object for the raw data. ResType gives its class for each type.
        void* pRes; // at 0x8
        //! Value from the caller of CreateData. Not read.
        u32 userData; // at 0xC

        /**
         * @brief Marks this entry as free
         */
        void Reset() {
            pBinary = NULL;
            pRes = NULL;
            type = Type_None;
            userData = 0;
        }
    };

private:
    void InternalCreateData(RPGrpHandle handle, Type type, void* pBinary,
                            u32 userData = 0);

    static void InternalGetResultTransform(const nw4r::g3d::ResAnmChr chr,
                                           u16 idx, f32 frame,
                                           EGG::Matrix34f* pRotTrans,
                                           EGG::Vector3f* pTrans,
                                           EGG::Vector3f* pRotate,
                                           EGG::Vector3f* pScale);

private:
    //! Currently active instance
    static RPGrpModelResManager* spCurrent;
};

/******************************************************************************
 *
 * ResType
 *
 ******************************************************************************/

/**
 * @brief Class of the object that GetData returns for a Type value
 */
template <RPGrpModelResManager::Type E, typename TInt2Type>
struct RPGrpModelResManager::ResType {
    typedef typename TInt2Type::TRes TRes;
};

/******************************************************************************
 *
 * Int2Type specializations
 *
 ******************************************************************************/

// Int2Type for nw4r::g3d::ResFile
template <>
struct RPGrpModelResManager::Int2Type<RPGrpModelResManager::Type_ResFile> {
    typedef const nw4r::g3d::ResFile TRes;
};

// Int2Type for JSystem textures (.bti)
template <>
struct RPGrpModelResManager::Int2Type<RPGrpModelResManager::Type_Image> {
    typedef EGG::ResTIMG* TRes;
};

// Int2Type for nw4r::g3d resources
#define X(Y)                                                                   \
    template <>                                                                \
    struct RPGrpModelResManager::Int2Type<RPGrpModelResManager::Type_##Y> {    \
        typedef const nw4r::g3d::Y TRes;                                       \
    };

X(ResMdl)
X(ResPltt)
X(ResTex)
X(ResAnmChr)
X(ResAnmVis)
X(ResAnmClr)
X(ResAnmTexPat)
X(ResAnmTexSrt)
X(ResAnmShp)
X(ResAnmScn)

#undef X

/******************************************************************************
 *
 * GetData
 *
 ******************************************************************************/

// GetData for accessing resources by handle
template <RPGrpModelResManager::Type E>
inline typename RPGrpModelResManager::ResType<E>::TRes
RPGrpModelResManager::GetData(RPGrpHandle handle) const {
    RP_ASSERT(handle < mBufferMax);
    RP_ASSERT(mpData[handle].type == E);

    return *static_cast<typename ResType<E>::TRes*>(mpData[handle].pRes);
}

// GetData for accessing resources by name/index
#define X(Y)                                                                   \
    template <>                                                                \
    inline RPGrpModelResManager::ResType<RPGrpModelResManager::Type_##Y>::TRes \
    RPGrpModelResManager::GetData<RPGrpModelResManager::Type_##Y>(             \
        RPGrpHandle handle, int idx) const {                                   \
                                                                               \
        return GetData<Type_ResFile>(handle).Get##Y(idx);                      \
    }                                                                          \
                                                                               \
    template <>                                                                \
    inline RPGrpModelResManager::ResType<RPGrpModelResManager::Type_##Y>::TRes \
    RPGrpModelResManager::GetData<RPGrpModelResManager::Type_##Y>(             \
        RPGrpHandle handle, const char* pName) const {                         \
                                                                               \
        RP_ASSERT_MSG(GetData<Type_ResFile>(handle).Get##Y(pName).IsValid(),   \
                      "File not found.");     \
                                                                               \
        return GetData<Type_ResFile>(handle).Get##Y(pName);                    \
    }

X(ResMdl)
X(ResPltt)
X(ResTex)
X(ResAnmChr)
X(ResAnmVis)
X(ResAnmClr)
X(ResAnmTexPat)
X(ResAnmTexSrt)
X(ResAnmShp)
X(ResAnmScn)

#undef X

/******************************************************************************
 *
 * Inline functions
 *
 ******************************************************************************/

/**
 * @brief Gets the transformation of a node at a frame of an animation that lies
 * in a resource file
 *
 * An output that is NULL is left out.
 *
 * @param handle Handle of the file (Type_ResFile)
 * @param pName Name of the animation in the file
 * @param idx Node index in the animation
 * @param frame Animation frame
 * @param[out] pRotTrans Matrix with the rotation and the translation only
 * @param[out] pTrans X/Y/Z translation
 * @param[out] pRotate X/Y/Z rotation (in degrees)
 * @param[out] pScale X/Y/Z scale
 */
inline void RPGrpModelResManager::GetResultTransform(
    RPGrpHandle handle, const char* pName, u16 idx, f32 frame,
    EGG::Matrix34f* pRotTrans, EGG::Vector3f* pTrans, EGG::Vector3f* pRotate,
    EGG::Vector3f* pScale) {

    const nw4r::g3d::ResAnmChr chr =
        GetCurrent()->GetData<Type_ResAnmChr>(handle, pName);

    return InternalGetResultTransform(chr, idx, frame, pRotTrans, pTrans,
                                      pRotate, pScale);
}

//! @}

#endif
