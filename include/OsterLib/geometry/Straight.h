#pragma once
#include <cstdint>
#include "OsterLib/geometry/BasicGeometry.h"
#include "OsterLib/linalgebra/LinearObject.h"
#include "OsterLib/geometry/Point.h"

namespace geometry{
    template<uint64_t DIMENSIONS,typename DOMAIN,typename VALUE_T>
    class BasicStraight:public BasicGeometry<false,DIMENSIONS,DOMAIN>{
        linalgebra::Vector<DIMENSIONS,false,VALUE_T> basis_;
        BasicPoint<DIMENSIONS,DOMAIN,VALUE_T> origin_;
        public:
        BasicStraight() = default;
        BasicStraight(const BasicStraight& other):
            basis_(other.basis_){}
        BasicStraight(BasicStraight&& other):
            basis_(std::move(other.basis_)){}
        BasicStraight& operator=(const BasicStraight& other){
            if(&other!=this){
                basis_ = other.basis_;
            }
            return *this;
        }
        BasicStraight& operator=(BasicStraight&& other) noexcept{
            if(&other!=this){
                basis_=std::move(other.basis_);

            }
            return *this;
        }
        const linalgebra::Vector<DIMENSIONS,false,VALUE_T>& basis() const noexcept{
            return basis_;
        }
        linalgebra::Vector<DIMENSIONS,false,VALUE_T>& basis() noexcept{
            return basis_;
        }
        void basis(const linalgebra::Vector<DIMENSIONS,false,VALUE_T>& basis) const noexcept{
            basis_ = basis;
        }
        void basis(linalgebra::Vector<DIMENSIONS,false,VALUE_T>&& basis) noexcept{
            basis_ = std::move(basis);
        }
        const BasicPoint<DIMENSIONS,DOMAIN,VALUE_T>& origin() const noexcept{
            return origin_;
        }
        BasicPoint<DIMENSIONS,DOMAIN,VALUE_T>& origin() noexcept{
            return origin_;
        }
        void origin(
            const BasicPoint<DIMENSIONS,DOMAIN,VALUE_T>& origin) noexcept{
            origin_ = origin;
        }
        void origin(
            BasicPoint<DIMENSIONS,DOMAIN,VALUE_T>&& origin) noexcept{
            origin_ = std::move(origin);
        }
        bool is_valid() const noexcept{
            for(uint64_t i = 1;i<=basis_.ranks()[0];++i){
                if(std::abs(basis_[i])<std::numeric_limits<VALUE_T>::epsilon())
                    return false;
            }
            return true;
        }
    };
}