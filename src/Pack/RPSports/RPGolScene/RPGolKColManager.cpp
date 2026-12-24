#include <Pack/RPSports/RPGolScene/RPGolKColManager.h>

#include <Pack/RPSingleton.h>

// All names are guesses.

const u32 RPGolKColManager::MASK_GROUND =
    1 << EAttribute_Fairway | 1 << EAttribute_Rough | 1 << EAttribute_Bunker |
    1 << EAttribute_OB | 1 << EAttribute_Green | 1 << EAttribute_GreenEdge |
    1 << EAttribute_Cliff | 1 << EAttribute_Tee | 1 << EAttribute_SandOB;
const u32 RPGolKColManager::MASK_BALL_REST =
    1 << EAttribute_Fairway | 1 << EAttribute_Rough | 1 << EAttribute_Bunker |
    1 << EAttribute_OB | 1 << EAttribute_Green | 1 << EAttribute_GreenEdge |
    1 << EAttribute_CupSide | 1 << EAttribute_Cup | 1 << EAttribute_Target |
    1 << EAttribute_Tee | 1 << EAttribute_SandOB;
const u32 RPGolKColManager::MASK_BALL_HIT =
    1 << EAttribute_Fairway | 1 << EAttribute_Rough | 1 << EAttribute_Bunker |
    1 << EAttribute_OB | 1 << EAttribute_Green | 1 << EAttribute_GreenEdge |
    1 << EAttribute_CupSide | 1 << EAttribute_Cup | 1 << EAttribute_Cliff |
    1 << EAttribute_Tee | 1 << EAttribute_SandOB;

//! Names of the attributes for a debug display (guess), never read
static const char* sAttributeNames[RPGolKColManager::EAttribute_Max];
//! Colors of the attributes for a debug display (guess), never read
static GXColor sAttributeColors[RPGolKColManager::EAttribute_Max];

RP_SINGLETON_IMPL(RPGolKColManager);

/**
 * @brief Constructor
 * @details Fills the names and the colors of the attributes.
 */
RPGolKColManager::RPGolKColManager() {
    sAttributeNames[EAttribute_None] = "属性なし";
    sAttributeNames[EAttribute_Fairway] = "フェアウェイ";
    sAttributeNames[EAttribute_Rough] = "ラフ";
    sAttributeNames[EAttribute_Bunker] = "バンカー";
    sAttributeNames[EAttribute_OB] = "ＯＢ";
    sAttributeNames[EAttribute_OB2] = "ＯＢ２";
    sAttributeNames[EAttribute_Green] = "グリーン";
    sAttributeNames[EAttribute_Water] = "水";
    sAttributeNames[EAttribute_Forest] = "森";
    sAttributeNames[EAttribute_GreenEdge] = "グリーンエッジ";
    sAttributeNames[EAttribute_CupSide] = "カップの側面";
    sAttributeNames[EAttribute_Cup] = "カップ";
    sAttributeNames[EAttribute_Cliff] = "岩壁";
    sAttributeNames[EAttribute_Valley] = "谷";
    sAttributeNames[EAttribute_Target] = "的";
    sAttributeNames[EAttribute_Tee] = "ティー";
    sAttributeNames[EAttribute_SandOB] = "砂ＯＢ";

    sAttributeColors[EAttribute_None] = (GXColor){0x00, 0x00, 0x00, 0xFF};
    sAttributeColors[EAttribute_Fairway] = (GXColor){0x00, 0x40, 0x00, 0xFF};
    sAttributeColors[EAttribute_Rough] = (GXColor){0x00, 0x20, 0x20, 0xFF};
    sAttributeColors[EAttribute_Bunker] = (GXColor){0x20, 0x20, 0x00, 0xFF};
    sAttributeColors[EAttribute_OB] = (GXColor){0x40, 0x00, 0x00, 0xFF};
    sAttributeColors[EAttribute_OB2] = (GXColor){0x40, 0x00, 0x00, 0xFF};
    sAttributeColors[EAttribute_Green] = (GXColor){0x00, 0x40, 0x00, 0xFF};
    sAttributeColors[EAttribute_Water] = (GXColor){0x00, 0x00, 0x40, 0xFF};
    sAttributeColors[EAttribute_Forest] = (GXColor){0x00, 0x20, 0x00, 0xFF};
    sAttributeColors[EAttribute_GreenEdge] = (GXColor){0x00, 0x40, 0x00, 0xFF};
    sAttributeColors[EAttribute_CupSide] = (GXColor){0x40, 0x40, 0x40, 0xFF};
    sAttributeColors[EAttribute_Cup] = (GXColor){0x40, 0x40, 0x40, 0xFF};
    sAttributeColors[EAttribute_Cliff] = (GXColor){0x00, 0x00, 0x00, 0xFF};
    sAttributeColors[EAttribute_Valley] = (GXColor){0x00, 0x00, 0x00, 0xFF};
    sAttributeColors[EAttribute_Target] = (GXColor){0x00, 0x00, 0x00, 0xFF};
    sAttributeColors[EAttribute_Tee] = (GXColor){0x00, 0x00, 0x00, 0xFF};
    sAttributeColors[EAttribute_SandOB] = (GXColor){0x20, 0x20, 0x00, 0xFF};
}

RPGolKColManager::~RPGolKColManager() {}

/**
 * @brief Does nothing
 * @details The ball and the clubs call it after they fill a table with one
 * value per attribute. Most likely a debug helper.
 */
void fn_802AA6B0() {}

/**
 * @brief Gives a ball at the edge of a bunker the attribute of the grass
 * @details Only a bunker changes: fairway or rough within 2 units (20 cm) of
 * the ball counts instead.
 *
 * @param rPos Center of the ball
 * @param attr Attribute at the ball
 * @return New attribute
 */
u16 RPGolKColManager::CheckBunker(const RPGolVec3& rPos, u16 attr) {
    if (attr != EAttribute_Bunker) {
        return attr;
    }

    CollectSphere(rPos, 1 << EAttribute_Fairway | 1 << EAttribute_Rough, FALSE,
                  2.0f);
    Start(rPos, 1.999f);

    while (TRUE) {
        u16 other = NextAttribute();
        if (other == EAttribute_None) {
            return attr;
        }

        if (other == EAttribute_Fairway || other == EAttribute_Rough) {
            return other;
        }
    }
}
