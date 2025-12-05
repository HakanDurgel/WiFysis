#ifndef CDEVICEDISCOVERY_H
#define CDEVICEDISCOVERY_H

/*
 * Copyright (c) 2025 Hakan Durgel
 * Licensed under AGPL-3.0 (non-commercial use only)
 * https://www.gnu.org/licenses/agpl-3.0.html
 */

// QT INCLUDES
#include <QObject>
#include <QMetaObject>
#include <QMetaMethod>
#include <QDebug>
#include <QMap>

// STL INCLUDES
#include <vector>
#include <functional>

// PROJECT INCLUDES
#include <iwifidevicemapper.h>
#include <swifidevice.h>
#include <INetworkManagerSubject.h>
#include <INetworkManagerSubscriber.h>
#include <declerations.h>

// FORWARD DECLERATIONS
class CNetworkManager;

class CDeviceDiscovery : public QObject,
                         public IWiFiDeviceMapper,
                         public INetworkManagerSubject
{
    Q_OBJECT

public:
    CDeviceDiscovery();
    virtual ~CDeviceDiscovery();

    // INetworkManagerSubject interface
    virtual void RegisterSubscriber(const INetworkManagerSubscriber &subscriber) override;
    virtual void DeregisterSubscriber(const INetworkManagerSubscriber &subscriber) override;

protected:
    /**
     * @brief   Initialize Platform-Specific device discovery
     * @return  Error-Code that has been raised during execution or NM_SUCCESS if no errors occured
     */
    virtual NMErrorCode Initialize() = 0;

    QMap<QString, SWiFiDevice>                      mWiFiDevices;

    friend class CNetworkManager;

signals:
    void listener_WiFiDeviceAdded( const SWiFiDevice device );
    void listener_WiFiDeviceRemoved( const SWiFiDevice device );
    void listener_WiFiDeviceOpModeChanged( const EWiFiDeviceCapability cap );

    void DiscoveryDone(const NMErrorCode errcode);
    void DiscoveryStopped(const NMErrorCode errcode);

private:
    /**
     * @brief Connects/Disconnects all signals of this class that begin with "listener_"
     *        and are also Slots in the specified Subscriber
     * @param subscriber    The subscriber that is interested in updates
     * @param connect       Whether to connect or disconnect signals/slots
     */
    void UpdateConnections( const INetworkManagerSubscriber& subscriber, const bool connect = true );

    std::vector<const INetworkManagerSubscriber*>   mSubscribers;
    std::vector<QMetaMethod>                        mListenerMethods;

public slots:
    virtual void DoDiscovery() = 0;
    virtual void StopDiscovery() = 0;
};

#endif // CDEVICEDISCOVERY_H
