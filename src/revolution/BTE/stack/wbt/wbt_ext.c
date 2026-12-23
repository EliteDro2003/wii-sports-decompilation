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
 *  Copyright (C) 2003-2012 Broadcom Corporation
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
#include "sdp_api.h"
#include "sdpdefs.h"
#include "wbt_api.h"

/*******************************************************************************
**
** Function         WBT_ExtCreateRecord
**
** Description      This function adds the Broadcom extensions to the device
**                  ID record. If there is no record yet, it is created.
**                  Returns TRUE if the extensions were added.
**
*******************************************************************************/
BOOLEAN WBT_ExtCreateRecord (void)
{
    tSDP_DI_GET_RECORD  di_rec;
    UINT32              rec_handle = 0;
    UINT8               temp[4];
    UINT8              *p;
    UINT16              browse_group = UUID_SERVCLASS_PUBLIC_BROWSE_GROUP;

    if (SDP_GetLocalDiRecord (&di_rec, &rec_handle) != SDP_SUCCESS)
    {
        memset (&di_rec.rec, 0, sizeof (tSDP_DI_RECORD));

        di_rec.rec.vendor           = 0x000F;   /* Broadcom */
        di_rec.rec.vendor_id_source = 0x0001;   /* Bluetooth SIG */
        di_rec.rec.primary_record   = TRUE;

        if (SDP_SetLocalDiRecord (&di_rec.rec, &rec_handle) != SDP_SUCCESS)
        {
            rec_handle = 0;
            return (FALSE);
        }
    }

    /* Make the record visible in the public browse group */
    SDP_AddUuidSequence (rec_handle, ATTR_ID_BROWSE_GROUP_LIST, 1, &browse_group);

    /* Add the version of the extensions */
    p = temp;
    UINT16_TO_BE_STREAM (p, BRCM_EXT_VERSION);
    SDP_AddAttribute (rec_handle, ATTR_ID_EXT_BRCM_VERSION, UINT_DESC_TYPE, 2, temp);

    return (TRUE);
}
