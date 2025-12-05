#ifndef INETWORKMANAGERSUBJECT_H
#define INETWORKMANAGERSUBJECT_H

/*
 * Copyright (c) 2025 Hakan Durgel
 * Licensed under AGPL-3.0 (non-commercial use only)
 * https://www.gnu.org/licenses/agpl-3.0.html
 */

// PROJECT INCLUDES
#include <declerations.h>

// FORWARD DECLERATIONS
class INetworkManagerSubscriber;
enum EWiFiDeviceCapability;

class INetworkManagerSubject
{
public:
    /**
     * @brief Connects all internal signals with the slots from the subscriber
     * @param subscriber    The observer that is interested in updates of devices
     */
    virtual void RegisterSubscriber( const INetworkManagerSubscriber& subscriber ) = 0;

    /**
     * @brief Disconnects all internal signals with the slots from the subscriber
     * @param subscriber    The observer that is not interested in updates anymore
     */
    virtual void DeregisterSubscriber( const INetworkManagerSubscriber& subscriber ) = 0;

    /**
     * @brief Sets the desired operation mode and replies with a signal. Method will NOT block.
     *        Wait for the signal to arrive before sending another op-mode!
     * @param interfaceIdx  The index of the wifi-interface (@see SWifiDevice)
     * @param cap           The desired operation mode
     * @see CDeviceDiscovery::listener_WiFiDeviceOpModeChanged
     */
    virtual NMErrorCode SetWifiDeviceOpMode( const int64_t interfaceIdx, const EWiFiDeviceCapability cap ) = 0;
};

#endif
