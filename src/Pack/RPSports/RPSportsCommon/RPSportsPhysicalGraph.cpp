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
// other names are guesses. MWCC emits this file's functions in reverse source
// order, so the definitions run from the highest address down.

// Makes a 3D position from a 2D one (RPSportsLayoutUtility.cpp)
extern "C" void fn_801D0164(nw4r::math::VEC2 xy, nw4r::math::VEC3* pOut,
                            f32 z);

static const GXColor sNewLineColor = {255, 150, 100, 255};
static const GXColor sLineColor = {0, 130, 75, 128};
static const GXColor sNewPointColor = {255, 150, 100, 255};
static const GXColor sPointColor = {0, 130, 75, 255};
static const GXColor sNewTriangleColor = {255, 150, 100, 128};
static const GXColor sTriangleColor = {0, 130, 75, 128};

//! Panes at the corners of the triangle
static const char* sCornerNames[4] = {"N_tCT_00", "N_tCC_00", "N_tLB_00",
                                      "N_tRB_00"};

//! Panes at the corners of the age graph
static const char* sBoundNames[4] = {"N_lLB_00", "N_lRB_00", "N_lLT_00",
                                     "N_lRT_00"};

//! Size of the triangle when a statistic is zero
static f32 sMinRate = 0.1f;

/**
 * @brief Multiplies the alpha of a color
 */
// Defined near the end of the file: that puts 255.0f before -120.0f in .sdata2.
static GXColor GetAlphaColor(const GXColor& rColor, u8 alpha);

/**
 * @brief Gets the position of a statistic between the center and a corner
 */
static inline nw4r::math::VEC3 GetStatPos(nw4r::math::VEC3 corner,
                                          nw4r::math::VEC3 center, f32 rate) {
    nw4r::math::VEC3 pos;
    pos.x = sMinRate * (corner.x - center.x) +
            (rate * ((1.0f - sMinRate) * (corner.x - center.x)) + center.x);
    pos.y = sMinRate * (corner.y - center.y) +
            (rate * ((1.0f - sMinRate) * (corner.y - center.y)) + center.y);
    pos.z = -120.0f;
    return pos;
}

RPSportsPhysicalGraph::RPSportsPhysicalGraph(BOOL isResult) {
    mIsResult = isResult;
    Reset();
}

void RPSportsPhysicalGraph::Reset() {
    for (int i = 0; i < MONTH_MAX; i++) {
        mDayMonths[i].Reset();
        mMergedMonths[i].Reset();
        mUnkMonths[i].Reset();
    }

    mTriangle.Reset();
    mLastTriangle.Reset();

    mMonthNum = 1;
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
    mResultAge = 80;
    mMonthCounts[0] = 0;
    mMonthCounts[1] = 0;
    mMonthCounts[2] = 0;
}

void RPSportsPhysicalGraph::SetLayout(RPSysLayout* pLayout) {
    pLayout->calc();

    for (int i = 0; i < ECorner_Max; i++) {
        nw4r::math::VEC2 pos;
        pos = RPSportsLayoutUtility::GetPaneCenter(
            pLayout->findPane(sCornerNames[i]));

        mCorners[i].x = pos.x;
        mCorners[i].y = pos.y;
        mCorners[i].z = -120.0f;
    }

    for (int i = 0; i < EBound_Max; i++) {
        mBounds[i] = RPSportsLayoutUtility::GetPaneCenter(
            pLayout->findPane(sBoundNames[i]));
    }
}

inline void RPSportsPhysicalGraph::HideMonthPanes() {
    mpMonthPanes[0]->SetVisible(false);
    mpMonthPanes[1]->SetVisible(false);
    mpMonthPanes[2]->SetVisible(false);
}

inline void RPSportsPhysicalGraph::ShowMonthPane() {
    HideMonthPanes();

    switch (mMonthNum) {
    case 0: {
        mpMonthPanes[0]->SetVisible(true);
        break;
    }

    case 1: {
        mpMonthPanes[1]->SetVisible(true);
        break;
    }

    case 2: {
        mpMonthPanes[2]->SetVisible(true);
        break;
    }
    }
}

void RPSportsPhysicalGraph::SetMonthPanes(nw4r::lyt::Pane* pPane1,
                                          nw4r::lyt::Pane* pPane2,
                                          nw4r::lyt::Pane* pPane3) {
    mpMonthPanes[0] = pPane1;
    mpMonthPanes[1] = pPane2;
    mpMonthPanes[2] = pPane3;
    ShowMonthPane();
}

void RPSportsPhysicalGraph::ChangeMonthNum() {
    int num = mMonthNum;
    num++;
    num %= 3;
    mMonthNum = num;
    ShowMonthPane();

    if (mpText != NULL) {
        mpText->SetGraphMonths(mMonth, mMonthNum);
    }
}

void RPSportsPhysicalGraph::UpdateCorners(RPSysLayout* pLayout) {
    for (int i = 0; i < ECorner_Max; i++) {
        nw4r::math::VEC2 pos;
        pos = RPSportsLayoutUtility::GetPaneCenter(
            pLayout->findPane(sCornerNames[i]));

        mCorners[i].x = pos.x;
        mCorners[i].y = pos.y;
        mCorners[i].z = -120.0f;
    }

    for (int i = 0; i < EBound_Max; i++) {
        mBounds[i] = RPSportsLayoutUtility::GetPaneCenter(
            pLayout->findPane(sBoundNames[i]));
    }
}

void RPSportsPhysicalGraph::Load(const RPSysAvatar* pAvatar) {
    if (!mIsResult) {
        mDate = RPSportsPhysicalMgr::GetToday();
    } else {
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
            mTriangle.stats[0] = RPSportsPhysicalMgr::GetLastStat(1);
            mTriangle.stats[1] = RPSportsPhysicalMgr::GetLastStat(0);
            mTriangle.stats[2] = RPSportsPhysicalMgr::GetLastStat(2);
        }
    } else {
        mTriangle.isValid = true;
        mTriangle.stats[0] = RPSportsPhysicalMgr::GetCurrentStat(1);
        mTriangle.stats[1] = RPSportsPhysicalMgr::GetCurrentStat(0);
        mTriangle.stats[2] = RPSportsPhysicalMgr::GetCurrentStat(2);

        if (!IsEmpty()) {
            mLastTriangle.isValid = true;
            mLastTriangle.stats[0] = RPSportsPhysicalMgr::GetLastStat(1);
            mLastTriangle.stats[1] = RPSportsPhysicalMgr::GetLastStat(0);
            mLastTriangle.stats[2] = RPSportsPhysicalMgr::GetLastStat(2);
        }
    }

    if (mIsResult) {
        RPSportsPhysicalMgr::EndAsync(pAvatar);
    }

    LoadGraph();
}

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
            mpText->SetResultAge(mSpAge, 10);
        }
    }

    mIsNewDate = RPSportsPhysicalMgr::IsNewDate(mDate) != 0;
    mTime = RPSportsPhysicalMgr::GetCalendarTime(mDate);
    mMonth = mTime.month;
    mpText->SetGraphMonths(mTime.month, mMonthNum);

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

void RPSportsPhysicalGraph::LoadMonths() {
    for (int i = 0; i < MONTH_MAX; i++) {
        Month& rMonth = mDayMonths[i];

        RPSportsPhysicalMgr::MonthResult result;
        RPSportsPhysicalMgr::GetMonthResult(mDate, static_cast<u8>(i), &result);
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

// TODO: Does not match. The copies of the two month pointers before
// the first loop are scheduled too early.
// Tried: walking pointers, the counter declared outside the loop, and every order
// of the month pointers and their references (about 18 forms). On 2026-12-23 also
// the members directly, inline accessors and setters, locals for the two flags,
// and the loop or its body in an inline (30 forms, none better).
// Found by match.py permute: it matches with "rDst.points[prev].age = 0;" right
// before "rDst.points[prev].age = age;" (the second branch), or with that in the
// second and third branch. The original seems to clear the age first, perhaps in
// a function that is inlined. Not used, because the plain store is odd. A zero in a
// local, the same store twice and copies of the point do not match.
// Every form that matches has that zero store, also with "last" set first or in a
// chain with it. "= 0" and then "+= age" leaves 3 lines, clearing isValid first 4
// or more, a ternary over 100.
void RPSportsPhysicalGraph::MergeMonths() {
    Month* pDst;
    Month* pSrc;
    int max;
    int num = 0;
    int last = 0;
    max = mMonthCounts[0];
    if (max != 0) {
        if (max < 4) {
            max = 4;
        }
    } else {
        max = 4;
    }

    pSrc = mDayMonths;
    pDst = mMergedMonths;

    // Join each pair of days once there are too many points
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
                last = rDst.points[prev].age;
            } else if (valid == true && !prevValid) {
                if (num >= max) {
                    rDst.points[j].isValid = false;
                    rDst.points[prev].isValid = true;
                }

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

    // Keep the newest points as they are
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

static inline void SetPos(nw4r::math::VEC2* pPos, int i, int num, int age,
                          const f32& min, f32 width,
                          const nw4r::math::VEC2& base, f32 height, f32 ages) {
    pPos->x = min + width * (static_cast<f32>(i) / num);
    pPos->y = base.y + -height * (age - 20) / ages;
}

void RPSportsPhysicalGraph::CalcMonth(Month* pMonth, int range) {
    if (pMonth->isValid) {
        f32 min;
        f32 max;
        GetRange(range, &min, &max);
        nw4r::math::VEC2 base;
        base = mBounds[EBound_LT];
        base.x = min;
        f32 ages = 60.0f;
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

void RPSportsPhysicalGraph::UpdateSpAge() {
    mSpAge = 80;

    if (mTriangle.isValid == true) {
        mSpAge = RPSportsPhysicalMgr::CalcAge(
            mTriangle.stats[0] + mTriangle.stats[1] + mTriangle.stats[2]);
    }

    mpText->SetSpAge(mSpAge);
}

void RPSportsPhysicalGraph::GetRange(int range, f32* pMin, f32* pMax) {
    f32 left = mBounds[EBound_LT].x;
    f32 width = std::fabs(mBounds[EBound_RT].x - left);

    f32 x[5];
    x[0] = left;
    x[1] = left + width / 3.0f;
    x[2] = left + width / 2.0f;
    x[3] = left + 2.0f * width / 3.0f;
    x[4] = left + width;

    switch (range) {
    case 0: {
        *pMin = x[0];
        *pMax = x[1];
        break;
    }

    case 1: {
        *pMin = x[1];
        *pMax = x[3];
        break;
    }

    case 2: {
        *pMin = x[3];
        *pMax = x[4];
        break;
    }

    case 3: {
        *pMin = x[0];
        *pMax = x[2];
        break;
    }

    case 4: {
        *pMin = x[2];
        *pMax = x[4];
        break;
    }

    case 5: {
        *pMin = x[0];
        *pMax = x[4];
        break;
    }
    }
}

inline void RPSportsPhysicalGraph::CalcTriangle(Triangle* pTriangle) {
    f32 top = pTriangle->stats[0] / 1000.0f;
    f32 right = pTriangle->stats[2] / 1000.0f;
    f32 left = pTriangle->stats[1] / 1000.0f;

    pTriangle->points[0] =
        GetStatPos(mCorners[ECorner_Top], mCorners[ECorner_Center], top);
    pTriangle->points[2] =
        GetStatPos(mCorners[ECorner_Right], mCorners[ECorner_Center], right);
    pTriangle->points[1] =
        GetStatPos(mCorners[ECorner_Left], mCorners[ECorner_Center], left);
}

void RPSportsPhysicalGraph::Calc() {
    if (mMonthNum == 0) {
        CalcMonth(&mDayMonths[0], 5);
    } else if (mMonthNum == 1) {
        CalcMonth(&mMergedMonths[0], 4);
        CalcMonth(&mMergedMonths[1], 3);
    } else {
        CalcMonth(&mMergedMonths[0], 2);
        CalcMonth(&mMergedMonths[1], 1);
        CalcMonth(&mMergedMonths[2], 0);
    }

    CalcTriangle(&mTriangle);
    CalcTriangle(&mLastTriangle);

    mpPointAnm->Calc();
    mpAlphaAnm->Calc();
    for (int i = 0; i < STAT_MAX; i++) {
        mpCornerAnms[i]->Calc();
    }
}

inline BOOL RPSportsPhysicalGraph::IsFinishedToday() const {
    if (!mIsNewDate && RPSportsPhysicalMgr::GetBeginLastDate() == 0) {
        return TRUE;
    }

    return FALSE;
}

inline void RPSportsPhysicalGraph::FillTriangle(u8 alpha) {
    EGG::DrawGX::BeginDrawPolygon(EGG::DrawGX::COLORCHAN_LIGHT);

    nw4r::math::VEC3 top = mTriangle.points[0];
    nw4r::math::VEC3 right = mTriangle.points[2];
    nw4r::math::VEC3 left = mTriangle.points[1];

    GXColor color;
    if (!mIsResult && !IsFinishedToday()) {
        color = GetAlphaColor(sTriangleColor, alpha);
    } else {
        color = GetAlphaColor(sNewTriangleColor, alpha);
    }

    EGG::DrawGX::DrawPolygon(top, right, left, color);
}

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

void RPSportsPhysicalGraph::DrawLines(u8 alpha) {
    SetupPoints(mMonthNum);

    PointList& rList = mPointList;
    int num = 0;
    int prev = 0;
    int count = rList.num;

    for (int i = count - 1; i >= 0; i--) {
        if (rList.pPoints[i]->isValid == true) {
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

void RPSportsPhysicalGraph::DrawPoints(u8 alpha) {
    SetupPoints(mMonthNum);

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

void RPSportsPhysicalGraph::SetupPoints(int monthNum) {
    Month* pMonth3;
    Month* pMonth2;
    Month* pMonth1;
    int num = 0;
    int idx = 0;

    switch (monthNum) {
    case 1:
    case 2: {
        pMonth3 = &mMergedMonths[2];
        pMonth2 = &mMergedMonths[1];
        pMonth1 = &mMergedMonths[0];
        break;
    }

    case 0: {
        pMonth3 = &mDayMonths[2];
        pMonth2 = &mDayMonths[1];
        pMonth1 = &mDayMonths[0];
        break;
    }
    }

    switch (monthNum) {
    case 2: {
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

    case 1: {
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

    case 0: {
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

void RPSportsPhysicalGraph::DrawTriangle(Triangle& rTriangle,
                                         GXColor color, u8 alpha) {
    nw4r::math::VEC2 top;
    top.x = rTriangle.points[0].x;
    top.y = rTriangle.points[0].y;
    nw4r::math::VEC2 right;
    right.x = rTriangle.points[2].x;
    right.y = rTriangle.points[2].y;
    nw4r::math::VEC2 left;
    left.x = rTriangle.points[1].x;
    left.y = rTriangle.points[1].y;

    GXColor lineColor = GetAlphaColor(color, alpha);

    DrawLine(top, right, lineColor, 16.0f, 0.0f, 0.0f);
    DrawLine(right, left, lineColor, 16.0f, 0.0f, 0.0f);
    DrawLine(left, top, lineColor, 16.0f, 0.0f, 0.0f);
}

inline int RPSportsPhysicalGraph::GetLineOffset() const {
    return mMonthNum == 2 ? -4 : (mMonthNum == 1 ? -2 : 0);
}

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
        points[0].z = -100.0f;
        points[1].x = rEnd.x + offsetX - 0.5f * step + i * step;
        points[1].y = rEnd.y + offsetY;
        points[1].z = -100.0f;

        lineColor.a = color.a / 3;
        EGG::DrawGX::DrawLine(points, 2, lineColor,
                              static_cast<u8>(width + GetLineOffset()));
    }

    for (int i = 0; i < 2; i++) {
        points[0].x = rStart.x + offsetX;
        points[0].y = rStart.y + offsetY - 0.5f * step + i * step;
        points[0].z = -100.0f;
        points[1].x = rEnd.x + offsetX;
        points[1].y = rEnd.y + offsetY - 0.5f * step + i * step;
        points[1].z = -100.0f;

        lineColor.a = color.a / 3;
        EGG::DrawGX::DrawLine(points, 2, lineColor,
                              static_cast<u8>(width + GetLineOffset()));
    }
}

void RPSportsPhysicalGraph::StartAnm() {
    Calc();

    mNewPoint = -1;
    mLastPoint = -1;
    mLastMonth = -1;

    // Find the two newest points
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

void RPSportsPhysicalGraph::StartPointAnm() {
    nw4r::math::VEC2 start;
    Month* pMonth = mMergedMonths;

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
    int rest = (frame - 30) % 30;

    mpPointAnm->AddKey(0, start);
    for (int i = 0; i < (frame - 15) / 30; i++) {
        if (i % 2 == 0) {
            mpPointAnm->AddKey(15 + i * 30, up);
        } else {
            mpPointAnm->AddKey(15 + i * 30, down);
        }
    }

    nw4r::math::VEC2 last;
    last.x = end.x;
    last.y = start.y;
    mpPointAnm->AddKey(frame - rest - 15, last);
    mpPointAnm->AddKey(frame, end);
    mpPointAnm->Play();
}

void RPSportsPhysicalGraph::StartTriangleAnm() {
    Triangle base;
    if (mLastTriangle.isValid == true) {
        base = mLastTriangle;
    } else {
        base.points[0] =
            (mCorners[ECorner_Top] + mCorners[ECorner_Center]) / 2.0f;
        base.points[1] =
            (mCorners[ECorner_Left] + mCorners[ECorner_Center]) / 2.0f;
        base.points[2] =
            (mCorners[ECorner_Right] + mCorners[ECorner_Center]) / 2.0f;
        base.stats[0] = 500;
        base.stats[1] = 500;
        base.stats[2] = 500;
    }

    int frame = RPSportsLytPhysicalResult::GetMeasureFrame(mIsCrash);
    int rest = (frame - 25) % 50;

    AddTriangleKey(0, 0, base);
    for (int i = 0; i < (frame - 25) / 50; i++) {
        if (i % 2 == 0) {
            AddTriangleKey(25 + i * 50, 200, base);
            mpAlphaAnm->AddKey(25 + i * 50, 255);
        } else {
            AddTriangleKey(25 + i * 50, -300, base);
            mpAlphaAnm->AddKey(25 + i * 50, 100);
        }
    }

    AddTriangleKey(frame - rest, -500, mTriangle);
    AddTriangleKey(frame, 0, mTriangle);
    mpAlphaAnm->AddKey(frame - rest, 100);
    mpAlphaAnm->AddKey(frame, 255);

    for (int i = 0; i < STAT_MAX; i++) {
        mpCornerAnms[i]->Play();
    }
    mpAlphaAnm->Play();
}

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

void RPSportsPhysicalGraph::DrawTriangleAnm(u8 alpha) {
    if (mpCornerAnms[0]->IsPlaying()) {
        EGG::DrawGX::BeginDrawPolygon(EGG::DrawGX::COLORCHAN_LIGHT);

        nw4r::math::VEC3 points[STAT_MAX];
        for (int i = 0; i < STAT_MAX; i++) {
            nw4r::math::VEC2 pos = mpCornerAnms[i]->GetValue();
            fn_801D0164(pos, &points[i], -120.0f);
        }

        GXColor color = sNewTriangleColor;
        color.a = color.a * (mpAlphaAnm->GetValue() / 255.0f);
        EGG::DrawGX::DrawPolygon(points[0], points[2], points[1], color);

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

bool RPSportsPhysicalGraph::IsNewDate() {
    return mIsNewDate;
}

int RPSportsPhysicalGraph::CalcResultAge() {
    int rand = RPUtlRandom::getU32(10);

    mSpAge = RPSportsPhysicalMgr::CalcAge(
        mTriangle.stats[0] + mTriangle.stats[1] + mTriangle.stats[2]);

    int base = mSpAge + rand;
    int age = base + 5;
    if (rand - 5 < 0) {
        age = base - 15;
    }

    if (age < 20) {
        age = 20;
        if (GetSpAge() == 20) {
            age = age + RPUtlRandom::getU32(5) + 10;
        }
    } else if (age > 80) {
        age = 80;
        if (GetSpAge() == 80) {
            age = age - RPUtlRandom::getU32(5) - 10;
        }
    }

    return age;
}
