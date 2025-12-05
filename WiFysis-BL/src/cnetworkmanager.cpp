/*
 * Copyright (c) 2025 Hakan Durgel
 * Licensed under AGPL-3.0 (non-commercial use only)
 * https://www.gnu.org/licenses/agpl-3.0.html
 */

#include <cnetworkmanager.h>

CNetworkManager::CNetworkManager():
    mCurrentState {NMSTATE_INITIAL},
    mDiscoveryInterface {nullptr}
{
}

CNetworkManager::~CNetworkManager()
{
    if (this->mDiscoveryInterface && this->mCurrentState == NMSTATE_RUNNING)
    {
        this->Stop();
    }
}

NMErrorCode CNetworkManager::Initialize(CDeviceDiscovery &interface)
{
    if (NMSTATE_INITIAL != this->mCurrentState)
    {
        qWarning("Can't initialize Network-Manager; was already initializted!");
        return NM_INVALID;
    }

    this->mDiscoveryInterface = &interface;

    this->mCurrentState = NMSTATE_INITIALIZING;
    NMErrorCode errcode = NM_SUCCESS;

    if (NM_SUCCESS == (errcode = this->mDiscoveryInterface->Initialize()) )
    {
        this->mCurrentState = NMSTATE_INITIALIZED;

        this->mDiscoveryInterface->moveToThread(&this->mWorkerThread);
        this->connect(
            &this->mWorkerThread,      &QThread::started,
            this->mDiscoveryInterface, &CDeviceDiscovery::DoDiscovery
        );
        this->connect(
            this,                      &CNetworkManager::StopDiscovery,
            this->mDiscoveryInterface, &CDeviceDiscovery::StopDiscovery
        );

    }
    else
    {
        qFatal("Couldn't initialize Device Discovery with error-code %d", errcode);
    }

    return errcode;
}

NMErrorCode CNetworkManager::Run()
{
    if (NMSTATE_RUNNING == this->mCurrentState)
    {
        qWarning("Worker-Thread is already running - ignoring...");
        return NM_INVALID;
    }
    if (NMSTATE_INITIALIZED > this->mCurrentState)
    {
        qWarning("Network-Manager hasn't been initialized yet - ignoring...");
        return NM_INVALID;
    }

    this->mCurrentState = NMSTATE_RUNNING;
    this->mWorkerThread.start(QThread::HighPriority);
}

NMErrorCode CNetworkManager::Stop()
{
    if (NMSTATE_RUNNING == this->mCurrentState && this->mDiscoveryInterface)
    {
        this->mCurrentState = NMSTATE_STOPPED;

        this->mDiscoveryInterface->StopDiscovery();

        this->mWorkerThread.wait(2000);
        this->mWorkerThread.exit(0);

        qDebug("Network-Manager stopped Device-Discovery");
    }
}

