#include <Pack/RPGraphics.h>
#include <Pack/RPUtility.h>

// NOTE: No official symbols exist for this translation unit. Names are guesses.

RPUtlModelDebug::RPUtlModelDebug() : mpModel(NULL) {}

RPUtlModelDebug::~RPUtlModelDebug() {}

/**
 * @brief Loads a resource file and creates a model from it
 *
 * @param pFileName Resource file
 * @param pModelName Name of the model in the file
 * @param archive Archive that holds the file
 * @param typeOption Type option of RPGrpModel::Construct
 * @param bufferOption Buffer option of RPGrpModel::Construct
 * @return Handle of the resource, for more models or animations
 */
u16 RPUtlModelDebug::Load(const char* pFileName, const char* pModelName,
                          RPUtlResourceManager::EArchive archive,
                          u32 typeOption, u32 bufferOption) {
    void* pFile = RPUtlResourceManager::instance()->GetFile(pFileName, archive);

    u16 handle = RPGrpModelResManager::GetCurrent()->CreateData(
        RPGrpModelResManager::Type_ResFile, pFile);

    mpModel = RPGrpModel::Construct(handle, pModelName, 2, typeOption,
                                    bufferOption);

    return handle;
}

/**
 * @brief Gives the model a sphere around it for clipping
 */
void RPUtlModelDebug::CreateBoundingInfo() {
    RPGrpModel* pModel = mpModel;
    pModel->CreateBoundingInfo(RPGrpModel::BoundOption_Sphere);
    pModel->GetBoundingInfo()->setScale(1.0f);
}

/**
 * @brief Sets the place and the scale of the model
 */
void RPUtlModelDebug::SetMtx(const nw4r::math::VEC3& rScale,
                             const nw4r::math::MTX34& rMtx) {
    RPGrpModel* pModel = mpModel;

    if (pModel->GetScnObj() != NULL) {
        pModel->GetScnObj()->SetMtx(nw4r::g3d::ScnObj::MTX_LOCAL, &rMtx);
    }

    pModel->SetBaseScale(rScale);
}

void RPUtlModelDebug::UpdateFrame() {
    mpModel->UpdateFrame();
}

void RPUtlModelDebug::Calc() {
    mpModel->Calc();
}

void RPUtlModelDebug::Entry() {
    mpModel->Entry();
}
