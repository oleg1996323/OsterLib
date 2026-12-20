#pragma once

namespace osterlib{
    template<typename FUNCTOR>
    struct FunctorAccessible:std::false_type{};

    template<typename FUNCTOR,typename... FUNCTOR_ARGS>
    struct FunctorAccessible<FUNCTOR>:std::true_type{};

    template<typename TYPE, template<typename...> typename FUNCTOR, typename... FUNCTOR_ARGS>
    struct ConstexprAccess{
        
        constexpr decltype(auto) operator()(const TYPE& val) const{
            return FUNCTOR<FUNCTOR_ARGS...>()(val);
        }
        constexpr decltype(auto) operator()(const TYPE& val){
            return FUNCTOR<FUNCTOR_ARGS...>()(val);
        }
        constexpr decltype(auto) operator()(TYPE& val) const{
            return FUNCTOR<FUNCTOR_ARGS...>()(val);
        }
        constexpr decltype(auto) operator()(TYPE& val){
            return FUNCTOR<FUNCTOR_ARGS...>()(val);
        }
    };
    
    template<typename TYPE, template<typename...> typename FUNCTOR, typename... FUNCTOR_ARGS>
    struct TemplatedAccess{
        public:
        decltype(auto) operator()(const TYPE& val) const{
            return FUNCTOR<FUNCTOR_ARGS...>()(val);
        }
        decltype(auto) operator()(const TYPE& val){
            return FUNCTOR<FUNCTOR_ARGS...>()(val);
        }
        decltype(auto) operator()(TYPE& val) const{
            return FUNCTOR<FUNCTOR_ARGS...>()(val);
        }
        decltype(auto) operator()(TYPE& val){
            return FUNCTOR<FUNCTOR_ARGS...>()(val);
        }
    };

    template<typename TYPE, template<typename...> typename FUNCTOR, typename... FUNCTOR_ARGS>
    struct DynamicAccess{
        public:
        decltype(auto) operator()(const TYPE& val,const FUNCTOR_ARGS&... args) const{
            return FUNCTOR()(val,args);
        }
        decltype(auto) operator()(const TYPE& val,FUNCTOR_ARGS&&... args) const{
            return FUNCTOR()(val,std::forward<FUNCTOR_ARGS>(args)...);
        }
        decltype(auto) operator()(TYPE& val,const FUNCTOR_ARGS&... args) const{
            return FUNCTOR()(val);
        }
        decltype(auto) operator()(TYPE& val,FUNCTOR_ARGS&&... args) const{
            return FUNCTOR()(val,std::forward<FUNCTOR_ARGS>(args)...);
        }
    };

    template<typename TYPE>
    decltype(auto) access(const TYPE& val);
}