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
#include "btm_api.h"

/*******************************************************************************
**
** Function         hidd_pm_set_now
**
** Description      This function asks BTM for a power mode. If the link must
**                  become active first, the wanted mode is set after the mode
**                  change. Returns TRUE if the mode is set or was requested,
**                  FALSE on error.
**
*******************************************************************************/
BOOLEAN hidd_pm_set_now (tBTM_PM_PWR_MD *p_req_mode)
{
    tBTM_PM_PWR_MD  act = {0, 0, 0, 0, BTM_PM_MD_ACTIVE};
    UINT8           st = BTM_SUCCESS;

    /* Nothing to do if a change is in progress or the mode is already right */
    if ((hd_cb.pm.pm_in_progress)
     || ((p_req_mode->mode == hd_cb.pm.curr_mode)
      && ((p_req_mode->mode == BTM_PM_MD_ACTIVE)
       || ((hd_cb.pm.curr_interval >= p_req_mode->min)
        && (hd_cb.pm.curr_interval <= p_req_mode->max)))))
    {
        hd_cb.pm.pending_mode.mode = HIDD_PM_MD_NONE;
        return (TRUE);
    }

    switch (p_req_mode->mode)
    {
    case BTM_PM_MD_ACTIVE:
        if (hd_cb.pm.curr_mode == BTM_PM_MD_SNIFF)
        {
            st = BTM_SetPowerMode (BTM_PM_SET_ONLY_ID, hd_cb.host_bdaddr, &act);
            hd_cb.pm.pm_in_progress = TRUE;
        }
        else if (hd_cb.pm.curr_mode == BTM_PM_MD_PARK)
        {
            st = BTM_SetPowerMode (BTM_PM_SET_ONLY_ID, hd_cb.host_bdaddr, &act);
            hd_cb.pm.pm_in_progress = TRUE;
        }
        break;

    case BTM_PM_MD_SNIFF:
        if (hd_cb.pm.curr_mode != BTM_PM_MD_ACTIVE)
        {
            hidd_pm_set_now (&act);
        }
        else
        {
            st = BTM_SetPowerMode (BTM_PM_SET_ONLY_ID, hd_cb.host_bdaddr, p_req_mode);
            hd_cb.pm.pm_in_progress = TRUE;
        }
        break;

    case BTM_PM_MD_PARK:
        if (hd_cb.pm.curr_mode != BTM_PM_MD_ACTIVE)
        {
            hidd_pm_set_now (&act);
        }
        else
        {
            st = BTM_SetPowerMode (BTM_PM_SET_ONLY_ID, hd_cb.host_bdaddr, p_req_mode);
            hd_cb.pm.pm_in_progress = TRUE;
        }
        break;

    default:
        break;
    }

    if ((st == BTM_SUCCESS) || (st == BTM_CMD_STARTED))
        return (TRUE);

    st += HIDD_PM_ERR_BASE;
    if (hd_cb.callback)
        (*hd_cb.callback) (HID_DHOST_EVT_PM_FAILED, hd_cb.pm.conn_substate, &st);

    return (FALSE);
}

/*******************************************************************************
**
** Function         hidd_pm_proc_mode_change
**
** Description      This function is called by BTU when the power mode of a
**                  link has changed. It sets the next mode, and tells the
**                  user about the change.
**
*******************************************************************************/
void hidd_pm_proc_mode_change (UINT8 hci_status, UINT8 mode, UINT16 interval)
{
    if (!hd_cb.reg_flag)
        return;

    hd_cb.pm.pm_in_progress = FALSE;

    if (hci_status != HCI_SUCCESS)
    {
        if (hd_cb.callback)
            (*hd_cb.callback) (HID_DHOST_EVT_PM_FAILED, hd_cb.pm.conn_substate, &hci_status);
        return;
    }

    hd_cb.pm.curr_mode = mode;
    hd_cb.pm.curr_interval = interval;

    if (hd_cb.pm.pending_mode.mode != HIDD_PM_MD_NONE)
    {
        /* Set the pending mode, unless the link has it now */
        if ((hd_cb.pm.pending_mode.mode != mode)
         || ((hd_cb.pm.pending_mode.mode != BTM_PM_MD_ACTIVE)
          && ((interval < hd_cb.pm.pending_mode.min)
           || (interval > hd_cb.pm.pending_mode.max))))
            hidd_pm_set_now (&hd_cb.pm.pending_mode);
        else
            hd_cb.pm.pending_mode.mode = HIDD_PM_MD_NONE;
    }
    else if (mode == BTM_PM_MD_ACTIVE)
    {
        /* The link became active by itself. Use the busy mode until there is no activity. */
        memcpy (&hd_cb.pm.pending_mode, &hd_cb.pm.busy_mode, sizeof (tBTM_PM_PWR_MD));
        hidd_pm_set_now (&hd_cb.pm.busy_mode);
        hd_cb.pm.conn_substate = HIDD_BUSY_CONN_ST;

        hd_cb.pm.idle_timer.param = (UINT32)hidd_pm_inact_timeout;
        btu_start_timer (&hd_cb.pm.idle_timer, BTU_TTYPE_USER_FUNC, HID_DEV_INACT_TIMEOUT);
    }

    if (hd_cb.callback)
        (*hd_cb.callback) (HID_DHOST_EVT_MODECHG, mode, &interval);
}

/*******************************************************************************
**
** Function         hidd_pm_inact_timeout
**
** Description      This function is called when there was no activity for
**                  some time. It sets the idle mode.
**
*******************************************************************************/
void hidd_pm_inact_timeout (TIMER_LIST_ENT *p_tle)
{
    memcpy (&hd_cb.pm.pending_mode, &hd_cb.pm.idle_mode, sizeof (tBTM_PM_PWR_MD));
    hidd_pm_set_now (&hd_cb.pm.idle_mode);
    hd_cb.pm.conn_substate = HIDD_IDLE_CONN_ST;
}
