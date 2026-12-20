/*
*  This file is part of aasdk library project.
*  Copyright (C) 2018 f1x.studio (Michal Szwaj)
*
*  aasdk is free software: you can redistribute it and/or modify
*  it under the terms of the GNU General Public License as published by
*  the Free Software Foundation; either version 3 of the License, or
*  (at your option) any later version.

*  aasdk is distributed in the hope that it will be useful,
*  but WITHOUT ANY WARRANTY; without even the implied warranty of
*  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
*  GNU General Public License for more details.
*
*  You should have received a copy of the GNU General Public License
*  along with aasdk. If not, see <http://www.gnu.org/licenses/>.
*/

#pragma once

#include <stdint.h>

static const uint16_t AASDK_MAJOR = 1;
static const uint16_t AASDK_MINOR = 7;  // 1.7 as Google's DHU; < 1.6 gets only the legacy navigation messages

#include <cstdio>
#include <cstdlib>

// Protocol version requested from the phone (VERSION_REQUEST). The phone gates features on it:
// battery status needs >= 1.4, the modern navigation messages (0x8006/0x8007) >= 1.6.
// The environment variable AASDK_PROTOCOL_VERSION (e.g. "1.1") overrides the default.
inline void aasdkRequestedVersion(uint16_t& major, uint16_t& minor)
{
    major = AASDK_MAJOR;
    minor = AASDK_MINOR;
    const char* env = std::getenv("AASDK_PROTOCOL_VERSION");
    unsigned requestedMajor = 0, requestedMinor = 0;
    if(env != nullptr && std::sscanf(env, "%u.%u", &requestedMajor, &requestedMinor) == 2 && requestedMajor > 0)
    {
        major = static_cast<uint16_t>(requestedMajor);
        minor = static_cast<uint16_t>(requestedMinor);
    }
}

// True if the requested version is at least major.minor.
inline bool aasdkRequestedVersionAtLeast(uint16_t major, uint16_t minor)
{
    uint16_t requestedMajor, requestedMinor;
    aasdkRequestedVersion(requestedMajor, requestedMinor);
    return requestedMajor > major || (requestedMajor == major && requestedMinor >= minor);
}
