/*
 * HCI services unit: passes messages between the Bluetooth stack and the
 * transport to the controller. Written from the code of the game.
 */

#include "bt_target.h"
#include "bt_types.h"
#include "gki.h"
#include "btu.h"
#include "hcisu.h"

/* Event base for the transport (guessed name) */
#define BTE_HCISU_EVENT_BASE 0x800

/* The current transport and its settings */
const tHCISU_IF* p_hcisu_if = NULL;
void* p_hcisu_cfg = NULL;

/* Sends an HCI message to the controller */
void bte_hcisu_send(BT_HDR* p_msg, UINT16 event) {
    p_msg->event = event;

    if (p_hcisu_if != NULL) {
        p_hcisu_if->send(p_msg);
    } else {
        GKI_freebuf(p_msg);
    }
}

/* Starts the transport */
void bte_hcisu_task(UINT32 param) {
    if (p_hcisu_if == NULL) {
        return;
    }

    if (p_hcisu_if->init != NULL) {
        p_hcisu_if->init(GKI_PPC_TASK, BTU_HCI_RCV_MBOX + 1, BTE_HCISU_EVENT_BASE);
    }

    if (p_hcisu_if->open != NULL) {
        p_hcisu_if->open(p_hcisu_cfg);
    }
}

/* Stops the transport */
void bte_hcisu_close(void) {
    if (p_hcisu_if != NULL && p_hcisu_if->close != NULL) {
        p_hcisu_if->close();
    }
}

/* Gives a message from the controller to the stack */
void bta_ci_hci_msg_handler(void* p_msg) {
    GKI_send_msg(GKI_PPC_TASK, BTU_HCI_RCV_MBOX, p_msg);
}
