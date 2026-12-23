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

tGAP_CB gap_cb;

/*******************************************************************************
**
** Function         GAP_Init
**
** Description      Initializes the control blocks used by GAP. This routine
**                  should not be called except once per stack invocation.
**
*******************************************************************************/
void GAP_Init (void)
{
    memset (&gap_cb, 0, sizeof (tGAP_CB));

    /*** Initialize the callbacks for BTM; Needs to be one per GAP_MAX_BLOCKS ***/
    gap_cb.btm_cback[0] = gap_btm_cback0;
    gap_cb.btm_cback[1] = gap_btm_cback1;

    gap_cb.trace_level = BT_TRACE_LEVEL_DEBUG;

    gap_conn_init();
}
