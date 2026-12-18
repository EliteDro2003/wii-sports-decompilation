#include <Pack/RPSports/RPBowScene/bowling.h>

// NOTE: No official symbols exist for this unit. It holds the bowling
// scene and many small virtual getters of its helper classes. Names are
// guesses.
// TODO: Only the small functions are decompiled. The getters' classes are
// not identified, so local structs model the fields they read.

// Set while the game is paused (read by the sound helpers)
extern "C" u8 lbl_804BF9A4;

struct RPBowGetterA {
    u8 _00[0x10];
    void* field_0x10; // at 0x10
    u8 _14[0x8];
    u8 field_0x1C;    // at 0x1C
    u8 field_0x1D;    // at 0x1D
    u8 _1E[0x2];
    void* field_0x20; // at 0x20
    u8 _24[0x10];
    void* field_0x34; // at 0x34
};

struct RPBowGetterB {
    u8 _00[0x4];
    void* field_0x4;    // at 0x4
    u8 _08[0x3C8];
    u8 field_0x3D0;     // at 0x3D0
    u8 field_0x3D1;     // at 0x3D1
    u8 _3D2[0x2];
    void* field_0x3D4;  // at 0x3D4
    void* field_0x3D8;  // at 0x3D8
};

struct RPBowGetterC {
    u8 _00[0x4];
    void* field_0x4;  // at 0x4
    u8 _08[0xD0];
    void* field_0xD8; // at 0xD8
};

extern "C" {

void fn_80315990(u8 paused) {
    lbl_804BF9A4 = paused;
}

int fn_80315914() {
    return 0;
}

int fn_8031590C() {
    return 0;
}

int fn_80315904() {
    return 0;
}

void* fn_803158FC(void* /* pThis */, void* pArg) {
    return pArg;
}

void* fn_803158F4(RPBowGetterC* p) {
    return p->field_0xD8;
}

void* fn_803158EC(RPBowGetterC* p) {
    return p->field_0x4;
}

void* fn_803158E4(RPBowGetterB* p) {
    return p->field_0x3D4;
}

u8 fn_803158DC(RPBowGetterB* p) {
    return p->field_0x3D1;
}

u8 fn_803158D4(RPBowGetterB* p) {
    return p->field_0x3D0;
}

void* fn_803158CC(RPBowGetterB* p) {
    return p->field_0x3D8;
}

void* fn_803158C4(RPBowGetterB* p) {
    return p->field_0x4;
}

void* fn_803158BC(RPBowGetterA* p) {
    return p->field_0x20;
}

u8 fn_803158B4(RPBowGetterA* p) {
    return p->field_0x1D;
}

u8 fn_803158AC(RPBowGetterA* p) {
    return p->field_0x1C;
}

void* fn_803158A4(RPBowGetterA* p) {
    return p->field_0x10;
}

void* fn_8031589C(RPBowGetterA* p) {
    return p->field_0x34;
}

} // extern "C"
