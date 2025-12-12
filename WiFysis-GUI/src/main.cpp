/*
 * Copyright (c) 2025 Hakan Durgel
 * Licensed under AGPL-3.0 (non-commercial use only)
 * https://www.gnu.org/licenses/agpl-3.0.html
 */

#include <QGuiApplication>
#include <QQmlApplicationEngine>

#include <wifiinterface.h>
#include <cnetworkmanager.h>
#include <INetworkManagerSubscriber.h>

#include <QDebug>

class Testclass : public INetworkManagerSubscriber
{
public:
    Testclass() {}
    virtual ~Testclass() {}

    // INetworkManagerSubscriber interface
public slots:
    virtual void WiFiDeviceAdded(const SWiFiDevice device) override
    {
        qDebug("YAY, a new interface %s with %d frequencies!", qPrintable(device.InterfaceName), device.Frequencies.size());
    }

    // INetworkManagerSubscriber interface
    virtual void WiFiDeviceRemoved(const SWiFiDevice device) override
    {
        qDebug("Oh no! Interface %s was removed!", qPrintable(device.InterfaceName));
    }

    // INetworkManagerSubscriber interface
    virtual void WiFiDeviceOpModeChanged( const EWiFiDeviceCapability cap )
    {
        qDebug("Device-OpMode changed to: %X", static_cast<uint8_t>(cap));
    }
};

int main(int argc, char *argv[])
{
    QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling);

    QGuiApplication app(argc, argv);

    CNetworkManager nwMan;
    CWifiInterface netlink;

    Testclass myTest;

    netlink.RegisterSubscriber(myTest);

    nwMan.Initialize(netlink);
    nwMan.Run();

    netlink.SetWifiDeviceOpMode(3, EWiFiDeviceCapability::MONITOR);

    QQmlApplicationEngine engine;
    engine.load(QUrl(QStringLiteral("qrc:/qml/main.qml")));
    if (engine.rootObjects().isEmpty())
        return -1;

    int retCode = app.exec();

    nwMan.Stop();

    return retCode;
}
