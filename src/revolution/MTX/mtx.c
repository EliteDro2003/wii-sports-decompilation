#include <math.h>
#include <revolution/MTX.h>

f32 Unit01[] = {0.0f, 1.0f};

void PSMTXIdentity(register Mtx mtx) {
    register f32 c_zero, c_one;
    register f32 c_01, c_10;

    c_one = 1.0f;
    c_zero = 0.0f;

    ASM (
        psq_st     c_zero, 8(mtx), 0, 0
        ps_merge01 c_01, c_zero, c_one // 0, 1
        psq_st     c_zero, 24(mtx), 0, 0
        ps_merge10 c_10, c_one, c_zero // 1, 0
        psq_st     c_zero, 32(mtx), 0, 0
        psq_st     c_01, 16(mtx), 0, 0
        psq_st     c_10, 0(mtx), 0, 0
        psq_st     c_10, 40(mtx), 0, 0
    )
}

asm void PSMTXCopy(register const Mtx in, register Mtx out) {
    // clang-format off
    nofralloc

    // Copy two elements at a time
    psq_l  f0, 0(in), 0, 0
    psq_st f0, 0(out), 0, 0
    psq_l  f1, 8(in), 0, 0
    psq_st f1, 8(out), 0, 0
    psq_l  f2, 16(in), 0, 0
    psq_st f2, 16(out), 0, 0
    psq_l  f3, 24(in), 0, 0
    psq_st f3, 24(out), 0, 0
    psq_l  f4, 32(in), 0, 0
    psq_st f4, 32(out), 0, 0
    psq_l  f5, 40(in), 0, 0
    psq_st f5, 40(out), 0, 0
    blr
    // clang-format on
}

asm void PSMTXConcat(register const Mtx a, register const Mtx b,
                     register Mtx prod) {
    // clang-format off
    nofralloc

    // Save the registers that the caller owns, load both matrices
    stwu      r1, -64(r1)
    psq_l     f0, 0(a), 0, 0
    stfd      f14, 8(r1)
    psq_l     f6, 0(b), 0, 0
    lis       r6, Unit01@ha
    psq_l     f7, 8(b), 0, 0
    stfd      f15, 16(r1)
    addi      r6, r6, Unit01@l
    stfd      f31, 40(r1)
    psq_l     f8, 16(b), 0, 0

    // Rows 0 and 1: products with the X and Y elements of A
    ps_muls0  f12, f6, f0
    psq_l     f2, 16(a), 0, 0
    ps_muls0  f13, f7, f0
    psq_l     f31, 0(r6), 0, 0
    ps_muls0  f14, f6, f2
    psq_l     f9, 24(b), 0, 0
    ps_muls0  f15, f7, f2
    psq_l     f1, 8(a), 0, 0
    ps_madds1 f12, f8, f0, f12
    psq_l     f3, 24(a), 0, 0
    ps_madds1 f14, f8, f2, f14
    psq_l     f10, 32(b), 0, 0
    ps_madds1 f13, f9, f0, f13
    psq_l     f11, 40(b), 0, 0
    ps_madds1 f15, f9, f2, f15
    psq_l     f4, 32(a), 0, 0
    psq_l     f5, 40(a), 0, 0

    // Rows 0 and 1: products with the Z elements of A
    ps_madds0 f12, f10, f1, f12
    ps_madds0 f13, f11, f1, f13
    ps_madds0 f14, f10, f3, f14
    ps_madds0 f15, f11, f3, f15

    // Row 2, and the translation (Unit01 selects the W elements)
    psq_st    f12, 0(prod), 0, 0
    ps_muls0  f2, f6, f4
    ps_madds1 f13, f31, f1, f13
    ps_muls0  f0, f7, f4
    psq_st    f14, 16(prod), 0, 0
    ps_madds1 f15, f31, f3, f15
    psq_st    f13, 8(prod), 0, 0
    ps_madds1 f2, f8, f4, f2
    ps_madds1 f0, f9, f4, f0
    ps_madds0 f2, f10, f5, f2
    lfd       f14, 8(r1)
    psq_st    f15, 24(prod), 0, 0
    ps_madds0 f0, f11, f5, f0
    psq_st    f2, 32(prod), 0, 0
    ps_madds1 f0, f31, f5, f0
    lfd       f15, 16(r1)
    psq_st    f0, 40(prod), 0, 0
    lfd       f31, 40(r1)
    addi      r1, r1, 64
    blr
    // clang-format on
}

void PSMTXConcatArray(register const Mtx a, register const Mtx pB,
                      register Mtx pOut, register u32 count) {
    register f32 a0, a1, a2, a3, a4, a5;
    register f32 b0, b1, b2, b3, b4, b5;
    register f32 p0, p1, p2, p3, p4, p5;
    register f32 unit;
    register const f32* pUnit;

    pUnit = Unit01;

    ASM (
        subi      r0, count, 1
        psq_l     a0, 0(a), 0, 0
        psq_l     a1, 8(a), 0, 0
        psq_l     a2, 16(a), 0, 0
        psq_l     a3, 24(a), 0, 0
        psq_l     a4, 32(a), 0, 0
        psq_l     a5, 40(a), 0, 0
        mtctr     r0
        psq_l     b0, 0(pB), 0, 0
        psq_l     b1, 8(pB), 0, 0
        ps_muls0  p0, b0, a0
        psq_l     b2, 16(pB), 0, 0
        ps_muls0  p2, b0, a2
        psq_l     b4, 32(pB), 0, 0
        ps_muls0  p4, b0, a4
        psq_l     b3, 24(pB), 0, 0
        ps_madds1 p0, b2, a0, p0
        psq_l     unit, 0(pUnit), 0, 0
        ps_madds1 p2, b2, a2, p2
        psq_l     b5, 40(pB), 0, 0
        ps_madds1 p4, b2, a4, p4
        ps_muls0  p1, b1, a0
        ps_muls0  p3, b1, a2
        ps_muls0  p5, b1, a4
        ps_madds0 p0, b4, a1, p0
        ps_madds0 p2, b4, a3, p2
        ps_madds0 p4, b4, a5, p4
        ps_madds1 p1, b3, a0, p1
        psq_st    p0, 0(pOut), 0, 0
        ps_madds1 p3, b3, a2, p3
        ps_madds1 p5, b3, a4, p5
        psq_st    p2, 16(pOut), 0, 0

    loop:
        ps_madds0 p1, b5, a1, p1
        psq_l     b0, 48(pB), 0, 0
        ps_madds0 p3, b5, a3, p3
        psq_st    p4, 32(pOut), 0, 0
        ps_madds0 p5, b5, a5, p5
        psq_l     b2, 64(pB), 0, 0
        ps_madd   p1, unit, a1, p1
        psq_l     b4, 80(pB), 0, 0
        ps_muls0  p0, b0, a0
        psq_l     b1, 56(pB), 0, 0
        ps_muls0  p2, b0, a2
        psq_l     b3, 72(pB), 0, 0
        psq_st    p1, 8(pOut), 0, 0
        ps_madd   p3, unit, a3, p3
        ps_madds1 p0, b2, a0, p0
        psq_l     b5, 88(pB), 0, 0
        ps_muls0  p4, b0, a4
        addi      pB, pB, 48
        psq_st    p3, 24(pOut), 0, 0
        ps_madd   p5, unit, a5, p5
        ps_madds1 p2, b2, a2, p2
        ps_madds1 p4, b2, a4, p4
        psq_st    p5, 40(pOut), 0, 0
        ps_madds0 p0, b4, a1, p0
        ps_muls0  p1, b1, a0
        ps_muls0  p3, b1, a2
        ps_muls0  p5, b1, a4
        psq_st    p0, 48(pOut), 0, 0
        ps_madds0 p2, b4, a3, p2
        ps_madds0 p4, b4, a5, p4
        ps_madds1 p1, b3, a0, p1
        psq_st    p2, 64(pOut), 0, 0
        ps_madds1 p3, b3, a2, p3
        ps_madds1 p5, b3, a4, p5
        addi      pOut, pOut, 48
        bdnz      loop
        ps_madds0 p1, b5, a1, p1
        psq_st    p4, 32(pOut), 0, 0
        ps_madds0 p3, b5, a3, p3
        ps_madds0 p5, b5, a5, p5
        ps_madd   p1, unit, a1, p1
        ps_madd   p3, unit, a3, p3
        ps_madd   p5, unit, a5, p5
        psq_st    p1, 8(pOut), 0, 0
        psq_st    p3, 24(pOut), 0, 0
        psq_st    p5, 40(pOut), 0, 0
    )
}

void PSMTXTranspose(register const Mtx in, register Mtx out) {
    register f32 c_zero;
    register f32 row0, row1;
    register f32 work;
    register f32 col0, col1;

    c_zero = 0.0f;

    ASM (
        psq_l      row0, 0(in),  0, 0      // M00, M01
        stfs       c_zero, 44(out)
        psq_l      row1, 16(in), 0, 0      // M10, M11
        ps_merge00 col0, row0, row1        // M00, M10
        psq_l      work, 8(in),  1, 0      // M02, 1
        ps_merge11 col1, row0, row1        // M01, M11
        psq_l      row1, 24(in), 1, 0      // M12, 1
        psq_st     col0, 0(out), 0, 0
        psq_l      row0, 32(in), 0, 0      // M20, M21
        ps_merge00 row1, work, row1        // M02, M12
        psq_st     col1, 16(out), 0, 0
        ps_merge00 col0, row0, c_zero      // M20, 0
        psq_st     row1, 32(out), 0, 0
        ps_merge10 col1, row0, c_zero      // M21, 0
        psq_st     col0, 8(out), 0, 0
        lfs        work, 40(in)            // M22
        psq_st     col1, 24(out), 0, 0
        stfs       work, 40(out)
    )
}

asm u32 PSMTXInverse(register const Mtx in, register Mtx out) {
    // clang-format off
    nofralloc

    // Load the 3x3 part and compute its cofactors
    psq_l      f0, 0(in), 1, 0
    psq_l      f1, 4(in), 0, 0
    psq_l      f2, 16(in), 1, 0
    ps_merge10 f6, f1, f0
    psq_l      f3, 20(in), 0, 0
    psq_l      f4, 32(in), 1, 0
    ps_merge10 f7, f3, f2
    psq_l      f5, 36(in), 0, 0
    ps_mul     f11, f3, f6
    ps_mul     f13, f5, f7
    ps_merge10 f8, f5, f4
    ps_msub    f11, f1, f7, f11
    ps_mul     f12, f1, f8
    ps_msub    f13, f3, f8, f13
    ps_mul     f10, f3, f4
    ps_msub    f12, f5, f6, f12
    ps_mul     f9, f0, f5
    ps_mul     f8, f1, f2
    ps_sub     f6, f6, f6
    ps_msub    f10, f2, f5, f10

    // Determinant, and whether the matrix is singular
    ps_mul     f7, f0, f13
    ps_msub    f9, f1, f4, f9
    ps_madd    f7, f2, f12, f7
    ps_msub    f8, f0, f3, f8
    ps_madd    f7, f4, f11, f7
    ps_cmpo0   cr0, f7, f6
    bne        valid
    li         r3, 0x0
    blr

valid:
    // Reciprocal of the determinant, refined once
    fres       f0, f7
    ps_add     f6, f0, f0
    ps_mul     f5, f0, f0
    ps_nmsub   f0, f7, f5, f6

    // Scale the cofactors, transpose them and transform the translation
    lfs        f1, 12(in)
    ps_muls0   f13, f13, f0
    lfs        f2, 28(in)
    ps_muls0   f12, f12, f0
    lfs        f3, 44(in)
    ps_muls0   f11, f11, f0
    ps_merge00 f5, f13, f12
    ps_muls0   f10, f10, f0
    ps_merge11 f4, f13, f12
    ps_muls0   f9, f9, f0
    psq_st     f5, 0(out), 0, 0
    ps_mul     f6, f13, f1
    psq_st     f4, 16(out), 0, 0
    ps_muls0   f8, f8, f0
    ps_madd    f6, f12, f2, f6
    psq_st     f10, 32(out), 1, 0
    ps_nmadd   f6, f11, f3, f6
    psq_st     f9, 36(out), 1, 0
    ps_mul     f7, f10, f1
    ps_merge00 f5, f11, f6
    psq_st     f8, 40(out), 1, 0
    ps_merge11 f4, f11, f6
    psq_st     f5, 8(out), 0, 0
    ps_madd    f7, f9, f2, f7
    psq_st     f4, 24(out), 0, 0
    ps_nmadd   f7, f8, f3, f7
    li         r3, 0x1
    psq_st     f7, 44(out), 1, 0
    blr
    // clang-format on
}

asm u32 PSMTXInvXpose(register const Mtx in, register Mtx out) {
    // clang-format off
    nofralloc

    // Load the 3x3 part and compute its cofactors
    psq_l      f0, 0(in), 1, 0
    psq_l      f1, 4(in), 0, 0
    psq_l      f2, 16(in), 1, 0
    ps_merge10 f6, f1, f0
    psq_l      f3, 20(in), 0, 0
    psq_l      f4, 32(in), 1, 0
    ps_merge10 f7, f3, f2
    psq_l      f5, 36(in), 0, 0
    ps_mul     f11, f3, f6
    ps_merge10 f8, f5, f4
    ps_mul     f13, f5, f7
    ps_msub    f11, f1, f7, f11
    ps_mul     f12, f1, f8
    ps_msub    f13, f3, f8, f13
    ps_msub    f12, f5, f6, f12
    ps_mul     f10, f3, f4
    ps_mul     f9, f0, f5
    ps_mul     f8, f1, f2
    ps_msub    f10, f2, f5, f10
    ps_msub    f9, f1, f4, f9
    ps_msub    f8, f0, f3, f8

    // Determinant, and whether the matrix is singular
    ps_mul     f7, f0, f13
    ps_sub     f1, f1, f1
    ps_madd    f7, f2, f12, f7
    ps_madd    f7, f4, f11, f7
    ps_cmpo0   cr0, f7, f1
    bne        valid
    li         r3, 0x0
    blr

valid:
    // Reciprocal of the determinant, refined once
    fres       f0, f7
    psq_st     f1, 12(out), 1, 0
    ps_add     f6, f0, f0
    ps_mul     f5, f0, f0
    psq_st     f1, 28(out), 1, 0
    ps_nmsub   f0, f7, f5, f6
    psq_st     f1, 44(out), 1, 0

    // Scale the cofactors, the translation is zero
    ps_muls0   f13, f13, f0
    ps_muls0   f12, f12, f0
    ps_muls0   f11, f11, f0
    psq_st     f13, 0(out), 0, 0
    psq_st     f12, 16(out), 0, 0
    ps_muls0   f10, f10, f0
    ps_muls0   f9, f9, f0
    psq_st     f11, 32(out), 0, 0
    psq_st     f10, 8(out), 1, 0
    ps_muls0   f8, f8, f0
    li         r3, 0x1
    psq_st     f9, 24(out), 1, 0
    psq_st     f8, 40(out), 1, 0
    blr
    // clang-format on
}

void PSMTXRotRad(Mtx mtx, char axis, f32 rad) {
    f32 sinA, cosA;

    sinA = sinf(rad);
    cosA = cosf(rad);
    PSMTXRotTrig(mtx, sinA, cosA, axis);
}

void PSMTXRotTrig(register Mtx mtx, register f32 sinA, register f32 cosA,
                  register char axis) {
    register f32 c_zero, c_one;
    register f32 ns;
    register f32 work;
    register f32 c, s;

    c_zero = 0.0f;
    c_one = 1.0f;

    ASM (
        frsp   s, sinA
        frsp   c, cosA
        ps_neg ns, s

        // Accept both upper and lower case
        ori    r0, axis, 0x20
        cmplwi r0, 'x'
        beq    axis_x
        cmplwi r0, 'y'
        beq    axis_y
        cmplwi r0, 'z'
        beq    axis_z
        b      end

    axis_x:
        psq_st     c_one, 0(mtx), 1, 0
        ps_merge00 work, s, c   // SIN,  COS
        psq_st     c_zero, 4(mtx), 0, 0
        ps_merge00 c_one, c, ns // COS, -SIN
        psq_st     c_zero, 12(mtx), 0, 0
        psq_st     c_zero, 28(mtx), 0, 0
        psq_st     c_zero, 44(mtx), 1, 0
        psq_st     work, 36(mtx), 0, 0
        psq_st     c_one, 20(mtx), 0, 0
        b          end

    axis_y:
        ps_merge00 work, c, c_zero      //  COS, 0
        ps_merge00 c_one, c_zero, c_one //  0,   1
        psq_st     c_zero, 24(mtx), 0, 0
        psq_st     work, 0(mtx), 0, 0
        ps_merge00 ns, ns, c_zero       // -SIN, 0
        ps_merge00 c_zero, s, c_zero    //  SIN, 0
        psq_st     work, 40(mtx), 0, 0
        psq_st     c_one, 16(mtx), 0, 0
        psq_st     c_zero, 8(mtx), 0, 0
        psq_st     ns, 32(mtx), 0, 0
        b          end

    axis_z:
        psq_st     c_zero, 8(mtx), 0, 0
        ps_merge00 work, s, c           // SIN,  COS
        ps_merge00 ns, c, ns            // COS, -SIN
        psq_st     c_zero, 24(mtx), 0, 0
        psq_st     c_zero, 32(mtx), 0, 0
        ps_merge00 c_one, c_one, c_zero // 1,    0
        psq_st     work, 16(mtx), 0, 0
        psq_st     ns, 0(mtx), 0, 0
        psq_st     c_one, 40(mtx), 0, 0

    end:
    )
}

void __PSMTXRotAxisRadInternal(register Mtx mtx, register const Vec* axis,
                               register f32 sinA, register f32 cosA) {
    register f32 work0;
    register f32 c_zero;
    register f32 z, xy;
    register f32 work1, work2, work3, work4, work5;
    register f32 c_three, c_half;
    register f32 c, s;

    c_half = 0.5f;
    c_three = 3.0f;

    ASM (
        // Load the axis, prepare 1 - COS and the squared length
        psq_l      xy, 0(axis), 0, 0
        frsp       c, cosA
        frsp       s, sinA
        ps_mul     work1, xy, xy
        lfs        z, 8(axis)
        fadds      work5, c_half, c_half
        fsubs      c_zero, c_half, c_half
        ps_madd    work2, z, z, work1
        fsubs      work0, work5, c
        ps_merge00 c, c, c
        ps_sum0    work3, work2, z, work1

        // Reciprocal square root, refined once, and normalize the axis
        frsqrte    work4, work3
        fmuls      work1, work4, work4
        fmuls      work2, work4, c_half
        fnmsubs    work1, work1, work3, c_three
        fmuls      work4, work1, work2
        ps_muls0   xy, xy, work4
        ps_muls0   z, z, work4

        // Products of the axis with 1 - COS and SIN
        ps_muls0   work3, xy, work0
        ps_muls0   work4, z, work0
        ps_muls0   c_half, xy, s
        ps_muls1   work2, work3, xy
        ps_muls0   work1, work3, xy
        ps_muls0   work3, work3, z

        // Put everything together and store the result
        fnmsubs    work0, z, s, work2
        ps_neg     xy, c_half
        fmadds     work5, z, s, work2
        ps_sum0    work1, work1, work0, c
        ps_sum0    work0, xy, c_zero, work3
        ps_muls0   work4, work4, z
        ps_sum0    c_three, work3, c_zero, c_half
        psq_st     work1, 0(mtx), 0, 0
        ps_sum0    xy, work3, work3, xy
        ps_sum1    work2, c, work5, work2
        psq_st     work0, 24(mtx), 0, 0
        ps_sum0    work4, work4, c_zero, c
        ps_sum1    work3, c_half, xy, work3
        psq_st     c_three, 8(mtx), 0, 0
        psq_st     work2, 16(mtx), 0, 0
        psq_st     work3, 32(mtx), 0, 0
        psq_st     work4, 40(mtx), 0, 0
    )
}

void PSMTXRotAxisRad(Mtx mtx, const Vec* axis, f32 rad) {
    f32 sinA, cosA;

    sinA = sinf(rad);
    cosA = cosf(rad);
    __PSMTXRotAxisRadInternal(mtx, axis, sinA, cosA);
}

void PSMTXTrans(register Mtx mtx, register f32 x, register f32 y,
                register f32 z) {
    register f32 c_zero, c_one;

    c_zero = 0.0f;
    c_one = 1.0f;

    ASM (
        stfs   x, 12(mtx)
        stfs   y, 28(mtx)
        psq_st c_zero, 4(mtx), 0, 0
        psq_st c_zero, 32(mtx), 0, 0
        stfs   c_zero, 16(mtx)
        stfs   c_one, 20(mtx)
        stfs   c_zero, 24(mtx)
        stfs   c_one, 40(mtx)
        stfs   z, 44(mtx)
        stfs   c_one, 0(mtx)
    )
}

asm void PSMTXTransApply(register const Mtx in, register Mtx out,
                         register f32 x, register f32 y, register f32 z) {
    // clang-format off
    nofralloc

    // Copy the matrix and add the translation to the W elements
    psq_l   f4, 0(in), 0, 0
    frsp    f1, f1
    psq_l   f5, 8(in), 0, 0
    frsp    f2, f2
    psq_l   f7, 24(in), 0, 0
    frsp    f3, f3
    psq_l   f8, 40(in), 0, 0
    psq_st  f4, 0(out), 0, 0
    ps_sum1 f5, f1, f5, f5
    psq_l   f6, 16(in), 0, 0
    psq_st  f5, 8(out), 0, 0
    ps_sum1 f7, f2, f7, f7
    psq_l   f9, 32(in), 0, 0
    psq_st  f6, 16(out), 0, 0
    ps_sum1 f8, f3, f8, f8
    psq_st  f7, 24(out), 0, 0
    psq_st  f9, 32(out), 0, 0
    psq_st  f8, 40(out), 0, 0
    blr
    // clang-format on
}

void PSMTXScale(register Mtx mtx, register f32 x, register f32 y,
                register f32 z) {
    register f32 c_zero;

    c_zero = 0.0f;

    ASM (
        stfs   x, 0(mtx)
        psq_st c_zero, 4(mtx), 0, 0
        psq_st c_zero, 12(mtx), 0, 0
        stfs   y, 20(mtx)
        psq_st c_zero, 24(mtx), 0, 0
        psq_st c_zero, 32(mtx), 0, 0
        stfs   z, 40(mtx)
        stfs   c_zero, 44(mtx)
    )
}

asm void PSMTXScaleApply(register const Mtx in, register Mtx out,
                         register f32 x, register f32 y, register f32 z) {
    // clang-format off
    nofralloc

    // Scale each row by its factor
    frsp     f1, f1
    psq_l    f4, 0(in), 0, 0
    frsp     f2, f2
    psq_l    f5, 8(in), 0, 0
    frsp     f3, f3
    ps_muls0 f4, f4, f1
    psq_l    f6, 16(in), 0, 0
    ps_muls0 f5, f5, f1
    psq_l    f7, 24(in), 0, 0
    ps_muls0 f6, f6, f2
    psq_l    f8, 32(in), 0, 0
    psq_st   f4, 0(out), 0, 0
    ps_muls0 f7, f7, f2
    psq_l    f2, 40(in), 0, 0
    psq_st   f5, 8(out), 0, 0
    ps_muls0 f8, f8, f3
    psq_st   f6, 16(out), 0, 0
    ps_muls0 f2, f2, f3
    psq_st   f7, 24(out), 0, 0
    psq_st   f8, 32(out), 0, 0
    psq_st   f2, 40(out), 0, 0
    blr
    // clang-format on
}

void PSMTXQuat(register Mtx mtx, register const Quaternion* quat) {
    register f32 c_zero, c_one, c_two;
    register f32 scale;
    register f32 xy, zw;
    register f32 work0, work1, work2, work3;
    register f32 work4, work5, work6, work7;

    c_one = 1.0f;

    ASM (
        // Load the quaternion, compute its products and the squared length
        psq_l      xy, 0(quat), 0, 0
        psq_l      zw, 8(quat), 0, 0
        ps_mul     work0, xy, xy
        ps_merge10 work3, xy, xy
        fsubs      c_zero, c_one, c_one
        ps_madd    work2, zw, zw, work0
        ps_muls1   work4, zw, zw
        fadds      c_two, c_one, c_one
        psq_st     c_zero, 12(mtx), 1, 0
        ps_sum0    scale, work2, work2, work2
        ps_mul     work1, zw, zw
        psq_st     c_zero, 44(mtx), 1, 0
        ps_madd    work6, xy, work3, work4

        // Reciprocal of the squared length, refined once, times two
        fres       work7, scale
        ps_nmsub   scale, scale, work7, c_two
        ps_muls1   work5, work3, zw
        ps_msub    work4, xy, work3, work4
        ps_mul     scale, work7, scale
        ps_madds0  work3, xy, zw, work5
        ps_sum1    work2, work1, work2, work0
        fmuls      scale, scale, c_two
        ps_nmsub   work5, work5, c_two, work3
        ps_sum0    work0, work0, work0, work0

        // Scale the products and store the result
        ps_mul     work3, work3, scale
        ps_mul     work5, work5, scale
        ps_nmsub   work2, work2, scale, c_one
        ps_mul     work6, work6, scale
        psq_st     work3, 8(mtx), 1, 0
        ps_mul     work4, work4, scale
        ps_merge10 work1, work5, c_zero
        ps_merge00 zw, work6, work2
        ps_merge10 xy, work2, work4
        ps_merge01 work7, work5, work3
        psq_st     work1, 24(mtx), 0, 0
        ps_nmsub   work0, work0, scale, c_one
        psq_st     zw, 16(mtx), 0, 0
        psq_st     work0, 40(mtx), 1, 0
        psq_st     xy, 0(mtx), 0, 0
        psq_st     work7, 32(mtx), 0, 0
    )
}

void C_MTXLookAt(Mtx mtx, const Vec* pos, const Vec* up, const Vec* target) {
    Vec look, right, camUp;

    look.x = pos->x - target->x;
    look.y = pos->y - target->y;
    look.z = pos->z - target->z;
    PSVECNormalize(&look, &look);

    PSVECCrossProduct(up, &look, &right);
    PSVECNormalize(&right, &right);

    PSVECCrossProduct(&look, &right, &camUp);

    mtx[0][0] = right.x;
    mtx[0][1] = right.y;
    mtx[0][2] = right.z;
    mtx[0][3] = -(pos->x * right.x + pos->y * right.y + pos->z * right.z);

    mtx[1][0] = camUp.x;
    mtx[1][1] = camUp.y;
    mtx[1][2] = camUp.z;
    mtx[1][3] = -(pos->x * camUp.x + pos->y * camUp.y + pos->z * camUp.z);

    mtx[2][0] = look.x;
    mtx[2][1] = look.y;
    mtx[2][2] = look.z;
    mtx[2][3] = -(pos->x * look.x + pos->y * look.y + pos->z * look.z);
}

void C_MTXLightFrustum(Mtx mtx, f32 t, f32 b, f32 l, f32 r, f32 n, f32 scaleS,
                       f32 scaleT, f32 transS, f32 transT) {
    f32 invrange;

    invrange = 1.0f / (r - l);
    mtx[0][0] = scaleS * (2.0f * n * invrange);
    mtx[0][1] = 0.0f;
    mtx[0][2] = scaleS * (invrange * (r + l)) - transS;
    mtx[0][3] = 0.0f;

    invrange = 1.0f / (t - b);
    mtx[1][0] = 0.0f;
    mtx[1][1] = scaleT * (2.0f * n * invrange);
    mtx[1][2] = scaleT * (invrange * (t + b)) - transT;
    mtx[1][3] = 0.0f;

    mtx[2][0] = 0.0f;
    mtx[2][1] = 0.0f;
    mtx[2][2] = -1.0f;
    mtx[2][3] = 0.0f;
}

void C_MTXLightPerspective(Mtx mtx, f32 fovy, f32 aspect, f32 scaleS,
                           f32 scaleT, f32 transS, f32 transT) {
    f32 rad, cot;

    rad = M_PI / 180.0f * (0.5f * fovy);
    cot = 1.0f / tanf(rad);

    mtx[0][0] = scaleS * (cot / aspect);
    mtx[0][1] = 0.0f;
    mtx[0][2] = -transS;
    mtx[0][3] = 0.0f;

    mtx[1][0] = 0.0f;
    mtx[1][1] = cot * scaleT;
    mtx[1][2] = -transT;
    mtx[1][3] = 0.0f;

    mtx[2][0] = 0.0f;
    mtx[2][1] = 0.0f;
    mtx[2][2] = -1.0f;
    mtx[2][3] = 0.0f;
}

void C_MTXLightOrtho(Mtx mtx, f32 t, f32 b, f32 l, f32 r, f32 scaleS,
                     f32 scaleT, f32 transS, f32 transT) {
    f32 invrange;

    invrange = 1.0f / (r - l);
    mtx[0][0] = 2.0f * invrange * scaleS;
    mtx[0][1] = 0.0f;
    mtx[0][2] = 0.0f;
    mtx[0][3] = scaleS * (invrange * -(r + l)) + transS;

    invrange = 1.0f / (t - b);
    mtx[1][0] = 0.0f;
    mtx[1][1] = 2.0f * invrange * scaleT;
    mtx[1][2] = 0.0f;
    mtx[1][3] = scaleT * (invrange * -(t + b)) + transT;

    mtx[2][0] = 0.0f;
    mtx[2][1] = 0.0f;
    mtx[2][2] = 0.0f;
    mtx[2][3] = 1.0f;
}
