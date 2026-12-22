#ifndef RP_SPORTS_TNS_OBJ_POOL_H
#define RP_SPORTS_TNS_OBJ_POOL_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RP_DEBUG_STUB_2.h>

//! @addtogroup rp_tns
//! @{

// NOTE: No official symbols exist for these classes. Names are guesses.

/**
 * @brief Doubly linked list with a fixed number of nodes
 * @details The list has a built-in iterator, which stays valid when an element
 * is removed.
 *
 * @tparam T Element type
 */
template <typename T> class RPTnsList {
private:
    struct Node {
        T* pData;    // at 0x0
        Node* pNext; // at 0x4
        Node* pPrev; // at 0x8

        Node() : pData(new T), pNext(NULL), pPrev(NULL) {}
    };

public:
    /**
     * @brief Constructor
     *
     * @param capacity Number of nodes to allocate
     */
    RPTnsList(int capacity) {
        mpNodes = new Node[capacity];
        mpLastNode = mpNodes + capacity - 1;
        Clear();
    }

    /**
     * @brief Removes every element
     */
    void Clear() {
        mUsed.pNext = NULL;
        mUsed.pPrev = NULL;
        mUnused.pPrev = NULL;
        mUnused.pNext = mpNodes;

        Node* pNode = mpNodes;
        do {
            pNode->pNext = pNode + 1;
            pNode++;
        } while (pNode < mpLastNode);
        pNode->pNext = NULL;

        mpIter = NULL;
        mpIterNext = NULL;
    }

    /**
     * @brief Adds an element to the front of the list
     * @return Whether there was room for the element
     */
    bool PushFront(T data) {
        Node* pNode = AllocNode();
        if (pNode == NULL) {
            return false;
        }

        *pNode->pData = data;
        pNode->pNext = mUsed.pNext;
        pNode->pPrev = &mUsed;
        if (mUsed.pNext != NULL) {
            mUsed.pNext->pPrev = pNode;
        }
        mUsed.pNext = pNode;
        return true;
    }

    /**
     * @brief Removes the first element
     * @return The element, or NULL if the list is empty
     */
    T PopFront() {
        T data;
        Node* pNode = mUsed.pNext;
        if (pNode == NULL) {
            return NULL;
        }

        data = *pNode->pData;
        FreeNode(pNode);
        return data;
    }

    /**
     * @brief Removes the specified element
     * @return Whether the element was in the list
     */
    bool Remove(T data) {
        for (Node* pNode = mUsed.pNext; pNode != NULL; pNode = pNode->pNext) {
            if (*pNode->pData == data) {
                FreeNode(pNode);
                return true;
            }
        }

        return false;
    }

    /**
     * @brief Removes the element that Next returned last
     * @return The element, or NULL if the iterator is not on one
     */
    T RemoveCurrent() {
        if (mpIter == NULL) {
            return NULL;
        }

        T data = *mpIter->pData;
        Unlink(mpIter);

        Node* pNode = mpIter;
        if (pNode == mpIterNext) {
            mpIterNext = mpIterNext->pNext;
        }
        PushUnused(pNode);
        return data;
    }

    /**
     * @brief Gets the first element, or NULL if the list is empty
     */
    T GetFirst() const {
        if (mUsed.pNext != NULL) {
            return *mUsed.pNext->pData;
        }

        return NULL;
    }

    /**
     * @brief Rewinds the iterator
     */
    void Rewind() {
        mpIter = NULL;
        mpIterNext = mUsed.pNext;
    }

    /**
     * @brief Advances the iterator
     * @return The next element, or NULL at the end of the list
     */
    T Next() {
        if (mpIterNext == NULL) {
            return NULL;
        }

        mpIter = mpIterNext;
        mpIterNext = mpIter->pNext;
        return *mpIter->pData;
    }

private:
    Node* AllocNode() {
        Node* pNode = mUnused.pNext;
        if (pNode != NULL) {
            mUnused.pNext = pNode->pNext;
        }
        return pNode;
    }

    void Unlink(Node* pNode) {
        if (pNode->pNext != NULL) {
            pNode->pNext->pPrev = pNode->pPrev;
        }
        if (pNode->pPrev != NULL) {
            pNode->pPrev->pNext = pNode->pNext;
        }
    }

    void PushUnused(Node* pNode) {
        pNode->pNext = mUnused.pNext;
        mUnused.pNext = pNode;
    }

    void FreeNode(Node* pNode) {
        Unlink(pNode);
        if (pNode == mpIterNext) {
            mpIterNext = mpIterNext->pNext;
        }
        PushUnused(pNode);
    }

private:
    Node* mpNodes;    // at 0x0
    Node* mpLastNode; // at 0x4
    Node mUsed;       // at 0x8
    Node mUnused;     // at 0x14
    Node* mpIter;     // at 0x20
    Node* mpIterNext; // at 0x24
};

/**
 * @brief Fixed set of objects, each of which is either active or free
 *
 * @tparam T Object type
 */
template <typename T> class RPTnsObjPool : public RP_DEBUG_STUB_2 {
public:
    /**
     * @brief Constructor
     *
     * @param num Number of objects to create
     */
    RPTnsObjPool(int num) : mNum(num) {
        mppObjs = new T*[num];

        int i = mNum - 1;
        do {
            mppObjs[i] = new T();
        } while (--i >= 0);

        mpActive = new RPTnsList<T*>(mNum);
        mpFree = new RPTnsList<T*>(mNum);
        FreeAll();
    }

    /**
     * @brief Destructor
     */
    virtual ~RPTnsObjPool() {} // at 0x8

    /**
     * @brief Makes every object free
     */
    void FreeAll() {
        mpActive->Clear();
        mpFree->Clear();

        int i = mNum - 1;
        do {
            mpFree->PushFront(mppObjs[i]);
        } while (--i >= 0);
    }

    /**
     * @brief Activates a free object
     * @return The object, or NULL if every object is active
     */
    T* Alloc() {
        T* pObj = mpFree->PopFront();
        if (pObj == NULL) {
            return NULL;
        }

        mpActive->PushFront(pObj);
        return pObj;
    }

    /**
     * @brief Makes an active object free
     */
    void Free(T* pObj) {
        if (mpActive->Remove(pObj)) {
            mpFree->PushFront(pObj);
        }
    }

    /**
     * @brief Makes the object that Next returned last free
     */
    void FreeCurrent() {
        T* pObj = mpActive->RemoveCurrent();
        if (pObj != NULL) {
            mpFree->PushFront(pObj);
        }
    }

    /**
     * @brief Starts iterating over the active objects
     */
    void Rewind() {
        mpActive->Rewind();
    }
    /**
     * @brief Gets the next active object, or NULL at the end
     */
    T* Next() {
        return mpActive->Next();
    }

    /**
     * @brief Gets the newest active object, or NULL if every object is free
     */
    T* GetFirst() const {
        return mpActive->GetFirst();
    }

    /**
     * @brief Gets an object by index, active or not
     */
    T* Get(int i) const {
        return mppObjs[i];
    }
    int GetNum() const {
        return mNum;
    }

private:
    T** mppObjs;             // at 0x4
    int mNum;                // at 0x8
    RPTnsList<T*>* mpActive; // at 0xC
    RPTnsList<T*>* mpFree;   // at 0x10
};

//! @}

#endif
