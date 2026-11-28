#ifndef UNI_CPP_IMPL_STRING_OUT_OF_RANGE_HPP
#define UNI_CPP_IMPL_STRING_OUT_OF_RANGE_HPP

#include <string_view>
#include <string>
#include <cstddef>
#include <stdexcept>

namespace upp::impl
{
    /// @param comparison_op Should be ">" or ">=" depending on whether `index > size()` or `index >= size()` caused the error.
    ///
    [[noreturn]] constexpr void throw_index_out_of_range(std::string_view function, std::string_view index_var_name, std::string_view comparison_op,
                                                         std::size_t index, std::size_t size)
    {
        constexpr std::string_view msg_template1 = ": ";
        constexpr std::string_view msg_template2 = " (which is ";
        constexpr std::string_view msg_template3 = ") ";
        constexpr std::string_view msg_template4 = " this->size() (which is ";
        constexpr std::string_view msg_template5 = ")";

        const std::string index_str = std::to_string(index);
        const std::string size_str  = std::to_string(size);

        std::string msg;
        msg.reserve(function.size() + msg_template1.size() + index_var_name.size() + msg_template2.size() + index_str.size() + msg_template3.size() +
                    comparison_op.size() + msg_template4.size() + size_str.size() + msg_template5.size());

        msg.append(function);
        msg.append(msg_template1);
        msg.append(index_var_name);
        msg.append(msg_template2);
        msg.append(index_str);
        msg.append(msg_template3);
        msg.append(comparison_op);
        msg.append(msg_template4);
        msg.append(size_str);
        msg.append(msg_template5);

        throw std::out_of_range{msg};
    }
} // namespace upp::impl

#endif // UNI_CPP_IMPL_STRING_OUT_OF_RANGE_HPP