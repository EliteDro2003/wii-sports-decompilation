#ifndef RP_SPORTS_COMMON_PHYSICAL_GRAPH_H
#define RP_SPORTS_COMMON_PHYSICAL_GRAPH_H
#include <Pack/types_pack.h>

#include <egg/core.h>
#include <nw4r/lyt.h>
#include <nw4r/math.h>

#include <revolution/GX.h>
#include <revolution/OS.h>

//! @addtogroup rp_sports
//! @{

// Forward declarations
class RPGrpScreen;
class RPSportsLinerAnimS32;
class RPSportsLinerAnimVEC2;
class RPSportsPhysicalText;
class RPSysAvatar;
class RPSysLayout;

// NOTE: Only the class name is official (from upstream's unit name). The
// other names are guesses.

/**
 * @brief Graphs of the fitness test
 * @details Draws two graphs over the panes of spFTest_00.brlyt: the triangle of
 * the three statistics, and the fitness ages of the current month and up to two
 * months before. RPSportsLytPhysicalMenu and RPSportsLytPhysicalResult each own
 * one.
 *
 * In the menu it shows the last finished test. In the results it shows the new
 * test over the last one: StartAnm lets the new triangle and the new point move
 * during the measurement, and SetFinished shows them in their final place.
 */
class RPSportsPhysicalGraph {
public:
    //! Number of months in the graph
    static const int MONTH_MAX = 3;
    //! Number of days that a month has room for
    static const int DAY_MAX = 40;
    //! Number of statistics
    static const int STAT_MAX = 3;

public:
    explicit RPSportsPhysicalGraph(BOOL isResult);

    void Reset();
    void SetLayout(RPSysLayout* pLayout);
    void SetMonthPanes(nw4r::lyt::Pane* pPane1, nw4r::lyt::Pane* pPane2,
                       nw4r::lyt::Pane* pPane3);
    void ChangeMonthNum();
    void UpdateCorners(RPSysLayout* pLayout);
    void Load(const RPSysAvatar* pAvatar);
    BOOL LoadGraph();
    BOOL IsEmpty();
    void UpdateSpAge();
    void Calc();
    void Draw3D(u8 alpha);
    void DrawPoints(u8 alpha);
    void StartAnm();
    void DrawPointAnm(u8 alpha);
    bool IsNewDate();

    /**
     * @brief Sets the objects that the graph draws with
     *
     * @param pScreen Screen
     * @param pPointTexture Texture of the points
     * @param pText Text boxes
     */
    void SetResource(RPGrpScreen* pScreen, void* pPointTexture,
                     RPSportsPhysicalText* pText) {
        mpScreen = pScreen;
        mpPointTexture = pPointTexture;
        mpText = pText;
    }

    /**
     * @brief Ends the animations and shows the new result in its final place
     */
    void SetFinished() {
        mIsFinished = TRUE;
    }

    /**
     * @brief Tests whether a wrong age is shown first, which the real age then
     * knocks away
     */
    bool IsCrash() const {
        return mIsCrash;
    }

private:
    /**
     * @brief Statistics of a test, in the order of Triangle
     * @details The order is not the one of RPSportsPhysicalMgr.
     */
    enum EStat {
        EStat_Balance, //!< Top corner
        EStat_Speed,   //!< Left corner
        EStat_Stamina, //!< Right corner
    };

    /**
     * @brief Number of months that the age graph shows
     */
    enum EMonthScale {
        EMonthScale_1, //!< Current month
        EMonthScale_2, //!< Current month and the one before
        EMonthScale_3, //!< Current month and the two before
    };

    /**
     * @brief Part of the width of the age graph that one month fills
     */
    enum ERange {
        ERange_LeftThird,
        ERange_MiddleThird,
        ERange_RightThird,
        ERange_LeftHalf,
        ERange_RightHalf,
        ERange_All,
    };

    /**
     * @brief Triangle of the three statistics (see EStat)
     */
    struct Triangle {
        bool isValid;                      // at 0x0
        s32 stats[STAT_MAX];               // at 0x4, from 0 to 1000
        nw4r::math::VEC3 points[STAT_MAX]; // at 0x10

        void Reset() {
            isValid = false;
            for (int i = 0; i < STAT_MAX; i++) {
                points[i].x = 0.0f;
                points[i].y = 0.0f;
                points[i].z = 0.0f;
            }
            stats[0] = 0;
            stats[1] = 0;
            stats[2] = 0;
        }
    };

    /**
     * @brief One day of the age graph
     */
    struct Point {
        s32 age;              // at 0x0
        bool isValid;         // at 0x4, whether the day has a point
        nw4r::math::VEC2 pos; // at 0x8
    };

    /**
     * @brief One month of the age graph
     */
    struct Month {
        bool isValid;          // at 0x0
        s32 num;               // at 0x4, days in the month (0 without a test)
        Point points[DAY_MAX]; // at 0x8, by the day of the month, from 0

        void Reset() {
            isValid = false;
            num = 0;
            for (int i = 0; i < DAY_MAX; i++) {
                points[i].isValid = false;
                points[i].age = 0;
                points[i].pos.x = 0.0f;
                points[i].pos.y = 0.0f;
            }
        }
    };

    /**
     * @brief Days of the shown months, from the oldest to the newest
     */
    struct PointList {
        s32 num;                             // at 0x0
        Point* pPoints[MONTH_MAX * DAY_MAX]; // at 0x4
    };

    /**
     * @brief Points of the triangle's background, for statistics of 1000
     */
    enum ECorner {
        ECorner_Top,
        ECorner_Center, //!< Not a corner: the middle of the triangle
        ECorner_Left,
        ECorner_Right,

        ECorner_Max
    };

    /**
     * @brief Corners of the age graph (left / right, bottom / top)
     */
    enum EBound { EBound_LB, EBound_RB, EBound_LT, EBound_RT, EBound_Max };

private:
    void HideMonthPanes();
    void ShowMonthPane();

    void LoadMonths();
    void MergeMonths();
    void CalcMonth(Month* pMonth, int range) DECOMP_DONT_INLINE;
    void GetRange(int range, f32* pMin, f32* pMax) DECOMP_DONT_INLINE;
    void CalcTriangle(Triangle* pTriangle);

    void DrawLines(u8 alpha);
    void SetupPoints(int scale) DECOMP_DONT_INLINE;
    void DrawTriangle(Triangle& rTriangle, GXColor color, u8 alpha);
    void FillTriangle(u8 alpha);
    void DrawLine(const nw4r::math::VEC2& rStart, const nw4r::math::VEC2& rEnd,
                  GXColor color, f32 width, f32 offsetX,
                  f32 offsetY) DECOMP_DONT_INLINE;

    void StartPointAnm();
    void StartTriangleAnm();
    void AddTriangleKey(s32 frame, int offset, Triangle triangle);
    void DrawTriangleAnm(u8 alpha);
    int CalcResultAge() DECOMP_DONT_INLINE;

    BOOL IsFinishedToday() const;
    int GetLineOffset() const;
    s32 GetSpAge() const {
        return mSpAge;
    }

private:
    //! Shown test: the last finished one (menu) or the new one (results)
    Triangle mTriangle; // at 0x0
    //! Results: the last test before the new one
    Triangle mLastTriangle; // at 0x34
    //! Tests of the current month and the two before, with one point per test
    Month mDayMonths[MONTH_MAX]; // at 0x68
    //! The same months with fewer points (see MergeMonths)
    Month mMergedMonths[MONTH_MAX]; // at 0x800
    //! Only cleared. The use is unknown
    Month mUnkMonths[MONTH_MAX]; // at 0xF98
    //! Points of the shown months
    PointList mPointList; // at 0x1730
    //! Number of shown months minus one (see EMonthScale)
    s32 mMonthScale; // at 0x1914
    u8 _1918[0x191C - 0x1918];
    //! Month of mDate, 0 to 11
    s32 mMonth; // at 0x191C
    //! Points of the triangle's background
    nw4r::math::VEC3 mCorners[ECorner_Max]; // at 0x1920
    //! Corners of the age graph
    nw4r::math::VEC2 mBounds[EBound_Max]; // at 0x1950
    //! Texture of the points
    void* mpPointTexture; // at 0x1970
    //! Screen that the points are drawn to
    RPGrpScreen* mpScreen; // at 0x1974
    //! Texts around the graphs
    RPSportsPhysicalText* mpText; // at 0x1978
    //! Backgrounds of the age graph for one, two and three months
    nw4r::lyt::Pane* mpMonthPanes[MONTH_MAX]; // at 0x197C
    //! Newest day of the graph: today in the menu, the day of the new test in
    //! the results
    RPTime16 mDate; // at 0x1988
    //! Whether the graph shows the results of a new test
    BOOL mIsResult; // at 0x198C
    //! Fitness age of mTriangle, or 80 without a test
    s32 mSpAge; // at 0x1990

public:
    //! Whether the new result is in its final place. Always true in the menu
    s32 mIsFinished; // at 0x1994

private:
    //! Results: day of the new test in mDayMonths, from 0
    s32 mNewPoint; // at 0x1998
    //! Results: day of the last test before it, or -1 when the graph has none
    s32 mLastPoint; // at 0x199C
    //! Month of mLastPoint in mDayMonths, or -1
    s32 mLastMonth; // at 0x19A0
    //! Animation of each corner of the new triangle
    RPSportsLinerAnimVEC2* mpCornerAnms[STAT_MAX]; // at 0x19A4
    //! Animation of the new point
    RPSportsLinerAnimVEC2* mpPointAnm; // at 0x19B0
    //! Alpha animation of the new triangle
    RPSportsLinerAnimS32* mpAlphaAnm; // at 0x19B4
    //! mDate as calendar time
    OSCalendarTime mTime; // at 0x19B8

public:
    //! Whether a wrong age is shown first (see IsCrash)
    bool mIsCrash; // at 0x19E0

private:
    //! Wrong age for the crash
    s32 mResultAge; // at 0x19E4
    //! Whether no test was started or finished on mDate
    bool mIsNewDate; // at 0x19E8
    //! Number of tests in each month
    s32 mMonthCounts[MONTH_MAX]; // at 0x19EC
};

//! @}

#endif
