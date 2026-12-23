/******************************************************************************
 *
 *  NOTICE OF CHANGES
 *  2026/12/23:
 *      - Write this file from the game code, using the types of the newer
 *        BTE headers. The names are a guess where no header has them.
 *
 ******************************************************************************/



/******************************************************************************
 *
 *  Copyright (C) 2002-2012 Broadcom Corporation
 *
 *  Licensed under the Apache License, Version 2.0 (the "License");
 *  you may not use this file except in compliance with the License.
 *  You may obtain a copy of the License at:
 *
 *  http://www.apache.org/licenses/LICENSE-2.0
 *
 *  Unless required by applicable law or agreed to in writing, software
 *  distributed under the License is distributed on an "AS IS" BASIS,
 *  WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *  See the License for the specific language governing permissions and
 *  limitations under the License.
 *
 ******************************************************************************/

#ifndef HIDD_INT_H
#define HIDD_INT_H

#include "hidd_api.h"
#include "hid_conn.h"
#include "l2c_api.h"
#include "btm_api.h"

/* No other power mode is waiting. This is not a value of tBTM_PM_MODE. */
#define HIDD_PM_MD_NONE         0xFF

/* Offset of the BTM status in the data of HID_DHOST_EVT_PM_FAILED, so that it is
** different from the HCI errors. It should be HCI_ERR_MAX_ERR, which is bigger in
** the newer hcidefs.h.
*/
#define HIDD_PM_ERR_BASE        0x37

/* Define the possible events of the HID Device power manager */
enum
{
    HIDD_BUSY_CONN_ST,
    HIDD_IDLE_CONN_ST
};

/* HID Device power management control block */
typedef struct
{
    TIMER_LIST_ENT  idle_timer;         /* 0x00 */
    tBTM_PM_PWR_MD  busy_mode;          /* 0x18 */
    tBTM_PM_PWR_MD  idle_mode;          /* 0x22 */
    tBTM_PM_PWR_MD  suspend_mode;       /* 0x2C: not used by the code that is left */
    UINT8           curr_mode;          /* 0x36 */
    UINT16          curr_interval;      /* 0x38 */
    BOOLEAN         pm_in_progress;     /* 0x3A */
    UINT8           conn_substate;      /* 0x3B */
    tBTM_PM_PWR_MD  pending_mode;       /* 0x3C */
} tHIDD_PM_CB;

/* HID Device control block */
typedef struct
{
    BD_ADDR                  host_bdaddr;       /* 0x000 */
    UINT8                    unk6[0x8 - 0x6];

#define HIDD_DEV_NO_CONN    0
    UINT8                    dev_state;         /* 0x008 */
    UINT8                    conn_tries;        /* 0x009 */
    UINT8                    unkA[0x10 - 0xA];

    tHID_CONN                conn;              /* 0x010 */
    tHIDD_PM_CB              pm;                /* 0x034 */

    UINT8                    unk7C[0xC4 - 0x7C]; /* maybe the QoS parameters */

    tHID_DEV_HOST_CALLBACK  *callback;          /* 0x0C4 */
    tL2CAP_CFG_INFO          l2cap_cfg;         /* 0x0C8 */
    tL2CAP_CFG_INFO          l2cap_intr_cfg;    /* 0x104 */
    BOOLEAN                  reg_flag;          /* 0x140 */
    UINT8                    trace_level;       /* 0x141 */
} tHID_DEV_CTB;

#ifdef __cplusplus
extern "C" {
#endif

extern tHID_DEV_CTB hd_cb;

/* hidd_conn.c */
extern tHID_STATUS hidd_conn_initiate (void);
extern void        hidd_proc_repage_timeout (TIMER_LIST_ENT *p_tle);

/* hidd_pm.c */
extern BOOLEAN     hidd_pm_set_now (tBTM_PM_PWR_MD *p_req_mode);
extern void        hidd_pm_proc_mode_change (UINT8 hci_status, UINT8 mode, UINT16 interval);
extern void        hidd_pm_inact_timeout (TIMER_LIST_ENT *p_tle);

#ifdef __cplusplus
}
#endif

#endif /* HIDD_INT_H */
