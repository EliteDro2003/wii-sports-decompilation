#include <Pack/RPSports/RPGolScene/RPGolEffect.h>

#include <Pack/RPSports/RPGolScene/RPGolUtlMtx.h>
#include <Pack/RPSports/RPGolScene/RPGolUtlVec.h>

RPGolEffect::RPGolEffect(const char* pName, const RPGolVec3& rPos)
    : RPSysEffect(pName, 0, 0) {
    create();
    setPos(rPos);
}

RPGolEffect::RPGolEffect(const char* pName, const RPGolVec3& rPos,
                         const RPGolVec3& rDir)
    : RPSysEffect(pName, 0, 0) {
    create();

    RPGolPose pose;
    RPGolUtlMtx::FromDir(&pose.dir, rDir);
    pose.pos = rPos;
    setMtx(pose.ToMtx());
}

RPGolEffect::RPGolEffect(const char* pName, const RPGolVec3& rPos,
                         const RPGolVec3& rNormal, f32 depth)
    : RPSysEffect(pName, 0, 0) {
    create();

    RPGolPose pose(RPGolDir(RPGolUtlVec::Z, rNormal, RPGolUtlVec::Z), rPos);
    RPGolUtlMtx::Normalize(&pose.dir);
    pose.pos.AddScaled(rNormal, -depth);
    setMtx(pose.ToMtx());
}

RPGolEffect::RPGolEffect(const char* pName, const RPGolPose& rPose)
    : RPSysEffect(pName, 0, 0) {
    create();
    setMtx(rPose.ToMtx());
}

RPGolEffect::~RPGolEffect() {
    update();
}
