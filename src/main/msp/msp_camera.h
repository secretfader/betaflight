/*
 * This file is part of Cleanflight and Betaflight.
 *
 * Cleanflight and Betaflight are free software. You can redistribute
 * this software and/or modify this software under the terms of the
 * GNU General Public License as published by the Free Software
 * Foundation, either version 3 of the License, or (at your option)
 * any later version.
 *
 * Cleanflight and Betaflight are distributed in the hope that they
 * will be useful, but WITHOUT ANY WARRANTY; without even the implied
 * warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this software.
 *
 * If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "common/time.h"

/*
 * A mailbox between a camera bridge on an MSP port and the pilot's radio, which reaches
 * the FC through MSP over CRSF. Both only ever ask questions, so neither can reach the
 * other without somewhere to leave a message. Nothing here is saved or touches flight.
 *
 * MSP2_CAMERA_REPORT   bridge: the camera's state, up to CAMERA_REPORT_MAX bytes. The FC
 *                      does not read it. Reply: armed, request id, item, step. An id of 0
 *                      means there is no request. A request is handed out once.
 * MSP2_CAMERA_STATUS   radio: optional byte, how much of the report to send. Reply: the
 *                      report's age in 0.1 s (255 = none, or older), then the report.
 * MSP2_CAMERA_REQUEST  radio: id (not 0), item, step. Refused while armed or with no
 *                      bridge. Sending the same id again is safe: it is acted on once.
 */
#define CAMERA_REPORT_MAX           80
#define CAMERA_REQUEST_LENGTH       3
#define CAMERA_BRIDGE_TIMEOUT_MS    20000   // a bridge can go quiet while it looks for the camera
#define CAMERA_REQUEST_EXPIRY_MS    5000    // never act on something the pilot asked for long ago

typedef struct cameraRequest_s {
    uint8_t id;
    uint8_t item;
    uint8_t step;
} cameraRequest_t;

void cameraMailboxReset(void);
bool cameraMailboxReport(const uint8_t *report, unsigned length, bool armed, timeMs_t now, cameraRequest_t *request);
uint8_t cameraMailboxStatus(const uint8_t **report, unsigned *length, timeMs_t now);
bool cameraMailboxRequest(const cameraRequest_t *request, bool armed, timeMs_t now);
