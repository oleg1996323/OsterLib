#pragma once
#include <cstddef>
#include <cstdint>
#include "OsterLib/traits.h"

namespace linalgebra{
    namespace __detail__{
        template<bool VIEW,typename VALUE_T,bool CONST,std::size_t First,std::size_t... RANKS>
        struct LORankDropper;

        template<bool VIEW,typename VALUE_T,bool CONST,std::size_t... RANKS>
        struct LORankDropper<VIEW,VALUE_T,CONST,0,RANKS...>{
            using type = LinearObject<VIEW,VALUE_T,CONST,RANKS...>;
        };

        template<bool VIEW,typename VALUE_T,bool CONST,std::size_t SKIP,std::size_t FIRST,std::size_t... RANKS>
        struct LORankDropper<VIEW,VALUE_T,CONST,SKIP,FIRST,RANKS...>:
            LORankDropper<VIEW,VALUE_T,CONST,SKIP-1,RANKS...>{};

        template<typename LSO,std::size_t First,std::size_t... RANKS>
        struct LSORankDropper;

        template<typename LSO>
        struct LSORankDropper<LSO, 0> {};

        template<typename LSO, std::size_t FIRST, std::size_t... RANKS>
        struct LSORankDropper<LSO, 0, FIRST, RANKS...> {
            using source_type = typename LSO::source_type;
            using type = FromIntegerSequence::LinearSubObject<
                    typename LORankDropper<LSO::is_view,
                                        typename LSO::value_t,
                                        LSO::is_const_t,
                                        0, FIRST, RANKS...>::type,
                                    typename LSO::isequence_excluded_idx>;
        };

        template<typename LSO, std::size_t SKIP, std::size_t FIRST, std::size_t... RANKS>
        struct LSORankDropper<LSO, SKIP, FIRST, RANKS...>
            : LSORankDropper<LSO, SKIP - 1, RANKS...> {};

        namespace FromIntegerSequence{
            template<typename LSO,std::size_t SKIP,typename RANKS>
            struct LSORankDropperImpl;


            template<typename LSO,std::size_t SKIP,std::size_t... RANKS>
            struct LSORankDropperImpl<LSO,SKIP,std::integer_sequence<std::size_t,RANKS...>>{
                using type = ::linalgebra::__detail__::LSORankDropper<LSO,SKIP,RANKS...>;
            };

            template<typename LSO,std::size_t SKIP,typename RANKS>
            using LSORankDropper = typename __detail__::FromIntegerSequence::
                    LSORankDropperImpl<LSO,SKIP,RANKS>::type;
        }
    }
}