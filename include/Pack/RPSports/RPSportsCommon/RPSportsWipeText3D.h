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
 * @brief State of a wipe object, with the number of frames in that state
 * @details A requested state starts in the next Calc, at frame 0.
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
    int mNextState; // at 0x4, requested state, or EState_None
    int mLastState; // at 0x8, state after the last Calc
    int mPrevState; // at 0xC, state before the last change (not used)
    f32 mFrame;     // at 0x10, frames in the state
    f32 mPrevFrame; // at 0x14, mFrame before the last Calc (not used)
    int unk18;      // at 0x18, set to 0 but never read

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
     * @brief Starts a state at once. The next Calc is its frame 0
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
     * @brief Applies a requested change and counts the frames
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
 * @brief Base class for everything that RPSportsWipeText3D draws
 */
class RPSportsWipeObject {
protected:
    RPSportsWipeText3D* mpParent; // at 0x0
    RPSportsWipeState mState;     // at 0x4
    s16 mViewIdx; // at 0x24, index in RPSportsWipeText3D::mViews, or -1
    s8 mType;     // at 0x26, for wipes: EType of the class, or -1

public:
    RPSportsWipeObject(RPSportsWipeText3D* pParent)
        : mpParent(pParent), mViewIdx(-1), mType(-1) {}

    virtual ~RPSportsWipeObject() {} // at 0x8
    virtual void Reset();            // at 0xC
    virtual void Calc();             // at 0x10
    virtual void UserDraw() {}       // at 0x14

    /**
     * @brief Tests whether the object plays or is about to play
     */
    bool IsPlaying() const {
        return mState.IsPlaying() ? true : false;
    }
    /**
     * @brief Tests whether the object neither plays nor is about to play
     */
    bool IsEnd() const {
        return mState.IsEnd();
    }

protected:
    inline RPGrpView* GetView() const;
    inline bool IsCurrentViewID() const;
};

/******************************************************************************
 *
 * RPSportsWipeBase
 *
 ******************************************************************************/
/**
 * @brief Base class for screen transitions (wipes)
 */
class RPSportsWipeBase : public RPSportsWipeObject {
public:
    RPSportsWipeBase(RPSportsWipeText3D* pParent)
        : RPSportsWipeObject(pParent) {}

    virtual ~RPSportsWipeBase() {} // at 0x8
    virtual void Reset();          // at 0xC
    virtual void Calc();           // at 0x10
    virtual void UserDraw() {}     // at 0x14

    virtual void Start(u8 viewIdx, u16 duration,
                       const GXColor& rColor); // at 0x18
    virtual void Start(u8 viewIdx, u8 type); // at 0x1C

    /**
     * @brief Returns false. No call is known
     */
    virtual bool VF_0x20() { // at 0x20
        return false;
    }

    /**
     * @brief Updates the transition while it plays
     *
     * @param frame Frames since the start
     * @return Whether the transition is done
     */
    virtual bool CalcPlay(int frame) = 0; // at 0x24
    /**
     * @brief Updates the transition while it is idle
     *
     * @param frame Frames since it became idle
     */
    virtual void CalcIdle(int frame) = 0; // at 0x28

    /**
     * @brief Gets the type of the current or last transition, or -1
     */
    int GetType() const {
        return mType;
    }

protected:
    s16 mDuration;  // at 0x2C, length in frames, or -1 without a fixed length
    GXColor mColor; // at 0x2E, color to fade to
    f32 mRatio;     // at 0x34, progress from 0 to 1, with a fixed length only
};

/******************************************************************************
 *
 * RPSportsWipeFade
 *
 ******************************************************************************/
/**
 * @brief Cross fade from the old picture of the screen to the new one
 * @details The first frame captures the screen. The other frames draw that
 * picture over the new one, while it fades out and turns to a color.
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
    RPGrpScreen* mpScreen;          // at 0x3C, area of the captured picture
};

/******************************************************************************
 *
 * RPSportsWipeScene
 *
 ******************************************************************************/
/**
 * @brief Transition with a model that covers the screen for a moment
 * @details The game changes the picture behind it while IsCovered is true.
 */
class RPSportsWipeScene : public RPSportsWipeBase {
public:
    enum EType {
        EType_Replay,  //!< Start of a replay (80 frames)
        EType_Strike0, //!< Bowling: "Strike" (90 frames)
        EType_Strike1, //!< Bowling: "Strike", from the second in a row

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
     * @brief Tests whether the model covers the screen now
     * @details True for one frame only.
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
 * @brief Versus screen of Baseball and Boxing
 * @details A model with two halves slides in and stays until it slides out
 * again. Each half shows the picture of a view, which is captured in every
 * frame.
 */
class RPSportsWipeSlide : public RPSportsWipeBase {
public:
    enum EType {
        EType_In,  //!< The halves slide in and stay
        EType_Out, //!< The halves slide out
    };

    //! Number of halves: the left and the right one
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

    void AttachViews(u8 viewL, u8 viewR);

private:
    void CalcModel();

private:
    RPGrpModel* mpModel;                      // at 0x38
    u16 mNumFrame;                            // at 0x3C, length of a slide
    bool mIsHold;                             // at 0x3E, whether it stays
    s8 mViewNo[VIEW_MAX];                     // at 0x3F, views in the halves
    RPGrpCaptureTexture* mpCapture[VIEW_MAX]; // at 0x44
    RPGrpScreen* mpScreen[VIEW_MAX];          // at 0x4C
    RPGrpScreen* mpOldScreen[VIEW_MAX]; // at 0x54, own screens of the views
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
 * @details A text plays its animations once and then goes away.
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

    /**
     * @brief Starts the text
     *
     * @param viewIdx Index of the view to draw in
     * @param x Position on the screen, 0 for the center
     * @param y Position on the screen, 0 for the center
     */
    void Start(u8 viewIdx, f32 x, f32 y) {
        mViewIdx = viewIdx;
        mPos.x = x;
        mPos.y = y;
        mState.Init(RPSportsWipeState::EState_Play);
    }

    /**
     * @brief Keeps the text on the screen in the next Calc
     * @details The animation does not go past frame 30, or its last frame if it
     * is shorter. Call it in every frame.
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
    //! Flags for one Calc
    enum {
        EFlag_Hold = 1 << 0, //!< Stay at the held frame
        EFlag_Stop = 1 << 1, //!< End now
    };

protected:
    inline bool IsCurrentView() const;

protected:
    RPGrpModel* mpModel;   // at 0x2C
    nw4r::math::VEC2 mPos; // at 0x30, position on the screen
    int mFrame;            // at 0x38, frame of the animations
    int mNumFrame;         // at 0x3C, length of the longest animation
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
        // All sports
        EType_Win,
        EType_Lose,
        EType_Tie,
        EType_Vs, //!< Loops until StopText

        // Baseball
        EType_PlayBall,
        EType_GameSet,
        EType_HomeRun0,
        EType_HomeRun1, //!< Another model for a big home run

        // Golf
        EType_HoleInOne,
        EType_ChipIn,
        EType_NiceIn,
        EType_NiceOn,

        // Boxing
        EType_Fight,
        EType_Down,
        EType_Ko,

        // Bowling
        EType_Spare,
        EType_SplitGet, //!< The model of EType_Spare with an effect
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
    inline void SetEffectPos(RPSysEffect* pEffect);

private:
    int mTextType;         // at 0x44, see EType
    RPSysEffect* mpEffect; // at 0x48, only for EType_Win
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
        EType_Round,   //!< Number 0 to 2: round 1, round 2, final round
        EType_Count10, //!< Number 0 to 9: 1 to 10

        EType_Max
    };

public:
    RPSportsText3DNumber(RPSportsWipeText3D* pParent, int type);
    virtual ~RPSportsText3DNumber() {} // at 0x8

    virtual void Reset(); // at 0xC
    virtual void Calc();  // at 0x10

    /**
     * @brief Starts the text of a number (see EType)
     */
    void Start(u8 viewIdx, u16 number, f32 x, f32 y) {
        mpModel = mppModels[number];
        RPSportsText3DBase::Start(viewIdx, x, y);
    }

private:
    int mNumberType;        // at 0x44, see EType
    RPGrpModel** mppModels; // at 0x48, one for each number
};

/******************************************************************************
 *
 * RPSportsText3DScore
 *
 ******************************************************************************/
/**
 * @brief Score of a Baseball match
 * @details It shows the runs of both teams. If a team has scored, its old
 * number goes away and the new one comes in.
 */
class RPSportsText3DScore : public RPSportsText3DBase {
public:
    static const int TEAM_MAX = 2;
    //! Places for the digits of a number: the only digit, the ones, the tens
    static const int DIGIT_MAX = 3;

public:
    RPSportsText3DScore(RPSportsWipeText3D* pParent);
    virtual ~RPSportsText3DScore() {} // at 0x8

    virtual void Reset(); // at 0xC
    virtual void Calc();  // at 0x10

    inline void Start(u8 viewIdx, int* pNewScore, int* pOldScore,
                      int wait, f32 x, f32 y);

    /**
     * @brief Sets how long the score stays before it goes away
     *
     * @param wait 0 to go on, below 0 to stay until the next call
     */
    void SetWait(int wait) {
        mWait = wait;
    }

private:
    inline void SetNumbers(int i, int j);

private:
    s8 mTeam;                // at 0x41, team that has scored, or -1
    int mScore[TEAM_MAX][2]; // at 0x44, old and new number of runs
    f32 mAnmFrame;           // at 0x54, frame of the animations
    int mWait;               // at 0x58, see SetWait
    //! Models for one or two digits, by digit and copy. The copies are for the
    //! team, the old and the new number, the ones and the tens
    RPGrpModel* mpNumber[2][10][8]; // at 0x5C
    //! Models on the screen: the places of the old, then of the new number
    RPGrpModel* mpDigit[TEAM_MAX][2 * DIGIT_MAX]; // at 0x2DC
};

/******************************************************************************
 *
 * RPSportsWipeText3D
 *
 ******************************************************************************/
/**
 * @brief Screen transitions and 3D texts of the Wii Sports scenes
 * @details RPSportsBaseScene owns it. It has three views of its own. Each Start
 * function takes a target, which is the ID of a view of the sport. The object
 * then covers the area of the target and is drawn over it, in one of the three
 * views. At most three targets can be in use at the same time.
 *
 * While the HOME Menu is open, the class also replaces all views with a picture
 * of the screen.
 */
class RPSportsWipeText3D {
public:
    /**
     * @brief Sport of the scene, which decides what gets loaded
     * (same as RPSportsBaseScene::ESport)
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
     * @brief View that draws the wipe objects of one target
     */
    struct View {
        //! Objects that play in the view
        enum {
            EFlag_Fade = 1 << 0,
            EFlag_Scene = 1 << 1,
            EFlag_Slide = 1 << 2,
            EFlag_Text = 1 << 3,
            EFlag_Number = 1 << 4,
            EFlag_Score = 1 << 5,
        };

        RPGrpView* pView;     // at 0x0
        u8 viewNo;            // at 0x4, ID of pView
        u8 targetNo;          // at 0x5, ID of the target view
        RPGrpCamera* pCamera; // at 0x8
        RPGrpScreen* pScreen; // at 0xC
        u16 flags;            // at 0x10
        s16 textIdx;          // at 0x12, RPSportsText3D::EType, or -1
        s16 numberIdx;        // at 0x14, RPSportsText3DNumber::EType, or -1
    };

public:
    RPSportsWipeText3D(u8 sport);

    void Configure();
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
     * @brief Tests whether the versus screen has slid out
     */
    bool IsSlideOpened() const {
        return !mpSlide->IsPlaying() &&
               mpSlide->GetType() == RPSportsWipeSlide::EType_Out;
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

    /**
     * @brief Gets one of the three views of this class
     */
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
    inline u8 FindView(u8 targetNo);

private:
    u8 mSport;                  // at 0x0, see ESport
    u8 mNextView;               // at 0x1, view for the next new target
    u8 mFirstViewNo;            // at 0x2, lowest ID of the views (not used)
    View mViews[VIEW_MAX];      // at 0x4
    RPSportsWipeFade* mpFade;   // at 0x4C
    RPSportsWipeScene* mpScene; // at 0x50
    RPSportsWipeSlide* mpSlide; // at 0x54, only in Baseball and Boxing
    //! Texts, NULL for those of the other sports
    RPSportsText3D* mpText[RPSportsText3D::EType_Max]; // at 0x58
    //! Numbered texts, only in Boxing
    RPSportsText3DNumber*
        mpNumber[RPSportsText3DNumber::EType_Max]; // at 0xA0
    RPSportsText3DScore* mpScore;                  // at 0xA8, only in Baseball

    //! Views that the HOME Menu hides, one bit for each
    u32 mActiveViews; // at 0xAC
    //! Whether mpCaptureBuffer holds the picture for the HOME Menu
    bool mIsCaptured;                    // at 0xB0
    EGG::TextureBuffer* mpCaptureBuffer; // at 0xB4
};

//! @}

#endif
