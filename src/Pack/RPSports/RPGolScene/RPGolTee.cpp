#include <Pack/RPSports/RPGolScene/RPGolTee.h>

#include <Pack/RPSports/RPGolScene/RPGolBall.h>

RPGolTee::RPGolTee() : mLevel(0) {}

void RPGolTee::SetPlacement(Placement* pPlacement) {
    RPGolModel::SetPlacement(pPlacement);
    mpPos->y += RPGolBall::fn_8029792C();
}

void RPGolTee::Calc() {}
