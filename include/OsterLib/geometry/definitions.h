#pragma once
#include <cstdint>
#include <type_traits>
#include <cstddef>
#include <utility>

#define MAX_ALLOWABLE_DIMENSIONS 4
#define STRINGIFY_IMPL(x) #x
#define STRINGIFY(x) STRINGIFY_IMPL(x)
#define TAGGED_FUNCTOR(NAME) NAME
#define MAX_ALLOWABLE_DIMENSIONS_STR(MAX) "Overflow maximum allowed dimensions " STRINGIFY(MAX)

namespace geometry{
    template<template<uint64_t, 
    typename...> typename F, uint64_t D, typename... ARGS>
    auto exec(ARGS&&... args)
        noexcept(noexcept(F<D>{}(std::forward<ARGS>(args)...)))
        -> decltype(F<D>{}(std::forward<ARGS>(args)...))
    {
        return F<D>{}(std::forward<ARGS>(args)...);
    }

    template<uint64_t DIMENSION,typename POINT_T>
    const auto& get(const POINT_T& point);

    template<uint64_t DIMENSION,typename POINT_T>
    auto& get(POINT_T& point);

    template<uint64_t D,typename P,typename = std::void_t<>>
    struct defined_get_coordinate:std::false_type{};

    template<uint64_t D,typename P>
    struct defined_get_coordinate<D,P,
    std::void_t<decltype(get<D>(std::declval<const P&>()))>>:std::true_type{};

    template<typename POINT_T, uint64_t D = 0, uint64_t MAX = MAX_ALLOWABLE_DIMENSIONS>
    consteval uint64_t dimensions() noexcept {
        static_assert(D<=MAX,MAX_ALLOWABLE_DIMENSIONS_STR(MAX_ALLOWABLE_DIMENSIONS));
        if constexpr (D >= MAX)
            return MAX;
        else if constexpr (defined_get_coordinate<D, POINT_T>::value)
            return dimensions<POINT_T, D + 1, MAX>();
        else
            return D;
    }
}