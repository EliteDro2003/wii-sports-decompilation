#ifndef RVL_SDK_BTE_HCI_HCISU_H
#define RVL_SDK_BTE_HCI_HCISU_H

/*
 * Interface of the HCI services unit: the part between the Bluetooth stack and
 * the transport to the controller. The names of the functions and variables come
 * from the symbol map. The names of the types and fields are guessed.
 */

#include "bt_target.h"
#include "bt_types.h"
#include "gki.h"

/* Settings of the USB transport */
typedef struct {
    UINT16 vid; /* USB vendor id  */
    UINT16 pid; /* USB product id */
} tHCISU_H2_CFG;

/* Functions of a transport */
typedef struct {
    void (*init)(UINT8 task_id, UINT8 mbox_id, UINT16 event_base);
    BOOLEAN (*open)(void* p_cfg);
    void (*close)(void);
    BOOLEAN (*send)(BT_HDR* p_msg);
    UINT32 (*handle_event)(UINT16 event);
    void* unused; /* always NULL */
} tHCISU_IF;

extern const tHCISU_IF hcisu_h2;

extern const tHCISU_IF* p_hcisu_if;
extern void* p_hcisu_cfg;

void bte_hcisu_task(UINT32 param);
void bte_hcisu_close(void);
void bta_ci_hci_msg_handler(void* p_msg);

/* Called when the USB transport has closed. An error is negative. */
void bta_usb_close_evt(INT8 status);

#endif
