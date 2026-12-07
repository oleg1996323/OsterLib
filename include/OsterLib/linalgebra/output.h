#pragma once
#include "OsterLib/linalgebra/definitions.h"
#include "OsterLib/linalgebra/LinearSubObject.h"
#include "OsterLib/linalgebra/LinearObject.h"

namespace linalgebra{
    namespace detail {
        template<typename T>
        void print_raw(const T& value, std::ostream& os){
            os << value;
        }

        template<typename T>
        void print_rec(std::ostream& os, const T* data, const std::size_t* ranks,
                    std::size_t depth, std::size_t total_dims)
        {
            if (depth == total_dims) {
                os << *data;
                return;
            }
            std::size_t stride = 1;
            for (std::size_t k = depth + 1; k < total_dims; ++k)
                stride *= ranks[k];

            os << '[';
            for (std::size_t i = 0; i < ranks[depth]; ++i) {
                if (i > 0) os << ", ";
                print_rec(os, data + i * stride, ranks, depth + 1, total_dims);
            }
            os << ']';
        }
    }

    template<bool VIEW, typename VALUE_T, std::size_t... RANKS>
    void detail::print_raw(const LinearObject<VIEW, VALUE_T, RANKS...>& lo,
                           std::ostream& os)
    {
        constexpr std::size_t dims = sizeof...(RANKS);
        constexpr std::array<std::size_t, dims> ranks{RANKS...};
        detail::print_rec(os, lo.data(), ranks.data(), 0, dims);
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