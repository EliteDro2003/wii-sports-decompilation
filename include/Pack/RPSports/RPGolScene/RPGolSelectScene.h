#ifndef RP_SPORTS_GOL_COURSE_SELECT_SCENE_H
#define RP_SPORTS_GOL_COURSE_SELECT_SCENE_H
#include <Pack/types_pack.h>

#include <Pack/RPSystem.h>

//! @addtogroup rp_gol
//! @{

/**
 * @brief Sports Pack golf course select scene
 */
class RPGolCourseSelectScene : public RPSysScene {
public:
    /**
     * @brief Destructor
     */
    virtual ~RPGolCourseSelectScene(); // at 0x8

private:
    char unk44[0xE4 - 0x44];
};

//! @}

#endif
