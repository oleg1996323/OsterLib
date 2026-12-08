#pragma once
#include "OsterLib/linalgebra/BaseLinearObject.h"
#include "OsterLib/linalgebra/RankDissolve.h"
#include "OsterLib/traits.h"
#include <iostream>
#include "OsterLib/linalgebra/output.h"
#include "OsterLib/linalgebra/LinearSubObject.h"

namespace linalgebra{
    template<bool VIEW,typename VALUE_T,std::size_t... RANKS>
    class LinearObject:public BaseLinearObject<VIEW,VALUE_T,RANKS...>{
        static_assert(((RANKS > 0) && ...), "dimensions must be positive");
        protected:
        using base = BaseLinearObject<VIEW,VALUE_T,RANKS...>;
        std::conditional_t<VIEW,
            VALUE_T*,
            std::array<VALUE_T, base::total_>> data_{};
        template<std::size_t D,typename VT>
        friend Vector<D,true,VT>
            as_vector(std::array<VT,D>& data);
        template<std::size_t D,typename VT>
        friend Vector<D,true,VT> 
            as_vector(const std::array<VT,D>& data);
        private:
        template<std::size_t... IDS>
        static consteval std::size_t compute_offset(std::integer_sequence<std::size_t,IDS...>) noexcept {
            constexpr std::array<std::size_t, sizeof...(IDS)> ids{(IDS-1)...};
            std::size_t idx = 0;
            for (std::size_t k = 0; k < base::order_; ++k) {
                const std::size_t v = (k < sizeof...(IDS)) ? ids[k] : 0;
                idx = idx * base::ranks_[k] + v;
            }
            return idx;
        }
        static std::size_t dynamic_compute_offset(std::size_t id) noexcept {
            return base::ranks_[0] * id;
        }
        //for tests
        public:
        template<std::size_t... IDS>
        static constexpr bool bounds_ok() noexcept {
            constexpr std::array<std::size_t, sizeof...(IDS)> ids{(IDS-1)...};
            const std::size_t n = (sizeof...(IDS) < base::order_ ? sizeof...(IDS) : base::order_);
            for (std::size_t k = 0; k < n; ++k)
                if (ids[k] >= base::ranks_[k]) return false;
            return true;
        }
        template<bool, typename, std::size_t...> friend class LinearObject;
        template<typename S, std::size_t...> friend class LinearSubObject;
        public:
        static constexpr const std::array<std::size_t, base::order_>& ranks() noexcept{
            return base::ranks_;
        }
        static constexpr std::size_t total() noexcept{
            return base::total_;
        }
        using element_type = VALUE_T;

        VALUE_T* data() noexcept{
            if constexpr(VIEW)
                return data_;
            else return data_.data();
        }

        const VALUE_T* data() const noexcept{
            if constexpr(VIEW)
                return data_;
            else return data_.data();
        }

        template<bool V = VIEW, std::enable_if_t<!V, int> = 0>
        auto& array() noexcept
        {
            return data_;
        }

        template<bool V = VIEW, std::enable_if_t<!V, int> = 0>
        auto& array() const noexcept
        {
            return data_;
        }
        constexpr LinearObject(){
            if constexpr(VIEW)
                data_ = nullptr;
        }
        template<bool V = VIEW,std::enable_if_t<!V,int> = 0>
        constexpr LinearObject(const LinearObject<false,VALUE_T,RANKS...>& other){
            std::copy_n(other.data(), base::total_, data_.begin());
        }
        template<bool V = VIEW,std::enable_if_t<V,int> = 0>
        constexpr LinearObject(LinearObject<false,VALUE_T,RANKS...>& other){
            data_ = other.data();
        }
        template<bool V = VIEW,bool C = std::is_const_v<VALUE_T>, std::enable_if_t<V&&C,int> = 0>
        constexpr LinearObject(const LinearObject<false,
                std::remove_const_t<VALUE_T>,RANKS...>& other){
            data_ = other.data();
        }
        template<bool V = VIEW,std::enable_if_t<V,int> = 0>
        constexpr LinearObject(const LinearObject<true,VALUE_T,RANKS...>& other){
            data_ = other.data_;
        }
        template<bool V = VIEW,bool C = std::is_const_v<VALUE_T>, std::enable_if_t<V&&C,int> = 0>
        constexpr LinearObject(const LinearObject<true,std::remove_const_t<VALUE_T>,RANKS...>& other){
            data_ = other.data_;
        }
        template<std::size_t N = sizeof...(RANKS), std::enable_if_t<N == 0 && !VIEW, int> = 0>
        constexpr explicit LinearObject(VALUE_T val) : data_{val} {}
        template<bool B = VIEW,std::enable_if_t<!B, int> = 0>
        constexpr LinearObject(LinearObject<false,VALUE_T,RANKS...>&& other):
            data_(other.data_){}
        LinearObject<true,VALUE_T,RANKS...> take_view() noexcept{
            return LinearObject<true,VALUE_T,RANKS...>(*this);
        }
        LinearObject<true,const VALUE_T,RANKS...> take_view() const noexcept{
            return LinearObject<true,const VALUE_T,RANKS...>(*this);
        }
        constexpr LinearObject<false,VALUE_T>& operator=(VALUE_T val){
            data_[0] = val;
            return *this;
        }
        template<bool OTHER_VIEW, std::enable_if_t<VIEW == OTHER_VIEW, int> = 0>
        constexpr LinearObject& operator=(LinearObject<OTHER_VIEW, VALUE_T, RANKS...>&& other) {
            if (this != &other) {
                if constexpr (!VIEW) 
                    data_ = std::move(other.data_);
                else data_ = other.data_;
            }
            return *this;
        }
        template<bool OTHER_VIEW>
        constexpr LinearObject& operator=(const LinearObject<OTHER_VIEW,VALUE_T,RANKS...>& other){
            if(this!=&other){
                if constexpr(VIEW)
                    if constexpr(OTHER_VIEW)
                        data_ = other.data_;
                    else data_ = other.data_;
                else{
                    if constexpr(OTHER_VIEW){
                        if(other.data_!=data_.data())
                            std::copy_n(other.data_,base::total_,data_.data());
                    }
                    else std::copy_n(other.data_.begin(),base::total_,data_.begin());
                }
            }
            return *this;
        }
        template<bool OTHER_VIEW>
        constexpr LinearObject& operator=(LinearObject<OTHER_VIEW,VALUE_T,RANKS...>& other){
            if(this!=&other){
                if constexpr(VIEW){
                    if constexpr(!OTHER_VIEW)
                        data_ = other.data_.data();
                    else data_ = other.data_;
                }
                else{
                    if constexpr(OTHER_VIEW){
                        if(other.data_!=data_.data())
                            std::copy_n(other.data_,base::total_,data_.data());
                    }
                    else std::copy_n(other.data_.begin(),base::total_,data_.begin());
                }
            }
            return *this;
        }
        template<bool OTHER_VIEW>
        constexpr bool operator==(const LinearObject<OTHER_VIEW,VALUE_T,RANKS...>& other) const noexcept{
            if constexpr (VIEW){
                for(std::size_t i = 0;i<base::total_;++i){
                    if constexpr(OTHER_VIEW){
                        if(*(data_+i)!=*(other.data_+i))
                            return false;
                    }
                    else{
                        if(*(data_+i)!=other.data_[i])
                            return false;
                    }
                }
                return true;
            }
            else{
                if constexpr(OTHER_VIEW){
                    for(std::size_t i = 0;i<base::total_;++i)
                        if(data_[i]!=*(other.data_+i))
                            return false;
                    return true;
                }
                else return data_ == other.data_;
            }
        }
        static constexpr std::size_t order() noexcept{
            return base::order_;
        }
        template<std::size_t... EXCLUDE>
        constexpr LinearSubObject<LinearObject<true, const VALUE_T, RANKS...>,
            EXCLUDE...> subobject() const{
            return LinearSubObject<LinearObject<true, const VALUE_T, RANKS...>,
                EXCLUDE...>(take_view());
        }
        template<std::size_t... EXCLUDE>
        constexpr LinearSubObject<LinearObject<true, const VALUE_T, RANKS...>,
            EXCLUDE...> subobject(){
            return LinearSubObject<LinearObject<true, const VALUE_T, RANKS...>,
                EXCLUDE...>(take_view());
        }
        template<std::size_t... IDS>
        constexpr decltype(auto) element() const noexcept{
            static_assert(sizeof...(IDS)<=base::order_,
                "too many indices");
            static_assert(bounds_ok<IDS...>(),
                "index out of bounds");
            if constexpr(sizeof...(IDS)==base::order_){
                if constexpr (!VIEW)
                    return data_[compute_offset(std::integer_sequence<std::size_t,IDS...>())];
                else return *(data_+compute_offset(std::integer_sequence<std::size_t,IDS...>()));
            }
            else{
                using Result = typename 
                    DropRanks<LinearObject<true,const VALUE_T,RANKS...>,sizeof...(IDS)>::type;
                Result result;
                if constexpr (VIEW){
                    result.data_ = data_+compute_offset(std::integer_sequence<std::size_t,IDS...>());
                    return result;
                }
                else {
                    result.data_ = data_.data()+compute_offset(std::integer_sequence<std::size_t,IDS...>());
                    return result;
                }
            }
        }
        template<std::size_t... IDS>
        constexpr decltype(auto) element() noexcept{
           static_assert(sizeof...(IDS)<=base::order_,
                "too many indices");
            static_assert(bounds_ok<IDS...>(),
                "index out of bounds");
            if constexpr(sizeof...(IDS)==base::order_){
                if constexpr (!VIEW)
                    return data_[compute_offset(std::integer_sequence<std::size_t,IDS...>())];
                else return *(data_+compute_offset(std::integer_sequence<std::size_t,IDS...>()));
            }
            else{
                using Result = typename
                    DropRanks<LinearObject<true,VALUE_T,RANKS...>,sizeof...(IDS)>::type;
                Result result;
                if constexpr (VIEW){
                    result.data_ = data_+compute_offset(std::integer_sequence<std::size_t,IDS...>());
                    return result;
                }
                else {
                    result.data_ = data_.data()+compute_offset(std::integer_sequence<std::size_t,IDS...>());
                    return result;
                }
            }
        }
        auto element(std::size_t id) const{
            static_assert(base::order_>0);
            typename DropRanks<LinearObject<true,const VALUE_T,RANKS...>,1>::type result;
            result.data_ = data_+dynamic_compute_offset(id);
            if constexpr (VIEW)
                result.data_ = data_ + dynamic_compute_offset(id);
            else
                result.data_ = data_.data() + dynamic_compute_offset(id);
            return result;
        }
        auto element(std::size_t id){
            static_assert(base::order_>0);
            typename DropRanks<LinearObject<true,VALUE_T, RANKS...>,1>::type result;
            if constexpr (VIEW)
                result.data_ = data_ + dynamic_compute_offset(id);
            else
                result.data_ = data_.data() + dynamic_compute_offset(id);
            return result;
        }
    };

    template<std::size_t DIM,typename VALUE_T>
    Vector<DIM,true,VALUE_T> as_vector(std::array<VALUE_T,DIM>& data){
        return Vector<DIM,true,VALUE_T>().data_ = data.data();
    }

    template<std::size_t DIM,typename VALUE_T>
    Vector<DIM,true,VALUE_T> as_vector(VALUE_T* data){
        return Vector<DIM,true,VALUE_T>().data_ = data;
    }
}