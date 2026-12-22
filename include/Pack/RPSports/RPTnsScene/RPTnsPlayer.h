#ifndef RP_SPORTS_TNS_PLAYER_H
#define RP_SPORTS_TNS_PLAYER_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlDirMath.h>
#include <Pack/RPUtility/RP_DEBUG_STUB_2.h>
#include <nw4r/math.h>

//! @addtogroup rp_tns
//! @{

// Forward declarations
class RPGrpModel;
class RPGrpModelRecord;
class RPGrpShadowTexture;
class RPSportsFaceChanger;
class RPSysEffect;
class RPTnsAvatarBase;
class RPTnsBall;
class RPTnsCtrl;
class RPTnsPlayerData;
class RPTnsPlayerMoveBase;
class RPTnsRacket;
class RPTnsSound;
class RPTnsSwing;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Queue with a fixed capacity
 *
 * @tparam T Element type
 */
template <typename T> class RPTnsQueue {
public:
    /**
     * @brief Constructor
     *
     * @param capacity Maximum number of elements
     */
    RPTnsQueue(int capacity) {
        mpBegin = new T[capacity + 1];
        mpLast = mpBegin + capacity;
        Clear();
    }

    void Clear() {
        mpHead = mpBegin;
        mpIter = mpTail = mpBegin;
    }

    BOOL IsEmpty() const {
        return mpHead == mpTail;
    }

    /**
     * @brief Gets the first element, or NULL if the queue is empty
     */
    T Front() const {
        if (mpHead == mpTail) {
            return NULL;
        }
        return *mpHead;
    }

    /**
     * @brief Adds an element to the end, unless it is in the queue already or
     * the queue is full
     */
    void PushUnique(T data) {
        BOOL found = Contains(mpHead, mpTail, data);
        if (!found && Next(mpTail) != mpHead) {
            *mpTail = data;
            mpTail = Next(mpTail);
        }
    }

    /**
     * @brief Removes an element and closes the gap
     *
     * @return Whether the element was in the queue
     */
    BOOL Remove(T data) {
        // NOTE: The steps are written out, because MWCC reads mpLast again
        // for each call of an inline step function
        // TODO: RPTnsPlayer::RemoveBall keeps the queue in r5 and the end in
        // r6, the original has them the other way round
        // Tried without success: a separate erase or find function, a local for
        // the end, one shared temporary, a wrapper, and the step written out.
        // A ternary step (p + 1 > mpLast ? mpBegin : p + 1) puts the queue in
        // r6, but it adds instructions and moves the end to r7
        for (T* p = mpHead; p != mpTail; p = Next(p)) {
            if (data == *p) {
                T* pTail;
                T* pNext = p + 1;
                if (pNext > mpLast) {
                    pNext = mpBegin;
                }

                while (pNext != mpTail) {
                    if (pNext == mpIter) {
                        mpIter = p;
                    }
                    *p = *pNext;
                    p = pNext;

                    T* pTemp = pNext + 1;
                    if (pTemp > mpLast) {
                        pTemp = mpBegin;
                    }
                    pNext = pTemp;
                }

                if (mpTail == mpIter) {
                    pTail = mpTail - 1;
                    if (pTail < mpBegin) {
                        pTail = mpLast;
                    }
                    mpTail = pTail;
                    mpIter = pTail;
                } else {
                    pTail = mpTail - 1;
                    if (pTail < mpBegin) {
                        pTail = mpLast;
                    }
                    mpTail = pTail;
                }
                return TRUE;
            }
        }
        return FALSE;
    }

private:
    BOOL Contains(T* p, T* pEnd, T data) const {
        for (; p != pEnd; p = Next(p)) {
            if (data == *p) {
                return TRUE;
            }
        }
        return FALSE;
    }

    BOOL IsFull() const {
        return Next(mpTail) == mpHead;
    }

    T* Next(T* p) const {
        p++;
        if (p > mpLast) {
            p = mpBegin;
        }
        return p;
    }

private:
    T* mpBegin; // at 0x0
    T* mpLast;  // at 0x4
    T* mpHead;  // at 0x8
    T* mpTail;  // at 0xC
    T* mpIter;  // at 0x10
};

/**
 * @brief Tennis player
 */
class RPTnsPlayer : public RP_DEBUG_STUB_2 {
public:
    enum { cBallNum = 10, cEffectNum = 6, cViewNum = 2 };

    enum EState {
        EState_None,
        EState_Serve, //!< The player serves this point
        EState_Rally,
    };

    enum EFlag {
        EFlag_CanToss = 1 << 0,
        EFlag_2 = 1 << 2,
        EFlag_Hide = 1 << 3, //!< The model and the shadow are not drawn
        EFlag_4 = 1 << 4,
    };

    /**
     * @brief Side of the body that the ball comes to
     */
    enum ESide { ESide_0, ESide_1, ESide_None };

    /**
     * @brief Abilities for a skill level
     */
    struct Ability {
        f32 level;     // at 0x0, 0-2
        f32 walkSpeed; // at 0x4
        f32 dashSpeed; // at 0x8, for the step at the start of a swing
        f32 powerMax;  // at 0xC
        f32 powerMin;  // at 0x10
        f32 angleMax;  // at 0x14
        f32 angleMin;  // at 0x18
        f32 spinMax;   // at 0x1C
        f32 spinMin;   // at 0x20, magnitude of the negative spin
        f32 reach;     // at 0x24, chance that a CPU goes for a ball
        // Used as angleMax and angleMin by the CPU player with formation bit 1
        f32 formationAngleMax; // at 0x28
        f32 formationAngleMin; // at 0x2C
        f32 returnSpeed;       // at 0x30, for the walk back to the center
        f32 timing;            // at 0x34, for the swings of a CPU
    };

    /**
     * @brief Which data, control and movement a player uses
     */
    struct Kinds {
        int data; // at 0x0, index of the data and the avatar
        int ctrl; // at 0x4, RPTnsPlayerManager::ECtrl
        int move; // at 0x8, RPTnsPlayerManager::EMove
    };

public:
    RPTnsPlayer(int index);
    virtual ~RPTnsPlayer(); // at 0x8

    void LoadResource();

    void SetMove(RPTnsPlayerMoveBase* pMove);
    void SetSwing(RPTnsSwing* pSwing);
    void SetCtrl(RPTnsCtrl* pCtrl);
    void SetAvatar(RPTnsAvatarBase* pAvatar);

    void Reset();
    /**
     * @brief Resets the player for a new point
     */
    void StartPoint();

    void PreCalc();
    void SubCalc();
    void Calc();
    void CalcModel();
    void DrawShadow();

    /**
     * @brief Converts a vector between the court and the player's own half
     */
    void Mirror(nw4r::math::VEC3* pOut, const nw4r::math::VEC3* pIn) const;

    /**
     * @brief Gets the position in the player's own half
     */
    const nw4r::math::VEC3* GetPos() const;
    const nw4r::math::VEC3* GetVelocity() const;

    /**
     * @brief Gets the bit of the court position that picks the end
     */
    int GetCourtEnd() const;
    /**
     * @brief Gets the bit of the court position that picks one of the two
     * players of an end
     */
    int GetFormation() const;

    /**
     * @brief Gets the player with this index XOR 1, 2 or 3
     *
     * @details XOR 2 is the partner, the others are the opponents.
     */
    RPTnsPlayer* GetPlayerXor3() const;
    RPTnsPlayer* GetPlayerXor1() const;
    RPTnsPlayer* GetPlayerXor2() const;

    /**
     * @brief Tests whether the player's team has to hit the next ball
     */
    BOOL IsTurn() const;
    /**
     * @brief Gets the team, which stays the same when the teams change ends
     */
    int GetTeam() const;

    /**
     * @brief Sets the abilities for a level (0-2)
     */
    void SetLevel(f32 level);
    /**
     * @brief Sets the level of a CPU from the players of the game
     */
    void UpdateLevel();

    /**
     * @brief Puts the player at the position for the end of the game
     */
    void StartGameSet();

    /**
     * @brief Creates the records for the replay
     */
    void CreateRecord(u16 frames, RPGrpModel* pModel0, RPGrpModel* pModel1);

    /**
     * @brief Tosses a ball for a serve
     *
     * @return Whether a ball was tossed
     */
    BOOL Toss(f32 power);
    /**
     * @brief Starts a swing
     */
    void Swing(int type);
    /**
     * @brief Hits a ball
     */
    void Shot(RPTnsBall* pBall);
    /**
     * @brief Updates the predicted path of a ball and tells the players
     */
    void UpdateBallPath(RPTnsBall* pBall);

    /**
     * @brief Gets the ball to look at: the tossed, next or last one
     */
    RPTnsBall* GetBall() const;
    /**
     * @brief Gets the position of GetBall, or zero if there is none
     */
    const nw4r::math::VEC3* GetBallPos() const;

    // These call the movement
    int GetMoveSide() const;
    void MoveStep(int arg0);
    void SetMoveMode(int mode);

    // These save the state of the movement and the swing, and go back to it
    void SaveState();
    void RestoreState();

    void StartEffect(BOOL isGood);
    void StopEffect();

    void AddBall(RPTnsBall* pBall);
    void RemoveBall(RPTnsBall* pBall, BOOL isKeep);

    /**
     * @brief Sets which data, control and movement the player uses
     */
    void SetKinds(const Kinds& rKinds) {
        mDataIndex = rKinds.data;
        mCtrlKind = rKinds.ctrl;
        mMoveKind = rKinds.move;
    }

private:
    void UpdatePose();
    void PlaySound(u32 id, f32 volume);

public:
    RPTnsSound* mpSoundObject;           // at 0x4
    RPTnsAvatarBase* mpAvatar;           // at 0x8
    RPTnsPlayerMoveBase* mpMove;         // at 0xC
    RPTnsCtrl* mpCtrl;                   // at 0x10
    RPTnsSwing* mpSwing;                 // at 0x14
    RPGrpShadowTexture* mpShadow;        // at 0x18
    RPTnsRacket* mpRacket;               // at 0x1C
    RPSportsFaceChanger* mpFaceChanger;  // at 0x20
    RPGrpModelRecord* mpRecord0;         // at 0x24
    RPGrpModelRecord* mpRecord1;         // at 0x28
    int mDataIndex;                      // at 0x2C
    int mCtrlKind;                       // at 0x30
    int mMoveKind;                       // at 0x34
    RPTnsPlayerData* mpData;             // at 0x38
    BOOL mIsActive;                      // at 0x3C
    int mIndex;                          // at 0x40
    nw4r::math::VEC3 mPos;               // at 0x44, on the court
    RPUtlDir mDir;                       // at 0x50, on the court
    nw4r::math::VEC3 mAvatarPos;         // at 0x74, below mPos
    int mSide;                           // at 0x80, ESide
    Ability mAbility;                    // at 0x84
    int mState;                          // at 0xBC, EState
    u32 mFlags;                          // at 0xC0
    RPTnsQueue<RPTnsBall*>* mpBalls;     // at 0xC4, balls to hit
    RPTnsBall* mpTossBall;               // at 0xC8
    RPTnsBall* mpLastBall;               // at 0xCC
    RPSysEffect* mpEffects[cEffectNum][cViewNum]; // at 0xD0
};

//! @}

#endif
