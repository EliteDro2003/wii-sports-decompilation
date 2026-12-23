#include <Pack/RPSystem/RPSysProjectLocal.h>
#include <RPSports/RPSportsCommon/RPSportsMedalScoreData.h>

// The functions are written in reverse address order (-inline deferred).

// Sports: 0 Baseball, 1 Tennis, 2 Golf, 3 Boxing, 4 Bowling
RPSportsMedalScoreData
    RPSportsMedalScoreData::sData[RPSportsMedalScoreData::DATA_NUM] = {
        RPSportsMedalScoreData(1, 0, RPSportsScore(80), RPSportsScore(50),
                               RPSportsScore(25), RPSportsScore(12)),
        RPSportsMedalScoreData(1, 1, RPSportsScore(50), RPSportsScore(30),
                               RPSportsScore(15), RPSportsScore(7)),
        RPSportsMedalScoreData(1, 2, RPSportsScore(40), RPSportsScore(20),
                               RPSportsScore(10), RPSportsScore(5)),

        // Home runs and total distance in meters
        RPSportsMedalScoreData(0, 0, RPSportsScore(10, 1725), RPSportsScore(10, 0),
                               RPSportsScore(8, 0), RPSportsScore(5, 0)),
        RPSportsMedalScoreData(0, 1, RPSportsScore(65), RPSportsScore(55),
                               RPSportsScore(40), RPSportsScore(25)),
        RPSportsMedalScoreData(0, 2, RPSportsScore(30), RPSportsScore(27),
                               RPSportsScore(20), RPSportsScore(15)),

        RPSportsMedalScoreData(4, 0, RPSportsScore(20), RPSportsScore(17),
                               RPSportsScore(12), RPSportsScore(7)),
        RPSportsMedalScoreData(4, 1, RPSportsScore(700), RPSportsScore(600),
                               RPSportsScore(500), RPSportsScore(450)),
        RPSportsMedalScoreData(4, 2, RPSportsScore(20), RPSportsScore(17),
                               RPSportsScore(12), RPSportsScore(7)),

        RPSportsMedalScoreData(2, 0, RPSportsScore(10, 1), RPSportsScore(10, 0),
                               RPSportsScore(7, 0), RPSportsScore(5, 0)),
        RPSportsMedalScoreData(2, 1, RPSportsScore(2000), RPSportsScore(5000),
                               RPSportsScore(7500), RPSportsScore(15000)),
        RPSportsMedalScoreData(2, 2, RPSportsScore(800), RPSportsScore(600),
                               RPSportsScore(400), RPSportsScore(200)),

        RPSportsMedalScoreData(3, 0, RPSportsScore(40), RPSportsScore(35),
                               RPSportsScore(26), RPSportsScore(15)),
        RPSportsMedalScoreData(3, 1, RPSportsScore(85), RPSportsScore(80),
                               RPSportsScore(65), RPSportsScore(50)),
        RPSportsMedalScoreData(3, 2, RPSportsScore(70), RPSportsScore(60),
                               RPSportsScore(45), RPSportsScore(30)),
};

s32 RPSportsMedalScoreData::GetMedal(const RPSportsScore& rScore) {
    s32 sport = rScore.mSport.value;
    s32 game = rScore.mGame.value;
    s32 medal = EMedal_Platinum;
    RPSportsScore best;

    for (int i = 0; i < DATA_NUM; i++) {
        RPSportsMedalScoreData& rData = sData[i];
        if (rData.mSport == sport && rData.mGame == game) {
            for (int j = EMedal_Bronze; j <= EMedal_Platinum; j++) {
                if (RPSportsScore::Compare(rScore, rData.GetScore(j),
                                           &best)) {
                    medal = j - 1;
                    break;
                }
            }
        }
    }

    return medal;
}

RPSportsScore RPSportsMedalScoreData::GetScore(int medal) {
    // The home run distance is shown in feet in this region
    if (mSport == 0 && mGame == 0 && medal == EMedal_Platinum) {
        RPSysProjectLocal* pLocal = RPSysProjectLocal::GetInstance();

        if (pLocal != NULL &&
            pLocal->getRegion() == RPSysProjectLocal::ERegion_NTSC_U) {
            RPSportsScore score = mScores[medal];
            score.SetValue(1, 5650);
            return score;
        }
    }

    return mScores[medal];
}
