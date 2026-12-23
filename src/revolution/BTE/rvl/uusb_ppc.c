/*
 * USB driver for the Bluetooth controller. Written from the code of the game.
 * The names of the functions and of most variables come from the symbol map, and
 * some fields are named in the messages. All other names are guessed.
 */

#include "bt_target.h"
#include "bt_types.h"
#include "gki.h"
#include "btu.h"
#include "l2c_int.h"
#include "hcisu.h"

#include <revolution/BTE/rvl/uusb_ppc.h>
#include <revolution/IPC.h>
#include <revolution/OS.h>
#include <revolution/USB.h>

/* USB ids of the Bluetooth controller of the console */
#define UUSB_DEFAULT_VID 0x57E
#define UUSB_DEFAULT_PID 0x305

/* Buffers for commands and events, and for ACL data */
#define UUSB_CMD_BUF_SIZE 660
#define UUSB_CMD_BUF_COUNT 45
#define UUSB_ACL_BUF_SIZE 1800
#define UUSB_ACL_BUF_COUNT 30

/* The USB driver needs aligned data */
#define UUSB_ALIGN 32
#define UUSB_ALIGN_DATA(p_msg)                                                 \
    ((UINT8*)(((UINT32)((p_msg) + 1) + UUSB_ALIGN - 1) & ~(UUSB_ALIGN - 1)))

/* Bytes of a buffer that can not hold data because of the alignment */
#define UUSB_BUF_OVERHEAD (BT_HDR_SIZE + UUSB_ALIGN)

/* Number of writes that can be active at the same time */
#define UUSB_MAX_WRITES 5

/* A longer ACL packet is reported */
#define UUSB_LONG_ACL_LEN 190

#define UUSB_CTRL_REQUEST_TYPE 0x20
#define UUSB_STACK_SIZE 0x1000

/* Errors of the USB driver, as the messages name them */
#define UUSB_ERROR_QFULL -8
#define UUSB_ERROR_FAIL_ALLOC -22

/* States. Only the name of the second one is known. */
enum {
    UUSB_PPC_CLOSED_ST = 0,
    UUSB_PPC_OPENED_ST = 2,
    UUSB_PPC_REGISTERED_ST = 4,
    UUSB_PPC_UNREGISTERED_ST = 5
};

typedef struct {
    IPCResult devId; /* at 0x0, file descriptor of the device */
    UINT8 unused_0x4[0x10 - 0x4];
    UINT8 bulk_out_ep; /* at 0x10 */
    UINT8 bulk_in_ep;  /* at 0x11 */
    UINT8 intr_in_ep;  /* at 0x12 */
    UINT8 ctrl_ep;     /* at 0x13 */
    INT32 vid;         /* at 0x14 */
    INT32 pid;         /* at 0x18 */
    UINT8 hci_cmd_usb_pool_id; /* at 0x1C */
    UINT8 hci_acl_usb_pool_id; /* at 0x1D */
    UUSBCallback p_cback;      /* at 0x20 */
    UUSBReg* p_reg;            /* at 0x24 */
    BOOLEAN trace_state;       /* at 0x28, TRUE to print the messages */
    UINT8 usb_state;           /* at 0x29 */
    UINT8 unused_0x2A;
    BOOLEAN intr_read_active; /* at 0x2B */
    BUFFER_Q bulk_q;          /* at 0x2C, ACL data that waits */
    UINT8 bulk_writes;        /* at 0x38, active writes */
    BUFFER_Q ctrl_q;          /* at 0x3C, commands that wait */
    UINT8 ctrl_writes;        /* at 0x48, active writes */
} tUUSB_CB;

/* The original has one macro or two for its HCISU_LOG and HCISU_ERR messages.
   Both kinds are printed under the same condition. */
#define UUSB_TRACE(args)                                                       \
    {                                                                          \
        if (usb.trace_state) {                                                 \
            OSReport args;                                                     \
        }                                                                      \
    }

#define UUSB_STARS                                                             \
    "HCISU_ERR: "                                                              \
    "*************************************************************************" \
    "************\n"

tUUSB_CB usb;

/* Stacks for the stack code that runs in the callbacks */
static UINT8 __uusb_ppc_stack1[UUSB_STACK_SIZE] __attribute__((aligned(32)));
UINT8 __uusb_ppc_stack2[UUSB_STACK_SIZE] __attribute__((aligned(32)));

int wait4hci = 1;
IPCResult __ntd_ios_file_descriptor = -1;

UINT8 uusb_g_usb_devid_found = FALSE;
UINT8 uusb_g_trace_state_initialized = FALSE;

/* Settings that a program can change before the start. The game does not. */
UINT32 __ntd_ohci = 0;
UINT32 __ntd_ohci_init_flag = 0;
UINT8 __ntd_pid_vid_specified = 0;
INT32 __ntd_vid = 0;
INT32 __ntd_pid = 0;

void uusb_issue_bulk_read(void);
void uusb_issue_intr_read(void);

/* Memory that the Bluetooth stack needs */
u32 __ntd_get_allocated_mem_size(void) {
    return 0x14A78;
}

/* Called when the device is closed */
void uusb_CloseDeviceCB(IPCResult result, void* p_arg) {
    usb.devId = 0;
    usb.bulk_out_ep = 0;
    usb.bulk_in_ep = 0;
    usb.intr_in_ep = 0;
    usb.ctrl_ep = 0;
    uusb_g_usb_devid_found = FALSE;

    IUSB_CloseLib();

    GKI_disable();
    usb.trace_state = FALSE;
    usb.usb_state = UUSB_PPC_UNREGISTERED_ST;
    uusb_g_trace_state_initialized = FALSE;
    GKI_enable();

    if (usb.p_cback != NULL) {
        usb.p_cback(UUSB_EVT_CLOSED, result);
    }
}

/* Called when an HCI event has arrived */
void uusb_ReadIntrDataCB(IPCResult result, void* p_arg) {
    BT_HDR* p_buf = (BT_HDR*)p_arg;
    BT_HDR* p_msg;
    UINT8* p;
    UINT32 cp_len;
    int i;

    UUSB_TRACE(("HCISU_LOG: uusb_ReadIntrDataCB called\n"));

    usb.intr_read_active = FALSE;

    if (usb.usb_state != UUSB_PPC_OPENED_ST) {
        UUSB_TRACE(("HCISU_ERR: uusb_ReadIntrDataCB: usb_state != "
                    "UUSB_PPC_OPENED_ST\n"));
        UUSB_TRACE(("HCISU_ERR: ************\n* uusb_ReadIntrDataCB(): "
                    "usb_state != UUSB_PPC_OPENED_ST - stop "
                    "reading\n************\n"));
        GKI_freebuf(p_buf);
        GKI_delete_pool(usb.hci_cmd_usb_pool_id);
        usb.hci_cmd_usb_pool_id = GKI_INVALID_POOL;
        return;
    }

    if (p_buf > (BT_HDR*)NULL) {
        if (result <= 0) {
            UUSB_TRACE(("HCISU_ERR: uusb_ReadIntrDataCB(): Got Error code %d\n",
                        result));
            GKI_freebuf(p_buf);
        } else if ((p_msg = GKI_getpoolbuf(HCI_CMD_POOL_ID)) == NULL) {
            GKI_freebuf(p_buf);
        } else {
            p_buf->event = BT_EVT_TO_BTU_HCI_EVT;
            p_buf->len = result;

            cp_len = p_buf->len + p_buf->offset + BT_HDR_SIZE;
            cp_len = (cp_len & ~3) + 4;
            memcpy(p_msg, p_buf, cp_len);

            UUSB_TRACE(("HCISU_LOG: uusb_ReadIntrDataCB: len(%d) offset (%d) "
                        "cp_len(%d) data = ",
                        p_msg->len, p_msg->offset, cp_len));

            p = (UINT8*)(p_msg + 1) + p_msg->offset;
            for (i = 0; i < result; i++) {
                UUSB_TRACE(("%02x ", *p));
                p++;
            }
            UUSB_TRACE(("\n"));

            OSSwitchFiberEx((u32)p_msg, 0, 0, 0, bta_ci_hci_msg_handler,
                            __uusb_ppc_stack1 + UUSB_STACK_SIZE);
            GKI_freebuf(p_buf);
        }
    }

    uusb_issue_intr_read();
}

/* Called when ACL data has arrived */
void uusb_ReadBulkDataCB(IPCResult result, void* p_arg) {
    BT_HDR* p_buf = (BT_HDR*)p_arg;
    BT_HDR* p_msg;
    UINT8* p;
    UINT32 cp_len;
    int i;

    if (usb.usb_state != UUSB_PPC_OPENED_ST) {
        UUSB_TRACE(("HCISU_ERR: uusb_readBulkDataCB: usb_state != "
                    "UUSB_PPC_OPENED_ST\n"));
        UUSB_TRACE(("HCISU_ERR: ****\n* uusb_readBulkDataCB(): usb_state != "
                    "UUSB_PPC_OPENED_ST - stop reading\n****\n"));
        GKI_freebuf(p_buf);
        GKI_delete_pool(usb.hci_acl_usb_pool_id);
        usb.hci_acl_usb_pool_id = GKI_INVALID_POOL;
        return;
    }

    if (result <= 0) {
        UUSB_TRACE(("HCISU_ERR: uusb_ReadBulkDataCB(): Got Error code %d\n",
                    result));
        GKI_freebuf(p_buf);
    } else {
        p_buf->len = result;

        if ((p_msg = GKI_getpoolbuf(HCI_ACL_POOL_ID)) == NULL) {
            GKI_freebuf(p_buf);
        } else {
            cp_len = p_buf->len + p_buf->offset + BT_HDR_SIZE;
            cp_len = (cp_len & ~3) + 4;
            memcpy(p_msg, p_buf, cp_len);

            UUSB_TRACE(("HCISU_LOG: uusb_ReadBulkDataCB: len(%d) offset(%d) "
                        "cp_len(%d) data = ",
                        p_msg->len, p_msg->offset, cp_len));

            p = (UINT8*)(p_msg + 1) + p_msg->offset;
            for (i = 0; i < p_msg->len; i++) {
                UUSB_TRACE(("%02x ", *p));
                p++;
            }
            UUSB_TRACE(("\n"));

            /* The packet can be a part of an L2CAP message */
            p_msg = l2cap_link_chk_pkt_start(p_msg);
            if (p_msg > (BT_HDR*)NULL && l2cap_link_chk_pkt_end()) {
                OSSwitchFiberEx((u32)p_msg, 0, 0, 0, bta_ci_hci_msg_handler,
                                __uusb_ppc_stack2 + UUSB_STACK_SIZE);
            }
            GKI_freebuf(p_buf);
        }
    }

    uusb_issue_bulk_read();
}

/* Starts to wait for ACL data */
void uusb_issue_bulk_read(void) {
    BT_HDR* p_buf;
    UINT8* p_data;
    IPCResult result;

    while (TRUE) {
        p_buf = GKI_getpoolbuf(usb.hci_acl_usb_pool_id);
        if (p_buf != NULL) {
            break;
        }

        UUSB_TRACE(("HCISU_ERR: ****\n* uusb_issue_bulk_read(): unable to get "
                    "buffer - try again\n****\n"));
    }

    p_buf->event = BT_EVT_TO_BTU_HCI_ACL;
    p_buf->len = 0;
    p_data = UUSB_ALIGN_DATA(p_buf);
    p_buf->offset = p_data - (UINT8*)(p_buf + 1);

    result = IUSB_ReadBlkMsgAsync(
        usb.devId, usb.bulk_in_ep,
        GKI_get_buf_size(p_buf) - UUSB_BUF_OVERHEAD - p_buf->offset, p_data,
        uusb_ReadBulkDataCB, p_buf);

    if (result != 0) {
        UUSB_TRACE(("HCISU_ERR: uusb_issue_bulk_read: IUSB_ReadBlkMsgAsync "
                    "failed with err = %d\n",
                    result));
        UUSB_TRACE(("HCISU_ERR: ****\n* uusb_issue_bulk_read: "
                    "IUSB_ReadBlkMsgAsync failed with err = %d\n****\n",
                    result));
        GKI_freebuf(p_buf);
    }
}

/* Starts to wait for an HCI event */
void uusb_issue_intr_read(void) {
    BT_HDR* p_buf;
    UINT8* p_data;
    IPCResult result;

    while (TRUE) {
        p_buf = GKI_getpoolbuf(usb.hci_cmd_usb_pool_id);
        if (p_buf != NULL) {
            break;
        }

        UUSB_TRACE(("HCISU_ERR: ****\n* uusb_issue_intr_read(): unable to get "
                    "buffer - try again\n****\n"));
    }

    p_buf->event = BT_EVT_TO_BTU_HCI_EVT;
    p_buf->len = 0;
    p_data = UUSB_ALIGN_DATA(p_buf);
    p_buf->offset = p_data - (UINT8*)(p_buf + 1);

    result = IUSB_ReadIntrMsgAsync(
        usb.devId, usb.intr_in_ep,
        GKI_get_buf_size(p_buf) - UUSB_BUF_OVERHEAD - p_buf->offset, p_data,
        uusb_ReadIntrDataCB, p_buf);

    if (result != 0) {
        UUSB_TRACE(("HCISU_ERR: IUSB_ReadIntrMsgAsync failed with err = %d\n",
                    result));
        UUSB_TRACE(("HCISU_ERR: ****\n* uusb_issue_intr_read(): "
                    "IUSB_ReadIntrMsgAsync failed with err = %d\n****\n",
                    result));
        GKI_freebuf(p_buf);
    }

    usb.intr_read_active = TRUE;
}

/* Called when a command is sent. Sends the next one. */
void uusb_WriteCtrlDataCB(IPCResult result, void* p_arg) {
    BT_HDR* p_buf = (BT_HDR*)p_arg;

    UUSB_TRACE(
        ("HCISU_LOG: uusb_WriteCtrlDataCB called with err = %d\n", result));

    if (result < 0) {
        UUSB_TRACE(
            ("HCISU_ERR: uusb_WriteCtrlDataCB(): Got error (%d)\n", result));
    }

    if (p_buf != NULL) {
        GKI_freebuf(p_buf);
        GKI_disable();
        usb.ctrl_writes--;
        GKI_enable();
    }

    if (usb.ctrl_writes < UUSB_MAX_WRITES && usb.ctrl_q.count != 0) {
        p_buf = GKI_dequeue(&usb.ctrl_q);

        result = IUSB_WriteCtrlMsgAsync(
            usb.devId, UUSB_CTRL_REQUEST_TYPE, 0, 0, 0, p_buf->len,
            (UINT8*)(p_buf + 1) + p_buf->offset, uusb_WriteCtrlDataCB, p_buf);

        if (result < 0) {
            UUSB_TRACE(("HCISU_ERR: uusb_WriteCtrlDataCB(): error - unable to "
                        "write data packet\n"));
            GKI_enqueue_head(&usb.ctrl_q, p_buf);
        } else {
            GKI_disable();
            usb.ctrl_writes++;
            GKI_enable();
        }
    }
}

/* Called when ACL data is sent. Sends the next packet. */
void uusb_WriteBulkDataCB(IPCResult result, void* p_arg) {
    BT_HDR* p_buf = (BT_HDR*)p_arg;

    UUSB_TRACE(
        ("HCISU_LOG: uusb_WriteBulkDataCB called with err = %d\n", result));

    if (result < 0) {
        UUSB_TRACE(
            ("HCISU_ERR: uusb_WriteBulkDataCB(): Got error (%d)\n", result));
    }

    if (p_buf != NULL) {
        GKI_freebuf(p_buf);
        GKI_disable();
        usb.bulk_writes--;
        GKI_enable();
    }

    if (usb.bulk_writes < UUSB_MAX_WRITES && usb.bulk_q.count != 0) {
        p_buf = GKI_dequeue(&usb.bulk_q);

        result = IUSB_WriteBlkMsgAsync(usb.devId, usb.bulk_out_ep, p_buf->len,
                                       (UINT8*)(p_buf + 1) + p_buf->offset,
                                       uusb_WriteBulkDataCB, p_buf);

        if (result < 0) {
            UUSB_TRACE(("HCISU_ERR: uusb_WriteBulkDataCB(): error - unable to "
                        "write data packet\n"));
            GKI_enqueue_head(&usb.bulk_q, p_buf);
        } else {
            GKI_disable();
            usb.bulk_writes++;
            GKI_enable();
        }
    }
}

/* Opens the device. Returns its file descriptor or an error. */
IPCResult uusb_get_devId(int vid, int pid) {
    IPCResult devId;

    if (__ntd_ohci_init_flag == 1) {
        if (__ntd_ohci == 0) {
            devId = IUSB_OpenDeviceIds("oh0", vid, pid, &usb.devId);
        } else if (__ntd_ohci == 1) {
            devId = IUSB_OpenDeviceIds("oh1", vid, pid, &usb.devId);
        }
    } else {
        devId = IUSB_OpenDeviceIds("oh1", vid, pid, &usb.devId);
    }

    if (devId < 0) {
        UUSB_TRACE(("HCISU_ERR: ERROR from IUSB_OpenDeviceIds (%d) : Device "
                    "(vendor 0x%x product 0x%x) not found\n",
                    devId, UUSB_DEFAULT_VID, UUSB_DEFAULT_PID));
        UUSB_TRACE(("HCISU_ERR: No suitable Bluetooth Device was found. "
                    "Exiting...\n"));
    } else {
        __ntd_ios_file_descriptor = devId;
    }

    return devId;
}

/* Finds the device and prepares the driver */
void UUSB_Register(UUSBReg* p_reg) {
    memset(&usb, 0, sizeof(usb));

    GKI_disable();
    usb.usb_state = UUSB_PPC_UNREGISTERED_ST;
    GKI_enable();

    if (!uusb_g_trace_state_initialized) {
        usb.trace_state = FALSE;
        uusb_g_trace_state_initialized = TRUE;
    }

    if (IPCCltInit() != 0) {
        UUSB_TRACE(("HCISU_ERR: UUSB_Register: ERROR - failed IPCCltInit\n"));
        return;
    }

    if (IUSB_OpenLib() != 0) {
        UUSB_TRACE(("HCISU_ERR: UUSB_Register: ERROR - failed IUSB_OpenLib\n"));
        return;
    }

    usb.p_reg = p_reg;

    if (__ntd_pid_vid_specified == 1) {
        usb.vid = __ntd_vid;
        usb.pid = __ntd_pid;
    } else {
        usb.vid = UUSB_DEFAULT_VID;
        usb.pid = UUSB_DEFAULT_PID;
    }

    usb.bulk_out_ep = 0;
    usb.bulk_in_ep = 0;
    usb.intr_in_ep = 0;
    usb.ctrl_ep = 0;

    if (uusb_get_devId(usb.vid, usb.pid) < 0) {
        UUSB_TRACE(
            ("HCISU_ERR: UUSB_Register: Error returned from get_devId()\n"));
        return;
    }

    UUSB_TRACE(("HCISU_LOG: UUSB_Register: uusb_get_dev_id returned with "
                "usb.devId = %d\n",
                usb.devId));

    usb.bulk_out_ep = 0x02;
    usb.bulk_in_ep = 0x82;
    usb.intr_in_ep = 0x81;
    usb.ctrl_ep = 0x00;

    GKI_init_q(&usb.bulk_q);
    usb.bulk_writes = 0;
    GKI_init_q(&usb.ctrl_q);
    usb.ctrl_writes = 0;

    usb.hci_cmd_usb_pool_id = GKI_create_pool(
        UUSB_CMD_BUF_SIZE, UUSB_CMD_BUF_COUNT, GKI_RESTRICTED_POOL, NULL);
    usb.hci_acl_usb_pool_id = GKI_create_pool(
        UUSB_ACL_BUF_SIZE, UUSB_ACL_BUF_COUNT, GKI_RESTRICTED_POOL, NULL);

    if (usb.hci_cmd_usb_pool_id == GKI_INVALID_POOL ||
        usb.hci_acl_usb_pool_id == GKI_INVALID_POOL) {
        UUSB_TRACE(
            ("HCISU_LOG: UUSB_Register: Unable to create memory pools\n"));
        return;
    }

    UUSB_TRACE(("HCISU_LOG: UUSB_Register: hci_cmd_usb_pool_id (%d) "
                "hci_acl_usb_pool_id(%d)\n",
                usb.hci_cmd_usb_pool_id, usb.hci_acl_usb_pool_id));

    GKI_disable();
    usb.usb_state = UUSB_PPC_REGISTERED_ST;
    GKI_enable();

    wait4hci = 1;
}

/* Starts to receive data */
void UUSB_Open(UUSBReg* p_reg, UUSBCallback p_cback) {
    if (usb.usb_state != UUSB_PPC_REGISTERED_ST) {
        UUSB_TRACE(("HCISU_LOG: UUSB_Open: USB is not in registered state, "
                    "unable to open\n"));
        return;
    }

    if (usb.hci_cmd_usb_pool_id == GKI_INVALID_POOL ||
        usb.hci_acl_usb_pool_id == GKI_INVALID_POOL) {
        UUSB_TRACE(("HCISU_LOG: UUSB_Open: USB Buffer Pool's Invalid\n"));
        UUSB_TRACE(("HCISU_LOG: UUSB_Open: hci_cmd_usb_pool_id = %d\n",
                    usb.hci_cmd_usb_pool_id));
        UUSB_TRACE(("HCISU_LOG: UUSB_Open: hci_acl_usb_pool_id = %d\n",
                    usb.hci_acl_usb_pool_id));
        return;
    }

    GKI_disable();
    usb.p_cback = p_cback;
    usb.usb_state = UUSB_PPC_OPENED_ST;
    GKI_enable();

    uusb_issue_intr_read();
    uusb_issue_bulk_read();

    wait4hci = 0;
}

/* Not used: received data goes to the stack in the callbacks */
UINT16 UUSB_Read(UINT8 endpoint, UINT8* p_data, UINT16 len) {
    return 0;
}

/* Sends a command or ACL data */
UINT16 UUSB_Write(UINT8 endpoint, UINT8* p_data, UINT16 len, void* p_msg) {
    IPCResult result = 0;
    BT_HDR* p_buf;
    UINT8* p_aligned;
    UINT16 i;

    if (usb.usb_state != UUSB_PPC_OPENED_ST) {
        UUSB_TRACE(
            ("HCISU_ERR: UUSB_Write: usb_state != UUSB_PPC_OPENED_ST\n"));
        return 0;
    }

    UUSB_TRACE(("HCISU_LOG: buffer size = %d\n",
                GKI_get_buf_size(p_msg) - BT_HDR_SIZE));
    UUSB_TRACE(
        ("HCISU_LOG: UUSB_Write: ep(%d) len(%d) data = ", endpoint, len));
    for (i = 0; i < len; i++) {
        UUSB_TRACE(("%02x ", p_data[i]));
    }
    UUSB_TRACE(("\n"));

    switch (endpoint) {
    case UUSB_EP_CTRL:
        if ((p_buf = GKI_getpoolbuf(usb.hci_cmd_usb_pool_id)) == NULL) {
            UUSB_TRACE(("HCISU_ERR: UUSB_Write: Unable to get buffer from "
                        "hci_cmd_usb_pool\n"));
            return 0;
        }

        p_buf->len = len;
        p_aligned = UUSB_ALIGN_DATA(p_buf);
        p_buf->offset = p_aligned - (UINT8*)(p_buf + 1);
        memcpy(p_aligned, p_data, len);

        if (usb.ctrl_writes < UUSB_MAX_WRITES && usb.ctrl_q.count == 0) {
            result = IUSB_WriteCtrlMsgAsync(
                usb.devId, UUSB_CTRL_REQUEST_TYPE, 0, 0, 0, len, p_aligned,
                uusb_WriteCtrlDataCB, p_buf);
        } else {
            GKI_enqueue(&usb.ctrl_q, p_buf);
            UUSB_TRACE(("HCISU_ERR: UUSB_WRITE(): Ctrl Queue count =  %d\n",
                        usb.ctrl_q.count));
            return 0;
        }

        if (result != 0) {
            UUSB_TRACE((UUSB_STARS));
            UUSB_TRACE((UUSB_STARS));
            UUSB_TRACE(("HCISU_ERR: * UUSB_Write(): IUSB_WriteCtrlMsgAsync "
                        "error...  (%d), writes outstanding (%d)\n",
                        result, usb.ctrl_writes));
            if (result != UUSB_ERROR_FAIL_ALLOC) {
                UUSB_TRACE(("HCISU_ERR: * UUSB_Write(): IUSB_WriteCtrlMsgAsync "
                            "error... IOS_ERROR_FAIL_ALLOC  (%d), writes "
                            "outstanding (%d)\n",
                            result, usb.bulk_writes));
            }
            if (result == UUSB_ERROR_QFULL) {
                UUSB_TRACE(("HCISU_ERR: * UUSB_Write(): IUSB_WriteCtrlMsgAsync "
                            "error... IOS_ERROR_QFULL  (%d), writes "
                            "outstanding (%d)\n",
                            result, usb.bulk_writes));
            }
            UUSB_TRACE((UUSB_STARS));
            UUSB_TRACE((UUSB_STARS));
            GKI_freebuf(p_buf);
        } else {
            GKI_disable();
            usb.ctrl_writes++;
            GKI_enable();
        }
        break;

    case UUSB_EP_BULK:
        if ((p_buf = GKI_getpoolbuf(usb.hci_acl_usb_pool_id)) == NULL) {
            UUSB_TRACE(("HCISU_ERR: UUSB_Write: Unable to get buffer from "
                        "hci_acl_usb_pool\n"));
            return 0;
        }

        p_buf->len = len;
        p_aligned = UUSB_ALIGN_DATA(p_buf);
        p_buf->offset = p_aligned - (UINT8*)(p_buf + 1);
        memcpy(p_aligned, p_data, len);

        if (len > UUSB_LONG_ACL_LEN) {
            UUSB_TRACE(("HCISU_ERR: UUSB_Write - writing mem data\n"));
        }

        if (usb.bulk_writes < UUSB_MAX_WRITES && usb.bulk_q.count == 0) {
            result =
                IUSB_WriteBlkMsgAsync(usb.devId, usb.bulk_out_ep, len,
                                      p_aligned, uusb_WriteBulkDataCB, p_buf);
        } else {
            GKI_enqueue(&usb.bulk_q, p_buf);
            UUSB_TRACE(("HCISU_ERR: UUSB_WRITE(): Bulk Queue count =  %d\n",
                        usb.bulk_q.count));
            return 0;
        }

        if (result != 0) {
            UUSB_TRACE((UUSB_STARS));
            UUSB_TRACE((UUSB_STARS));
            UUSB_TRACE(("HCISU_ERR: * UUSB_Write(): IUSB_WriteBlkMsgAsync "
                        "error...  (%d), writes outstanding (%d)\n",
                        result, usb.bulk_writes));
            if (result != UUSB_ERROR_FAIL_ALLOC) {
                UUSB_TRACE(("HCISU_ERR: * UUSB_Write(): IUSB_WriteBlkMsgAsync "
                            "error... IOS_ERROR_FAIL_ALLOC  (%d), writes "
                            "outstanding (%d)\n",
                            result, usb.bulk_writes));
            }
            if (result == UUSB_ERROR_QFULL) {
                UUSB_TRACE(("HCISU_ERR: * UUSB_Write(): IUSB_WriteBlkMsgAsync "
                            "error... IOS_ERROR_QFULL  (%d), writes "
                            "outstanding (%d)\n",
                            result, usb.bulk_writes));
            }
            UUSB_TRACE((UUSB_STARS));
            UUSB_TRACE((UUSB_STARS));
            GKI_freebuf(p_buf);
        } else {
            GKI_disable();
            usb.bulk_writes++;
            GKI_enable();
        }
        break;

    default:
        break;
    }

    return result;
}

/* Frees the waiting data and closes the device */
void UUSB_Close(void) {
    GKI_disable();
    usb.usb_state = UUSB_PPC_CLOSED_ST;
    GKI_enable();

    if (usb.bulk_q.count != 0) {
        while (usb.bulk_q.count != 0) {
            GKI_freebuf(GKI_dequeue(&usb.bulk_q));
        }
    }

    if (usb.ctrl_q.count != 0) {
        while (usb.ctrl_q.count != 0) {
            GKI_freebuf(GKI_dequeue(&usb.ctrl_q));
        }
    }

    IUSB_CloseDeviceAsync(usb.devId, uusb_CloseDeviceCB, NULL);
}

void UUSB_Unregister(void) {
    IUSB_CloseLib();

    GKI_disable();
    usb.usb_state = UUSB_PPC_UNREGISTERED_ST;
    usb.trace_state = FALSE;
    uusb_g_trace_state_initialized = FALSE;
    GKI_enable();
}
