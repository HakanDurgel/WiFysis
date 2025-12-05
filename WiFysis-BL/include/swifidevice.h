#ifndef SWIFIDEVICE_H
#define SWIFIDEVICE_H

/*
 * Copyright (c) 2025 Hakan Durgel
 * Licensed under AGPL-3.0 (non-commercial use only)
 * https://www.gnu.org/licenses/agpl-3.0.html
 */

// QT INCLUDES
#include <QString>
#include <QMap>
#include <QList>

// STL INCLUDES
#include <bitset>

enum class EWiFiDeviceCapability : int8_t
{
    UNSPECIFIED = -1,

    STATION = 0,// Client (STA) Mode: WiFi-Interface --> External Network
    AP,         // AP-Mode: WiFi-Interface <-- External Device
    ADHOC,      // IBSS mode (legacy ad-hoc networks without central coordination)
    MESH,       // 802.11s mesh node

    MONITOR,    // Monitor-Mode: Packet-Sniffing, disables Filtering on higher level

    P2P_CLIENT, // Wi-Fi Direct client (P2P device in client role)
    P2P_GO,     // Wi-Fi Direct Group Owner (acts similar to an AP)
    P2P_DEVICE  // Special non-netdev P2P management interface
};

struct SWiFiDevice
{
    SWiFiDevice():
        InterfaceIdx{-1},
        InterfaceHandle{-1},
        Capabilities{0}
    {}

    explicit SWiFiDevice( const QString interfaceName ):
        InterfaceName{interfaceName},
        InterfaceIdx{-1},
        InterfaceHandle{-1},
        Capabilities{0}
    {}

    bool HasCapability(const EWiFiDeviceCapability capability)
    {
        return EWiFiDeviceCapability::UNSPECIFIED != capability?
                this->Capabilities.test(static_cast<size_t>(capability))
                :
                false;
    }

    QString                         InterfaceName;
    int64_t                         InterfaceIdx;
    int64_t                         InterfaceHandle;
    std::bitset<8>                  Capabilities;
    QList<uint32_t>                 Frequencies;
};

Q_DECLARE_METATYPE(SWiFiDevice)

#endif // CWIFIDEVICE_H
