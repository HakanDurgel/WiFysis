/*
 * Copyright (c) 2025 Hakan Durgel
 * Licensed under AGPL-3.0 (non-commercial use only)
 * https://www.gnu.org/licenses/agpl-3.0.html
 */

#include <cnetlinkinterface.h>

CNetlinkInterface::CNetlinkInterface():
    mNetlinkSock        {nullptr},
    mNl80211Id          {-1},
    mBulkReadFinished   {false},
    mThreadRunning      {false}
{
}

CNetlinkInterface::~CNetlinkInterface()
{
    this->TidyUp();
}

EWiFiDeviceCapability CNetlinkInterface::RemovePendingInterfaceChange(const uint32_t seq)
{
    EWiFiDeviceCapability cap {EWiFiDeviceCapability::UNSPECIFIED};

    if (this->mPendingInterfaceChanges.contains(seq))
    {
        cap = this->mPendingInterfaceChanges[seq];
        this->mPendingInterfaceChanges.remove(seq);
    }

    return cap;
}

void CNetlinkInterface::TidyUp()
{
    this->mThreadRunning = false;

    if (this->mNetlinkSock)
    {
        nl_socket_free(this->mNetlinkSock);
        this->mNetlinkSock = nullptr;
    }
    this->mNl80211Id = -1;

    if (this->mWiFiDevices.size())
        this->mWiFiDevices.clear();
}

NMErrorCode CNetlinkInterface::Initialize()
{
    if (this->mNetlinkSock)
        this->TidyUp();

    this->mNetlinkSock = nl_socket_alloc();

    if (!this->mNetlinkSock)
    {
        qFatal("Couldn't allocate Netlink-Socket");
        return NMErrorCode::NM_ALLOC;
    }

    int ret = 0;
    if (0 != (ret = genl_connect(this->mNetlinkSock)))
    {
        qFatal("Couldn't connect netlink-socket (%d)", ret);
        this->TidyUp();
        return NM_COMMERR;
    }

    if (0 != (ret = nl_socket_set_nonblocking(this->mNetlinkSock)))
    {
        qFatal("Couldn't set netlink-socket non-blocking (%d)", ret);
        this->TidyUp();
        return NM_CONFIG;
    }

    this->mNl80211Id = genl_ctrl_resolve(this->mNetlinkSock, "nl80211");

    if (this->mNl80211Id < 0)
    {
        qFatal("Couldn't resolve control id (%d)", this->mNl80211Id);
        this->TidyUp();
        return NM_CONFIG;
    }

    // Use auto-ack and auto-seq for outgoing messages
    nl_socket_disable_seq_check(this->mNetlinkSock);
    nl_socket_disable_auto_ack(this->mNetlinkSock);

    // Install the needed callbacks that call the respective class-method
    const std::pair<nl_cb_type, int(*)(struct nl_msg* msg, void* arg)> callbacks[] = {
        {NL_CB_VALID,  this->NlCb_Valid},
        {NL_CB_FINISH, this->NlCb_Finish},
        {NL_CB_ACK,    this->NlCb_Ack}
    };

    for (const auto callback: callbacks)
    {
        if ((ret = nl_socket_modify_cb(this->mNetlinkSock, callback.first, NL_CB_CUSTOM, callback.second, this)) != 0)
        {
            qFatal("Couldn't register netlink-callback %d with errcode %d", callback.first, ret);
            this->TidyUp();
            return NM_CONFIG;
        }
    }

    // Also register an error-callback to check for "real" ack's
    nl_socket_modify_err_cb(this->mNetlinkSock, NL_CB_CUSTOM, this->NlCb_Err, this);

    // Resolve the multicast-groups for the HandleEvent-Method to find out changes in interfaces
    const char* const multicastGrps[] = {"config"};
    for (auto group: multicastGrps)
    {
        if (0 > (ret = genl_ctrl_resolve_grp(this->mNetlinkSock, "nl80211", group)))
        {
            qFatal("Couldn't resolve multicast group (%s) with errcode %d", group, ret);
            this->TidyUp();
            return NM_CONFIG;
        }
        else if (0 > (ret = nl_socket_add_membership(this->mNetlinkSock, ret)))
        {
            qFatal("Couldn't add membership for group (%s) with errcode %d", group, ret);
            this->TidyUp();
            return NM_CONFIG;
        }
    }

    return NMErrorCode::NM_SUCCESS;
}

void CNetlinkInterface::DoDiscovery()
{
    this->mThreadRunning = true;

    struct pollfd pfd = { nl_socket_get_fd(this->mNetlinkSock), POLLIN, 0 };
    int ret = 0;
    NMErrorCode errcode = NM_SUCCESS;

    errcode = QueryInitialDeviceList();

    while(this->mThreadRunning)
    {
        // wait for 500ms for any messages, otherwise check if the thread is already done
        ret = poll(&pfd, 1, 500);

        if (0 > ret)
        {
            if (EINTR == errno) continue;

            qWarning("Message polling for netlink-messages interrupted (%d)", errno);
            errcode = NM_POLL_ERR;

            break;
        }
        else if (ret == 0)
        {
            // timeout
            continue;
        }

        if (pfd.revents & (POLLERR | POLLHUP | POLLNVAL))
        {
            if (!this->mThreadRunning)
            {
                qDebug("Discovery-Thread stopped from outside the thread.");
            }
            else
            {
                qWarning("Error occured while polling for netlink-messages");
                errcode = NM_POLL_ERR;
            }
            break;
        }

        if (pfd.revents & POLLIN)
        {
            // processes all currently queued msgs
            while (0 == (ret = nl_recvmsgs_default(this->mNetlinkSock)));

            if (-NLE_AGAIN == ret)
            {
                // internal cache emptied - poll again
                continue;
            }

            qWarning("Error occured while requesting to receive netlink-messages (%d)", ret);
            errcode = NM_POLL_ERR;
            break;

        }
    }

    this->TidyUp();
    emit DiscoveryDone(errcode);
}

void CNetlinkInterface::StopDiscovery()
{
    this->mThreadRunning = false;
}

NMErrorCode CNetlinkInterface::SetWifiDeviceOpMode(const int64_t interfaceIdx, const EWiFiDeviceCapability cap)
{
    if (!this->mNetlinkSock)
    {
        qWarning("Netlink-Socket not yet initialized - ignoring request.");
        return NM_UNINITIALIZED;
    }

    if (EWiFiDeviceCapability::UNSPECIFIED == cap)
    {
        qWarning("Can't set the interfacetype to 'Unspecified'!");
        return NM_INVALIDARGS;
    }

    struct nl_msg *msg = nlmsg_alloc();
    if (!msg)
    {
        qWarning("Wasn't able to allocate netlink-message");
        return NM_ALLOC;
    }

    auto ret = genlmsg_put(
        msg, NL_AUTO_PORT, NL_AUTO_SEQ,
        this->mNl80211Id, 0, NLM_F_ACK,
        NL80211_CMD_SET_INTERFACE, 0
    );
    if (!ret)
    {
        qWarning("Wasn't able to construct the netlink-message!");
        nlmsg_free(msg);
        return NM_COMMERR;
    }

    // Get the reverse mapping of nl80211_iftype --> EWiFiDeviceCapability
    uint32_t iftype = 0;
    for (; iftype < NUM_NL80211_IFTYPES && this->GetCapabilityFromNative(iftype) != cap; iftype++);
    if (iftype == NUM_NL80211_IFTYPES)
    {
        nlmsg_free(msg);

        qFatal("No reverse mapping found to map OpMode %d", static_cast<uint8_t>(cap));
        return NM_INVALIDARGS;
    }

    // Set the Interface-ID in order to reference the device
    nla_put_u32(msg, NL80211_ATTR_IFINDEX, static_cast<uint32_t>(interfaceIdx));

    // Finally, set the desired interface-type
    nla_put_u32(msg, NL80211_ATTR_IFTYPE, iftype);
/*
    nla_put_u64(msg, NL80211_ATTR_USRDATA, static_cast<uint64_t>(
            (static_cast<uint64_t>(nlmsg_hdr(msg)->nlmsg_seq) << 32) |
            static_cast<uint32_t>(cap)
        )
    );
*/

    NMErrorCode errCode = NM_SUCCESS;
    int sendRet;

    if (0 > (sendRet = nl_send_auto(this->mNetlinkSock, msg)))
    {
        qWarning("Wasn't able to send netlink-message (cmd: %d, ret: %d)", NL80211_CMD_SET_INTERFACE, sendRet);
        errCode = NM_COMMERR;
    }
    else
    {
        uint32_t seq = nlmsg_hdr(msg)->nlmsg_seq;
        if (this->mPendingInterfaceChanges.contains(seq))
        {
            qWarning("Re-Use of sequence %d for pending interface change!", seq);
        }

        this->mPendingInterfaceChanges.insert(seq, cap);
    }

    nlmsg_free(msg);

    // Drain the msg-queue to prevent BUSY-BUG
    while (0 == nl_recvmsgs_default(this->mNetlinkSock));

    return errCode;
}

EWiFiDeviceCapability CNetlinkInterface::GetCapabilityFromNative( const int32_t native )
{
    switch (native)
    {
        case NL80211_IFTYPE_STATION:       return EWiFiDeviceCapability::STATION;
        case NL80211_IFTYPE_AP:            return EWiFiDeviceCapability::AP;
        case NL80211_IFTYPE_ADHOC:         return EWiFiDeviceCapability::ADHOC;
        case NL80211_IFTYPE_MESH_POINT:    return EWiFiDeviceCapability::MESH;
        case NL80211_IFTYPE_MONITOR:       return EWiFiDeviceCapability::MONITOR;
        case NL80211_IFTYPE_P2P_CLIENT:    return EWiFiDeviceCapability::P2P_CLIENT;
        case NL80211_IFTYPE_P2P_GO:        return EWiFiDeviceCapability::P2P_GO;
        case NL80211_IFTYPE_P2P_DEVICE:    return EWiFiDeviceCapability::P2P_DEVICE;

        case NL80211_IFTYPE_UNSPECIFIED:
        default:
            return EWiFiDeviceCapability::UNSPECIFIED;
            [[fallthrough]];
    }
}

// Forwarder-Callbacks for netlink-calls
int CNetlinkInterface::NlCb_Valid(struct nl_msg* msg, void* arg)
{
    auto thisPtr = static_cast<CNetlinkInterface*>(arg);
    thisPtr->HandleMessage(msg);
    return NL_OK;
}
int CNetlinkInterface::NlCb_Finish([[maybe_unused]]struct nl_msg* msg, void* arg)
{
    auto thisPtr = static_cast<CNetlinkInterface*>(arg);
    thisPtr->mBulkReadFinished = true;
    return NL_STOP;
}
int CNetlinkInterface::NlCb_Ack(struct nl_msg* msg, void* arg)
{
    auto thisPtr = static_cast<CNetlinkInterface*>(arg);

    struct nlmsghdr *hdr = nlmsg_hdr(msg);
    const uint32_t seq = hdr->nlmsg_seq;

    auto cap = thisPtr->RemovePendingInterfaceChange(seq);
    if (EWiFiDeviceCapability::UNSPECIFIED == cap)
    {
        qWarning("Couldn't find a pending interface change with given sequence %d", seq);
        return NL_STOP;
    }

    emit thisPtr->listener_WiFiDeviceOpModeChanged(cap);

    return NL_OK;
}

int CNetlinkInterface::NlCb_Err([[maybe_unused]]sockaddr_nl* sock, nlmsgerr* err, void* arg)
{
    auto thisPtr = static_cast<CNetlinkInterface*>(arg);

    if (NM_KERNEL_ERR != thisPtr->HandleError(&err->msg, err->error))
        return NL_OK;

    return NL_STOP;
}

int CNetlinkInterface::HandleMessage(nl_msg* msg)
{
    struct nlmsghdr* nlh    = nlmsg_hdr(msg);
    struct genlmsghdr* gnlh = static_cast<genlmsghdr*>(nlmsg_data(nlh));

    qDebug("NL-Message-Type: %d", nlh->nlmsg_type);

    if (nlh->nlmsg_type != this->mNl80211Id)
        return NL_OK;

    // These events are sent when an interface appears/disappears at runtime
    qDebug("NL-Message received: %d", gnlh->cmd);
    switch (gnlh->cmd)
    {
        case NL80211_CMD_NEW_WIPHY:
            this->HandleNewWiphy(msg);
            break;

        case NL80211_CMD_NEW_INTERFACE:
            this->HandleNewInterface(msg);
            break;

        case NL80211_CMD_DEL_INTERFACE:
            this->HandleDelInterface(msg);
            break;

    default:
        break;
    }

    return NL_OK;
}

NMErrorCode CNetlinkInterface::QueryInitialDeviceList()
{
    if (!this->mNetlinkSock)
    {
        qWarning("Netlink-Socket not yet initialized - ignoring request.");
        return NM_UNINITIALIZED;
    }

    for (const auto msgCMD: {NL80211_CMD_GET_INTERFACE, NL80211_CMD_GET_WIPHY})
    {
        struct nl_msg *msg = nlmsg_alloc();
        if (!msg)
        {
            qWarning("Wasn't able to allocate netlink-message");
            return NM_ALLOC;
        }

        auto ret = genlmsg_put(
            msg, NL_AUTO_PORT, NL_AUTO_SEQ,
            this->mNl80211Id, 0, NLM_F_DUMP,
            msgCMD, 0
        );
        if (!ret)
        {
            qWarning("Wasn't able to put Netlink-Message (%d) Headers into the message", msgCMD);
            nlmsg_free(msg);
            return NM_COMMERR;
        }

        int retCode = 0;
        if (0 > (retCode = nl_send_auto(this->mNetlinkSock, msg)))
        {
            qWarning("Wasn't able to send netlink-message (cmd: %d, ret: %d)", msgCMD, retCode);
        }

        nlmsg_free(msg);

        // Drain the msg-queue to prevent BUSY-BUG
        while (0 == nl_recvmsgs_default(this->mNetlinkSock));
    }
    return NM_SUCCESS;
}

NMErrorCode CNetlinkInterface::HandleNewInterface(struct nl_msg* msg)
{
    struct nlmsghdr *nlh = nlmsg_hdr(msg);
    struct genlmsghdr *gnlh = genlmsg_hdr(nlh);

    struct nlattr *tb = static_cast<struct nlattr*>(genlmsg_attrdata(gnlh, 0));
    int len = genlmsg_attrlen(gnlh, 0);

    struct nlattr* ifnameAttr = nla_find(tb, len, NL80211_ATTR_IFNAME);
    struct nlattr* ifidxAttr  = nla_find(tb, len, NL80211_ATTR_IFINDEX);
    struct nlattr* wiphyAttr  = nla_find(tb, len, NL80211_ATTR_WIPHY);

    if (!ifnameAttr || !wiphyAttr || !ifidxAttr)
    {
        // Return if the minimum required attributes aren't present (should never happen!)
        qWarning("Error while parsing: No interface-specific attributes found!");
        return NM_PARSE_ERR;
    }

    bool signalListeners    = false;

    QString interfaceName  = nla_get_string(ifnameAttr);
    int64_t wiphyIdx       = nla_get_u32(wiphyAttr);
    int64_t interfaceIdx   = nla_get_u32(ifidxAttr);

    qDebug("New Interface detected: [%ld] %s", wiphyIdx, qPrintable(interfaceName));

    SWiFiDevice newDevice(interfaceName);
    newDevice.InterfaceIdx = interfaceIdx;
    newDevice.InterfaceHandle = wiphyIdx;

    if (this->mIncompleteInterfaces.contains(wiphyIdx))
    {
        // It seems that there was a WIPHY-Dump before this one - merge them!
        SWiFiDevice* device = &this->mIncompleteInterfaces[wiphyIdx];

        newDevice.Capabilities = device->Capabilities;
        newDevice.Frequencies = device->Frequencies;

        // remove the incomplete fragment
        this->mIncompleteInterfaces.remove(wiphyIdx);

        signalListeners = true;
    }

    const auto iter = this->mWiFiDevices.insert(interfaceName, newDevice);

    if (signalListeners)
    {
        emit listener_WiFiDeviceAdded( *iter );
    }

    return NM_SUCCESS;
}

NMErrorCode CNetlinkInterface::HandleDelInterface(nl_msg *msg)
{
    struct nlmsghdr *nlh = nlmsg_hdr(msg);
    struct genlmsghdr *gnlh = genlmsg_hdr(nlh);

    struct nlattr *tb = static_cast<struct nlattr*>(genlmsg_attrdata(gnlh, 0));
    int len = genlmsg_attrlen(gnlh, 0);

    struct nlattr* ifnameAttr = nla_find(tb, len, NL80211_ATTR_IFNAME);
    struct nlattr* ifidxAttr  = nla_find(tb, len, NL80211_ATTR_IFINDEX);

    if (!ifnameAttr || !ifidxAttr)
    {
        // Return if the minimum required attributes aren't present (should never happen!)
        qWarning("Error while parsing: No interface-specific attributes found!");
        return NM_PARSE_ERR;
    }

    QString interfaceName  = nla_get_string(ifnameAttr);

    if (this->mWiFiDevices.contains(interfaceName))
    {
        SWiFiDevice& device = this->mWiFiDevices[interfaceName];

        if (device.Frequencies.size())
            device.Frequencies.clear();

        emit listener_WiFiDeviceRemoved( device );
        this->mWiFiDevices.remove(interfaceName);
    }

    return NM_SUCCESS;
}

NMErrorCode CNetlinkInterface::HandleNewWiphy(nl_msg *msg)
{
    struct nlmsghdr *nlh = nlmsg_hdr(msg);
    struct genlmsghdr *gnlh = genlmsg_hdr(nlh);

    struct nlattr *tb = static_cast<struct nlattr*>(genlmsg_attrdata(gnlh, 0));
    int len = genlmsg_attrlen(gnlh, 0);

    struct nlattr* wiphyAttr  = nla_find(tb, len, NL80211_ATTR_WIPHY);
    struct nlattr* iftypes    = nla_find(tb, len, NL80211_ATTR_SUPPORTED_IFTYPES);
    struct nlattr* freqBands  = nla_find(tb, len, NL80211_ATTR_WIPHY_BANDS);

    if (!wiphyAttr || !iftypes || !freqBands)
    {
        qWarning("Wiphy-Infos not sufficient for handling (Phy: %d, Types: %d, Bands: %d)",
                 wiphyAttr != nullptr, iftypes != nullptr, freqBands != nullptr);
        return NM_PARSE_ERR;
    }

    int64_t wiphyIdx = nla_get_u32(wiphyAttr);

    SWiFiDevice device;
    device.InterfaceHandle = wiphyIdx;

    // Check what capabilities this wiphy has
    struct nlattr* attrib;
    int rem, rem_freq;

    EWiFiDeviceCapability cap;
    nla_for_each_nested(attrib, iftypes, rem)
    {
        if (EWiFiDeviceCapability::UNSPECIFIED != (cap = this->GetCapabilityFromNative(nla_type(attrib))))
        {
            device.Capabilities.set(static_cast<uint8_t>(cap));
        }
    }

    // List all available frequencies/bands
    struct nlattr* band, * freq;

    nla_for_each_nested(band, freqBands, rem)
    {
        struct nlattr *tb_band[NL80211_BAND_ATTR_MAX + 1] = {};
        if (nla_parse(tb_band, NL80211_BAND_ATTR_MAX, static_cast<nlattr*>(nla_data(band)), nla_len(band), nullptr) < 0)
            continue;

        if (!tb_band[NL80211_BAND_ATTR_FREQS])
            continue;

        nla_for_each_nested(freq, tb_band[NL80211_BAND_ATTR_FREQS], rem_freq)
        {
            struct nlattr *tb_freq[NL80211_FREQUENCY_ATTR_MAX + 1] = {};
            if (nla_parse(tb_freq, NL80211_FREQUENCY_ATTR_MAX, static_cast<nlattr*>(nla_data(freq)), nla_len(freq), nullptr) < 0)
                continue;

            if (tb_freq[NL80211_FREQUENCY_ATTR_DISABLED])
                continue;

            if (tb_freq[NL80211_FREQUENCY_ATTR_FREQ])
            {
                device.Frequencies.append(nla_get_u32(tb_freq[NL80211_FREQUENCY_ATTR_FREQ]));
            }
        }
    }

    const auto& list = this->mWiFiDevices.values();
    auto deviceFound = std::find_if(
                list.begin(),
                list.end(),
                [&wiphyIdx](const SWiFiDevice& elem)
                {
                    return (elem.InterfaceHandle == wiphyIdx);
                }
    );

    if (deviceFound != list.end())
    {
        SWiFiDevice& outDevice = this->mWiFiDevices[ (*deviceFound).InterfaceName ];
        // Interface-Infos arrived first. Append Wiphy-Related data.
        outDevice.Capabilities = device.Capabilities;
        outDevice.Frequencies = device.Frequencies;

        // WiFi-Device infos complete - send signal
        emit listener_WiFiDeviceAdded( outDevice );
    }
    else
    {
        // Interface-Infos unkown - put fragmented data into cache for later
        this->mIncompleteInterfaces.insert(wiphyIdx, device);
    }

    return NM_SUCCESS;
}

NMErrorCode CNetlinkInterface::HandleError(nlmsghdr *msg, const int32_t errCode)
{
    auto gnlh = static_cast<genlmsghdr*>(nlmsg_data(msg));

    qDebug() << "Netlink-Error: " << strerror(-errCode) << " (" << errCode << ") for CMD " << gnlh->cmd;

    if (NL80211_CMD_SET_INTERFACE == gnlh->cmd)
    {
        /*
        struct nlattr *tb = static_cast<struct nlattr*>(genlmsg_attrdata(gnlh, 0));
        int len = genlmsg_attrlen(gnlh, 0);

        struct nlattr* userdata  = nla_find(tb, len, NL80211_ATTR_USRDATA);
        if (!userdata)
        {
            qWarning("Netlink-Error doesn't contain userdata - ignore.");
        }
        else
        {
            auto errCookie = nla_get_u64(userdata);
            uint32_t requestedCapability = errCookie & 0xFFFFFFFF;
        */
        emit listener_WiFiDeviceOpModeChanged(EWiFiDeviceCapability::UNSPECIFIED);
        //}
    }

    return (0 == errCode)? NM_SUCCESS : NM_KERNEL_ERR;
}
