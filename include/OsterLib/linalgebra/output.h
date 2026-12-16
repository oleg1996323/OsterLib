#pragma once
#include "OsterLib/linalgebra/definitions.h"
#include "OsterLib/linalgebra/LinearSubObject.h"
#include "OsterLib/linalgebra/LinearObject.h"
#include <iomanip>

namespace linalgebra{
    namespace detail {
        template<typename T>
        void print_raw(const T& value, std::ostream& os){
            os << std::setw(4)<<value;
        }

        template<typename T>
        void print_rec(std::ostream& os, const T& lo)
        {
            os << '[';
            if constexpr(T::order()==1){
                for(std::size_t i = 1;i<=T::ranks()[0];++i){
                    if (i>1) os << ", ";
                    os<<std::setw(4)<<lo[i];
                }
            }
            else if constexpr(T::order()==0){
                os<<*lo.data();
            }
            else{
                for(std::size_t i = 1;i<=T::ranks()[0];++i){
                    if (i>1) os << ",\n ";
                    print_rec(os,lo[i]);
                }
            }
            os << "]";
        }
    }

    template<bool VIEW, typename VALUE_T, std::size_t... RANKS>
    void detail::print_raw(const LinearObject<VIEW, VALUE_T, RANKS...>& lo,
                           std::ostream& os)
    {
        detail::print_rec(os, lo);
    }

    template<typename SOURCE, std::size_t... EXCLUDED_IDS>
    void detail::print_raw(const LinearSubObject<SOURCE, EXCLUDED_IDS...>& lo,
                           std::ostream& os)
    {
        [&lo,&os]<std::size_t... IDS>(std::index_sequence<IDS...>){
            constexpr bool leaf = (std::decay_t<decltype(lo)>::order() == 1);   // дети — скаляры
            os << '[';
            std::size_t i = 0;
            auto sep = [&]{
                if (leaf) { if (i++ > 0) os << ", "; }
                else      { if (i++ > 0) os << ",\n "; }
            };
            ((sep(), print_raw(lo.template element<IDS+1>(), os)), ...);
            os << ']';
        }(std::make_index_sequence<lo.ranks()[0]>());
    }

    template<bool VIEW, typename VALUE_T, std::size_t... RANKS>
    void print(const LinearObject<VIEW, VALUE_T, RANKS...>& lo,
               std::ostream& os = std::cout)
    {
        detail::print_raw(lo, os);
        os << '\n';
    }

    template<typename SOURCE, std::size_t... EXCLUDED_IDS>
    void print(const LinearSubObject<SOURCE, EXCLUDED_IDS...>& lo,
               std::ostream& os = std::cout)
    {
        detail::print_raw(lo, os);
        os << '\n';
    }

    template<bool VIEW, typename VALUE_T, std::size_t... RANKS>
    std::ostream& operator<<(std::ostream& os,
                             const LinearObject<VIEW, VALUE_T, RANKS...>& lo)
    {
        detail::print_raw(lo, os);
        return os;
    }

    template<typename SOURCE, std::size_t... EXCLUDED_IDS>
    std::ostream& operator<<(std::ostream& os,
                             const LinearSubObject<SOURCE, EXCLUDED_IDS...>& lo)
    {
        detail::print_raw(lo, os);
        return os;
    }
}