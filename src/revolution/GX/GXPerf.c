#include <revolution/GX.h>

void GXSetGPMetric(GXPerf0 perf0, GXPerf1 perf1) {
    // Stop the old counters
    switch (gxdt->perf0) {
    case GX_PERF0_0:
    case GX_PERF0_1:
    case GX_PERF0_2:
    case GX_PERF0_3:
    case GX_PERF0_4:
    case GX_PERF0_5:
    case GX_PERF0_6:
    case GX_PERF0_7:
    case GX_PERF0_8:
    case GX_PERF0_9:
    case GX_PERF0_10:
    case GX_PERF0_34: {
        GX_XF_LOAD_REG(GX_XF_REG_PERF0, 0);
        break;
    }

    case GX_PERF0_11:
    case GX_PERF0_12:
    case GX_PERF0_13:
    case GX_PERF0_14:
    case GX_PERF0_15:
    case GX_PERF0_16:
    case GX_PERF0_17:
    case GX_PERF0_18:
    case GX_PERF0_19:
    case GX_PERF0_20:
    case GX_PERF0_21:
    case GX_PERF0_22:
    case GX_PERF0_23:
    case GX_PERF0_24:
    case GX_PERF0_25:
    case GX_PERF0_26: {
        GX_BP_LOAD_REG(GX_BP_REG_PERF0TRI << GX_BP_OPCODE_SHIFT);
        break;
    }

    case GX_PERF0_27:
    case GX_PERF0_28:
    case GX_PERF0_29:
    case GX_PERF0_30:
    case GX_PERF0_31:
    case GX_PERF0_32:
    case GX_PERF0_33: {
        GX_BP_LOAD_REG(GX_BP_REG_PERF0QUAD << GX_BP_OPCODE_SHIFT);
        break;
    }

    case GX_PERF0_35: {
        break;
    }

    default: {
        break;
    }
    }

    switch (gxdt->perf1) {
    case GX_PERF1_0:
    case GX_PERF1_1:
    case GX_PERF1_2:
    case GX_PERF1_3:
    case GX_PERF1_4:
    case GX_PERF1_5:
    case GX_PERF1_6:
    case GX_PERF1_7:
    case GX_PERF1_8:
    case GX_PERF1_21: {
        GX_BP_LOAD_REG(GX_BP_REG_PERF1 << GX_BP_OPCODE_SHIFT);
        break;
    }

    case GX_PERF1_9:
    case GX_PERF1_10:
    case GX_PERF1_11:
    case GX_PERF1_12:
    case GX_PERF1_13:
    case GX_PERF1_14:
    case GX_PERF1_15:
    case GX_PERF1_16: {
        GX_CP_SET_PERFSEL_SEL(gxdt->perfSel, 0);
        GX_CP_LOAD_REG(GX_CP_REG_PERFSEL, gxdt->perfSel);
        break;
    }

    case GX_PERF1_17:
    case GX_PERF1_18:
    case GX_PERF1_19:
    case GX_PERF1_20: {
        __cpReg[GX_CP_MMIO_PERFSEL] = 0;
        break;
    }

    case GX_PERF1_22: {
        break;
    }

    default: {
        break;
    }
    }

    // Start the new counters
    gxdt->perf0 = perf0;
    switch (gxdt->perf0) {
    case GX_PERF0_0: {
        GX_XF_LOAD_REG(GX_XF_REG_PERF0, 0x273);
        break;
    }

    case GX_PERF0_1: {
        GX_XF_LOAD_REG(GX_XF_REG_PERF0, 0x14A);
        break;
    }

    case GX_PERF0_2: {
        GX_XF_LOAD_REG(GX_XF_REG_PERF0, 0x16B);
        break;
    }

    case GX_PERF0_3: {
        GX_XF_LOAD_REG(GX_XF_REG_PERF0, 0x84);
        break;
    }

    case GX_PERF0_4: {
        GX_XF_LOAD_REG(GX_XF_REG_PERF0, 0xC6);
        break;
    }

    case GX_PERF0_5: {
        GX_XF_LOAD_REG(GX_XF_REG_PERF0, 0x210);
        break;
    }

    case GX_PERF0_6: {
        GX_XF_LOAD_REG(GX_XF_REG_PERF0, 0x252);
        break;
    }

    case GX_PERF0_7: {
        GX_XF_LOAD_REG(GX_XF_REG_PERF0, 0x231);
        break;
    }

    case GX_PERF0_8: {
        GX_XF_LOAD_REG(GX_XF_REG_PERF0, 0x1AD);
        break;
    }

    case GX_PERF0_9: {
        GX_XF_LOAD_REG(GX_XF_REG_PERF0, 0x1CE);
        break;
    }

    case GX_PERF0_34: {
        GX_XF_LOAD_REG(GX_XF_REG_PERF0, 0x21);
        break;
    }

    case GX_PERF0_10: {
        GX_XF_LOAD_REG(GX_XF_REG_PERF0, 0x153);
        break;
    }

    case GX_PERF0_11: {
        GX_BP_LOAD_REG(GX_BP_REG_PERF0TRI << GX_BP_OPCODE_SHIFT | 0xAE7F);
        break;
    }

    case GX_PERF0_12: {
        GX_BP_LOAD_REG(GX_BP_REG_PERF0TRI << GX_BP_OPCODE_SHIFT | 0x8E7F);
        break;
    }

    case GX_PERF0_13: {
        GX_BP_LOAD_REG(GX_BP_REG_PERF0TRI << GX_BP_OPCODE_SHIFT | 0x9E7F);
        break;
    }

    case GX_PERF0_14: {
        GX_BP_LOAD_REG(GX_BP_REG_PERF0TRI << GX_BP_OPCODE_SHIFT | 0x1E7F);
        break;
    }

    case GX_PERF0_15: {
        GX_BP_LOAD_REG(GX_BP_REG_PERF0TRI << GX_BP_OPCODE_SHIFT | 0xAC3F);
        break;
    }

    case GX_PERF0_16: {
        GX_BP_LOAD_REG(GX_BP_REG_PERF0TRI << GX_BP_OPCODE_SHIFT | 0xAC7F);
        break;
    }

    case GX_PERF0_17: {
        GX_BP_LOAD_REG(GX_BP_REG_PERF0TRI << GX_BP_OPCODE_SHIFT | 0xACBF);
        break;
    }

    case GX_PERF0_18: {
        GX_BP_LOAD_REG(GX_BP_REG_PERF0TRI << GX_BP_OPCODE_SHIFT | 0xACFF);
        break;
    }

    case GX_PERF0_19: {
        GX_BP_LOAD_REG(GX_BP_REG_PERF0TRI << GX_BP_OPCODE_SHIFT | 0xAD3F);
        break;
    }

    case GX_PERF0_20: {
        GX_BP_LOAD_REG(GX_BP_REG_PERF0TRI << GX_BP_OPCODE_SHIFT | 0xAD7F);
        break;
    }

    case GX_PERF0_21: {
        GX_BP_LOAD_REG(GX_BP_REG_PERF0TRI << GX_BP_OPCODE_SHIFT | 0xADBF);
        break;
    }

    case GX_PERF0_22: {
        GX_BP_LOAD_REG(GX_BP_REG_PERF0TRI << GX_BP_OPCODE_SHIFT | 0xADFF);
        break;
    }

    case GX_PERF0_23: {
        GX_BP_LOAD_REG(GX_BP_REG_PERF0TRI << GX_BP_OPCODE_SHIFT | 0xAE3F);
        break;
    }

    case GX_PERF0_24: {
        GX_BP_LOAD_REG(GX_BP_REG_PERF0TRI << GX_BP_OPCODE_SHIFT | 0xA27F);
        break;
    }

    case GX_PERF0_25: {
        GX_BP_LOAD_REG(GX_BP_REG_PERF0TRI << GX_BP_OPCODE_SHIFT | 0xA67F);
        break;
    }

    case GX_PERF0_26: {
        GX_BP_LOAD_REG(GX_BP_REG_PERF0TRI << GX_BP_OPCODE_SHIFT | 0xAA7F);
        break;
    }

    case GX_PERF0_27: {
        GX_BP_LOAD_REG(GX_BP_REG_PERF0QUAD << GX_BP_OPCODE_SHIFT | 0x2C0C6);
        break;
    }

    case GX_PERF0_28: {
        GX_BP_LOAD_REG(GX_BP_REG_PERF0QUAD << GX_BP_OPCODE_SHIFT | 0x2C16B);
        break;
    }

    case GX_PERF0_29: {
        GX_BP_LOAD_REG(GX_BP_REG_PERF0QUAD << GX_BP_OPCODE_SHIFT | 0x2C0E7);
        break;
    }

    case GX_PERF0_30: {
        GX_BP_LOAD_REG(GX_BP_REG_PERF0QUAD << GX_BP_OPCODE_SHIFT | 0x2C108);
        break;
    }

    case GX_PERF0_31: {
        GX_BP_LOAD_REG(GX_BP_REG_PERF0QUAD << GX_BP_OPCODE_SHIFT | 0x2C129);
        break;
    }

    case GX_PERF0_32: {
        GX_BP_LOAD_REG(GX_BP_REG_PERF0QUAD << GX_BP_OPCODE_SHIFT | 0x2C14A);
        break;
    }

    case GX_PERF0_33: {
        GX_BP_LOAD_REG(GX_BP_REG_PERF0QUAD << GX_BP_OPCODE_SHIFT | 0x2C1AD);
        break;
    }

    case GX_PERF0_35: {
        break;
    }

    default: {
        break;
    }
    }

    gxdt->perf1 = perf1;
    switch (gxdt->perf1) {
    case GX_PERF1_0: {
        GX_BP_LOAD_REG(GX_BP_REG_PERF1 << GX_BP_OPCODE_SHIFT | 0x42);
        break;
    }

    case GX_PERF1_1: {
        GX_BP_LOAD_REG(GX_BP_REG_PERF1 << GX_BP_OPCODE_SHIFT | 0x84);
        break;
    }

    case GX_PERF1_2: {
        GX_BP_LOAD_REG(GX_BP_REG_PERF1 << GX_BP_OPCODE_SHIFT | 0x63);
        break;
    }

    case GX_PERF1_3: {
        GX_BP_LOAD_REG(GX_BP_REG_PERF1 << GX_BP_OPCODE_SHIFT | 0x129);
        break;
    }

    case GX_PERF1_8: {
        GX_BP_LOAD_REG(GX_BP_REG_PERF1 << GX_BP_OPCODE_SHIFT | 0x252);
        break;
    }

    case GX_PERF1_21: {
        GX_BP_LOAD_REG(GX_BP_REG_PERF1 << GX_BP_OPCODE_SHIFT | 0x21);
        break;
    }

    case GX_PERF1_4: {
        GX_BP_LOAD_REG(GX_BP_REG_PERF1 << GX_BP_OPCODE_SHIFT | 0x14B);
        break;
    }

    case GX_PERF1_5: {
        GX_BP_LOAD_REG(GX_BP_REG_PERF1 << GX_BP_OPCODE_SHIFT | 0x18D);
        break;
    }

    case GX_PERF1_6: {
        GX_BP_LOAD_REG(GX_BP_REG_PERF1 << GX_BP_OPCODE_SHIFT | 0x1CF);
        break;
    }

    case GX_PERF1_7: {
        GX_BP_LOAD_REG(GX_BP_REG_PERF1 << GX_BP_OPCODE_SHIFT | 0x211);
        break;
    }

    case GX_PERF1_9: {
        GX_CP_SET_PERFSEL_SEL(gxdt->perfSel, 2);
        GX_CP_LOAD_REG(GX_CP_REG_PERFSEL, gxdt->perfSel);
        break;
    }

    case GX_PERF1_10: {
        GX_CP_SET_PERFSEL_SEL(gxdt->perfSel, 3);
        GX_CP_LOAD_REG(GX_CP_REG_PERFSEL, gxdt->perfSel);
        break;
    }

    case GX_PERF1_11: {
        GX_CP_SET_PERFSEL_SEL(gxdt->perfSel, 4);
        GX_CP_LOAD_REG(GX_CP_REG_PERFSEL, gxdt->perfSel);
        break;
    }

    case GX_PERF1_12: {
        GX_CP_SET_PERFSEL_SEL(gxdt->perfSel, 5);
        GX_CP_LOAD_REG(GX_CP_REG_PERFSEL, gxdt->perfSel);
        break;
    }

    case GX_PERF1_13: {
        GX_CP_SET_PERFSEL_SEL(gxdt->perfSel, 6);
        GX_CP_LOAD_REG(GX_CP_REG_PERFSEL, gxdt->perfSel);
        break;
    }

    case GX_PERF1_14: {
        GX_CP_SET_PERFSEL_SEL(gxdt->perfSel, 7);
        GX_CP_LOAD_REG(GX_CP_REG_PERFSEL, gxdt->perfSel);
        break;
    }

    case GX_PERF1_15: {
        GX_CP_SET_PERFSEL_SEL(gxdt->perfSel, 9);
        GX_CP_LOAD_REG(GX_CP_REG_PERFSEL, gxdt->perfSel);
        break;
    }

    case GX_PERF1_16: {
        GX_CP_SET_PERFSEL_SEL(gxdt->perfSel, 8);
        GX_CP_LOAD_REG(GX_CP_REG_PERFSEL, gxdt->perfSel);
        break;
    }

    case GX_PERF1_17: {
        __cpReg[GX_CP_MMIO_PERFSEL] = 2;
        break;
    }

    case GX_PERF1_18: {
        __cpReg[GX_CP_MMIO_PERFSEL] = 3;
        break;
    }

    case GX_PERF1_19: {
        __cpReg[GX_CP_MMIO_PERFSEL] = 4;
        break;
    }

    case GX_PERF1_20: {
        __cpReg[GX_CP_MMIO_PERFSEL] = 5;
        break;
    }

    case GX_PERF1_22: {
        break;
    }

    default: {
        break;
    }
    }

    gxdt->lastWriteWasXF = FALSE;
}

void GXClearGPMetric(void) {
    __cpReg[GX_CP_MMIO_CLEAR] = 1 << 2;
}
