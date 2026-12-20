#pragma once
#include <cstdint>

namespace geometry{
    template<typename G1,typename G2>
    bool coplanar(const G1& geom1,const G2& geom2) noexcept;

    template<uint64_t DIMENSION>
    struct Coplanar
    {
        template<typename G1, typename G2>
        bool operator()(const G1& geom1,const G2& geom2) 
            const noexcept(noexcept(coplanar(geom1,geom2)))
        {
            static_assert(std::is_same_v<typename G1::domain,typename G2::domain>);
            return coplanar(geom1,geom2);
        }
    };
}