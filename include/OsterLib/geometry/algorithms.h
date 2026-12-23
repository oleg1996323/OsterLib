#pragma once
#include "OsterLib/geometry/BasicGeometry.h"
#include "OsterLib/geometry/Point.h"
#include "OsterLib/geometry/Straight.h"
#include "OsterLib/linalgebra/Strategy.h"

namespace geometry{
    template<uint64_t DIMENSIONS1,typename VALUE1_T,
        uint64_t DIMENSIONS2,typename VALUE2_T,
        uint64_t DIMENSIONS3,typename VALUE3_T,typename DOMAIN>
    long double cross(const BasicPoint<DIMENSIONS1,DOMAIN,VALUE1_T>& a,
            const BasicPoint<DIMENSIONS2,DOMAIN,VALUE2_T>& b, 
            const BasicPoint<DIMENSIONS3,DOMAIN,VALUE3_T>& c);
    template<uint64_t DIMENSIONS1,typename VALUE1_T,
        uint64_t DIMENSIONS2,typename VALUE2_T,
        uint64_t DIMENSIONS3,typename VALUE3_T,typename DOMAIN>
    bool on_segment(const BasicPoint<DIMENSIONS1,DOMAIN,VALUE1_T>& a,
            const BasicPoint<DIMENSIONS2,DOMAIN,VALUE2_T>& b, 
            const BasicPoint<DIMENSIONS3,DOMAIN,VALUE3_T>& c);
    template<uint64_t DIMENSIONS1,typename VALUE1_T,
        uint64_t DIMENSIONS2,typename VALUE2_T,typename DOMAIN>
    bool on_segment(const BasicPoint<DIMENSIONS1,DOMAIN,VALUE1_T>& seg,
            const BasicPoint<DIMENSIONS2,DOMAIN,VALUE2_T>& point);
    template<uint64_t DIMENSIONS1,typename VALUE1_T,
        uint64_t DIMENSIONS2,typename VALUE2_T,typename DOMAIN>
    long double pythagoras(const BasicLine<DIMENSIONS1,DOMAIN,VALUE1_T>& first,
                        const BasicLine<DIMENSIONS2,DOMAIN,VALUE2_T>& second) noexcept;
    template<uint64_t DIMENSIONS1,typename VALUE1_T,
        uint64_t DIMENSIONS2,typename VALUE2_T,typename DOMAIN>
    long double pythagoras2(const BasicLine<DIMENSIONS1,DOMAIN,VALUE1_T>& first,
                        const BasicLine<DIMENSIONS2,DOMAIN,VALUE2_T>& second) noexcept;

    template<uint64_t DIMENSIONS1,typename VALUE1_T,
        uint64_t DIMENSIONS2,typename VALUE2_T,
        uint64_t DIMENSIONS3,typename VALUE3_T,typename DOMAIN>
    long double cross(const BasicPoint<DIMENSIONS1,DOMAIN,VALUE1_T>& a,
            const BasicPoint<DIMENSIONS2,DOMAIN,VALUE2_T>& b, 
            const BasicPoint<DIMENSIONS3,DOMAIN,VALUE3_T>& c) {
        using value_result_t = std::common_type_t<
            std::common_type_t<VALUE1_T,VALUE2_T>,VALUE3_T>;
        using max_prec_t = std::common_type_t<value_result_t,long double>;
        return (static_cast<max_prec_t>(exec<Get,0>(b)) - 
                static_cast<max_prec_t>(exec<Get,0>(a))) * 
                (static_cast<max_prec_t>(exec<Get,1>(c)) - 
                static_cast<max_prec_t>(exec<Get,1>(a)))
            - (static_cast<max_prec_t>(exec<Get,1>(b)) - 
                static_cast<max_prec_t>(exec<Get,1>(a))) * 
                (static_cast<max_prec_t>(exec<Get,0>(c)) - 
                static_cast<max_prec_t>(exec<Get,0>(a)));
    }

    template<uint64_t DIMENSIONS1,typename VALUE1_T,
        uint64_t DIMENSIONS2,typename VALUE2_T,
        uint64_t DIMENSIONS3,typename VALUE3_T,typename DOMAIN>
    bool on_segment(const BasicPoint<DIMENSIONS1,DOMAIN,VALUE1_T>& first,
                    const BasicPoint<DIMENSIONS2,DOMAIN,VALUE2_T>& second,
                    const BasicPoint<DIMENSIONS3,DOMAIN,VALUE3_T>& to_check) 
    {
        using value_result_t = std::common_type_t<VALUE1_T,VALUE2_T>;
        using max_prec_t = std::common_type_t<value_result_t,long double>;
        static_assert(DIMENSIONS1==DIMENSIONS2 && DIMENSIONS1==DIMENSIONS3,
                "Please bring the points to the same dimension >=2");
        return [&]<std::size_t... Is>(std::index_sequence<Is...>){
            auto check = [&](auto ic){
                constexpr std::size_t I = decltype(ic)::value;
                return std::min(exec<Get,I>(first),
                        exec<Get,I>(second)) <= exec<Get,I>(to_check) && 
                        exec<Get,I>(to_check) <= 
                        std::max(exec<Get,I>(first), exec<Get,I>(second));
            };
            return ((check(std::integral_constant<std::size_t,Is>{})) && ... && true);
        }(std::make_index_sequence<DIMENSIONS1>());
    }

    template<uint64_t DIMENSIONS1,typename VALUE1_T,
        uint64_t DIMENSIONS2,typename VALUE2_T>
    long double pythagoras2(
            const BasicPoint<DIMENSIONS1,VALUE1_T>& first,
            const BasicPoint<DIMENSIONS2,VALUE2_T>& second) noexcept{
        static_assert(DIMENSIONS1==DIMENSIONS2,"Please bring the points to the same dimension >=2");
        return [&]<std::size_t... Is>(std::index_sequence<Is...>){
            auto delta2 = [&](auto ic){
                constexpr std::size_t I = decltype(ic)::value;
                long double delta = static_cast<long double>(exec<Get,I>(first))-
                                    static_cast<long double>(exec<Get,I>(second));
                return delta*delta;
            };
            return ((delta2(std::integral_constant<std::size_t,Is>{}))+...+0.0L);
        }(std::make_index_sequence<DIMENSIONS1>());
    }
    template<uint64_t DIMENSIONS1,typename VALUE1_T,
        uint64_t DIMENSIONS2,typename VALUE2_T>
    long double pythagoras(
            const BasicPoint<DIMENSIONS1,VALUE1_T>& first,
            const BasicPoint<DIMENSIONS2,VALUE2_T>& second) noexcept{
        return std::sqrtl(pythagoras2(first,second));
    }

    template<uint64_t DIM,typename DOMAIN,typename VALUE_T>
    bool point_zero(const BasicPoint<DIM,DOMAIN,VALUE_T>& point) noexcept{
        for(uint64_t i=0;i<DIM;++i)
            if(point.data()[i]>std::numeric_limits<VALUE_T>::epsilon())
                return false;
        return true;
    }

    template<uint64_t DIM1,uint64_t DIM2,
        typename DOMAIN,typename VALUE_T1,typename VALUE_T2>
    bool point_on_straight(
            const BasicStraight<DIM1,DOMAIN,VALUE_T1>& line,
            const BasicPoint<DIM2,DOMAIN,VALUE_T2>& point) noexcept
    {
        if(!line.is_valid())
            return false;
        auto u = linalgebra::Sub()(linalgebra::as_vector<DIM1,VALUE_T2>(point.data())
            ,linalgebra::as_vector<DIM1,VALUE_T2>(line.origin()));
        const auto& v = line.basis();
        auto w  = linalgebra::ExteriorProduct()(u,v);
        auto f2 = linalgebra::FrobeniusSquare()(w);
        if constexpr (std::is_floating_point_v<VALUE_T2>) {
            auto uu = linalgebra::InnerProduct()(u,u);
            auto vv = linalgebra::InnerProduct()(v,v);
            return f2 < 1e-12 * uu * vv;
        } else {
            return f2 == 0;
        }
    }

    template<uint64_t DIMENSIONS,typename DOMAIN,typename VALUE_T>
    BasicPoint<DIMENSIONS,DOMAIN,VALUE_T> from_basis(
            const linalgebra::Vector<DIMENSIONS,false,VALUE_T>& basis) noexcept
    {
        BasicPoint<DIMENSIONS,DOMAIN,VALUE_T> result;
        result.data() = basis.array();
        return result;
    }

    namespace D2{
        template<typename DOMAIN,typename VALUE_T1,typename VALUE_T2>
        double slope(
                const BasicPoint<2,DOMAIN,VALUE_T1>& point1,
                const BasicPoint<2,DOMAIN,VALUE_T2>& point2) noexcept;
        template<typename DOMAIN,typename VALUE_T1,typename VALUE_T2>
        bool straight_not_above_the_point(
                const BasicLine<2,DOMAIN,VALUE_T1>& line,
                const BasicPoint<2,DOMAIN,VALUE_T2>& point) noexcept
        {
            long double k = slope(line,point);
            if(std::isinf(k))
                return false;
            long double X0 = line.first().template get<1>()-
                k*exec<Get,0>(line.first());
            return exec<Get,1>(point)>k*exec<Get,0>(point)+X0 || 
                std::abs(exec<Get,1>(point)-
                k*exec<Get,0>(point)+X0)<
                    std::numeric_limits<double>::epsilon();
        }
        template<typename DOMAIN,typename VALUE_T1,typename VALUE_T2>
        bool straight_not_under_the_point(
                const BasicLine<2,DOMAIN,VALUE_T1>& line,
                const BasicPoint<2,DOMAIN,VALUE_T2>& point) noexcept
        {
            long double k = slope(line,point);
            if(std::isinf(k))
                return false;
            long double X0 = line.first().template get<1>() - 
                k*exec<Get,0>(line.first());
            return exec<Get,1>(point)<k*exec<Get,0>(point)+X0 || 
                std::abs(exec<Get,1>(point)-
                k*exec<Get,0>(point)+X0)<
                    std::numeric_limits<double>::epsilon();
        }
        template<typename DOMAIN,typename VALUE_T1,typename VALUE_T2>
        bool straight_above_the_point(
                const BasicLine<2,DOMAIN,VALUE_T1>& line,
                const BasicPoint<2,DOMAIN,VALUE_T2>& point) noexcept
        {
            long double k = slope(line,point);
            if(std::isinf(k))
                return false;
            double X0 = line.first().template get<1>() - k*exec<Get,0>(line.first());
            return exec<Get,1>(point)<k*exec<Get,0>(point)+X0;
        }
        template<typename DOMAIN,typename VALUE_T1,typename VALUE_T2>
        bool straight_under_the_point(
                const BasicLine<2,DOMAIN,VALUE_T1>& line,
                const BasicPoint<2,DOMAIN,VALUE_T2>& point) noexcept
        {
            long double k = slope(line,point);
            if(std::isinf(k))
                return false;
            long double X0 = line.first().template get<1>() - k*exec<Get,0>(line.first());
            return exec<Get,1>(point)>k*exec<Get,0>(point)+X0;
        }
        template<typename DOMAIN,typename VALUE_T1,typename VALUE_T2>
        double slope(
                const BasicPoint<2,DOMAIN,VALUE_T1>& point1,
                const BasicPoint<2,DOMAIN,VALUE_T2>& point2) noexcept
        {
            long double dX = exec<Get,0>(point2)-exec<Get,0>(point1);
            if(std::abs(dX)<std::numeric_limits<double>::epsilon()){
                return std::numeric_limits<double>::infinity();
            }
            long double dY = exec<Get,1>(point2)-exec<Get,1>(point1);
            return dY/dX;
        }
        template<typename DOMAIN,typename VALUE_T1,typename VALUE_T2>
        double angle(
                const BasicPoint<2,DOMAIN,VALUE_T1>& point1,
                const BasicPoint<2,DOMAIN,VALUE_T2>& point2) noexcept
        {
            return atan2l(exec<Get,1>(point2)-exec<Get,1>(point1),
                        exec<Get,0>(point2)-exec<Get,0>(point1));
        }
        template<typename DOMAIN,typename VALUE_T>
        bool is_vertical(const BasicStraight<2,DOMAIN,VALUE_T>& straight) noexcept
        {
            return straight.basis().array()[0] == 0;
        }
        template<typename DOMAIN,typename VALUE_T>
        bool is_horizontal(const BasicStraight<2,DOMAIN,VALUE_T>& straight) noexcept{
            return straight.basis().array()[1] == 0;
        }
    }
}