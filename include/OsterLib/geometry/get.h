#pragma once
#include <cstdint>
#include "OsterLib/geometry/definitions.h"

namespace geometry{

    template<uint64_t DIMENSION>
    struct Get{
        template<typename POINT_T>
        auto& operator()(POINT_T& point)
        {
            return get<DIMENSION>(point);
        };
        template<typename POINT_T>
        const auto&
            operator()(const POINT_T& point) const
        {
            return get<DIMENSION>(point);
        };
};
}