#ifndef UNI_CPP_ENCODING_HPP
#define UNI_CPP_ENCODING_HPP

/// @file
///
/// @brief Provides an enumeration of text encodings and traits for those encodings.
///

#include "uchar.hpp"

#include "impl/encoding/ascii.hpp"
#include "impl/encoding/utf8.hpp"
#include "impl/encoding/utf16.hpp"
#include "impl/encoding/utf32.hpp"

#include "impl/ranges/conditional_range_elem.hpp"

#include <cstdint>
#include <utility>
#include <concepts>
#include <optional>
#include <bit>
#include <ranges>
#include <expected>
#include <functional>
#include <algorithm>

#ifdef _MSC_VER
#pragma warning(push)
#pragma warning(disable : 4701) // warning C4701: potentially uninitialized local variable used
#endif

namespace upp
{
    /// @brief Enumeration of text encodings.
    ///
    enum class encoding : std::uint8_t
    {
        ascii, ///< ASCII encoding
        utf8,  ///< UTF-8 encoding
        utf16, ///< UTF-16 encoding
        utf32  ///< UTF-32 encoding
    };

    /// @defgroup tag_types Tag types for representing non-type template parameters.
    ///
    /// @brief Tag types used for class template argument deduction (CTAD).
    ///

    /// @addtogroup tag_types
    /// @{

    /// @brief Tag type for representing a non-type template parameter.
    ///
    /// @headerfile "" <uni-cpp/encoding.hpp>
    ///
    template<auto Value>
    struct nontype_t
    {
        explicit nontype_t() = default;
    };

    /// @brief Instance of @ref nontype_t.
    ///
    template<auto Value>
    inline constexpr nontype_t<Value> nontype{};

    /// @brief Tag type for representing a type template parameter.
    ///
    /// @headerfile "" <uni-cpp/encoding.hpp>
    ///
    template<typename T>
    struct type_tag_t
    {
        explicit type_tag_t() = default;
    };

    /// @brief Instance of @ref type_tag_t.
    ///
    template<typename T>
    inline constexpr type_tag_t<T> type_tag{};

    /// @brief Tag type for representing an encoding non-type template parameter.
    ///
    template<encoding Encoding>
    using encoding_tag_t = nontype_t<Encoding>;

    /// @brief Instance of @ref encoding_tag_t.
    ///
    template<encoding Encoding>
    inline constexpr encoding_tag_t<Encoding> encoding_tag{};

    /// Tag type for the ASCII encoding.
    using ascii_tag_t = encoding_tag_t<encoding::ascii>;

    /// Instance of the ASCII encoding tag.
    inline constexpr ascii_tag_t ascii_tag{};

    /// Tag type for the UTF-8 encoding.
    using utf8_tag_t = encoding_tag_t<encoding::utf8>;

    /// Instance of the UTF-8 encoding tag.
    inline constexpr utf8_tag_t utf8_tag{};

    /// Tag type for the UTF-16 encoding.
    using utf16_tag_t = encoding_tag_t<encoding::utf16>;

    /// Instance of the UTF-16 encoding tag.
    inline constexpr utf16_tag_t utf16_tag{};

    /// Tag type for the UTF-32 encoding.
    using utf32_tag_t = encoding_tag_t<encoding::utf32>;

    /// Instance of the UTF-32 encoding tag.
    inline constexpr utf32_tag_t utf32_tag{};

    /// @}

    /// @brief Returns `true` if `enc` is a Unicode encoding (UTF-8/16/32), otherwise `false`.
    ///
    [[nodiscard]] constexpr bool is_unicode_encoding(encoding enc) noexcept
    {
        return enc == encoding::utf8 || enc == encoding::utf16 || enc == encoding::utf32;
    }

    /// @brief Concept checking whether an encoding is a Unicode encoding.
    ///
    /// @headerfile "" <uni-cpp/encoding.hpp>
    ///
    template<encoding Enc>
    concept unicode_encoding = is_unicode_encoding(Enc);

    /// @brief Identifies integral types other than _cv_ `bool`.
    ///
    /// @headerfile "" <uni-cpp/encoding.hpp>
    ///
    template<typename T>
    concept integral_nonbool = std::integral<T> && !std::same_as<const volatile T, const volatile bool>;

    /// @brief Provides traits for a given text encoding.
    ///
    /// @headerfile "" <uni-cpp/encoding.hpp>
    ///
    template<encoding Encoding>
    struct encoding_traits;

    /// @copydoc encoding_traits
    ///
    /// @headerfile "" <uni-cpp/encoding.hpp>
    ///
    template<>
    struct encoding_traits<encoding::ascii>
    {
        /// Tag type for the ASCII encoding.
        using encoding_tag_type = ascii_tag_t;

        /// The uni-cpp type for storing code points of a given encoding.
        using char_type = ascii_char;

        /// Built-in integral type for storing code units of a given encoding.
        using default_code_unit_type = char;

        /// @brief Error type describing a decoding error in incremental decoding.
        ///
        /// @see from_error_type
        ///
        using error_type = ascii_error;

        /// @brief Error type describing a decoding failure when processing a full input sequence, including position.
        ///
        /// @see error_type
        ///
        using from_error_type = from_ascii_error;

        /// Instance of the ASCII encoding tag.
        static constexpr encoding_tag_type encoding_tag{};

        /// `true` for [variable-width encodings](https://en.wikipedia.org/wiki/Variable-length_encoding), otherwise `false`.
        static constexpr bool is_variable_width = false;

        /// `true` iff type `T` could be used as a code unit type for the ASCII encoding.
        template<typename T>
        static constexpr bool is_code_unit_type = integral_nonbool<T> && sizeof(T) == sizeof(default_code_unit_type);

        /// `true` iff type `R` is an input range of ASCII code units.
        template<typename R>
        static constexpr bool is_code_unit_range = std::ranges::input_range<R> && is_code_unit_type<ranges::impl::conditional_range_elem_t<R>>;

        /// @brief Returns a single-element code unit range representing the character @p ch encoded in ASCII.
        ///
        /// @return `std::ranges::single_view<char>`
        ///
        [[nodiscard]] static constexpr auto encode_char(char_type ch) noexcept
        {
            return std::ranges::single_view<default_code_unit_type>{std::bit_cast<default_code_unit_type>(ch.value())};
        }

        /// @brief Validates a range of ASCII.
        ///
        /// @param range Range of ASCII code units (ASCII character codes) to verify.
        ///
        /// @param code_unit_callback Callback function called with every code unit (character code) of the range (unless the range is invalid ASCII).
        /// It should have exactly one parameter of type `char`.
        /// This makes it possible to use this function with single-pass ranges while also getting the code units out of that range.
        ///
        /// @return `std::expected<void, from_ascii_error>` containing: `void` if the range is valid ASCII, otherwise `from_ascii_error`.
        ///
        /// @see decode_range, decode_range_lossy, decode_range_unchecked
        ///
        template<std::ranges::input_range Range, std::invocable<default_code_unit_type> CodeUnitCallback>
            requires is_code_unit_range<Range>
        [[nodiscard]] static constexpr std::expected<void, from_error_type> validate_range(Range&& range, const CodeUnitCallback& code_unit_callback)
        {
            using expected_type = std::expected<void, from_ascii_error>;

            auto       it       = std::ranges::begin(range);
            const auto sentinel = std::ranges::end(range);

            std::size_t index = 0;

            for (; it != sentinel; ++index, ++it)
            {
                const std::uint8_t code_unit = std::bit_cast<std::uint8_t>(*it);

                if (!is_valid_ascii(code_unit))
                {
                    return expected_type{std::unexpect, from_ascii_error{.valid_up_to = index, .error = ascii_error{}}};
                }

                std::invoke(code_unit_callback, std::bit_cast<char>(code_unit));
            }

            return expected_type{};
        }

        /// @brief Validates a range of ASCII.
        ///
        /// @param range Range of ASCII code units (ASCII character codes) to verify.
        ///
        /// @return `std::expected<void, from_ascii_error>` containing: `void` if the range is valid ASCII, otherwise `from_ascii_error`.
        ///
        /// @see decode_range, decode_range_lossy, decode_range_unchecked
        ///
        template<std::ranges::input_range Range>
            requires is_code_unit_range<Range>
        [[nodiscard]] static constexpr std::expected<void, from_error_type> validate_range(Range&& range)
        {
            return validate_range(std::forward<Range>(range), [](char) static {});
        }

        /// @brief Decodes a range of ASCII with error checking.
        ///
        /// @param range Range of ASCII code units (ASCII character codes) to decode.
        ///
        /// @param code_point_callback Callback function called with every decoded ASCII character.
        /// It should have exactly one parameter of type `upp::ascii_char`.
        ///
        /// @return `std::expected<void, from_ascii_error>` containing: `void` if no error occurs, otherwise `from_ascii_error`.
        ///
        /// @see decode_range_lossy, decode_range_unchecked, validate_range
        ///
        template<std::ranges::input_range Range, std::invocable<char_type> CodePointCallback>
            requires is_code_unit_range<Range>
        [[nodiscard]] static constexpr std::expected<void, from_error_type> decode_range(Range&& range, const CodePointCallback& code_point_callback)
        {
            using expected_type = std::expected<void, from_ascii_error>;

            auto       it       = std::ranges::begin(range);
            const auto sentinel = std::ranges::end(range);

            std::size_t index = 0;

            for (; it != sentinel; ++index, ++it)
            {
                const std::uint8_t code_unit = std::bit_cast<std::uint8_t>(*it);

                const std::expected<ascii_char, ascii_error> code_point = ascii_char::from(code_unit);

                if (!code_point.has_value())
                {
                    return expected_type{std::unexpect, from_ascii_error{.valid_up_to = index, .error = ascii_error{}}};
                }

                std::invoke(code_point_callback, *code_point);
            }

            return expected_type{};
        }

        /// @brief Lossily decodes a range of ASCII.
        ///
        /// Decodes a range of ASCII while replacing invalid character codes with `ascii_char::substitute_character()`.
        ///
        /// @param range Range of ASCII code units (ASCII character codes) to lossily decode.
        ///
        /// @param code_point_callback Callback function called with every decoded ASCII character, including the substitute characters.
        /// It should have exactly one parameter of type `upp::ascii_char`.
        ///
        /// @see decode_range, decode_range_unchecked, validate_range
        ///
        template<std::ranges::input_range Range, std::invocable<char_type> CodePointCallback>
            requires is_code_unit_range<Range>
        static constexpr void decode_range_lossy(Range&& range, const CodePointCallback& code_point_callback)
        {
            auto       it       = std::ranges::begin(range);
            const auto sentinel = std::ranges::end(range);

            for (; it != sentinel; ++it)
            {
                const ascii_char code_point = ascii_char::from_lossy(std::bit_cast<std::uint8_t>(*it));

                std::invoke(code_point_callback, code_point);
            }
        }

        /// @brief Decodes a range of ASCII without error checking.
        ///
        /// @param range Range of ASCII code units (ASCII character codes) to decode.
        ///
        /// @param code_point_callback Callback function called with every decoded ASCII character.
        /// It should have exactly one parameter of type `upp::ascii_char`.
        ///
        /// @see decode_range, decode_range_lossy, validate_range
        ///
        template<std::ranges::input_range Range, std::invocable<char_type> CodePointCallback>
            requires is_code_unit_range<Range>
        static constexpr void decode_range_unchecked(Range&& range, const CodePointCallback& code_point_callback)
        {
            auto       it       = std::ranges::begin(range);
            const auto sentinel = std::ranges::end(range);

            for (; it != sentinel; ++it)
            {
                const auto code_point = ascii_char::from_unchecked(std::bit_cast<std::uint8_t>(*it));

                std::invoke(code_point_callback, code_point);
            }
        }

        /// @brief Decodes a single ASCII character from a trusted ASCII sequence.
        ///
        /// @param it A dereferenceable iterator pointing to a valid ASCII code unit.
        ///
        /// @return A `std::ranges::in_value_result<It, char_type>` containing the decoded character in `value`
        ///         and an iterator in `in` positioned immediately after the consumed code unit.
        ///
        template<std::input_iterator It>
            requires is_code_unit_type<std::remove_cvref_t<std::iter_reference_t<It>>>
        [[nodiscard]] static constexpr std::ranges::in_value_result<It, char_type> decode_char_unsafe(It it)
        {
            const auto ch = ascii_char::from_unchecked(std::bit_cast<std::uint8_t>(*it));
            ++it;

            return {.in = std::move(it), .value = ch};
        }
    };

    /// @copydoc encoding_traits
    ///
    /// @headerfile "" <uni-cpp/encoding.hpp>
    ///
    template<>
    struct encoding_traits<encoding::utf8>
    {
        /// Tag type for the UTF-8 encoding.
        using encoding_tag_type = utf8_tag_t;

        /// The uni-cpp type for storing code points of a given encoding.
        using char_type = uchar;

        /// Built-in integral type for storing code units of a given encoding.
        using default_code_unit_type = char8_t;

        /// @brief Error type describing a decoding error in incremental decoding.
        ///
        /// @see from_error_type
        ///
        using error_type = utf8_error;

        /// @brief Error type describing a decoding failure when processing a full input sequence, including position.
        ///
        /// @see error_type
        ///
        using from_error_type = from_utf8_error;

        /// Instance of the UTF-8 encoding tag.
        static constexpr encoding_tag_type encoding_tag{};

        /// `true` for [variable-width encodings](https://en.wikipedia.org/wiki/Variable-length_encoding), otherwise `false`.
        static constexpr bool is_variable_width = true;

        /// `true` iff type `T` could be used as a code unit type for the UTF-8 encoding.
        template<typename T>
        static constexpr bool is_code_unit_type = integral_nonbool<T> && sizeof(T) == sizeof(default_code_unit_type);

        /// `true` iff type `R` is an input range of UTF-8 code units.
        template<typename R>
        static constexpr bool is_code_unit_range = std::ranges::input_range<R> && is_code_unit_type<ranges::impl::conditional_range_elem_t<R>>;

        /// @brief Returns a range of UTF-8 code units representing the character @p ch.
        ///
        /// @return `ch.encode_as_utf8()`
        ///
        [[nodiscard]] static constexpr auto encode_char(char_type ch) noexcept { return ch.encode_as_utf8(); }

        /// @brief Validates a range of UTF-8.
        ///
        /// @param range Range of UTF-8 code units to verify.
        ///
        /// @param code_unit_callback Callback function called with every code unit of the range (unless the range is invalid UTF-8).
        /// It should have exactly one parameter of type `char8_t`.
        /// This makes it possible to use this function with single-pass ranges while also getting the code units out of that range.
        ///
        /// @return `std::expected<void, from_utf8_error>` containing: `void` if the range is valid UTF-8, otherwise `from_utf8_error`.
        ///
        /// @see decode_range, decode_range_lossy, decode_range_unchecked
        ///
        template<std::ranges::input_range Range, std::invocable<default_code_unit_type> CodeUnitCallback>
            requires is_code_unit_range<Range>
        [[nodiscard]] static constexpr std::expected<void, from_error_type> validate_range(Range&& range, const CodeUnitCallback& code_unit_callback)
        {
            using expected_type = std::expected<void, from_utf8_error>;

            auto       it       = std::ranges::begin(range);
            const auto sentinel = std::ranges::end(range);

            std::uint32_t state       = impl::utf8::dfa::state::accept;
            std::size_t   valid_up_to = 0;

            for (std::size_t index = 0; it != sentinel; ++index, ++it)
            {
                const char8_t current_code_unit = std::bit_cast<char8_t>(*it);

                const std::uint32_t type = impl::utf8::dfa::character_class_from_byte[current_code_unit];

                const std::uint32_t previous_state = state;
                state                              = impl::utf8::dfa::state_transition_table[state + type];

                if (state == impl::utf8::dfa::state::reject)
                {
                    const std::size_t invalid_code_units_length = index - valid_up_to + 1uz;

                    const std::uint8_t error_length =
                        impl::utf8::get_error_length_from_invalid_code_units_length(static_cast<std::uint8_t>(invalid_code_units_length));

                    const utf8_error_code error_code = impl::utf8::get_error_code(previous_state, type);

                    return expected_type{
                        std::unexpect, from_utf8_error{
                                           .valid_up_to = valid_up_to,
                                           .error = utf8_error{.length = std::optional<std::uint8_t>{std::in_place, error_length}, .code = error_code}
                                       }
                    };
                }

                if (state == impl::utf8::dfa::state::accept)
                    valid_up_to = index + 1;

                std::invoke(code_unit_callback, current_code_unit);
            }

            // Check if the range ended in the middle of a code point.

            if (state != impl::utf8::dfa::state::accept)
            {
                return expected_type{
                    std::unexpect,
                    from_utf8_error{
                        .valid_up_to = valid_up_to, .error = utf8_error{.length = {std::nullopt}, .code = utf8_error_code::truncated_sequence}
                    }
                };
            }

            return expected_type{};
        }

        /// @brief Validates a range of UTF-8.
        ///
        /// @param range Range of UTF-8 code units to verify.
        ///
        /// @return `std::expected<void, from_utf8_error>` containing: `void` if the range is valid UTF-8, otherwise `from_utf8_error`.
        ///
        /// @see decode_range, decode_range_lossy, decode_range_unchecked
        ///
        template<std::ranges::input_range Range>
            requires is_code_unit_range<Range>
        [[nodiscard]] static constexpr std::expected<void, from_error_type> validate_range(Range&& range)
        {
            return validate_range(std::forward<Range>(range), [](char8_t) static {});
        }

        /// @brief Decodes a range of UTF-8 with error checking.
        ///
        /// @param range Range of UTF-8 code units to decode.
        ///
        /// @param code_point_callback Callback function called with every decoded code point.
        /// It should have exactly one parameter of type `upp::uchar`.
        ///
        /// @return `std::expected<void, from_utf8_error>` containing: `void` if no error occurs, otherwise `from_utf8_error`.
        ///
        /// @see decode_range_lossy, decode_range_unchecked, validate_range
        ///
        template<std::ranges::input_range Range, std::invocable<char_type> CodePointCallback>
            requires is_code_unit_range<Range>
        [[nodiscard]] static constexpr std::expected<void, from_error_type> decode_range(Range&& range, const CodePointCallback& code_point_callback)
        {
            using expected_type = std::expected<void, from_utf8_error>;

            auto       it       = std::ranges::begin(range);
            const auto sentinel = std::ranges::end(range);

            std::uint32_t state       = impl::utf8::dfa::state::accept;
            std::size_t   valid_up_to = 0;

            std::uint32_t current_code_point;

            for (std::size_t index = 0; it != sentinel; ++index, ++it)
            {
                const char8_t current_code_unit = std::bit_cast<char8_t>(*it);

                const std::uint32_t type = impl::utf8::dfa::character_class_from_byte[current_code_unit];

                current_code_point = (state != impl::utf8::dfa::state::accept) ? (current_code_unit & 0x3FU) | (current_code_point << 6U)
                                                                               : (0xFFU >> type) & (current_code_unit);

                const std::uint32_t previous_state = state;
                state                              = impl::utf8::dfa::state_transition_table[state + type];

                if (state == impl::utf8::dfa::state::reject)
                {
                    const std::size_t invalid_code_units_length = index - valid_up_to + 1uz;

                    const std::uint8_t error_length =
                        impl::utf8::get_error_length_from_invalid_code_units_length(static_cast<std::uint8_t>(invalid_code_units_length));

                    const utf8_error_code error_code = impl::utf8::get_error_code(previous_state, type);

                    return expected_type{
                        std::unexpect, from_utf8_error{
                                           .valid_up_to = valid_up_to,
                                           .error = utf8_error{.length = std::optional<std::uint8_t>{std::in_place, error_length}, .code = error_code}
                                       }
                    };
                }

                if (state == impl::utf8::dfa::state::accept)
                {
                    valid_up_to = index + 1;

                    std::invoke(code_point_callback, uchar::from_unchecked(current_code_point));
                }
            }

            // Check if the range ended in the middle of a code point.

            if (state != impl::utf8::dfa::state::accept)
            {
                return expected_type{
                    std::unexpect,
                    from_utf8_error{
                        .valid_up_to = valid_up_to, .error = utf8_error{.length = {std::nullopt}, .code = utf8_error_code::truncated_sequence}
                    }
                };
            }

            return expected_type{};
        }

        /// @brief Lossily decodes a range of UTF-8.
        ///
        /// Decodes a range of UTF-8 while replacing invalid subsequences with `uchar::replacement_character()`.
        ///
        /// @param range Range of UTF-8 code units to lossily decode.
        ///
        /// @param code_point_callback Callback function called with every decoded code point, including the replacement characters.
        /// It should have exactly one parameter of type `upp::uchar`.
        ///
        /// @see decode_range, decode_range_unchecked, validate_range
        ///
        template<std::ranges::input_range Range, std::invocable<char_type> CodePointCallback>
            requires is_code_unit_range<Range>
        static constexpr void decode_range_lossy(Range&& range, const CodePointCallback& code_point_callback)
        {
            auto       it       = std::ranges::begin(range);
            const auto sentinel = std::ranges::end(range);

            std::uint32_t state = impl::utf8::dfa::state::accept;

            std::uint32_t current_code_point;

            std::uint8_t code_units_since_last_state_accept = 1;

            // Reuse the previous code unit due to an error that happened.
            // Note: there is no error under which multiple code units would need to be reused.
            bool reuse_previous_code_unit = false;

            char8_t current_code_unit;

            for (; reuse_previous_code_unit || it != sentinel; ++code_units_since_last_state_accept)
            {
                if (!reuse_previous_code_unit)
                {
                    current_code_unit = std::bit_cast<char8_t>(*it);
                    ++it;
                }
                else
                    reuse_previous_code_unit = false;

                const std::uint32_t type = impl::utf8::dfa::character_class_from_byte[current_code_unit];

                current_code_point = (state != impl::utf8::dfa::state::accept) ? (current_code_unit & 0x3FU) | (current_code_point << 6U)
                                                                               : (0xFFU >> type) & (current_code_unit);

                state = impl::utf8::dfa::state_transition_table[state + type];

                if (state == impl::utf8::dfa::state::reject)
                {
                    const std::uint8_t error_length = impl::utf8::get_error_length_from_invalid_code_units_length(code_units_since_last_state_accept);

                    std::invoke(code_point_callback, uchar::replacement_character());

                    if (error_length < code_units_since_last_state_accept)
                        reuse_previous_code_unit = true;

                    state                              = impl::utf8::dfa::state::accept;
                    code_units_since_last_state_accept = 0;
                }
                else if (state == impl::utf8::dfa::state::accept)
                {
                    code_units_since_last_state_accept = 0;

                    std::invoke(code_point_callback, uchar::from_unchecked(current_code_point));
                }
            }

            // Check if the range ended in the middle of a code point.

            if (state != impl::utf8::dfa::state::accept)
            {
                std::invoke(code_point_callback, uchar::replacement_character());
            }
        }

        /// @brief Decodes a range of UTF-8 without error checking.
        ///
        /// @param range Range of UTF-8 code units to decode.
        ///
        /// @param code_point_callback Callback function called with every decoded code point.
        /// It should have exactly one parameter of type `upp::uchar`.
        ///
        /// @see decode_range, decode_range_lossy, validate_range
        ///
        template<std::ranges::input_range Range, std::invocable<char_type> CodePointCallback>
            requires is_code_unit_range<Range>
        static constexpr void decode_range_unchecked(Range&& range, const CodePointCallback& code_point_callback)
        {
            auto       it       = std::ranges::begin(range);
            const auto sentinel = std::ranges::end(range);

            std::uint32_t state = impl::utf8::dfa::state::accept;
            std::uint32_t current_code_point;

            for (; it != sentinel; ++it)
            {
                const char8_t current_code_unit = std::bit_cast<char8_t>(*it);

                std::uint32_t type = impl::utf8::dfa::character_class_from_byte[current_code_unit];

                current_code_point = (state != impl::utf8::dfa::state::accept) ? (current_code_unit & 0x3FU) | (current_code_point << 6U)
                                                                               : (0xFFU >> type) & (current_code_unit);

                state = impl::utf8::dfa::state_transition_table[state + type];

                if (state == impl::utf8::dfa::state::accept)
                {
                    std::invoke(code_point_callback, uchar::from_unchecked(current_code_point));
                }
            }
        }

        /// @brief Decodes a single code point from a trusted UTF-8 code unit sequence.
        ///
        /// @param it A dereferenceable iterator pointing to the beginning of a valid and complete UTF-8 encoded code point.
        ///
        /// @return A `std::ranges::in_value_result<It, char_type>` containing the decoded code point in `value`
        ///         and an iterator in `in` positioned immediately after the consumed code units.
        ///
        template<std::input_iterator It>
            requires is_code_unit_type<std::remove_cvref_t<std::iter_reference_t<It>>>
        [[nodiscard]] static constexpr std::ranges::in_value_result<It, char_type> decode_char_unsafe(It it)
        {
            const char8_t first_code_unit = std::bit_cast<char8_t>(*it);
            ++it;

            std::uint32_t type = impl::utf8::dfa::character_class_from_byte[first_code_unit];

            std::uint32_t current_code_point = (0xFFU >> type) & (first_code_unit);

            std::uint32_t state = impl::utf8::dfa::state_transition_table[type];

            while (state != impl::utf8::dfa::state::accept)
            {
                const char8_t current_code_unit = std::bit_cast<char8_t>(*it);
                ++it;

                type = impl::utf8::dfa::character_class_from_byte[current_code_unit];

                current_code_point = (current_code_unit & 0x3FU) | (current_code_point << 6U);

                state = impl::utf8::dfa::state_transition_table[state + type];
            }

            return {.in = std::move(it), .value = uchar::from_unchecked(current_code_point)};
        }
    };

    /// @copydoc encoding_traits
    ///
    /// @headerfile "" <uni-cpp/encoding.hpp>
    ///
    template<>
    struct encoding_traits<encoding::utf16>
    {
        /// Tag type for the UTF-16 encoding.
        using encoding_tag_type = utf16_tag_t;

        /// The uni-cpp type for storing code points of a given encoding.
        using char_type = uchar;

        /// Built-in integral type for storing code units of a given encoding.
        using default_code_unit_type = char16_t;

        /// @brief Error type describing a decoding error in incremental decoding.
        ///
        /// @see from_error_type
        ///
        using error_type = utf16_error;

        /// @brief Error type describing a decoding failure when processing a full input sequence, including position.
        ///
        /// @see error_type
        ///
        using from_error_type = from_utf16_error;

        /// Instance of the UTF-16 encoding tag.
        static constexpr encoding_tag_type encoding_tag{};

        /// `true` for [variable-width encodings](https://en.wikipedia.org/wiki/Variable-length_encoding), otherwise `false`.
        static constexpr bool is_variable_width = true;

        /// `true` iff type `T` could be used as a code unit type for the UTF-16 encoding.
        template<typename T>
        static constexpr bool is_code_unit_type = integral_nonbool<T> && sizeof(T) == sizeof(default_code_unit_type);

        /// `true` iff type `R` is an input range of UTF-16 code units.
        template<typename R>
        static constexpr bool is_code_unit_range = std::ranges::input_range<R> && is_code_unit_type<ranges::impl::conditional_range_elem_t<R>>;

        /// @brief Returns a range of UTF-16 code units representing the character @p ch.
        ///
        /// @return `ch.encode_as_utf16()`
        ///
        [[nodiscard]] static constexpr auto encode_char(char_type ch) noexcept { return ch.encode_as_utf16(); }

        /// @brief Validates a range of UTF-16.
        ///
        /// @param range Range of UTF-16 code units to verify.
        ///
        /// @param code_unit_callback Callback function called with every code unit of the range (unless the range is invalid UTF-16).
        /// It should have exactly one parameter of type `char16_t`.
        /// This makes it possible to use this function with single-pass ranges while also getting the code units out of that range.
        ///
        /// @return `std::expected<void, from_utf16_error>` containing: `void` if the range is valid UTF-16, otherwise `from_utf16_error`.
        ///
        /// @see decode_range, decode_range_lossy, decode_range_unchecked
        ///
        template<std::ranges::input_range Range, std::invocable<default_code_unit_type> CodeUnitCallback>
            requires is_code_unit_range<Range>
        [[nodiscard]] static constexpr std::expected<void, from_error_type> validate_range(Range&& range, const CodeUnitCallback& code_unit_callback)
        {
            using expected_type = std::expected<void, from_utf16_error>;

            auto       it       = std::ranges::begin(range);
            const auto sentinel = std::ranges::end(range);

            std::size_t index = 0;

            while (it != sentinel)
            {
                const std::size_t valid_up_to = index;

                const char16_t first_code_unit = std::bit_cast<char16_t>(*it);
                ++index, ++it;

                std::invoke(code_unit_callback, first_code_unit);

                if (impl::utf16::is_surrogate(first_code_unit))
                {
                    if (first_code_unit >= 0xDC00U)
                    {
                        return expected_type{
                            std::unexpect, from_utf16_error{
                                               .valid_up_to = valid_up_to,
                                               .error       = utf16_error{
                                                   .length = std::optional<std::uint8_t>{std::in_place, std::uint8_t{1}},
                                                   .code   = utf16_error_code::unpaired_low_surrogate
                                               }
                                           }
                        };
                    }

                    if (it == sentinel)
                    {
                        return expected_type{
                            std::unexpect, from_utf16_error{
                                               .valid_up_to = valid_up_to,
                                               .error       = utf16_error{.length = {std::nullopt}, .code = utf16_error_code::unpaired_high_surrogate}
                                           }
                        };
                    }

                    const char16_t second_code_unit = std::bit_cast<char16_t>(*it);
                    ++index, ++it;

                    if (second_code_unit < 0xDC00U || second_code_unit > 0xDFFFU)
                    {
                        return expected_type{
                            std::unexpect, from_utf16_error{
                                               .valid_up_to = valid_up_to,
                                               .error       = utf16_error{
                                                   .length = std::optional<std::uint8_t>{std::in_place, std::uint8_t{1}},
                                                   .code   = utf16_error_code::unpaired_high_surrogate
                                               }
                                           }
                        };
                    }

                    std::invoke(code_unit_callback, second_code_unit);
                }
            }

            return expected_type{};
        }

        /// @brief Validates a range of UTF-16.
        ///
        /// @param range Range of UTF-16 code units to verify.
        ///
        /// @return `std::expected<void, from_utf16_error>` containing: `void` if the range is valid UTF-16, otherwise `from_utf16_error`.
        ///
        /// @see decode_range, decode_range_lossy, decode_range_unchecked
        ///
        template<std::ranges::input_range Range>
            requires is_code_unit_range<Range>
        [[nodiscard]] static constexpr std::expected<void, from_error_type> validate_range(Range&& range)
        {
            return validate_range(std::forward<Range>(range), [](char16_t) static {});
        }

        /// @brief Decodes a range of UTF-16 with error checking.
        ///
        /// @param range Range of UTF-16 code units to decode.
        ///
        /// @param code_point_callback Callback function called with every decoded code point.
        /// It should have exactly one parameter of type `upp::uchar`.
        ///
        /// @return `std::expected<void, from_utf16_error>` containing: `void` if no error occurs, otherwise `from_utf16_error`.
        ///
        /// @see decode_range_lossy, decode_range_unchecked, validate_range
        ///
        template<std::ranges::input_range Range, std::invocable<char_type> CodePointCallback>
            requires is_code_unit_range<Range>
        [[nodiscard]] static constexpr std::expected<void, from_error_type> decode_range(Range&& range, const CodePointCallback& code_point_callback)
        {
            using expected_type = std::expected<void, from_utf16_error>;

            auto       it       = std::ranges::begin(range);
            const auto sentinel = std::ranges::end(range);

            std::size_t index = 0;

            while (it != sentinel)
            {
                const std::size_t valid_up_to = index;

                const char16_t first_code_unit = std::bit_cast<char16_t>(*it);
                ++index, ++it;

                if (impl::utf16::is_surrogate(first_code_unit))
                {
                    if (first_code_unit >= 0xDC00U)
                    {
                        return expected_type{
                            std::unexpect, from_utf16_error{
                                               .valid_up_to = valid_up_to,
                                               .error       = utf16_error{
                                                   .length = std::optional<std::uint8_t>{std::in_place, std::uint8_t{1}},
                                                   .code   = utf16_error_code::unpaired_low_surrogate
                                               }
                                           }
                        };
                    }

                    if (it == sentinel)
                    {
                        return expected_type{
                            std::unexpect, from_utf16_error{
                                               .valid_up_to = valid_up_to,
                                               .error       = utf16_error{.length = {std::nullopt}, .code = utf16_error_code::unpaired_high_surrogate}
                                           }
                        };
                    }

                    const char16_t second_code_unit = std::bit_cast<char16_t>(*it);
                    ++index, ++it;

                    if (second_code_unit < 0xDC00U || second_code_unit > 0xDFFFU)
                    {
                        return expected_type{
                            std::unexpect, from_utf16_error{
                                               .valid_up_to = valid_up_to,
                                               .error       = utf16_error{
                                                   .length = std::optional<std::uint8_t>{std::in_place, std::uint8_t{1}},
                                                   .code   = utf16_error_code::unpaired_high_surrogate
                                               }
                                           }
                        };
                    }

                    std::uint32_t code_point =
                        ((static_cast<std::uint32_t>(first_code_unit & 0x3FFU) << 10U) | static_cast<std::uint32_t>(second_code_unit & 0x3FFU)) +
                        0x10'000U;

                    std::invoke(code_point_callback, uchar::from_unchecked(code_point));
                }
                else
                {
                    std::invoke(code_point_callback, uchar::from_unchecked(static_cast<std::uint32_t>(first_code_unit)));
                }
            }

            return expected_type{};
        }

        /// @brief Lossily decodes a range of UTF-16.
        ///
        /// Decodes a range of UTF-16 while replacing invalid subsequences with `uchar::replacement_character()`.
        ///
        /// @param range Range of UTF-16 code units to lossily decode.
        ///
        /// @param code_point_callback Callback function called with every decoded code point, including the replacement characters.
        /// It should have exactly one parameter of type `upp::uchar`.
        ///
        /// @see decode_range, decode_range_unchecked, validate_range
        ///
        template<std::ranges::input_range Range, std::invocable<char_type> CodePointCallback>
            requires is_code_unit_range<Range>
        static constexpr void decode_range_lossy(Range&& range, const CodePointCallback& code_point_callback)
        {
            auto       it       = std::ranges::begin(range);
            const auto sentinel = std::ranges::end(range);

            // Reuse the previous code unit due to an error that happened.
            bool reuse_previous_code_unit = false;

            char16_t previous_code_unit;

            while (reuse_previous_code_unit || it != sentinel)
            {
                char16_t first_code_unit;

                if (!reuse_previous_code_unit)
                {
                    first_code_unit = std::bit_cast<char16_t>(*it);
                    ++it;
                }
                else
                {
                    first_code_unit          = previous_code_unit;
                    reuse_previous_code_unit = false;
                }

                if (impl::utf16::is_surrogate(first_code_unit))
                {
                    if (first_code_unit >= 0xDC00U)
                    {
                        std::invoke(code_point_callback, uchar::replacement_character());
                        continue;
                    }

                    if (it == sentinel)
                    {
                        std::invoke(code_point_callback, uchar::replacement_character());
                        break;
                    }

                    const char16_t second_code_unit = std::bit_cast<char16_t>(*it);
                    ++it;

                    if (second_code_unit < 0xDC00U || second_code_unit > 0xDFFFU)
                    {
                        std::invoke(code_point_callback, uchar::replacement_character());
                        reuse_previous_code_unit = true;
                        previous_code_unit       = second_code_unit;
                        continue;
                    }

                    std::uint32_t code_point =
                        ((static_cast<std::uint32_t>(first_code_unit & 0x3FFU) << 10U) | static_cast<std::uint32_t>(second_code_unit & 0x3FFU)) +
                        0x10'000U;

                    std::invoke(code_point_callback, uchar::from_unchecked(code_point));
                }
                else
                {
                    std::invoke(code_point_callback, uchar::from_unchecked(static_cast<std::uint32_t>(first_code_unit)));
                }
            }
        }

        /// @brief Decodes a range of UTF-16 without error checking.
        ///
        /// @param range Range of UTF-16 code units to decode.
        ///
        /// @param code_point_callback Callback function called with every decoded code point.
        /// It should have exactly one parameter of type `upp::uchar`.
        ///
        /// @see decode_range, decode_range_lossy, validate_range
        ///
        template<std::ranges::input_range Range, std::invocable<char_type> CodePointCallback>
            requires is_code_unit_range<Range>
        static constexpr void decode_range_unchecked(Range&& range, const CodePointCallback& code_point_callback)
        {
            auto       it       = std::ranges::begin(range);
            const auto sentinel = std::ranges::end(range);

            while (it != sentinel)
            {
                const char16_t first_code_unit = std::bit_cast<char16_t>(*it);
                ++it;

                if (impl::utf16::is_surrogate(first_code_unit))
                {
                    const char16_t second_code_unit = std::bit_cast<char16_t>(*it);
                    ++it;

                    std::uint32_t code_point =
                        ((static_cast<std::uint32_t>(first_code_unit & 0x3FFU) << 10U) | static_cast<std::uint32_t>(second_code_unit & 0x3FFU)) +
                        0x10'000;

                    std::invoke(code_point_callback, uchar::from_unchecked(code_point));
                }
                else
                    std::invoke(code_point_callback, uchar::from_unchecked(static_cast<std::uint32_t>(first_code_unit)));
            }
        }

        /// @brief Decodes a single code point from a trusted UTF-16 code unit sequence.
        ///
        /// @param it A dereferenceable iterator pointing to the beginning of a valid and complete UTF-16 encoded code point.
        ///
        /// @return A `std::ranges::in_value_result<It, char_type>` containing the decoded code point in `value`
        ///         and an iterator in `in` positioned immediately after the consumed code units.
        ///
        template<std::input_iterator It>
            requires is_code_unit_type<std::remove_cvref_t<std::iter_reference_t<It>>>
        [[nodiscard]] static constexpr std::ranges::in_value_result<It, char_type> decode_char_unsafe(It it)
        {
            const char16_t first_code_unit = std::bit_cast<char16_t>(*it);
            ++it;

            if (impl::utf16::is_high_surrogate(first_code_unit))
            {
                const char16_t second_code_unit = std::bit_cast<char16_t>(*it);
                ++it;

                const std::uint32_t code_point = impl::utf16::decode_valid_surrogate_pair(first_code_unit, second_code_unit);

                return {.in = std::move(it), .value = uchar::from_unchecked(code_point)};
            }
            else
                return {.in = std::move(it), .value = uchar::from_unchecked(static_cast<std::uint32_t>(first_code_unit))};
        }
    };

    /// @copydoc encoding_traits
    ///
    /// @headerfile "" <uni-cpp/encoding.hpp>
    ///
    template<>
    struct encoding_traits<encoding::utf32>
    {
        /// Tag type for the UTF-32 encoding.
        using encoding_tag_type = utf32_tag_t;

        /// The uni-cpp type for storing code points of a given encoding.
        using char_type = uchar;

        /// Built-in integral type for storing code units of a given encoding.
        using default_code_unit_type = char32_t;

        /// @brief Error type describing a decoding error in incremental decoding.
        ///
        /// @see from_error_type
        ///
        using error_type = utf32_error;

        /// @brief Error type describing a decoding failure when processing a full input sequence, including position.
        ///
        /// @see error_type
        ///
        using from_error_type = from_utf32_error;

        /// Instance of the UTF-32 encoding tag.
        static constexpr encoding_tag_type encoding_tag{};

        /// `true` for [variable-width encodings](https://en.wikipedia.org/wiki/Variable-length_encoding), otherwise `false`.
        static constexpr bool is_variable_width = false;

        /// `true` iff type `T` could be used as a code unit type for the UTF-32 encoding.
        template<typename T>
        static constexpr bool is_code_unit_type = integral_nonbool<T> && sizeof(T) == sizeof(default_code_unit_type);

        /// `true` iff type `R` is an input range of UTF-32 code units.
        template<typename R>
        static constexpr bool is_code_unit_range = std::ranges::input_range<R> && is_code_unit_type<ranges::impl::conditional_range_elem_t<R>>;

        /// @brief Returns a single-element code unit range representing the character @p ch encoded in UTF-32.
        ///
        /// @return `std::ranges::single_view<char32_t>`
        ///
        [[nodiscard]] static constexpr auto encode_char(char_type ch) noexcept
        {
            return std::ranges::single_view<default_code_unit_type>{std::bit_cast<default_code_unit_type>(ch.value())};
        }

        /// @brief Validates a range of UTF-32.
        ///
        /// @param range Range of UTF-32 code units to verify.
        ///
        /// @param code_unit_callback Callback function called with every code unit of the range (unless the range is invalid UTF-32).
        /// It should have exactly one parameter of type `char32_t`.
        /// This makes it possible to use this function with single-pass ranges while also getting the code units out of that range.
        ///
        /// @return `std::expected<void, from_utf32_error>` containing: `void` if the range is valid UTF-32, otherwise `from_utf32_error`.
        ///
        /// @see decode_range, decode_range_lossy, decode_range_unchecked
        ///
        template<std::ranges::input_range Range, std::invocable<default_code_unit_type> CodeUnitCallback>
            requires is_code_unit_range<Range>
        [[nodiscard]] static constexpr std::expected<void, from_error_type> validate_range(Range&& range, const CodeUnitCallback& code_unit_callback)
        {
            using expected_type = std::expected<void, from_utf32_error>;

            auto       it       = std::ranges::begin(range);
            const auto sentinel = std::ranges::end(range);

            std::size_t index = 0;

            for (; it != sentinel; ++index, ++it)
            {
                const std::uint32_t code_unit = std::bit_cast<std::uint32_t>(*it);

                if (!is_valid_usv(code_unit))
                {
                    if (code_unit > impl::max_usv)
                    {
                        return expected_type{
                            std::unexpect, from_utf32_error{.valid_up_to = index, .error = utf32_error{.code = utf32_error_code::out_of_range}}
                        };
                    }
                    else
                    {
                        return expected_type{
                            std::unexpect, from_utf32_error{.valid_up_to = index, .error = utf32_error{.code = utf32_error_code::encoded_surrogate}}
                        };
                    }
                }

                std::invoke(code_unit_callback, std::bit_cast<char32_t>(code_unit));
            }

            return expected_type{};
        }

        /// @brief Validates a range of UTF-32.
        ///
        /// @param range Range of UTF-32 code units to verify.
        ///
        /// @return `std::expected<void, from_utf32_error>` containing: `void` if the range is valid UTF-32, otherwise `from_utf32_error`.
        ///
        /// @see decode_range, decode_range_lossy, decode_range_unchecked
        ///
        template<std::ranges::input_range Range>
            requires is_code_unit_range<Range>
        [[nodiscard]] static constexpr std::expected<void, from_error_type> validate_range(Range&& range)
        {
            return validate_range(std::forward<Range>(range), [](char32_t) static {});
        }

        /// @brief Decodes a range of UTF-32 with error checking.
        ///
        /// @param range Range of UTF-32 code units to decode.
        ///
        /// @param code_point_callback Callback function called with every decoded code point.
        /// It should have exactly one parameter of type `upp::uchar`.
        ///
        /// @return `std::expected<void, from_utf32_error>` containing: `void` if no error occurs, otherwise `from_utf32_error`.
        ///
        /// @see decode_range_lossy, decode_range_unchecked, validate_range
        ///
        template<std::ranges::input_range Range, std::invocable<char_type> CodePointCallback>
            requires is_code_unit_range<Range>
        [[nodiscard]] static constexpr std::expected<void, from_error_type> decode_range(Range&& range, const CodePointCallback& code_point_callback)
        {
            using expected_type = std::expected<void, from_utf32_error>;

            auto       it       = std::ranges::begin(range);
            const auto sentinel = std::ranges::end(range);

            std::size_t index = 0;

            for (; it != sentinel; ++index, ++it)
            {
                const std::uint32_t code_unit = std::bit_cast<std::uint32_t>(*it);

                const std::expected<uchar, utf32_error> code_point = uchar::from(code_unit);

                if (!code_point.has_value())
                {
                    return expected_type{std::unexpect, from_utf32_error{.valid_up_to = index, .error = code_point.error()}};
                }

                std::invoke(code_point_callback, *code_point);
            }

            return expected_type{};
        }

        /// @brief Lossily decodes a range of UTF-32.
        ///
        /// Decodes a range of UTF-32 while replacing invalid code units with `uchar::replacement_character()`.
        ///
        /// @param range Range of UTF-32 code units to lossily decode.
        ///
        /// @param code_point_callback Callback function called with every decoded code point, including the replacement characters.
        /// It should have exactly one parameter of type `upp::uchar`.
        ///
        /// @see decode_range, decode_range_unchecked, validate_range
        ///
        template<std::ranges::input_range Range, std::invocable<char_type> CodePointCallback>
            requires is_code_unit_range<Range>
        static constexpr void decode_range_lossy(Range&& range, const CodePointCallback& code_point_callback)
        {
            auto       it       = std::ranges::begin(range);
            const auto sentinel = std::ranges::end(range);

            for (; it != sentinel; ++it)
            {
                const uchar code_point = uchar::from_lossy(std::bit_cast<std::uint32_t>(*it));

                std::invoke(code_point_callback, code_point);
            }
        }

        /// @brief Decodes a range of UTF-32 without error checking.
        ///
        /// @param range Range of UTF-32 code units to decode.
        ///
        /// @param code_point_callback Callback function called with every decoded code point.
        /// It should have exactly one parameter of type `upp::uchar`.
        ///
        /// @see decode_range, decode_range_lossy, validate_range
        ///
        template<std::ranges::input_range Range, std::invocable<char_type> CodePointCallback>
            requires is_code_unit_range<Range>
        static constexpr void decode_range_unchecked(Range&& range, const CodePointCallback& code_point_callback)
        {
            auto       it       = std::ranges::begin(range);
            const auto sentinel = std::ranges::end(range);

            for (; it != sentinel; ++it)
            {
                const auto code_point = uchar::from_unchecked(std::bit_cast<std::uint32_t>(*it));

                std::invoke(code_point_callback, code_point);
            }
        }

        /// @brief Decodes a single code point from a trusted UTF-32 code unit sequence.
        ///
        /// @param it A dereferenceable iterator pointing to a valid UTF-32 code unit.
        ///
        /// @return A `std::ranges::in_value_result<It, char_type>` containing the decoded code point in `value`
        ///         and an iterator in `in` positioned immediately after the consumed code unit.
        ///
        template<std::input_iterator It>
            requires is_code_unit_type<std::remove_cvref_t<std::iter_reference_t<It>>>
        [[nodiscard]] static constexpr std::ranges::in_value_result<It, char_type> decode_char_unsafe(It it)
        {
            const auto ch = uchar::from_unchecked(std::bit_cast<std::uint32_t>(*it));
            ++it;

            return {.in = std::move(it), .value = ch};
        }
    };

    /// @brief Identifies types that could be used as a code unit type for a given encoding.
    ///
    /// Checks whether type `T` is a code unit type and is the appropriate size for the specified encoding.
    /// For example, `char`, `char8_t` and `std::uint8_t` all satisfy `code_unit_type_for<upp::encoding::ascii>`,
    /// but `char16_t` and `std::uint32_t` do not, because they are not the proper size for the ASCII encoding.
    ///
    /// To check if type `T` is a code unit type for any encoding, use @ref upp::code_unit_type "code_unit_type" instead.
    ///
    /// @headerfile "" <uni-cpp/encoding.hpp>
    ///
    template<typename T, encoding Encoding>
    concept code_unit_type_for = encoding_traits<Encoding>::template is_code_unit_type<T>;

    /// @brief Identifies types that could be used as a code unit type for some encoding.
    ///
    /// Identifies types that could be used as a code unit type for ASCII, UTF-8, UTF-16 or UTF-32.
    /// For example, `char`, `char16_t`, `std::uint32_t` etc. all satisfy this concept, but `std::uint64_t`
    /// does not, because it's not a code unit type for any encoding.
    ///
    /// To check if type `T` is a code unit type for a specific encoding, use @ref upp::code_unit_type_for "code_unit_type_for" instead.
    ///
    /// @headerfile "" <uni-cpp/encoding.hpp>
    ///
    template<typename T>
    concept code_unit_type = integral_nonbool<T> && (sizeof(T) == 1uz || sizeof(T) == 2uz || sizeof(T) == 4uz);

    namespace impl
    {
        template<std::integral T, encoding SourceEncoding, encoding TargetEncoding>
            requires unicode_encoding<SourceEncoding> && unicode_encoding<TargetEncoding>
        inline constexpr T utf_transcoding_upper_bound_size_hint_factor = []() {
            // Each line after the "|||" has every case written out. The number in the parentheses is the calculated transcoding factor.
            // For a given source encoding and target encoding pair, the greatest transcoding factor is always chosen.
            //
            // From UTF-8:
            //     1. to UTF-8:  1    |||    1 -> 1 (1)    or    2 -> 2 ( 1 )    or    3 -> 3 ( 1 )    or    4 -> 4 (1)
            //     2. to UTF-16: 1    |||    1 -> 1 (1)    or    2 -> 1 (1/2)    or    3 -> 1 (1/3)    or    4 -> 2 (1/2)
            //     3. to UTF-32: 1    |||    1 -> 1 (1)    or    2 -> 1 (1/2)    or    3 -> 1 (1/3)    or    4 -> 1 (1/4)
            //
            // From UTF-16:
            //     4. to UTF-8:  3    |||    1 -> 1 (1)    or    1 -> 2 ( 2 )    or    1 -> 3 (3)    or    2 -> 4 (2)
            //     5. to UTF-16: 1    |||    1 -> 1 (1)    or    2 -> 2 ( 1 )
            //     6. to UTF-32: 1    |||    1 -> 1 (1)    or    2 -> 1 (1/2)
            //
            // From UTF-32:
            //     7. to UTF-8:  4    |||    1 -> 1 (1)    or    1 -> 2 (2)    or    1 -> 3 (3)    or    1 -> 4 (4)
            //     8. to UTF-16: 2    |||    1 -> 1 (1)    or    1 -> 2 (2)
            //     9. to UTF-32: 1    |||    1 -> 1 (1)

            if constexpr (SourceEncoding == TargetEncoding || TargetEncoding == encoding::utf32 ||
                          SourceEncoding == encoding::utf8) // 1, 2, 3, 5, 6, 9
                return 1;
            else if constexpr (SourceEncoding == encoding::utf16) // 4
                return 3;
            else if constexpr (TargetEncoding == encoding::utf8) // 7
                return 4;
            else if constexpr (TargetEncoding == encoding::utf16) // 8
                return 2;
        }();

        template<std::integral T, encoding SourceEncoding, encoding TargetEncoding>
            requires unicode_encoding<SourceEncoding> && unicode_encoding<TargetEncoding>
        inline constexpr T utf_transcoding_lower_bound_size_hint_divisor = []() {
            // Look at all the cases written above. This time we choose the smallest factor.
            //
            // We write the factor as a fraction and we use the divisor as the result.
            // The dividend is 1 in all cases so there is no need to have a query for it.
            //
            // From UTF-8:
            //     1. to UTF-8:  1 (1/1)
            //     2. to UTF-16: 3 (1/3)
            //     3. to UTF-32: 4 (1/4)
            //
            // From UTF-16:
            //     4. to UTF-8:  1 (1/1)
            //     5. to UTF-16: 1 (1/1)
            //     6. to UTF-32: 2 (1/2)
            //
            // From UTF-32:
            //     7. to UTF-8:  1 (1/1)
            //     8. to UTF-16: 1 (1/1)
            //     9. to UTF-32: 1 (1/1)

            return utf_transcoding_upper_bound_size_hint_factor<T, TargetEncoding, SourceEncoding>;
        }();
    } // namespace impl
} // namespace upp

#ifdef _MSC_VER
#pragma warning(pop)
#endif

#endif // UNI_CPP_ENCODING_HPP