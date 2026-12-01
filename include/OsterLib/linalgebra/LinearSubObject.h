#pragma once
#include "OsterLib/linalgebra/definitions.h"
#include "OsterLib/linalgebra/RankDissolve.h"
#include "OsterLib/traits.h"
#include "OsterLib/linalgebra/output.h"
#include <iostream>
#include <cassert>

namespace linalgebra{

    template<typename LSO,std::size_t SKIP,std::size_t... RANKS>
    using LSODropRanks = typename __detail__::LSORankDropper<LSO,SKIP,RANKS...>::type;

    namespace FromIntegerSequence{
        template<typename LSO,std::size_t SKIP,typename RANKS>
        using LSODropRanks = typename ::linalgebra::__detail__::FromIntegerSequence::LSORankDropper<LSO,SKIP,RANKS>::type;
    }

    template<std::size_t PREC_POS,std::size_t... I>
    struct StaticIteratorImpl;

    template<std::size_t PREC_POS,std::size_t First,std::size_t... I>
    struct StaticIteratorImpl<PREC_POS,First,I...>{
        static constexpr std::size_t pos = sizeof...(I)-PREC_POS;
        static constexpr std::size_t value = First;
    };

    template<typename SOURCE,std::size_t... EXCLUDE_SOURCE_IDS>
    struct ResolveRanks{
        static_assert(sizeof...(EXCLUDE_SOURCE_IDS)<=SOURCE::order());
        static_assert([](){
            std::array<std::size_t,sizeof...(EXCLUDE_SOURCE_IDS)> excluded{EXCLUDE_SOURCE_IDS...};
            for(std::size_t i=0;i<SOURCE::order();++i){
                if(i>=excluded.size())
                    continue;
                if(SOURCE::ranks()[i]<excluded[i])
                    return false;
            }
            return true;
        }());
        using ranks = 
            decltype([](){
                constexpr std::array<std::size_t,sizeof...(EXCLUDE_SOURCE_IDS)> excluded{EXCLUDE_SOURCE_IDS...};
                constexpr std::array<std::size_t,SOURCE::order()> ranks_result = [&excluded](){
                    std::array<std::size_t,SOURCE::order()> result{};
                    for(std::size_t i=0;i<result.size();++i){
                        if(i<excluded.size()){
                            if(excluded[i]>0)
                                result[i] = SOURCE::ranks()[i]-1;
                            else result[i] = SOURCE::ranks()[i];
                        }
                        else result[i] = SOURCE::ranks()[i];
                    }
                    return result;
                }();
                return [&ranks_result]<std::size_t... DIM>(std::index_sequence<DIM...>){
                    return std::integer_sequence<std::size_t,ranks_result[DIM]...>();
                }(std::make_index_sequence<SOURCE::order()>());
            }());
    };

    template<typename SOURCE_TYPE,std::size_t... RANKS,std::size_t... EXCLUDE_SOURCE_IDS>
    class LinearSubObject<SOURCE_TYPE,std::integer_sequence<std::size_t,RANKS...>,EXCLUDE_SOURCE_IDS...>:
        public FromIntegerSequence::BaseLinearObject<true,typename SOURCE_TYPE::value_t,SOURCE_TYPE::is_const_t,
            typename ResolveRanks<SOURCE_TYPE,EXCLUDE_SOURCE_IDS...>::ranks>
        {
        static_assert(std::is_base_of_v<FromIntegerSequence::BaseLinearObject<true,typename SOURCE_TYPE::value_t,
            SOURCE_TYPE::is_const_t,typename SOURCE_TYPE::isequence_ranks>,SOURCE_TYPE> ||
            std::is_base_of_v<FromIntegerSequence::BaseLinearObject<false,typename SOURCE_TYPE::value_t,
            SOURCE_TYPE::is_const_t,typename SOURCE_TYPE::isequence_ranks>,SOURCE_TYPE>);
        public:
        using source_type = SOURCE_TYPE;
        using base = FromIntegerSequence::BaseLinearObject<true,typename SOURCE_TYPE::value_t,SOURCE_TYPE::is_const_t,
            typename ResolveRanks<SOURCE_TYPE,EXCLUDE_SOURCE_IDS...>::ranks>;
        using isequence_excluded_idx = std::integer_sequence<std::size_t,EXCLUDE_SOURCE_IDS...>;
        using data_t = std::conditional_t<base::is_const_t,const SOURCE_TYPE&,SOURCE_TYPE&>;
        protected:
        data_t data_;
        private:
        template<typename S, typename R, std::size_t...> friend class LinearSubObject;
        template<bool, typename, bool,std::size_t...> friend class LinearObject;
        template<std::size_t... IDS>
        static consteval std::size_t compute_offset(std::integer_sequence<std::size_t,IDS...>) noexcept {
            constexpr std::array<std::size_t, sizeof...(IDS)> ids{IDS...};
            constexpr std::array<std::size_t, isequence_excluded_idx::size()> excl{EXCLUDE_SOURCE_IDS...};
            constexpr auto parent_ids = [&]<std::size_t... Idx>(std::index_sequence<Idx...>) {
                return std::array<std::size_t, sizeof...(IDS)>{
                    (Idx<excl.size() && ids[Idx]>=excl[Idx]?ids[Idx]+1:ids[Idx])...
                };
            }(std::make_index_sequence<sizeof...(IDS)>());
            return []<std::size_t... PAR_Idx>(std::index_sequence<PAR_Idx...>){
                return SOURCE_TYPE::template compute_offset(std::integer_sequence<std::size_t,parent_ids[PAR_Idx]...>());
            }(std::make_index_sequence<sizeof...(IDS)>());
        }
        static std::size_t dynamic_compute_offset(std::size_t id) noexcept {
            return base::ranks_[0] * id; //@todo
        }
        template<std::size_t... IDS>
        static constexpr bool bounds_ok() noexcept {
            constexpr std::array<std::size_t, sizeof...(IDS)> ids{IDS...};
            const std::size_t n = sizeof...(IDS) < base::order_ ? sizeof...(IDS) : base::order_;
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
        constexpr decltype(std::declval<source_type&>().data()) data() noexcept {
            return data_.data();
        }

        constexpr decltype(std::declval<const source_type&>().data()) data() const noexcept {
            return std::as_const(data_).data();   // <utility>
        }
        constexpr LinearSubObject(const SOURCE_TYPE& other):data_(other){}
        constexpr LinearSubObject(SOURCE_TYPE& other):data_(other){}

        template<std::size_t... OTHER_EXCLUDED_SOURCE_IDS>
        constexpr LinearSubObject(const LinearSubObject<SOURCE_TYPE,
                std::integer_sequence<std::size_t,RANKS...>,
                OTHER_EXCLUDED_SOURCE_IDS...>& other):data_(other){}
        template<std::size_t... OTHER_EXCLUDED_SOURCE_IDS>
        constexpr LinearSubObject(LinearSubObject<SOURCE_TYPE,
                std::integer_sequence<std::size_t,RANKS...>,
                OTHER_EXCLUDED_SOURCE_IDS...>& other):data_(other){}

        template<std::size_t... OTHER_RANKS,std::size_t... OTHER_EXCLUDED_SOURCE_IDS>
        constexpr LinearSubObject(const LinearSubObject<SOURCE_TYPE,
                std::integer_sequence<std::size_t,OTHER_RANKS...>,
                OTHER_EXCLUDED_SOURCE_IDS...>& other):data_(other){}
        template<std::size_t... OTHER_RANKS,std::size_t... OTHER_EXCLUDED_SOURCE_IDS>
        constexpr LinearSubObject(LinearSubObject<SOURCE_TYPE,
                std::integer_sequence<std::size_t,OTHER_RANKS...>,
                OTHER_EXCLUDED_SOURCE_IDS...>& other):data_(other){}
        static constexpr std::size_t order() noexcept{
            return base::order_;
        }
        template<std::size_t... IDS>
        constexpr decltype(auto) element() const noexcept{
            static_assert(sizeof...(IDS)<=base::order_,
                "too many indices");
            static_assert(bounds_ok<IDS...>(),
                "index out of bounds");
            if constexpr(sizeof...(IDS)==base::order_){
                if constexpr (!SOURCE_TYPE::is_view)
                    return data().data()[compute_offset(std::integer_sequence<std::size_t,IDS...>())];
                else return *(data().data()+compute_offset(std::integer_sequence<std::size_t,IDS...>()));
            }
            else{
                using Result = FromIntegerSequence::LSODropRanks<
                    LinearSubObject, sizeof...(IDS),typename base::isequence_ranks>;
                Result result(*this);
                if constexpr (!SOURCE_TYPE::is_view){
                    result.data_ = data().data()+compute_offset(std::integer_sequence<std::size_t,IDS...>());
                    return result;
                }
                else {
                    result.data_ = data()+compute_offset(std::integer_sequence<std::size_t,IDS...>());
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
                if constexpr (!SOURCE_TYPE::is_view)
                    return data_[compute_offset(std::integer_sequence<std::size_t,IDS...>())];
                else return *(data_+compute_offset(std::integer_sequence<std::size_t,IDS...>()));
            }
            else{
                using Result = FromIntegerSequence::LSODropRanks<
                    LinearSubObject, sizeof...(IDS),typename base::isequence_ranks>;
                Result result(*this);
                if constexpr (SOURCE_TYPE::is_view){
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
            LSODropRanks<LinearSubObject,1> result;
            result.data_ = data_+dynamic_compute_offset(id);
            return result;
        }
    };
}