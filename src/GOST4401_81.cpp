#include "../include/GOST4401_81.h"

#include "../data/GOST4401_81Raw.hpp"

#include <math.h>
#include <stdexcept>
#include <algorithm>

double GOST4401_81::loge_linear_segment(double x0, double x1, double f0, double f1, double p){
    if (x0 == x1) {
        throw std::invalid_argument(
            "loge_linear_segment: x0 and x1 must be different"
        );
    }

    if (f0 <= 0.0 || f1 <= 0.0) {
        throw std::invalid_argument(
            "loge_linear_segment: f0 and f1 must be positive"
        );
    }

    const double log_value = std::log(f0) + (p - x0) * (std::log(f1) - std::log(f0)) / (x1 - x0);
    return std::exp(log_value);
}

void GOST4401_81::find_bounds(double height, int& idx_left, int& idx_right){
     const auto& axis = SatelliteSystem::Atmosphere::GOST4401_81Raw::height;

     if (std::isnan(height))
        throw std::invalid_argument("find_bounds: height must not be NaN");

    if (height < axis.front())
        throw std::out_of_range("find_bounds: height is below the lower axis bound");

    if (height > axis.back())
        throw std::out_of_range("find_bounds: height is above the upper axis bound");

    auto it = std::upper_bound(axis.begin(), axis.end(), height);
    int idx = static_cast<int>(it - axis.begin());

    if (it == axis.end()) {
        idx_left = idx - 2;
    }
    else {
        idx_left = idx - 1;
    }

    idx_right = idx_left + 1;
}

double GOST4401_81::getDensity(double height) const{
    const auto& axis = SatelliteSystem::Atmosphere::GOST4401_81Raw::height;
    const auto& density = SatelliteSystem::Atmosphere::GOST4401_81Raw::density;

    int idx_left, idx_right;

    find_bounds(height, idx_left, idx_right);

    return loge_linear_segment(
        axis[idx_left],
        axis[idx_right],
        density[idx_left],
        density[idx_right],
        height
    );
}