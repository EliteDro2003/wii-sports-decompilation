# Map of the game code

This page is for a first visit to the code: where things are, how the parts work together, and what the names mean. It covers the game itself, in `src/Pack` and `include/Pack`. For the libraries below it, see the project structure in [contributing.md](contributing.md#project-structure).

- A class usually has a header and a `.cpp` file with its own name, at the same place in `include/Pack` and `src/Pack`.
- The `@brief` of a class says what it is and who owns it. Start there. The `@brief` of a function is above its definition. [readability.md](readability.md) has the rules for comments.
- Many names are guesses, because the original names are not known. A `NOTE:` near the top of the file usually says which ones.

Contents: [where to find things](#where-do-i-find-), [layers](#the-layers), [flow](#from-the-start-to-a-match), [parts of a sport](#how-a-sport-is-built), [hidden features](#hidden-features), [names](#names).

## Where do I find ...?

### Playing

| Question | Look here |
| --- | --- |
| How does the tennis ball fly and bounce? | [RPTnsBall.cpp](../src/Pack/RPSports/RPTnsScene/RPTnsBall.cpp), prediction for the players in [RPTnsBallPredict.cpp](../src/Pack/RPSports/RPTnsScene/RPTnsBallPredict.cpp) |
| How does the baseball fly? | [RPBsbBall.cpp](../src/Pack/RPSports/RPBsbScene/RPBsbBall.cpp), contact with the stadium in [RPBsbField.cpp](../src/Pack/RPSports/RPBsbScene/RPBsbField.cpp) |
| How do the bowling ball and the pins move? | [RPBowLane.cpp](../src/Pack/RPSports/RPBowScene/RPBowLane.cpp), [RPBowCollisionLane.cpp](../src/Pack/RPSports/RPBowScene/RPBowCollisionLane.cpp), [RPBowPin.cpp](../src/Pack/RPSports/RPBowScene/RPBowPin.cpp), [RPBowRigid.cpp](../src/Pack/RPSports/RPBowScene/RPBowRigid.cpp) |
| How does the golf ball fly and roll? | [RPGolBall.cpp](../src/Pack/RPSports/RPGolScene/RPGolBall.cpp), ground in [RPGolKCol.cpp](../src/Pack/RPSports/RPGolScene/RPGolKCol.cpp) and [RPGolKColManager.cpp](../src/Pack/RPSports/RPGolScene/RPGolKColManager.cpp), wind in [RPGolWind.cpp](../src/Pack/RPSports/RPGolScene/RPGolWind.cpp) |
| How does the game read a swing of the Wii Remote? | [Tennis](../src/Pack/RPSports/RPTnsScene/RPTnsAccAnalyzer.cpp), [tennis serve](../src/Pack/RPSports/RPTnsScene/RPTnsAccAnalyzerServe.cpp), [baseball](../src/Pack/RPSports/RPBsbScene/RPBsbAccAnalyzer.cpp), [bowling](../src/Pack/RPSports/RPBowScene/RPBowAccAnalyzer.cpp), [golf](../src/Pack/RPSports/RPGolScene/RPGolSwing.cpp), [boxing](../src/Pack/RPSports/RPBoxScene/RPBoxAccAnalyzer.cpp) |
| Where are the scoring rules? | [Tennis](../src/Pack/RPSports/RPTnsScene/RPTnsRuleMatch.cpp), [baseball](../src/Pack/RPSports/RPBsbScene/RPBsbJudge.cpp), [bowling](../src/Pack/RPSports/RPBowScene/RPBowSequenceStandard.cpp), [golf](../src/Pack/RPSports/RPGolScene/RPGolSequenceStroke.cpp) with the strokes in [RPGolPlayer.cpp](../src/Pack/RPSports/RPGolScene/RPGolPlayer.cpp), [boxing](../src/Pack/RPSports/RPBoxScene/RPBoxMain.cpp) |
| How does a punch hit, and how does a boxer sway and fall? | [RPBoxPunch.cpp](../src/Pack/RPSports/RPBoxScene/RPBoxPunch.cpp), [RPBoxPosture.cpp](../src/Pack/RPSports/RPBoxScene/RPBoxPosture.cpp), rigid bodies in [RPUtlRigid.cpp](../src/Pack/RPUtility/RPUtlRigid.cpp) |
| Where do the raw controller data come from? | [RPSysController.cpp](../src/Pack/RPKernel/RPSysController.cpp), [RPSysControllerMgr.cpp](../src/Pack/RPKernel/RPSysControllerMgr.cpp) |
| How does a CPU opponent decide? | [Tennis](../src/Pack/RPSports/RPTnsScene/RPTnsCtrlCpu.cpp), [baseball](../src/Pack/RPSports/RPBsbScene/RPBsbCtrl.cpp), [boxing](../src/Pack/RPSports/RPBoxScene/RPBoxCtrlCpu.cpp) |
| Who are the CPU opponents, from strong to weak? | [RPSportsCpuData.cpp](../src/Pack/RPSports/RPSportsCommon/RPSportsCpuData.cpp) |
| Where are the golf holes, clubs and the choice of the club? | [RPGolConfig.cpp](../src/Pack/RPSports/RPGolScene/RPGolConfig.cpp), [RPGolClub.cpp](../src/Pack/RPSports/RPGolScene/RPGolClub.cpp), [RPGolClubManager.cpp](../src/Pack/RPSports/RPGolScene/RPGolClubManager.cpp) |
| Where are the stages of Picking Up Spares and Spin Control? | [RPBowChallengeDataManager.cpp](../src/Pack/RPSports/RPBowScene/RPBowChallengeDataManager.cpp) |
| How do the replays work? | [RPTnsReplay.cpp](../src/Pack/RPSports/RPTnsScene/RPTnsReplay.cpp), [RPBoxReplay.cpp](../src/Pack/RPSports/RPBoxScene/RPBoxReplay.cpp), [RPBowLane.cpp](../src/Pack/RPSports/RPBowScene/RPBowLane.cpp), poses of models in [RPGrpModelRecord.cpp](../src/Pack/RPGraphics/RPGrpModelRecord.cpp) |

### Results and saving

| Question | Look here |
| --- | --- |
| How does the skill level change after a game? | [Tennis](../src/Pack/RPSports/RPTnsScene/RPTnsSequenceVs.cpp), [baseball](../src/Pack/RPSports/RPBsbScene/RPBsbSequenceVs.cpp), [bowling](../src/Pack/RPSports/RPBowScene/RPBowScoreCalc.cpp), [golf](../src/Pack/RPSports/RPGolScene/RPGolSequenceStroke.cpp), [boxing](../src/Pack/RPSports/RPBoxScene/RPBoxMain.cpp) |
| Who shows and stores the skill level? | [RPSportsLytSkillGraph.cpp](../src/Pack/RPSports/RPSportsCommon/RPSportsLytSkillGraph.cpp), [RPSportsPlayer.cpp](../src/Pack/RPSports/RPSportsCommon/RPSportsPlayer.cpp) |
| Which score gives a medal in a training game? | [RPSportsMedalScoreData.cpp](../src/Pack/RPSports/RPSportsCommon/RPSportsMedalScoreData.cpp) |
| How does the fitness test choose its events and the fitness age? | [RPSportsPhysicalMgr.cpp](../src/Pack/RPSports/RPSportsCommon/RPSportsPhysicalMgr.cpp) |
| What happens after the last point? | [RPSportsResultSequence.cpp](../src/Pack/RPSports/RPSportsCommon/RPSportsResultSequence.cpp) |
| How is the save file loaded and written? | [RPSysSaveDataMgr.cpp](../src/Pack/RPSystem/RPSysSaveDataMgr.cpp), [RPSysSaveData.cpp](../src/Pack/RPSystem/RPSysSaveData.cpp) |
| What does the game save? | For each Mii: [RPSportsPlayerData.cpp](../src/Pack/RPSystem/RPSportsPlayerData.cpp). For all players: [RPSportsSystemData.cpp](../src/Pack/RPSystem/RPSportsSystemData.cpp) |
| Who writes to the Wii Message Board? | [RPSportsMailMgr.cpp](../src/Pack/RPSports/RPSportsCommon/RPSportsMailMgr.cpp), [RPSportsNwc24Manager.cpp](../src/Pack/RPSports/RPSportsCommon/RPSportsNwc24Manager.cpp) |

### Shared parts

| Question | Look here |
| --- | --- |
| Where do the Miis come from? | [RPSysKokeshiManager.cpp](../src/Pack/RPKernel/RPSysKokeshiManager.cpp) (loading), [RPSysKokeshi.cpp](../src/Pack/RPKernel/RPSysKokeshi.cpp) (3D), [RPSysKokeshiIcon.cpp](../src/Pack/RPKernel/RPSysKokeshiIcon.cpp) (picture) |
| Where are the bodies, clothes and faces of the Miis? | [RPSportsBodyManager.cpp](../src/Pack/RPSports/RPSportsCommon/RPSportsBodyManager.cpp), [RPSportsFaceChanger.cpp](../src/Pack/RPSports/RPSportsCommon/RPSportsFaceChanger.cpp) |
| How is a text found and shown? | [RPSysMessage.cpp](../src/Pack/RPKernel/RPSysMessage.cpp), message IDs in [sports_message.h](../include/Pack/sports_message.h) and [common_message.h](../include/Pack/common_message.h), tags for color, size and furigana in [RPSysTagProcessor.cpp](../src/Pack/RPKernel/RPSysTagProcessor.cpp) |
| How does a 2D layout work? | [RPSysLayout.cpp](../src/Pack/RPKernel/RPSysLayout.cpp) |
| How is a sound played, and what are the IDs? | [RPSndAudioMgr.cpp](../src/Pack/RPAudio/RPSndAudioMgr.cpp), IDs in [RPAudio/archive](../include/Pack/RPAudio/archive), Wii Remote speaker in [RPSndSpeakerMgr.cpp](../src/Pack/RPAudio/RPSndSpeakerMgr.cpp) |
| How are effects such as dust created? | [RPSysEffectBase.cpp](../src/Pack/RPKernel/RPSysEffectBase.cpp), [RPSysEffectMgr.cpp](../src/Pack/RPKernel/RPSysEffectMgr.cpp) |
| Who draws the screen transitions and the big 3D words? | [RPSportsWipeText3D.cpp](../src/Pack/RPSports/RPSportsCommon/RPSportsWipeText3D.cpp) |
| Where are the pause menu and the HOME Menu? | [RPSysPauseMgr.cpp](../src/Pack/RPSystem/RPSysPauseMgr.cpp), [RPSysHomeMenuMgr.cpp](../src/Pack/RPKernel/RPSysHomeMenuMgr.cpp) |
| Where do the players choose their number, Miis and hands? | [RPSportsPlayerSelectScene.cpp](../src/Pack/RPSports/RPSportsCommon/RPSportsPlayerSelectScene.cpp), [RPSportsRimoconEntryMgr.cpp](../src/Pack/RPSports/RPSportsCommon/RPSportsRimoconEntryMgr.cpp), [RPSportsPlayerSelectMgr.cpp](../src/Pack/RPSports/RPSportsCommon/RPSportsPlayerSelectMgr.cpp), [RPSportsLytHandSelect.cpp](../src/Pack/RPSports/RPSportsCommon/RPSportsLytHandSelect.cpp) |
| Who loads files and archives? | [RPSysResourceManager.cpp](../src/Pack/RPSystem/RPSysResourceManager.cpp), for a sport also [RPUtlGameResourceMgr.cpp](../src/Pack/RPUtility/RPUtlGameResourceMgr.cpp) and [RPUtlResourceManager.cpp](../src/Pack/RPUtility/RPUtlResourceManager.cpp) |

## The layers

| Folder | What it is for |
| --- | --- |
| [RPGraphics](../src/Pack/RPGraphics) | Drawing: renderer, views, screens, cameras, models and their animations, lights, fog, shadows |
| [RPAudio](../src/Pack/RPAudio) | Sound: the audio manager, sound actors with and without a position, the speaker of the Wii Remote |
| [RPKernel](../src/Pack/RPKernel) | Basic services: controllers, pointer cursors, Miis, 2D layouts, messages, effects, HOME Menu, files |
| [RPUtility](../src/Pack/RPUtility) | Helpers that several sports use: vectors and random numbers, rigid bodies, collision, state sequences, simple layouts, archives, replay recorder |
| [RPSystem](../src/Pack/RPSystem) | The frame of the program: start, main loop, scenes, players, save data, resources, pause, disc errors |
| [RPSports/RPSportsCommon](../src/Pack/RPSports/RPSportsCommon) | What all sports share: menus, title, base class of the sport scenes, results, medals, fitness test, message board mail |
| [RPSports/RPTnsScene](../src/Pack/RPSports/RPTnsScene) | Tennis |
| [RPSports/RPBsbScene](../src/Pack/RPSports/RPBsbScene) | Baseball |
| [RPSports/RPBowScene](../src/Pack/RPSports/RPBowScene) | Bowling |
| [RPSports/RPGolScene](../src/Pack/RPSports/RPGolScene) | Golf |
| [RPSports/RPBoxScene](../src/Pack/RPSports/RPBoxScene) | Boxing |

Who uses whom:

- **A sport** uses `RPSportsCommon` and all the folders above it in the table. No sport uses the code of another sport.
- **`RPSportsCommon`** uses all the folders above it, and no sport.
- **`RPSystem`** uses the four folders above it. It also knows the scenes of the sports and menus, because [`RPSysSceneCreator`](../src/Pack/RPSystem/RPSysSceneCreator.cpp) creates them.
- **The lower folders are not strict layers.** `RPKernel` and `RPUtility` use the graphics and also ask `RPSystem` for files and settings. `RPGrpRenderer` and `RPSndAudioMgr` use `RPSystem` too, and the message windows of `RPKernel` use a layout of `RPSportsCommon`.

The same engine also runs Wii Play, which the code calls "Party Pack". Its scenes exist here only as headers in [`RPParty`](../include/Pack/RPParty). Code for it stands behind `PACK_PARTY` and is not part of this game.

## From the start to a match

### Start and main loop

[`main.cpp`](../src/main.cpp) hands over to [`RPSysSystem`](../src/Pack/RPSystem/RPSysSystem.cpp). It sets up memory, video and threads, creates the managers that live for the whole program, and asks for the boot scene. Then it runs the main loop.

Each pass of the main loop does this:

1. Draw the current scene, as the last pass left it.
2. Read the controllers.
3. Calculate the current scene. A requested scene change also happens here, when the fade-out has ended.
4. Update the sound.
5. Wait until the drawing is finished.

### Scenes

A scene is one screen or one sport. Only the current scene runs.

- `RPSysSceneCreator` has a table of all scenes with their attributes, and creates the object for a scene ID.
- Game code asks for another scene with `RPSysSceneCreator::changeSceneAfterFade`. If its second argument is true, it creates the current scene again and ignores the ID. With the ID of the current scene alone, the scene is only reset.
- [`RPSysSceneMgr`](../src/Pack/RPSystem/RPSysSceneMgr.cpp) carries out the change. It builds on the scene manager of the library in [eggSceneManager.cpp](../src/egg/core/eggSceneManager.cpp).
- [`RPSysScene`](../src/Pack/RPSystem/RPSysScene.cpp) is the base class of every scene. Each scene fills in the functions of this table:

| Function | When it runs | Purpose |
| --- | --- | --- |
| `Configure` | Once, when the scene starts | Create the objects |
| `LoadResource` | Once, after `Configure`, on the thread that reads the disc | Load the files |
| `Reset` | After loading, and again when the scene restarts without loading | Set the start values |
| `Calculate` | Every frame, also during a fade. Not in a pause, in the HOME Menu, during a disc error or while the game resets or shuts down | Move the game on |
| `UserDraw` | **Many times** per frame: for each view and each render pass | Draw what is not a model |
| `Exit` | Once, when the scene ends | Clean up |

Two things are easy to get wrong:

- `UserDraw` has to ask [`RPGrpRenderer`](../src/Pack/RPGraphics/RPGrpRenderer.cpp) for the current view and the current pass, and draws only in the right ones.
- 3D models are not drawn in `UserDraw`. An object calculates and enters its models in each frame, and the renderer draws them later. See [`RPGrpModel`](../src/Pack/RPGraphics/RPGrpModel.cpp) and [`RPGrpModelManager`](../src/Pack/RPGraphics/RPGrpModelManager.cpp).

[`RPSysCommonObject`](../src/Pack/RPSystem/RPSysCommonObject.cpp) belongs to every scene. It runs the cursor, the pause menu, the HOME Menu, the message windows and the fade.

### Order of the scenes

```text
RPSysBootScene                       strap warning
└─ RPSportsPackTitleScene            title, loads the save data
   └─ RPSportsMainScene              main menu
      └─ RPSysPlayerSelectScene      number of players, Miis
         ├─ one sport ─────────────────────────────────┐
         ├─ RPSportsTrainingMenuScene ─────────────────┤
         └─ RPSportsPhysicalMenuScene (fitness test)   │
            └─ RPSportsPhysicalPreviewScene ───────────┤
                                                       ▼
                                     RPSysNunchukCheckScene
                                     └─ the scene of the sport
```

- Before a normal game of golf, `RPGolCourseSelectScene` comes between the Nunchuk check and `RPGolScene`. The game loads `RPGolScene` again for each hole.
- `RPSysNunchukCheckScene` leaves at once when the controllers are already right. Only Boxing needs the Nunchuk. For the other sports the scene checks that nothing is plugged in.
- [`RPSportsStaticMem`](../src/Pack/RPSports/RPSportsCommon/RPSportsStaticMem.cpp) keeps what must survive a scene change: the mode, the training game, the progress of the fitness test and of a golf course.
- Four of these scenes are in a file with another name: `RPSysBootScene` in [RPSportsPackBootScene.cpp](../src/Pack/RPSports/RPSportsCommon/RPSportsPackBootScene.cpp), `RPSysPlayerSelectScene` in [RPSportsPlayerSelectScene.cpp](../src/Pack/RPSports/RPSportsCommon/RPSportsPlayerSelectScene.cpp), `RPSysNunchukCheckScene` in [RPSportsNunchukCheckScene.cpp](../src/Pack/RPSports/RPSportsCommon/RPSportsNunchukCheckScene.cpp) and `RPSportsPhysicalPreviewScene` in [RPSportsPhysicalExplainScene.cpp](../src/Pack/RPSports/RPSportsCommon/RPSportsPhysicalExplainScene.cpp).
- After a fitness event the game goes to the next preview, or to `RPSportsPhysicalResultScene` after the last one.

### From the scene to the objects of a sport

The five sport scenes derive from [`RPSportsBaseScene`](../src/Pack/RPSports/RPSportsCommon/RPSportsBaseScene.cpp). It does the shared work in the functions above and calls an event of the sport for the rest: `OnConfigure`, `OnLoadResource`, `OnReset`, `OnCalculate`, `OnUserDraw`, `OnExit`.

The base scene also knows the mode (normal game, training or fitness test) and the level (0 to 2), which says which of the three training games runs. The fitness test uses the training games as its events.

What `OnCalculate` does in each sport:

| Sport | One frame |
| --- | --- |
| Tennis | `RPTnsMain`: sequence and cameras, then four small steps for the ball and the rackets, then the rest of the objects |
| Baseball | `RPUtlObject` keeps all objects in a sorted list and updates them one by one. `RPBsbSequenceManager` is one of them and runs the game |
| Bowling | `RPBowScene` runs the current game mode (`IRPBowSequence`), which updates the lane, the player and the camera |
| Golf | `RPGolMain`: layouts, course, players, sequence, camera, then the ball in four steps |
| Boxing | `RPBoxScene`: rules, slow motion, boxers and collisions, replay, director, cameras, sound, layouts |

## How a sport is built

Each sport was built in its own way, so the same job has different names. A dash means that the sport has no class for it. The files are in the folder of the sport.

| Part | Tennis | Baseball | Bowling | Golf | Boxing |
| --- | --- | --- | --- | --- | --- |
| Scene | `RPTnsScene` | `RPBsbScene` | `RPBowScene` | `RPGolScene`, `RPGolCourseSelectScene` | `RPBoxScene` |
| Main class | `RPTnsMain` | `RPBsbMain` | — (the scene owns everything) | `RPGolMain` | `RPBoxMain` (rules, flow and layouts; the scene owns the other managers) |
| Settings of the game | `RPTnsConfig` | `RPBsbConfig` | — | `RPGolConfig` | — |
| Runs the current mode | `RPTnsSequenceManager` | `RPBsbSequenceManager` | `RPBowScene`, one `IRPBowSequence` per mode | `RPGolSequenceManager` | `RPBoxMain` |
| Flow of a match | `RPTnsSequenceSelect`, `RPTnsSequenceVs` | `RPBsbSequenceVs`, `RPBsbJudgeSequence` | `RPBowSequenceStandard` | `RPGolSequenceStroke` | `RPBoxMain` |
| Rules and score | `RPTnsRuleMatch` | `RPBsbJudge`, `RPBsbScore` | `RPBowSequenceStandard`, `RPBowGameScore` | `RPGolSequenceStroke`, `RPGolPlayer` (counts the strokes), `RPGolConfig` (keeps them for all holes) | `RPBoxMain`, `RPBoxCondition` (health) |
| Special moments | — | — | — | — | `RPBoxDirector`, `RPBoxSlowManager` |
| Object manager | `RPTnsObjManager`, `RPTnsBallManager` | `RPUtlObject` (list of all objects), in a match also `RPBsbFielderManager`, `RPBsbBatterManager`, `RPBsbRunnerManager` | `RPBowObjManager` | `RPGolFieldManager`, `RPGolBallManager` | `RPBoxObjManager` |
| Place | `RPTnsField` | `RPBsbField` | `RPBowField`, `RPBowLane` | `RPGolFieldManager` | `RPBoxField` |
| Player | `RPTnsPlayer`, `RPTnsPlayerManager` | `RPBsbBatter`, `RPBsbPitcher`, `RPBsbFielder` (also the runner) | `RPBowPlayer`, `RPBowWaitPlayer` | `RPGolPlayer`, `RPGolPlayerManager` | `RPBoxBoxer` |
| Body of the player | `RPTnsAvatar` | `RPBsbAvatar` | `RPBowPlayer` | `RPGolAvatar` | `RPBoxGlove` |
| Controller input | `RPTnsCtrlPlayer` | `RPBsbPlayerCtrl`, `RPBsbRemote` | `RPBowCtrl.cpp`, `RPBowRemote` | `RPGolPlayerManager` (buttons), `RPGolSwing` | `RPBoxCtrl` |
| Motion of the controller | `RPTnsAccAnalyzer`, `RPTnsAccAnalyzerServe` | `RPBsbAccAnalyzer` | `RPBowAccAnalyzer` | `RPGolSwing` | `RPBoxAccAnalyzer` |
| CPU player | `RPTnsCtrlCpu` | `RPBsbCpuCtrl` | — (`RPBowNPCManager` runs the people on the side lanes) | — | `RPBoxCtrlCpu` |
| Camera | `RPTnsCameraManager`, `RPTnsCameraBase` | `RPBsbCamera`, `RPBsbCameraData` | `RPBowCamera`, `RPBowCameraData` | `RPGolCameraManager`, `RPGolCameraBase` | `RPBoxCameraChanger`, `RPBoxCameraManager`, `RPBoxCameraNormal` |
| Views and lights | `RPTnsDrawManager` | `RPBsbDrawManager` | `RPBowScene` | `RPGolDrawManager` | `RPBoxScene` |
| Layouts | `RPTnsLayoutManager` | — (the sequences own the `RPBsbLyt...` and `...2D` classes) | `RPBowLayoutManager`, `RPBowDirector.cpp` (shows the layouts and texts that a mode asks for) | `RPGolLayoutManager` | `RPBoxLayoutManager` |
| Sound | `RPTnsSound`, `RPTnsSystemSound` | `RPBsbSoundActor`, `RPBsbSound3DActor` | `RPBowSoundObject`, `RPBowSequenceActor` | `RPGolSound`, `RPGolSystemSound` | `RPBoxSound` |
| Replay | `RPTnsReplay` | — | `RPBowLane` (snapshots of the throw) | — | `RPBoxReplay` |

The training games, in the order of the level (0, 1, 2):

| Sport | Level 0 | Level 1 | Level 2 |
| --- | --- | --- | --- |
| Tennis | Returning Balls: `RPTnsSequenceRenzoku`, `RPTnsRuleRenzoku` | Timing Your Swing: `RPTnsSequenceNeraiuchi`, `RPTnsRuleNeraiuchi` | Target Practice: `RPTnsSequenceKabeuchi`, `RPTnsRuleKabeuchi` |
| Baseball | Hitting Home Runs: `RPBsbSequenceHomerun` | Swing Control: `RPBsbSequenceUchiwake` | Batting Practice: `RPBsbSequenceRenzoku` |
| Bowling | Picking Up Spares: `RPBowSequenceChallenge` | Power Throws: `RPBowSequenceNagitaoshi` | Spin Control: `RPBowSequenceGateChallenge` |
| Golf | Putting: `RPGolSequenceOnepat` | Hitting the Green: `RPGolSequenceNearpin` | Target Practice: `RPGolSequenceTarget` |
| Boxing | Working the Bag: `RPBoxSandbag` | Dodging: `RPBoxBallManager` | Throwing Punches: `RPBoxCtrl`, `RPBoxCtrlCpu`, `RPBoxMittPattern` |

- In Boxing, `RPBoxMain` runs the flow of the training too. `RPBoxSandbag`, `RPBoxBallManager` and, for the trainer with the mitts, `RPBoxCtrl` derive from `RPBoxTraining`, the interface with which `RPBoxMain` starts and ends the training and reads the score.
- In Bowling, watch the names. `RPBowSequenceChallenge` is Picking Up Spares. Its derived class `RPBowSequenceGateChallenge` is Spin Control. Both games use the lane `RPBowLaneChallenge`.
- In Tennis, `RPTnsCtrlCpuTrainer` controls the trainer who plays the balls.

## Hidden features

| Input | Effect | File |
| --- | --- | --- |
| Title screen, first controller: A, Up, 2, Down, B, 1, 1, B, Left, A, Right | Shows the build time | [RPSportsBuildTimeViewer.cpp](../src/Pack/RPSports/RPSportsCommon/RPSportsBuildTimeViewer.cpp) |
| Tennis: any controller holds 2 when a match starts to load | The match is on the training court | [RPTnsConfig.cpp](../src/Pack/RPSports/RPTnsScene/RPTnsConfig.cpp) |
| Tennis match of four CPU characters: A, B or the D-pad | The players can move the camera | [RPTnsDemoCameraCtrl.cpp](../src/Pack/RPSports/RPTnsScene/RPTnsDemoCameraCtrl.cpp) |
| Bowling: a player holds a direction of the D-pad while the game starts | Another color for the ball of this player | [RPBowRemote.cpp](../src/Pack/RPSports/RPBowScene/RPBowRemote.cpp) |
| Bowling, last stage of Power Throws: the ball rolls to the end on top of a wall | After a while all pins grow at the top for the collision and knock each other over | [RPBowLaneNagitaoshi.cpp](../src/Pack/RPSports/RPBowScene/RPBowLaneNagitaoshi.cpp) |
| Golf: the active controller holds 2 while a normal game starts | Hides the displays | [RPGolConfig.cpp](../src/Pack/RPSports/RPGolScene/RPGolConfig.cpp) |
| Boxing: a player who has beaten the champion holds 1 at the start | Special gloves | [RPBoxBoxer.cpp](../src/Pack/RPSports/RPBoxScene/RPBoxBoxer.cpp) |

Bowling also has a debug menu for its game modes in [RPBowScene.cpp](../src/Pack/RPSports/RPBowScene/RPBowScene.cpp). No known code of the game opens it.

## Names

### Prefixes and parts of names

| Name | Meaning |
| --- | --- |
| `RP` | Revolution Pack Project, the project that made the engine |
| `RPSys` | System class, in `RPSystem` or `RPKernel` |
| `RPGrp`, `RPSnd`, `RPUtl` | Class of `RPGraphics`, `RPAudio`, `RPUtility` |
| `RPSports` | Class that all sports share |
| `RPTns`, `RPBsb`, `RPBow`, `RPGol`, `RPBox` | Tennis, baseball, bowling, golf, boxing |
| `RPParty` | Wii Play. Its games have short names as well, such as `RPFshScene` (fishing) or `RPTnkScene` (tanks) |
| `IRP...` | Interface |
| `TRP...` | Class template |
| `Lyt` | 2D layout. The suffix `2D` also marks things that are drawn on the screen, in Tennis and Baseball |
| `Mgr`, `Manager` | Owns or runs several objects of one kind. Many are singletons |
| `Ctrl` | Control of a character, by a player or by the CPU. In other names a smaller helper that controls one value |
| `AccAnalyzer` | Finds movements in the acceleration of a controller |
| `KCol`, `Kcl` | Collision with a model made of triangles (KCL file) |
| `FxSetter` | Range of the 3D sound and the audio effects of a sport |
| `Vs` | Match, as opposed to a training game |
| `Physical` | Fitness test |
| `NPC` | Characters that nobody plays, such as the bowlers on the side lanes |
| `Doh` | From "Dohta's math utilities": math helpers, used mostly by Boxing |

The prefixes `m`, `s`, `p` and others for variables are in [contributing.md](contributing.md#style-guide).

### Japanese words

| Word | Meaning | In the code |
| --- | --- | --- |
| Kokeshi | A wooden doll | A Mii as a character, for example `RPSysKokeshi` |
| ConKoke | "Controller" and "kokeshi" | Miis that are stored on a Wii Remote, `RPSysConKokeStore` |
| Nigaoe | Portrait | The face of a Mii |
| Rimocon | Remote control | The Wii Remote, `RPSportsRimoconEntryMgr` |
| Renzoku | In a row | Returning Balls (tennis), Batting Practice (baseball) |
| Neraiuchi | Aimed shot | Timing Your Swing (tennis) |
| Kabeuchi | Hitting against a wall | Target Practice (tennis) |
| Uchiwake | Placing hits in different directions | Swing Control (baseball) |
| Nagitaoshi | Mowing down | Power Throws (bowling) |
| Onepat | One putt | Putting (golf) |
| Nearpin | Nearest to the pin | Hitting the Green (golf) |
| Jyunban | Turn, order | Sound names for the change of the player |

### Placeholders

Some things have no real name yet. Rename them only when the code shows what they are, see [readability.md](readability.md#names).

| Name | Meaning |
| --- | --- |
| `unk1C`, `mUnk1C` | Member at offset 0x1C whose purpose is unknown |
| `VF_0x18` | Virtual function at offset 0x18 of the virtual table. The first one is at 0x8. A derived class uses the same name for its version, so search for the name in the family of the class |
| `fn_8033082C`, `lbl_...`, `Stub_802CAD10` | Function, data and empty function, named after their address |
| `RP_DEBUG_STUB_n` | See below |

The `RP_DEBUG_STUB_n` classes are what is left of debug code that the release build made empty. Their names are placeholders. Numbers 3, 6 and 7 turned out to be real classes and have names now. There is no number 5.

| Class | What is left |
| --- | --- |
| [`RP_DEBUG_STUB_0`](../include/Pack/RPKernel/RP_DEBUG_STUB_0.h) | Singleton that every scene calls. Its functions are empty |
| [`RP_DEBUG_STUB_1`](../include/Pack/RPKernel/RP_DEBUG_STUB_1.h), [`RP_DEBUG_STUB_2`](../include/Pack/RPUtility/RP_DEBUG_STUB_2.h) | Empty base classes of many other classes. You can ignore them |
| [`RPUtlDohStateMgr`](../include/Pack/RPUtility/RPUtlDohStateMgr.h) (was number 3) | **Not empty**: a state with a frame timer, which Boxing uses for its flow |
| [`RP_DEBUG_STUB_4`](../include/Pack/RPUtility/RP_DEBUG_STUB_4.h) | Singleton that Bowling creates. Its functions are empty |
| [`RPUtlDohObjBase`](../include/Pack/RPUtility/RPUtlDohObjBase.h), [`RPUtlDohObjMgrBase`](../include/Pack/RPUtility/RPUtlDohObjMgrBase.h) (were numbers 6 and 7) | **Not empty**: base classes of the Boxing objects and of their manager. The manager keeps the objects in lists, updates them, and has the speed of the game |

### Marks in comments

| Mark | Meaning |
| --- | --- |
| `MATCH:` | This line looks odd on purpose. The compiled code changes without it. Do not simplify it |
| `REVIEW` | A guess that a person should check |
| `@bug` | A bug of the original game. It stays, because the build must be identical |
| `NOTE:` | Often says which names in the file are official and which are guesses |

## Before you change something

- The build must stay identical to the original game. [readability.md](readability.md#what-may-change) says which changes are safe and how to check them, and [matching.md](matching.md) explains the compiler.
- Read the callers as well as the function. A name can be a wrong guess.
