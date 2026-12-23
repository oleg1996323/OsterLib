#pragma once
#include "OsterLib/linalgebra/definitions.h"
#include "OsterLib/linalgebra/output.h"

namespace linalgebra{
    struct Strategy{};

    struct Sum:Strategy{
        template<typename LO1,typename LO2,
            typename FUNCTOR_ACCESS>
        auto operator()(const LO1& lo1,
                const LO2& lo2) const{
            // static_assert(osterlib::ConstexprAccess<LO1,Order>()=osterlib::ConstexprAccess<LO2,Order>());
            using value_t1 = typename LO1::value_type;
            using value_t2 = typename LO2::value_type;
            using result_t = FromIntegerSequence::LinearObject<
                        false,
                        std::common_type_t<value_t1,value_t2>,
                        typename LO1::isequence_ranks>;
            result_t result = {};
            for(std::size_t i=0;i<LO1::total();++i)
                result.array()[i]=lo1.array()[i]+lo2.array()[i];
            return result;
        }
    };

    struct Sub:Strategy{
        template<bool V1,bool V2,typename VAL1,typename VAL2,
            std::size_t... RANKS>
        auto operator()(const LinearObject<V1,VAL1,RANKS...>& lo1,
                const LinearObject<V2,VAL2,RANKS...>& lo2) const{
            using result_t = LinearObject<false,std::common_type_t<VAL1,VAL2>,RANKS...>;
            result_t result = {};
            for(std::size_t i=0;i<LinearObject<V1,VAL1,RANKS...>::total();++i)
                result.array()[i]=*(lo1.data()+i)-*(lo2.data()+i);
            return result;
        }
    };

    struct Multiply:Strategy{
        template<typename SCALAR_T,bool V,typename VAL,
            std::size_t... RANKS>
        auto operator()(const LinearObject<V,VAL,RANKS...>& lo,
                const SCALAR_T& scalar) const
        {
            using result_t = LinearObject<false,VAL,RANKS...>;
            result_t result = {};
            for(std::size_t i=0;i<LinearObject<V,VAL,RANKS...>::total();++i)
                result.array()[i]=*(lo.data()+i)*scalar;
            return result;
        }
    };

    struct ElementMultiplies:Strategy{
        template<bool V1,bool V2,typename VAL1,typename VAL2,
            std::size_t... RANKS>
        auto operator()(const LinearObject<V1,VAL1,RANKS...>& lo1,
                const LinearObject<V2,VAL2,RANKS...>& lo2) const{
            using result_t = LinearObject<false,std::common_type_t<VAL1,VAL2>,RANKS...>;
            result_t result = {};
            for(std::size_t i=0;i<LinearObject<V1,VAL1,RANKS...>::total();++i)
                result.array()[i]=lo1.array()[i]*lo2.array()[i];
            return result;
        }
    };

    struct OuterProduct:Strategy{
        template<bool V1,bool V2,typename VAL1,typename VAL2,
            std::size_t... RANKS1,std::size_t... RANKS2>
        auto operator()(const LinearObject<V1,VAL1,RANKS1...>& lo1,
                const LinearObject<V2,VAL2,RANKS2...>& lo2) const{
            using result_t = LinearObject<false,std::common_type_t<VAL1,VAL2>,RANKS1...,RANKS2...>;
            constexpr std::size_t total_1 = (RANKS1 * ... * 1);
            constexpr std::size_t total_2 = (RANKS2 * ... * 1);
            constexpr std::size_t total_R = total_1 * total_2;
            result_t result{};
            for(std::size_t i=0;i<total_R;++i)
                result.array()[i] =
                    lo1.array()[i / total_2]
                    * lo2.array()[i % total_2];
            return result;
        }
    };

    struct ExteriorProduct:Strategy{
    template<bool V1,bool V2,typename VAL1,typename VAL2,
        std::size_t... RANKS1,std::size_t... RANKS2>
    auto operator()(const LinearObject<V1,VAL1,RANKS1...>& lo1,
                const LinearObject<V2,VAL2,RANKS2...>& lo2) const{
            auto p = OuterProduct{}(lo1, lo2);   //axb
            auto q = OuterProduct{}(lo2, lo1);   //bxa
            for(std::size_t i=0;i<p.array().size();++i)
                p.array()[i] -= q.array()[i];
            return p;//axb-bxa
        }
    };
    
    template<std::size_t... IDS>
    struct Contraction:Strategy{
        template<bool VIEW,typename VALUE_T,std::size_t... RANKS>
        FromIntegerSequence::LinearObject<false, VALUE_T,osterlib::ExcludedIdx<
                std::integer_sequence<std::size_t, RANKS...>,
                std::integer_sequence<std::size_t, IDS...>>> operator()(
                    const LinearObject<VIEW,VALUE_T,RANKS...>& lo) const{
            static_assert(sizeof...(IDS) > 0);
            using matched = osterlib::ExcludedIdx<
                std::integer_sequence<std::size_t, RANKS...>,
                std::integer_sequence<std::size_t, IDS...>>;
            using result_t = FromIntegerSequence::LinearObject<false, VALUE_T,matched>;
            constexpr std::size_t p = sizeof...(RANKS);
            constexpr std::size_t k = sizeof...(IDS);
            constexpr std::array<std::size_t, p> ranks{RANKS...};
            constexpr std::array<std::size_t, k> ids{IDS...};
            constexpr std::array<std::size_t, p> stride = [&ranks] {
                std::array<std::size_t, p> s{};
                s[p-1] = 1;
                for (std::size_t i = p-1; i > 0; --i) s[i-1] = s[i] * ranks[i];
                return s;
            }();

            constexpr std::size_t n_free = p - k;
            constexpr std::array<std::size_t, n_free> free_axes = [&ids] {
                std::array<std::size_t, n_free> f{};
                std::size_t j = 0;
                for (std::size_t i = 0; i < p; ++i) {
                    bool contr = false;
                    for (auto id : ids) if (id == i) { contr = true; break; }
                    if (!contr) f[j++] = i;
                }
                return f;
            }();
            constexpr std::size_t total_result = osterlib::Product<matched>::value;
            constexpr std::size_t total_contr  = lo.total() / total_result;
            result_t result{};
            std::array<std::size_t, n_free> free_idx{};
            std::size_t base = 0;

            for (std::size_t r = 0; r < total_result; ++r) {
                std::array<std::size_t, k> contr_idx{};
                std::size_t inner = 0;
                VALUE_T sum{};
                for (std::size_t c = 0; c < total_contr; ++c) {
                    sum += lo.array()[base + inner];
                    for (std::size_t m = k; m-- > 0; ) {
                        ++contr_idx[m];
                        inner += stride[ids[m]];
                        if (contr_idx[m] < ranks[ids[m]]) break;
                        contr_idx[m] = 0;
                        inner -= ranks[ids[m]] * stride[ids[m]];
                    }
                }
                result.array()[r] = sum;

                if (r + 1 < total_result) {
                    for (std::size_t m = n_free; m-- > 0; ) {
                        ++free_idx[m];
                        base += stride[free_axes[m]];
                        if (free_idx[m] < ranks[free_axes[m]]) break;
                        free_idx[m] = 0;
                        base -= ranks[free_axes[m]] * stride[free_axes[m]];
                    }
                }
            }
            return result;
        }
    };
    template<std::size_t... IDS>
    struct CrossMultiplies:Strategy{
        template<bool V1,bool V2,typename VAL1,typename VAL2,
            std::size_t... RANKS1,std::size_t... RANKS2>
        std::common_type_t<VAL1,VAL2> operator()(const LinearObject<V1,VAL1,RANKS1...>& lo1,
                const LinearObject<V2,VAL2,RANKS2...>& lo2) const{
            return Contraction<IDS...>()(OuterProduct()(lo1,lo2));
        }
    };
    struct InnerProduct:Strategy{
        template<bool V1,bool V2,typename VAL1,typename VAL2,
            std::size_t... RANKS>
        std::common_type_t<VAL1,VAL2> operator()(const LinearObject<V1,VAL1,RANKS...>& lo1,
            const LinearObject<V2,VAL2,RANKS...>& lo2) const{
            using result_t = std::common_type_t<VAL1,VAL2>;
            result_t result = {};
            for(std::size_t i=0;i<LinearObject<V1,VAL1,RANKS...>::total();++i)
                result+=lo1.array()[i]*lo2.array()[i];
            return result;
        }
    };

    struct FrobeniusSquare{
        template<typename LO>
        typename LO::value_t operator()(const LO& lo){
            using type = LO::value_type;
            type s = {};
            for (std::size_t i=0;i<lo.total();++i){
                const type x = lo[i];
                s+=x*x;
            }
            return s;
        }
    };

    struct LinearDependence{
        template<typename LO1,typename LO2>
        bool operator()(const LO1& basis1,const LO2& basis2){
            static_assert(isLinearObject<LO1>::value || isLinearSubObject<LO1>::value);
            static_assert(isLinearObject<LO2>::value || isLinearSubObject<LO2>::value);
            static_assert(LO1::order()==1 && LO2::order()==1);
            static_assert(LO1::ranks()[0]>0 && LO2::ranks()[0]>0);
            using type = std::common_type_t<typename LO1::value_type,typename LO2::value_type>;
            type s = {};
            
            for (std::size_t i=0;i<basis1.total();++i){
                const type x = basis1[i];
                s+=x*x;
            }
            return s;
        }
    };
    
    struct Transpose:Strategy{
        template<bool VIEW,typename VALUE_T,std::size_t... RANKS>
        FromIntegerSequence::LinearObject<false,VALUE_T,osterlib::ReverseSequence_t<RANKS...>> 
            operator()(const LinearObject<VIEW,VALUE_T,RANKS...>& lo) const
        {
            using result_t = FromIntegerSequence::LinearObject<false, VALUE_T,
                osterlib::ReverseSequence_t<RANKS...>>;

            constexpr std::size_t p = sizeof...(RANKS);
            constexpr std::size_t total = (RANKS * ... * 1);

            result_t result{};
            if constexpr (p == 0) {
                result.array()[0] = lo.array()[0];
                return result;
            } else {
                constexpr std::array<std::size_t, p> src_ranks{RANKS...};
                constexpr auto dst_stride = [&src_ranks] {
                    std::array<std::size_t, p> s{};
                    s[p-1] = 1;
                    for (std::size_t k = p-1; k > 0; --k)
                        s[k-1] = s[k] * src_ranks[p-1-k];
                    return s;
                }();
                constexpr auto src_to_dst = [&dst_stride] {
                    std::array<std::size_t, p> a{};
                    for (std::size_t m = 0; m < p; ++m)
                        a[m] = dst_stride[p-1-m];
                    return a;
                }();

                std::array<std::size_t, p> src_idx{};
                std::size_t dst_flat = 0;

                for (std::size_t i = 0; i < total; ++i) {
                    result.array()[dst_flat] = lo.array()[i];
                    for (std::size_t m = p; m-- > 0; ) {
                        ++src_idx[m];
                        dst_flat += src_to_dst[m];
                        if (src_idx[m] < src_ranks[m]) break;
                        src_idx[m] = 0;
                        dst_flat -= src_ranks[m] * src_to_dst[m];
                    }
                }
            }
            return result;
        }
    };

    struct GaussUpperTriangle:Strategy{
        template<typename OBJECT>
        FromIntegerSequence::LinearObject<false,std::remove_const_t<typename OBJECT::value_t>,
            typename OBJECT::isequence_ranks> operator()(const OBJECT& lo) const{
            static_assert(isLinearObject<OBJECT>::value || isLinearSubObject<OBJECT>::value,
                "Must be LinearObject or LinearSubObject");
            static_assert(OBJECT::order()==2,"Only matrix supported");
            using value_t = typename OBJECT::value_t;
            static_assert(std::is_scalar_v<value_t>?std::is_signed_v<value_t>:true,
                "Scalar types must be signed");
            FromIntegerSequence::LinearObject<false,std::remove_const_t<typename OBJECT::value_t>,
            typename OBJECT::isequence_ranks> result(lo.to_object());
            constexpr std::size_t last = result.ranks()[0];
            for(std::size_t cur=1;cur<last;++cur){
                auto current_row = result.element(cur);
                auto& current_element = current_row.element(cur);
                for(std::size_t to_change=cur+1;
                    to_change<=result.ranks()[0];
                    ++to_change)
                {
                    auto changed_row = result.element(to_change);
                    auto& changed_element = changed_row.element(cur);
                    if(std::abs(changed_element)<std::numeric_limits<value_t>::epsilon())
                        continue;
                    else{
                        if(std::abs(current_element)<std::numeric_limits<value_t>::epsilon())
                            current_row.assign_values(Sub()(current_row,changed_row));
                        changed_row.assign_values(Sub()(changed_row,Multiply()(current_row,changed_element/current_element)));
                    }
                }
            }
            return result;
        }
    };

    struct Determinant:Strategy{
        enum Method{
            GAUSS,  //faster method O(n^3)
            MINOR   //slower method O(n!)
        };

        template<typename OBJECT,Method M = Method::GAUSS>
        constexpr long double operator()(const OBJECT& lo) const
        {   
            static_assert(isLinearObject<OBJECT>::value || isLinearSubObject<OBJECT>::value,
                    "Must be LinearObject or LinearSubObject");
            static_assert(OBJECT::order()==2,"Only matrix supported");
            static_assert(OBJECT::ranks()[0]==OBJECT::ranks()[1],"Matrix must be square");
            using value_t = typename OBJECT::value_t;
            static_assert(std::is_scalar_v<value_t>?std::is_signed_v<value_t>:true,
                "Scalar types must be signed");
            if constexpr(OBJECT::ranks()[0]==2)
                return lo.template element<1,1>()*lo.template element<2,2>()-
                    lo.template element<1,2>()*lo.template element<2,1>();
            else {
                if constexpr (M==Method::MINOR){
                    return [&]<std::size_t... IDS1>(std::index_sequence<IDS1...>){
                        auto calc = [&]<std::size_t ID>(){
                            using lso_t = decltype(std::declval<std::decay_t<decltype(lo)>>().template subobject<1,ID>());
                            return lo.template element<1,ID>()*Determinant{}
                                .template operator()<lso_t,GAUSS>(lo.template subobject<1,ID>());
                        };
                        return (((IDS1 % 2 ? -1.0L : 1.0L)*calc.template operator()<IDS1+1>())+...+0);
                    }(std::make_index_sequence<OBJECT::ranks()[0]>());
                }
                else if constexpr (M==Method::GAUSS){
                    auto triangular_matrix = GaussUpperTriangle()(lo);
                    value_t determinant = 1;
                    for(std::size_t i =1;i<=triangular_matrix.ranks()[0];++i){
                        value_t diag_value = triangular_matrix[i][i];
                        if(diag_value==0)
                            return 0;
                        else determinant*=diag_value;
                    }
                    return determinant;
                }
                else{
                    static_assert(false,"undefined method");
                }
            }
        }
    };

    // struct Kernel:Strategy{
    //     template<typename OBJECT>
    //     constexpr long double operator()(const OBJECT& lo) const{
            
    //     }
    // };

    // struct AlgebraicComplement:Strategy{
    //     template<bool VIEW,typename VALUE_T,bool CONST,std::size_t... RANKS>
    //     FromIntegerSequence::LinearObject<false,VALUE_T,CONST,osterlib::ReverseSequence_t<RANKS...>> 
    //         operator()(const LinearObject<VIEW,VALUE_T,RANKS...>& lo) const
    //     {

    //     }
    // };
}