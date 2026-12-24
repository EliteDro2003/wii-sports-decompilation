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
     * @brief Creates an empty queue
     *
     * @param capacity Maximum number of elements. The ring buffer has one more,
     * to tell a full queue from an empty one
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
        // MATCH: The steps are written out, because MWCC reads mpLast again for
        // each call of Next. GetTail gives the queue and the end their
        // registers
        for (T* p = mpHead; p != GetTail(); p = Next(p)) {
            if (data == *p) {
                T* pTail;
                T* pNext = p + 1;
                if (pNext > mpLast) {
                    pNext = mpBegin;
                }

                while (pNext != GetTail()) {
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

                if (GetTail() == mpIter) {
                    pTail = GetTail() - 1;
                    if (pTail < mpBegin) {
                        pTail = mpLast;
                    }
                    mpTail = pTail;
                    mpIter = pTail;
                } else {
                    pTail = GetTail() - 1;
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
    T* GetTail() const {
        return mpTail;
    }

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
    T* mpBegin; // at 0x0, first slot of the ring buffer
    T* mpLast;  // at 0x4, last slot of the ring buffer
    T* mpHead;  // at 0x8, first element
    T* mpTail;  // at 0xC, slot after the last element
    T* mpIter;  // at 0x10, for a loop over the elements, which nothing uses
};

/**
 * @brief Tennis player
 *
 * @details RPTnsPlayerManager owns four of them. Players 0 and 2 are one team,
 * players 1 and 3 the other one. The work is done by exchangeable parts:
 * - RPTnsCtrl decides when to toss and swing, and where a shot goes
 * - RPTnsPlayerMoveBase walks and turns the player
 * - RPTnsSwing turns the racket and tests whether it hits a ball
 * - RPTnsAvatarBase shows the player
 *
 * The player connects them: it knows the balls that come to it, and tells the
 * other players and the rule about its shots.
 */
class RPTnsPlayer : public RP_DEBUG_STUB_2 {
public:
    enum { cBallNum = 10, cEffectNum = 6, cViewNum = 2 };

    enum EState {
        EState_None,
        EState_Serve, //!< The next shot is the serve
        EState_Rally,
    };

    /**
     * @brief Effects of mpEffects. The ones before EEffect_Cpu are for the
     * colors of the players 1 to 4
     */
    enum EEffect {
        EEffect_Cpu = 4, //!< A CPU won the point
        EEffect_Miss,    //!< The team lost the point
    };

    /**
     * @brief Flags of mFlags. Bit 1 makes the head look at the camera, but
     * nothing sets it
     */
    enum EFlag {
        EFlag_CanToss = 1 << 0,
        EFlag_FixHead = 1 << 2,  //!< The head only follows the animation
        EFlag_Hide = 1 << 3,     //!< The model and the shadow are not drawn
        EFlag_HangHead = 1 << 4, //!< The head hangs down, after a lost match
    };

    /**
     * @brief Side of the body that the ball comes to
     */
    enum ESide { ESide_Right, ESide_Left, ESide_None };

    /**
     * @brief Abilities for a skill level
     */
    struct Ability {
        f32 level;     // at 0x0, 0-2
        f32 walkSpeed; // at 0x4, factor
        f32 dashSpeed; // at 0x8, factor for the step at the start of a swing
        f32 powerMax;  // at 0xC
        f32 powerMin;  // at 0x10
        f32 heightMax; // at 0x14, height of a shot. 1 is a lob
        f32 heightMin; // at 0x18
        f32 spinMax;   // at 0x1C, strongest topspin
        f32 spinMin;   // at 0x20, strongest backspin, without its sign
        f32 chaseRate; // at 0x24, how often a CPU at the net goes for a ball
        // These replace heightMax and heightMin for a CPU that is at the net
        // when SetLevel runs
        f32 netHeightMax; // at 0x28
        f32 netHeightMin; // at 0x2C
        f32 returnRate;   // at 0x30, part of the way back after a shot
        // Longest random delay before a CPU swings at a fast ball
        f32 delayMax; // at 0x34, in units of 10 frames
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
    void StartPoint();

    void PreCalc();
    void SubCalc();
    void Calc();
    void CalcModel();
    void DrawShadow();

    void Mirror(nw4r::math::VEC3* pOut, const nw4r::math::VEC3* pIn) const;

    const nw4r::math::VEC3* GetPos() const;
    const nw4r::math::VEC3* GetVelocity() const;

    int GetCourtEnd() const;
    int GetFormation() const;

    // The numbers do not tell the place: each opponent can be at the net
    RPTnsPlayer* GetOpponent1() const;
    RPTnsPlayer* GetOpponent0() const;
    RPTnsPlayer* GetPartner() const;

    BOOL IsTurn() const;
    int GetTeam() const;

    void SetLevel(f32 level);
    void UpdateLevel();

    void StartGameSet();

    void CreateRecord(u16 frames, RPGrpModel* pBodyModel,
                      RPGrpModel* pHeadModel);

    BOOL Toss(f32 power);
    void Swing(int type);
    void Shot(RPTnsBall* pBall);
    void UpdateBallPath(RPTnsBall* pBall);

    RPTnsBall* GetBall() const;
    const nw4r::math::VEC3* GetBallPos() const;

    // These call GetSide, Step and SetMode of the movement
    int GetMoveSide() const;
    void MoveStep(int isReal);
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
    RPGrpModelRecord* mpBodyRecord;      // at 0x24, for the replay
    RPGrpModelRecord* mpHeadRecord;      // at 0x28, for the replay
    int mDataIndex;                      // at 0x2C, see Kinds
    int mCtrlKind;                       // at 0x30, see Kinds
    int mMoveKind;                       // at 0x34, see Kinds
    RPTnsPlayerData* mpData;             // at 0x38
    BOOL mIsActive;                      // at 0x3C
    int mIndex;                          // at 0x40
    nw4r::math::VEC3 mPos;               // at 0x44, on the court
    RPUtlDir mDir;                       // at 0x50, on the court
    nw4r::math::VEC3 mAvatarPos;         // at 0x74, like mPos when upright
    int mSide;                           // at 0x80, ESide
    Ability mAbility;                    // at 0x84
    int mState;                          // at 0xBC, EState
    u32 mFlags;                          // at 0xC0, EFlag
    RPTnsQueue<RPTnsBall*>* mpBalls;     // at 0xC4, balls to hit
    RPTnsBall* mpTossBall;               // at 0xC8, its own toss for a serve
    RPTnsBall* mpLastBall;               // at 0xCC, last one hit or missed
    //! Effects at the end of a point, one for each view of the court
    RPSysEffect* mpEffects[cEffectNum][cViewNum]; // at 0xD0
};

//! @}

#endif
