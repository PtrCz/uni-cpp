#ifndef UNI_CPP_IMPL_STRING_STRING_HPP
#define UNI_CPP_IMPL_STRING_STRING_HPP

/// @file
///
/// @brief Class definitions of string types
///

#include "../../uchar.hpp"
#include "../../encoding.hpp"

#include "../ranges/base.hpp"
#include "../ranges/approximately_sized_range.hpp"
#include "../ranges/valid_code_unit_range.hpp"
#include "../ranges/cast_code_units_to.hpp"
#include "../ranges/transcode.hpp"

#include "fwd.hpp"
#include "code_units_t.hpp"
#include "char_indices.hpp"
#include "string_literal.hpp"
#include "container.hpp"
#include "invalid_char_boundary.hpp"

#include <type_traits>
#include <memory>
#include <span>
#include <expected>
#include <ranges>
#include <utility>
#include <concepts>
#include <string_view>
#include <limits>
#include <bit>

namespace upp
{
    namespace impl
    {
        struct from_container_t
        {
            explicit constexpr from_container_t() noexcept = default;
        };

        inline constexpr from_container_t from_container{};
    } // namespace impl

    template<string_compatible_container<encoding::ascii> Container>
    class basic_ascii_string
    {
    public:
        static constexpr encoding encoding_value = encoding::ascii;

        using traits_type        = encoding_traits<encoding::ascii>;
        using container_type     = Container;
        using size_type          = Container::size_type;
        using code_unit_type     = Container::value_type;
        using char_type          = ascii_char;
        using code_unit_iterator = Container::const_iterator;

    public:
        /// @brief Default constructor. Constructs an empty string.
        ///
        constexpr basic_ascii_string() noexcept(std::is_nothrow_default_constructible_v<container_type>)
            : m_container()
        {
        }

        /// @brief Copy constructor. Constructs the string with a copy of the contents of `other`.
        ///
        constexpr basic_ascii_string(const basic_ascii_string& other) noexcept(std::is_nothrow_copy_constructible_v<container_type>)
            : m_container{other.m_container}
        {
        }

        /// @brief Move constructor. Constructs the string with the contents of `other` using move semantics.
        ///
        /// After the move, `other` is **guaranteed** to be empty.
        ///
        /// @internal
        ///
        /// > **Internal note:** The move constructor **must** clear `other` after the move construction, otherwise
        /// > (by the standard) `other` could have garbage data in it, including invalid ASCII (which violates the invariants).
        /// > It doesn't cost us anything to state this guarantee in the public API.
        ///
        /// @endinternal
        ///
        constexpr basic_ascii_string(basic_ascii_string&& other) noexcept(std::is_nothrow_move_constructible_v<container_type>)
            : m_container{std::move(other.m_container)}
        {
            other.clear();
        }

        /// @brief Constructs an empty string with the given allocator.
        ///
        /// @param alloc is used as the allocator.
        ///
        /// @note This constructor participates in overload resolution only if the underlying container type
        /// is allocator-aware and `std::uses_allocator_v<container_type, Allocator>` is `true`.
        ///
        template<typename Allocator>
            requires std::uses_allocator_v<container_type, Allocator>
        explicit constexpr basic_ascii_string(const Allocator& alloc) noexcept(std::is_nothrow_constructible_v<container_type, const Allocator&>)
            : m_container{alloc}
        {
        }

        /// @brief Copy constructor. Constructs the string with a copy of the contents of `other`.
        ///
        /// @param alloc is used as the allocator.
        ///
        /// @note This constructor participates in overload resolution only if the underlying container type
        /// is allocator-aware and `std::uses_allocator_v<container_type, Allocator>` is `true`.
        ///
        template<typename Allocator>
            requires std::uses_allocator_v<container_type, Allocator>
        constexpr basic_ascii_string(const basic_ascii_string& other, const Allocator& alloc) noexcept(
            std::is_nothrow_constructible_v<container_type, const container_type&, const Allocator&>)
            : m_container{other.m_container, alloc}
        {
        }

        /// @brief Move constructor. Constructs the string with the contents of `other` using move semantics.
        ///
        /// After the move, `other` is **guaranteed** to be empty.
        ///
        /// @internal
        ///
        /// > **Internal note:** The move constructor **must** clear `other` after the move construction, otherwise
        /// > (by the standard) `other` could have garbage data in it, including invalid ASCII (which violates the invariants).
        /// > It doesn't cost us anything to state this guarantee in the public API.
        ///
        /// @endinternal
        ///
        /// @param alloc is used as the allocator.
        ///
        /// @note This constructor participates in overload resolution only if the underlying container type
        /// is allocator-aware and `std::uses_allocator_v<container_type, Allocator>` is `true`.
        ///
        template<typename Allocator>
            requires std::uses_allocator_v<container_type, Allocator>
        constexpr basic_ascii_string(basic_ascii_string&& other, const Allocator& alloc) noexcept(
            std::is_nothrow_constructible_v<container_type, container_type&&, const Allocator&>)
            : m_container{std::move(other.m_container), alloc}
        {
            other.clear();
        }

        /// @brief Constructs a `basic_ascii_string` from ASCII encoded data with error checking.
        ///
        /// @return `std::expected` containing the string on success, or an `from_ascii_error` on failure.
        ///
        /// If you are absolutely certain that `range` is valid ASCII, you can use `from_ascii_unchecked` instead.
        ///
        /// @see from_ascii_lossy, from_ascii_unchecked
        ///
        /// @tparam Range Input range of ASCII code units (character codes). Needs to satisfy `std::ranges::input_range` and
        /// `upp::ranges::code_unit_range_for<Range, upp::encoding::ascii>`.
        ///
        template<std::ranges::input_range Range>
            requires ranges::code_unit_range_for<Range, encoding::ascii>
        [[nodiscard]] static constexpr std::expected<basic_ascii_string, from_ascii_error> from_ascii(Range&& range);

        /// @brief Constructs a `basic_ascii_string` from ASCII encoded data, replacing decoding errors with `ascii_char::substitute_character()`s.
        ///
        /// @see from_ascii, from_ascii_unchecked
        ///
        /// @tparam Range Input range of ASCII code units (character codes). Needs to satisfy `std::ranges::input_range` and
        /// `upp::ranges::code_unit_range_for<Range, upp::encoding::ascii>`.
        ///
        template<std::ranges::input_range Range>
            requires ranges::code_unit_range_for<Range, encoding::ascii>
        [[nodiscard]] static constexpr basic_ascii_string from_ascii_lossy(Range&& range);

        /// @brief Constructs a `basic_ascii_string` from ASCII encoded data without error checking.
        ///
        /// @pre `range` MUST be valid ASCII.
        ///
        /// @warning If the precondition of this function isn't met, the behavior is undefined.
        /// Use `from_ascii` as a safe alternative that performs validation.
        ///
        /// @see from_ascii, from_ascii_lossy
        ///
        /// @tparam Range Input range of ASCII code units (character codes). Needs to satisfy `std::ranges::input_range` and
        /// `upp::ranges::code_unit_range_for<Range, upp::encoding::ascii>`.
        ///
        template<std::ranges::input_range Range>
            requires ranges::code_unit_range_for<Range, encoding::ascii>
        [[nodiscard]] static constexpr basic_ascii_string from_ascii_unchecked(Range&& range);

        /// @brief Copy assignment operator. Replaces the contents of this string with a copy of the contents of `other`.
        ///
        constexpr basic_ascii_string& operator=(const basic_ascii_string& other) noexcept(std::is_nothrow_copy_assignable_v<container_type>) =
            default;

        /// @brief Move assignment operator. Replaces the contents of this string with those of `other` using move semantics.
        ///
        /// After the move, `other` is **guaranteed** to be empty.
        ///
        constexpr basic_ascii_string& operator=(basic_ascii_string&& other) noexcept(std::is_nothrow_move_assignable_v<container_type>)
        {
            m_container = std::move(other.m_container);
            other.clear();

            return *this;
        }

        /// @brief Returns the allocator associated with the string.
        ///
        [[nodiscard]] constexpr decltype(auto) get_allocator() const
            requires requires(const container_type& cont) { cont.get_allocator(); }
        {
            return m_container.get_allocator();
        }

        /// @brief Equality comparison operator.
        ///
        /// @return `underlying() == other.underlying()`.
        ///
        [[nodiscard]] constexpr bool operator==(const basic_ascii_string&) const = default;

        /// @brief Returns a `const` reference to the underlying container.
        ///
        /// It is intended for interoperability with APIs that expect the underlying container as an input.
        ///
        /// @note The underlying container is not encoding-aware, so it is generally better
        /// to access string contents through this class’s API rather than directly through
        /// the underlying container.
        ///
        [[nodiscard]] constexpr const container_type& underlying() const& noexcept { return m_container; }

        /// @brief Returns the underlying container by moving it.
        ///
        /// It is intended for interoperability with APIs that expect the underlying container as an input.
        ///
        /// @note The underlying container is not encoding-aware, so it is generally better
        /// to access string contents through this class’s API rather than directly through
        /// the underlying container.
        ///
        [[nodiscard]] constexpr container_type underlying() &&
        {
            struct clear_on_exit
            {
                constexpr ~clear_on_exit() { cont.clear(); }

                container_type& cont;
            } guard{m_container};

            return container_type{std::move(m_container)};
        }

        /// @brief Returns a view of the underlying code units.
        ///
        [[nodiscard]] constexpr auto code_units() const noexcept
        {
            return impl::make_code_units_t<Container, encoding::ascii>(
                std::ranges::subrange<code_unit_iterator>{m_container.begin(), m_container.end()});
        }

        /// @brief Returns a range of @ref upp::ascii_char "ascii_chars" of this string.
        ///
        /// @par Example
        ///
        /// @code{.cpp}
        ///
        /// auto hey = "Hey"_as;
        ///
        /// auto chars = hey.chars();
        ///
        /// assert(chars[0] == 'H'_ac);
        /// assert(chars[1] == 'e'_ac);
        /// assert(chars[2] == 'y'_ac);
        ///
        /// @endcode
        ///
        [[nodiscard]] constexpr auto chars() const noexcept { return views::decode_valid_ascii(code_units()); }

        /// @brief Returns a range of @ref upp::ascii_char "ascii_chars" of this string, and their offsets.
        ///
        /// @par Example
        ///
        /// @code{.cpp}
        ///
        /// for (const auto& [offset, character] : "Hey"_as.char_indices())
        /// {
        ///     std::println("{}: {}", char{character.value()}, offset);
        /// }
        ///
        /// // Output:
        ///
        /// // H: 0
        /// // e: 1
        /// // y: 2
        ///
        /// @endcode
        ///
        [[nodiscard]] constexpr auto char_indices() const noexcept
        {
            return ranges::impl::char_indices_view<Container, encoding::ascii>{code_units()};
        }

        /// @brief Returns the maximum number of characters the string is able to hold due to system or library implementation limitations.
        ///
        [[nodiscard]] constexpr size_type max_size() const noexcept
            requires reservable_container<Container>
        {
            return m_container.max_size();
        }

        /// @brief Informs a `upp::basic_ascii_string` object of a planned change in size, so that it can manage the storage allocation efficiently.
        ///
        /// If `new_capacity` is greater than the current `capacity()`, new storage is allocated, and `capacity()` is made equal or greater than `new_capacity`.
        ///
        /// @param new_capacity Number of characters to allocate space for.
        ///
        constexpr void reserve(size_type new_capacity)
            requires reservable_container<Container>
        {
            m_container.reserve(new_capacity);
        }

        /// @brief Returns the number of characters that the string has currently allocated space for.
        ///
        [[nodiscard]] constexpr size_type capacity() const noexcept
            requires reservable_container<Container>
        {
            return m_container.capacity();
        }

        /// @brief A non-binding request to reduce unused capacity to `size()`.
        ///
        constexpr void shrink_to_fit()
            requires requires(Container& c) { c.shrink_to_fit(); }
        {
            m_container.shrink_to_fit();
        }

        /// @brief Removes all characters from the string.
        ///
        /// All pointers, references, and iterators are invalidated.
        ///
        constexpr void clear() noexcept { m_container.clear(); }

        /// @brief Appends a single character to the end of the string.
        ///
        constexpr void push_back(ascii_char ch) { push_back_code_unit(ch.value()); }

        /// @brief Appends a range of code units to the end of the string.
        ///
        /// @pre @p range must not overlap with this string. Otherwise, the behavior is undefined.
        ///
        template<ranges::valid_code_unit_range<encoding::ascii> Range>
        constexpr basic_ascii_string& append_code_units(Range&& range)
        {
            impl::csc::append_range(m_container,
                                    upp::views::cast_code_units_to<code_unit_type>(impl::csc::to_viewable_range(std::forward<Range>(range))));

            return *this;
        }

        /// @brief Appends a range of @ref upp::ascii_char "ascii_chars" to the end of the string.
        ///
        /// @pre @p range must not depend on the state of this string. Otherwise, the behavior is undefined.
        ///
        template<ranges::ascii_range Range>
        constexpr basic_ascii_string& append_chars(Range&& range)
        {
            impl::csc::append_range(m_container,
                                    upp::views::encode_as<encoding::ascii, code_unit_type>(impl::csc::to_viewable_range(std::forward<Range>(range))));

            return *this;
        }

    private:
        /// @brief Constructs the string directly from the underlying container type.
        ///
        constexpr basic_ascii_string(impl::from_container_t, const Container& other) noexcept(std::is_nothrow_copy_constructible_v<Container>)
            : m_container{other}
        {
        }

        /// @brief Constructs the string directly from the underlying container type.
        ///
        constexpr basic_ascii_string(impl::from_container_t, Container&& other) noexcept(std::is_nothrow_move_constructible_v<Container>)
            : m_container{std::move(other)}
        {
        }

        /// @brief Appends a single code unit to the end of the string.
        ///
        template<typename T>
            requires code_unit_type_for<T, encoding::ascii>
        constexpr void push_back_code_unit(T code_unit)
        {
            impl::csc::push_back(m_container, std::bit_cast<code_unit_type>(code_unit));
        }

    private:
        Container m_container;
    };

    namespace impl
    {
        /// @brief Serves as a namespace for the implementation of `basic_ustring`.
        ///
        /// The reason for this not being a `namespace` is that then we would need to `friend` all functions
        /// in it one by one. And the reason for this not being private functions in `basic_ustring` is
        /// because then all those functions would be `template`s depending on the template parameters of
        /// the `basic_ustring`, which could cause unnecessarily many template instantiations of those functions.
        ///
        class basic_ustring_impl;
    } // namespace impl

    template<encoding Encoding, string_compatible_container<Encoding> Container>
        requires unicode_encoding<Encoding>
    class basic_ustring
    {
    public:
        static constexpr encoding encoding_value = Encoding;

        using traits_type        = encoding_traits<Encoding>;
        using container_type     = Container;
        using size_type          = Container::size_type;
        using code_unit_type     = Container::value_type;
        using char_type          = uchar;
        using code_unit_iterator = Container::const_iterator;

    public:
        /// @brief Default constructor. Constructs an empty string.
        ///
        constexpr basic_ustring() noexcept(std::is_nothrow_default_constructible_v<container_type>)
            : m_container()
        {
        }

        /// @brief Copy constructor. Constructs the string with a copy of the contents of `other`.
        ///
        constexpr basic_ustring(const basic_ustring& other) noexcept(std::is_nothrow_copy_constructible_v<container_type>)
            : m_container{other.m_container}
        {
        }

        /// @brief Move constructor. Constructs the string with the contents of `other` using move semantics.
        ///
        /// After the move, `other` is **guaranteed** to be empty.
        ///
        /// @internal
        ///
        /// > **Internal note:** The move constructor **must** clear `other` after the move construction, otherwise
        /// > (by the standard) `other` could have garbage data in it, including invalid UTF (which violates the invariants).
        /// > It doesn't cost us anything to state this guarantee in the public API.
        ///
        /// @endinternal
        ///
        constexpr basic_ustring(basic_ustring&& other) noexcept(std::is_nothrow_move_constructible_v<container_type>)
            : m_container{std::move(other.m_container)}
        {
            other.clear();
        }

        /// @brief Constructs an empty string with the given allocator.
        ///
        /// @param alloc is used as the allocator.
        ///
        /// @note This constructor participates in overload resolution only if the underlying container type
        /// is allocator-aware and `std::uses_allocator_v<container_type, Allocator>` is `true`.
        ///
        template<typename Allocator>
            requires std::uses_allocator_v<container_type, Allocator>
        explicit constexpr basic_ustring(const Allocator& alloc) noexcept(std::is_nothrow_constructible_v<container_type, const Allocator&>)
            : m_container{alloc}
        {
        }

        /// @brief Copy constructor. Constructs the string with a copy of the contents of `other`.
        ///
        /// @param alloc is used as the allocator.
        ///
        /// @note This constructor participates in overload resolution only if the underlying container type
        /// is allocator-aware and `std::uses_allocator_v<container_type, Allocator>` is `true`.
        ///
        template<typename Allocator>
            requires std::uses_allocator_v<container_type, Allocator>
        constexpr basic_ustring(const basic_ustring& other, const Allocator& alloc) noexcept(
            std::is_nothrow_constructible_v<container_type, const container_type&, const Allocator&>)
            : m_container{other.m_container, alloc}
        {
        }

        /// @brief Move constructor. Constructs the string with the contents of `other` using move semantics.
        ///
        /// After the move, `other` is **guaranteed** to be empty.
        ///
        /// @internal
        ///
        /// > **Internal note:** The move constructor **must** clear `other` after the move construction, otherwise
        /// > (by the standard) `other` could have garbage data in it, including invalid UTF (which violates the invariants).
        /// > It doesn't cost us anything to state this guarantee in the public API.
        ///
        /// @endinternal
        ///
        /// @param alloc is used as the allocator.
        ///
        /// @note This constructor participates in overload resolution only if the underlying container type
        /// is allocator-aware and `std::uses_allocator_v<container_type, Allocator>` is `true`.
        ///
        template<typename Allocator>
            requires std::uses_allocator_v<container_type, Allocator>
        constexpr basic_ustring(basic_ustring&&  other,
                                const Allocator& alloc) noexcept(std::is_nothrow_constructible_v<container_type, container_type&&, const Allocator&>)
            : m_container{std::move(other.m_container), alloc}
        {
            other.clear();
        }

        /// @brief Constructs a `basic_ustring` from UTF-8 encoded data with error checking.
        ///
        /// @return `std::expected` containing the string on success, or a `from_utf8_error` on failure.
        ///
        /// If you are absolutely certain that `range` is valid UTF-8, you can use `from_utf8_unchecked` instead.
        ///
        /// @see from_utf8_lossy, from_utf8_unchecked
        ///
        /// @tparam Range Input range of UTF-8 code units. Needs to satisfy `std::ranges::input_range` and
        /// `upp::ranges::code_unit_range_for<Range, upp::encoding::utf8>`.
        ///
        template<std::ranges::input_range Range>
            requires ranges::code_unit_range_for<Range, encoding::utf8>
        [[nodiscard]] static constexpr std::expected<basic_ustring, from_utf8_error> from_utf8(Range&& range);

        /// @brief Constructs a `basic_ustring` from UTF-8 encoded data, replacing decoding errors with `uchar::replacement_character()`s.
        ///
        /// @see from_utf8, from_utf8_unchecked
        ///
        /// @tparam Range Input range of UTF-8 code units. Needs to satisfy `std::ranges::input_range` and
        /// `upp::ranges::code_unit_range_for<Range, upp::encoding::utf8>`.
        ///
        template<std::ranges::input_range Range>
            requires ranges::code_unit_range_for<Range, encoding::utf8>
        [[nodiscard]] static constexpr basic_ustring from_utf8_lossy(Range&& range);

        /// @brief Constructs a `basic_ustring` from UTF-8 encoded data without error checking.
        ///
        /// @pre `range` MUST be valid UTF-8.
        ///
        /// @warning If the precondition of this function isn't met, the behavior is undefined.
        /// Use `from_utf8` as a safe alternative that performs validation.
        ///
        /// @see from_utf8, from_utf8_lossy
        ///
        /// @tparam Range Input range of UTF-8 code units. Needs to satisfy `std::ranges::input_range` and
        /// `upp::ranges::code_unit_range_for<Range, upp::encoding::utf8>`.
        ///
        template<std::ranges::input_range Range>
            requires ranges::code_unit_range_for<Range, encoding::utf8>
        [[nodiscard]] static constexpr basic_ustring from_utf8_unchecked(Range&& range);

        /// @brief Constructs a `basic_ustring` from UTF-16 encoded data with error checking.
        ///
        /// @return `std::expected` containing the string on success, or a `from_utf16_error` on failure.
        ///
        /// If you are absolutely certain that `range` is valid UTF-16, you can use `from_utf16_unchecked` instead.
        ///
        /// @see from_utf16_lossy, from_utf16_unchecked
        ///
        /// @tparam Range Input range of UTF-16 code units. Needs to satisfy `std::ranges::input_range` and
        /// `upp::ranges::code_unit_range_for<Range, upp::encoding::utf16>`.
        ///
        template<std::ranges::input_range Range>
            requires ranges::code_unit_range_for<Range, encoding::utf16>
        [[nodiscard]] static constexpr std::expected<basic_ustring, from_utf16_error> from_utf16(Range&& range);

        /// @brief Constructs a `basic_ustring` from UTF-16 encoded data, replacing decoding errors with `uchar::replacement_character()`s.
        ///
        /// @see from_utf16, from_utf16_unchecked
        ///
        /// @tparam Range Input range of UTF-16 code units. Needs to satisfy `std::ranges::input_range` and
        /// `upp::ranges::code_unit_range_for<Range, upp::encoding::utf16>`.
        ///
        template<std::ranges::input_range Range>
            requires ranges::code_unit_range_for<Range, encoding::utf16>
        [[nodiscard]] static constexpr basic_ustring from_utf16_lossy(Range&& range);

        /// @brief Constructs a `basic_ustring` from UTF-16 encoded data without error checking.
        ///
        /// @pre `range` MUST be valid UTF-16.
        ///
        /// @warning If the precondition of this function isn't met, the behavior is undefined.
        /// Use `from_utf16` as a safe alternative that performs validation.
        ///
        /// @see from_utf16, from_utf16_lossy
        ///
        /// @tparam Range Input range of UTF-16 code units. Needs to satisfy `std::ranges::input_range` and
        /// `upp::ranges::code_unit_range_for<Range, upp::encoding::utf16>`.
        ///
        template<std::ranges::input_range Range>
            requires ranges::code_unit_range_for<Range, encoding::utf16>
        [[nodiscard]] static constexpr basic_ustring from_utf16_unchecked(Range&& range);

        /// @brief Constructs a `basic_ustring` from UTF-32 encoded data with error checking.
        ///
        /// @return `std::expected` containing the string on success, or a `from_utf32_error` on failure.
        ///
        /// If you are absolutely certain that `range` is valid UTF-32, you can use `from_utf32_unchecked` instead.
        ///
        /// @see from_utf32_lossy, from_utf32_unchecked
        ///
        /// @tparam Range Input range of UTF-32 code units. Needs to satisfy `std::ranges::input_range` and
        /// `upp::ranges::code_unit_range_for<Range, upp::encoding::utf32>`.
        ///
        template<std::ranges::input_range Range>
            requires ranges::code_unit_range_for<Range, encoding::utf32>
        [[nodiscard]] static constexpr std::expected<basic_ustring, from_utf32_error> from_utf32(Range&& range);

        /// @brief Constructs a `basic_ustring` from UTF-32 encoded data, replacing decoding errors with `uchar::replacement_character()`s.
        ///
        /// @see from_utf32, from_utf32_unchecked
        ///
        /// @tparam Range Input range of UTF-32 code units. Needs to satisfy `std::ranges::input_range` and
        /// `upp::ranges::code_unit_range_for<Range, upp::encoding::utf32>`.
        ///
        template<std::ranges::input_range Range>
            requires ranges::code_unit_range_for<Range, encoding::utf32>
        [[nodiscard]] static constexpr basic_ustring from_utf32_lossy(Range&& range);

        /// @brief Constructs a `basic_ustring` from UTF-32 encoded data without error checking.
        ///
        /// @pre `range` MUST be valid UTF-32.
        ///
        /// @warning If the precondition of this function isn't met, the behavior is undefined.
        /// Use `from_utf32` as a safe alternative that performs validation.
        ///
        /// @see from_utf32, from_utf32_lossy
        ///
        /// @tparam Range Input range of UTF-32 code units. Needs to satisfy `std::ranges::input_range` and
        /// `upp::ranges::code_unit_range_for<Range, upp::encoding::utf32>`.
        ///
        template<std::ranges::input_range Range>
            requires ranges::code_unit_range_for<Range, encoding::utf32>
        [[nodiscard]] static constexpr basic_ustring from_utf32_unchecked(Range&& range);

        /// @brief Copy assignment operator. Replaces the contents of this string with a copy of the contents of `other`.
        ///
        constexpr basic_ustring& operator=(const basic_ustring& other) noexcept(std::is_nothrow_copy_assignable_v<container_type>) = default;

        /// @brief Move assignment operator. Replaces the contents of this string with those of `other` using move semantics.
        ///
        /// After the move, `other` is **guaranteed** to be empty.
        ///
        constexpr basic_ustring& operator=(basic_ustring&& other) noexcept(std::is_nothrow_move_assignable_v<container_type>)
        {
            m_container = std::move(other.m_container);
            other.clear();

            return *this;
        }

        /// @brief Returns the allocator associated with the string.
        ///
        [[nodiscard]] constexpr decltype(auto) get_allocator() const
            requires requires(const container_type& cont) { cont.get_allocator(); }
        {
            return m_container.get_allocator();
        }

        /// @brief Checks whether this string is code-point-wise equal to `other`.
        ///
        /// Iff this returns `true`, the strings contain exactly the same code point sequence.
        /// Code-unit-wise comparison is guaranteed to have the same result as a code-point-wise comparison
        /// for UTF-8, UTF-16 and UTF-32, as guaranteed by Unicode.
        ///
        /// @note This comparison operator does not perform Unicode normalization. Consequently,
        ///       canonically equivalent strings (e.g. precomposed `é` <U+00E9 LATIN SMALL LETTER E WITH ACUTE>
        ///       and decomposed `e` followed by a combining acute accent <U+0065 LATIN SMALL LETTER E, U+0301 COMBINING ACUTE ACCENT>)
        ///       compare unequal despite representing the same text.
        ///
        /// @return `underlying() == other.underlying()`.
        ///
        [[nodiscard]] constexpr bool operator==(const basic_ustring&) const = default;

        /// @brief Returns a `const` reference to the underlying container.
        ///
        /// It is intended for interoperability with APIs that expect the underlying container as an input.
        ///
        /// @note The underlying container is not encoding-aware, so it is generally better
        /// to access string contents through this class’s API rather than directly through
        /// the underlying container.
        ///
        [[nodiscard]] constexpr const container_type& underlying() const& noexcept { return m_container; }

        /// @brief Returns the underlying container by moving it.
        ///
        /// It is intended for interoperability with APIs that expect the underlying container as an input.
        ///
        /// @note The underlying container is not encoding-aware, so it is generally better
        /// to access string contents through this class’s API rather than directly through
        /// the underlying container.
        ///
        [[nodiscard]] constexpr container_type underlying() &&
        {
            struct clear_on_exit
            {
                constexpr ~clear_on_exit() { cont.clear(); }

                container_type& cont;
            } guard{m_container};

            return container_type{std::move(m_container)};
        }

        /// @brief Returns a view of the underlying code units.
        ///
        [[nodiscard]] constexpr auto code_units() const noexcept
        {
            return impl::make_code_units_t<Container, Encoding>(std::ranges::subrange<code_unit_iterator>{m_container.begin(), m_container.end()});
        }

        /// @brief Returns a range of @ref upp::uchar "uchars" (code points) of this string.
        ///
        /// @par Example
        ///
        /// @code{.cpp}
        ///
        /// using namespace upp::string_literals;
        ///
        /// for (upp::uchar code_point : u8"¿Qué?"_us.chars())
        /// {
        ///     std::print("U+{:04X} ", code_point.value());
        /// }
        ///
        /// // Output: U+00BF U+0051 U+0075 U+00E9 U+003F
        ///
        /// @endcode
        ///
        [[nodiscard]] constexpr auto chars() const noexcept { return views::decode_valid<encoding_value>(code_units()); }

        /// @brief Returns a range of @ref upp::uchar "uchars" (code points) of this string, and their code unit offsets.
        ///
        /// @par Example
        ///
        /// @code{.cpp}
        ///
        /// using namespace upp::string_literals;
        ///
        /// for (const auto& [offset, code_point] : u8"¿Qué?"_us.char_indices())
        /// {
        ///     std::println("U+{:04X}: {}", code_point.value(), offset);
        /// }
        ///
        /// // Output:
        ///
        /// // U+00BF: 0
        /// // U+0051: 2
        /// // U+0075: 3
        /// // U+00E9: 4
        /// // U+003F: 6
        ///
        /// @endcode
        ///
        [[nodiscard]] constexpr auto char_indices() const noexcept { return ranges::impl::char_indices_view<Container, Encoding>{code_units()}; }

        /// @brief Returns the maximum number of code units the string is able to hold due to system or library implementation limitations.
        ///
        [[nodiscard]] constexpr size_type max_size() const noexcept
            requires reservable_container<Container>
        {
            return m_container.max_size();
        }

        /// @brief Informs a `upp::basic_ustring` object of a planned change in size, so that it can manage the storage allocation efficiently.
        ///
        /// If `new_capacity` is greater than the current `capacity()`, new storage is allocated, and `capacity()` is made equal or greater than `new_capacity`.
        ///
        /// @param new_capacity Number of code units to allocate space for.
        ///
        constexpr void reserve(size_type new_capacity)
            requires reservable_container<Container>
        {
            m_container.reserve(new_capacity);
        }

        /// @brief Returns the number of code units that the string has currently allocated space for.
        ///
        [[nodiscard]] constexpr size_type capacity() const noexcept
            requires reservable_container<Container>
        {
            return m_container.capacity();
        }

        /// @brief A non-binding request to reduce unused capacity to `size()`.
        ///
        constexpr void shrink_to_fit()
            requires requires(Container& c) { c.shrink_to_fit(); }
        {
            m_container.shrink_to_fit();
        }

        /// @brief Removes all characters from the string.
        ///
        /// All pointers, references, and iterators are invalidated.
        ///
        constexpr void clear() noexcept { m_container.clear(); }

        /// @brief Encodes the @p code_point and appends it to the end of the string.
        ///
        constexpr void push_back(uchar code_point)
        {
            if constexpr (Encoding == encoding::utf8)
            {
                append_code_units(code_point.encode_as_utf8());
            }
            else if constexpr (Encoding == encoding::utf16)
            {
                append_code_units(code_point.encode_as_utf16());
            }
            else if constexpr (Encoding == encoding::utf32)
            {
                push_back_code_unit(code_point.value());
            }
        }

        /// @brief Appends a range of code units to the end of the string.
        ///
        /// @pre @p range must not overlap with this string. Otherwise, the behavior is undefined.
        ///
        template<ranges::valid_code_unit_range<Encoding> Range>
        constexpr basic_ustring& append_code_units(Range&& range)
        {
            impl::csc::append_range(m_container,
                                    upp::views::cast_code_units_to<code_unit_type>(impl::csc::to_viewable_range(std::forward<Range>(range))));

            return *this;
        }

        /// @brief Encodes a range of @ref upp::uchar "uchars" and appends it to the end of the string.
        ///
        /// @pre @p range must not depend on the state of this string. Otherwise, the behavior is undefined.
        ///
        template<ranges::code_point_range Range>
        constexpr basic_ustring& append_chars(Range&& range)
        {
            impl::csc::append_range(m_container,
                                    upp::views::encode_as<Encoding, code_unit_type>(impl::csc::to_viewable_range(std::forward<Range>(range))));

            return *this;
        }

    private:
        /// @brief Constructs the string directly from the underlying container type.
        ///
        constexpr basic_ustring(impl::from_container_t, const Container& other) noexcept(std::is_nothrow_copy_constructible_v<Container>)
            : m_container{other}
        {
        }

        /// @brief Constructs the string directly from the underlying container type.
        ///
        constexpr basic_ustring(impl::from_container_t, Container&& other) noexcept(std::is_nothrow_move_constructible_v<Container>)
            : m_container{std::move(other)}
        {
        }

        [[nodiscard]] static constexpr bool is_first_code_unit_of_code_point(code_unit_type code_unit) noexcept
        {
            if constexpr (Encoding == encoding::utf8)
            {
                return !impl::utf8::is_continuation_byte(std::bit_cast<char8_t>(code_unit));
            }
            else if constexpr (Encoding == encoding::utf16)
            {
                return !impl::utf16::is_low_surrogate(std::bit_cast<char16_t>(code_unit));
            }
            else
                return true;
        }

        [[nodiscard]] static constexpr std::string make_invalid_char_boundary_error_msg(std::string_view function, std::string_view msg_template1,
                                                                                        std::size_t index)
        {
            constexpr std::string_view msg_template2 = [] {
                if constexpr (Encoding == encoding::utf8)
                    return ") is an invalid UTF-8 code point boundary";
                else
                    return ") is an invalid UTF-16 code point boundary";
            }();

            const std::string index_str = std::to_string(index);

            std::string msg;
            msg.reserve(function.size() + msg_template1.size() + index_str.size() + msg_template2.size());

            msg.append(function);
            msg.append(msg_template1);
            msg.append(index_str);
            msg.append(msg_template2);

            return msg;
        }

        /// @param comparison_op Should be ">" or ">=" depending on whether `index > size()` or `index >= size()` caused the error.
        ///
        [[noreturn]] static constexpr void throw_index_out_of_range(std::string_view function, std::string_view comparison_op, std::size_t index,
                                                                    std::size_t size)
        {
            constexpr std::string_view msg_template1 = ": index (which is ";
            constexpr std::string_view msg_template2 = ") ";
            constexpr std::string_view msg_template3 = " this->size() (which is ";
            constexpr std::string_view msg_template4 = ")";

            const std::string index_str = std::to_string(index);
            const std::string size_str  = std::to_string(size);

            std::string msg;
            msg.reserve(msg_template1.size() + msg_template2.size() + msg_template3.size() + msg_template4.size() + index_str.size() +
                        size_str.size());

            msg.append(function);
            msg.append(msg_template1);
            msg.append(index_str);
            msg.append(msg_template2);
            msg.append(comparison_op);
            msg.append(msg_template3);
            msg.append(size_str);
            msg.append(msg_template4);

            throw std::out_of_range{msg};
        }

        /// @pre `index <= m_container.size()`
        ///
        constexpr void validate_char_boundary(size_type index, std::string_view function) const
        {
            if (index != m_container.size() && !is_first_code_unit_of_code_point(m_container[index])) [[unlikely]]
            {
                constexpr std::string_view msg_template1 = ": index (which is ";

                throw invalid_char_boundary_error{make_invalid_char_boundary_error_msg(function, msg_template1, index)};
            }
        }

        constexpr void validate_char_boundary(code_unit_iterator it, std::string_view function) const
        {
            if (it != m_container.end() && !is_first_code_unit_of_code_point(*it)) [[unlikely]]
            {
                constexpr std::string_view msg_template1 = ": iterator (at index ";

                throw invalid_char_boundary_error{make_invalid_char_boundary_error_msg(function, msg_template1,
                                                                                       static_cast<std::size_t>(it - m_container.begin()))};
            }
        }

        /// @brief Reserve space for transcoding from `SourceEncoding` input with `source_size` size.
        ///
        /// Reserves enough space to convert from `SourceEncoding` input with `source_size` code units to `Encoding` output with a single allocation.
        ///
        /// Tries to reserve the upper bound of the possible conversion size.
        /// If that fails due to OOM, it then tries to allocate the lower bound of the possible conversion size.
        /// If the lower bound allocation fails too, the exception propagates as the transcoding is guaranteed to fail at that point anyway.
        ///
        /// @tparam SizeType Type of the `source_size`.
        /// @tparam SourceEncoding Encoding of the converted-from sequence.
        /// @param source_size Count of code units that are in the source sequence.
        ///
        template<encoding SourceEncoding, typename SizeType>
            requires unicode_encoding<SourceEncoding>
        constexpr void reserve_for_transcoding_from(SizeType source_size)
            requires reservable_container<Container>
        {
            // Note: In a lot of places this function caps overflowing values at their max value.
            // This is done because the upper bound is very often severely over-allocating (which is intended).

            size_type converted_source_size;

            // Safely convert source_size to converted_source_size

            if constexpr (std::is_signed_v<SizeType> || sizeof(SizeType) > sizeof(size_type))
            {
                if (std::in_range<size_type>(source_size))
                    converted_source_size = static_cast<size_type>(source_size);
                else
                    converted_source_size = std::numeric_limits<size_type>::max();
            }
            else
            {
                converted_source_size = static_cast<size_type>(source_size);
            }

            // Calculate upper bound size

            size_type upper_bound_size;

            static constexpr size_type upper_bound_factor = impl::utf_transcoding_upper_bound_size_hint_factor<size_type, SourceEncoding, Encoding>;

            if (converted_source_size > std::numeric_limits<size_type>::max() / upper_bound_factor) // check for multiplication overflow
                upper_bound_size = std::numeric_limits<size_type>::max();
            else
                upper_bound_size = converted_source_size * upper_bound_factor;

            // Check for upper_bound_size being greater than max_size()

            const size_type max_s = max_size();

            if (upper_bound_size > max_s)
                upper_bound_size = max_s;

            try
            {
                m_container.reserve(upper_bound_size);
            }
            catch (...)
            {
                // If the upper bound failed due to OOM, try the lower bound.
                // If this fails too, let the exception propagate.

                static constexpr auto lower_bound_divisor = impl::utf_transcoding_lower_bound_size_hint_divisor<size_type, SourceEncoding, Encoding>;

                size_type lower_bound_size = converted_source_size / lower_bound_divisor;

                m_container.reserve(lower_bound_size);
            }
        }

        /// @brief Appends a single code unit to the end of the string.
        ///
        template<typename T>
            requires code_unit_type_for<T, Encoding>
        constexpr void push_back_code_unit(T code_unit)
        {
            impl::csc::push_back(m_container, std::bit_cast<code_unit_type>(code_unit));
        }

    private:
        Container m_container;

        friend impl::basic_ustring_impl;
    };

    namespace impl
    {
        template<encoding Encoding, typename StringType, typename FromUnchecked, auto StringLiteral>
        [[nodiscard]] constexpr StringType ud_string_literal_impl()
        {
            if constexpr (StringLiteral.length == 0uz)
            {
                return StringType{};
            }
            else
            {
                using traits_type = encoding_traits<Encoding>;

                static_assert(traits_type::validate_range(StringLiteral.value).has_value(), "String literal must be valid ASCII / UTF");

                return FromUnchecked{}(StringLiteral.value);
            }
        }
    } // namespace impl

    inline namespace literals
    {
        /// @brief Inline namespace containing user-defined literals for uni-cpp string types.
        ///
        /// Contains the following user-defined literals:
        ///
        /// - ASCII string literals:
        ///     - `_as` for creating `upp::ascii_string` from:
        ///         - an ordinary string literal (example: `"Hello"_as`),
        ///         - a UTF-8 string literal (example: `u8"Hello"_as`),
        ///     - `_a8s` for creating `upp::basic_ascii_string<std::u8string>` from:
        ///         - an ordinary string literal (example: `"Hello"_a8s`),
        ///         - a UTF-8 string literal (example: `u8"Hello"_a8s`),
        ///
        /// - Unicode string literals:
        ///     - UTF-8 string literals:
        ///         - `_us` for creating `upp::ustring` from a UTF-8 string literal (example: `u8"你好"_us`),
        ///         - `_uls` for creating `upp::basic_utf8_string<std::string>` from a UTF-8 string literal (example: `u8"你好"_uls`),
        ///         - `_utf8s` for creating `upp::utf8_string` from a UTF-8 string literal (example: `u8"¿Qué tal?"_utf8s`),
        ///         - `_utf8ls` for creating `upp::basic_utf8_string<std::string>` from a UTF-8 string literal (example: `u8"¿Qué tal?"_utf8ls`),
        ///
        ///     - UTF-16/32 string literals:
        ///         - `_utf16s` for creating `upp::utf16_string` from a UTF-16 string literal (example: `u"Γειά σας"_utf16s`),
        ///         - `_utf32s` for creating `upp::utf32_string` from a UTF-32 string literal (example: `U"नमस्ते"_utf32s`).
        ///
        /// @note Using ordinary string literals for the `_as` and `_a8s` literals is only available on platforms
        ///       which use ASCII (or a superset of ASCII, such as UTF-8) for the ordinary literal encoding.
        ///
        inline namespace string_literals
        {
            /// @brief User-defined literal for creating an `ascii_string` from a string literal.
            ///
            /// @p Example
            ///
            /// @code{.cpp}
            ///
            /// using namespace upp::string_literals;
            ///
            /// /* 1 */ upp::ascii_string str1 =   "Hello"_as; // or:
            /// /* 2 */ upp::ascii_string str2 = u8"Hello"_as;
            ///
            /// @endcode
            ///
            /// @note Using ordinary string literals (like #1 in the example above) is only available on platforms
            ///       which use ASCII (or a superset of ASCII, such as UTF-8) for the ordinary literal encoding.
            ///
            /// @see operator""_a8s
            ///
            template<impl::string_literal_ascii_as_char StringLiteral>
            [[nodiscard]] constexpr ascii_string operator""_as()
            {
                using from_unchecked = decltype([](auto&& rg) static { return ascii_string::from_ascii_unchecked(std::forward<decltype(rg)>(rg)); });

                return impl::ud_string_literal_impl<encoding::ascii, ascii_string, from_unchecked, StringLiteral>();
            }

            /// @brief User-defined literal for creating a `basic_ascii_string<std::u8string>` from a string literal.
            ///
            /// @p Example
            ///
            /// @code{.cpp}
            ///
            /// using namespace upp::string_literals;
            ///
            /// /* 1 */ upp::basic_ascii_string<std::u8string> str1 =   "Hello"_a8s; // or:
            /// /* 2 */ upp::basic_ascii_string<std::u8string> str2 = u8"Hello"_a8s;
            ///
            /// @endcode
            ///
            /// @note Using ordinary string literals (like #1 in the example above) is only available on platforms
            ///       which use ASCII (or a superset of ASCII, such as UTF-8) for the ordinary literal encoding.
            ///
            /// @see operator""_as
            ///
            template<impl::string_literal_ascii_as_char8_t StringLiteral>
            [[nodiscard]] constexpr basic_ascii_string<std::u8string> operator""_a8s()
            {
                using from_unchecked = decltype([](auto&& rg) static {
                    return basic_ascii_string<std::u8string>::from_ascii_unchecked(std::forward<decltype(rg)>(rg));
                });

                return impl::ud_string_literal_impl<encoding::ascii, basic_ascii_string<std::u8string>, from_unchecked, StringLiteral>();
            }

            /// @brief User-defined literal for creating a `ustring` from a UTF-8 string literal.
            ///
            /// @see operator""_uls
            ///
            template<impl::string_literal_char8_t StringLiteral>
            [[nodiscard]] constexpr ustring operator""_us()
            {
                using from_unchecked = decltype([](auto&& rg) static { return ustring::from_utf8_unchecked(std::forward<decltype(rg)>(rg)); });

                return impl::ud_string_literal_impl<encoding::utf8, ustring, from_unchecked, StringLiteral>();
            }

            /// @brief User-defined literal for creating a `basic_utf8_string<std::string>` from a UTF-8 string literal.
            ///
            /// @see operator""_us
            ///
            template<impl::string_literal_utf8_as_char StringLiteral>
            [[nodiscard]] constexpr basic_utf8_string<std::string> operator""_uls()
            {
                using from_unchecked =
                    decltype([](auto&& rg) static { return basic_utf8_string<std::string>::from_utf8_unchecked(std::forward<decltype(rg)>(rg)); });

                return impl::ud_string_literal_impl<encoding::utf8, basic_utf8_string<std::string>, from_unchecked, StringLiteral>();
            }

            /// @brief User-defined literal for creating a `utf8_string` from a UTF-8 string literal.
            ///
            /// @see operator""_utf8ls
            ///
            template<impl::string_literal_char8_t StringLiteral>
            [[nodiscard]] constexpr utf8_string operator""_utf8s()
            {
                using from_unchecked = decltype([](auto&& rg) static { return utf8_string::from_utf8_unchecked(std::forward<decltype(rg)>(rg)); });

                return impl::ud_string_literal_impl<encoding::utf8, utf8_string, from_unchecked, StringLiteral>();
            }

            /// @brief User-defined literal for creating a `basic_utf8_string<std::string>` from a UTF-8 string literal.
            ///
            /// @see operator""_utf8s
            ///
            template<impl::string_literal_utf8_as_char StringLiteral>
            [[nodiscard]] constexpr basic_utf8_string<std::string> operator""_utf8ls()
            {
                using from_unchecked =
                    decltype([](auto&& rg) static { return basic_utf8_string<std::string>::from_utf8_unchecked(std::forward<decltype(rg)>(rg)); });

                return impl::ud_string_literal_impl<encoding::utf8, basic_utf8_string<std::string>, from_unchecked, StringLiteral>();
            }

            /// @brief User-defined literal for creating a `utf16_string` from a UTF-16 string literal.
            ///
            template<impl::string_literal_char16_t StringLiteral>
            [[nodiscard]] constexpr utf16_string operator""_utf16s()
            {
                using from_unchecked = decltype([](auto&& rg) static { return utf16_string::from_utf16_unchecked(std::forward<decltype(rg)>(rg)); });

                return impl::ud_string_literal_impl<encoding::utf16, utf16_string, from_unchecked, StringLiteral>();
            }

            /// @brief User-defined literal for creating a `utf32_string` from a UTF-32 string literal.
            ///
            template<impl::string_literal_char32_t StringLiteral>
            [[nodiscard]] constexpr utf32_string operator""_utf32s()
            {
                using from_unchecked = decltype([](auto&& rg) static { return utf32_string::from_utf32_unchecked(std::forward<decltype(rg)>(rg)); });

                return impl::ud_string_literal_impl<encoding::utf32, utf32_string, from_unchecked, StringLiteral>();
            }
        } // namespace string_literals
    } // namespace literals
} // namespace upp

#endif // UNI_CPP_IMPL_STRING_STRING_HPP