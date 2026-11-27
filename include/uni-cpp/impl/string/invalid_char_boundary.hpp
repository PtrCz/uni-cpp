#ifndef UNI_CPP_IMPL_STRING_INVALID_CHAR_BOUNDARY_HPP
#define UNI_CPP_IMPL_STRING_INVALID_CHAR_BOUNDARY_HPP

#include <stdexcept>
#include <string>

namespace upp
{
    class invalid_char_boundary_error : public std::invalid_argument
    {
    public:
        explicit invalid_char_boundary_error(const std::string& arg)
            : std::invalid_argument(arg)
        {
        }
        explicit invalid_char_boundary_error(const char* arg)
            : std::invalid_argument(arg)
        {
        }

        invalid_char_boundary_error(const invalid_char_boundary_error&) = default;
        invalid_char_boundary_error(invalid_char_boundary_error&&)      = default;

        invalid_char_boundary_error& operator=(const invalid_char_boundary_error&) = default;
        invalid_char_boundary_error& operator=(invalid_char_boundary_error&&)      = default;

        virtual ~invalid_char_boundary_error() noexcept override = default;
    };
} // namespace upp

#endif // UNI_CPP_IMPL_STRING_INVALID_CHAR_BOUNDARY_HPP