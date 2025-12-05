#ifndef INETWORKMANAGERSUBSCRIBER_H
#define INETWORKMANAGERSUBSCRIBER_H

/*
 * Copyright (c) 2025 Hakan Durgel
 * Licensed under AGPL-3.0 (non-commercial use only)
 * https://www.gnu.org/licenses/agpl-3.0.html
 */

// QT INCLUDES
#include <QObject>

// PROJECT INCLUDES
#include <swifidevice.h>

/**
 * @brief Interface which all Observers of the NetworkManager have to implement
 */
class INetworkManagerSubscriber : public QObject
{
    Q_OBJECT

public slots:
    virtual void WiFiDeviceAdded( const SWiFiDevice device ) = 0;
    virtual void WiFiDeviceRemoved( const SWiFiDevice device ) = 0;
    virtual void WiFiDeviceOpModeChanged( const EWiFiDeviceCapability cap ) = 0;
};

#endif
