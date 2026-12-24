#ifndef RP_SPORTS_COMMON_WIPE_TEXT_3D_H
#define RP_SPORTS_COMMON_WIPE_TEXT_3D_H
#include <Pack/types_pack.h>

#include <egg/gfxe/eggTextureBuffer.h>

#include <nw4r/math.h>

#include <revolution/GX.h>

//! @addtogroup rp_sports
//! @{

// Forward declarations
class RPGrpCamera;
class RPGrpCaptureTexture;
class RPGrpModel;
class RPGrpScreen;
class RPGrpView;
class RPSportsWipeText3D;
class RPSysEffect;

// NOTE: No official symbols exist for these classes. Only the name of the unit
// is known, so all other names are guesses.

/******************************************************************************
 *
 * RPSportsWipeState
 *
 ******************************************************************************/
/**
 * @brief Two-state timer (idle or playing) shared by every wipe object
 */
class RPSportsWipeState {
public:
    enum EState {
        EState_None = -1,
        EState_Idle,
        EState_Play,
    };

private:
    int mState;     // at 0x0
    int mNextState; // at 0x4
    int mLastState; // at 0x8
    int mPrevState; // at 0xC
    f32 mFrame;     // at 0x10
    f32 mPrevFrame; // at 0x14
    int unk18;

public:
    RPSportsWipeState() {
        mNextState = EState_None;
        mPrevState = EState_None;
        mLastState = EState_None;
        mState = EState_None;
        mPrevFrame = 0.0f;
        mFrame = 0.0f;
        unk18 = 0;
    }

    virtual ~RPSportsWipeState() {} // at 0x8

    /**
     * @brief Restarts the timer in the specified state
     */
    void Init(int state) {
        mPrevState = EState_None;
        mLastState = EState_None;
        mPrevFrame = 0.0f;
        mFrame = 0.0f;
        unk18 = 0;
        mNextState = state;
        mState = state;
    }

    /**
     * @brief Drops the current and the requested state
     */
    void Clear() {
        mNextState = EState_None;
        mState = EState_None;
    }

    /**
     * @brief Requests a state change on the next update
     */
    void Change(int state) {
        mNextState = state;
    }

    /**
     * @brief Applies a requested state change and advances the timer
     */
    void Calc() {
        mPrevFrame = mFrame;

        int next = mNextState;
        if (next != EState_None) {
            int cur = mState;
            if (next != cur) {
                mLastState = cur;
                mState = next;
            }

            mNextState = EState_None;
        }

        int last;
        if (mState != (last = mLastState)) {
            mPrevState = last;
            mPrevFrame = 0.0f;
            mFrame = 0.0f;
            unk18 = 0;
        } else {
            mFrame += 1.0f;
        }

        mLastState = mState;
    }

    int GetNext() const {
        return mNextState;
    }
    int GetState() const {
        return mState;
    }

    f32 GetFrame() const {
        return mFrame;
    }

    /**
     * @brief Tests whether the object is playing or about to play
     */
    bool IsPlaying() const {
        return mState == EState_Play || mNextState == EState_Play;
    }

    /**
     * @brief Tests whether the object is neither playing nor about to play
     */
    bool IsEnd() const {
        return mState != EState_Play && mNextState != EState_Play;
    }
};

/******************************************************************************
 *
 * RPSportsWipeObject
 *
 ******************************************************************************/
/**
 * @brief Base class for everything drawn by RPSportsWipeText3D
 */
class RPSportsWipeObject {
protected:
    RPSportsWipeText3D* mpParent; // at 0x0
    RPSportsWipeState mState;     // at 0x4
    s16 mViewIdx;                 // at 0x24
    s8 mType;                     // at 0x26

public:
    RPSportsWipeObject(RPSportsWipeText3D* pParent)
        : mpParent(pParent), mViewIdx(-1), mType(-1) {}

    virtual ~RPSportsWipeObject() {} // at 0x8
    virtual void Reset();            // at 0xC
    virtual void Calc();             // at 0x10
    virtual void UserDraw() {}       // at 0x14

    bool IsPlaying() const {
        return mState.IsPlaying() ? true : false;
    }
    bool IsEnd() const {
        return mState.IsEnd();
    }

protected:
    /**
     * @brief Gets the renderer view this object is drawn in
     */
    inline RPGrpView* GetView() const;

    /**
     * @brief Tests whether the view of this object is being drawn
     */
    inline bool IsCurrentViewID() const;
};

/******************************************************************************
 *
 * RPSportsWipeBase
 *
 ******************************************************************************/
/**
 * @brief Base class for screen transitions
 */
class RPSportsWipeBase : public RPSportsWipeObject {
public:
    RPSportsWipeBase(RPSportsWipeText3D* pParent)
        : RPSportsWipeObject(pParent) {}

    virtual ~RPSportsWipeBase() {} // at 0x8
    virtual void Reset();          // at 0xC
    virtual void Calc();           // at 0x10
    virtual void UserDraw() {}     // at 0x14

    /**
     * @brief Starts a transition with a fixed length
     *
     * @param viewIdx Index of the view to draw in
     * @param duration Length in frames
     * @param rColor Color to fade to
     */
    virtual void Start(u8 viewIdx, u16 duration,
                       const GXColor& rColor); // at 0x18
    /**
     * @brief Starts a transition which decides on its own when it is done
     *
     * @param viewIdx Index of the view to draw in
     * @param type Transition type
     */
    virtual void Start(u8 viewIdx, u8 type); // at 0x1C

    virtual bool VF_0x20() { // at 0x20
        return false;
    }

    /**
     * @brief Updates the transition while it plays
     *
     * @return Whether the transition is done
     */
    virtual bool CalcPlay(int frame) = 0; // at 0x24
    /**
     * @brief Updates the transition while it is idle
     */
    virtual void CalcIdle(int frame) = 0; // at 0x28

    int GetType() const {
        return mType;
    }

protected:
    s16 mDuration;  // at 0x2C
    GXColor mColor; // at 0x2E
    f32 mRatio;     // at 0x34
};

/******************************************************************************
 *
 * RPSportsWipeFade
 *
 ******************************************************************************/
/**
 * @brief Fade from a captured picture of the screen
 */
class RPSportsWipeFade : public RPSportsWipeBase {
public:
    inline RPSportsWipeFade(RPSportsWipeText3D* pParent);
    virtual ~RPSportsWipeFade() {} // at 0x8

    virtual void Reset();                    // at 0xC
    virtual void UserDraw();                 // at 0x14
    virtual bool CalcPlay(int frame);        // at 0x24
    virtual void CalcIdle(int /* frame */) {} // at 0x28

private:
    RPGrpCaptureTexture* mpCapture; // at 0x38
    RPGrpScreen* mpScreen;          // at 0x3C
};

/******************************************************************************
 *
 * RPSportsWipeScene
 *
 ******************************************************************************/
/**
 * @brief Transition played by a model that covers the screen
 */
class RPSportsWipeScene : public RPSportsWipeBase {
public:
    enum EType {
        EType_Replay,
        EType_Strike0,
        EType_Strike1,

        EType_Max
    };

public:
    RPSportsWipeScene(RPSportsWipeText3D* pParent);
    virtual ~RPSportsWipeScene() {} // at 0x8

    virtual void Reset();                    // at 0xC
    virtual void UserDraw();                 // at 0x14
    virtual bool CalcPlay(int frame);        // at 0x24
    virtual void CalcIdle(int /* frame */) {} // at 0x28

    /**
     * @brief Tests whether the model covers the screen
     */
    bool IsCovered() const {
        return IsPlaying() && mIsCovered;
    }

private:
    RPGrpModel* mpModels[EType_Max]; // at 0x38
    bool mIsCovered;                 // at 0x44
};

/******************************************************************************
 *
 * RPSportsWipeSlide
 *
 ******************************************************************************/
/**
 * @brief Versus screen which slides in two captured views
 */
class RPSportsWipeSlide : public RPSportsWipeBase {
public:
    static const int VIEW_MAX = 2;
    static const int EFFECT_MAX = 6;

public:
    RPSportsWipeSlide(RPSportsWipeText3D* pParent);
    virtual ~RPSportsWipeSlide() {} // at 0x8

    virtual void Reset();             // at 0xC
    virtual void UserDraw();          // at 0x14
    virtual bool CalcPlay(int frame); // at 0x24
    virtual void CalcIdle(int frame); // at 0x28
    virtual bool IsHold();            // at 0x2C

    /**
     * @brief Redirects two renderer views to the captured screens
     */
    void AttachViews(u8 viewL, u8 viewR);

private:
    void CalcModel();

private:
    RPGrpModel* mpModel;                      // at 0x38
    u16 mNumFrame;                            // at 0x3C
    bool mIsHold;                             // at 0x3E
    s8 mViewNo[VIEW_MAX];                     // at 0x3F
    RPGrpCaptureTexture* mpCapture[VIEW_MAX]; // at 0x44
    RPGrpScreen* mpScreen[VIEW_MAX];          // at 0x4C
    RPGrpScreen* mpOldScreen[VIEW_MAX];       // at 0x54
    RPSysEffect* mpEffect[EFFECT_MAX];        // at 0x5C
    nw4r::math::MTX34 mEffectMtx;             // at 0x74
    nw4r::math::VEC3 mEffectScale;            // at 0xA4
};

/******************************************************************************
 *
 * RPSportsText3DBase
 *
 ******************************************************************************/
/**
 * @brief Base class for text models
 */
class RPSportsText3DBase : public RPSportsWipeObject {
public:
    RPSportsText3DBase(RPSportsWipeText3D* pParent)
        : RPSportsWipeObject(pParent), mpModel(NULL), mNumFrame(0), mFlags(0) {}

    virtual ~RPSportsText3DBase() {} // at 0x8
    virtual void Reset();            // at 0xC
    virtual void Calc();             // at 0x10
    virtual void CalcVisible();      // at 0x18
    virtual f32 GetScale();          // at 0x1C

    // NOTE: The name is a guess. The registers of both GetScale functions only
    // match when this is a separate inline function.
    inline f32 CalcScale();
    virtual bool IsLoop();           // at 0x20

    void Start(u8 viewIdx, f32 x, f32 y) {
        mViewIdx = viewIdx;
        mPos.x = x;
        mPos.y = y;
        mState.Init(RPSportsWipeState::EState_Play);
    }

    /**
     * @brief Keeps the text on screen for one more frame
     */
    void Hold() {
        mFlags |= EFlag_Hold;
    }
    /**
     * @brief Ends the animation early
     */
    void Stop() {
        mFlags |= EFlag_Stop;
    }

protected:
    enum {
        EFlag_Hold = 1 << 0,
        EFlag_Stop = 1 << 1,
    };

protected:
    /**
     * @brief Tests whether the renderer is drawing the view of this object
     */
    inline bool IsCurrentView() const;

protected:
    RPGrpModel* mpModel;   // at 0x2C
    nw4r::math::VEC2 mPos; // at 0x30
    int mFrame;            // at 0x38
    int mNumFrame;         // at 0x3C
    u8 mFlags;             // at 0x40
};

/******************************************************************************
 *
 * RPSportsText3D
 *
 ******************************************************************************/
/**
 * @brief Single text model such as "win" or "home run"
 */
class RPSportsText3D : public RPSportsText3DBase {
public:
    enum EType {
        EType_Win,
        EType_Lose,
        EType_Tie,
        EType_Vs,
        EType_PlayBall,
        EType_GameSet,
        EType_HomeRun0,
        EType_HomeRun1,
        EType_HoleInOne,
        EType_ChipIn,
        EType_NiceIn,
        EType_NiceOn,
        EType_Fight,
        EType_Down,
        EType_Ko,
        EType_Spare,
        EType_SplitGet,
        EType_NiceThrow,

        EType_Max
    };

public:
    RPSportsText3D(RPSportsWipeText3D* pParent, int type);
    virtual ~RPSportsText3D() {} // at 0x8

    virtual void Reset();       // at 0xC
    virtual void Calc();        // at 0x10
    virtual void CalcVisible(); // at 0x18
    virtual f32 GetScale();     // at 0x1C
    virtual bool IsLoop();      // at 0x20

private:
    /**
     * @brief Moves an effect to the text model
     */
    inline void SetEffectPos(RPSysEffect* pEffect);

private:
    int mTextType;          // at 0x44
    RPSysEffect* mpEffect;  // at 0x48
};

/******************************************************************************
 *
 * RPSportsText3DNumber
 *
 ******************************************************************************/
/**
 * @brief Set of numbered text models (boxing rounds and the ten count)
 */
class RPSportsText3DNumber : public RPSportsText3DBase {
public:
    enum EType {
        EType_Round,
        EType_Count10,

        EType_Max
    };

public:
    RPSportsText3DNumber(RPSportsWipeText3D* pParent, int type);
    virtual ~RPSportsText3DNumber() {} // at 0x8

    virtual void Reset(); // at 0xC
    virtual void Calc();  // at 0x10

    void Start(u8 viewIdx, u16 number, f32 x, f32 y) {
        mpModel = mppModels[number];
        RPSportsText3DBase::Start(viewIdx, x, y);
    }

private:
    int mNumberType;        // at 0x44
    RPGrpModel** mppModels; // at 0x48
};

/******************************************************************************
 *
 * RPSportsText3DScore
 *
 ******************************************************************************/
/**
 * @brief Baseball score board
 */
class RPSportsText3DScore : public RPSportsText3DBase {
public:
    static const int TEAM_MAX = 2;
    static const int DIGIT_MAX = 3;

public:
    RPSportsText3DScore(RPSportsWipeText3D* pParent);
    virtual ~RPSportsText3DScore() {} // at 0x8

    virtual void Reset(); // at 0xC
    virtual void Calc();  // at 0x10

    inline void Start(u8 viewIdx, int* pNewScore, int* pOldScore,
                      int wait, f32 x, f32 y);

    void SetWait(int wait) {
        mWait = wait;
    }

private:
    // Guessed helper: picks the digit models of one number
    inline void SetNumbers(int i, int j);

private:
    s8 mTeam;                 // at 0x41
    int mScore[TEAM_MAX][2];  // at 0x44
    f32 mAnmFrame;            // at 0x54
    int mWait;                // at 0x58
    RPGrpModel* mpNumber[2][10][8];              // at 0x5C
    RPGrpModel* mpDigit[TEAM_MAX][2 * DIGIT_MAX]; // at 0x2DC
};

/******************************************************************************
 *
 * RPSportsWipeText3D
 *
 ******************************************************************************/
/**
 * @brief Draws screen transitions and 3D text on top of a Wii Sports scene
 */
class RPSportsWipeText3D {
public:
    /**
     * @brief Sport of the scene, which decides what gets loaded
     */
    enum ESport {
        ESport_Bsb,
        ESport_Tns,
        ESport_Gol,
        ESport_Box,
        ESport_Bow,

        ESport_Max
    };

    static const int VIEW_MAX = 3;

    /**
     * @brief Renderer view which the wipe objects are drawn in
     */
    struct View {
        enum {
            EFlag_Fade = 1 << 0,
            EFlag_Scene = 1 << 1,
            EFlag_Slide = 1 << 2,
            EFlag_Text = 1 << 3,
            EFlag_Number = 1 << 4,
            EFlag_Score = 1 << 5,
        };

        RPGrpView* pView;     // at 0x0
        u8 viewNo;            // at 0x4
        u8 targetNo;          // at 0x5
        RPGrpCamera* pCamera; // at 0x8
        RPGrpScreen* pScreen; // at 0xC
        u16 flags;            // at 0x10
        s16 textIdx;          // at 0x12
        s16 numberIdx;        // at 0x14
    };

public:
    RPSportsWipeText3D(u8 sport);

    void Configure();
    /**
     * @brief Creates the renderer views
     */
    void CreateView(u8 viewNo0, u8 viewNo1, u8 viewNo2);
    void LoadResource();
    void Reset();
    void Calc();
    void UserDraw();

    // NOTE: Guessed. RPBsbSequenceVs shows that the colour is a default
    // argument that comes from an inline function: two calls in one function
    // share a stack slot, but each has its own constant.
    static GXColor GetWhite() {
        return (GXColor){255, 255, 255, 255};
    }

    void StartFade(u8 targetNo, int speed, const GXColor& rColor = GetWhite());
    bool IsFadeEnd();

    void StartScene(u8 targetNo, int type);
    bool IsSceneEnd();
    bool IsSceneCovered();

    void StartSlide(u8 targetNo, u8 viewL, u8 viewR);
    void EndSlide();
    /**
     * @brief Tests whether the slide which opens the screen is done
     */
    bool IsSlideOpened() const {
        return !mpSlide->IsPlaying() && mpSlide->GetType() == 1;
    }

    void StartText(u8 targetNo, int type, bool sound, f32 x, f32 y);
    void HoldText(int type);
    void StopText(int type);
    bool IsTextEnd(int type);

    void StartNumber(u8 targetNo, int type, u16 number, f32 x, f32 y);
    bool IsNumberEnd(int type);

    void StartScore(u8 targetNo, int* pNewScore, int* pOldScore,
                    int wait, f32 x, f32 y);
    void EndScoreWait();

    RPGrpView* GetView(int idx) const {
        return mViews[idx].pView;
    }
    const View& GetViewInfo(int idx) const {
        return mViews[idx];
    }
    u8 GetSport() const {
        return mSport;
    }

private:
    /**
     * @brief Finds the view assigned to a target view, or assigns the next one
     */
    inline u8 FindView(u8 targetNo);

private:
    u8 mSport;                                               // at 0x0
    u8 mNextView;                                            // at 0x1
    u8 mFirstViewNo;                                         // at 0x2
    View mViews[VIEW_MAX];                                   // at 0x4
    RPSportsWipeFade* mpFade;                                // at 0x4C
    RPSportsWipeScene* mpScene;                              // at 0x50
    RPSportsWipeSlide* mpSlide;                              // at 0x54
    RPSportsText3D* mpText[RPSportsText3D::EType_Max];       // at 0x58
    RPSportsText3DNumber*
        mpNumber[RPSportsText3DNumber::EType_Max]; // at 0xA0
    RPSportsText3DScore* mpScore;                  // at 0xA8
    u32 mActiveViews;                              // at 0xAC
    bool mIsCaptured;                              // at 0xB0
    EGG::TextureBuffer* mpCaptureBuffer;           // at 0xB4
};

//! @}

#endif
