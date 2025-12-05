/*
 * Copyright (c) 2025 Hakan Durgel
 * Licensed under AGPL-3.0 (non-commercial use only)
 * https://www.gnu.org/licenses/agpl-3.0.html
 */

#include <cdevicediscovery.h>

static const bool wifideviceReg = qRegisterMetaType<SWiFiDevice>();

CDeviceDiscovery::CDeviceDiscovery()
{
    const QMetaObject* subjectMeta = this->metaObject();

    QMetaMethod signalMethod;
    for (int methodIdx = 0; methodIdx < subjectMeta->methodCount(); methodIdx++)
    {
        signalMethod = subjectMeta->method(methodIdx);
        if (signalMethod.methodType() == QMetaMethod::Signal && signalMethod.name().startsWith("listener_"))
        {
            this->mListenerMethods.push_back(signalMethod);
        }
    }
}

CDeviceDiscovery::~CDeviceDiscovery()
{
    // Be sure to disconnect all signals if there's still subscribers present
    while (this->mSubscribers.size())
    {
        this->DeregisterSubscriber(*this->mSubscribers.at(0));
    }
}

void CDeviceDiscovery::RegisterSubscriber( const INetworkManagerSubscriber& subscriber )
{
    if (std::find(this->mSubscribers.begin(), this->mSubscribers.end(), &subscriber) != this->mSubscribers.end())
    {
        qWarning("Subscriber %p is already in list - ignore", &subscriber);
    }
    else
    {
        this->mSubscribers.push_back(&subscriber);
        this->UpdateConnections(subscriber);
    }
}

void CDeviceDiscovery::DeregisterSubscriber( const INetworkManagerSubscriber& subscriber )
{
    const auto idx = std::find(this->mSubscribers.begin(), this->mSubscribers.end(), &subscriber);
    if (idx == this->mSubscribers.end())
    {
        qWarning("Subscriber %p not found in list - ignore", &subscriber);
    }
    else
    {
        this->mSubscribers.erase(idx);
        this->UpdateConnections(subscriber, false);
    }
}

void CDeviceDiscovery::UpdateConnections( const INetworkManagerSubscriber& subscriber, const bool connect )
{
    if (!connect)
    {
        this->disconnect(this, nullptr, &subscriber, nullptr);
        return;
    }

    const QMetaObject* subscriberMeta = subscriber.metaObject();

    QMetaMethod slot;
    for (int methodIdx = 0; methodIdx < subscriberMeta->methodCount(); methodIdx++)
    {
        slot = subscriberMeta->method(methodIdx);
        if (slot.methodType() == QMetaMethod::Slot)
        {
            auto iter = std::find_if(this->mListenerMethods.begin(), mListenerMethods.end(), [&slot](const QMetaMethod& method){
                QString needle = "listener_" + slot.name();
                return needle == method.name();
            });
            if (this->mListenerMethods.end() != iter)
            {
                if( !this->connect(this, (*iter), &subscriber, slot) )
                {
                    qFatal(
                        "Couldn't connect %s with %s of Subscriber %p",
                        (*iter).methodSignature().constData(),
                        slot.methodSignature().constData(),
                        &subscriber
                    );
                }
            }
        }
    }
}
