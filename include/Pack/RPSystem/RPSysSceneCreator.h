#ifndef RP_SYSTEM_SCENE_CREATOR_H
#define RP_SYSTEM_SCENE_CREATOR_H
#include <Pack/types_pack.h>

#include <Pack/RPSingleton.h>

#include <egg/core.h>

//! @addtogroup rp_system
//! @{

// Forward declarations
class RPSysScene;

/**
 * @brief Creates the scenes, and knows the attributes of each one
 *
 * RPSysSceneMgr asks it for the scene object of an ID. The game asks it for a
 * scene change (changeSceneAfterFade). A table has the attributes of every
 * scene of the pack: how it replaces the last scene, where its files are, and
 * which sound archive it uses.
 */
class RPSysSceneCreator : public EGG::SceneCreator {
    RP_SINGLETON_DECL_EX(RPSysSceneCreator);

public:
    /**
     * @brief Pack Project scene ID
     */
    enum ESceneID {
        // RPSystem
        ESceneID_RPSysBootScene,         //!< Logo
        ESceneID_RPSysPlayerSelectScene, //!< Player Select
        ESceneID_RPSysNunchukCheckScene, //!< Nunchuk Check

        // RPSports
        ESceneID_RPBsbScene,                   //!< Baseball
        ESceneID_RPBowScene,                   //!< Bowling
        ESceneID_RPGolScene,                   //!< Golf
        ESceneID_RPTnsScene,                   //!< Tennis
        ESceneID_RPBoxScene,                   //!< Boxing
        ESceneID_RPSportsPackTitleScene,       //!< Sports Pack
        ESceneID_RPSportsMainScene,            //!< Main Menu
        ESceneID_RPSportsTrainingMenuScene,    //!< Training Menu
        ESceneID_RPSportsPhysicalMenuScene,    //!< Physical Test (Menu)
        ESceneID_RPSportsPhysicalPreviewScene, //!< Physical Test (Description)
        ESceneID_RPSportsPhysicalResultScene,  //!< Physical Test (Result)
        ESceneID_RPGolCourseSelectScene,       //!< Golf (Course Select)

#if defined(PACK_SPORTS)
        ESceneID_Max,
#endif

        // RPParty
        ESceneID_Unknown09h,
        ESceneID_RPFshScene,            //!< Fishing
        ESceneID_RPHkyScene,            //!< Laser Hockey
        ESceneID_RPDucScene,            //!< Shooting Range
        ESceneID_RPPnpScene,            //!< Table Tennis
        ESceneID_RPBilScene,            //!< Billiards
        ESceneID_RPCowScene,            //!< Charge!
        ESceneID_RPWlyScene,            //!< Find Mii
        ESceneID_RPTnkScene,            //!< Tanks!
        ESceneID_RPBomScene,            //!< Pose Mii
        ESceneID_RPPartyPackTitleScene, //!< Party Pack
        ESceneID_RPPartyRootScene,      //!< Mii/GameMgr Setup
        ESceneID_RPPartyMainScene,      //!< Main Menu

#if defined(PACK_PARTY)
        ESceneID_Max,
#endif

    // During the development of Wii Sports and Wii Play,
    // Wii Fit and Wii Music were very early in development.
#if defined(PACK_SPORTS) || defined(PACK_PARTY)
        // RPHealth
        ESceneID_RPHealthTitleScene,    //!< Health Pack
        ESceneID_RPHealthCounselScene,  //!< Counseling
        ESceneID_RPHealthYogaScene,     //!< Yoga
        ESceneID_RPHealthTrainingScene, //!< Training (Menu)
        ESceneID_RPHealthRadioGymScene, //!< Radio Calisthenics
        ESceneID_RPHealthGraphScene,    //!< Health Graph
        ESceneID_RPHealthBalanceScene,  //!< Balance Test
        ESceneID_RPHealthSkiScene,      //!< Balance Ski
        ESceneID_Unknown23h,
        ESceneID_Unknown24h,

        // RPMusic
        ESceneID_RPDrmScene,        //!< Drum
        ESceneID_RPOchScene,        //!< Orchestra
        ESceneID_RPMpeScene1,       //!< Music Experiment 1
        ESceneID_RPMpeScene2,       //!< Music Experiment 2
        ESceneID_RPMpeScene3,       //!< Music Experiment 3
        ESceneID_RPMpeScene4,       //!< Music Experiment 4
        ESceneID_RPMpeScene5,       //!< Music Experiment 5
        ESceneID_RPMusicTitleScene, //!< Music Pack

        // Pack Project
        ESceneID_RPAllPackScene,        //!< Pack Project
        ESceneID_RPBasicDebugScene,     //!< Basic
        ESceneID_RPGraphicsDebugScene,  //!< Graphics
        ESceneID_RPSystemDebugScene,    //!< System
        ESceneID_RPLayoutDebugScene,    //!< Layout
        ESceneID_RPCursorDebugScene,    //!< Cursor
        ESceneID_RPVibrationDebugScene, //!< Vibration
        ESceneID_RPResultDebugScene,    //!< Result
        ESceneID_RPUIDebugScene,        //!< UI Test
        ESceneID_RPSmkTrainingScene,    //!< New Recruit Training (Mr. Sumaki)
        ESceneID_RPMntTrainingScene,    //!< New Recruit Training (Mr. Minato)
        ESceneID_RPBsbDebugScene,       //!< Baseball Debug
        ESceneID_RPDrmDebugScene,       //!< Drum Debug
        ESceneID_RPOchDebugScene,       //!< Orchestra Debug
        ESceneID_RPOchSelectScene,      //!< Orchestra Music Select
#endif
    };

    /**
     * @brief Pack Project game ID
     */
    enum EPackID {
        EPackID_SportsPack, //!< Wii Sports
        EPackID_PartyPack,  //!< Wii Play
        EPackID_HealthPack, //!< Wii Fit
        EPackID_MusicPack,  //!< Wii Music

        EPackID_Max,
        EPackID_AllPack = EPackID_Max, //!< Pack Project
    };

    /**
     * @brief How a new scene relates to the outgoing scene
     * @details RPSysSceneMgr::changeNextSceneAfterFade has cases that come
     * before this, such as a scene that starts again.
     */
    enum ECreateType {
        ECreateType_Standard, //!< Replaces all scenes, also the parents
        ECreateType_Sibling,  //!< Replaces the outgoing scene, same parent
        ECreateType_Child,    //!< Becomes a child of the outgoing scene
    };

    /**
     * @brief Scene load type
     */
    enum ELoadType {
        ELoadType_Blank,   //!< No additional display
        ELoadType_Message, //!< Display "Now Loading" message
    };

    /**
     * @brief Kind of scene
     * @details Despite the name, it mostly decides what happens when the scene
     * is entered: whether RPSysPlayerMgr keeps, loads or resets the players.
     */
    enum EExitType {
        //! Game, also the course select of Golf. Loads the save data of the
        //! players, and allows the pause menu
        EExitType_Standard,
        //! Logo or title. Resets the players. Changing to the same scene again
        //! always creates it anew
        EExitType_Sibling,
        //! Menu before the players are chosen. Resets the players
        EExitType_NoPlayer,
        //! Any other menu. Keeps the players
        EExitType_Menu,
        //! Parent only. The next scene becomes its child, without a fade
        EExitType_Child,
    };

    /**
     * @brief Scene audio type
     */
    enum EAudioType {
        EAudioType_Scene,  //!< Use the scene's sound archive
        EAudioType_Common, //!< Use the common sound archive
    };

    /**
     * @brief Sport ID
     */
    enum ESportID {
        ESportID_Bsb, //!< Baseball
        ESportID_Tns, //!< Tennis
        ESportID_Gol, //!< Golf
        ESportID_Box, //!< Boxing
        ESportID_Bow, //!< Bowling

        ESportID_Max,
    };

    /**
     * @brief Scene attributes
     */
    struct SceneAttr {
        //! Scene ID
        ESceneID scene; // at 0x0
        //! Pack ID
        EPackID pack; // at 0x4

        //! How to create the scene
        ECreateType createType; // at 0x8
        //! How to load the scene
        ELoadType loadType; // at 0xC
        //! Kind of scene
        EExitType exitType; // at 0x10
        //! How to configure the scene audio
        EAudioType audioType; // at 0x14

        //! Root resource directory
        const char* pResDirName; // at 0x18
        //! Readable name
        const char* pSceneName; // at 0x1C
    };

public:
    virtual EGG::Scene* create(s32 id); // at 0x8
    virtual void destroy(s32 id);       // at 0xC

    bool changeSceneAfterFade(s32 id, bool reconfigure = false)
        DECOMP_DONT_INLINE;
    bool changeSoftReset();

    const char* getResDirName(s32 id = -1);

    s32 getSportID(s32 id = -1);
    s32 getSceneID(ESportID sport);

    EPackID getPackID(s32 id);
    ECreateType getCreateType(s32 id);
    ELoadType getLoadType(s32 id);
    EExitType getExitType(s32 id);
    EAudioType getAudioType(s32 id);

private:
    s32 getEntryIndex(ESceneID id);

#if defined(PACK_SPORTS)
    RPSysScene* createSportsScene(s32 id) DECOMP_DONT_INLINE;
#endif

#if defined(PACK_PARTY)
    RPSysScene* createPartyScene(s32 id) DECOMP_DONT_INLINE;
#endif

#if defined(PACK_HEALTH)
    RPSysScene* createHealthScene(s32 id) DECOMP_DONT_INLINE;
#endif

#if defined(PACK_MUSIC)
    RPSysScene* createMusicScene(s32 id) DECOMP_DONT_INLINE;
#endif

private:
    //! Information about every Pack Project scene
    static const SceneAttr SCENE_ATTR_TABLE[];

    //! ID of the scene that was active at the last scene change. -1 at boot
    s32 mPrevSceneID; // at 0x8
};

//! @}

#endif
