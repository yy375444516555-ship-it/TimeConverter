#pragma once

#include "Frame.h"
#include "classTime.h"
#include "Satellite.h"
#include "GOST4401_81.h"

#include <Eigen/Dense>

template<typename FrameConverterT>
class AtmosphericDrag {
    const GOST4401_81& atmosphere_;
    const FrameConverterT& frameConverter_;

public:
    AtmosphericDrag(const GOST4401_81& atmosphere, const FrameConverterT& frameConverter)
        : atmosphere_(atmosphere), frameConverter_(frameConverter) {}

    Eigen::Vector3d operator()(
        const Eigen::Vector3d& position,
        const Eigen::Vector3d& velocity,
        const Time<Scale::TT>& time,
        const Satellite& sat) const;
};

template<typename FrameConverterT>
Eigen::Vector3d AtmosphericDrag<FrameConverterT>::operator()(
        const Eigen::Vector3d& position,
        const Eigen::Vector3d& velocity,
        const Time<Scale::TT>& time,
        const Satellite& sat) const {

    //из GCRS в ITRS
    const auto GCRStoITRS = frameConverter_(time, Frame::ITRS, Frame::GCRS);

    const auto [pos_itrs, vel_itrs] = GCRStoITRS(position, velocity);

    //Определение геометрической высоты
    double lat, lon, height;

    GeographicLib::Geocentric::WGS84().Reverse(
        pos_itrs.x(),
        pos_itrs.y(),
        pos_itrs.z(),
        lat, lon, height
    );

    // Плотность атмосферы по ГОСТ 4401-81
    const double rho = atmosphere_.getDensity(height);

    // Аэродинамическое ускорение в ITRS
    const Eigen::Vector3d acceleration_itrs = -0.5 * rho * sat.Cd * sat.area / sat.mass * vel_itrs.norm() * vel_itrs;

    // Обратный поворот в GCRS
    return GCRStoITRS.Q.conjugate() * acceleration_itrs;
    }