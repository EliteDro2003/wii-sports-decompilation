#include <types.h>

#include <new>

// Names in this file are guesses, except for the functions and the class

typedef void* (*ConstructorDestructor)(void* object, int flags);

// Destroys the elements that were already made when a constructor throws
class __partial_array_destructor {
private:
    void* mArray;                      // at 0x0
    size_t mSize;                      // at 0x4
    size_t mCount;                     // at 0x8
    ConstructorDestructor mDestructor; // at 0xC

public:
    size_t mIndex; // at 0x10

public:
    __partial_array_destructor(void* array, size_t size, size_t count,
                               ConstructorDestructor destructor) {
        mArray = array;
        mSize = size;
        mCount = count;
        mDestructor = destructor;
        mIndex = 0;
    }

    ~__partial_array_destructor() {
        char* p;

        if (mIndex < mCount && mDestructor != NULL) {
            for (p = (char*)mArray + mSize * mIndex; mIndex > 0; mIndex--) {
                p -= mSize;
                mDestructor(p, -1);
            }
        }
    }
};

// Kept in front of the elements of a new array
struct ArrayHeader {
    size_t size;  // at 0x0
    size_t count; // at 0x4
    u8 pad[8];    // at 0x8
};

extern "C" {

void* __construct_new_array(void* block, ConstructorDestructor constructor,
                            ConstructorDestructor destructor, size_t size,
                            size_t count) {
    char* array = (char*)block;

    if (array != NULL) {
        ArrayHeader* header = (ArrayHeader*)array;

        header->size = size;
        header->count = count;
        array += sizeof(ArrayHeader);

        if (constructor != NULL) {
            __partial_array_destructor guard(array, size, count, destructor);
            char* p;

            for (p = array; guard.mIndex < count; guard.mIndex++, p += size) {
                constructor(p, 1);
            }
        }
    }

    return array;
}

void __construct_array(void* array, ConstructorDestructor constructor,
                       ConstructorDestructor destructor, size_t size,
                       size_t count) {
    __partial_array_destructor guard(array, size, count, destructor);
    char* p;

    for (p = (char*)array; guard.mIndex < count; guard.mIndex++, p += size) {
        constructor(p, 1);
    }
}

void __destroy_arr(void* array, ConstructorDestructor destructor, size_t size,
                   size_t count) {
    char* p;

    for (p = (char*)array + size * count; count > 0; count--) {
        p -= size;
        destructor(p, -1);
    }
}

} // extern "C"
