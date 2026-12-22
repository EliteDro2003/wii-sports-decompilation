#include <Pack/RPSports/RPGolScene/RPGolTee.h>

#include <Pack/RPSports/RPGolScene/RPGolBall.h>

RPGolTee::RPGolTee() : unk50(0) {}

void RPGolTee::SetPlacement(const Placement* pPlacement) {
    RPGolModel::SetPlacement(pPlacement);
    mpPos->y += RPGolBall::fn_8029792C();
}

void RPGolTee::Calc() {}
