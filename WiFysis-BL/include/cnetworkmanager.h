#ifndef CNETWORKMANAGER_H
#define CNETWORKMANAGER_H

/*
 * Copyright (c) 2025 Hakan Durgel
 * Licensed under AGPL-3.0 (non-commercial use only)
 * https://www.gnu.org/licenses/agpl-3.0.html
 */

// QT INCLUDES
#include <QMetaObject>
#include <QMetaMethod>
#include <QDebug>
#include <QThread>

// PROJECT INCLUDES
#include <declerations.h>
#include <cdevicediscovery.h>

class CNetworkManager : public QObject
{
    Q_OBJECT

public:
    CNetworkManager();
    virtual ~CNetworkManager();

    /**
     * @brief   Platform-Specific initialization for the NetworkManager
     *          This has to be called before any other methods of the NetworkManager!
     *
     * @param   interface   The actual, platform-specific interface with which to gather
     *                      device-data. Will be run in its own thread.
     *
     * @see     CDeviceDiscovery::Initialize()
     * @return  Error-Code that has been raised during execution or NM_SUCCESS if no errors occured
     */
    NMErrorCode Initialize( CDeviceDiscovery& interface );

    /**
     * @brief   Run the worker-thread and invoke the overridden RunLoop()
     *          This call will not block - make sure the instance of this class
     *          lives long enough to run the workerthread!
     *
     * @see     RunLoop()
     * @return  Error-Code that has been raised during execution or NM_SUCCESS if no errors occured
     */
    NMErrorCode Run();

    /**
     * @brief   Stops the worker-thread and tries to end all running processes gracefully
     * @return  Error-Code that has been raised during execution or NM_SUCCESS if no errors occured
     */
    NMErrorCode Stop();

protected:

    enum NMState
    {
        NMSTATE_INITIAL,

        NMSTATE_INITIALIZING,
        NMSTATE_INITIALIZED,

        NMSTATE_RUNNING,
        NMSTATE_PAUSED,
        NMSTATE_STOPPED
    } mCurrentState;

private:    
    QThread                                         mWorkerThread;
    CDeviceDiscovery*                               mDiscoveryInterface;

signals:
    void StopDiscovery();

};

#endif
