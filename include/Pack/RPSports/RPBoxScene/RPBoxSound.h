#ifndef RP_SPORTS_BOX_SOUND_H
#define RP_SPORTS_BOX_SOUND_H
#include <Pack/types_pack.h>

#include <nw4r/math.h>

//! @addtogroup rp_box
//! @{

// Forward declarations
class RPBoxFxSetter;
class RPBoxSound3DActor;
class RPBoxSoundActor;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Plays the sounds of the scene
 * @details RPBoxScene owns it. Each boxer has actors that play its sounds from
 * its place. On a split screen a 2D actor plays most of them on one side
 * instead. The audience and the gym share another 2D actor. The other sounds
 * are system sounds, or come from the first boxer.
 *
 * Many sounds play twice: from the speaker of the controller and from the TV.
 */
class RPBoxSound {
public:
    //! Boxers in the ring
    static const int BOXER_MAX = 2;

    /**
     * @brief Which sounds of the boxers play, see SetMode
     */
    enum EMode {
        EMode_Normal,
        EMode_NoPunch, //!< No swings, hits and body moves
        EMode_NoBoxer, //!< Also no steps, and no EGroupSe up to EGroupSe_Fall
    };

    /**
     * @brief Music of PlayBgm
     * @details The ones without a comment are not used. RPSportsLytGameStart
     * starts the music of the trainings.
     */
    enum EBgm {
        EBgm_Result,  //!< Result of a match
        EBgm_Result2, //!< Not used, same music as EBgm_Result
        EBgm_Replay,  //!< Replay of a knockout
        EBgm_Sandbag,
        EBgm_Ball,
        EBgm_Mitt,
        EBgm_Tutorial, //!< Explains the controls, a wave file from the disc
        EBgm_Versus,   //!< Fanfare for the names of the players
        EBgm_Round,    //!< Fanfare for the start of a round
        EBgm_Judge,    //!< Fanfare for the decision of the judges

        EBgm_Max
    };

    /**
     * @brief Sounds of PlayGroupSe
     */
    enum EGroupSe {
        EGroupSe_TiredMale, //!< Breath, never played
        EGroupSe_TiredFemale,
        EGroupSe_ParryWait, //!< Not used, volume 0 in the archive
        EGroupSe_ParryOk,   //!< Same
        EGroupSe_Dodge,
        EGroupSe_Fall,          //!< The body reaches the floor
        EGroupSe_TrainerHit,    //!< Voice: the trainer was hit
        EGroupSe_TrainerFoul,   //!< Voice: a mitt was hit that was not held out
        EGroupSe_TrainerPraise, //!< Voice: a mitt was hit that was held out
        EGroupSe_TrainerThrow,  //!< Voice: the trainer throws balls
        EGroupSe_SandbagDown,   //!< A new sandbag comes down
        EGroupSe_SandbagUp,     //!< Not used
        EGroupSe_SandbagFloor,  //!< A sandbag hits the floor
        EGroupSe_SandbagWall,   //!< A sandbag hits a wall
    };

    /**
     * @brief Sounds of PlaySe
     */
    enum ESe {
        ESe_BallDodged,
        ESe_BallHit,   //!< A ball hit the player, "not good"
        ESe_Judge,     //!< The judge layout shows a result
        ESe_CountDown, //!< 30, 20, 15 and 10 to 1 steps left in a training
    };

    /**
     * @brief Sounds of PlayRateSe
     */
    enum ERateSe {
        ERateSe_BodyMove, //!< Held, not in the trainings
        ERateSe_BallThrow,
        ERateSe_PingPong, //!< This and the ones below: a ball hits the player
        ERateSe_Tennis,
        ERateSe_Baseball,
        ERateSe_Golf,
        ERateSe_Bowling,
    };

    /**
     * @brief Sounds of PlayHit
     */
    enum EHitSe {
        EHitSe_Guard,
        EHitSe_Small,
        EHitSe_Middle,
        EHitSe_Big,
        EHitSe_Counter,
        EHitSe_Body,
        EHitSe_Mitt,
        EHitSe_MittFoul, //!< Mitt that was not held out
        EHitSe_Trainer,
        EHitSe_Sandbag,
        EHitSe_SandbagBreak, //!< The sandbag flies away
    };

    /**
     * @brief Sounds of HoldSwing
     */
    enum ESwingSe {
        ESwingSe_Jab,
        ESwingSe_Straight,
        ESwingSe_Hook,
        ESwingSe_Upper,
        ESwingSe_Counter, //!< Counter after a dodge
    };

    /**
     * @brief Sounds of PlayCheer
     */
    enum ECheer {
        ECheer_Hit,
        ECheer_HitMid,
        ECheer_Boo,
        ECheer_Judge, //!< The judges show the round that decides the match
        ECheer_KnockOut,
        ECheer_RoundEnd,
        ECheer_MatchEnd,
        ECheer_Down,
        ECheer_GetUp,
    };

    /**
     * @brief Sounds of PlayRingSe
     *
     * L, R and C are left, right and center. "Own" is the ring of a boxer in
     * its own view, on the left of its point.
     */
    enum ERingSe {
        ERingSe_DownL,
        ERingSe_DownR,
        ERingSe_DownC,
        ERingSe_DownOwnL,
        ERingSe_DownOwnR,
        ERingSe_DownOwnC,
        ERingSe_UpL,
        ERingSe_UpR,
        ERingSe_UpC,
    };

    /**
     * @brief Sounds of PlayGong
     */
    enum EGong {
        EGong_Round, //!< Start and end of a round
        EGong_KnockOut,
    };

    /**
     * @brief Sounds of PlayVoice
     */
    enum EVoice {
        EVoice_Round1,
        EVoice_Round2,
        EVoice_FinalRound,
        EVoice_Fight,
        EVoice_KnockOut,
        EVoice_Down,
    };

    /**
     * @brief Sources of one boxer
     */
    struct Boxer {
        RPBoxSound3DActor* pActor;        // at 0x0, for the body
        RPBoxSound3DActor* pArmActors[2]; // at 0x4
        RPBoxSoundActor* pActor2D;        // at 0xC, for the split screen
        nw4r::math::VEC3 pos;             // at 0x10
        nw4r::math::VEC3 armPos[2];       // at 0x1C
    };

private:
    RPBoxFxSetter* mpFxSetter; // at 0x0
    Boxer mBoxers[BOXER_MAX];  // at 0x4
    RPBoxSoundActor* mpActor;  // at 0x6C, for the audience and the gym
    int mMode;                 // at 0x70, see EMode

public:
    RPBoxSound();
    virtual ~RPBoxSound() {} // at 0x8

    void Exit();

    void StopCheer();
    void StopWaveBgm(int frames);
    void StopStreamBgm(int frames);
    void PlayBgm(int bgm);

    void HoldGym();
    void PlayRingSe(int se);
    void PlayCheer(int se);
    void HoldCheer(u8 se, f32 rate);

    void PlayStep(int boxer, int type, f32 rate);
    void PlayHit(int boxer, u8 arm, int se, f32 rate);
    void HoldSwing(int boxer, u8 arm, int se, bool type, f32 rate);

    void PlayGong(int se);
    void PlayVoice(int se, int players);
    void PlayCount(u8 count, int players);

    void PlayRateSe(int se, int boxer, f32 rate);
    void PlaySe(int se);
    void PlayGroupSe(int group, int boxer);

    void Calc();
    void Reset();
    void LoadResource();

    /**
     * @brief Sets where the sounds of a boxer come from
     */
    void SetPos(int boxer, const nw4r::math::VEC3* pPos) {
        mBoxers[boxer].pos.x = pPos->x;
        mBoxers[boxer].pos.y = pPos->y;
        mBoxers[boxer].pos.z = pPos->z;
    }
    /**
     * @brief Sets where the sounds of an arm come from
     */
    void SetArmPos(int boxer, u8 arm, const nw4r::math::VEC3* pPos) {
        mBoxers[boxer].armPos[arm].x = pPos->x;
        mBoxers[boxer].armPos[arm].y = pPos->y;
        mBoxers[boxer].armPos[arm].z = pPos->z;
    }

    void SetMode(int mode) {
        mMode = mode;
    }

private:
    inline void SetRemote(u8 boxer);
    inline void SetArmRemote(int boxer, u8 arm);
};

//! @}

#endif
