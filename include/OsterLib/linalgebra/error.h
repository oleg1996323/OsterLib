#pragma once
#include <system_error>
#include "OsterLib/contexted_error.h"

namespace osterlib{
    namespace linalgebra{
        class ErrorCategory:public std::error_category{
            public:
            enum class code:int{
                invalid_rank,
                invalid_element_indexes,
                numeric_limit_overflow,
                allocation_failed,
                index_out_of_rank,
                incompatible_linear_object_orders,
                incompatible_linear_object_ranks
            };
            virtual const char * name() const noexcept override{
                return "Runtime error";
            }
            virtual std::string message(int ev) const{
                using namespace std::string_literals;
                switch (static_cast<code>(ev))
                {
                case code::invalid_rank:
                    return "invalid rank value of linear object";
                    break;
                case code::invalid_element_indexes:
                    return "invalid element's indexes of linear object";
                    break;
                case code::numeric_limit_overflow:
                    return "maximum numeric value is overflowed";
                    break;
                case code::allocation_failed:
                    return "data allocation failed";
                    break;
                case code::index_out_of_rank:
                    return "index out of rank";
                    break;
                case code::incompatible_linear_object_orders:
                    return "the linear object's orders are incompatible";
                    break;
                case code::incompatible_linear_object_ranks:
                    return "the linear object's ranks are incompatible";
                    break;
                default:
                    return "unknown";
                    break;
                }
            }
            static const auto& instance() noexcept{
                static ErrorCategory inst;
                return inst;
            }
        };
        using errc = ErrorCategory::code;

        inline std::error_code make_error_code(
                        osterlib::linalgebra::ErrorCategory::code code) noexcept
        {
            return std::error_code(
                static_cast<std::underlying_type_t<
                        osterlib::linalgebra::ErrorCategory::code>>(code),
                        osterlib::linalgebra::ErrorCategory::instance());
        }
    }
}
namespace std{
    template<> struct is_error_code_enum<
        osterlib::linalgebra::ErrorCategory::code> : true_type {};
}