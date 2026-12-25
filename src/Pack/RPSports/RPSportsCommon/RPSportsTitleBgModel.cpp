#include <Pack/RPGraphics.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsTitleBgModel.h>
#include <Pack/RPUtility/RPUtlGameResourceMgr.h>

// NOTE: No official symbols exist for this translation unit. Names are guesses.

RPSportsTitleBgModel::~RPSportsTitleBgModel() {}

RPSportsTitleBgModel::RPSportsTitleBgModel() {}

/**
 * @brief Loads the model and its animations
 */
void RPSportsTitleBgModel::loadResource() {
    void* pFile = RPUtlGameResourceMgr::instance()->GetFile(
        "G3D/sp_titleBG_00.brres", RPUtlGameResourceMgr::EArchive_GameLocal);

    RPGrpHandle fileHandle = RPGrpModelResManager::GetCurrent()->CreateData(
        RPGrpModelResManager::Type_ResFile, pFile);

    Construct(fileHandle, "sp_titleBG_00", 1, -1, 0, 0);

    RPGrpModelAnm* pAnm = GetModel()->GetModelAnm();

    pAnm->CreateBuffer(RPGrpModelAnm::Anm_Chr, 2);
    pAnm->RegistFromResFile(RPGrpModelAnm::Anm_Chr, 0, fileHandle,
                            "sp_titleBG_00");
    pAnm->RegistFromResFile(RPGrpModelAnm::Anm_Chr, 1, fileHandle,
                            "sp_titleBG_01");

    pAnm->CreateBuffer(RPGrpModelAnm::Anm_Clr, 2);
    pAnm->RegistFromResFile(RPGrpModelAnm::Anm_Clr, 0, fileHandle,
                            "sp_titleBG_00");
    pAnm->RegistFromResFile(RPGrpModelAnm::Anm_Clr, 1, fileHandle,
                            "sp_titleBG_01");

    pAnm->CreateBuffer(RPGrpModelAnm::Anm_TexSrt, 2);
    pAnm->RegistFromResFile(RPGrpModelAnm::Anm_TexSrt, 0, fileHandle,
                            "sp_titleBG_00");
    pAnm->RegistFromResFile(RPGrpModelAnm::Anm_TexSrt, 1, fileHandle,
                            "sp_titleBG_01");

    pAnm->CreateBuffer(RPGrpModelAnm::Anm_TexPat, 2);
    pAnm->RegistFromResFile(RPGrpModelAnm::Anm_TexPat, 0, fileHandle,
                            "sp_titleBG_00");
    pAnm->RegistFromResFile(RPGrpModelAnm::Anm_TexPat, 1, fileHandle,
                            "sp_titleBG_01");
}

/**
 * @brief Stops at the start of the first animation
 */
void RPSportsTitleBgModel::initAnm() {
    RPGrpModelAnm* pAnm = GetModel()->GetModelAnm();

    pAnm->Cancel(RPGrpModelAnm::Anm_Chr, 1);
    pAnm->Cancel(RPGrpModelAnm::Anm_Clr, 1);
    pAnm->Cancel(RPGrpModelAnm::Anm_TexSrt, 1);
    pAnm->Cancel(RPGrpModelAnm::Anm_TexPat, 1);

    pAnm->Start(RPGrpModelAnm::Anm_Chr, 0, 0.0f);
    pAnm->Start(RPGrpModelAnm::Anm_Clr, 0, 0.0f);
    pAnm->Start(RPGrpModelAnm::Anm_TexSrt, 0, 0.0f);
    pAnm->Start(RPGrpModelAnm::Anm_TexPat, 0, 0.0f);

    pAnm->SetUpdateRate(RPGrpModelAnm::Anm_Chr, 0, 0.0f);
    pAnm->SetUpdateRate(RPGrpModelAnm::Anm_Clr, 0, 0.0f);
    pAnm->SetUpdateRate(RPGrpModelAnm::Anm_TexSrt, 0, 0.0f);
    pAnm->SetUpdateRate(RPGrpModelAnm::Anm_TexPat, 0, 0.0f);

    mState = 0;
}

/**
 * @brief Starts the loop when the first animation has ended, then updates the
 * model
 */
void RPSportsTitleBgModel::calc() {
    switch (mState) {
    case 0: {
        RPGrpModelAnm* pAnm = GetModel()->GetModelAnm();
        f32 frame = pAnm->GetFrame(RPGrpModelAnm::Anm_Chr, 0);
        if (frame >= pAnm->GetNumFrame(RPGrpModelAnm::Anm_Chr, 0)) {
            mState = 1;
            pAnm = GetModel()->GetModelAnm();
            pAnm->Start(RPGrpModelAnm::Anm_Chr, 1, 0.0f);
            pAnm->Start(RPGrpModelAnm::Anm_Clr, 1, 0.0f);
            pAnm->Start(RPGrpModelAnm::Anm_TexSrt, 1, 0.0f);
            pAnm->Start(RPGrpModelAnm::Anm_TexPat, 1, 0.0f);
        }
        break;
    }

    case 1: {
        break;
    }
    }

    Calc();
    Entry();
}

/**
 * @brief Plays the first animation
 */
void RPSportsTitleBgModel::startAnm() {
    RPGrpModelAnm* pAnm = GetModel()->GetModelAnm();

    pAnm->Start(RPGrpModelAnm::Anm_Chr, 0, 0.0f);
    pAnm->Start(RPGrpModelAnm::Anm_Clr, 0, 0.0f);
    pAnm->Start(RPGrpModelAnm::Anm_TexSrt, 0, 0.0f);
    pAnm->Start(RPGrpModelAnm::Anm_TexPat, 0, 0.0f);

    pAnm->SetUpdateRate(RPGrpModelAnm::Anm_Chr, 0, 1.0f);
    pAnm->SetUpdateRate(RPGrpModelAnm::Anm_Clr, 0, 1.0f);
    pAnm->SetUpdateRate(RPGrpModelAnm::Anm_TexSrt, 0, 1.0f);
    pAnm->SetUpdateRate(RPGrpModelAnm::Anm_TexPat, 0, 1.0f);
}

/**
 * @brief Tests whether the prompt of the title can appear
 * @details True from frame 49 of the first animation, long before its end. The
 * common archive has an unused version of the animation with 49 frames.
 */
bool RPSportsTitleBgModel::isAnmEnd() {
    if (mState != 0) {
        return true;
    }

    return GetModel()->GetModelAnm()->GetFrame(RPGrpModelAnm::Anm_Chr, 0) >=
           49.0f;
}
