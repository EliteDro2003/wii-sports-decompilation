#include <Pack/RPSports/RPBowScene/bowling.h>

// NOTE: No official symbols exist for this unit. It manages 18 bowling
// layouts (show, hide, update). Names are guesses.
// TODO: fn_8034F570, fn_8034F710 (capture and draw),
// fn_8034FBE8 (create), and the singleton functions fn_80350098 and
// fn_803500DC are not decompiled. The class's vtable
// (lbl_803CAA20) is not in this unit's split, and fn_8034F570 copies an
// array from .rodata (lbl_80393350) that the split gives to the unit before.

class RPBowLayoutObj {
public:
    virtual void VF_0x08();
    virtual void Load(void* pArc, void* pArg); // at 0xC
    virtual void Reset();                  // at 0x10
    virtual void Calc(void* pResource);    // at 0x14
    virtual void VF_0x18();
    virtual void VF_0x1C();
    virtual void VF_0x20();
    virtual void SetVisible(bool visible); // at 0x24
    virtual bool IsHidden();               // at 0x28
    virtual bool IsFinished();             // at 0x2C
};

struct RPBowLayoutEntry {
    RPBowLayoutObj* pLayout; // at 0x0
    bool visible;            // at 0x4
    bool active;             // at 0x5
    u8 pad_0x6[2];           // at 0x6
    int timer;               // at 0x8
};

struct RPBowLayoutResource {
    u8 _00[0x34];
    bool field_0x34; // at 0x34
};

struct RPBowLayoutSet {
    void* vtable;                     // at 0x0
    u8 _04[0x8];                      // at 0x4
    RPBowLayoutEntry entries[18];     // at 0xC
    void* pBowlingArc;                // at 0xE4
    void* pIntroArc;                  // at 0xE8
    void* pScorecardArc;              // at 0xEC
    RPBowLayoutResource* pResource;   // at 0xF0
    int current;                      // at 0xF4
    u8 _F8[0x8];                      // at 0xF8
    int field_0x100;                  // at 0x100
};

// Finds an archive by name (in RPUtility)
extern "C" void fn_801C4034(void* pLoader, const char* pName, void* pArc);

extern "C" {

/**
 * @brief Destroys a helper that has no destructor of its own
 */
void* fn_80350058(void* p, short del) {
    if (p != NULL && del > 0) {
        operator delete(p);
    }

    return p;
}

/**
 * @brief Finds the three layout archives and loads every layout
 */
void fn_8034FAF4(RPBowLayoutSet* pSet, void* pLoaderA, void* pLoaderB,
                 void* pArg) {
    fn_801C4034(pLoaderA, "bowling.arc", pSet->pBowlingArc);
    fn_801C4034(pLoaderB, "playerIntroduction.arc", pSet->pIntroArc);
    fn_801C4034(pLoaderA, "BwgGlfScorecard.arc", pSet->pScorecardArc);

    for (int i = 0; i < 18; i++) {
        if (i == 13) {
            pSet->entries[i].pLayout->Load(pSet->pScorecardArc, pArg);
        } else if (i == 2 || i == 3) {
            pSet->entries[i].pLayout->Load(pSet->pIntroArc, pArg);
        } else {
            pSet->entries[i].pLayout->Load(pSet->pBowlingArc, pArg);
        }
    }
}

/**
 * @brief Hides every layout and stops them
 */
void fn_8034FA68(RPBowLayoutSet* pSet) {
    for (int i = 0; i < 18; i++) {
        pSet->entries[i].pLayout->Reset();
        pSet->entries[i].active = false;
        pSet->entries[i].visible = false;
        pSet->entries[i].timer = 0;
    }

    pSet->current = -1;
    pSet->field_0x100 = 0;
}

/**
 * @brief Updates every layout
 */
void fn_8034F984(RPBowLayoutSet* pSet) {
    if (pSet->pResource == NULL) {
        return;
    }

    RPBowLayoutEntry* pEntry = pSet->entries;
    for (int i = 0; i < 18; i++, pEntry++) {
        pEntry->pLayout->SetVisible(pEntry->visible);

        if (pEntry->active) {
            pEntry->pLayout->Calc(pSet->pResource);
            pEntry->timer++;
        } else {
            pEntry->timer = 0;
        }

        if (!pEntry->visible && pEntry->pLayout->IsHidden()) {
            pEntry->active = false;
        }
    }
}

/**
 * @brief Shows or hides one layout
 */
void fn_8034F6A0(RPBowLayoutSet* pSet, int idx, bool show) {
    if (idx == 0) {
        if (show && !pSet->entries[idx].active) {
            pSet->field_0x100 = 1;
        }

        if (!show || !pSet->pResource->field_0x34) {
            pSet->field_0x100 = 0;
        }
    }

    pSet->entries[idx].visible = show;

    if (show) {
        pSet->entries[idx].active = true;
        pSet->current = idx;
    }
}

/**
 * @brief Hides the first finished layout among a fixed list
 *
 * @return Whether the layout at idx is free to show
 */
bool fn_8034F570(RPBowLayoutSet* pSet, int idx) {
    const int order[4] = {2, 13, 14, 15};

    for (u32 i = 0; i < 4; i++) {
        int n = order[i];

        if (pSet->entries[n].active && pSet->entries[n].pLayout->IsHidden() &&
            pSet->entries[n].timer > 0) {
            if (n == 0) {
                pSet->field_0x100 = 0;
            }

            pSet->entries[n].visible = false;
            pSet->entries[n].pLayout->SetVisible(false);
            pSet->entries[n].active = false;
            return true;
        }

        if (n == idx) {
            return false;
        }
    }

    if (idx != -1) {
        return !pSet->entries[idx].active;
    }

    return !pSet->entries[pSet->current].active;
}

void fn_8034F56C() {}

/**
 * @brief Tells whether the current layout has finished
 */
bool fn_8034F53C(RPBowLayoutSet* pSet) {
    if (pSet->current == -1) {
        return true;
    }

    return pSet->entries[pSet->current].pLayout->IsFinished();
}

} // extern "C"
