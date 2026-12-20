#pragma once
#include "OsterLib/access.h"
#include "OsterLib/traits.h"
#include <limits>

namespace linalgebra{

    template<template<std::size_t...> typename FUNCTOR,typename TYPE,std::size_t... IDS>
    struct StaticElement{
        constexpr std::size_t operator()(){
            return ::osterlib::ConstexprAccess<FUNCTOR,TYPE,IDS...>();
        };
    };

    template<typename TYPE>
    struct StaticRanks{
        constexpr auto operator()(){
            std::size_t sum = 0;
            [&sum]<std::size_t... OFFSET_IDS>(std::integer_sequence<std::size_t,OFFSET_IDS...>){
                auto offset_summarize = [&sum]<std::size_t OFFSET,std::size_t... IDS>
                    (std::integer_sequence<std::size_t,IDS...>)
                {
                    std::size_t prec_sum = sum;
                    auto summarize = [&sum]<std::size_t ID>(){
                        if constexpr(osterlib::FunctorAccessible<FUNCTOR>){//@todo add parameters
                            return false;
                        }
                        else{
                            ++sum;
                            return true;
                        }
                    };
                    (summarize.template operator()<IDS+1000*ID>() && ...);
                    return prec_sum<sum;
                };
                ((offset_summarize.template operator()<OFFSET_IDS>(std:make_index_sequence<std::size_t, 1000>()))&&...);
            }(std:make_index_sequence<std::size_t, 1000>());
            return sum;
        };
    };

    template<typename FUNCTOR,typename TYPE>
    struct StaticIntegerSequenceRanks{
        constexpr auto operator()(){
            
        };
    };

    template<typename TYPE,typename FUNCTOR>
    struct StaticOrder{
        constexpr std::size_t operator()(){
            return
        };
    };
}