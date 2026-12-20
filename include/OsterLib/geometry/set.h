#pragma once
#include <cstdint>

namespace geometry{
    template<uint64_t DIMENSION>
    struct Set{
        template<typename POINT_T,typename VALUE_T>
        void operator()(POINT_T& point,VALUE_T value){
            get<DIMENSION>(point) = value;
        }
    };
}