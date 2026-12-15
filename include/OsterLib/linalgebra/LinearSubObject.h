#pragma once
#include "OsterLib/linalgebra/definitions.h"
#include "OsterLib/linalgebra/RankDissolve.h"
#include "OsterLib/traits.h"
#include "OsterLib/linalgebra/output.h"
#include <iostream>
#include "OsterLib/linalgebra/error.h"
#include <cassert>

namespace linalgebra{
    template<std::size_t PREC_POS,std::size_t... I>
    struct StaticIteratorImpl;

    template<std::size_t PREC_POS,std::size_t First,std::size_t... I>
    struct StaticIteratorImpl<PREC_POS,First,I...>{
        static constexpr std::size_t pos = sizeof...(I)-PREC_POS;
        static constexpr std::size_t value = First;
    };

    template<typename SOURCE_TYPE,std::size_t... EXCLUDE_SOURCE_IDS>
    class LinearSubObject:
        public FromIntegerSequence::BaseLinearObject<true,typename SOURCE_TYPE::value_t,
            typename ResolveRanks<SOURCE_TYPE,EXCLUDE_SOURCE_IDS...>::ranks>
        {
        static_assert(isLinearObject<SOURCE_TYPE>::value || isLinearSubObject<SOURCE_TYPE>::value,
            "Source must be LinearObject or LinearSubObject");
        static_assert(sizeof...(EXCLUDE_SOURCE_IDS)<=SOURCE_TYPE::isequence_ranks::size(),"Cannot exclude more than has ranks");
        //static_assert(osterlib::Product<typename SOURCE_TYPE::isequence_ranks>::value==(RANKS+...+0)+sizeof...(EXCLUDE_SOURCE_IDS));
        public:
        using source_type = SOURCE_TYPE;
        using base = FromIntegerSequence::BaseLinearObject<true,typename SOURCE_TYPE::value_t,
            typename ResolveRanks<SOURCE_TYPE,EXCLUDE_SOURCE_IDS...>::ranks>;
        using isequence_excluded_idx = std::integer_sequence<std::size_t,EXCLUDE_SOURCE_IDS...>;
        using data_t = std::conditional_t<isLinearObject<source_type>::value,
            FromIntegerSequence::LinearObject<true,typename source_type::value_t,typename source_type::isequence_ranks>,
            source_type>;
        protected:
        data_t data_;
        private:
        template<typename S, std::size_t...> friend class LinearSubObject;
        template<bool, typename, std::size_t...> friend class LinearObject;
        template<std::size_t... IDS>
        //@todo return consteval
        static std::size_t compute_offset(std::integer_sequence<std::size_t,IDS...>) noexcept {
            constexpr std::array<std::size_t, sizeof...(IDS)> ids{(IDS - 1)...};
            constexpr std::array<std::size_t, isequence_excluded_idx::size()> excl{EXCLUDE_SOURCE_IDS...};
            constexpr auto parent_ids = [&]<std::size_t... Idx>(std::index_sequence<Idx...>) {
                return std::array<std::size_t, sizeof...(IDS)>{
                    ((Idx < excl.size() && excl[Idx]>0 && ids[Idx] >= excl[Idx] - 1) ? ids[Idx] + 1 : ids[Idx])...
                };
            }(std::make_index_sequence<sizeof...(IDS)>());
            return [&parent_ids]<std::size_t... PAR>(std::index_sequence<PAR...>){
                return SOURCE_TYPE::template compute_offset(
                    std::integer_sequence<std::size_t, (parent_ids[PAR] + 1)...>());
            }(std::make_index_sequence<sizeof...(IDS)>());
        }
        static std::size_t dynamic_compute_offset(std::size_t id) noexcept {
            constexpr std::array<std::size_t,sizeof...(EXCLUDE_SOURCE_IDS)> exclude{EXCLUDE_SOURCE_IDS...};
            if(exclude[0]>0 && id>=exclude[0]-1)
                return source_type::dynamic_compute_offset(id+1);
            else return source_type::dynamic_compute_offset(id);
        }
        public:
        template<std::size_t... IDS>
        static constexpr bool bounds_ok() noexcept {
            constexpr std::array<std::size_t, sizeof...(IDS)> ids{(IDS-1)...};
            const std::size_t n = (sizeof...(IDS) < base::order_ ? sizeof...(IDS) : base::order_);
            for (std::size_t k = 0; k < n; ++k)
                if (ids[k] >= base::ranks_[k]) return false;
            return true;
        }
        public:
        static constexpr const std::array<std::size_t, base::order_>& ranks() noexcept{
            return base::ranks_;
        }
        static constexpr std::size_t total() noexcept{
            return base::total_;
        }
        data_t source() noexcept{
            return data_;
        }
        data_t source() const noexcept{
            return data_;
        }
        constexpr typename base::value_t* data() noexcept {
            return data_.data();
        }
        constexpr const typename base::value_t* data() const noexcept {
            return data_.data();
        }
        template<std::size_t... EXCLUDED>
        constexpr LinearSubObject(const SOURCE_TYPE& other):data_(other){}
        template<std::size_t... EXCLUDED>
        constexpr LinearSubObject(SOURCE_TYPE& other):data_(other){}
                
        static constexpr std::size_t order() noexcept{
            return base::order_;
        }
        template<std::size_t... EXCLUDE>
        constexpr LinearSubObject<LinearSubObject,
            EXCLUDE...> subobject() const{
            return LinearSubObject<LinearSubObject,
                EXCLUDE...>(*this);
        }
        template<std::size_t... EXCLUDE>
        constexpr LinearSubObject<LinearSubObject,
                EXCLUDE...> subobject(){
            return LinearSubObject<LinearSubObject,
                EXCLUDE...>(*this);
        }

        constexpr
        FromIntegerSequence::LinearObject<false,
            std::remove_const_t<typename base::value_t>,
            typename base::isequence_ranks>
        to_object() const noexcept{
            using result_t = FromIntegerSequence::LinearObject<false,
            std::remove_const_t<typename base::value_t>,
            typename base::isequence_ranks>;
            result_t result;
            __detail__::deep_copy(result, *this);
            return result;
        }
        template<std::size_t... IDS>
        constexpr decltype(auto) element() const noexcept{
            static_assert(sizeof...(IDS) <= base::order_, "too many indices");
            static_assert(bounds_ok<IDS...>(), "index out of bounds");
            if constexpr (sizeof...(IDS) == base::order_){
                return *(data() + compute_offset(std::integer_sequence<std::size_t, IDS...>()));
            } else {
                using View_t = FromIntegerSequence::LinearObject<true,
                    std::add_const_t<typename SOURCE_TYPE::value_t>,
                    typename __detail__::FromIntegerSequence::DropFirst<
                        sizeof...(IDS), typename SOURCE_TYPE::isequence_ranks>::sequence>;
                using NewExcl = typename __detail__::FromIntegerSequence::DropFirst<
                    sizeof...(IDS), isequence_excluded_idx>::sequence;
                using Result = FromIntegerSequence::LinearSubObject<View_t, NewExcl>;
                View_t arg;
                arg.data_ = data() + compute_offset(std::integer_sequence<std::size_t, IDS...>());
                return Result(arg);
            }
        }
        template<std::size_t... IDS>
        constexpr decltype(auto) element() noexcept{
            static_assert(sizeof...(IDS) <= base::order_, "too many indices");
            static_assert(bounds_ok<IDS...>(), "index out of bounds");
            if constexpr (sizeof...(IDS) == base::order_){
                return *(data() + compute_offset(std::integer_sequence<std::size_t, IDS...>()));
            } else {
                using View_t = FromIntegerSequence::LinearObject<true,
                    std::add_const_t<typename SOURCE_TYPE::value_t>,
                    typename __detail__::FromIntegerSequence::DropFirst<
                        sizeof...(IDS), typename SOURCE_TYPE::isequence_ranks>::sequence>;
                using NewExcl = typename __detail__::FromIntegerSequence::DropFirst<
                    sizeof...(IDS), isequence_excluded_idx>::sequence;
                using Result = FromIntegerSequence::LinearSubObject<View_t, NewExcl>;
                View_t arg;
                arg.data_ = data() + compute_offset(std::integer_sequence<std::size_t, IDS...>());
                return Result(arg);
            }
        }
        decltype(auto) element(std::size_t id) const{
            return (*this)[id];
        }
        decltype(auto) element(std::size_t id){
            return (*this)[id];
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
            if constexpr(order()>1){
                using View_t = FromIntegerSequence::LinearObject<true,
                    std::add_const_t<typename SOURCE_TYPE::value_t>,
                    typename __detail__::FromIntegerSequence::DropFirst<
                        1, typename SOURCE_TYPE::isequence_ranks>::sequence>;
                using NewExcl = typename __detail__::FromIntegerSequence::DropFirst<
                    1, isequence_excluded_idx>::sequence;
                using Result = FromIntegerSequence::LinearSubObject<View_t, NewExcl>;
                View_t arg;
                arg.data_ = data() + dynamic_compute_offset(id);
                return Result(arg);
            }
            else {
                return *(data() + dynamic_compute_offset(id));
            }
        }

        decltype(auto) operator[](std::size_t id){
            using const_result_t = decltype(std::declval<const LinearSubObject>()[id]);
            if constexpr(isLinearSubObject<const_result_t>::value){
                using View_t = FromIntegerSequence::LinearObject<true,
                    typename SOURCE_TYPE::value_t,
                    typename __detail__::FromIntegerSequence::DropFirst<
                        1, typename SOURCE_TYPE::isequence_ranks>::sequence>;
                using NewExcl = typename __detail__::FromIntegerSequence::DropFirst<
                    1, isequence_excluded_idx>::sequence;
                using Result = FromIntegerSequence::LinearSubObject<View_t, NewExcl>;
                View_t arg;
                id-=1;
                arg.data_ = data() + dynamic_compute_offset(id);
                return Result(arg);
            }
            else{
                static_assert(!isLinearSubObject<const_result_t>::value);
                return const_cast<typename base::value_t&>(static_cast<const LinearSubObject&>(*this)[id]);
            }
        }
    };

    template<typename SOURCE_TYPE,std::size_t... EXCLUDED>
    LinearSubObject(const SOURCE_TYPE& other)->
        LinearSubObject<SOURCE_TYPE,EXCLUDED...>;
    template<typename SOURCE_TYPE,std::size_t... EXCLUDED>
    LinearSubObject(SOURCE_TYPE& other)->
        LinearSubObject<SOURCE_TYPE,EXCLUDED...>;
}