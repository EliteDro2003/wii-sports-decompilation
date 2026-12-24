#ifndef RP_SPORTS_BSB_FIELDER_MANAGER_H
#define RP_SPORTS_BSB_FIELDER_MANAGER_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlVec.h>

#include <nw4r/math.h>

//! @addtogroup rp_bsb
//! @{

// Forward declarations
class RPBsbBall;
class RPBsbField;
class RPBsbFielder;
class RPBsbJudge;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Team in the field
 * @details RPBsbSequenceVs owns it and sets the fielders again when the teams
 * change sides. The number of a fielder in mpFielders is his position - 1
 * (RPBsbFielder::EPosition).
 *
 * After the hit it predicts the flight of the ball with two copies of it:
 * - mpPredictBall is about 60 frames ahead of the ball. The fielders get their
 *   ranks from it, and the best ones run to the ball.
 * - mpLandingBall flies until it touches the stadium. When a fielder is there,
 *   the others slow down until the ball lands.
 */
class RPBsbFielderManager {
public:
    enum {
        cFielderNum = 9,
        // Ranges of mpFielders, without the pitcher and the catcher
        cInfieldBegin = 2,
        cInfieldEnd = 5,
        cInfieldNum = 4,
        cOutfieldBegin = 6,
        cOutfieldEnd = 8,
        cOutfieldNum = 3
    };

public:
    RPBsbFielderManager();
    virtual ~RPBsbFielderManager(); // at 0x8

    virtual void Calc(f32 step); // at 0xC
    virtual void CalcView();     // at 0x10

    void Configure(RPBsbField* pField);
    void SetFielder(int team, int no, RPBsbFielder* pFielder);
    void Reset();
    void ResetFielders();
    void ResetPosition();
    void SetHomePos();
    void ResetToHome();
    void PlaceFielders();
    void StartReady();
    void ReturnOthers(int position);

    // These ask all fielders
    bool HasAnyCaught(int* pPosition);
    bool IsAnyDropping();
    bool IsAnyJumpingOrDiving(int* pPosition);
    bool IsAllWaiting();

    RPUtlVec3 GetPredictedPos() const;
    bool IsPredictedLanded() const;
    RPUtlVec3 GetLandingPos();
    RPUtlVec3 GetRollPos();
    bool IsInfield(int position) const;
    RPBsbFielder* GetFielder(int no) const;
    void SetSide(int side);
    RPBsbFielder* FindFielder(int position) const;

private:
    void PredictBall(f32 step);
    void PredictLanding(f32 step);
    void ChooseLandingFielder();

    void CalcRanks(const RPUtlVec3& rPos);
    void CalcInfieldRanks(const nw4r::math::VEC3& rPos);
    void CalcOutfieldRanks(const nw4r::math::VEC3& rPos);
    void SetRanks();
    void SetGroupRanks() DECOMP_DONT_INLINE;

public:
    int mStep; // at 0x4, step of the prediction
    int mTeam; // at 0x8
    // Player number of the fielder who stands where the ball lands, or -1
    int mLandingFielderNo;                 // at 0xC
    f32 mTimer;                            // at 0x10, frames in STEP_LANDING
    RPBsbBall* mpBall;                     // at 0x14
    RPBsbBall* mpPredictBall;              // at 0x18
    RPBsbBall* mpLandingBall;              // at 0x1C
    RPBsbFielder* mpFielders[cFielderNum]; // at 0x20
    RPBsbField* mpField;                   // at 0x44
    RPBsbJudge* mpJudge;                   // at 0x48, never read
    // Position numbers in the order of the rank. The infielders and the
    // outfielders use only their part of the array.
    int mRanks[cFielderNum];         // at 0x4C
    int mInfieldRanks[cFielderNum];  // at 0x70
    int mOutfieldRanks[cFielderNum]; // at 0x94
    // The next two are on the ground (y = 0)
    nw4r::math::VEC3 mLandingPos; // at 0xB8, first contact of the ball
    nw4r::math::VEC3 mRollPos;    // at 0xC4, last contact of mpPredictBall
    nw4r::math::VEC3 mCameraPos;  // at 0xD0
    char UNK_0xDC[0xE0 - 0xDC];
};

//! @}

#endif
