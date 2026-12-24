#ifndef RP_SPORTS_TNS_OBJ_MANAGER_H
#define RP_SPORTS_TNS_OBJ_MANAGER_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RP_DEBUG_STUB_2.h>
#include <nw4r/math.h>

//! @addtogroup rp_tns
//! @{

// Forward declarations
class RPTnsAudience;
class RPTnsBall;
class RPTnsDemoCameraCtrl;
class RPTnsField;
class RPTnsNet;
class RPTnsObjBase;
class RPTnsPlayerMoveWalkBase;
class RPTnsPole;
class RPTnsTarget;
class RPTnsWall;
template <typename T> class RPTnsList;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Owner of the objects of the tennis court
 *
 * @details RPTnsMain has one. The constructor creates the objects of the game
 * mode, and the pointers to the others stay NULL. Only the enabled objects are
 * updated, drawn and tested for collisions, the last enabled one first.
 */
class RPTnsObjManager : public RP_DEBUG_STUB_2 {
public:
    enum EObj {
        EObj_Pole,     //!< "Timing Your Swing"
        EObj_Audience, //!< Match
        EObj_Wall,     //!< "Target Practice"
        EObj_Field,    //!< Every game mode
        EObj_Net0,     //!< Every game mode but "Target Practice"
        // Nets of the courts on both sides, on the training court
        EObj_Net1,
        EObj_Net2,
        EObj_Target,         //!< "Target Practice"
        EObj_DemoCameraCtrl, //!< Match

        EObj_Max,
        EObj_NetNum = 3
    };

public:
    RPTnsObjManager();
    virtual ~RPTnsObjManager(); // at 0x8

    void LoadResource();
    void Reset();

    void ClearList();
    void Enable(int obj);
    void Disable(int obj);
    BOOL IsEnable(int obj) const;

    // These call the function of RPTnsObjBase with the same name on every
    // enabled object
    void PreCalc();
    void SubCalc();
    void Calc();
    void CalcView();
    void CalcModel();
    void Draw();
    void DrawAfterBall();
    void DrawLayout();
    void CollideBall(RPTnsBall* pBall, int isReal);
    void CollidePlayer(RPTnsPlayerMoveWalkBase* pMove,
                       const nw4r::math::VEC3* pPos, int part, void* pArg,
                       f32 radius);

    RPTnsAudience* GetAudience() const {
        return mpAudience;
    }
    RPTnsPole* GetPole() const {
        return mpPole;
    }

public:
    RPTnsObjBase* mpObjs[EObj_Max];         // at 0x4
    RPTnsPole* mpPole;                      // at 0x28
    RPTnsAudience* mpAudience;              // at 0x2C
    RPTnsWall* mpWall;                      // at 0x30
    RPTnsField* mpField;                    // at 0x34
    RPTnsNet* mpNets[EObj_NetNum];          // at 0x38
    RPTnsTarget* mpTarget;                  // at 0x44
    RPTnsDemoCameraCtrl* mpDemoCameraCtrl;  // at 0x48
    RPTnsList<RPTnsObjBase*>* mpEnableList; // at 0x4C
};

//! @}

#endif
