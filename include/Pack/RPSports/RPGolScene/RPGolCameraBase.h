#ifndef RP_SPORTS_GOL_CAMERA_BASE_H
#define RP_SPORTS_GOL_CAMERA_BASE_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolDebugObject.h>
#include <Pack/RPSports/RPGolScene/RPGolTypes.h>

//! @addtogroup rp_gol
//! @{

// Forward declarations
class RPGolBall;
class RPGrpCamera;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Base class of every golf camera
 */
class RPGolCameraBase : public RPGolDebugObject {
public:
    /**
     * @brief Camera type
     */
    enum EType {
        EType_None,
        EType_Shot,    //!< RPGolCameraShot
        EType_Zoom,    //!< RPGolCameraZoom
        EType_Result,  //!< RPGolCameraResult
        EType_Place,   //!< RPGolCameraPlace
        EType_Pursuit, //!< RPGolCameraPursuit
        EType_Map,     //!< RPGolCameraMap
        EType_Static,  //!< RPGolCameraStatic
        EType_Tilt,    //!< RPGolCameraTilt
        EType_Demo,    //!< RPGolCameraDemo
    };

    /**
     * @brief Position, orientation and angle of a camera
     */
    struct View {
        RPGolDir dir;  // at 0x0
        RPGolVec3 pos; // at 0x24
        f32 fovy;      // at 0x30

        void Reset() {
            dir.x.x = 1.0f;
            dir.x.y = 0.0f;
            dir.x.z = 0.0f;
            dir.y.x = 0.0f;
            dir.y.y = 1.0f;
            dir.y.z = 0.0f;
            dir.z.x = 0.0f;
            dir.z.y = 0.0f;
            dir.z.z = 1.0f;
            pos.x = 0.0f;
            pos.y = 0.0f;
            pos.z = 0.0f;
            fovy = 55.0f;
        }

        /**
         * @brief Copies the orientation and position of a matrix
         */
        void SetMtx(const nw4r::math::MTX34& rMtx) {
            dir.x.Set(rMtx._00, rMtx._10, rMtx._20);
            dir.y.Set(rMtx._01, rMtx._11, rMtx._21);
            dir.z.Set(rMtx._02, rMtx._12, rMtx._22);
            pos.Set(rMtx._03, rMtx._13, rMtx._23);
        }
    };

public:
    RPGolCameraBase();
    virtual ~RPGolCameraBase() {} // at 0x8

    /**
     * @brief Gets the depth that the size of the ball depends on
     */
    virtual f32 GetBallScaleDepth(const RPGolBall* pBall); // at 0xC, 200
    virtual void Reset(); // at 0x10
    /**
     * @brief Starts the camera from its default view
     */
    virtual void Start(); // at 0x14
    /**
     * @brief Starts the camera from the view of another camera
     */
    virtual void StartFrom(const RPGolCameraBase* pCamera); // at 0x18
    virtual void Calc() {}                                  // at 0x1C

    /**
     * @brief Moves the drawing camera to the view of this camera
     */
    void Apply();

    /**
     * @brief Gets the size on the ground of a point, squared and scaled by the
     * camera angle
     */
    f32 GetViewDistSqXZ(const RPGolVec3& rPos) const;
    /**
     * @brief Tests whether a point is within a distance on the ground
     */
    bool IsNearXZ(const RPGolVec3& rPos, f32 dist) const;
    /**
     * @brief Gets the depth of a point, scaled by the camera angle
     */
    f32 GetDepth(const RPGolVec3& rPos) const;
    /**
     * @brief Gets the direction of the camera on the ground
     */
    void GetDirXZ(RPGolVec2* pDir) const;

    /**
     * @name Screen shake
     */
    /**@{*/
    static void ResetShake();
    /**
     * @brief Starts the shake, unless one is already active
     *
     * @param power Strength
     * @param speedUp Phase step during the first half of a wave
     * @param speedDown Phase step during the second half of a wave
     * @param end Phase at which the shake ends
     */
    static void StartShake(f32 power, f32 speedUp, f32 speedDown, f32 end);
    static void CalcShake();
    static void EnableShake();
    static bool IsShakeSecondHalf();
    /**@}*/

    int GetType() const {
        return mType;
    }
    /**
     * @brief Tests whether a camera of a type shows the ball from the place of
     * the shot
     */
    static BOOL IsShotOrZoom(int type) {
        return (type == EType_Shot || type == EType_Zoom) ? TRUE : FALSE;
    }
    const RPGolDir& GetDir() const {
        return *mpDir;
    }
    const RPGolVec3& GetPos() const {
        return *mpPos;
    }
    // NOTE: Name is a guess
    const View& GetView() const {
        return mView;
    }
    f32 GetFovy() const {
        return mView.fovy;
    }
    RPGrpCamera* GetCamera() const {
        return mpCamera;
    }

    static const f32 DEFAULT_FOVY;

protected:
    int mType;        // at 0x4
    View mView;       // at 0x8
    RPGolDir* mpDir;  // at 0x3C, points to mView
    RPGolVec3* mpPos; // at 0x40, points to mView

public:
    RPGrpCamera* mpCamera; // at 0x44

private:
    static f32 sShakePower;     // 0 when no shake is active
    static f32 sShakeSpeedUp;
    static f32 sShakeSpeedDown;
    static f32 sShakeOffset;
    static f32 sShakePhase;
    static f32 sShakeEnd;
    static bool sShakeEnable;
};

//! @}

#endif
