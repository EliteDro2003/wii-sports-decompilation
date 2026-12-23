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
 *  Copyright (C) 2009-2013 Broadcom Corporation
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

#include "bt_target.h"
#include "bt_types.h"
#include "gap_int.h"
#include "gki.h"
#include "btm_api.h"

static void gap_free_cb (tGAP_INFO *p_cb);

/*******************************************************************************
**
** Function         btm_cback
**
** Description      This is the callback function for BTM. It tells the user
**                  of a GAP command about its result and frees the control
**                  block.
**
*******************************************************************************/
static void btm_cback (UINT16 index, void *p_data)
{
    tGAP_INFO       *p_cb;
    tGAP_INQ_CMPL    gap_inq_cmpl;

    if (index < GAP_MAX_BLOCKS)
    {
        p_cb = &gap_cb.blk[index];

        if (p_cb->in_use)
        {
            switch (p_cb->event)
            {
            case GAP_EVT_INQUIRY_COMPLETE:
                gap_inq_cmpl.num_results = ((tBTM_INQUIRY_CMPL *)p_data)->num_resp;
                gap_inq_cmpl.status = (((tBTM_INQUIRY_CMPL *)p_data)->status == BTM_SUCCESS) ? BT_PASS : GAP_ERR_PROCESSING;

                GAP_TRACE_EVENT2 ("   GAP Inquiry Complete Event (Status 0x%04x, Result(s) %d)",
                                  gap_inq_cmpl.status, gap_inq_cmpl.num_results);

                p_data = &gap_inq_cmpl;
                break;

            case GAP_EVT_DISCOVERY_COMPLETE:
                if (*(UINT16 *)p_data != 0)
                {
                    GAP_TRACE_EVENT1 ("   GAP Discovery Complete Event(SDP Result: 0x%04x)", *(UINT16 *)p_data);
                }
                else
                {
                    GAP_TRACE_EVENT0 ("   GAP Discovery Successfully Completed");
                }
                break;

            case GAP_EVT_REM_NAME_COMPLETE:
                ((tBTM_REMOTE_DEV_NAME *)p_data)->status = gap_convert_btm_status ((tBTM_STATUS)((tBTM_REMOTE_DEV_NAME *)p_data)->status);

                GAP_TRACE_EVENT1 ("   GAP Remote Name Complete Event (status 0x%04x)", ((tBTM_REMOTE_DEV_NAME *)p_data)->status);
                break;
            }

            /* Send the event to the user, if he wants it */
            if (p_cb->gap_cback)
                (*p_cb->gap_cback) (p_cb->event, p_data);

            gap_free_cb (p_cb);
        }
    }
}

/*******************************************************************************
**
** Function         gap_inq_results_cb
**
** Description      This callback function would be called for each inquiry
**                  result. The linker removed it from the game. Only its
**                  strings are left, so the code here is a guess.
**
*******************************************************************************/
void gap_inq_results_cb (tBTM_INQ_RESULTS *p_results, UINT8 *p_eir)
{
    UINT16       xx;
    tGAP_INFO    *p_cb;

    GAP_TRACE_EVENT6 ("GAP Inquiry Results Callback (bdaddr [%02x%02x%02x%02x%02x%02x])",
                      p_results->remote_bd_addr[0], p_results->remote_bd_addr[1],
                      p_results->remote_bd_addr[2], p_results->remote_bd_addr[3],
                      p_results->remote_bd_addr[4], p_results->remote_bd_addr[5]);
    GAP_TRACE_EVENT4 ("                             (COD [%02x%02x%02x], clkoff 0x%04x)",
                      p_results->dev_class[0], p_results->dev_class[1],
                      p_results->dev_class[2], p_results->clock_offset);

    for (xx = 0, p_cb = gap_cb.blk; xx < GAP_MAX_BLOCKS; xx++, p_cb++)
    {
        if ((p_cb->in_use) && (p_cb->gap_inq_rslt_cback))
            (*p_cb->gap_inq_rslt_cback) (GAP_EVT_INQUIRY_RESULTS, p_results);
    }
}

/*******************************************************************************
**
** Function         gap_btm_cback0
**
** Description      This is the BTM callback of the first control block.
**
*******************************************************************************/
void gap_btm_cback0 (void *p)
{
    btm_cback (0, p);
}

/*******************************************************************************
**
** Function         gap_btm_cback1
**
** Description      This is the BTM callback of the second control block.
**
*******************************************************************************/
void gap_btm_cback1 (void *p)
{
    btm_cback (1, p);
}

/*******************************************************************************
**
** Function         gap_find_addr_name_cb
**
** Description      This function processes the remote name command to find a
**                  device address by name. If the name does not match, the
**                  name of the next device in the inquiry database is read.
**
*******************************************************************************/
void gap_find_addr_name_cb (void *p)
{
    tBTM_REMOTE_DEV_NAME    *p_btm = (tBTM_REMOTE_DEV_NAME *)p;
    tGAP_FINDADDR_CB        *p_cb = &gap_cb.findaddr_cb;
    tGAP_FINDADDR_RESULTS   *p_results = &p_cb->results;

    if (p_cb->in_use)
    {
        if (p_btm->status == BTM_SUCCESS)
        {
            GAP_TRACE_EVENT2 ("   GAP: FindAddrByName Rem Name Cmpl Evt (Status 0x%04x, Name [%s])",
                              p_btm->status, p_btm->remote_bd_name);

            /* If the name matches, save the address of the device */
            if (!strncmp ((char *)p_results->devname, (char *)p_btm->remote_bd_name,
                          strlen ((char *)p_results->devname)))
            {
                memcpy (p_results->bd_addr, p_cb->p_cur_inq->results.remote_bd_addr, BD_ADDR_LEN);
                p_results->status = BT_PASS;
            }
            /* Get the name of the next device */
            else if ((p_cb->p_cur_inq = BTM_InqDbNext (p_cb->p_cur_inq)) != NULL)
            {
                if (BTM_ReadRemoteDeviceName (p_cb->p_cur_inq->results.remote_bd_addr,
                                              gap_find_addr_name_cb) == BTM_CMD_STARTED)
                    return;

                p_results->status = gap_convert_btm_status ((tBTM_STATUS)p_btm->status);
            }
            else
                p_results->status = GAP_EOINQDB;
        }
        else
        {
            GAP_TRACE_EVENT1 ("   GAP: FindAddrByName Rem Name Cmpl Evt (Status 0x%04x)", p_btm->status);
            p_results->status = gap_convert_btm_status ((tBTM_STATUS)p_btm->status);
        }

        if (p_cb->p_cback)
            (*p_cb->p_cback) (GAP_EVT_FIND_ADDR_COMPLETE, p_results);

        p_cb->in_use = FALSE;
        p_cb->p_cback = NULL;
    }
}

/*******************************************************************************
**
** Function         gap_find_addr_inq_cb
**
** Description      This function processes the end of the inquiry of a find
**                  address by name command. It reads the name of the first
**                  device in the inquiry database.
**
*******************************************************************************/
void gap_find_addr_inq_cb (void *p)
{
    tBTM_INQUIRY_CMPL       *p_btm = (tBTM_INQUIRY_CMPL *)p;
    tGAP_FINDADDR_CB        *p_cb = &gap_cb.findaddr_cb;
    tGAP_FINDADDR_RESULTS   *p_results = &p_cb->results;

    if (p_cb->in_use)
    {
        GAP_TRACE_EVENT2 ("   GAP: FindAddrByName Inq Cmpl Evt (Status 0x%04x, Result(s) %d)",
                          p_btm->status, p_btm->num_resp);

        if (p_btm->status == BTM_SUCCESS)
        {
            p_results->status = GAP_NO_DATA_AVAIL;

            if ((p_cb->p_cur_inq = BTM_InqDbFirst ()) != NULL)
            {
                if (BTM_ReadRemoteDeviceName (p_cb->p_cur_inq->results.remote_bd_addr,
                                              gap_find_addr_name_cb) == BTM_CMD_STARTED)
                    return;

                p_results->status = gap_convert_btm_status (p_btm->status);
            }
            else
                p_results->status = GAP_EOINQDB;
        }
        else
            p_results->status = gap_convert_btm_status (p_btm->status);

        if (p_cb->p_cback)
            (*p_cb->p_cback) (GAP_EVT_FIND_ADDR_COMPLETE, p_results);

        p_cb->in_use = FALSE;
        p_cb->p_cback = NULL;
    }
}

/*******************************************************************************
**
** Function         gap_free_cb
**
** Description      This function releases a GAP control block.
**
*******************************************************************************/
static void gap_free_cb (tGAP_INFO *p_cb)
{
    if (p_cb)
    {
        p_cb->gap_cback = NULL;
        p_cb->in_use = FALSE;
    }
}

/*******************************************************************************
**
** Function         gap_convert_btm_status
**
** Description      This function converts a BTM error status into a GAP error
**                  status.
**
*******************************************************************************/
UINT16 gap_convert_btm_status (tBTM_STATUS btm_status)
{
    switch (btm_status)
    {
    case BTM_SUCCESS:
        return (BT_PASS);

    case BTM_CMD_STARTED:
        return (GAP_CMD_INITIATED);

    case BTM_BUSY:
        return (GAP_ERR_BUSY);

    case BTM_MODE_UNSUPPORTED:
    case BTM_ILLEGAL_VALUE:
        return (GAP_ERR_ILL_PARM);

    case BTM_WRONG_MODE:
        return (GAP_DEVICE_NOT_UP);

    case BTM_UNKNOWN_ADDR:
        return (GAP_BAD_BD_ADDR);

    case BTM_DEVICE_TIMEOUT:
        return (GAP_ERR_TIMEOUT);

    default:
        return (GAP_ERR_PROCESSING);
    }
}
