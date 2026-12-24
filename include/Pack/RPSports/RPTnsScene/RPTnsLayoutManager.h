#ifndef RP_SPORTS_TNS_LAYOUT_MANAGER_H
#define RP_SPORTS_TNS_LAYOUT_MANAGER_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RP_DEBUG_STUB_2.h>

//! @addtogroup rp_tns
//! @{

// Forward declarations
class RPTnsBallScore2D;
class RPTnsLytBase;
class RPTnsLytCamera;
class RPTnsLytPosSelect;
class RPTnsLytText;
class RPTnsLytTrainingPoint;
class RPTnsLytTrainingRemains;
class RPTnsLytVsScore;
class RPTnsMiss2D;
class RPTnsNameIcon2D;
class RPTnsServerIcon2D;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Ring buffer of pointers with a built-in iterator
 *
 * @tparam T Element type
 */
template <typename T> class RPTnsRingList {
public:
    /**
     * @brief Constructor
     *
     * @param capacity Maximum number of elements
     */
    RPTnsRingList(int capacity) {
        // One slot always stays empty, to tell a full ring from an empty one
        mpBegin = new T[capacity + 1];
        mpEnd = mpBegin + capacity;
        mpHead = mpBegin;
        mpTail = mpBegin;
        mpIter = mpBegin;
    }

    /**
     * @brief Adds an element to the end, unless the ring is full
     */
    void PushBack(T data) {
        if (GetNext(mpTail) != mpHead) {
            *mpTail = data;
            mpTail = GetNext(mpTail);
        }
    }

    /**
     * @brief Rewinds the iterator
     */
    void Rewind() {
        mpIter = mpHead;
    }

    /**
     * @brief Advances the iterator
     * @return The next element, or NULL at the end
     */
    T Next() {
        if (mpIter == mpTail) {
            return NULL;
        }

        T data = *mpIter;
        mpIter = GetNext(mpIter);
        return data;
    }

private:
    T* GetNext(T* pSlot) const {
        pSlot++;
        if (pSlot > mpEnd) {
            pSlot = mpBegin;
        }
        return pSlot;
    }

private:
    T* mpBegin; // at 0x0
    T* mpEnd;   // at 0x4, last slot
    T* mpHead;  // at 0x8
    T* mpTail;  // at 0xC
    T* mpIter;  // at 0x10
};

/**
 * @brief Owner of the Tennis layouts and 2D icons
 *
 * @details RPTnsMain has one. It creates the layouts that the game needs, so
 * the pointers to the others stay NULL. Each function below calls the same
 * event of every layout, in the order of the constructor. A later layout is
 * drawn over an earlier one.
 */
class RPTnsLayoutManager : public RP_DEBUG_STUB_2 {
public:
    //! Maximum number of layouts
    static const int LAYOUT_MAX = 10;

public:
    RPTnsLayoutManager();
    virtual ~RPTnsLayoutManager(); // at 0x8

    void LoadResource();
    void Reset();
    void Calc();
    void CalcView();
    void UserDraw();
    void PauseCallBack(bool enter);

    RPTnsLytPosSelect* GetLytPosSelect() const {
        return mpLytPosSelect;
    }
    RPTnsServerIcon2D* GetServerIcon() const {
        return mpServerIcon;
    }
    RPTnsMiss2D* GetMiss() const {
        return mpMiss;
    }
    RPTnsBallScore2D* GetBallScore() const {
        return mpBallScore;
    }
    RPTnsNameIcon2D* GetNameIcon() const {
        return mpNameIcon;
    }
    RPTnsLytVsScore* GetLytVsScore() const {
        return mpLytVsScore;
    }
    RPTnsLytText* GetLytText() const {
        return mpLytText;
    }

public:
    RPTnsRingList<RPTnsLytBase*>* mpLayouts;       // at 0x4, all that exist
    RPTnsServerIcon2D* mpServerIcon;               // at 0x8
    RPTnsMiss2D* mpMiss;                           // at 0xC
    RPTnsBallScore2D* mpBallScore;                 // at 0x10
    RPTnsLytVsScore* mpLytVsScore;                 // at 0x14
    RPTnsLytPosSelect* mpLytPosSelect;             // at 0x18
    RPTnsLytTrainingPoint* mpLytTrainingPoint;     // at 0x1C
    RPTnsLytTrainingRemains* mpLytTrainingRemains; // at 0x20
    RPTnsLytText* mpLytText;                       // at 0x24
    RPTnsNameIcon2D* mpNameIcon;                   // at 0x28
    RPTnsLytCamera* mpLytCamera;                   // at 0x2C
};

//! @}

#endif
