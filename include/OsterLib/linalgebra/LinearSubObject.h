#pragma once
#include "OsterLib/linalgebra/definitions.h"
#include "OsterLib/linalgebra/RankDissolve.h"
#include "OsterLib/traits.h"
#include "OsterLib/linalgebra/output.h"
#include <iostream>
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
        static consteval std::size_t compute_offset(std::integer_sequence<std::size_t,IDS...>) noexcept {
            std::size_t offset = 
                SOURCE_TYPE::compute_offset(std::integer_sequence<std::size_t,IDS...>());
            constexpr std::array<std::size_t, sizeof...(IDS)> ids{(IDS-1)...};
            constexpr std::array<std::size_t, isequence_excluded_idx::size()> excl{(EXCLUDE_SOURCE_IDS-1)...};
            for (std::size_t k = 0; k < base::order_; ++k) {
                offset += (k < sizeof...(IDS)) ? 
                    ((k < excl.size() && ids[k] >= excl[k]) ? 1 : 0) : 
                    0;
            }
            return offset;
        }
        static std::size_t dynamic_compute_offset(std::size_t id) noexcept {
            return base::ranks_[0] * id; //@todo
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
        template<std::size_t... IDS>
        constexpr decltype(auto) element() const noexcept{
            static_assert(sizeof...(IDS) <= base::order_, "too many indices");
            static_assert(bounds_ok<IDS...>(), "index out of bounds");
            using Arg_t = std::decay_t<decltype(data_.template element<IDS...>())>;
            if constexpr (isLinearObject<Arg_t>::value || 
                isLinearSubObject<Arg_t>::value) 
                if constexpr(Arg_t::isequence_ranks::size() == 0)
                    return *(data() + compute_offset(std::integer_sequence<std::size_t, IDS...>()));
                else{
                    using NewExcl = typename __detail__::FromIntegerSequence::DropFirst<
                        sizeof...(IDS), isequence_excluded_idx>::sequence;
                    using Result = FromIntegerSequence::LinearSubObject<Arg_t, NewExcl>;
                    return Result(data_.template element<IDS...>());
                }
            else return *(data() + compute_offset(std::integer_sequence<std::size_t, IDS...>()));
        }
        template<std::size_t... IDS>
        constexpr decltype(auto) element() noexcept{
            static_assert(sizeof...(IDS) <= base::order_, "too many indices");
            static_assert(bounds_ok<IDS...>(), "index out of bounds");
            using Arg_t = std::decay_t<decltype(data_.template element<IDS...>())>;
            if constexpr (isLinearObject<Arg_t>::value && 
                isLinearSubObject<Arg_t>::value) 
                if constexpr(Arg_t::isequence_ranks::size() == 0)
                    return *(data() + compute_offset(std::integer_sequence<std::size_t, IDS...>()));
                else{
                    using NewExcl = typename __detail__::FromIntegerSequence::DropFirst<
                        sizeof...(IDS), isequence_excluded_idx>::sequence;
                    using Result = FromIntegerSequence::LinearSubObject<Arg_t, NewExcl>;
                    return Result(data_.template element<IDS...>());
                }
            else return *(data() + compute_offset(std::integer_sequence<std::size_t, IDS...>()));
        }
        auto element(std::size_t id) const{
            typename DropRanks<LinearSubObject,1>::type result;
            result.data_ = data()+dynamic_compute_offset(id);
            return result;
        }
    };

    template<typename SOURCE_TYPE,std::size_t... EXCLUDED>
    LinearSubObject(const SOURCE_TYPE& other)->
        LinearSubObject<SOURCE_TYPE,EXCLUDED...>;
    template<typename SOURCE_TYPE,std::size_t... EXCLUDED>
    LinearSubObject(SOURCE_TYPE& other)->
        LinearSubObject<SOURCE_TYPE,EXCLUDED...>;
}