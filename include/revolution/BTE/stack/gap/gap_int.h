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

#ifndef GAP_INT_H
#define GAP_INT_H

#include "bt_target.h"
#include "gap_api.h"
#include "gki.h"

#define GAP_MAX_BLOCKS 2        /* Concurrent GAP commands pending at a time */

/* Define the Generic Access Profile control block. This is used to save the
** callback of a command until BTM has finished it.
*/
typedef struct
{
    void          *p_data;              /* 0x0: not used by the code that is left */
    tGAP_CALLBACK *gap_cback;           /* 0x4 */
    tGAP_CALLBACK *gap_inq_rslt_cback;  /* 0x8: not used by the code that is left */
    UINT16         event;               /* 0xC */
    UINT8          index;               /* 0xE: not used by the code that is left */
    BOOLEAN        in_use;              /* 0xF */
} tGAP_INFO;

/* Define the control block for the FindAddrByName operation (Only 1 active at a time) */
typedef struct
{
    tGAP_CALLBACK           *p_cback;
    tBTM_INQ_INFO           *p_cur_inq; /* Pointer to the current inquiry database entry */
    tGAP_FINDADDR_RESULTS    results;
    BOOLEAN                  in_use;
} tGAP_FINDADDR_CB;

/* Define the GAP Connection Control Block. */
typedef struct
{
#define GAP_CCB_STATE_IDLE              0
#define GAP_CCB_STATE_LISTENING         1
#define GAP_CCB_STATE_CONN_SETUP        2
#define GAP_CCB_STATE_CFG_SETUP         3
#define GAP_CCB_STATE_CONNECTED         4
    UINT8             con_state;

#define GAP_CCB_FLAGS_HIS_CFG_DONE      0x02
#define GAP_CCB_FLAGS_MY_CFG_DONE       0x04
#define GAP_CCB_FLAGS_CONN_DONE         (GAP_CCB_FLAGS_HIS_CFG_DONE | GAP_CCB_FLAGS_MY_CFG_DONE)
    UINT8             con_flags;

    UINT8             service_id;           /* Not used by the code that is left */
    UINT16            gap_handle;           /* GAP handle                   */
    UINT16            connection_id;        /* L2CAP CID                    */
    BOOLEAN           rem_addr_specified;
    BD_ADDR           rem_dev_address;
    UINT16            psm;
    UINT16            rem_mtu_size;

    BUFFER_Q          rx_queue;             /* Queue of buffers waiting to be read */

    tGAP_CONN_CALLBACK *p_callback;         /* Users callback function      */

    tL2CAP_CFG_INFO   cfg;                  /* Configuration                */
} tGAP_CCB;

typedef struct
{
    UINT32            unk0;                 /* Not used by the code that is left */
    tL2CAP_APPL_INFO  reg_info;             /* L2CAP Registration info */
    tGAP_CCB          ccb_pool[GAP_MAX_CONNECTIONS];
} tGAP_CONN;

typedef struct
{
    tGAP_INFO        blk[GAP_MAX_BLOCKS];
    tBTM_CMPL_CB    *btm_cback[GAP_MAX_BLOCKS];
    UINT8            trace_level;
    tGAP_FINDADDR_CB findaddr_cb;           /* Contains the control block for finding a device addr */
    tGAP_CONN        conn;
} tGAP_CB;

#ifdef __cplusplus
extern "C" {
#endif

GAP_API extern tGAP_CB gap_cb;

/* gap_conn.c */
extern void     gap_conn_init (void);

/* gap_utils.c */
extern void     gap_find_addr_name_cb (void *p);
extern void     gap_find_addr_inq_cb (void *p);
extern UINT16   gap_convert_btm_status (tBTM_STATUS btm_status);
extern void     gap_btm_cback0 (void *p);
extern void     gap_btm_cback1 (void *p);

#ifdef __cplusplus
}
#endif

#endif /* GAP_INT_H */
