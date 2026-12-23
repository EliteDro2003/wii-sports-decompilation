#include <Pack/RPSports/RPBsbScene/RPBsbRunner2D.h>

#include <Pack/RPSports/RPBsbScene/RPBsbLytVsGame.h>

static const f32 SIZE = 35.0f;
static const f32 BASE_RATE = 0.85f;

static RPUtlVec3 sAxisY(0.0f, -1.0f, 0.0f);
static RPUtlVec3 sAxisX(1.0f, 0.0f, 0.0f);

RPBsbRunner2D::RPBsbRunner2D() : unk14(0), mpMarkers(NULL), mpLyt(NULL) {
    static f32 CENTER_X = 580.0f;
    static f32 CENTER_Y = 380.0f;

    f32 scale = 1.0f;
    RPUtlVec3 center(CENTER_X, CENTER_Y, 0.0f);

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

void RPBsbRunner2D::VF_0xC() {}

void RPBsbRunner2D::VF_0x10() {}

void RPBsbRunner2D::VF_0x14() {
    Marker* pMarkers = mpMarkers;

    for (int i = 0; i < cMarkerNum; i++) {
        pMarkers[i].state = Marker::cState_None;
    }
}

BOOL RPBsbRunner2D::VF_0x18() {
    Calc();
    return FALSE;
}

void RPBsbRunner2D::VF_0x24() {
    Remove();
}

void RPBsbRunner2D::Clear() {
    Marker* pMarkers = mpMarkers;

    for (int i = 0; i < cMarkerNum; i++) {
        pMarkers[i].state = Marker::cState_None;
    }
}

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

                    // Never true, the state was just set
                    if (pOther->state == Marker::cState_Base) {
                        pOther->timer = 0.0f;
                    }
                }
            }
        }

        return;
    }
}

void RPBsbRunner2D::Calc() {
    // Not used, probably left from code that drew the diamond
    RPUtlVec3 corners[cBaseNum] = {
        static_cast<const nw4r::math::VEC3&>(mCorners[0]),
        static_cast<const nw4r::math::VEC3&>(mCorners[1]),
        static_cast<const nw4r::math::VEC3&>(mCorners[2]),
        static_cast<const nw4r::math::VEC3&>(mCorners[3])};

    f32 step = 1.0f;
    Move(step);
}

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

void RPBsbRunner2D::Move(f32 step) {
    static f32 RUN_FRAMES = 10.0f;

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
