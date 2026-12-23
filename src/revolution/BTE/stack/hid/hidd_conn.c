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

#include <string.h>

#include "gki.h"
#include "bt_types.h"
#include "hiddefs.h"
#include "hidd_api.h"
#include "hidd_int.h"
#include "btu.h"
#include "l2c_api.h"
#include "l2cdefs.h"

/*******************************************************************************
**
** Function         hidd_conn_initiate
**
** Description      This function is called by the management to create a
**                  connection to the host. Returns HID_SUCCESS if the
**                  connection was started.
**
*******************************************************************************/
tHID_STATUS hidd_conn_initiate (void)
{
    tHID_CONN   *p_hcon = &hd_cb.conn;

    HIDD_TRACE_EVENT0 ("HID - Originate started");

    p_hcon->ctrl_cid = 0;
    p_hcon->intr_cid = 0;

    /* We are the originator of this connection */
    p_hcon->conn_flags = HID_CONN_FLAGS_IS_ORIG;

    /* Check if L2CAP started the connection process */
    if ((p_hcon->ctrl_cid = L2CA_ConnectReq (HID_PSM_CONTROL, hd_cb.host_bdaddr)) == 0)
    {
        HIDD_TRACE_WARNING0 ("HID - Originate failed");
        return (HID_ERR_L2CAP_FAILED);
    }

    /* Transition to the next appropriate state, waiting for connection confirm on control channel. */
    p_hcon->conn_state = HID_CONN_STATE_CONNECTING_CTRL;

    return (HID_SUCCESS);
}

/* The game calls hidd_conn_initiate here. Our compiler inlines it, whatever the
** form of its return paths, so inlining is off for this function.
*/
#pragma push
#pragma dont_inline on
/*******************************************************************************
**
** Function         hidd_proc_repage_timeout
**
** Description      This function is called when it is time to connect to the
**                  host again.
**
*******************************************************************************/
void hidd_proc_repage_timeout (TIMER_LIST_ENT *p_tle)
{
    HIDD_TRACE_DEBUG0 ("hidd_proc_repage_timeout");

    hd_cb.conn_tries++;

    if (hidd_conn_initiate ())
    {
        if (hd_cb.conn_tries > HID_DEV_MAX_CONN_RETRY)
        {
            hd_cb.dev_state = HIDD_DEV_NO_CONN;
            (*hd_cb.callback) (HID_DHOST_EVT_CLOSE, 0, NULL);
        }
        else
            btu_start_timer (&hd_cb.conn.timer_entry, BTU_TTYPE_USER_FUNC, HID_DEV_REPAGE_WIN);
    }
    else
        (*hd_cb.callback) (HID_DHOST_EVT_RETRYING, hd_cb.conn_tries, NULL);
}
#pragma pop
