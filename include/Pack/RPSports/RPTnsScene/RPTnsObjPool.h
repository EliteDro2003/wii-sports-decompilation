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
 * MATCH: The node accessors decide what MWCC inlines in the constructor of
 * RPTnsObjPool: RPTnsBallManager stays below the limit of inline_max_size, and
 * the other pools do not.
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

        Node* GetNext() const {
            return pNext;
        }
        void SetNext(Node* pNode) {
            pNext = pNode;
        }
        Node* GetPrev() const {
            return pPrev;
        }
        void SetPrev(Node* pNode) {
            pPrev = pNode;
        }
    };

public:
    /**
     * @brief Creates an empty list
     *
     * @param capacity Largest number of elements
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
        mUsed.SetNext(NULL);
        mUsed.SetPrev(NULL);
        mUnused.SetPrev(NULL);
        mUnused.SetNext(mpNodes);

        Node* pNode = mpNodes;
        do {
            pNode->SetNext(pNode + 1);
            pNode++;
        } while (pNode < mpLastNode);
        pNode->SetNext(NULL);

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
        pNode->SetNext(mUsed.GetNext());
        pNode->SetPrev(&mUsed);
        if (mUsed.GetNext() != NULL) {
            mUsed.GetNext()->SetPrev(pNode);
        }
        mUsed.SetNext(pNode);
        return true;
    }

    /**
     * @brief Removes the first element
     * @return The element, or NULL if the list is empty
     */
    T PopFront() {
        // MATCH: GetNext changes the registers when the result is not used
        // (RPTnsAudience::SetRatio)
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
        for (Node* pNode = mUsed.GetNext(); pNode != NULL;
             pNode = pNode->GetNext()) {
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
            mpIterNext = mpIterNext->GetNext();
        }
        PushUnused(pNode);
        return data;
    }

    /**
     * @brief Gets the first element, or NULL if the list is empty
     */
    T GetFirst() const {
        if (mUsed.GetNext() != NULL) {
            return *mUsed.GetNext()->pData;
        }

        return NULL;
    }

    /**
     * @brief Rewinds the iterator
     */
    void Rewind() {
        mpIter = NULL;
        mpIterNext = mUsed.GetNext();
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
        mpIterNext = mpIter->GetNext();
        return *mpIter->pData;
    }

private:
    Node* AllocNode() {
        Node* pNode = mUnused.GetNext();
        if (pNode != NULL) {
            mUnused.SetNext(pNode->GetNext());
        }
        return pNode;
    }

    void Unlink(Node* pNode) {
        if (pNode->GetNext() != NULL) {
            pNode->GetNext()->SetPrev(pNode->GetPrev());
        }
        if (pNode->GetPrev() != NULL) {
            pNode->GetPrev()->SetNext(pNode->GetNext());
        }
    }

    void PushUnused(Node* pNode) {
        pNode->SetNext(mUnused.GetNext());
        mUnused.SetNext(pNode);
    }

    void FreeNode(Node* pNode) {
        Unlink(pNode);
        if (pNode == mpIterNext) {
            mpIterNext = mpIterNext->GetNext();
        }
        PushUnused(pNode);
    }

private:
    Node* mpNodes;    // at 0x0
    Node* mpLastNode; // at 0x4
    Node mUsed;       // at 0x8, head of the elements, not an element itself
    Node mUnused;     // at 0x14, head of the free nodes
    Node* mpIter;     // at 0x20, node that Next returned last
    Node* mpIterNext; // at 0x24, node that Next returns next
};

/**
 * @brief Fixed set of objects, each of which is either active or free
 *
 * MATCH: The destructor must stay implicit. An explicit one changes the order
 * of the weak destructors.
 *
 * @tparam T Object type
 */
template <typename T> class RPTnsObjPool : public RP_DEBUG_STUB_2 {
public:
    /**
     * @brief Creates the objects, which are all free
     *
     * @param num Number of objects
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
