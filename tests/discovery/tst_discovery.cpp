#include "DeviceDiscovery.h"
#include <QCoreApplication>
#include <cstdio>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    DeviceDiscovery discovery;
    discovery.start();
    const auto first = discovery.session();
    QMetaObject::invokeMethod(&discovery, [&, first] {
        discovery.onDeviceFound(first, "old", "192.0.2.10", 8080);
        discovery.onScanningChanged(first, true);
    }, Qt::QueuedConnection);
    discovery.stop();
    const auto before = discovery.devices();
    QCoreApplication::processEvents();
    if (discovery.devices() != before || discovery.scanning()) {
        std::fputs("Late callbacks changed stopped discovery\n", stderr);
        return 1;
    }

    discovery.start();
    const auto second = discovery.session();
    const auto count = discovery.devices().size();
    discovery.onScanningChanged(second, true);
    discovery.onDeviceFound(second, "new", "192.0.2.11", 8080);
    const auto current = discovery.devices();
    discovery.onScanningChanged(first, false);
    discovery.onDeviceLost(first, "new");
    discovery.onDeviceFound(first, "old", "192.0.2.10", 8080);
    if (current.size() != count + 1 || !discovery.scanning() || discovery.devices() != current) {
        std::fputs("Restarted discovery accepted the wrong callbacks\n", stderr);
        return 1;
    }

    discovery.onDeviceLost(second, "new");
    if (discovery.devices().size() != count) {
        std::fputs("Lost device was not removed\n", stderr);
        return 1;
    }
    return 0;
}
