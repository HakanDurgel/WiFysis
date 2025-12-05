#ifndef IWIFIDEVICEMAPPER_H
#define IWIFIDEVICEMAPPER_H

/*
 * Copyright (c) 2025 Hakan Durgel
 * Licensed under AGPL-3.0 (non-commercial use only)
 * https://www.gnu.org/licenses/agpl-3.0.html
 */

// FORWARD DECLERATIONS
enum class EWiFiDeviceCapability : int8_t;

class IWiFiDeviceMapper
{
public:
    virtual ~IWiFiDeviceMapper() = default;
    IWiFiDeviceMapper() = default;
    IWiFiDeviceMapper(const IWiFiDeviceMapper&) = default;
    IWiFiDeviceMapper& operator=(const IWiFiDeviceMapper&) = default;

protected:
    /**
     * @brief Maps the platform-specific number that represents a certain wifi-device-capability
     *        into a generic enum that allows for a cross-platform check
     * @param native    The platform-specific number representing a capability
     * @return Mapped, generic capability-value. Returns -1 if there's no mapping
     */
    virtual EWiFiDeviceCapability GetCapabilityFromNative( const int32_t native ) = 0;
};
#endif // IWIFIDEVICEMAPPER_H
