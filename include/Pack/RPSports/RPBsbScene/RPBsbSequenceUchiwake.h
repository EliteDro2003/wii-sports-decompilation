#ifndef RP_SPORTS_BSB_SEQUENCE_UCHIWAKE_H
#define RP_SPORTS_BSB_SEQUENCE_UCHIWAKE_H
#include <Pack/types_pack.h>

#include <Pack/RPGraphics/RPGrpModel.h>
#include <Pack/RPGraphics/RPGrpModelAnm.h>
#include <Pack/RPSports/RPBsbScene/RPBsbSequenceBase.h>
#include <Pack/RPUtility/RPUtlMath.h>
#include <Pack/RPUtility/RPUtlModelDebug.h>
#include <Pack/RPUtility/RPUtlVec.h>

#include <egg/math.h>

//! @addtogroup rp_bsb
//! @{

// Forward declarations
class RPBsbAreaHit2D;
class RPBsbLytAreaHit;
class RPBsbLytResult;
class RPBsbResult2D;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Model that marks something on the field
 * @details RPBsbSequenceUchiwake owns one for each EModel. It sets the matrix
 * and the visibility, and updates and draws the model.
 */
class RPBsbAreaModel : public RPUtlModelDebug {
public:
    RPBsbAreaModel() : mIsVisible(false) {
        RPUtlMath::Identity(&mMtx);
    }
    virtual ~RPBsbAreaModel(); // at 0x8

    virtual void Load(const char* pFileName, const char* pModelName,
                      const char* pLabel); // at 0xC
    virtual void LoadTexSrt(const char* pFileName, const char* pModelName,
                            const char* pLabel); // at 0x10
    virtual void LoadShp(const char* pFileName, const char* pModelName,
                         const char* pLabel); // at 0x14

    virtual void Reset(); // at 0x18
    virtual void Calc();  // at 0x1C
    virtual void Entry(); // at 0x20

    void SetPriority(u8 priority) {
        RPGrpModel* pModel = mpModel;
        pModel->SetPriorityOpa(priority);
        pModel->SetPriorityXlu(priority);
    }

    /**
     * @brief Sets the width of the shape
     *
     * @param angle Angle in degrees, up to 90
     */
    void SetAngle(f32 angle) {
        if (angle > 90.0f) {
            angle = 90.0f;
        } else if (angle < 0.0f) {
            angle = 0.0f;
        }

        mpModel->GetModelAnm()->SetFrame(RPGrpModelAnm::Anm_Shp, 0,
                                         100.0f * (angle / 90.0f));
    }

private:
    void LoadAnm(const char* pFileName, const char* pModelName,
                 RPGrpModelAnm::Anm anm, u32 typeOption, u32 bufferOption,
                 f32 rate) {
        u16 handle = RPUtlModelDebug::Load(
            pFileName, pModelName, RPUtlResourceManager::EArchive_GameCommon,
            typeOption, bufferOption);

        RPGrpModelAnm* pAnm = mpModel->GetModelAnm();
        pAnm->CreateBuffer(anm, 1);
        pAnm->RegistFromResFile(anm, 0, handle, pModelName);
        pAnm->Start(anm, 0);
        pAnm->SetUpdateRate(anm, 0, rate);
    }

public:
    EGG::Matrix34f mMtx; // at 0x8
    bool mIsVisible;     // at 0x38
};

/**
 * @brief Swing Control (training)
 * @details RPBsbSequenceManager creates it, also for the fitness test. The
 * player gets ten equal pitches and hits them into an area of the field: four
 * times in the center, then three times to each side. The closer the ball is to
 * the direction of the area, the more points it gives. The distance does not
 * matter.
 *
 * A ball goes through the states Area, PitchWait, Pitch, Hit and Judge. A
 * missed ball skips Hit.
 */
class RPBsbSequenceUchiwake : public RPBsbSequenceBase {
public:
    typedef RPUtlSequenceState<RPBsbSequenceUchiwake> UchiwakeState;

    //! Left and right as seen from the home base
    enum EArea { EArea_Left, EArea_Center, EArea_Right, EArea_Max };

    enum EModel {
        EModel_Arrow, // Marks the ball
        EModel_Stick, // From the home base to the ball
        EModel_AreaA, // Smallest area, for the most points
        EModel_AreaB,
        EModel_AreaC,
        EModel_Max
    };

public:
    RPBsbSequenceUchiwake();
    virtual ~RPBsbSequenceUchiwake(); // at 0x8

    virtual void CalcInit(); // at 0x14

    virtual void Configure(RPBsbConfig* pConfig); // at 0x18
    virtual void LoadResource();                  // at 0x1C
    virtual void Reset();                         // at 0x20
    virtual BOOL Update(f32 step);                // at 0x24
    virtual void CalcView();                      // at 0x28
    virtual void DrawOpa();                       // at 0x34
    virtual void DrawXlu();                       // at 0x38
    virtual void DrawShadow();                    // at 0x3C
    virtual void DrawSubView();                   // at 0x44
    virtual void Exit();                          // at 0x48
    virtual u32 GetPhysicalScore();               // at 0x4C
    virtual void StoreResult();                   // at 0x50

    virtual void EnterMain();   // at 0x74
    virtual void CalcMain();    // at 0x78
    virtual void EnterFinish(); // at 0x7C
    virtual void CalcFinish();  // at 0x80

    virtual void EnterSetup();     // at 0x94
    virtual void CalcSetup();      // at 0x98
    virtual void EnterArea();      // at 0x9C
    virtual void CalcArea();       // at 0xA0
    virtual void EnterPitchWait(); // at 0xA4
    virtual void CalcPitchWait();  // at 0xA8
    virtual void EnterPitch();     // at 0xAC
    virtual void CalcPitch();      // at 0xB0
    virtual void EnterHit();       // at 0xB4
    virtual void CalcHit();        // at 0xB8
    virtual void EnterJudge();     // at 0xBC
    virtual void CalcJudge();      // at 0xC0

private:
    void Setup();
    f32 JudgeArea(const nw4r::math::VEC3& rPos, int area);
    f32 GetAreaRate(f32 angle) const;
    void CalcMarks(const nw4r::math::VEC3& rBallPos,
                   const nw4r::math::VEC3& rDirPos);
    void ShowArea(int area) DECOMP_DONT_INLINE;
    void SetMarksVisible(bool visible);

private:
    UchiwakeState mSetupState;     // at 0x144
    UchiwakeState mAreaState;      // at 0x164, shows the next area
    UchiwakeState mPitchWaitState; // at 0x184, until the pitcher lets go
    UchiwakeState mPitchState;     // at 0x1A4, until the ball is hit or missed
    UchiwakeState mHitState;       // at 0x1C4, two seconds of the flight
    UchiwakeState mJudgeState;     // at 0x1E4, shows the points

    RPBsbAreaHit2D* mpAreaHit2D;   // at 0x204, marks for the balls
    RPBsbResult2D* mpResult2D;     // at 0x208, never shown
    RPBsbLytAreaHit* mpLytAreaHit; // at 0x20C
    RPBsbLytResult* mpLytResult;   // at 0x210, never shown
    int unk214;                    // at 0x214, never set or read
    EGG::Matrix34f unk218;         // at 0x218, set to identity, never read
    nw4r::math::VEC3 mStickScale;  // at 0x248, never read
    int mBallCount;                // at 0x254, balls thrown so far
    int mArea;                     // at 0x258, EArea, or -1 before the first
    int mPoint;                    // at 0x25C, of the last ball, from 0 to 3
    bool mIsNoSwing;               // at 0x260, hit the bat without a swing
    bool mIsMarksVisible;          // at 0x261, never read
    RPUtlVec3 mBallPos;            // at 0x264, position that gets the points
    int mScore;                    // at 0x270, from 0 to 100
    int mAngleSum; // at 0x274, degrees between the balls and areas, never used
    f32 unk278;    // at 0x278, set to 0, never read
    RPBsbAreaModel* mpModels[EModel_Max]; // at 0x27C
};

//! @}

#endif
