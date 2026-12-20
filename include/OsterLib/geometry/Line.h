#pragma once
#include <cmath>
#include <numbers>
#include <system_error>
#include <optional>
#include "OsterLib/geometry/algorithms.h"
#include "OsterLib/geometry/BasicGeometry.h"
#include "OsterLib/geometry/Point.h"
#include "OsterLib/geometry/cut.h"
#include "OsterLib/geometry/intersects.h"
#include "OsterLib/geometry/clip.h"
#include "OsterLib/geometry/coplanar.h"
#include "OsterLib/linalgebra/Strategy.h"


namespace geometry{
    template<uint64_t DIMENSIONS,typename DOMAIN,typename VALUE_T>
    class BasicLine:public BasicGeometry<false,DIMENSIONS,DOMAIN>{
        BasicPoint<DIMENSIONS,DOMAIN,VALUE_T> first_;
        BasicPoint<DIMENSIONS,DOMAIN,VALUE_T> second_;
        public:
        using id = uint64_t;
        BasicLine() = default;
        BasicLine(const Point<DOMAIN,DIMENSIONS,VALUE_T>& first,
            const Point<DOMAIN,DIMENSIONS,VALUE_T>& second) noexcept:
        first_(first),second_(second){}
        BasicLine(Point<DOMAIN,DIMENSIONS,VALUE_T>&& first,
                Point<DOMAIN,DIMENSIONS,VALUE_T>&& second) noexcept:
        first_(std::move(first)),second_(std::move(second)){}
        BasicLine(const BasicLine& other) = default;
        BasicLine(BasicLine&& other) noexcept = default;
        BasicLine& operator=(const BasicLine& other) = default;
        BasicLine& operator=(BasicLine&& other) noexcept = default;
        bool operator==(const BasicLine&) = delete;
        const Point<DOMAIN,DIMENSIONS,VALUE_T>& first() const noexcept{
            return first_;
        }
        const Point<DOMAIN,DIMENSIONS,VALUE_T>& second() const noexcept{
            return second_;
        }
        Point<DOMAIN,DIMENSIONS,VALUE_T>& first() noexcept{
            return first_;
        }
        Point<DOMAIN,DIMENSIONS,VALUE_T>& second() noexcept{
            return second_;
        }
        bool is_vertical() const noexcept{
            double k_ = k();
            return std::isinf(k_);
        }
        bool is_horizontal() const noexcept{
            return std::abs(static_cast<long double>(second_.template get<1>()) - 
                first_.template get<1>()) < 
                    std::numeric_limits<double>::epsilon();
        }

        static bool straight_above_the_point(
                const BasicLine& line,
                long double X,
                long double Y) noexcept
        {
            long double k = line.k();
            if(std::isinf(k))
                return false;
            double X0 = line.first().template get<1>() - k*exec<Get,0>(line.first());
            return Y<k*X+X0;
        }
        static bool straight_under_the_point(
                const BasicLine& line,
                long double X,
                long double Y) noexcept
        {
            long double k = line.k();
            if(std::isinf(k))
                return false;
            long double X0 = line.first().template get<1>() - k*exec<Get,0>(line.first());
            return Y>k*X+X0;
        }

        static bool point_on_straight(
                const BasicLine& line,
                long double X,
                long double Y) noexcept
        {
            long double k = line.k();
            if(std::isinf(k))
                return false;
            long double X0 = line.first().template get<1>() - k*exec<Get,0>(line.first());
            return std::abs(Y-k*X+X0)<std::numeric_limits<double>::epsilon();
        }        
        bool intersects(const BasicLine& other) const noexcept{
            return exec<Intersects,2>(*this,other);
        }
        std::vector<std::pair<BasicLine,BasicLine>> cut(
                const BasicLine& other
                ) noexcept
        {
            return exec<Cut,DIMENSIONS>(*this,other);
        }
        std::vector<BasicLine> clip(
                const BasicLine& other,
                bool left_forward
                ) noexcept
        {
            return exec<Clip,DIMENSIONS>(*this,other,left_forward);
        }
    };

    template<std::size_t DIM1, std::size_t DIM2,typename VALUE1_T,typename VALUE2_T,typename DOMAIN>
    bool equivalent(const BasicLine<DIM1,DOMAIN,VALUE1_T>& first,
                    const BasicLine<DIM2,DOMAIN,VALUE2_T>& second){
        using value_result_t = std::common_type_t<VALUE1_T,VALUE2_T>;
        using max_prec_t = std::common_type_t<value_result_t,long double>;
        if constexpr(DIM1!=DIM2){
            if(!exec<Coplanar>(first,second))
                return false;
            else {
                if constexpr(DIM1<DIM2)
                    return equivalent(first,BasicLine<DIM1,DOMAIN,VALUE2_T>(second));
                else return equivalent(BasicLine<DIM2,DOMAIN,VALUE1_T>(first),second);
            }
        }
        else{
            if(&first!=&second){
                auto p11 = linalgebra::as_vector(first.first().data());
                auto p12 = linalgebra::as_vector(first.second().data());
                auto p21 = linalgebra::as_vector(second.first().data());
                auto p22 = linalgebra::as_vector(second.second().data());
                auto sub1 = linalgebra::Sub()(p11,p21);
                auto sub2 = linalgebra::Sub()(p12,p22);
                for(uint64_t i = 1; i<=sub1.ranks()[0];++i){
                    if(sub1[i]>std::numeric_limits<value_result_t>::epsilon() ||
                        sub2[i]>std::numeric_limits<value_result_t>::epsilon())
                        return false;
                }
                return true;
            }
            else return true;
        }
    }

    template<std::size_t DIM1,std::size_t DIM2,
        typename VALUE1_T,typename VALUE2_T,typename DOMAIN>
    std::vector<Intersection<DOMAIN,osterlib::Max<DIM1,DIM2>::value>> intersections(
        const BasicLine<DIM1,DOMAIN,VALUE1_T>& first,
        const BasicLine<DIM2,DOMAIN,VALUE2_T>& second) noexcept
    {
        if(&first==&second)
            return {};
        using value_result_t = std::common_type_t<VALUE1_T,VALUE2_T>;
        using max_prec_t = std::common_type_t<value_result_t,long double>;
        max_prec_t X11,X12,X21,X22,Y11,Y12,Y21,Y22;
        X11 = exec<Get,0>(first.first());
        X12 = exec<Get,0>(first.second());
        Y11 = exec<Get,1>(first.first());
        Y12 = exec<Get,1>(first.second());
        X21 = exec<Get,0>(second.first());
        X22 = exec<Get,0>(second.second());
        Y21 = exec<Get,1>(second.first());
        Y22 = exec<Get,1>(second.second());
        max_prec_t scale = std::max(std::abs(X12 - X11), std::abs(Y12 - Y11))
            * std::max(std::abs(X22 - X21), std::abs(Y22 - Y21));
        max_prec_t denominator = (Y22 - Y21) * (X12 - X11) - (X22 - X21) * (Y12 - Y11);
        if (scale == 0.0 || std::abs(denominator) < 1e-12 * scale)
            return {};
        max_prec_t u_a = ((X22 - X21) * (Y11 - Y21) - (Y22 - Y21) * (X11 - X21)) / denominator;
        return {Intersection<Euclid,2>(Point<Euclid,2>({X11+u_a*(X12-X11),Y11+u_a*(Y12 - Y11)}),0,0)};
    }

    template<uint64_t DIMENSIONS,typename DOMAIN,typename VALUE_T = long double>
    VALUE_T length(const BasicLine<DIMENSIONS,DOMAIN,VALUE_T>& line){
        exec<Distance,DIMENSIONS>(line.first(),line.second());
    }


    template<typename VALUE1_T,typename VALUE2_T,typename DOMAIN>
    std::vector<BasicLine<
            2,
            std::common_type_t<VALUE1_T,VALUE2_T>>> cut(
        const BasicLine<2,DOMAIN,VALUE1_T>& cutted,
        const BasicLine<2,DOMAIN,VALUE2_T>& cutting,
        bool left_forward)
    {
        using value_result_t = std::common_type_t<VALUE1_T,VALUE2_T>;
        using max_prec_t = std::common_type_t<value_result_t,long double>;
        auto point = exec<Intersections,2>(cutted,cutting);
        if(point.empty())
            return {cutted};
        Point<DOMAIN,2,max_prec_t> intersection_point
            ({point.front().point().template get<0>(),
                point.front().point().template get<1>()});
        if(!geometry::on_segment(cutted.first(),cutted.second(),intersection_point))
            return {cutted};
        long double side = cross(cutting.first(), cutting.second(), cutted.first());
        if(left_forward){
            if(side>0)
                return {BasicLine(intersection_point,cutted.first())};
            else
                return {BasicLine(cutted.second(),intersection_point)};
        }
        else{
            if(side>0)
                return {BasicLine(cutted.second(),intersection_point)};
            else
                return {BasicLine(intersection_point,cutted.first())};
        }
    }

    template<typename VALUE1_T,typename VALUE2_T,typename DOMAIN>
    bool intersects(const BasicLine<2,DOMAIN,VALUE1_T>& l1, const BasicLine<2,DOMAIN,VALUE2_T>& l2) noexcept{
        long double d1 = cross(l1.first(), l1.second(), l2.first());
        long double d2 = cross(l1.first(), l1.second(), l2.second());
        long double d3 = cross(l2.first(), l2.second(), l1.first());
        long double d4 = cross(l2.first(), l2.second(), l1.second());
        if (((d1 > 0 && d2 < 0) || (d1 < 0 && d2 > 0)) &&
            ((d3 > 0 && d4 < 0) || (d3 < 0 && d4 > 0)))
            return true;
        if (d1 == 0 && on_segment(l1.first(), l1.second(), l2.first())) return true;
        if (d2 == 0 && on_segment(l1.first(), l1.second(), l2.second())) return true;
        if (d3 == 0 && on_segment(l2.first(), l2.second(), l1.first())) return true;
        if (d4 == 0 && on_segment(l2.first(), l2.second(), l1.second())) return true;
        return false;
    }
}

#include "OsterLib/linalgebra/Strategy.h"
namespace geometry{
    template<std::size_t DIM1,std::size_t DIM2,typename VALUE_T1,typename VALUE_T2,typename DOMAIN>
    bool coplanar(const BasicLine<DIM1,DOMAIN,VALUE_T1>& line1,const BasicLine<DIM2,DOMAIN,VALUE_T2>& line2){
        if constexpr(osterlib::Max<DIM1,DIM2>::value<3)
            return true;
        else{
            auto v11 = linalgebra::as_vector<DIM1,VALUE_T1>(line1.first().data());
            auto v12 = linalgebra::as_vector<DIM1,VALUE_T1>(line1.second().data());
            auto v21 = linalgebra::as_vector<DIM2,VALUE_T1>(line2.first().data());
            auto v22 = linalgebra::as_vector<DIM2,VALUE_T1>(line2.second().data());
            auto p12 = linalgebra::OuterProduct()(linalgebra::Sub()(v12,v11),v21);
            auto p21 = linalgebra::OuterProduct()(linalgebra::Sub()(v22,v21),v11);
            return linalgebra::InnerProduct()(p12,p21)==0;
        }
    }

    template<uint64_t D,typename DOMAIN,typename VALUE_T=long double>
    using Line = BasicLine<D,DOMAIN,VALUE_T>;
}