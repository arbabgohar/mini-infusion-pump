#pragma once

namespace pump {

constexpr float RATE_MIN_ML_H = 0.1f;
constexpr float RATE_MAX_ML_H = 10.0f;
constexpr float VTBI_MIN_ML = 0.1f;
constexpr float VTBI_MAX_ML = 100.0f;

// REQ-001: rate must be from 0.1 to 10.0 mL/h, inclusive
bool isRateValid(float rate_ml_h);

// REQ-002: volume to be infused must be from 0.1 to 100 mL, inclusive
bool isVolumeValid(float volume_ml);

// REQ-005 support: settings are valid only if both values are valid
bool areSettingsValid(float rate_ml_h, float volume_ml);

}  // namespace pump
