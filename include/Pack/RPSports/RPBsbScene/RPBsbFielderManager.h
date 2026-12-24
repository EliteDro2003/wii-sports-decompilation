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
 */
class RPBsbFielderManager {
public:
    enum {
        cFielderNum = 9,
        // Ranges of mpFielders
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

    /**
     * @brief Sets the stadium and creates the balls for the prediction
     */
    void Configure(RPBsbField* pField);
    void SetFielder(int team, int no, RPBsbFielder* pFielder);
    void Reset();
    void ResetFielders();
    /**
     * @brief Puts all fielders where the batter stands
     */
    void ResetPosition();
    void SetHomePos();
    /**
     * @brief Puts all fielders on their home positions
     */
    void ResetToHome();
    /**
     * @brief Lets all fielders run to their home positions
     */
    void PlaceFielders();
    void StartReady();
    /**
     * @brief Ends the play for all fielders but one
     *
     * @param position Position number of the fielder that goes on
     */
    void ReturnOthers(int position);

    // These ask all fielders. pPosition can be NULL, it gets the position
    // number of the fielder that was found.
    bool HasAnyCaught(int* pPosition);
    bool IsAnyDropping();
    bool IsAnyJumpingOrDiving(int* pPosition);
    bool IsAllWaiting();

    /**
     * @brief Gets the position of the ball at the end of the prediction
     */
    RPUtlVec3 GetPredictedPos() const;
    bool IsPredictedLanded() const;
    RPUtlVec3 GetLandingPos();
    RPUtlVec3 GetRollPos();
    bool IsInfield(int position) const;
    RPBsbFielder* GetFielder(int no) const;
    void SetSide(int side);

    /**
     * @brief Finds the fielder with a position number
     */
    RPBsbFielder* FindFielder(int position) const;

private:
    /**
     * @brief Moves the ball of the prediction to the end of its way
     */
    void PredictBall(f32 step);
    /**
     * @brief Moves the other ball until it lands
     */
    void PredictLanding(f32 step);
    /**
     * @brief Chooses the fielder who stands where the ball lands
     */
    void ChooseLandingFielder();

    /**
     * @brief Ranks all fielders by the distance to a position
     */
    void CalcRanks(const RPUtlVec3& rPos);
    /**
     * @brief Ranks the infielders by the angle to a position
     */
    void CalcInfieldRanks(const nw4r::math::VEC3& rPos);
    /**
     * @brief Ranks the outfielders by the angle to a position
     */
    void CalcOutfieldRanks(const nw4r::math::VEC3& rPos);
    /**
     * @brief Gives the fielders the rank among all
     */
    void SetRanks();
    /**
     * @brief Gives the fielders the rank in their group
     */
    void SetGroupRanks() DECOMP_DONT_INLINE;

public:
    int mStep;                             // at 0x4, step of the prediction
    int mTeam;                            // at 0x8
    int mLandingFielderNo;                             // at 0xC, owner id of the catcher
    f32 mTimer;                            // at 0x10, timer of the prediction
    RPBsbBall* mpBall;                    // at 0x14
    RPBsbBall* mpPredictBall;                     // at 0x18
    RPBsbBall* mpLandingBall;                     // at 0x1C
    RPBsbFielder* mpFielders[cFielderNum]; // at 0x20
    RPBsbField* mpField;                  // at 0x44
    RPBsbJudge* mpJudge;                  // at 0x48
    // Position numbers in the order of the rank. The infielders and the
    // outfielders use only their part of the array.
    int mRanks[cFielderNum];              // at 0x4C
    int mInfieldRanks[cFielderNum];       // at 0x70
    int mOutfieldRanks[cFielderNum];      // at 0x94
    nw4r::math::VEC3 mLandingPos;         // at 0xB8
    nw4r::math::VEC3 mRollPos;            // at 0xC4
    nw4r::math::VEC3 mCameraPos;          // at 0xD0
    char UNK_0xDC[0xE0 - 0xDC];
};

//! @}

#endif
