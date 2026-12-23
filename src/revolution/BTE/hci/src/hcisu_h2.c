/*
 * HCI transport over USB (H2). Written from the code of the game. The names of
 * the functions come from the symbol map, all other names are guessed. The
 * receiver works like the one in hci_h4.c.
 */

#include "bt_target.h"
#include "bt_types.h"
#include "gki.h"
#include "btu.h"
#include "l2c_int.h"
#include "hcisu.h"

#include <revolution/BTE/rvl/uusb_ppc.h>

/* HCI message types */
#define H2_TYPE_COMMAND 1
#define H2_TYPE_ACL_DATA 2
#define H2_TYPE_SCO_DATA 3
#define H2_TYPE_EVENT 4

/* Ports for received messages */
#define H2_PORT_EVENT 1
#define H2_PORT_ACL 2
#define H2_PORT_SCO 3
#define H2_NUM_PORTS 3

/* Ports for sent messages */
#define H2_TX_PORT_COMMAND 0
#define H2_TX_PORT_ACL 2
#define H2_TX_PORT_SCO 3

/* Packet boundary flags in the handle of an ACL packet */
#define H2_ACL_HANDLE_MASK 0xCFFF
#define H2_ACL_CONTINUE 0x1000

#define H2_L2CAP_HEADER_SIZE 4

/* Event of the first port */
#define H2_FIRST_PORT_EVENT 8

/* States of the transport */
enum { H2_CLOSED_ST = 0, H2_OPENED_ST = 2 };

/* States of the receiver */
enum {
    H2_RX_MSGTYPE_ST, /* wait for a new message      */
    H2_RX_LEN_ST,     /* read the preamble           */
    H2_RX_SKIP_ST,    /* read it, without a buffer   */
    H2_RX_DATA_ST,    /* read the data               */
    H2_RX_IGNORE_ST   /* read the data and ignore it */
};

typedef struct {
    BT_HDR* p_rcv_msg[H2_NUM_PORTS];  /* at 0x0, buffer for the message */
    UINT16 rcv_len[H2_NUM_PORTS];     /* at 0xC, bytes left to read */
    UINT16 event_base;                /* at 0x12 */
    UINT8 rcv_msg_type[H2_NUM_PORTS]; /* at 0x14 */
    UINT8 rcv_len_low[H2_NUM_PORTS];  /* at 0x17, last byte before the current */
    UINT8 rcv_state[H2_NUM_PORTS];    /* at 0x1A */
    UINT8 unused_0x1D;
    UINT8 state;   /* at 0x1E */
    UINT8 task_id; /* at 0x1F */
    UINT8 mbox_id; /* at 0x20 */
    UINT8 unused_0x21[0x40 - 0x21];
} tHCISU_H2_CB;

/* Sizes of the preambles, by message type */
static const UINT8 hci_preamble_table[] = {3, 4, 3, 2};

/* Events for the stack, by message type */
static const UINT16 msg_evt_table[] = {
    BT_EVT_TO_BTU_HCIT_ERR,
    BT_EVT_TO_BTU_HCI_ACL,
    BT_EVT_TO_BTU_HCI_SCO,
    BT_EVT_TO_BTU_HCI_EVT,
};

static tHCISU_H2_CB hcisu_h2_cb;

/* Called by the USB driver */
void hcisu_h2_usb_cback(UINT8 event, INT8 status) {
    switch (event) {
    case UUSB_EVT_NONE:
        break;
    case UUSB_EVT_CLOSED:
        bta_usb_close_evt(status);
        break;
    }
}

/* Reads the messages of one port. Returns the number of bytes. */
UINT16 hcisu_h2_receive_msg(UINT16 idx, tHCISU_H2_CB* p_cb) {
    UINT16 bytes_read = 0;
    UINT16 msg_len;
    UINT16 len;
    BOOLEAN msg_received;
    UINT16 port;
    UINT8 byte;

    if (p_cb->state != H2_OPENED_ST) {
        return 0;
    }

    port = idx + 1;

    while (TRUE) {
        if (UUSB_Read(port, &byte, 1) == 0) {
            break;
        }

        msg_received = FALSE;
        bytes_read++;

        switch (p_cb->rcv_state[idx]) {
        case H2_RX_MSGTYPE_ST:
            if (port == H2_PORT_EVENT) {
                p_cb->p_rcv_msg[idx] = GKI_getpoolbuf(HCI_CMD_POOL_ID);
                p_cb->rcv_msg_type[idx] = H2_TYPE_EVENT;
            } else if (port == H2_PORT_ACL) {
                p_cb->p_rcv_msg[idx] = GKI_getpoolbuf(HCI_ACL_POOL_ID);
                p_cb->rcv_msg_type[idx] = H2_TYPE_ACL_DATA;
            } else if (port == H2_PORT_SCO) {
                p_cb->p_rcv_msg[idx] = GKI_getpoolbuf(GKI_POOL_ID_1);
                p_cb->rcv_msg_type[idx] = H2_TYPE_SCO_DATA;
            } else {
                break;
            }

            if (p_cb->p_rcv_msg[idx] != NULL) {
                p_cb->p_rcv_msg[idx]->len = 0;
                p_cb->p_rcv_msg[idx]->event =
                    msg_evt_table[p_cb->rcv_msg_type[idx] - 1];
                p_cb->p_rcv_msg[idx]->offset = 0;
                p_cb->rcv_state[idx] = H2_RX_LEN_ST;
            } else {
                BT_TRACE_0(TRACE_LAYER_HCI, TRACE_TYPE_ERROR,
                           "HCIS: Unable to allocate buffer for incoming HCI "
                           "message.");
                p_cb->rcv_state[idx] = H2_RX_SKIP_ST;
            }

            p_cb->rcv_len[idx] =
                hci_preamble_table[p_cb->rcv_msg_type[idx] - 1];
            /* fall through */

        case H2_RX_LEN_ST:
            *((UINT8*)(p_cb->p_rcv_msg[idx] + 1) +
              p_cb->p_rcv_msg[idx]->len++) = byte;
            p_cb->rcv_len[idx]--;

            if (p_cb->rcv_len[idx] == 0) {
                msg_len = byte;

                if (p_cb->rcv_msg_type[idx] == H2_TYPE_ACL_DATA) {
                    msg_len = (msg_len << 8) + p_cb->rcv_len_low[idx];

                    /* The message can be the next part of another one */
                    p_cb->p_rcv_msg[idx] =
                        l2cap_link_chk_pkt_start(p_cb->p_rcv_msg[idx]);
                    if (p_cb->p_rcv_msg[idx] == NULL) {
                        p_cb->rcv_len[idx] = msg_len;
                        if (msg_len == 0) {
                            p_cb->rcv_state[idx] = H2_RX_MSGTYPE_ST;
                        } else {
                            p_cb->rcv_state[idx] = H2_RX_IGNORE_ST;
                        }
                        break;
                    }
                }

                p_cb->rcv_len[idx] = msg_len;

                if (msg_len + hci_preamble_table[p_cb->rcv_msg_type[idx] - 1] +
                        BT_HDR_SIZE >
                    GKI_get_buf_size(p_cb->p_rcv_msg[idx])) {
                    GKI_freebuf(p_cb->p_rcv_msg[idx]);
                    p_cb->p_rcv_msg[idx] = NULL;
                    p_cb->rcv_state[idx] = H2_RX_IGNORE_ST;
                    BT_TRACE_0(TRACE_LAYER_HCI, TRACE_TYPE_ERROR,
                               "HCIS: Invalid length for incoming HCI "
                               "message.");
                } else if (msg_len != 0) {
                    p_cb->rcv_state[idx] = H2_RX_DATA_ST;
                } else {
                    p_cb->rcv_state[idx] = H2_RX_MSGTYPE_ST;
                    msg_received = TRUE;
                }
            } else {
                p_cb->rcv_len_low[idx] = byte;
            }
            break;

        case H2_RX_SKIP_ST:
            p_cb->rcv_len[idx]--;

            if (p_cb->rcv_len[idx] == 0) {
                msg_len = byte;

                if (p_cb->rcv_msg_type[idx] == H2_TYPE_ACL_DATA) {
                    msg_len = (msg_len << 8) + p_cb->rcv_len_low[idx];
                }

                p_cb->rcv_len[idx] = msg_len;
                p_cb->rcv_state[idx] = H2_RX_IGNORE_ST;
            } else {
                p_cb->rcv_len_low[idx] = byte;
            }
            break;

        case H2_RX_DATA_ST:
            *((UINT8*)(p_cb->p_rcv_msg[idx] + 1) +
              p_cb->p_rcv_msg[idx]->len++) = byte;
            p_cb->rcv_len[idx]--;

            /* Read the rest of the message in one step */
            len = UUSB_Read(idx + 1,
                            (UINT8*)(p_cb->p_rcv_msg[idx] + 1) +
                                p_cb->p_rcv_msg[idx]->len,
                            p_cb->rcv_len[idx]);
            p_cb->p_rcv_msg[idx]->len += len;
            p_cb->rcv_len[idx] -= len;
            bytes_read += len;

            if (p_cb->rcv_len[idx] == 0) {
                if (p_cb->rcv_msg_type[idx] == H2_TYPE_ACL_DATA &&
                    !l2cap_link_chk_pkt_end()) {
                    p_cb->rcv_state[idx] = H2_RX_MSGTYPE_ST;
                    break;
                }

                p_cb->rcv_state[idx] = H2_RX_MSGTYPE_ST;
                msg_received = TRUE;
            }
            break;

        case H2_RX_IGNORE_ST:
            p_cb->rcv_len[idx]--;

            if (p_cb->rcv_len[idx] == 0) {
                p_cb->rcv_state[idx] = H2_RX_MSGTYPE_ST;
            }
            break;
        }

        if (msg_received) {
            GKI_send_msg(hcisu_h2_cb.task_id, BTU_HCI_RCV_MBOX,
                         p_cb->p_rcv_msg[idx]);
            p_cb->p_rcv_msg[idx] = NULL;
        }
    }

    return bytes_read;
}

/* Sends a message. ACL data that is too long goes out in parts. */
void hcisu_h2_send_msg_now(tHCISU_H2_CB* p_cb, BT_HDR* p_msg) {
    UINT8* p = (UINT8*)(p_msg + 1) + p_msg->offset;
    UINT16 handle;
    UINT8 port;

    if (p_msg->event == BT_EVT_TO_LM_HCI_ACL) {
        port = H2_TX_PORT_ACL;
    } else if (p_msg->event == BT_EVT_TO_LM_HCI_SCO) {
        port = H2_TX_PORT_SCO;
    } else if (p_msg->event == BT_EVT_TO_LM_HCI_CMD) {
        port = H2_TX_PORT_COMMAND;
    }

    if (p_msg->event == BT_EVT_TO_LM_HCI_ACL &&
        p_msg->len > btu_cb.hcit_acl_pkt_size) {
        handle = p[0] + (UINT16)(p[1] << 8);
        p += 2;
        handle = (handle & H2_ACL_HANDLE_MASK) | H2_ACL_CONTINUE;

        while (p_msg->len > btu_cb.hcit_acl_pkt_size) {
            UUSB_Write(port, p, btu_cb.hcit_acl_pkt_size, p_msg);

            /* The header of the next part replaces data that is already sent */
            p_msg->offset += btu_cb.hcit_acl_data_size;
            p_msg->len -= btu_cb.hcit_acl_data_size;

            p = (UINT8*)(p_msg + 1) + p_msg->offset;
            UINT16_TO_STREAM(p, handle);

            if (p_msg->len > btu_cb.hcit_acl_pkt_size) {
                UINT16_TO_STREAM(p, btu_cb.hcit_acl_data_size);
            } else {
                UINT16_TO_STREAM(p, p_msg->len - H2_L2CAP_HEADER_SIZE);
            }

            /* L2CAP sends the rest later if it allowed only some parts */
            if (p_msg->layer_specific != 0) {
                p_msg->layer_specific--;

                if (p_msg->layer_specific == 0) {
                    p_msg->event = BT_EVT_TO_BTU_L2C_SEG_XMIT;
                    GKI_send_msg(hcisu_h2_cb.task_id, BTU_HCI_RCV_MBOX, p_msg);
                    return;
                }
            }
        }
    }

    UUSB_Write(port, p, p_msg->len, p_msg);
    GKI_freebuf(p_msg);
}

void hcisu_h2_init(UINT8 task_id, UINT8 mbox_id, UINT16 event_base) {
    tHCISU_H2_CB* p_cb = &hcisu_h2_cb;

    p_cb->state = H2_CLOSED_ST;
    p_cb->rcv_state[0] = H2_RX_MSGTYPE_ST;
    p_cb->rcv_state[1] = H2_RX_MSGTYPE_ST;
    p_cb->rcv_state[2] = H2_RX_MSGTYPE_ST;
    p_cb->task_id = task_id;
    p_cb->mbox_id = mbox_id;
    p_cb->event_base = event_base;
}

BOOLEAN hcisu_h2_open(void* p_cfg) {
    tHCISU_H2_CFG* p_h2_cfg = (tHCISU_H2_CFG*)p_cfg;
    UUSBReg reg;

    reg.BYTE_0xB = 0;
    reg.vid = p_h2_cfg->vid;
    reg.pid = p_h2_cfg->pid;
    reg.taskId = hcisu_h2_cb.task_id;
    hcisu_h2_cb.state = H2_OPENED_ST;

    UUSB_Register(&reg);
    UUSB_Open(&reg, hcisu_h2_usb_cback);
    return TRUE;
}

void hcisu_h2_close(void) {
    hcisu_h2_cb.state = H2_CLOSED_ST;
    UUSB_Close();
    UUSB_Unregister();
}

BOOLEAN hcisu_h2_send(BT_HDR* p_msg) {
    hcisu_h2_send_msg_now(&hcisu_h2_cb, p_msg);
    return TRUE;
}

UINT32 hcisu_h2_handle_event(UINT16 event) {
    hcisu_h2_receive_msg(event - H2_FIRST_PORT_EVENT - hcisu_h2_cb.event_base,
                         &hcisu_h2_cb);
    return 0;
}

const tHCISU_IF hcisu_h2 = {
    hcisu_h2_init, hcisu_h2_open,         hcisu_h2_close,
    hcisu_h2_send, hcisu_h2_handle_event, NULL,
};
