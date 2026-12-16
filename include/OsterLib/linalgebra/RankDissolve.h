#pragma once
#include <cstddef>
#include <cstdint>
#include "OsterLib/traits.h"
#include "OsterLib/linalgebra/definitions.h"

namespace linalgebra{
    template<typename OBJECT,std::size_t SKIP>
    struct DropRanks;

    namespace __detail__{

    template<std::size_t SKIP,std::size_t... IS>
    struct DropFirst;

    template<std::size_t SKIP>
    struct DropFirst<SKIP> {
        using sequence = std::integer_sequence<std::size_t>;
    };

    template<std::size_t FIRST,std::size_t... REST>
    struct DropFirst<0,FIRST,REST...>{
        using sequence = std::integer_sequence<std::size_t,FIRST,REST...>;
    };

    template<std::size_t SKIP,std::size_t FIRST,std::size_t... REST>
    struct DropFirst<SKIP,FIRST,REST...>{
        using sequence = typename DropFirst<SKIP-1,REST...>::sequence;
    };

    namespace FromIntegerSequence{
        template<std::size_t SKIP,typename IS>
        struct DropFirst;

        template<std::size_t SKIP,std::size_t... REST>
        struct DropFirst<SKIP,std::integer_sequence<std::size_t,REST...>>{
            using sequence = typename ::linalgebra::__detail__::DropFirst<SKIP,REST...>::sequence;
        };
    }
        namespace __helper__{
            template<typename LSO, std::size_t SKIP, bool IsSub>
            struct DropRanks;

            template<typename LSO, std::size_t SKIP>
            struct DropRanks<LSO,SKIP,true>{
                static_assert(isLinearObject<typename LSO::source_type>::value || 
                    isLinearSubObject<typename LSO::source_type>::value,
                    "Only LinearObject or LinearSubObject can be source of LinearSubObject");
                using type = ::linalgebra::FromIntegerSequence::LinearSubObject<
                        typename ::linalgebra::DropRanks<typename LSO::source_type,SKIP>::type,
                    typename FromIntegerSequence::DropFirst<SKIP,
                        typename LSO::isequence_excluded_idx>::sequence>;
            };

            template<typename LO, std::size_t SKIP>
            struct DropRanks<LO,SKIP,false>{
                using type = ::linalgebra::FromIntegerSequence::LinearObject<
                    LO::is_view,
                    typename LO::value_t,
                    typename FromIntegerSequence::DropFirst<SKIP,
                    typename LO::isequence_ranks>::sequence>;
            };
        }
    }

    template<typename OBJECT,std::size_t SKIP>
    struct DropRanks{
        using type = typename 
            __detail__::__helper__::
            DropRanks<OBJECT,SKIP,isLinearSubObject<OBJECT>::value>::type;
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

    namespace __detail__ {
        template<typename SUBOBJECT, bool CONST, bool VIEW, std::size_t SKIP,
             bool IsSub = ::linalgebra::isLinearSubObject<SUBOBJECT>::value>
        struct SubObjectConst;

        template<typename SUBOBJECT, bool CONST, bool VIEW, std::size_t SKIP>
        struct SubObjectConst<SUBOBJECT, CONST, VIEW, SKIP, false> {
            using value_t = std::conditional_t<CONST,
                std::add_const_t<typename SUBOBJECT::value_t>,
                typename SUBOBJECT::value_t>;
            using type = ::linalgebra::FromIntegerSequence::LinearObject<VIEW, value_t,
                typename ::linalgebra::__detail__::FromIntegerSequence::DropFirst<
                    SKIP, typename SUBOBJECT::isequence_ranks>::sequence>;
        };

        template<typename SUBOBJECT, bool CONST, bool VIEW, std::size_t SKIP>
        struct SubObjectConst<SUBOBJECT, CONST, VIEW, SKIP, true> {
            using source_view_t = typename SubObjectConst<
                typename SUBOBJECT::source_type, CONST, VIEW, SKIP>::type;
            using type = ::linalgebra::FromIntegerSequence::LinearSubObject<
                source_view_t,
                typename ::linalgebra::__detail__::FromIntegerSequence::DropFirst<
                    SKIP, typename SUBOBJECT::isequence_excluded_idx>::sequence>;
        };
    }
}

static_assert(linalgebra::__detail__::FromIntegerSequence::DropFirst<1,
    std::integer_sequence<std::size_t,1,2,2,3,4,5>>::sequence::size()==5);