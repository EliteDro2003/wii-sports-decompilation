#ifndef RP_SPORTS_TNS_BALL_H
#define RP_SPORTS_TNS_BALL_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPTnsScene/RPTnsBallRecorder.h>
#include <Pack/RPUtility/RPUtlDirMath.h>
#include <Pack/RPUtility/RPUtlModel.h>
#include <nw4r/math.h>

//! @addtogroup rp_tns
//! @{

// Forward declarations
class RPTnsBallManager;
class RPTnsBallPredict;
class RPTnsPlayer;
class RPTnsSound;
class RPUtlSimpleShadow;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Tennis ball
 *
 * @details RPTnsBallManager owns the balls and hands them out from a pool.
 *
 * SubCalc moves the ball in small steps, four per frame, and velocities are per
 * step. Step does the physics: drag, gravity, the lift from the rotation, and
 * the collisions with the objects of the court. The objects call Collide, which
 * only collects the changes. ApplyCollision adds them at the end of the step.
 *
 * SubCalc reports the bounces to the rule of the game mode, which decides who
 * gets the point.
 *
 * To find out where the ball will be, the game runs Step many times on the real
 * ball and then loads its saved state again (Predict and RPTnsBallPredict).
 *
 * 10 units are about 1 meter, by the size of the court. Positive Z is the near
 * end of the court, and the net is at Z = 0.
 */
class RPTnsBall : public RPUtlModel {
public:
    enum { cTrailNum = 30, cSaveNum = 4 };

    enum EState {
        EState_None,
        EState_Toss,  //!< Tossed for a serve
        EState_Serve, //!< Served, and not returned yet
        EState_Shot,  //!< Hit after the serve
        //! Out of play in a training game. It stays on the court, turns dark,
        //! and collides with the other dead balls
        EState_Dead,
    };

    /**
     * @brief Flags in mFlags
     */
    enum EFlag {
        EFlag_InAir = 1 << 0,     //!< Touched nothing in the last step
        EFlag_Trainer = 1 << 1,   //!< Served by the trainer, never read
        EFlag_FastServe = 1 << 2, //!< Leaves a smoke trail
        EFlag_Smoke = 1 << 3,     //!< Smoke in the next frame, toggles
    };

    /**
     * @brief Flags in mHitFlags and mHitHistory
     */
    enum EHit {
        EHit_Wall = 1 << 0, //!< Training wall
        EHit_Net = 1 << 1,
        EHit_Court = 1 << 2,       //!< ESurface_Court of RPTnsField
        EHit_OtherGround = 1 << 3, //!< ESurface_Ground of RPTnsField
        EHit_Target = 1 << 4,      //!< Target on the training wall
        EHit_Pole = 1 << 5,        //!< A pole of RPTnsPole (HIT_POLE there)
        EHit_Other = 1 << 6,       //!< ESurface_Wall of RPTnsField, or net post
        EHit_Goal = 1 << 7,        //!< Between the poles (HIT_GOAL there)

        EHit_Ground = EHit_Court | EHit_OtherGround,
        //! These take away the rotation of the ball
        EHit_Stop = EHit_Wall | EHit_Target,
    };

    /**
     * @brief Flags from GetArea
     */
    enum EArea {
        EArea_FarEnd = 1 << 0, //!< Negative Z
        EArea_Out = 1 << 1,    //!< Outside the lines of the doubles court
        // Service boxes on the left and on the right of the players at that
        // end, when they look at the net. A serve goes from right to right, or
        // from left to left.
        EArea_ServiceLeft = 1 << 2,
        EArea_ServiceRight = 1 << 3,
    };

    /**
     * @brief Smallest and largest change from the collisions of a step
     *
     * @details The sum of both is applied. Two surfaces that push in the same
     * direction do not push the ball twice as far this way.
     */
    struct Range {
        nw4r::math::VEC3 min; // at 0x0
        nw4r::math::VEC3 max; // at 0xC

        Range() : min(0.0f, 0.0f, 0.0f), max(0.0f, 0.0f, 0.0f) {}

        void Clear() {
            min.x = min.y = min.z = 0.0f;
            max.x = max.y = max.z = 0.0f;
        }

        /**
         * @brief Extends the range to a value, for each axis on its own
         */
        void Add(const nw4r::math::VEC3& rVec) {
            if (rVec.x < min.x) {
                min.x = rVec.x;
            } else if (rVec.x > max.x) {
                max.x = rVec.x;
            }

            if (rVec.y < min.y) {
                min.y = rVec.y;
            } else if (rVec.y > max.y) {
                max.y = rVec.y;
            }

            if (rVec.z < min.z) {
                min.z = rVec.z;
            } else if (rVec.z > max.z) {
                max.z = rVec.z;
            }
        }
    };

public:
    RPTnsBall();
    virtual ~RPTnsBall(); // at 0x8

    void LoadResource();
    void Reset();

    void PreCalc();
    void SubCalc();
    void Calc();
    void CalcModel();
    void Entry();
    void DrawShadow();
    void Draw();

    BOOL Toss(const nw4r::math::VEC3* pPos, f32 power);
    void Serve(const nw4r::math::VEC3* pVelocity, RPTnsPlayer* pPlayer);
    void Shoot(const nw4r::math::VEC3* pVelocity, RPTnsPlayer* pPlayer);
    void SetSpin(f32 spin);
    void Stop();

    void Step(BOOL isReal);
    void Predict(int step, nw4r::math::VEC3* pPos,
                 nw4r::math::VEC3* pVelocity);

    void Save(void* pBuffer);
    void Load(const void* pBuffer);

    BOOL Collide(const nw4r::math::VEC3* pNormal, f32 depth, f32 friction,
                 f32 bounce);
    BOOL Collide(const nw4r::math::VEC3* pVelocity,
                 const nw4r::math::VEC3* pNormal, f32 depth, f32 friction,
                 f32 bounce);
    BOOL CollideBall(RPTnsBall* pOther);

    void ClearCollision();
    void ApplyCollision();

    void PlaySound(u32 id, int view);

    u32 GetArea() const;

    /**
     * @brief Remembers that the ball touched something
     *
     * @param flag What it touched, see EHit
     */
    void AddHit(u32 flag) {
        mHitFlags |= flag;
        mHitHistory |= flag;
    }

private:
    void CalcColor() DECOMP_DONT_INLINE;

    void CalcSpeedRate();
    void ClearTrail();

public:
    nw4r::math::VEC3 mTrail[cTrailNum]; // at 0x44, last positions, never read
    nw4r::math::VEC3* mpTrail;          // at 0x1AC, next entry of mTrail
    BOOL mIsActive;                     // at 0x1B0
    RPTnsSound* mpSoundObject;          // at 0x1B4
    nw4r::math::VEC3 mVelocity;         // at 0x1B8, per step
    int mState;                         // at 0x1C4, see EState
    u32 mFlags;                         // at 0x1C8, see EFlag
    int mBoundNum;                      // at 0x1CC, bounces since the last hit
    int mStep;                          // at 0x1D0, steps since the last hit
    RPUtlSimpleShadow* mpShadow;        // at 0x1D4
    f32 mSpeedRate;                     // at 0x1D8, 0-1, see SPEED_MAX
    RPTnsPlayer* mpPlayer;              // at 0x1DC, last hit, NULL after a wall
    RPTnsBallPredict* mpPredict;        // at 0x1E0
    u32 mHitFlags;                      // at 0x1E4, in the last step, see EHit
    u32 mHitHistory;                    // at 0x1E8, all since the reset
    int mSwingType;                     // at 0x1EC, see RPTnsSwing::EState
    RPTnsBallRecorder* mpRecorder;      // at 0x1F0
    RPTnsBallRecord mRecord;            // at 0x1F4
    nw4r::math::VEC3 mViewPos;          // at 0x1F8, of the drawn model
    f32 mBrightness;                    // at 0x204, 1 is normal, 0 is dark
    RPTnsBallManager* mpManager;        // at 0x208
    nw4r::math::VEC3 mRotation;         // at 0x20C, axis times radians per step
    f32 mCurve;                         // at 0x218, positive is to the right
    Range mPosRange;                    // at 0x21C
    Range mVelocityRange;               // at 0x234
    Range mRotationRange;               // at 0x24C
    nw4r::math::VEC2 unk264;            // at 0x264, set to 0, never read
    void* mpSave;                       // at 0x26C, for Save, only 1 of 4 used
    void* mpPredictSave;                // at 0x270, the same, for Predict
};

//! @}

#endif
