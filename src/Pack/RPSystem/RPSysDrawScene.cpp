#include <Pack/RPSystem.h>

#include <egg/math.h>

#include <cstring>

// NOTE: No official symbols exist for this translation unit. Its string pool
// and float constants are separate from RPSysLoadScene's, so drawTimeStamp
// lives here rather than in RPSysLoadScene.cpp.

/**
 * @brief Displays the build time of the game at the bottom of the screen
 * @details The file has the form "yyyy/mm/dd \r\nhh:mm". The text on the screen
 * is "mm dd yyyy hh:mm".
 *
 * @param color Text color
 */
void RPSysScene::drawTimeStamp(nw4r::ut::Color color) {
    enum {
        YEARSIZE = sizeof("yyyy") - 1,
        MONTHSIZE = sizeof("mm") - 1,
        DAYSIZE = sizeof("dd") - 1,
        TIMESIZE = sizeof("hh:mm") - 1,
        BUFSIZE = 8
    };

    RP_GET_INSTANCE(RPSysTextWriter)->Begin();
    {
        RP_GET_INSTANCE(RPSysTextWriter)->SetDrawFlag(0);
        RP_GET_INSTANCE(RPSysTextWriter)->SetScale(0.65f, 0.65f);
        RP_GET_INSTANCE(RPSysTextWriter)->SetTextColor(color);

        const char* pTimeStamp =
            RP_GET_INSTANCE(RPSysSystem)->getTimeStampString();

        char year[BUFSIZE];
        std::strncpy(   //
            year,       //
            pTimeStamp, //
            YEARSIZE);

        char month[BUFSIZE];
        std::strncpy(                            //
            month,                               //
            pTimeStamp + YEARSIZE + sizeof('/'), //
            MONTHSIZE);

        char day[BUFSIZE];
        std::strncpy(                                                      //
            day,                                                           //
            pTimeStamp + YEARSIZE + sizeof('/') + MONTHSIZE + sizeof('/'), //
            DAYSIZE);

        char time[BUFSIZE];
        std::strncpy( //
            time,     //
            pTimeStamp + YEARSIZE + sizeof('/') + MONTHSIZE + sizeof('/') +
                DAYSIZE + sizeof(" \r\n") - 1,
            TIMESIZE);

        year[YEARSIZE] = 0;
        month[MONTHSIZE] = 0;
        day[DAYSIZE] = 0;
        time[TIMESIZE] = 0;

        RP_GET_INSTANCE(RPSysTextWriter)
            ->PrintfZeroCenter(-0.95f, -0.90f, "%s %s %s %s", //
                               month, day, year, time);
    }
    RP_GET_INSTANCE(RPSysTextWriter)->End();
}

// NOTE: No official symbols exist for this translation unit. Nothing in the
// game reads this array, so its user was likely stripped, and the name is
// only its address.

EGG::Vector3f lbl_804A3DB0[4];
