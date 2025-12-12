#ifndef NETWORKMANAGER_H
#define NETWORKMANAGER_H

/*
 * Copyright (c) 2025 Hakan Durgel
 * Licensed under AGPL-3.0 (non-commercial use only)
 * https://www.gnu.org/licenses/agpl-3.0.html
 */

// DEFINES
#define NL80211_ATTR_USRDATA (NL80211_ATTR_MAX+69)

// STL INCLUDES
#include <memory>

// QT INCLUDES
#include <QMap>
#include <QSemaphore>

// LIB INCLUDES (Netlink)
#include <netlink/netlink.h>
#include <netlink/genl/genl.h>
#include <netlink/genl/ctrl.h>
#include <netlink/attr.h>
#include <linux/nl80211.h>

// PROJECT INCLUDES
#include <cdevicediscovery.h>
#include <declerations.h>
#include <cfrequencyhelper.h>

class CNetlinkInterface : public CDeviceDiscovery
{
public:
    CNetlinkInterface();
    virtual ~CNetlinkInterface();

    EWiFiDeviceCapability RemovePendingInterfaceChange(const uint32_t seq);

public slots:
    // CDeviceDiscovery interface
    virtual void DoDiscovery() override;
    virtual void StopDiscovery() override;

    // INetworkManagerSubject interface
    virtual NMErrorCode SetWifiDeviceOpMode(const int64_t interfaceIdx, const EWiFiDeviceCapability cap) override;

protected:
    // CDeviceDiscovery interface
    virtual NMErrorCode Initialize() override;

    // IWiFiDeviceMapper interface
    virtual EWiFiDeviceCapability GetCapabilityFromNative(const int32_t native) override;

private:
    // Forwarder-Callbacks for netlink-calls
    static int NlCb_Valid(struct nl_msg* msg, void* arg);
    static int NlCb_Finish(struct nl_msg* msg, void* arg);
    static int NlCb_Ack(struct nl_msg* msg, void* arg);
    static int NlCb_Err(struct sockaddr_nl* sock, struct nlmsgerr* err, void* arg);

    // Callbacks for netlink-calls
    int HandleMessage(struct nl_msg* msg);
    NMErrorCode QueryInitialDeviceList();

    NMErrorCode HandleNewInterface(struct nl_msg* msg);
    NMErrorCode HandleDelInterface(struct nl_msg* msg);
    NMErrorCode HandleNewWiphy(struct nl_msg* msg);
    NMErrorCode HandleError(struct nlmsghdr* msg, const int32_t errCode);

    void TidyUp();

    struct nl_sock*     mNetlinkSock;
    int                 mNl80211Id;
    bool                mBulkReadFinished;
    bool                mThreadRunning;

    QMap<int64_t, SWiFiDevice>              mIncompleteInterfaces;
    QMap<uint32_t, EWiFiDeviceCapability>   mPendingInterfaceChanges;
};

#endif
