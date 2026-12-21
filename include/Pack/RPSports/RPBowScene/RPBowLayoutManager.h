#ifndef RP_SPORTS_BOW_LAYOUT_MANAGER_H
#define RP_SPORTS_BOW_LAYOUT_MANAGER_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBowScene/RPBowLytBase.h>

class RPGrpCaptureTexture;
struct SceneContext;

//! @addtogroup rp_bow
//! @{

// NOTE: No official symbols exist for this class. Names are guesses.

struct RPBowLayoutEntry {
    RPSportsLayoutBase* pLayout; // at 0x0
    bool visible;                // at 0x4
    bool active;                 // at 0x5
    u8 pad_0x6[2];               // at 0x6
    int timer;                   // at 0x8
};

/**
 * @brief Owns the 18 Bowling layouts and shows, updates and draws them
 */
class RPBowLayoutManager {
public:
    static void CreateInstance();
    static void DestroyInstance();

    RPBowLayoutManager() : pContext(NULL) {}
    virtual ~RPBowLayoutManager();

    u8 _04[0x8];                      // at 0x4: draw scene IDs
    RPBowLayoutEntry entries[18];     // at 0xC
    void* pBowlingArc;                // at 0xE4
    void* pIntroArc;                  // at 0xE8
    void* pScorecardArc;              // at 0xEC
    SceneContext* pContext;           // at 0xF0
    int current;                      // at 0xF4
    u8 _F8[0x4];                      // at 0xF8
    RPGrpCaptureTexture* pCapture;    // at 0xFC
    int field_0x100;                  // at 0x100
};

// The layout manager singleton
extern "C" RPBowLayoutManager* lbl_804BFA00;

//! @}

#endif
