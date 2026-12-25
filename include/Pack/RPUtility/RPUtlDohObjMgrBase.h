#ifndef RP_UTILITY_DOH_OBJ_MGR_BASE_H
#define RP_UTILITY_DOH_OBJ_MGR_BASE_H
#include <Pack/types_pack.h>

//! @addtogroup rp_utility
//! @{

// Forward declarations
class RPGrpModel;

// NOTE: No official symbols exist for this class. The class name comes from the
// name of the unit, the other names are guesses.

/**
 * @brief Base of the object manager of Boxing (RPBoxObjManager)
 * @details It forwards the calls of the scene to all RPUtlDohObjBase objects:
 * Create, LoadResource and Exit go to every object, the others only to the
 * active ones. It also holds the time step of the game (for the slow motion)
 * and the list of models to draw in this frame. Only one exists.
 */
class RPUtlDohObjMgrBase {
private:
    static const int MODEL_MAX = 256;

    u32 unk0;                        // at 0x0, set to 0 and never used
    u16 mModelNum;                   // at 0x4
    RPGrpModel* mpModels[MODEL_MAX]; // at 0x8

public:
    RPUtlDohObjMgrBase();
    virtual ~RPUtlDohObjMgrBase() {} // at 0x8

    virtual void Create();          // at 0xC
    virtual void LoadResource();    // at 0x10
    virtual void Reset();           // at 0x14
    virtual void ClearModels();     // at 0x18
    virtual void Calc();            // at 0x1C
    virtual void CalcPhysics();     // at 0x20
    virtual void Entry();           // at 0x24
    virtual void Exit();            // at 0x28
    virtual void CreateObjects();   // at 0x2C
    virtual void ActivateObjects(); // at 0x30
    virtual void Draw();            // at 0x34

    /**
     * @brief Gets the number of physics steps per frame
     */
    static s32 GetStepNum() {
        return sStepNum;
    }
    static void SetStepNum(s32 num) {
        sStepNum = num;
        sStepNumInv = 1.0f / num;
    }

    /**
     * @brief Gets the game frames that pass per real frame. It is below 1 in
     * slow motion.
     */
    static f32 GetFrameStep() {
        return sFrameStep;
    }
    static void SetFrameStep(f32 step) {
        sFrameStep = step;
        sFrameStepInv = step > 1e-22f ? 1.0f / sFrameStep : 1e22f;
    }

    /**
     * @brief Gets the length of one physics step, in game frames
     */
    static f32 GetStep() {
        return sStepNumInv * sFrameStep;
    }

    static RPUtlDohObjMgrBase* GetInstance() {
        return spInstance;
    }

    /**
     * @brief Adds a model to draw in this frame, same as AddModel
     * @details As a member it loads the instance only once (RPBoxSandbag).
     */
    void EntryModel(RPGrpModel* pModel) {
        mpModels[mModelNum++] = pModel;
    }

    /**
     * @brief Tests whether a new whole game frame started in this update. In
     * slow motion this is not true for every update.
     */
    static bool IsFrameTick() {
        return sFrameTick;
    }

    /**
     * @brief Adds a model to draw in this frame
     */
    static void AddModel(RPGrpModel* pModel) {
        GetInstance()->EntryModel(pModel);
    }

private:
    static s32 sStepNum;
    static f32 sStepNumInv;
    static f32 sFrameStep;
    static f32 sFrameStepInv; // never read

    //! Game frames since the last Reset
    static f32 sFrame;
    static bool sFrameTick;
    static RPUtlDohObjMgrBase* spInstance;
};

//! @}

#endif
