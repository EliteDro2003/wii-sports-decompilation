#include <Pack/RPSystem/RPSysCommonObject.h>

#include <Pack/RPGraphics/RPGrpRenderer.h>
#include <Pack/RPGraphics/RPGrpScreen.h>
#include <Pack/RPGraphics/RPGrpView.h>
#include <Pack/RPKernel/RPSysCursorDrawMgr.h>
#include <Pack/RPKernel/RPSysEffectMgr.h>
#include <Pack/RPKernel/RPSysHomeMenuMgr.h>
#include <Pack/RPKernel/RPSysSystemWinMgr.h>
#include <Pack/RPSingleton.h>
#include <Pack/RPSystem/RPSysPauseMgr.h>
#include <Pack/RPSystem/RPSysSceneMgr.h>

// Unnamed functions and objects from other units
extern "C" void fn_80199B48(void* pMessageWinMgr); // draw
extern "C" void fn_80199BA4(void* pMessageWinMgr); // update
extern "C" void fn_8019A158(void* pMessageWinMgr); // reset
extern "C" void fn_801A2EA0(RPSysSystemWinMgr* pWinMgr); // draw
extern "C" void fn_801A2EFC(RPSysSystemWinMgr* pWinMgr); // update
extern "C" void fn_801A3AAC(RPSysSystemWinMgr* pWinMgr); // reset
extern "C" void fn_801AF58C(RPGrpRenderer* pRenderer, int id,
                            RPGrpScreen* pScreen);

extern "C" void* lbl_804BF560;

/**
 * @brief Constructor
 */
RPSysCommonObject::RPSysCommonObject() {
    RPGrpRenderer* pRenderer = RPGrpRenderer::GetCurrent();

    RPGrpScreen* pScreen = new RPGrpScreen();
    pScreen->SetCanvasMode(RPGrpScreen::CANVAS_CC);
    fn_801AF58C(pRenderer, EView_2D_Cursor, pScreen);
    RPGrpRenderer::GetCurrent()->GetView(EView_2D_Cursor)->SetDrawScene(15);

    pScreen = new RPGrpScreen();
    pScreen->SetCanvasMode(RPGrpScreen::CANVAS_CC);
    fn_801AF58C(pRenderer, EView_2D_31, pScreen);

    RPGrpRenderer::GetCurrent()->AppendDrawObject(this);
}

/**
 * @brief Initializes common objects' state
 */
void RPSysCommonObject::init() {
    fn_8019A158(lbl_804BF560);
    fn_801A3AAC(RP_GET_INSTANCE(RPSysSystemWinMgr));
    RP_GET_INSTANCE(RPSysCursorDrawMgr)->init();
    RP_GET_INSTANCE(RPSysHomeMenuMgr)->init();
    RP_GET_INSTANCE(RPSysPauseMgr)->init();
}

/**
 * @brief Updates common objects' state before the scene gets to update
 */
void RPSysCommonObject::preUpdate() {
    if (RP_GET_INSTANCE(RPSysSceneMgr)->isNormalState() &&
        !RP_GET_INSTANCE(RPSysHomeMenuMgr)->isActive()) {

        RP_GET_INSTANCE(RPSysCursorDrawMgr)->preUpdate();

        if (!RP_GET_INSTANCE(RPSysSystemWinMgr)->isActive()) {
            RP_GET_INSTANCE(RPSysPauseMgr)->update();
        }
    }

    RP_GET_INSTANCE(RPSysHomeMenuMgr)->update();
}

/**
 * @brief Updates common objects' state after the scene gets to update
 */
void RPSysCommonObject::postUpdate() {
    if (RP_GET_INSTANCE(RPSysSceneMgr)->isNormalState() &&
        !RP_GET_INSTANCE(RPSysHomeMenuMgr)->isActive()) {

        RP_GET_INSTANCE(RPSysCursorDrawMgr)->postUpdate();

        if (RP_GET_INSTANCE(RPSysPauseMgr)->isPause()) {
            RP_GET_INSTANCE(RPSysEffectMgr)
                ->update(RPSysEffectMgr::cCalcSetting_Cursor);
        } else {
            fn_80199BA4(lbl_804BF560);
            fn_801A2EFC(RP_GET_INSTANCE(RPSysSystemWinMgr));
            RP_GET_INSTANCE(RPSysEffectMgr)
                ->update(RPSysEffectMgr::cCalcSetting_All);
            RP_GET_INSTANCE(RPSysSceneMgr)->calcSceneFader();
        }
    }
}

/**
 * @brief Renders common objects' state
 */
void RPSysCommonObject::UserDraw() {
    s32 view = RPGrpRenderer::GetCurrentViewID();
    RPGrpRenderer::RenderPassState pass = RPGrpRenderer::sRenderPass;

    if (view == EView_2D_Cursor) {
        if (pass == RPGrpRenderer::RENDERPASS_SYSDRAW) {
            RP_GET_INSTANCE(RPSysSceneMgr)->drawSceneFader();
        } else if (pass == RPGrpRenderer::RENDERPASS_DRAW2D) {
            fn_80199B48(lbl_804BF560);
            RP_GET_INSTANCE(RPSysPauseMgr)->draw();
            fn_801A2EA0(RP_GET_INSTANCE(RPSysSystemWinMgr));
        }
    } else if (view == EView_2D_31) {
        if (pass == RPGrpRenderer::RENDERPASS_DRAW2D) {
            RP_GET_INSTANCE(RPSysHomeMenuMgr)->draw();
        }
    }
}
