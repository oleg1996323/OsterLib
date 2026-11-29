#pragma once
#include <cstdint>
#include "OsterLib/linalgebra/definitions.h"

namespace linalgebra{
    template<bool VIEW,typename VALUE_T,bool CONST,std::size_t... RANKS>
    class BaseLinearObject{
        protected:
        static constexpr std::size_t total_ = (RANKS * ... * 1);
        static constexpr std::size_t order_ = sizeof...(RANKS);
        static constexpr std::array<std::size_t, order_> ranks_{RANKS...};
        public:
        using value_t = VALUE_T;
        using isequence_ranks = std::integer_sequence<std::size_t,RANKS...>;
        static constexpr bool is_const_t = CONST;
        static constexpr bool is_view = VIEW;
    };
}