#include <Pack/RPSports/RPBsbScene/RPBsbRunner2D.h>

#include <Pack/RPSports/RPBsbScene/RPBsbLytVsGame.h>

//! Distance from the center of the diamond to a corner, in pixels
static const f32 SIZE = 35.0f;
//! Part of this distance at which the bases are
static const f32 BASE_RATE = 0.85f;

// Up and right. Y goes down on the screen.
static RPUtlVec3 sAxisY(0.0f, -1.0f, 0.0f);
static RPUtlVec3 sAxisX(1.0f, 0.0f, 0.0f);

/**
 * @brief Constructor. Places the corners and the bases.
 */
RPBsbRunner2D::RPBsbRunner2D() : unk14(0), mpMarkers(NULL), mpLyt(NULL) {
    static f32 CENTER_X = 580.0f;
    static f32 CENTER_Y = 380.0f;

    f32 scale = 1.0f;
    RPUtlVec3 center(CENTER_X, CENTER_Y, 0.0f);

    // Home base at the bottom, first base on the right, second base at the top,
    // third base on the left
    mCorners[0] = center - sAxisY * SIZE * scale;
    mCorners[1] = center + sAxisX * SIZE * scale;
    mCorners[2] = center + sAxisY * SIZE * scale;
    mCorners[3] = center - sAxisX * SIZE * scale;

    mBasePos[0] = center - sAxisY * SIZE * scale * BASE_RATE;
    mBasePos[1] = center + sAxisX * SIZE * scale * BASE_RATE;
    mBasePos[2] = center + sAxisY * SIZE * scale * BASE_RATE;
    mBasePos[3] = center - sAxisX * SIZE * scale * BASE_RATE;

    mpMarkers = new Marker[cMarkerNum];
}

RPBsbRunner2D::~RPBsbRunner2D() {}

/**
 * @brief Has nothing to create
 */
void RPBsbRunner2D::OnConfigure() {}

/**
 * @brief Has nothing to load
 */
void RPBsbRunner2D::OnLoadResource() {}

/**
 * @brief Removes all runners
 */
void RPBsbRunner2D::OnReset() {
    Marker* pMarkers = mpMarkers;

    for (int i = 0; i < cMarkerNum; i++) {
        pMarkers[i].state = Marker::cState_None;
    }
}

/**
 * @brief Moves the runners and updates the bases of the layout
 */
BOOL RPBsbRunner2D::OnCalculate() {
    Calc();
    return FALSE;
}

/**
 * @brief Takes the object out of the list
 */
void RPBsbRunner2D::OnExit() {
    Remove();
}

/**
 * @brief Removes all runners when the teams change sides
 */
void RPBsbRunner2D::Clear() {
    Marker* pMarkers = mpMarkers;

    for (int i = 0; i < cMarkerNum; i++) {
        pMarkers[i].state = Marker::cState_None;
    }
}

/**
 * @brief Adds a runner at the home base and moves the other runners
 * @details Does nothing when all markers are in use.
 *
 * @param num Number of bases to run
 * @param forced Whether only the runners that the new one pushes on move, for a
 * walk. Otherwise all runners run num more bases.
 */
void RPBsbRunner2D::Start(int num, BOOL forced) {
    Marker* pMarker = mpMarkers;

    for (int i = 0; i < cMarkerNum; i++, pMarker++) {
        if (pMarker->state != Marker::cState_None) {
            continue;
        }

        pMarker->state = Marker::cState_Run;
        pMarker->num = num;
        pMarker->base = 0;
        pMarker->timer = 0.0f;
        pMarker->pos = mBasePos[0];

        if (forced) {
            Push(pMarker);
        } else {
            int j;
            Marker* pOther = mpMarkers;

            for (j = 0; j < cMarkerNum; pOther++, j++) {
                if (pOther == pMarker) {
                    continue;
                }

                if (pOther->state == Marker::cState_Run ||
                    pOther->state == Marker::cState_Base) {
                    pOther->state = Marker::cState_Run;
                    pOther->num += pMarker->num;

                    // Never true, the state has just changed
                    if (pOther->state == Marker::cState_Base) {
                        pOther->timer = 0.0f;
                    }
                }
            }
        }

        return;
    }
}

/**
 * @brief Moves all runners by one frame
 */
void RPBsbRunner2D::Calc() {
    // Not used. Code that drew the diamond may have needed it (guess).
    RPUtlVec3 corners[cBaseNum] = {
        static_cast<const nw4r::math::VEC3&>(mCorners[0]),
        static_cast<const nw4r::math::VEC3&>(mCorners[1]),
        static_cast<const nw4r::math::VEC3&>(mCorners[2]),
        static_cast<const nw4r::math::VEC3&>(mCorners[3])};

    f32 step = 1.0f;
    Move(step);
}

/**
 * @brief Makes room on the next base of a runner
 * @details A runner who stands there runs one base and pushes the runner in
 * front of him in the same way.
 *
 * @param pMarker Runner who needs the base
 */
void RPBsbRunner2D::Push(Marker* pMarker) {
    Marker* pOther = mpMarkers;

    for (int i = 0; i < cMarkerNum; i++, pOther++) {
        if (pOther->state == Marker::cState_Base &&
            pOther->base == pMarker->base + 1) {
            pOther->state = Marker::cState_Run;
            pOther->timer = 0.0f;
            Push(pOther);
        }
    }
}

/**
 * @brief Moves the runners and tells the layout which bases are taken
 *
 * @param step Scale of the way per frame, always 1. The time does not use it.
 */
void RPBsbRunner2D::Move(f32 step) {
    //! Frames from one base to the next
    static f32 RUN_FRAMES = 10.0f;

    // From each base to the next one
    RPUtlVec3 dirs[cBaseNum] = {
        RPUtlVec3(1.0f, -1.0f, 0.0f), RPUtlVec3(-1.0f, -1.0f, 0.0f),
        RPUtlVec3(-1.0f, 1.0f, 0.0f), RPUtlVec3(1.0f, 1.0f, 0.0f)};

    Marker* pMarker = mpMarkers;

    for (int i = 0; i < cMarkerNum; i++, pMarker++) {
        switch (pMarker->state) {
        case Marker::cState_None: {
            break;
        }

        case Marker::cState_Run: {
            pMarker->pos +=
                dirs[pMarker->base] * (BASE_RATE * (SIZE * step) / RUN_FRAMES);
            pMarker->timer += 1.0f;

            if (pMarker->timer >= RUN_FRAMES) {
                pMarker->base++;
                pMarker->num--;
                pMarker->timer = 0.0f;

                if (pMarker->base >= cBaseNum) {
                    pMarker->state = Marker::cState_Home;
                } else if (pMarker->num <= 0) {
                    pMarker->state = Marker::cState_Base;
                }
            }
            break;
        }

        case Marker::cState_Base: {
            pMarker->pos = mBasePos[pMarker->base];
            break;
        }

        case Marker::cState_Home: {
            pMarker->state = Marker::cState_None;
            break;
        }
        }
    }

    // First to third base. A runner between two bases does not count.
    for (int i = 0; i < cBaseNum - 1; i++) {
        BOOL taken = FALSE;
        Marker* pMarkers = mpMarkers;

        for (int j = 0; j < cMarkerNum; j++) {
            Marker& m = pMarkers[j];

            if (m.state == Marker::cState_Base && m.base == i + 1) {
                taken = TRUE;
                break;
            }
        }

        if (taken) {
            mpLyt->SetRunnerOn(i);
        } else {
            mpLyt->SetRunnerOff(i);
        }
    }
}

RPBsbRunner2D::Marker::Marker() : state(cState_None), timer(0.0f) {}
