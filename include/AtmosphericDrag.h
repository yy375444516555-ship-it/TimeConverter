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