#ifndef RP_SPORTS_COMMON_PHYSICAL_GRAPH_H
#define RP_SPORTS_COMMON_PHYSICAL_GRAPH_H
#include <Pack/types_pack.h>

#include <cmath>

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
 * @details Draws the triangle of the three statistics and the graph of the
 * fitness ages of the past months. RPSportsLytPhysicalMenu and
 * RPSportsLytPhysicalResult own it. Size 0x19F8.
 */
class RPSportsPhysicalGraph {
public:
    //! Number of months in the graph
    static const int MONTH_MAX = 3;
    //! Number of points in one month
    static const int DAY_MAX = 40;
    //! Number of statistics
    static const int STAT_MAX = 3;

public:
    /**
     * @brief Constructor
     *
     * @param isResult Whether the graph shows the result of a new test
     */
    explicit RPSportsPhysicalGraph(BOOL isResult);

    /**
     * @brief Resets the graph and creates the animations
     */
    void Reset();

    /**
     * @brief Sets the layout that holds the corners of the graphs
     *
     * @param pLayout Layout
     */
    void SetLayout(RPSysLayout* pLayout);

    /**
     * @brief Sets the panes of the month scales
     *
     * @param pPane1 Pane of the one-month scale
     * @param pPane2 Pane of the two-month scale
     * @param pPane3 Pane of the three-month scale
     */
    void SetMonthPanes(nw4r::lyt::Pane* pPane1, nw4r::lyt::Pane* pPane2,
                       nw4r::lyt::Pane* pPane3);

    /**
     * @brief Changes the number of months that the graph shows
     */
    void ChangeMonthNum();

    /**
     * @brief Updates the corners of the graphs
     *
     * @param pLayout Layout
     */
    void UpdateCorners(RPSysLayout* pLayout);

    /**
     * @brief Reads the statistics and the ages
     *
     * @param pAvatar Argument for the end of the test
     */
    void Load(const RPSysAvatar* pAvatar);

    /**
     * @brief Reads the ages after the save has finished
     *
     * @return Whether the graph is ready
     */
    BOOL LoadGraph();

    /**
     * @brief Tests whether there are no tests in the last three months
     */
    BOOL IsEmpty();

    /**
     * @brief Updates the fitness age and its text
     */
    void UpdateSpAge();

    /**
     * @brief Updates the positions and the animations
     */
    void Calc();

    /**
     * @brief Draws the triangle and the lines of the graph
     *
     * @param alpha Alpha
     */
    void Draw3D(u8 alpha);

    /**
     * @brief Draws the points of the graph
     *
     * @param alpha Alpha
     */
    void DrawPoints(u8 alpha);

    /**
     * @brief Starts the result animations
     */
    void StartAnm();

    /**
     * @brief Draws the animated point of the new result
     *
     * @param alpha Alpha
     */
    void DrawPointAnm(u8 alpha);

    /**
     * @brief Tests whether the shown date had no earlier test
     */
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
     * @brief Hides the new point's animation once the result is finished
     */
    void SetFinished() {
        mIsFinished = TRUE;
    }

    /**
     * @brief Tests whether the shown age falls over
     */
    bool IsCrash() const {
        return mIsCrash;
    }

private:
    /**
     * @brief Triangle of the three statistics
     */
    struct Triangle {
        bool isValid;                       // at 0x0
        s32 stats[STAT_MAX];                // at 0x4
        nw4r::math::VEC3 points[STAT_MAX];  // at 0x10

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
     * @brief Point of the graph
     */
    struct Point {
        s32 age;              // at 0x0
        bool isValid;         // at 0x4
        nw4r::math::VEC2 pos; // at 0x8
    };

    /**
     * @brief One month of the graph
     */
    struct Month {
        bool isValid;          // at 0x0
        s32 num;               // at 0x4
        Point points[DAY_MAX]; // at 0x8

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
     * @brief Points to draw
     */
    struct PointList {
        s32 num;                            // at 0x0
        Point* pPoints[MONTH_MAX * DAY_MAX]; // at 0x4
    };

    /**
     * @brief Corners of the triangle graph
     */
    enum ECorner {
        ECorner_Top,
        ECorner_Center,
        ECorner_Left,
        ECorner_Right,

        ECorner_Max
    };

    /**
     * @brief Corners of the age graph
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
    void SetupPoints(int monthNum) DECOMP_DONT_INLINE;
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
    f32 GetHeight() const {
        return std::fabs(mBounds[EBound_RB].y - mBounds[EBound_LT].y);
    }
    const nw4r::math::VEC2& GetBound(int i) const {
        return mBounds[i];
    }
    f32 GetBottom() const {
        return mBounds[EBound_LT].y;
    }

private:
    Triangle mTriangle;                            // at 0x0
    Triangle mLastTriangle;                        // at 0x34
    Month mDayMonths[MONTH_MAX];                   // at 0x68
    Month mMergedMonths[MONTH_MAX];                // at 0x800
    Month mUnkMonths[MONTH_MAX];                   // at 0xF98 (only reset)
    PointList mPointList;                          // at 0x1730
    s32 mMonthNum;                                 // at 0x1914
    u8 _1918[0x191C - 0x1918];                     // at 0x1918
    s32 mMonth;                                    // at 0x191C
    nw4r::math::VEC3 mCorners[ECorner_Max];        // at 0x1920
    nw4r::math::VEC2 mBounds[EBound_Max];          // at 0x1950
    void* mpPointTexture;                          // at 0x1970
    RPGrpScreen* mpScreen;                         // at 0x1974
    RPSportsPhysicalText* mpText;                  // at 0x1978
    nw4r::lyt::Pane* mpMonthPanes[MONTH_MAX];      // at 0x197C
    RPTime16 mDate;                                // at 0x1988
    BOOL mIsResult;                                // at 0x198C
    s32 mSpAge;                                    // at 0x1990

public:
    //! Whether the final graph is shown
    s32 mIsFinished; // at 0x1994

private:
    s32 mNewPoint;                                 // at 0x1998
    s32 mLastPoint;                                // at 0x199C
    s32 mLastMonth;                                // at 0x19A0
    RPSportsLinerAnimVEC2* mpCornerAnms[STAT_MAX]; // at 0x19A4
    RPSportsLinerAnimVEC2* mpPointAnm;             // at 0x19B0
    RPSportsLinerAnimS32* mpAlphaAnm;              // at 0x19B4
    OSCalendarTime mTime;                          // at 0x19B8

public:
    //! Whether the shown age falls over
    bool mIsCrash; // at 0x19E0

private:
    s32 mResultAge;               // at 0x19E4
    bool mIsNewDate;              // at 0x19E8
    s32 mMonthCounts[MONTH_MAX];  // at 0x19EC
};

//! @}

#endif
