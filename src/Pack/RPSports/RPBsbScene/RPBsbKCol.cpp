#include <Pack/RPSports/RPBsbScene/RPBsbKCol.h>
#include <Pack/RPUtility/RPUtlCollisionModel.h>
#include <Pack/RPUtility/RPUtlMath.h>
#include <Pack/RPUtility/RPUtlResourceManager.h>

RPBsbKCol::RPBsbKCol() : mpModel(NULL) {}

RPBsbKCol::~RPBsbKCol() {}

/**
 * @brief Creates an empty model, Load fills it
 */
void RPBsbKCol::Create() {
    mpModel = new RPUtlCollisionModel();
}

/**
 * @brief Loads the model from the stage archive
 *
 * @param pName File name
 */
void RPBsbKCol::Load(const char* pName) {
    RPUtlKclHeader* pFile = static_cast<RPUtlKclHeader*>(
        RPUtlResourceManager::instance()->GetFile(
            pName, RPUtlResourceManager::EArchive_GameStage));
    mpModel->Init(pFile);
}

/**
 * @brief Tests a sphere against the model
 * @details The push vector takes the largest push of all contacts in each
 * direction, so two prisms of the same wall do not push twice.
 *
 * @param pResult[in,out] Gets push and attribute. ignoreAttribute is an input.
 * @param pPos Center of the sphere
 * @param radius Radius of the sphere
 * @return Whether the sphere touches the model. This includes the prisms with
 * ignoreAttribute. When there are no others, push is 0.
 */
BOOL RPBsbKCol::Check(Result* pResult, const nw4r::math::VEC3* pPos,
                      f32 radius) {
    static const int CONTACT_MAX = 16;
    static RPUtlCollisionModel::Contact sContacts[CONTACT_MAX];

    int num = mpModel->CheckSphere(sContacts, CONTACT_MAX, pPos, radius);
    if (num > CONTACT_MAX) {
        num = CONTACT_MAX;
    } else if (num <= 0) {
        return FALSE;
    }

    // Largest push in the negative and in the positive direction of each axis
    RPUtlVec3 min(0.0f, 0.0f, 0.0f);
    RPUtlVec3 max(0.0f, 0.0f, 0.0f);
    f32 minDepth = 10000.0f;
    int nearest = 0;

    u16 ignoreAttribute = pResult->ignoreAttribute;
    for (int i = 0; i < num; i++) {
        if (ignoreAttribute == sContacts[i].attribute) {
            continue;
        }

        RPUtlVec3 push = sContacts[i].normal;
        push *= sContacts[i].depth;

        if (push.x < min.x) {
            min.x = push.x;
        }
        if (push.x > max.x) {
            max.x = push.x;
        }
        if (push.y < min.y) {
            min.y = push.y;
        }
        if (push.y > max.y) {
            max.y = push.y;
        }
        if (push.z < min.z) {
            min.z = push.z;
        }
        if (push.z > max.z) {
            max.z = push.z;
        }

        if (sContacts[i].depth < minDepth) {
            minDepth = sContacts[i].depth;
            nearest = i;
        }
    }

    pResult->push = min + max;
    pResult->attribute = sContacts[nearest].attribute;
    return TRUE;
}
