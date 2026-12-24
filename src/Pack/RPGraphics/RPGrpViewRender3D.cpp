#include <Pack/RPGraphics.h>

/**
 * @brief Constructor
 *
 * @param no View ID
 */
RPGrpViewRender3D::RPGrpViewRender3D(u8 no)
    : RPGrpView(no), mpCamera(NULL), unk24(0) {

    mProjType = EProjType_Persp;
}

/**
 * @brief Calculates the view after the scene has calculated its objects:
 * updates the clipper and saves the camera matrix that the frame is drawn with
 */
void RPGrpViewRender3D::Calc() {
    RPGrpView::Calc();

    if (!IsSysCalc()) {
        return;
    }

    if (GetCamera() == NULL) {
        return;
    }

    GetCamera()->SaveCameraMatrix();
}

/**
 * @brief Clears the view's area and prepares the model scene for the camera
 */
void RPGrpViewRender3D::PrepareDraw() {
    RPGrpView::PrepareDraw();

    if (!IsSysCalc()) {
        return;
    }

    ClearBuffer();

    if (!IsSysDraw()) {
        return;
    }

    RPGrpModelScene* pModelScene =
        RPGrpModelManager::GetCurrent()->GetModelScene(mDrawScene);

    RPGrpScreen clone(*GetEnableScreen());

    clone.SetProjectionType(mProjType == EProjType_Persp
                                ? EGG::Screen::PROJ_PERSP
                                : EGG::Screen::PROJ_ORTHO);

    pModelScene->DrawPrepare(GetEnableCamera(), &clone);
}

/**
 * @brief Draws the model scene
 */
void RPGrpViewRender3D::Draw() {
    if (!IsSysCalc()) {
        return;
    }

    if (!IsSysDraw()) {
        return;
    }

    RPGrpModelScene* pModelScene =
        RPGrpModelManager::GetCurrent()->GetModelScene(mDrawScene);

    pModelScene->Draw();
}

/**
 * @brief Sets up the drawing environment for a render pass: the model scene's
 * own, or only the projection if the view does not draw its model scene
 */
void RPGrpViewRender3D::PrepareDrawGX() {
    if (IsSysDraw()) {
        RPGrpModelScene* pModelScene =
            RPGrpModelManager::GetCurrent()->GetModelScene(mDrawScene);

        pModelScene->setupEnvironment();
    } else {
        SetProjectionGX();
    }
}

/**
 * @brief Attaches a new camera to this view
 *
 * @param pCamera New camera (NULL for the default camera)
 * @return Previously attached camera
 */
RPGrpCamera* RPGrpViewRender3D::AttachCamera(RPGrpCamera* pCamera) {
    RPGrpCamera* pOldCamera = mpCamera;
    mpCamera = pCamera;
    return pOldCamera;
}
