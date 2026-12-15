#pragma once
#include <type_traits>
#include <cstddef>
#include <cstdint>
#include <array>
#include <algorithm>
#include <utility>
#include "OsterLib/traits.h"

namespace linalgebra{

    template<bool VIEW,typename VALUE_T,std::size_t... RANKS>
    class BaseLinearObject;

    template<bool VIEW,typename VALUE_T,std::size_t... RANKS>
    class LinearObject;

    template<typename LO,std::size_t... IDS>
    class LinearSubObject;

    namespace dynamic{
        template<typename VALUE_T>
        class LinearObject;
    }

    namespace FromIntegerSequence{
        template<bool VIEW, typename VALUE_T,  typename RANKS>
        struct ToLOImpl{
            static_assert(VIEW && false, "Third argument must be std::integer_sequence<std::size_t, ...>");
        };

        template<bool VIEW, typename VALUE_T, std::size_t... RANKS>
        struct ToLOImpl<VIEW, VALUE_T, std::integer_sequence<std::size_t, RANKS...>> {
            using type = ::linalgebra::LinearObject<VIEW, VALUE_T, RANKS...>;
        };

        template<bool VIEW, typename VALUE_T,  typename RANKS>
        using LinearObject = typename ToLOImpl<VIEW, VALUE_T, RANKS>::type;

        template<bool VIEW, typename VALUE_T,  typename RANKS>
        struct ToBaseLOImpl{
            static_assert(VIEW && false, "Third argument must be std::integer_sequence<std::size_t, ...>");
        };

        template<bool VIEW, typename VALUE_T, std::size_t... RANKS>
        struct ToBaseLOImpl<VIEW, VALUE_T, std::integer_sequence<std::size_t, RANKS...>> {
            using type = ::linalgebra::BaseLinearObject<VIEW, VALUE_T, RANKS...>;
        };

        template<bool VIEW, typename VALUE_T,  typename RANKS>
        using BaseLinearObject = typename ToBaseLOImpl<VIEW, VALUE_T, RANKS>::type;

        template<typename SOURCE,typename EXCLUDED>
        struct ToLSOImpl:std::false_type{};

        template<typename SOURCE,std::size_t... EXCLUDED>
        struct ToLSOImpl<SOURCE,std::integer_sequence<std::size_t, EXCLUDED...>> {
            using type = ::linalgebra::LinearSubObject<SOURCE, EXCLUDED...>;
        };

        template<typename SOURCE, typename EXCLUDED>
        using LinearSubObject = typename ToLSOImpl<SOURCE, EXCLUDED>::type;
    }

    template<typename LO,typename = void>
    struct has_source:std::false_type{};

    template<typename LSO>
    struct has_source<LSO, std::void_t<typename LSO::source_type>>:std::true_type{
        using source_type = typename LSO::source_type;
    };

    template<typename LO>
    struct isLinearSubObject:std::false_type{};

    template<typename S,std::size_t... E>
    struct isLinearSubObject<LinearSubObject<S,E...>>:std::true_type{
        using LSO = LinearSubObject<S, E...>;
        static constexpr bool view = LSO::is_view;
        using source_type = S;
        using value_t = typename LSO::value_t;
        using isequence_ranks = typename LSO::isequence_ranks;
    };

    template<typename LSO>
    struct isLinearObject:std::false_type{};

    template<bool V,typename VT,std::size_t... R>
    struct isLinearObject<LinearObject<V,VT,R...>>:std::true_type{
        static constexpr bool view = V;
        using value_t = VT;
        using isequence_ranks = std::integer_sequence<std::size_t,R...>;
    };

    template<typename LO>
    struct isDynamicLinearObject:std::false_type{};

    template<typename VALUE_T>
    struct isDynamicLinearObject<dynamic::LinearObject<VALUE_T>>:std::true_type{};

    template<std::size_t DIM, bool VIEW,typename VALUE_T>
    using Vector = LinearObject<VIEW,VALUE_T,DIM>;

    template<std::size_t H_DIM, std::size_t V_DIM,bool VIEW,typename VALUE_T>
    using Matrix = LinearObject<VIEW,VALUE_T,H_DIM,V_DIM>;

    namespace __detail__{
        template<typename DEST,typename SOURCE>
        constexpr void deep_copy(DEST& dst,const SOURCE& src){
            static_assert(SOURCE::order()==DEST::order(),"Orders must be equal");
            if constexpr(SOURCE::order()==0){
                *dst.data() = *src.data();
            }
            else if constexpr(SOURCE::order()==1){
                for(std::size_t i=1;i<=src.ranks()[0];++i)
                    dst[i] = src[i];
            }
            else{
                for(std::size_t i=1;i<=src.ranks()[0];++i){
                    auto tmp_view = dst[i];
                    auto tmp_source = src[i];
                    deep_copy(tmp_view, tmp_source);
                }
            }
        }
    }
}