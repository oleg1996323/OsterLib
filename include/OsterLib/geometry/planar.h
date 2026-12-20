#pragma once
#include "OsterLib/geometry/definitions.h"

namespace geometry{
    template<typename G>
    bool planar(const G& geom);

    template<uint64_t DIMENSION>
    struct Planar
    {
        template<typename G>
        bool operator()(
            const G& geom) 
            const noexcept
        {
            static_assert(G::dimensions()>0);
            if constexpr(G::dimensions()<3)
                return true;
            else return planar(geom);
        }
    };
}