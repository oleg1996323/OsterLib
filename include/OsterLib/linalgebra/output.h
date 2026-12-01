#pragma once
#include "OsterLib/linalgebra/definitions.h"
#include "OsterLib/linalgebra/LinearSubObject.h"
#include "OsterLib/linalgebra/LinearObject.h"

namespace linalgebra{
    namespace detail {
        template<typename T>
        void print_rec(std::ostream& os, const T* data, const std::size_t* ranks,
                    std::size_t depth, std::size_t total_dims)
        {
            if (depth == total_dims) {           // скаляр — дно
                os << *data;
                return;
            }
            // stride[depth] = произведение рангов всех более глубоких осей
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
    } // namespace detail

    template<bool VIEW, typename VALUE_T, bool CONST, std::size_t... RANKS>
    void print(const LinearObject<VIEW, VALUE_T, CONST, RANKS...>& lo,
            std::ostream& os = std::cout)
    {
        constexpr std::size_t dims = sizeof...(RANKS);
        constexpr std::array<std::size_t, dims> ranks{RANKS...};

        const VALUE_T* ptr;
        if constexpr (VIEW) ptr = lo.data();           // view: T*
        else                ptr = lo.data().data();    // owner: std::array::data()

        detail::print_rec(os, ptr, ranks.data(), 0, dims);
        os << '\n';
    }

    // Опционально — operator<<
    template<bool VIEW, typename VALUE_T, bool CONST, std::size_t... RANKS>
    std::ostream& operator<<(std::ostream& os,
                            const LinearObject<VIEW, VALUE_T, CONST, RANKS...>& lo)
    {
        constexpr std::size_t dims = sizeof...(RANKS);
        constexpr std::array<std::size_t, dims> ranks{RANKS...};

        const VALUE_T* ptr;
        if constexpr (VIEW) ptr = lo.data();
        else                ptr = lo.data().data();

        detail::print_rec(os, ptr, ranks.data(), 0, dims);
        return os;
    }

    template<typename SOURCE, std::size_t... RANKS, std::size_t... EXCLUDED_IDS>
    void print(const LinearSubObject<SOURCE,
                std::integer_sequence<std::size_t,RANKS...>,
                EXCLUDED_IDS...>& lo,
            std::ostream& os = std::cout)
    {
        [&lo,&os]<std::size_t... IDS>(std::index_sequence<IDS...>){
            os << '[';
            ((print(lo.template element<IDS>(),os),os<<", "),...);
            os << ']';
        }(std::make_index_sequence<lo.ranks()[0]>());
        os << '\n';
    }

    // Опционально — operator<<
    template<typename SOURCE, std::size_t... RANKS, std::size_t... EXCLUDED_IDS>
    std::ostream& operator<<(std::ostream& os,
                            const LinearSubObject<SOURCE,
                            std::integer_sequence<std::size_t,RANKS...>,
                            EXCLUDED_IDS...>& lo)
    {
        const typename SOURCE::value_t* ptr;
        if constexpr (SOURCE::is_view) ptr = lo.source().data();
        else                ptr = lo.source().data();

        detail::print_rec(os, ptr, lo.ranks().data(), 0, SOURCE::order());
        return os;
    }
}