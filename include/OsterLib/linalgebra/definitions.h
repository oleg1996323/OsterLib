#pragma once
#include <type_traits>
#include <cstddef>
#include <cstdint>
#include <array>
#include <algorithm>
#include <utility>
#include "OsterLib/traits.h"

namespace linalgebra{

    template<bool VIEW,typename VALUE_T,bool CONST,std::size_t... RANKS>
    class BaseLinearObject;

    template<bool VIEW,typename VALUE_T,bool CONST,std::size_t... RANKS>
    class LinearObject;

    template<typename LO,typename IS_SOURCE_RANKS,std::size_t... IDS>
    class LinearSubObject;

    namespace FromIntegerSequence{
        template<bool VIEW, typename VALUE_T, bool CONST, typename RANKS>
        struct ToLOImpl{
            static_assert(VIEW && false, "Third argument must be std::integer_sequence<std::size_t, ...>");
        };

        template<bool VIEW, typename VALUE_T,bool CONST, std::size_t... RANKS>
        struct ToLOImpl<VIEW, VALUE_T, CONST, std::integer_sequence<std::size_t, RANKS...>> {
            using type = ::linalgebra::LinearObject<VIEW, VALUE_T,CONST, RANKS...>;
        };

        template<bool VIEW, typename VALUE_T, bool CONST, typename RANKS>
        using LinearObject = typename ToLOImpl<VIEW, VALUE_T,CONST, RANKS>::type;

        template<bool VIEW, typename VALUE_T, bool CONST, typename RANKS>
        struct ToBaseLOImpl{
            static_assert(VIEW && false, "Third argument must be std::integer_sequence<std::size_t, ...>");
        };

        template<bool VIEW, typename VALUE_T,bool CONST, std::size_t... RANKS>
        struct ToBaseLOImpl<VIEW, VALUE_T, CONST, std::integer_sequence<std::size_t, RANKS...>> {
            using type = ::linalgebra::BaseLinearObject<VIEW, VALUE_T,CONST, RANKS...>;
        };

        template<bool VIEW, typename VALUE_T, bool CONST, typename RANKS>
        using BaseLinearObject = typename ToBaseLOImpl<VIEW, VALUE_T,CONST, RANKS>::type;

        template<typename SOURCE,typename RANKS,typename EXCLUDED>
        struct ToLSOImpl:std::false_type{};

        template<typename SOURCE,std::size_t... RANKS, std::size_t... EXCLUDED>
        struct ToLSOImpl<SOURCE, std::integer_sequence<std::size_t, RANKS...>,std::integer_sequence<std::size_t, EXCLUDED...>> {
            using type = ::linalgebra::LinearSubObject<SOURCE, std::integer_sequence<std::size_t, RANKS...>, EXCLUDED...>;
        };

        template<typename SOURCE, typename RANKS,typename EXCLUDED>
        using LinearSubObject = typename ToLSOImpl<SOURCE, RANKS, EXCLUDED>::type;
    }

    template<typename LO,typename = void>
    struct has_source:std::false_type{};

    template<typename LSO>
    struct has_source<LSO, std::void_t<typename LSO::source_type>>:std::true_type{
        using source_type = typename LSO::source_type;
    };

    template<typename LO>
    struct isLinearSubObject:std::false_type{};

    template<typename S,typename R, std::size_t... E>
    struct isLinearSubObject<LinearSubObject<S,R,E...>>:std::true_type{
        using LSO = LinearSubObject<S, R, E...>;
        static constexpr bool view = LSO::is_view;
        static constexpr bool CONST = LSO::is_const_t;
        using source_type = S;
        using value_t = typename LSO::value_t;
        using isequence_ranks = typename LSO::isequence_ranks;
    };

    template<typename LSO>
    struct isLinearObject:std::false_type{};

    template<bool V,typename VT,bool C,std::size_t... R>
    struct isLinearObject<LinearObject<V,VT,C,R...>>:std::true_type{
        static constexpr bool view = V;
        static constexpr bool CONST = C;
        using value_t = VT;
        using isequence_ranks = std::integer_sequence<std::size_t,R...>;
    };

    template<std::size_t DIM, bool VIEW,typename VALUE_T, bool CONST>
    using Vector = LinearObject<VIEW,VALUE_T,CONST,DIM>;

    template<std::size_t H_DIM, std::size_t V_DIM,bool VIEW,typename VALUE_T, bool CONST>
    using Matrix = LinearObject<VIEW,VALUE_T,CONST,H_DIM,V_DIM>;
}