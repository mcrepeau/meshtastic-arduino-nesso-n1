#include "NessoPower.h"
#include <Wire.h>

namespace
{
constexpr uint8_t gaugeAddress = 0x55;
constexpr uint8_t gaugeVoltageRegister = 0x08;
constexpr uint8_t gaugeChargePercentRegister = 0x2C;
constexpr uint16_t minBatteryVoltageMv = 2000;
constexpr uint16_t maxBatteryVoltageMv = 5000;

constexpr uint8_t chargerAddress = 0x49;
constexpr uint8_t chargerStatusRegister = 0x08;
constexpr uint8_t chargerPowerGood = 1 << 1;
constexpr uint8_t chargerChargeStateShift = 3;
constexpr uint8_t chargerChargeStateMask = 0x03;
constexpr uint8_t chargerPreCharge = 1;
constexpr uint8_t chargerFastCharge = 2;

constexpr uint8_t vinExpanderAddress = 0x44;
constexpr uint8_t expanderInputRegister = 0x0F;
constexpr uint8_t vinDetectPinMask = 1 << 5;

// The byte written in each transaction only selects a register. The fuel gauge
// stays sealed and keeps its programmed profile and learned capacity.
bool readRegister(uint8_t address, uint8_t reg, uint8_t *data, size_t length)
{
    Wire.beginTransmission(address);
    Wire.write(reg);
    if (Wire.endTransmission(false) != 0 || Wire.requestFrom(address, length) != length) {
        return false;
    }
    for (size_t i = 0; i < length; ++i) {
        int value = Wire.read();
        if (value < 0) {
            return false;
        }
        data[i] = static_cast<uint8_t>(value);
    }
    return true;
}

bool readGaugeWord(uint8_t reg, uint16_t &value)
{
    uint8_t data[2];
    if (!readRegister(gaugeAddress, reg, data, sizeof(data))) {
        return false;
    }
    value = data[0] | (static_cast<uint16_t>(data[1]) << 8);
    return true;
}
} // namespace

NessoPowerSample readNessoPower()
{
    NessoPowerSample sample;

    uint8_t vin;
    if (readRegister(vinExpanderAddress, expanderInputRegister, &vin, sizeof(vin))) {
        // The board's VIN_DETECT divider goes high when CHG_VIN is present.
        sample.externalPower = (vin & vinDetectPinMask) != 0;
    }

    uint8_t chargerStatus;
    if (readRegister(chargerAddress, chargerStatusRegister, &chargerStatus, sizeof(chargerStatus))) {
        if (!sample.externalPower.has_value()) {
            sample.externalPower = (chargerStatus & chargerPowerGood) != 0;
        }
        const uint8_t chargeState = (chargerStatus >> chargerChargeStateShift) & chargerChargeStateMask;
        sample.charging = chargeState == chargerPreCharge || chargeState == chargerFastCharge;
    }

    uint16_t voltage;
    if (readGaugeWord(gaugeVoltageRegister, voltage)) {
        if (voltage == 0) {
            sample.batteryVoltageMv = 0;
        } else if (voltage >= minBatteryVoltageMv && voltage <= maxBatteryVoltageMv) {
            sample.batteryVoltageMv = voltage;
            uint16_t percent;
            if (readGaugeWord(gaugeChargePercentRegister, percent) && percent <= 100) {
                sample.batteryPercent = percent;
            }
        }
    }
    return sample;
}
