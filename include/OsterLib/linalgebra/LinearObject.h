#pragma once
#include "OsterLib/linalgebra/BaseLinearObject.h"
#include "OsterLib/linalgebra/RankDissolve.h"
#include "OsterLib/traits.h"
#include <iostream>
#include "OsterLib/linalgebra/output.h"
#include "OsterLib/linalgebra/LinearSubObject.h"
#include "OsterLib/contexted_error.h"
#include "OsterLib/linalgebra/error.h"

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
        static std::size_t compute_offset(std::integer_sequence<std::size_t,IDS...>) noexcept {
            constexpr std::array<std::size_t, sizeof...(IDS)> ids{(IDS-1)...};
            std::size_t idx = 0;
            for (std::size_t k = 0; k < base::order_; ++k) {
                const std::size_t v = (k < sizeof...(IDS)) ? ids[k] : 0;
                idx = idx * base::ranks_[k] + v;
            }
            return idx;
        }
        static std::size_t dynamic_compute_offset(std::size_t id) noexcept {
            std::size_t stride = 1;
            for(std::size_t k = 1; k < base::order_; ++k)
                stride *= base::ranks_[k];
            return stride * id;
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
        template<std::size_t ORDER = base::order_,std::enable_if_t<ORDER==0,int> = 0>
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
            if((void*)this!=(void*)&other){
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
        template<typename OBJECT,std::enable_if_t<
            isLinearObject<OBJECT>::value || 
            isLinearSubObject<OBJECT>::value,int> = 0>
        constexpr bool operator==(const OBJECT& object) const noexcept{
            using other_t = std::decay_t<decltype(object)>;
            if(object.total()!=total())
                return false;
            if((void*)data()!=(void*)object.data()){
                for(std::size_t i = 1;i<=base::ranks_[0];++i){
                    if(element(i)!=object[i])
                        return false;
                }
            }
            return true;
        }
        template<typename OBJECT,std::enable_if_t<
            isDynamicLinearObject<OBJECT>::value,int> = 0>
        bool operator==(const OBJECT& object) const{
            using namespace osterlib::linalgebra;
            using namespace std::string_literals;
            if(order()!=object.order())
                throw osterlib::ContextedError(errc::incompatible_linear_object_orders,
                    std::to_string(order())+"!="+std::to_string(object.order()));
            for(std::size_t r = 0;r<order();++r)
                if(ranks()[r]!=object.ranks()[r])
                    throw osterlib::ContextedError(errc::incompatible_linear_object_orders,
                    "["s+[](){
                        bool first = true;
                        std::string result;
                        for(std::size_t rank:LinearObject::ranks()){
                            if(first){
                                result+=std::to_string(rank);
                                first = false;
                            }
                            else result+="X"+std::to_string(rank);
                        }
                        return result;
                        }()+"]!=["+[&object](){
                        bool first = true;
                        std::string result;
                        for(std::size_t rank:object.ranks()){
                            if(first){
                                result+=std::to_string(rank);
                                first = false;
                            }
                            else result+="X"+std::to_string(rank);
                        }
                        return result;
                        }());
            if((void*)data()!=(void*)object.data()){
                for(std::size_t i = 0;i<base::total_;++i){
                    if(element(i)!=object[i])
                        return false;
                }
            }
            return true;
        }
        template<typename OBJECT,std::enable_if_t<
            isLinearObject<OBJECT>::value || 
            isLinearSubObject<OBJECT>::value,int> = 0>
        constexpr bool operator!=(const OBJECT& object) const noexcept{
            return !((*this)==object);
        }
        template<typename OBJECT,std::enable_if_t<
            isDynamicLinearObject<OBJECT>::value,int> = 0>
        bool operator!=(const OBJECT& object) const{
            return !((*this)==object);
        }
        constexpr
        LinearObject<false,
            VALUE_T,
            RANKS...>
        to_object() const noexcept{
            using result_t = LinearObject<false,
            VALUE_T,
            RANKS...>;
            result_t result;
            __detail__::deep_copy(result, *this);
            return result;
        }
        template<bool OTHER_VIEW,typename OTHER_VALUE_T>
        LinearObject& assign_values(const LinearObject<OTHER_VIEW,OTHER_VALUE_T,RANKS...>& other)
        {
            if((void*)&other!=(void*)this){
                using val_t = typename base::value_t;
                val_t* d_beg = nullptr;
                if constexpr(VIEW)
                    d_beg = data_;
                else d_beg = data_.data();
                if constexpr(OTHER_VIEW){
                    if(other.data_!=d_beg)
                        std::copy_n(other.data_,base::total_,d_beg);
                }
                else std::copy_n(other.data_.begin(),base::total_,d_beg);
            }
            return *this;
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
        constexpr LinearSubObject<LinearObject<true, VALUE_T, RANKS...>,
            EXCLUDE...> subobject(){
            return LinearSubObject<LinearObject<true, VALUE_T, RANKS...>,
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
            using const_result_t = decltype(std::declval<const LinearObject>().template element<IDS...>());
            if constexpr(isLinearObject<const_result_t>::value){
                using Result = typename
                    DropRanks<LinearObject<true,VALUE_T,RANKS...>,sizeof...(IDS)>::type;
                Result result;
                result.data_ = const_cast<VALUE_T*>(
                    static_cast<const LinearObject&>(*this).template element<IDS...>().data());
                return result;
            }
            else return const_cast<VALUE_T&>(static_cast<const LinearObject&>(*this).template element<IDS...>());
        }

        decltype(auto) operator[](std::size_t id) const{
            static_assert(base::order_>0);
            if(id>ranks()[0]){
                using namespace osterlib::linalgebra;
                using namespace std::string_literals;
                throw osterlib::ContextedError(errc::index_out_of_rank,
                    "passed index: "s+std::to_string(id));
            }
            if(id==0){
                using namespace osterlib::linalgebra;
                using namespace std::string_literals;
                throw osterlib::ContextedError(errc::invalid_element_indexes,
                    "passed index: "s+std::to_string(id)+"Could't be 0.");
            }
            id-=1;
            if constexpr(base::order_>1){
                typename DropRanks<LinearObject<true,const VALUE_T, RANKS...>,1>::type result;
                if constexpr (VIEW)
                    result.data_ = data_ + dynamic_compute_offset(id);
                else
                    result.data_ = data_.data() + dynamic_compute_offset(id);
                return result;
            }
            else {
                if constexpr (VIEW)
                    return *(data_ + id);
                else return *(data_.data() + id);
            }
        }

        decltype(auto) operator[](std::size_t id){
            using const_result_t = decltype(std::declval<const LinearObject>().operator[](id));
            if constexpr(isLinearObject<const_result_t>::value){
                typename DropRanks<LinearObject<true,VALUE_T, RANKS...>,1>::type result;
                result.data_ = const_cast<VALUE_T*>(static_cast<const LinearObject&>(*this)[id].data());
                return result;
            }
            else return const_cast<VALUE_T&>(static_cast<const LinearObject&>(*this)[id]);
        }

        void swap(LinearObject& other) noexcept{
            static_assert(base::order_>0, "swap is not defined for scalars");
            if(this!=&other){
                if constexpr(order()>1)
                    for(std::size_t i=1;i<=ranks()[0];++i)
                        (*this)[i].swap(other[i]);
                else if constexpr(VIEW){
                    for(std::size_t i=1;i<=total();++i)
                        std::swap((*this)[i], other[i]);
                }
                else{
                    std::swap(data_, other.data_);
                }
            }
        }

        template<bool V = VIEW,std::enable_if_t<V==true,int> = 0>
        void swap_views(LinearObject other) noexcept{
            static_assert(VIEW);
            static_assert(base::order_>0, "swap is not defined for scalars");
            if(this!=&other){
                for(std::size_t i=1;i<=total();++i)
                    std::swap((*this)[i], other[i]);
            }
        }

        decltype(auto) element(std::size_t id){
            return (*this)[id];
        }

        decltype(auto) element(std::size_t id) const{
            return (*this)[id];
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

#include <vector>
#include <limits>
#include <string>
#include <initializer_list>
#include <OsterLib/linalgebra/error.h>

namespace linalgebra{
    namespace dynamic{
        template<typename VALUE_T>
        class LinearObject{
            std::vector<VALUE_T> data_;
            std::vector<std::size_t> ranks_;

            public:
            LinearObject() = default;
            LinearObject(osterlib::ContextedError& err,
                std::initializer_list<std::size_t> ranks)
            {
                resize(err,ranks);
            }

            std::size_t total() const noexcept{
                return data_.size();
            }

            const std::vector<std::size_t>& ranks() const noexcept{
                return ranks_;
            }
            std::size_t order() const noexcept{
                return ranks_.size();
            }
            const VALUE_T* data() const noexcept{
                return data_.data();
            }
            VALUE_T* data() noexcept{
                return data_.data();
            }

            const VALUE_T& element(std::initializer_list<std::size_t> ids) const{
                using namespace osterlib::linalgebra;
                using namespace std::string_literals;
                if(ids.size()!=ranks_.size()){
                    osterlib::ContextedError err(
                        errc::invalid_element_indexes,
                        "passed: ["s+[&ids](){
                        bool first = true;
                        std::string result;
                        for(std::size_t id:ids){
                            if(first){
                                result+=std::to_string(id);
                                first = false;
                            }
                            else result+=", "+std::to_string(id);
                        }
                        return result;
                        }()+"]");
                    throw err;
                }
                std::size_t offset = 0;
                for (std::size_t k = 0; k < ranks_.size(); ++k) {
                    const std::size_t v = *(ids.begin()+k);
                    if(v == 0 || v > ranks_[k]){
                        osterlib::ContextedError err(
                        errc::invalid_element_indexes,
                        "index "s + std::to_string(k) + " = "s + std::to_string(v) +
                        " out of range 1.."s + std::to_string(ranks_[k]));
                        throw err;
                    }
                    offset = offset * ranks_[k] + (v-1);
                }
                return data_[offset];
            }
            VALUE_T& element(std::initializer_list<std::size_t> ids){
                return const_cast<VALUE_T &>(static_cast<const LinearObject &>(*this).element(ids));
            }
            
            void resize(osterlib::ContextedError& err,std::initializer_list<std::size_t> ranks){
                using namespace std::string_literals;
                if(ranks.size()==0){
                    try{
                        data_.resize(1);
                    }
                    catch(const std::exception& data_alloc_err){
                        err.error(osterlib::linalgebra::errc::allocation_failed,
                        data_alloc_err.what());
                        return;
                    }
                    data_[0]={};//scalar
                    ranks_.clear();
                    err.clear();
                    return;
                }
                std::size_t prod = 1;
                for(std::size_t rank:ranks){
                    if(rank==0){
                        err.error(osterlib::linalgebra::errc::invalid_rank,"passed "s+std::to_string(rank));
                        return;
                    }
                    else {
                        if((std::numeric_limits<std::size_t>::max()/rank)<prod){
                            err.error(osterlib::linalgebra::errc::numeric_limit_overflow,
                                "current elements number: "s+std::to_string(prod)+
                                ". Passed "s+std::to_string(rank));
                            return;
                        }
                        else prod*=rank;
                    }
                }
                try{
                    std::vector<VALUE_T> new_data(prod);
                    data_.swap(new_data);
                    std::vector<std::size_t> new_ranks(ranks.begin(),ranks.end());
                    ranks_.swap(new_ranks);
                    err.clear();
                    return;
                }
                catch(const std::exception& data_alloc_err){
                    err.error(osterlib::linalgebra::errc::allocation_failed,
                        data_alloc_err.what());
                    return;
                }
            }
        };
    }
}