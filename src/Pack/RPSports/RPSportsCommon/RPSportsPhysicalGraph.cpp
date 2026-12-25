#include <Pack/RPGraphics/RPGrpScreen.h>
#include <Pack/RPKernel/RPSysLayout.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLayoutUtility.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLinerAnimS32.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLinerAnimVEC2.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytPhysicalResult.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPhysicalGraph.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPhysicalMgr.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPhysicalText.h>
#include <Pack/RPUtility/RPUtlRandom.h>

#include <cmath>

#include <egg/gfxe/eggDrawGX.h>
#include <egg/math.h>
#include <nw4r/lyt.h>
#include <nw4r/math.h>

// NOTE: Only the class name is official (from upstream's unit name). The
// other names are guesses.
// MATCH: The functions are written in reverse address order (-inline deferred).

//! Makes a 3D position from a 2D one (RPSportsLytAButton.cpp). The function
//! takes a pointer to xy. The compiler also passes the address of a copy for a
//! structure by value, so both forms make the same call
extern "C" void RPSportsLytAButtonMakeVec3(nw4r::math::VEC2 xy,
                                           nw4r::math::VEC3* pOut, f32 z);

//! Best fitness age, at the top of the age graph
static const int AGE_MIN = 20;
//! Worst fitness age, at the bottom of the age graph
static const int AGE_MAX = 80;
//! Fewest tests that the graph for two or three months keeps as single points
static const int SINGLE_POINT_MIN = 4;

//! Z position of the triangles
static const f32 TRIANGLE_Z = -120.0f;
//! Z position of the lines, also of the outlines of the triangles
static const f32 LINE_Z = -100.0f;

//! Time between two turns of the new point while it moves (frames)
static const int POINT_SWING_FRAME = 30;
//! Time between two turns of the new triangle while it moves (frames)
static const int TRIANGLE_SWING_FRAME = 50;

// Orange marks the new test, or the one of today. Green marks the older ones
static const GXColor sNewLineColor = {255, 150, 100, 255};
static const GXColor sLineColor = {0, 130, 75, 128};
static const GXColor sNewPointColor = {255, 150, 100, 255};
static const GXColor sPointColor = {0, 130, 75, 255};
static const GXColor sNewTriangleColor = {255, 150, 100, 128};
static const GXColor sTriangleColor = {0, 130, 75, 128};

//! Panes at the points of the triangle's background (see ECorner)
static const char* sCornerNames[4] = {"N_tCT_00", "N_tCC_00", "N_tLB_00",
                                      "N_tRB_00"};

//! Panes at the corners of the age graph (see EBound)
static const char* sBoundNames[4] = {"N_lLB_00", "N_lRB_00", "N_lLT_00",
                                     "N_lRT_00"};

//! Distance of a statistic of zero from the center (1 is the corner)
static f32 sMinRate = 0.1f;

/**
 * @brief Multiplies the alpha of a color
 */
// MATCH: The definition is near the end of the file, so that 255.0f comes
// before -120.0f in .sdata2.
static GXColor GetAlphaColor(const GXColor& rColor, u8 alpha);

/**
 * @brief Gets the position of a statistic between the center and a corner
 *
 * @param rate Statistic, from 0 to 1 (the animation goes up to 1.1)
 */
static inline nw4r::math::VEC3 GetStatPos(nw4r::math::VEC3 corner,
                                          nw4r::math::VEC3 center, f32 rate) {
    nw4r::math::VEC3 pos;
    pos.x = sMinRate * (corner.x - center.x) +
            (rate * ((1.0f - sMinRate) * (corner.x - center.x)) + center.x);
    pos.y = sMinRate * (corner.y - center.y) +
            (rate * ((1.0f - sMinRate) * (corner.y - center.y)) + center.y);
    pos.z = TRIANGLE_Z;
    return pos;
}

/**
 * @brief Constructor
 *
 * @param isResult Whether the graph shows the results of a new test
 */
RPSportsPhysicalGraph::RPSportsPhysicalGraph(BOOL isResult) {
    mIsResult = isResult;
    Reset();
}

/**
 * @brief Clears the graph and creates the animations
 * @details Only the constructor calls it.
 */
void RPSportsPhysicalGraph::Reset() {
    for (int i = 0; i < MONTH_MAX; i++) {
        mDayMonths[i].Reset();
        mMergedMonths[i].Reset();
        mUnkMonths[i].Reset();
    }

    mTriangle.Reset();
    mLastTriangle.Reset();

    mMonthScale = EMonthScale_2;
    mpPointTexture = NULL;
    mpScreen = NULL;
    mpText = NULL;
    mMonth = 0;

    if (mIsResult) {
        mIsFinished = FALSE;
    } else {
        mIsFinished = TRUE;
    }

    for (int i = 0; i < STAT_MAX; i++) {
        mpCornerAnms[i] = new RPSportsLinerAnimVEC2(60);
    }
    mpPointAnm = new RPSportsLinerAnimVEC2(60);
    mpAlphaAnm = new RPSportsLinerAnimS32(60);

    mPointList.num = 0;
    for (int i = 0; i < MONTH_MAX * DAY_MAX; i++) {
        mPointList.pPoints[i] = NULL;
    }

    mIsCrash = false;
    mResultAge = AGE_MAX;
    mMonthCounts[0] = 0;
    mMonthCounts[1] = 0;
    mMonthCounts[2] = 0;
}

/**
 * @brief Updates a layout and reads the corners of the graphs from it
 */
void RPSportsPhysicalGraph::SetLayout(RPSysLayout* pLayout) {
    pLayout->calc();

    for (int i = 0; i < ECorner_Max; i++) {
        nw4r::math::VEC2 pos;
        pos = RPSportsLayoutUtility::GetPaneCenter(
            pLayout->findPane(sCornerNames[i]));

        mCorners[i].x = pos.x;
        mCorners[i].y = pos.y;
        mCorners[i].z = TRIANGLE_Z;
    }

    for (int i = 0; i < EBound_Max; i++) {
        mBounds[i] = RPSportsLayoutUtility::GetPaneCenter(
            pLayout->findPane(sBoundNames[i]));
    }
}

/**
 * @brief Hides the backgrounds of the age graph
 */
inline void RPSportsPhysicalGraph::HideMonthPanes() {
    mpMonthPanes[0]->SetVisible(false);
    mpMonthPanes[1]->SetVisible(false);
    mpMonthPanes[2]->SetVisible(false);
}

/**
 * @brief Shows only the background for the current number of months
 */
inline void RPSportsPhysicalGraph::ShowMonthPane() {
    HideMonthPanes();

    switch (mMonthScale) {
    case EMonthScale_1: {
        mpMonthPanes[0]->SetVisible(true);
        break;
    }

    case EMonthScale_2: {
        mpMonthPanes[1]->SetVisible(true);
        break;
    }

    case EMonthScale_3: {
        mpMonthPanes[2]->SetVisible(true);
        break;
    }
    }
}

/**
 * @brief Sets the backgrounds of the age graph
 *
 * @param pPane1 Background for one month
 * @param pPane2 Background for two months
 * @param pPane3 Background for three months
 */
void RPSportsPhysicalGraph::SetMonthPanes(nw4r::lyt::Pane* pPane1,
                                          nw4r::lyt::Pane* pPane2,
                                          nw4r::lyt::Pane* pPane3) {
    mpMonthPanes[0] = pPane1;
    mpMonthPanes[1] = pPane2;
    mpMonthPanes[2] = pPane3;
    ShowMonthPane();
}

/**
 * @brief Shows one more month in the age graph. One month comes after three
 */
void RPSportsPhysicalGraph::ChangeMonthNum() {
    int num = mMonthScale;
    num++;
    num %= 3;
    mMonthScale = num;
    ShowMonthPane();

    if (mpText != NULL) {
        mpText->SetGraphMonths(mMonth, mMonthScale);
    }
}

/**
 * @brief Reads the corners of the graphs again, because the layout moves
 *
 * @param pLayout Layout. Its positions must be up to date
 */
void RPSportsPhysicalGraph::UpdateCorners(RPSysLayout* pLayout) {
    for (int i = 0; i < ECorner_Max; i++) {
        nw4r::math::VEC2 pos;
        pos = RPSportsLayoutUtility::GetPaneCenter(
            pLayout->findPane(sCornerNames[i]));

        mCorners[i].x = pos.x;
        mCorners[i].y = pos.y;
        mCorners[i].z = TRIANGLE_Z;
    }

    for (int i = 0; i < EBound_Max; i++) {
        mBounds[i] = RPSportsLayoutUtility::GetPaneCenter(
            pLayout->findPane(sBoundNames[i]));
    }
}

/**
 * @brief Reads the statistics and the ages
 * @details In the results this also ends the test and starts to save it. The
 * last test must be read before that. LoadGraph then reads the ages, once the
 * save has finished.
 *
 * @param pAvatar Mii of the player for the message board (results only)
 */
void RPSportsPhysicalGraph::Load(const RPSysAvatar* pAvatar) {
    if (!mIsResult) {
        mDate = RPSportsPhysicalMgr::GetToday();
    } else {
        // One result in ten starts with a wrong age
        if (RPUtlRandom::getU32(10) == 9) {
            mIsCrash = true;
        } else if (mIsCrash != true) {
            mIsCrash = false;
        }

        mDate = RPSportsPhysicalMgr::GetBeginLastDate();
    }

    if (!mIsResult) {
        if (!IsEmpty()) {
            mTriangle.isValid = true;
            mTriangle.stats[EStat_Balance] =
                RPSportsPhysicalMgr::GetLastStat(
                    RPSportsPhysicalMgr::EStatType_Balance);
            mTriangle.stats[EStat_Speed] =
                RPSportsPhysicalMgr::GetLastStat(
                    RPSportsPhysicalMgr::EStatType_Speed);
            mTriangle.stats[EStat_Stamina] =
                RPSportsPhysicalMgr::GetLastStat(
                    RPSportsPhysicalMgr::EStatType_Stamina);
        }
    } else {
        mTriangle.isValid = true;
        mTriangle.stats[EStat_Balance] =
            RPSportsPhysicalMgr::GetCurrentStat(
                RPSportsPhysicalMgr::EStatType_Balance);
        mTriangle.stats[EStat_Speed] =
            RPSportsPhysicalMgr::GetCurrentStat(
                RPSportsPhysicalMgr::EStatType_Speed);
        mTriangle.stats[EStat_Stamina] =
            RPSportsPhysicalMgr::GetCurrentStat(
                RPSportsPhysicalMgr::EStatType_Stamina);

        if (!IsEmpty()) {
            mLastTriangle.isValid = true;
            mLastTriangle.stats[EStat_Balance] =
                RPSportsPhysicalMgr::GetLastStat(
                    RPSportsPhysicalMgr::EStatType_Balance);
            mLastTriangle.stats[EStat_Speed] =
                RPSportsPhysicalMgr::GetLastStat(
                    RPSportsPhysicalMgr::EStatType_Speed);
            mLastTriangle.stats[EStat_Stamina] =
                RPSportsPhysicalMgr::GetLastStat(
                    RPSportsPhysicalMgr::EStatType_Stamina);
        }
    }

    if (mIsResult) {
        RPSportsPhysicalMgr::EndAsync(pAvatar);
    }

    LoadGraph();
}

/**
 * @brief Reads the ages of the past months and sets the texts
 * @details The results screen calls it until the save has finished, because the
 * new test must be in the save data.
 *
 * @return Whether the graph is ready
 */
BOOL RPSportsPhysicalGraph::LoadGraph() {
    if (mIsResult && !RPSportsPhysicalMgr::IsSaveFinish()) {
        return FALSE;
    }

    if (mIsResult) {
        mDate = RPSportsPhysicalMgr::GetEndLastDate();
    }

    if (mIsResult) {
        mResultAge = CalcResultAge();

        if (mIsCrash) {
            mpText->SetResultAge(mResultAge, mSpAge);
        } else {
            // The second age stays above the screen
            mpText->SetResultAge(mSpAge, 10);
        }
    }

    mIsNewDate = RPSportsPhysicalMgr::IsNewDate(mDate) != 0;
    mTime = RPSportsPhysicalMgr::GetCalendarTime(mDate);
    mMonth = mTime.month;
    mpText->SetGraphMonths(mTime.month, mMonthScale);

    wchar_t date[100];
    RPSportsPhysicalMgr::FormatDate(mTime.year, mTime.month + 1, mTime.mday,
                                    date, LENGTHOF(date), 4);
    mpText->SetDate(date);
    mpText->SetWeek(mTime.wday);

    LoadMonths();

    if (!mIsResult) {
        UpdateSpAge();
    }

    if (mIsResult) {
        mpText->SetButtonText();
        mpText->SetResultTitle();
    }

    return TRUE;
}

/**
 * @brief Tests whether there are no tests in the last three months
 */
BOOL RPSportsPhysicalGraph::IsEmpty() {
    int num = 0;
    RPSportsPhysicalMgr::MonthResult result;

    RPSportsPhysicalMgr::GetMonthResult(mDate, 0, &result);
    num += result.num;
    RPSportsPhysicalMgr::GetMonthResult(mDate, 1, &result);
    num += result.num;
    RPSportsPhysicalMgr::GetMonthResult(mDate, 2, &result);
    num += result.num;

    return num == 0;
}

/**
 * @brief Reads the ages of the current month and the two months before
 */
void RPSportsPhysicalGraph::LoadMonths() {
    for (int i = 0; i < MONTH_MAX; i++) {
        Month& rMonth = mDayMonths[i];

        RPSportsPhysicalMgr::MonthResult result;
        RPSportsPhysicalMgr::GetMonthResult(mDate, static_cast<u8>(i), &result);
        // The result is not used
        RPSportsPhysicalMgr::GetMonthDays(
            mTime.year, (mTime.month + (12 - i)) % 12u + 1);
        mMonthCounts[i] = result.num;

        for (int j = 0; j < result.num; j++) {
            int mday =
                RPSportsPhysicalMgr::GetCalendarTime(result.entries[j].date)
                    .mday;

            rMonth.isValid = true;
            rMonth.num = RPSportsPhysicalMgr::GetMonthDays(
                mTime.year, (mTime.month + (12 - i)) % 12u + 1);
            rMonth.points[mday - 1].isValid = true;
            rMonth.points[mday - 1].age =
                RPSportsPhysicalMgr::CalcAge(result.entries[j].sum);
        }
    }

    MergeMonths();
}

/**
 * @brief Makes the months with fewer points, for the graph of two or three
 * months
 * @details The newest tests stay as they are: as many as the current month has,
 * but at least SINGLE_POINT_MIN. Before them, each pair of days becomes one
 * point on the older day. When both days have a test, the point gets one of the
 * two ages: the higher one if their average is above the next newer point,
 * otherwise the lower one. This keeps the peaks of the graph.
 *
 * @bug Tests of the two months before the current one can be missing. The first
 * step does not count a test that is only on the older day of a pair, so it can
 * join the pairs later than the second step expects. The tests in between are
 * on neither side. For example, with a test on every day until May 31, April 28
 * and 29 are missing. The graph opens with two months, so a player can see this
 * from the fifth test on.
 *
 * The first step also counts a test on day 1 twice in a month with an even
 * number of days. A test of an older month can then get two points, on its own
 * day and on the day before.
 */
void RPSportsPhysicalGraph::MergeMonths() {
    Month* pDst;
    Month* pSrc;
    int max;
    int num = 0;
    int last = 0;

    // Number of tests that stay as they are
    max = mMonthCounts[0];
    if (max != 0) {
        if (max < SINGLE_POINT_MIN) {
            max = SINGLE_POINT_MIN;
        }
    } else {
        max = SINGLE_POINT_MIN;
    }

    pSrc = mDayMonths;
    pDst = mMergedMonths;

    // Go back from the newest day in pairs. Join them after max tests
    for (int i = 0; i < MONTH_MAX; i++) {
        Month& rSrc = pSrc[i];
        Month& rDst = pDst[i];

        rDst.isValid = true;
        rDst.num = rSrc.num;

        for (int j = rSrc.num; j >= 0; j -= 2) {
            int prev = j - 1;
            if (prev < 0) {
                prev = 0;
            }

            bool valid = rSrc.points[j].isValid;
            int age = rSrc.points[j].age;
            bool prevValid = rSrc.points[prev].isValid;
            int prevAge = rSrc.points[prev].age;

            // Both days have a test
            if (valid == true && prevValid == true) {
                int average = (age + prevAge) / 2;

                if (num >= max) {
                    rDst.points[j].isValid = false;
                    rDst.points[prev].isValid = true;

                    int merged;
                    if (last < average) {
                        if (age < prevAge) {
                            merged = prevAge;
                        } else {
                            merged = age;
                        }
                    } else {
                        if (age < prevAge) {
                            merged = age;
                        } else {
                            merged = prevAge;
                        }
                    }
                    rDst.points[prev].age = merged;
                }

                num += 2;
                // Still 0 for a pair that is not joined
                last = rDst.points[prev].age;
            } else if (valid == true && !prevValid) {
                if (num >= max) {
                    rDst.points[j].isValid = false;
                    rDst.points[prev].isValid = true;
                }

                // MATCH: The zero store does nothing, but the instruction order
                // needs it.
                rDst.points[prev].age = 0;
                rDst.points[prev].age = age;
                last = age;
                num++;
            } else if (!valid && prevValid == true) {
                rDst.points[j].isValid = false;
                rDst.points[prev].isValid = true;
                rDst.points[prev].age = prevAge;
                last = prevAge;
            } else {
                rDst.points[j].isValid = false;
                rDst.points[prev].isValid = false;
            }
        }
    }

    // Copy the newest max tests as they are
    num = 0;
    int limit = max;
    int nextMax = max + 1;
    for (int i = 0; i < MONTH_MAX; i++) {
        Month& rSrc = pSrc[i];
        Month& rDst = pDst[i];

        rDst.isValid = true;

        for (int j = rSrc.num; j >= 0; j--) {
            if (num >= limit) {
                break;
            }

            if (rSrc.points[j].isValid == true) {
                rDst.points[j].isValid = true;
                rDst.points[j].age = rSrc.points[j].age;
                num++;

                // Do not split a pair: copy its older day too
                int odd = (rSrc.num - j) % 2;
                if (num == limit && odd == 0 && j - 1 >= 0 &&
                    rSrc.points[j - 1].isValid == true) {
                    limit = nextMax;
                }
            }
        }

        if (num >= max) {
            break;
        }
    }
}

/**
 * @brief Sets the position of a day in the age graph
 *
 * @param pPos Position
 * @param i Day, from 0
 * @param num Days in the month
 * @param age Fitness age
 * @param min Left side of the month
 * @param width Width of the month
 * @param base Top of the graph (only y is used)
 * @param height Height of the graph
 * @param ages Number of years from the top to the bottom
 */
static inline void SetPos(nw4r::math::VEC2* pPos, int i, int num, int age,
                          const f32& min, f32 width,
                          const nw4r::math::VEC2& base, f32 height, f32 ages) {
    pPos->x = min + width * (static_cast<f32>(i) / num);
    pPos->y = base.y + -height * (age - AGE_MIN) / ages;
}

/**
 * @brief Updates the positions of the points of one month
 *
 * @param pMonth Month
 * @param range Part of the graph that the month fills (see ERange)
 */
void RPSportsPhysicalGraph::CalcMonth(Month* pMonth, int range) {
    if (pMonth->isValid) {
        f32 min;
        f32 max;
        GetRange(range, &min, &max);
        nw4r::math::VEC2 base;
        base = mBounds[EBound_LT];
        base.x = min;
        f32 ages = 60.0f; // AGE_MAX - AGE_MIN
        f32 width = std::fabs(max - min);
        f32 height = std::fabs(mBounds[EBound_RB].y - mBounds[EBound_LT].y);
        for (int i = 0; i < pMonth->num; i++) {
            if (pMonth->points[i].isValid == true) {
                s32 age = pMonth->points[i].age;
                SetPos(&pMonth->points[i].pos, i, pMonth->num, age, min, width,
                       base, height, ages);
            }
        }
    }
}

/**
 * @brief Updates the fitness age of the shown test and its text
 */
void RPSportsPhysicalGraph::UpdateSpAge() {
    mSpAge = AGE_MAX;

    if (mTriangle.isValid == true) {
        mSpAge = RPSportsPhysicalMgr::CalcAge(
            mTriangle.stats[EStat_Balance] + mTriangle.stats[EStat_Speed] +
            mTriangle.stats[EStat_Stamina]);
    }

    mpText->SetSpAge(mSpAge);
}

/**
 * @brief Gets the left and right side of a part of the age graph
 *
 * @param range Part (see ERange)
 * @param[out] pMin Left side
 * @param[out] pMax Right side
 */
void RPSportsPhysicalGraph::GetRange(int range, f32* pMin, f32* pMax) {
    f32 left = mBounds[EBound_LT].x;
    f32 width = std::fabs(mBounds[EBound_RT].x - left);

    // Left side, a third, the middle, two thirds, right side
    f32 x[5];
    x[0] = left;
    x[1] = left + width / 3.0f;
    x[2] = left + width / 2.0f;
    x[3] = left + 2.0f * width / 3.0f;
    x[4] = left + width;

    switch (range) {
    case ERange_LeftThird: {
        *pMin = x[0];
        *pMax = x[1];
        break;
    }

    case ERange_MiddleThird: {
        *pMin = x[1];
        *pMax = x[3];
        break;
    }

    case ERange_RightThird: {
        *pMin = x[3];
        *pMax = x[4];
        break;
    }

    case ERange_LeftHalf: {
        *pMin = x[0];
        *pMax = x[2];
        break;
    }

    case ERange_RightHalf: {
        *pMin = x[2];
        *pMax = x[4];
        break;
    }

    case ERange_All: {
        *pMin = x[0];
        *pMax = x[4];
        break;
    }
    }
}

/**
 * @brief Updates the corners of a triangle from its statistics
 */
inline void RPSportsPhysicalGraph::CalcTriangle(Triangle* pTriangle) {
    f32 top = pTriangle->stats[EStat_Balance] / 1000.0f;
    f32 right = pTriangle->stats[EStat_Stamina] / 1000.0f;
    f32 left = pTriangle->stats[EStat_Speed] / 1000.0f;

    pTriangle->points[EStat_Balance] =
        GetStatPos(mCorners[ECorner_Top], mCorners[ECorner_Center], top);
    pTriangle->points[EStat_Stamina] =
        GetStatPos(mCorners[ECorner_Right], mCorners[ECorner_Center], right);
    pTriangle->points[EStat_Speed] =
        GetStatPos(mCorners[ECorner_Left], mCorners[ECorner_Center], left);
}

/**
 * @brief Updates the positions of the shown points, the triangles and the
 * animations
 */
void RPSportsPhysicalGraph::Calc() {
    if (mMonthScale == EMonthScale_1) {
        CalcMonth(&mDayMonths[0], ERange_All);
    } else if (mMonthScale == EMonthScale_2) {
        CalcMonth(&mMergedMonths[0], ERange_RightHalf);
        CalcMonth(&mMergedMonths[1], ERange_LeftHalf);
    } else {
        CalcMonth(&mMergedMonths[0], ERange_RightThird);
        CalcMonth(&mMergedMonths[1], ERange_MiddleThird);
        CalcMonth(&mMergedMonths[2], ERange_LeftThird);
    }

    CalcTriangle(&mTriangle);
    CalcTriangle(&mLastTriangle);

    mpPointAnm->Calc();
    mpAlphaAnm->Calc();
    for (int i = 0; i < STAT_MAX; i++) {
        mpCornerAnms[i]->Calc();
    }
}

/**
 * @brief Tests whether the test of today is finished (menu only)
 */
inline BOOL RPSportsPhysicalGraph::IsFinishedToday() const {
    if (!mIsNewDate && RPSportsPhysicalMgr::GetBeginLastDate() == 0) {
        return TRUE;
    }

    return FALSE;
}

/**
 * @brief Draws the area of the shown test's triangle
 */
inline void RPSportsPhysicalGraph::FillTriangle(u8 alpha) {
    EGG::DrawGX::BeginDrawPolygon(EGG::DrawGX::COLORCHAN_LIGHT);

    nw4r::math::VEC3 top = mTriangle.points[EStat_Balance];
    nw4r::math::VEC3 right = mTriangle.points[EStat_Stamina];
    nw4r::math::VEC3 left = mTriangle.points[EStat_Speed];

    GXColor color;
    if (!mIsResult && !IsFinishedToday()) {
        color = GetAlphaColor(sTriangleColor, alpha);
    } else {
        color = GetAlphaColor(sNewTriangleColor, alpha);
    }

    EGG::DrawGX::DrawPolygon(top, right, left, color);
}

/**
 * @brief Draws the lines of the age graph and the triangles
 * @details The results show the outline of the last test under the new
 * triangle.
 */
void RPSportsPhysicalGraph::Draw3D(u8 alpha) {
    DrawLines(alpha);

    if (mIsResult && mLastTriangle.isValid == true) {
        DrawTriangle(mLastTriangle, sTriangleColor, alpha);
    }

    if (mIsResult) {
        if (mIsFinished != TRUE) {
            DrawTriangleAnm(alpha);
        } else {
            FillTriangle(alpha);
            DrawTriangle(mTriangle, sNewTriangleColor, alpha);
        }
    } else if (mTriangle.isValid == true) {
        FillTriangle(alpha);

        if (IsFinishedToday()) {
            DrawTriangle(mTriangle, sNewTriangleColor, alpha);
        } else {
            DrawTriangle(mTriangle, sTriangleColor, alpha);
        }
    }
}

/**
 * @brief Draws the lines of the age graph, from the newest test to the oldest
 * @details The line to the new test appears when the animations have finished.
 */
void RPSportsPhysicalGraph::DrawLines(u8 alpha) {
    SetupPoints(mMonthScale);

    PointList& rList = mPointList;
    int num = 0;
    int prev = 0;
    int count = rList.num;

    for (int i = count - 1; i >= 0; i--) {
        if (rList.pPoints[i]->isValid == true) {
            // Line to the newest test
            if (num == 1) {
                GXColor color;
                if (mIsResult || IsFinishedToday()) {
                    color = GetAlphaColor(sNewLineColor, alpha);
                } else {
                    color = GetAlphaColor(sLineColor, alpha);
                }

                if (mIsFinished) {
                    DrawLine(rList.pPoints[i]->pos,
                             rList.pPoints[prev]->pos, color, 16.0f, 0.0f,
                             0.0f);
                }
            } else if (num > 1) {
                if (rList.pPoints[prev]->isValid == true) {
                    DrawLine(rList.pPoints[i]->pos,
                             rList.pPoints[prev]->pos,
                             GetAlphaColor(sLineColor, alpha), 16.0f, 0.0f,
                             0.0f);
                }
            }

            prev = i;
            num++;
        }
    }
}

/**
 * @brief Draws the points of the age graph, from the newest test to the oldest
 * @details The new test, or the one of today, has a larger point. DrawPointAnm
 * draws it until the animations have finished.
 */
void RPSportsPhysicalGraph::DrawPoints(u8 alpha) {
    SetupPoints(mMonthScale);

    int count = mPointList.num;
    PointList& rList = mPointList;
    int num = 0;
    mpScreen->BeginDrawQuadTexture(false);

    for (int i = count - 1; i >= 0; i--) {
        if (rList.pPoints[i]->isValid == true) {
            if (num == 0) {
                GXColor color;
                int size;
                if (mIsResult || IsFinishedToday()) {
                    size = 5;
                    color = GetAlphaColor(sNewPointColor, alpha);
                } else {
                    size = 3;
                    color = GetAlphaColor(sPointColor, alpha);
                }

                if (mIsFinished) {
                    mpScreen->DrawQuadTexture(
                        rList.pPoints[i]->pos.x - size,
                        size + rList.pPoints[i]->pos.y,
                        size + rList.pPoints[i]->pos.x,
                        rList.pPoints[i]->pos.y - size,
                        static_cast<EGG::ResTIMG*>(mpPointTexture), color);
                }
            } else {
                GXColor color = GetAlphaColor(sPointColor, alpha);

                mpScreen->DrawQuadTexture(
                    rList.pPoints[i]->pos.x - 3.0f,
                    3.0f + rList.pPoints[i]->pos.y,
                    3.0f + rList.pPoints[i]->pos.x,
                    rList.pPoints[i]->pos.y - 3.0f,
                    static_cast<EGG::ResTIMG*>(mpPointTexture), color);
            }

            num++;
        }
    }
}

/**
 * @brief Makes the list of the days in the shown months, from the oldest to the
 * newest
 * @details Days without a point are in the list too.
 *
 * @param scale Number of months minus one (see EMonthScale)
 */
void RPSportsPhysicalGraph::SetupPoints(int scale) {
    Month* pMonth3;
    Month* pMonth2;
    Month* pMonth1;
    int num = 0;
    int idx = 0;

    // Only the graph for one month shows every test
    switch (scale) {
    case EMonthScale_2:
    case EMonthScale_3: {
        pMonth3 = &mMergedMonths[2];
        pMonth2 = &mMergedMonths[1];
        pMonth1 = &mMergedMonths[0];
        break;
    }

    case EMonthScale_1: {
        pMonth3 = &mDayMonths[2];
        pMonth2 = &mDayMonths[1];
        pMonth1 = &mDayMonths[0];
        break;
    }
    }

    // Add the oldest month first
    switch (scale) {
    case EMonthScale_3: {
        if (pMonth3->isValid == true) {
            num += pMonth3->num;
            int count = pMonth3->num;
            for (int i = 0; i < count; i++) {
                mPointList.pPoints[idx] = &pMonth3->points[i];
                idx++;
            }
        }
        // FALLTHROUGH
    }

    case EMonthScale_2: {
        if (pMonth2->isValid == true) {
            num += pMonth2->num;
            int count = pMonth2->num;
            for (int i = 0; i < count; i++) {
                mPointList.pPoints[idx] = &pMonth2->points[i];
                idx++;
            }
        }
        // FALLTHROUGH
    }

    case EMonthScale_1: {
        if (pMonth1->isValid == true) {
            num += pMonth1->num;
            int count = pMonth1->num;
            for (int i = 0; i < count; i++) {
                mPointList.pPoints[idx] = &pMonth1->points[i];
                idx++;
            }
        }
        break;
    }
    }

    mPointList.num = num;
}

/**
 * @brief Draws the outline of a triangle
 */
void RPSportsPhysicalGraph::DrawTriangle(Triangle& rTriangle,
                                         GXColor color, u8 alpha) {
    nw4r::math::VEC2 top;
    top.x = rTriangle.points[EStat_Balance].x;
    top.y = rTriangle.points[EStat_Balance].y;
    nw4r::math::VEC2 right;
    right.x = rTriangle.points[EStat_Stamina].x;
    right.y = rTriangle.points[EStat_Stamina].y;
    nw4r::math::VEC2 left;
    left.x = rTriangle.points[EStat_Speed].x;
    left.y = rTriangle.points[EStat_Speed].y;

    GXColor lineColor = GetAlphaColor(color, alpha);

    DrawLine(top, right, lineColor, 16.0f, 0.0f, 0.0f);
    DrawLine(right, left, lineColor, 16.0f, 0.0f, 0.0f);
    DrawLine(left, top, lineColor, 16.0f, 0.0f, 0.0f);
}

/**
 * @brief Gets the change of the line width, for thinner lines with more months
 */
inline int RPSportsPhysicalGraph::GetLineOffset() const {
    return mMonthScale == EMonthScale_3
               ? -4
               : (mMonthScale == EMonthScale_2 ? -2 : 0);
}

/**
 * @brief Draws a line with soft edges
 * @details Draws the line four times with a third of the alpha: moved to the
 * left, to the right, down and up by one unit.
 *
 * @param rStart Start
 * @param rEnd End
 * @param color Color
 * @param width Width for one month, in sixths of a pixel
 * @param offsetX Horizontal offset (always 0)
 * @param offsetY Vertical offset (always 0)
 */
void RPSportsPhysicalGraph::DrawLine(const nw4r::math::VEC2& rStart,
                                     const nw4r::math::VEC2& rEnd,
                                     GXColor color, f32 width, f32 offsetX,
                                     f32 offsetY) {
    EGG::DrawGX::BeginDrawLine(EGG::DrawGX::COLORCHAN_COLOR,
                               EGG::DrawGX::ZMODE_ALWAYS);

    f32 step = 2.0f;
    GXColor lineColor = color;
    nw4r::math::VEC3 points[2];

    for (int i = 0; i < 2; i++) {
        points[0].x = rStart.x + offsetX - 0.5f * step + i * step;
        points[0].y = rStart.y + offsetY;
        points[0].z = LINE_Z;
        points[1].x = rEnd.x + offsetX - 0.5f * step + i * step;
        points[1].y = rEnd.y + offsetY;
        points[1].z = LINE_Z;

        lineColor.a = color.a / 3;
        EGG::DrawGX::DrawLine(points, 2, lineColor,
                              static_cast<u8>(width + GetLineOffset()));
    }

    for (int i = 0; i < 2; i++) {
        points[0].x = rStart.x + offsetX;
        points[0].y = rStart.y + offsetY - 0.5f * step + i * step;
        points[0].z = LINE_Z;
        points[1].x = rEnd.x + offsetX;
        points[1].y = rEnd.y + offsetY - 0.5f * step + i * step;
        points[1].z = LINE_Z;

        lineColor.a = color.a / 3;
        EGG::DrawGX::DrawLine(points, 2, lineColor,
                              static_cast<u8>(width + GetLineOffset()));
    }
}

/**
 * @brief Starts the animations of the new point and the new triangle
 */
void RPSportsPhysicalGraph::StartAnm() {
    Calc();

    mNewPoint = -1;
    mLastPoint = -1;
    mLastMonth = -1;

    // Find the days of the two newest tests
    int num = 0;
    for (int i = 0; i < MONTH_MAX; i++) {
        Month& rMonth = mDayMonths[i];

        for (int j = rMonth.num - 1; j >= 0; j--) {
            if (rMonth.points[j].isValid == true) {
                if (num == 0 && mNewPoint == -1) {
                    mNewPoint = j;
                } else if (num == 1 && mLastPoint == -1) {
                    mLastPoint = j;
                    break;
                }
                num++;
            }
        }

        if (mLastPoint != -1) {
            mLastMonth = i;
            break;
        }
    }

    StartPointAnm();
    StartTriangleAnm();
}

/**
 * @brief Starts the animation of the new point
 * @details The point moves up and down on its day, around the age of the last
 * test, and then goes to the new age.
 */
void RPSportsPhysicalGraph::StartPointAnm() {
    nw4r::math::VEC2 start;
    Month* pMonth = mMergedMonths;

    // Height of the last test, or the bottom of the graph without one. Calc has
    // not set the position of a test two months ago, so its y is still 0
    if (mLastPoint == -1) {
        start.x = mBounds[EBound_RB].x;
        start.y = mBounds[EBound_RB].y;
    } else {
        Point& rLast = mMergedMonths[mLastMonth].points[mLastPoint];
        start.x = rLast.pos.x;
        start.y = rLast.pos.y;
    }

    nw4r::math::VEC2 end;
    end = pMonth->points[mNewPoint].pos;

    // Turning points: a tenth of the height around the start, in the graph
    nw4r::math::VEC2 up;
    nw4r::math::VEC2 down;
    start.x = mNewPoint != -1 ? pMonth->points[mNewPoint].pos.x
                              : mBounds[EBound_RB].x;
    up.x = down.x = start.x;
    f32 range = (mBounds[EBound_RT].y - mBounds[EBound_RB].y) / 10.0f;
    up.y = start.y + range;
    down.y = start.y - range;

    if (up.y >= mBounds[EBound_RT].y) {
        up.y = mBounds[EBound_RT].y;
        down.y = mBounds[EBound_RT].y - 2.0f * range;
    } else if (down.y <= mBounds[EBound_RB].y) {
        down.y = mBounds[EBound_RB].y;
        up.y = mBounds[EBound_RB].y + 2.0f * range;
    }

    int frame = RPSportsLytPhysicalResult::GetMeasureFrame(mIsCrash);
    int rest = (frame - POINT_SWING_FRAME) % POINT_SWING_FRAME;

    // Move up and down
    mpPointAnm->AddKey(0, start);
    for (int i = 0; i < (frame - 15) / POINT_SWING_FRAME; i++) {
        if (i % 2 == 0) {
            mpPointAnm->AddKey(15 + i * POINT_SWING_FRAME, up);
        } else {
            mpPointAnm->AddKey(15 + i * POINT_SWING_FRAME, down);
        }
    }

    // Go to the new age. This first key is on the frame of the last one above,
    // so the point jumps back to the start height
    nw4r::math::VEC2 last;
    last.x = end.x;
    last.y = start.y;
    mpPointAnm->AddKey(frame - rest - 15, last);
    mpPointAnm->AddKey(frame, end);
    mpPointAnm->Play();
}

/**
 * @brief Starts the animation of the new triangle
 * @details The triangle grows and shrinks around the last test, and then goes
 * to the new result.
 */
void RPSportsPhysicalGraph::StartTriangleAnm() {
    Triangle base;
    if (mLastTriangle.isValid == true) {
        base = mLastTriangle;
    } else {
        // Half of each statistic. The keys only use stats
        base.points[EStat_Balance] =
            (mCorners[ECorner_Top] + mCorners[ECorner_Center]) / 2.0f;
        base.points[EStat_Speed] =
            (mCorners[ECorner_Left] + mCorners[ECorner_Center]) / 2.0f;
        base.points[EStat_Stamina] =
            (mCorners[ECorner_Right] + mCorners[ECorner_Center]) / 2.0f;
        base.stats[EStat_Balance] = 500;
        base.stats[EStat_Speed] = 500;
        base.stats[EStat_Stamina] = 500;
    }

    int frame = RPSportsLytPhysicalResult::GetMeasureFrame(mIsCrash);
    int rest = (frame - 25) % TRIANGLE_SWING_FRAME;

    AddTriangleKey(0, 0, base);
    for (int i = 0; i < (frame - 25) / TRIANGLE_SWING_FRAME; i++) {
        if (i % 2 == 0) {
            AddTriangleKey(25 + i * TRIANGLE_SWING_FRAME, 200, base);
            mpAlphaAnm->AddKey(25 + i * TRIANGLE_SWING_FRAME, 255);
        } else {
            AddTriangleKey(25 + i * TRIANGLE_SWING_FRAME, -300, base);
            mpAlphaAnm->AddKey(25 + i * TRIANGLE_SWING_FRAME, 100);
        }
    }

    // Grow to the new result
    AddTriangleKey(frame - rest, -500, mTriangle);
    AddTriangleKey(frame, 0, mTriangle);
    mpAlphaAnm->AddKey(frame - rest, 100);
    mpAlphaAnm->AddKey(frame, 255);

    for (int i = 0; i < STAT_MAX; i++) {
        mpCornerAnms[i]->Play();
    }
    mpAlphaAnm->Play();
}

/**
 * @brief Adds a key to the animations of the triangle's corners
 *
 * @param frame Frame of the key
 * @param offset Number to add to each statistic. The sum stays from 0 to 1100
 * @param triangle Triangle with the statistics
 */
void RPSportsPhysicalGraph::AddTriangleKey(s32 frame, int offset,
                                           Triangle triangle) {
    Triangle key;

    for (int i = 0; i < STAT_MAX; i++) {
        if (offset + triangle.stats[i] < 0) {
            key.stats[i] = 0;
        } else if (offset + triangle.stats[i] > 1100) {
            key.stats[i] = 1100;
        } else {
            key.stats[i] = offset + triangle.stats[i];
        }
    }

    CalcTriangle(&key);

    for (int i = 0; i < STAT_MAX; i++) {
        nw4r::math::VEC2 pos;
        pos.x = key.points[i].x;
        pos.y = key.points[i].y;
        mpCornerAnms[i]->AddKey(frame, pos);
    }
}

/**
 * @brief Draws the moving point of the new test, until SetFinished
 */
void RPSportsPhysicalGraph::DrawPointAnm(u8 alpha) {
    if (!mpPointAnm->IsPlaying() || !mIsResult || mIsFinished == TRUE) {
        return;
    }

    GXColor color = GetAlphaColor(sNewPointColor, alpha);
    nw4r::math::VEC2 pos = mpPointAnm->GetValue();

    mpScreen->BeginDrawQuadTexture(false);
    mpScreen->DrawQuadTexture(pos.x - 5.0f, 5.0f + pos.y, 5.0f + pos.x,
                              pos.y - 5.0f,
                              static_cast<EGG::ResTIMG*>(mpPointTexture),
                              color);
}

/**
 * @brief Draws the moving triangle of the new test
 *
 * @param alpha Alpha of the outline. The area does not use it
 */
void RPSportsPhysicalGraph::DrawTriangleAnm(u8 alpha) {
    if (mpCornerAnms[0]->IsPlaying()) {
        EGG::DrawGX::BeginDrawPolygon(EGG::DrawGX::COLORCHAN_LIGHT);

        nw4r::math::VEC3 points[STAT_MAX];
        for (int i = 0; i < STAT_MAX; i++) {
            nw4r::math::VEC2 pos = mpCornerAnms[i]->GetValue();
            RPSportsLytAButtonMakeVec3(pos, &points[i], TRIANGLE_Z);
        }

        // Before the first key of the alpha, its value is above 255
        GXColor color = sNewTriangleColor;
        color.a = color.a * (mpAlphaAnm->GetValue() / 255.0f);
        EGG::DrawGX::DrawPolygon(points[EStat_Balance], points[EStat_Stamina],
                                 points[EStat_Speed], color);

        Triangle triangle;
        for (int i = 0; i < STAT_MAX; i++) {
            triangle.points[i].x = points[i].x;
            triangle.points[i].y = points[i].y;
            triangle.points[i].z = points[i].z;
        }
        DrawTriangle(triangle, color, alpha);
    }
}

static GXColor GetAlphaColor(const GXColor& rColor, u8 alpha) {
    f32 rate = alpha / 255.0f;
    GXColor color = rColor;
    color.a = color.a * rate;
    return color;
}

/**
 * @brief Tests whether no test was started or finished on the date of the graph
 */
bool RPSportsPhysicalGraph::IsNewDate() {
    return mIsNewDate;
}

/**
 * @brief Chooses the wrong age for the crash, and updates the real one
 * @details The wrong age is 11 to 15 years lower or 10 to 14 years higher than
 * the real one, but always from AGE_MIN to AGE_MAX. If that would give the real
 * age, it is 10 to 14 years away from the limit instead.
 *
 * @return Wrong age
 */
int RPSportsPhysicalGraph::CalcResultAge() {
    int rand = RPUtlRandom::getU32(10);

    mSpAge = RPSportsPhysicalMgr::CalcAge(
        mTriangle.stats[EStat_Balance] + mTriangle.stats[EStat_Speed] +
        mTriangle.stats[EStat_Stamina]);

    int base = mSpAge + rand;
    int age = base + 5;
    if (rand - 5 < 0) {
        age = base - 15;
    }

    if (age < AGE_MIN) {
        age = AGE_MIN;
        if (GetSpAge() == AGE_MIN) {
            age = age + RPUtlRandom::getU32(5) + 10;
        }
    } else if (age > AGE_MAX) {
        age = AGE_MAX;
        if (GetSpAge() == AGE_MAX) {
            age = age - RPUtlRandom::getU32(5) - 10;
        }
    }

    return age;
}
