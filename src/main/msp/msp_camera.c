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

#include <string.h>

#include "platform.h"

#ifdef USE_MSP_CAMERA_MAILBOX

#include "common/maths.h"

#include "msp_camera.h"

#define AGE_NONE 255

static uint8_t report[CAMERA_REPORT_MAX];
static uint8_t reportLength;
static timeMs_t reportAt;

static cameraRequest_t pending;     // id 0: nothing waiting
static timeMs_t pendingAt;
static uint8_t lastId;

void cameraMailboxReset(void)
{
    reportLength = 0;
    memset(&pending, 0, sizeof(pending));
    lastId = 0;
}

bool cameraMailboxReport(const uint8_t *data, unsigned length, bool armed, timeMs_t now, cameraRequest_t *request)
{
    memset(request, 0, sizeof(*request));
    if (length == 0 || length > CAMERA_REPORT_MAX) {
        return false;
    }

    memcpy(report, data, length);
    reportLength = length;
    reportAt = now;

    if (pending.id && !armed && now - pendingAt < CAMERA_REQUEST_EXPIRY_MS) {
        *request = pending;
    }
    pending.id = 0;
    return true;
}

uint8_t cameraMailboxStatus(const uint8_t **data, unsigned *length, timeMs_t now)
{
    *data = report;
    *length = 0;
    if (reportLength == 0) {
        return AGE_NONE;
    }
    if (now - reportAt >= CAMERA_BRIDGE_TIMEOUT_MS) {
        reportLength = 0;           // forget it, so an old report cannot look new when the clock wraps
        return AGE_NONE;
    }
    *length = reportLength;
    return MIN((now - reportAt) / 100, AGE_NONE - 1U);
}

bool cameraMailboxRequest(const cameraRequest_t *request, bool armed, timeMs_t now)
{
    if (armed) {
        pending.id = 0;
        return false;
    }
    if (request->id == 0) {
        return false;
    }
    if (request->id == lastId) {
        return true;                // the radio missed our answer and asked again
    }
    if (reportLength == 0 || now - reportAt >= CAMERA_BRIDGE_TIMEOUT_MS) {
        return false;
    }
    pending = *request;
    pendingAt = now;
    lastId = request->id;
    return true;
}

#endif
