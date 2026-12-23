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
 * @brief Model that marks a part of the field
 */
class RPBsbAreaModel : public RPUtlModelDebug {
public:
    RPBsbAreaModel() : mIsVisible(false) {
        RPUtlMath::Identity(&mMtx);
    }
    virtual ~RPBsbAreaModel() {} // at 0x8

    virtual void Load(const char* pFileName, const char* pModelName,
                      const char* /* pLabel */) { // at 0xC
        RPUtlModelDebug::Load(pFileName, pModelName,
                              RPUtlResourceManager::EArchive_GameCommon, 0, 0);
    }

    /**
     * @brief Loads a model whose texture moves
     */
    virtual void LoadTexSrt(const char* pFileName, const char* pModelName,
                            const char* /* pLabel */) { // at 0x10
        LoadAnm(pFileName, pModelName, RPGrpModelAnm::Anm_TexSrt, 0, 0, 1.0f);
    }

    /**
     * @brief Loads a model whose shape follows an angle
     */
    virtual void LoadShp(const char* pFileName, const char* pModelName,
                         const char* /* pLabel */) { // at 0x14
        LoadAnm(pFileName, pModelName, RPGrpModelAnm::Anm_Shp, 1, 0x7000, 0.0f);
    }

    virtual void Reset() { // at 0x18
        mIsVisible = false;
        RPUtlMath::Identity(&mMtx);
    }

    virtual void Calc() { // at 0x1C
        static RPUtlVec3 sScale(1.0f, 1.0f, 1.0f);

        SetMtx(sScale, mMtx);
        RPUtlModelDebug::Calc();
    }

    virtual void Entry() { // at 0x20
        UpdateFrame();

        if (mIsVisible) {
            RPUtlModelDebug::Entry();
        }
    }

    void SetPriority(u8 priority) {
        mpModel->SetPriorityOpa(priority);
        mpModel->SetUnk4(priority);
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
 * @brief Batting practice (training)
 * @details The player hits the ball into one of three areas of the field.
 */
class RPBsbSequenceUchiwake : public RPBsbSequenceBase {
public:
    typedef RPUtlSequenceState<RPBsbSequenceUchiwake> UchiwakeState;

    enum EArea { EArea_0, EArea_Center, EArea_2, EArea_Max };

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

    /**
     * @brief Gets the points for the position of the ball
     */
    void JudgeArea(const nw4r::math::VEC3& rPos, int area);
    /**
     * @brief Moves the arrow and the stick to the ball
     *
     * @param rBallPos Position of the ball
     * @param rDirPos Position that sets the direction
     */
    void CalcMarks(const nw4r::math::VEC3& rBallPos,
                   const nw4r::math::VEC3& rDirPos);
    /**
     * @brief Turns the area models to an area
     */
    void ShowArea(int area);

    void SetMarksVisible(bool visible);

private:
    UchiwakeState mSetupState;     // at 0x144
    UchiwakeState mAreaState;      // at 0x164, shows the next area
    UchiwakeState mPitchWaitState; // at 0x184, until the pitcher lets go
    UchiwakeState mPitchState;     // at 0x1A4, until the ball is hit or missed
    UchiwakeState mHitState;       // at 0x1C4, until the ball lands
    UchiwakeState mJudgeState;     // at 0x1E4

    RPBsbAreaHit2D* mpAreaHit2D;         // at 0x204
    RPBsbResult2D* mpResult2D;           // at 0x208
    RPBsbLytAreaHit* mpLytAreaHit;       // at 0x20C
    RPBsbLytResult* mpLytResult;         // at 0x210
    int unk214;                          // at 0x214
    EGG::Matrix34f unk218;               // at 0x218
    nw4r::math::VEC3 mStickScale;        // at 0x248
    int mBallCount;                      // at 0x254
    int mArea;                           // at 0x258
    int mPoint;                          // at 0x25C, of the last ball
    bool mIsMiss;                        // at 0x260
    bool mIsMarksVisible;                // at 0x261
    RPUtlVec3 mBallPos;                  // at 0x264
    int mScore;                          // at 0x270
    int mAngleSum;                       // at 0x274, distances from the areas
    f32 unk278;                          // at 0x278
    RPBsbAreaModel* mpModels[EModel_Max]; // at 0x27C
};

//! @}

#endif
