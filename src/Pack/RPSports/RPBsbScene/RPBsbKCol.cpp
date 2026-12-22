#include <Pack/RPSports/RPBsbScene/RPBsbKCol.h>
#include <Pack/RPUtility/RPUtlCollisionModel.h>
#include <Pack/RPUtility/RPUtlMath.h>
#include <Pack/RPUtility/RPUtlResourceManager.h>

RPBsbKCol::RPBsbKCol() : mpModel(NULL) {}

RPBsbKCol::~RPBsbKCol() {}

void RPBsbKCol::Create() {
    mpModel = new RPUtlCollisionModel();
}

void RPBsbKCol::Load(const char* pName) {
    RPUtlKclHeader* pFile = static_cast<RPUtlKclHeader*>(
        RPUtlResourceManager::instance()->GetFile(
            pName, RPUtlResourceManager::EArchive_GameStage));
    mpModel->Init(pFile);
}

// TODO: Not matching from +0xB4 on (order of the multiplications of the push).
// About 14 forms of the vector math were tried.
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

    RPUtlVec3 min(0.0f, 0.0f, 0.0f);
    RPUtlVec3 max(0.0f, 0.0f, 0.0f);
    f32 minDepth = 10000.0f;
    int nearest = 0;

    u16 ignoreAttribute = pResult->ignoreAttribute;
    for (int i = 0; i < num; i++) {
        if (ignoreAttribute == sContacts[i].attribute) {
            continue;
        }

        RPUtlVec3 push;
        push.x = sContacts[i].normal.x * sContacts[i].depth;
        push.y = sContacts[i].normal.y * sContacts[i].depth;
        push.z = sContacts[i].normal.z * sContacts[i].depth;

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
