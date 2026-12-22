#ifndef RP_SPORTS_TNS_BALL_H
#define RP_SPORTS_TNS_BALL_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlDirMath.h>
#include <Pack/RPUtility/RPUtlModel.h>
#include <nw4r/math.h>

//! @addtogroup rp_tns
//! @{

// Forward declarations
class RPTnsBallManager;
class RPTnsBallPredict;
class RPTnsBallRecorder;
class RPTnsPlayer;
class RPTnsSound;
class RPUtlSimpleShadow;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Tennis ball
 */
class RPTnsBall : public RPUtlModel {
public:
    enum { cTrailNum = 30, cSaveNum = 4 };

    enum EState {
        EState_None,
        EState_Toss,  // Tossed for a serve
        EState_Serve, // Served
        EState_Shot,  // Hit after the serve
        EState_Practice, // Only touches other balls in this state
    };

    /**
     * @brief Flags in mFlags
     */
    enum EFlag {
        EFlag_InAir = 1 << 0,     // Touched nothing in the last step
        EFlag_Trainer = 1 << 1,   // Served by the trainer
        EFlag_FastServe = 1 << 2, // Leaves a smoke trail
        EFlag_Smoke = 1 << 3,     // Toggles each frame of the smoke trail
    };

    /**
     * @brief Flags in mHitFlags and mHitHistory
     */
    enum EHit {
        EHit_Wall = 1 << 0, // Training wall
        EHit_Net = 1 << 1,
        // Two kinds of ground
        EHit_Ground0 = 1 << 2,
        EHit_Ground1 = 1 << 3,
        EHit_Unk4 = 1 << 4,
        EHit_Other = 1 << 6, // Fence, net post

        EHit_Ground = EHit_Ground0 | EHit_Ground1,
        EHit_Stop = EHit_Wall | EHit_Unk4,
    };

    /**
     * @brief Flags from GetArea
     */
    enum EArea {
        EArea_FarEnd = 1 << 0, // Negative Z
        EArea_Out = 1 << 1,
        // Diagonal pairs of service boxes
        EArea_Service0 = 1 << 2,
        EArea_Service1 = 1 << 3,
    };

    /**
     * @brief Smallest and largest change from the collisions of a step
     */
    struct Range {
        nw4r::math::VEC3 min; // at 0x0
        nw4r::math::VEC3 max; // at 0xC

        Range() : min(0.0f, 0.0f, 0.0f), max(0.0f, 0.0f, 0.0f) {}

        void Clear() {
            min.x = min.y = min.z = 0.0f;
            max.x = max.y = max.z = 0.0f;
        }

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

    /**
     * @brief State that is recorded for the replay
     */
    struct Record {
        u8 isVisible : 1; // at 0x0
    };

public:
    RPTnsBall();
    virtual ~RPTnsBall(); // at 0x8

    void LoadResource();
    void Reset();

    void PreCalc();
    /**
     * @brief Moves the ball by one step and reports bounces to the rule
     */
    void SubCalc();
    void Calc();
    /**
     * @brief Records or plays the replay and updates the model
     */
    void CalcModel();
    void Entry();
    void DrawShadow();
    void Draw();

    /**
     * @brief Tosses the ball up for a serve
     *
     * @param pPos Start position
     * @param power Strength (0-1)
     * @return Whether the ball was not in the air yet
     */
    BOOL Toss(const nw4r::math::VEC3* pPos, f32 power);
    /**
     * @brief Hits the tossed ball
     */
    void Serve(const nw4r::math::VEC3* pVelocity, RPTnsPlayer* pPlayer);
    /**
     * @brief Hits the ball
     */
    void Shoot(const nw4r::math::VEC3* pVelocity, RPTnsPlayer* pPlayer);
    /**
     * @brief Sets how much the ball curves to the side (-1 to 1)
     */
    void SetSpin(f32 spin);
    void Stop();

    /**
     * @brief Moves the ball by one step
     *
     * @param isReal Whether this is not a prediction
     */
    void Step(BOOL isReal);
    /**
     * @brief Finds where the ball will be. The ball itself does not move
     *
     * @param step Number of steps
     * @param[out] pPos Position (optional)
     * @param[out] pVelocity Velocity (optional)
     */
    void Predict(int step, nw4r::math::VEC3* pPos,
                 nw4r::math::VEC3* pVelocity);

    /**
     * @brief Copies the ball to a buffer
     *
     * @param pBuffer Buffer, or NULL for the ball's own
     */
    void Save(void* pBuffer);
    /**
     * @brief Copies the ball back from a buffer
     *
     * @param pBuffer Buffer, or NULL for the ball's own
     */
    void Load(const void* pBuffer);

    /**
     * @brief Bounces off a surface
     *
     * @param depth How deep the ball is in the surface
     * @param pNormal Normal of the surface
     * @param friction Friction of the surface
     * @param bounce Part of the speed that is kept
     * @return Whether the ball moved towards the surface
     */
    BOOL Collide(const nw4r::math::VEC3* pNormal, f32 depth, f32 friction,
                 f32 bounce);
    /**
     * @brief Bounces off a surface, using a relative velocity
     */
    BOOL Collide(const nw4r::math::VEC3* pVelocity,
                 const nw4r::math::VEC3* pNormal, f32 depth, f32 friction,
                 f32 bounce);
    /**
     * @brief Collides with another ball
     */
    BOOL CollideBall(RPTnsBall* pOther);

    /**
     * @brief Forgets the collisions of the last step
     */
    void ClearCollision();
    /**
     * @brief Applies the collisions of this step
     */
    void ApplyCollision();

    /**
     * @brief Plays a sound at the position of the ball
     *
     * @param id Sound ID
     * @param view View that hears it when the screen is split
     */
    void PlaySound(u32 id, int view);

    /**
     * @brief Gets the part of the court that the ball is in (see EArea)
     */
    u32 GetArea() const;

    void AddHit(u32 flag) {
        mHitFlags |= flag;
        mHitHistory |= flag;
    }

private:
    /**
     * @brief Updates the color of the model
     */
    void CalcColor() DECOMP_DONT_INLINE;

    void CalcSpeedRate();
    void ClearTrail();

public:
    nw4r::math::VEC3 mTrail[cTrailNum]; // at 0x44, last positions
    nw4r::math::VEC3* mpTrail;          // at 0x1AC, next entry of mTrail
    BOOL mIsActive;                     // at 0x1B0
    RPTnsSound* mpSoundObject;          // at 0x1B4
    nw4r::math::VEC3 mVelocity;         // at 0x1B8
    int mState;                         // at 0x1C4, see EState
    u32 mFlags;                         // at 0x1C8, see EFlag
    int mBoundNum;                      // at 0x1CC, bounces since the last shot
    int mStep;                          // at 0x1D0, steps since the last shot
    RPUtlSimpleShadow* mpShadow;        // at 0x1D4
    f32 mSpeedRate;                     // at 0x1D8, 0-1
    RPTnsPlayer* mpPlayer;              // at 0x1DC, last player to hit it
    RPTnsBallPredict* mpPredict;        // at 0x1E0
    u32 mHitFlags;                      // at 0x1E4, see EHit
    u32 mHitHistory;                    // at 0x1E8, all since the reset
    int unk1EC;                         // at 0x1EC
    RPTnsBallRecorder* mpRecorder;      // at 0x1F0
    Record mRecord;                     // at 0x1F4
    nw4r::math::VEC3 mViewPos;          // at 0x1F8, for the cameras
    f32 mBrightness;                    // at 0x204, 0-1
    RPTnsBallManager* mpManager;        // at 0x208
    nw4r::math::VEC3 mRotation;         // at 0x20C, axis times speed
    f32 mSpin;                          // at 0x218
    Range mPosRange;                    // at 0x21C
    Range mVelocityRange;               // at 0x234
    Range mRotationRange;               // at 0x24C
    nw4r::math::VEC2 unk264;            // at 0x264
    void* mpSave;                       // at 0x26C, cSaveNum balls
    void* mpPredictSave;                // at 0x270, cSaveNum balls
};

//! @}

#endif
