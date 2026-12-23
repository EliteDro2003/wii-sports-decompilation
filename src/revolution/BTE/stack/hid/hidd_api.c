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

tHID_DEV_CTB hd_cb;

/*******************************************************************************
**
** Function         HID_DevInit
**
** Description      This function initializes the control block and the timer
**                  of the HID device.
**
*******************************************************************************/
void HID_DevInit (void)
{
    memset (&hd_cb, 0, sizeof (tHID_DEV_CTB));

    /* Configure the L2CAP parameters of the control and interrupt channels */
    hd_cb.l2cap_cfg.mtu_present = TRUE;
    hd_cb.l2cap_cfg.mtu = HID_DEV_MTU_SIZE;
    hd_cb.l2cap_intr_cfg.mtu_present = TRUE;
    hd_cb.l2cap_intr_cfg.mtu = HID_DEV_MTU_SIZE;

    hd_cb.conn.timer_entry.param = (UINT32)hidd_proc_repage_timeout;

    hd_cb.trace_level = BT_TRACE_LEVEL_NONE;
}
