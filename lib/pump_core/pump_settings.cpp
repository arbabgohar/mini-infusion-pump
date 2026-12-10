#include "pump_settings.h"

namespace pump {

bool isRateValid(float rate_ml_h) {
    return rate_ml_h >= RATE_MIN_ML_H && rate_ml_h <= RATE_MAX_ML_H;
}

bool isVolumeValid(float volume_ml) {
    return volume_ml >= VTBI_MIN_ML && volume_ml <= VTBI_MAX_ML;
}

bool areSettingsValid(float rate_ml_h, float volume_ml) {
    return isRateValid(rate_ml_h) && isVolumeValid(volume_ml);
}

}  // namespace pump
