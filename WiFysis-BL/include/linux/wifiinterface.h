#ifndef WIFIINTERFACE_H
#define WIFIINTERFACE_H

/*
 * Copyright (c) 2025 Hakan Durgel
 * Licensed under AGPL-3.0 (non-commercial use only)
 * https://www.gnu.org/licenses/agpl-3.0.html
 */

// PROJECT INCLUDES
#include <cnetlinkinterface.h>

// Alias used to abstract the actual platform-specific implementation
using CWifiInterface = class CNetlinkInterface;

#endif // WIFIINTERFACE_H
