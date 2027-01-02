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
#include "out_of_range.hpp"
#include "invalid_char_boundary.hpp"

#include <type_traits>
#include <memory>
#include <span>
#include <expected>
#include <ranges>
#include <utility>
#include <concepts>
#include <string_view>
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

    template<typename Derived, encoding Encoding, string_compatible_container<Encoding> Container>
    class basic_string_base // NOLINT(bugprone-crtp-constructor-accessibility)
    {
    public:
        static constexpr upp::encoding encoding = Encoding;

        using traits_type        = encoding_traits<Encoding>;
        using container_type     = Container;
        using size_type          = Container::size_type;
        using code_unit_type     = Container::value_type;
        using char_type          = traits_type::char_type;
        using code_unit_iterator = Container::const_iterator;

        static constexpr size_type npos = static_cast<size_type>(-1);

    private:
        constexpr basic_string_base() noexcept(std::is_nothrow_default_constructible_v<container_type>)
            : m_container()
        {
        }

        constexpr basic_string_base(const basic_string_base& other) noexcept(std::is_nothrow_copy_constructible_v<container_type>)
            : m_container{other.m_container}
        {
        }

        constexpr basic_string_base(basic_string_base&& other) noexcept(std::is_nothrow_move_constructible_v<container_type>)
            : m_container{std::move(other.m_container)}
        {
            other.clear();
        }

        template<typename Allocator>
            requires std::uses_allocator_v<container_type, Allocator>
        explicit constexpr basic_string_base(const Allocator& alloc) noexcept(std::is_nothrow_constructible_v<container_type, const Allocator&>)
            : m_container{alloc}
        {
        }

        template<typename Allocator>
            requires std::uses_allocator_v<container_type, Allocator>
        constexpr basic_string_base(const basic_string_base& other, const Allocator& alloc) noexcept(
            std::is_nothrow_constructible_v<container_type, const container_type&, const Allocator&>)
            : m_container{other.m_container, alloc}
        {
        }

        template<typename Allocator>
            requires std::uses_allocator_v<container_type, Allocator>
        constexpr basic_string_base(basic_string_base&& other, const Allocator& alloc) noexcept(
            std::is_nothrow_constructible_v<container_type, container_type&&, const Allocator&>)
            : m_container{std::move(other.m_container), alloc}
        {
            other.clear();
        }

    public:
        /// @brief Copy assignment operator. Replaces the contents of this string with a copy of the contents of `other`.
        ///
        constexpr basic_string_base& operator=(const basic_string_base& other) noexcept(std::is_nothrow_copy_assignable_v<container_type>) = default;

        /// @brief Move assignment operator. Replaces the contents of this string with those of `other` using move semantics.
        ///
        /// After the move, `other` is **guaranteed** to be empty.
        ///
        constexpr basic_string_base& operator=(basic_string_base&& other) noexcept(std::is_nothrow_move_assignable_v<container_type>)
        {
            m_container = std::move(other.m_container);
            other.clear();

            return *this;
        }

        /// @brief Replaces the current contents of the string with @p code_units.
        ///
        /// @return A reference to `*this`.
        ///
        /// @pre @p code_units must not overlap with this string. Otherwise, the behavior is undefined.
        ///
        template<ranges::valid_code_unit_range<Encoding> Range>
        constexpr Derived& assign(Range&& code_units)
        {
            impl::csc::assign_range(m_container,
                                    upp::views::cast_code_units_to<code_unit_type>(impl::csc::to_viewable_range(std::forward<Range>(code_units))));

            return derived();
        }

        /// @brief Replaces the current contents of the string with encoded @p chars.
        ///
        /// @return A reference to `*this`.
        ///
        /// @pre @p chars must not depend on the state of this string. Otherwise, the behavior is undefined.
        ///
        template<ranges::char_range<Encoding> Range>
        constexpr Derived& assign(Range&& chars)
        {
            impl::csc::assign_range(m_container,
                                    upp::views::encode_as<Encoding, code_unit_type>(impl::csc::to_viewable_range(std::forward<Range>(chars))));

            return derived();
        }

        /// @brief Replaces the current contents of the string with @p count copies of the character @p ch.
        ///
        /// @return A reference to `*this`.
        ///
        constexpr Derived& assign(size_type count, char_type ch)
        {
            if (count == 0)
            {
                clear();
                return derived();
            }

            if constexpr (traits_type::is_variable_width)
            {
                const auto encoded = traits_type::encode_char(ch);

                if (encoded.size() == 1uz)
                {
                    const code_unit_type code_unit = std::bit_cast<code_unit_type>(*encoded.begin());

                    m_container.assign(count, code_unit);
                }
                else
                {
                    impl::csc::assign_range(m_container,
                                            std::views::repeat(encoded, count) | std::views::join | upp::views::cast_code_units_to<code_unit_type>);
                }
            }
            else
            {
                const code_unit_type code_unit = std::bit_cast<code_unit_type>(ch.value());

                m_container.assign(count, code_unit);
            }

            return derived();
        }

        /// @brief Replaces the current contents of the string with the character @p ch.
        ///
        /// @return A reference to `*this`.
        ///
        constexpr Derived& assign(char_type ch) { return assign(static_cast<size_type>(1), ch); }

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
        [[nodiscard]] constexpr bool operator==(const basic_string_base&) const = default;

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

        /// @brief Returns a pointer to the first code unit of the underlying container.
        ///
        /// @return `underlying().data()`
        ///
        [[nodiscard]] constexpr const code_unit_type* data() const noexcept { return m_container.data(); }

        /// @brief Checks if the string has no code units.
        ///
        /// @return `true` if the string is empty, `false` otherwise.
        ///
        [[nodiscard]] constexpr bool empty() const noexcept { return m_container.empty(); }

        /// @brief Returns the number of code units in the string.
        ///
        [[nodiscard]] constexpr size_type size() const noexcept { return m_container.size(); }

        /// @brief Returns the maximum number of code units the string is able to hold due to system or library implementation limitations.
        ///
        [[nodiscard]] constexpr size_type max_size() const noexcept
            requires reservable_container<container_type>
        {
            return m_container.max_size();
        }

        /// @brief Informs the container object of a planned change in size, so that it can manage the storage allocation efficiently.
        ///
        /// If `new_capacity` is greater than the current `capacity()`, new storage is allocated, and `capacity()` is made equal or greater than `new_capacity`.
        ///
        /// @param new_capacity Number of code units to allocate space for.
        ///
        constexpr void reserve(size_type new_capacity)
            requires reservable_container<container_type>
        {
            m_container.reserve(new_capacity);
        }

        /// @brief Returns the number of code units that the string has currently allocated space for.
        ///
        [[nodiscard]] constexpr size_type capacity() const noexcept
            requires reservable_container<container_type>
        {
            return m_container.capacity();
        }

        /// @brief A non-binding request to reduce unused capacity to `size()`.
        ///
        constexpr void shrink_to_fit()
            requires requires(container_type& c) { c.shrink_to_fit(); }
        {
            m_container.shrink_to_fit();
        }

        /// @brief Removes all characters from the string.
        ///
        /// All pointers, references, and iterators are invalidated.
        ///
        constexpr void clear() noexcept { m_container.clear(); }

        /// @brief Inserts @p code_units at the position @p index.
        ///
        /// @param index The code unit index at which to insert.
        ///
        /// @return A reference to `*this`.
        ///
        /// @par Exceptions
        /// Throws `std::out_of_range` if `index > size()`. <br>
        /// Throws `upp::invalid_char_boundary_error` if @p index isn't at a valid code point boundary (this only applies to UTF-8 and UTF-16).
        ///
        /// @pre @p code_units must not overlap with this string. Otherwise, the behavior is undefined.
        ///
        template<ranges::valid_code_unit_range<Encoding> Range>
        constexpr Derived& insert(size_type index, Range&& code_units)
        {
            if (index > size()) [[unlikely]]
            {
                impl::throw_index_out_of_range("upp::basic_string_base::insert", "index", ">", index, size());
            }

            validate_char_boundary(index, "upp::basic_ustring::insert", "index");

            impl::csc::insert_range(m_container, cbegin() + index,
                                    upp::views::cast_code_units_to<code_unit_type>(impl::csc::to_viewable_range(std::forward<Range>(code_units))));

            return derived();
        }

        /// @brief Inserts @p code_units before @p pos.
        ///
        /// @return An iterator pointing to the first code unit inserted, or @p pos if @p code_units is an empty range.
        ///
        /// @par Exceptions
        /// Throws `upp::invalid_char_boundary_error` if @p pos isn't at a valid code point boundary (this only applies to UTF-8 and UTF-16).
        ///
        /// @pre @p code_units must not overlap with this string. Otherwise, the behavior is undefined.
        ///
        template<ranges::valid_code_unit_range<Encoding> Range>
        constexpr code_unit_iterator insert(code_unit_iterator pos, Range&& code_units)
        {
            validate_char_boundary(pos, "upp::basic_ustring::insert", "pos");

            return code_unit_iterator{impl::csc::insert_range(
                m_container, pos, upp::views::cast_code_units_to<code_unit_type>(impl::csc::to_viewable_range(std::forward<Range>(code_units))))};
        }

        /// @brief Encodes and inserts @p chars at the position @p index.
        ///
        /// @param index The code unit index at which to insert.
        ///
        /// @return A reference to `*this`.
        ///
        /// @par Exceptions
        /// Throws `std::out_of_range` if `index > size()`. <br>
        /// Throws `upp::invalid_char_boundary_error` if @p index isn't at a valid code point boundary (this only applies to UTF-8 and UTF-16).
        ///
        /// @pre @p chars must not depend on the state of this string. Otherwise, the behavior is undefined.
        ///
        template<ranges::char_range<Encoding> Range>
        constexpr Derived& insert(size_type index, Range&& chars)
        {
            if (index > size()) [[unlikely]]
            {
                impl::throw_index_out_of_range("upp::basic_string_base::insert", "index", ">", index, size());
            }

            validate_char_boundary(index, "upp::basic_ustring::insert", "index");

            impl::csc::insert_range(m_container, cbegin() + index,
                                    upp::views::encode_as<Encoding, code_unit_type>(impl::csc::to_viewable_range(std::forward<Range>(chars))));

            return derived();
        }

        /// @brief Encodes and inserts @p chars before @p pos.
        ///
        /// @return An iterator pointing to the first code unit inserted, or @p pos if @p chars is an empty range.
        ///
        /// @par Exceptions
        /// Throws `upp::invalid_char_boundary_error` if @p pos isn't at a valid code point boundary (this only applies to UTF-8 and UTF-16).
        ///
        /// @pre @p chars must not depend on the state of this string. Otherwise, the behavior is undefined.
        ///
        template<ranges::char_range<Encoding> Range>
        constexpr code_unit_iterator insert(code_unit_iterator pos, Range&& chars)
        {
            validate_char_boundary(pos, "upp::basic_ustring::insert", "pos");

            return code_unit_iterator{impl::csc::insert_range(
                m_container, pos, upp::views::encode_as<Encoding, code_unit_type>(impl::csc::to_viewable_range(std::forward<Range>(chars))))};
        }

        /// @brief Inserts @p count copies of character @p ch at the position @p index.
        ///
        /// @param index The code unit index at which to insert.
        ///
        /// @return A reference to `*this`.
        ///
        /// @par Exceptions
        /// Throws `std::out_of_range` if `index > size()`. <br>
        /// Throws `upp::invalid_char_boundary_error` if @p index isn't at a valid code point boundary (this only applies to UTF-8 and UTF-16).
        ///
        constexpr Derived& insert(size_type index, size_type count, char_type ch)
        {
            if (index > size()) [[unlikely]]
            {
                impl::throw_index_out_of_range("upp::basic_string_base::insert", "index", ">", index, size());
            }

            validate_char_boundary(index, "upp::basic_ustring::insert", "index");

            insert_chars(cbegin() + index, count, ch);

            return derived();
        }

        /// @brief Inserts @p count copies of character @p ch before @p pos.
        ///
        /// @return An iterator pointing to the first code unit inserted, or @p pos if `count == 0`.
        ///
        /// @par Exceptions
        /// Throws `upp::invalid_char_boundary_error` if @p pos isn't at a valid code point boundary (this only applies to UTF-8 and UTF-16).
        ///
        constexpr code_unit_iterator insert(code_unit_iterator pos, size_type count, char_type ch)
        {
            validate_char_boundary(pos, "upp::basic_ustring::insert", "pos");

            return insert_chars(pos, count, ch);
        }

        /// @brief Inserts character @p ch at the position @p index.
        ///
        /// @param index The code unit index at which to insert.
        ///
        /// @return A reference to `*this`.
        ///
        /// @par Exceptions
        /// Throws `std::out_of_range` if `index > size()`. <br>
        /// Throws `upp::invalid_char_boundary_error` if @p index isn't at a valid code point boundary (this only applies to UTF-8 and UTF-16).
        ///
        constexpr Derived& insert(size_type index, char_type ch)
        {
            if (index > size()) [[unlikely]]
            {
                impl::throw_index_out_of_range("upp::basic_string_base::insert", "index", ">", index, size());
            }

            validate_char_boundary(index, "upp::basic_ustring::insert", "index");

            insert_char(cbegin() + index, ch);

            return derived();
        }

        /// @brief Inserts character @p ch before @p pos.
        ///
        /// @return An iterator pointing to the first code unit inserted.
        ///
        /// @par Exceptions
        /// Throws `upp::invalid_char_boundary_error` if @p pos isn't at a valid code point boundary (this only applies to UTF-8 and UTF-16).
        ///
        constexpr code_unit_iterator insert(code_unit_iterator pos, char_type ch)
        {
            validate_char_boundary(pos, "upp::basic_ustring::insert", "pos");

            return insert_char(pos, ch);
        }

        /// @brief Appends a range of code units to the end of the string.
        ///
        /// @return A reference to `*this`.
        ///
        /// @pre @p code_units must not overlap with this string. Otherwise, the behavior is undefined.
        ///
        template<ranges::valid_code_unit_range<Encoding> Range>
        constexpr Derived& append(Range&& code_units)
        {
            impl::csc::append_range(m_container,
                                    upp::views::cast_code_units_to<code_unit_type>(impl::csc::to_viewable_range(std::forward<Range>(code_units))));

            return derived();
        }

        /// @brief Encodes a range of chars and appends it to the end of the string.
        ///
        /// @return A reference to `*this`.
        ///
        /// @pre @p chars must not depend on the state of this string. Otherwise, the behavior is undefined.
        ///
        template<ranges::char_range<Encoding> Range>
        constexpr Derived& append(Range&& chars)
        {
            impl::csc::append_range(m_container,
                                    upp::views::encode_as<Encoding, code_unit_type>(impl::csc::to_viewable_range(std::forward<Range>(chars))));

            return derived();
        }

        /// @brief Appends @p count copies of character @p ch.
        ///
        /// @return A reference to `*this`.
        ///
        constexpr Derived& append(size_type count, char_type ch)
        {
            insert_chars(cend(), count, ch);

            return derived();
        }

        /// @brief Removes `std::min(count, size() - index)` code units from the string starting at @p index.
        ///
        /// @param index Index of the first code unit to remove, or `size()`.
        /// @param count Number of code units to remove.
        ///
        /// @return A reference to `*this`.
        ///
        /// @par Exceptions
        /// Throws `std::out_of_range` if `index > size()`. <br>
        /// Throws `upp::invalid_char_boundary_error` if @p index isn't at a valid code point boundary,
        /// or if `count < size() - index` is `true` and `index + count` isn't at a valid code point boundary (this only applies to UTF-8 and UTF-16).
        ///
        constexpr Derived& erase(size_type index, size_type count = npos)
        {
            const size_type end_index =
                validate_index_and_count(index, count, "upp::basic_string_base::erase", "upp::basic_ustring::erase", "index", "index + count");

            m_container.erase(cbegin() + index, cbegin() + end_index);

            return derived();
        }

        /// @brief Removes the code unit at @p pos from the string.
        ///
        /// @param pos A dereferenceable code unit iterator.
        ///
        /// @return Iterator pointing to the code unit immediately following the code unit erased, or the end iterator if no such code unit exists.
        ///
        /// @note This overload is only available for fixed-width encodings, that is, ASCII and UTF-32.
        ///
        constexpr code_unit_iterator erase(code_unit_iterator pos)
            requires(!traits_type::is_variable_width)
        {
            return code_unit_iterator{m_container.erase(pos)};
        }

        /// @brief Removes the code units in the range `[first, last)` from the string.
        ///
        /// @param first A valid code unit iterator on `*this` (does not have to be dereferenceable).
        /// @param last A valid code unit iterator on `*this` (does not have to be dereferenceable).
        ///
        /// @return Iterator pointing to the code unit `last` pointed to before the erase, or the end iterator if no such code unit exists.
        ///
        /// @par Exceptions
        /// Throws `upp::invalid_char_boundary_error` if @p first or @p last isn't at a valid code point boundary (this only applies to UTF-8 and UTF-16).
        ///
        /// @pre `[first, last)` must be a valid range.
        ///
        constexpr code_unit_iterator erase(code_unit_iterator first, code_unit_iterator last)
        {
            validate_char_boundary(first, "upp::basic_ustring::erase", "first");
            validate_char_boundary(last, "upp::basic_ustring::erase", "last");

            return code_unit_iterator{m_container.erase(first, last)};
        }

        /// @brief Replaces the code units in the index range `[pos, std::min(pos + count, size()))` with @p code_units.
        ///
        /// @return A reference to `*this`.
        ///
        /// @par Exceptions
        /// Throws `std::out_of_range` if `pos > size()`. <br>
        /// Throws `upp::invalid_char_boundary_error` if @p pos isn't at a valid code point boundary,
        /// or if `count < size() - pos` is `true` and `pos + count` isn't at a valid code point boundary (this only applies to UTF-8 and UTF-16).
        ///
        /// @pre @p code_units must not overlap with this string. Otherwise, the behavior is undefined.
        ///
        template<ranges::valid_code_unit_range<Encoding> Range>
        constexpr Derived& replace(size_type pos, size_type count, Range&& code_units)
        {
            const size_type end_index =
                validate_index_and_count(pos, count, "upp::basic_string_base::replace", "upp::basic_ustring::replace", "pos", "pos + count");

            return replace_unchecked(pos, end_index,
                                     upp::views::cast_code_units_to<code_unit_type>(impl::csc::to_viewable_range(std::forward<Range>(code_units))));
        }

        /// @brief Replaces the code units in the range `[first, last)` with @p code_units.
        ///
        /// @param first A valid code unit iterator on `*this` (does not have to be dereferenceable).
        /// @param last A valid code unit iterator on `*this` (does not have to be dereferenceable).
        ///
        /// @return A reference to `*this`.
        ///
        /// @par Exceptions
        /// Throws `upp::invalid_char_boundary_error` if @p first or @p last isn't at a valid code point boundary (this only applies to UTF-8 and UTF-16).
        ///
        /// @pre @p code_units must not overlap with this string. Otherwise, the behavior is undefined.
        /// @pre `[first, last)` must be a valid range.
        ///
        template<ranges::valid_code_unit_range<Encoding> Range>
        constexpr Derived& replace(code_unit_iterator first, code_unit_iterator last, Range&& code_units)
        {
            validate_char_boundary(first, "upp::basic_ustring::replace", "first");
            validate_char_boundary(last, "upp::basic_ustring::replace", "last");

            return replace_unchecked(first - cbegin(), last - cbegin(),
                                     upp::views::cast_code_units_to<code_unit_type>(impl::csc::to_viewable_range(std::forward<Range>(code_units))));
        }

        /// @brief Replaces the code units in the index range `[pos, std::min(pos + count, size()))` with encoded @p chars.
        ///
        /// @return A reference to `*this`.
        ///
        /// @par Exceptions
        /// Throws `std::out_of_range` if `pos > size()`. <br>
        /// Throws `upp::invalid_char_boundary_error` if @p pos isn't at a valid code point boundary,
        /// or if `count < size() - pos` is `true` and `pos + count` isn't at a valid code point boundary (this only applies to UTF-8 and UTF-16).
        ///
        /// @pre @p chars must not depend on the state of this string. Otherwise, the behavior is undefined.
        ///
        template<ranges::char_range<Encoding> Range>
        constexpr Derived& replace(size_type pos, size_type count, Range&& chars)
        {
            const size_type end_index =
                validate_index_and_count(pos, count, "upp::basic_string_base::replace", "upp::basic_ustring::replace", "pos", "pos + count");

            return replace_unchecked(pos, end_index,
                                     upp::views::encode_as<Encoding, code_unit_type>(impl::csc::to_viewable_range(std::forward<Range>(chars))));
        }

        /// @brief Replaces the code units in the range `[first, last)` with encoded @p chars.
        ///
        /// @param first A valid code unit iterator on `*this` (does not have to be dereferenceable).
        /// @param last A valid code unit iterator on `*this` (does not have to be dereferenceable).
        ///
        /// @return A reference to `*this`.
        ///
        /// @par Exceptions
        /// Throws `upp::invalid_char_boundary_error` if @p first or @p last isn't at a valid code point boundary (this only applies to UTF-8 and UTF-16).
        ///
        /// @pre @p chars must not depend on the state of this string. Otherwise, the behavior is undefined.
        /// @pre `[first, last)` must be a valid range.
        ///
        template<ranges::char_range<Encoding> Range>
        constexpr Derived& replace(code_unit_iterator first, code_unit_iterator last, Range&& chars)
        {
            validate_char_boundary(first, "upp::basic_ustring::replace", "first");
            validate_char_boundary(last, "upp::basic_ustring::replace", "last");

            return replace_unchecked(first - cbegin(), last - cbegin(),
                                     upp::views::encode_as<Encoding, code_unit_type>(impl::csc::to_viewable_range(std::forward<Range>(chars))));
        }

        /// @brief Replaces the code units in the index range `[pos, std::min(pos + count, size()))` with @p insert_count copies of the character @p ch.
        ///
        /// @return A reference to `*this`.
        ///
        /// @par Exceptions
        /// Throws `std::out_of_range` if `pos > size()`. <br>
        /// Throws `upp::invalid_char_boundary_error` if @p pos isn't at a valid code point boundary,
        /// or if `count < size() - pos` is `true` and `pos + count` isn't at a valid code point boundary (this only applies to UTF-8 and UTF-16).
        ///
        constexpr Derived& replace(size_type pos, size_type count, size_type insert_count, // NOLINT(bugprone-easily-swappable-parameters)
                                   char_type ch)
        {
            const size_type end_index =
                validate_index_and_count(pos, count, "upp::basic_string_base::replace", "upp::basic_ustring::replace", "pos", "pos + count");

            return replace_unchecked(pos, end_index, insert_count, ch);
        }

        /// @brief Replaces the code units in the range `[first, last)` with @p insert_count copies of the character @p ch.
        ///
        /// @param first A valid code unit iterator on `*this` (does not have to be dereferenceable).
        /// @param last A valid code unit iterator on `*this` (does not have to be dereferenceable).
        ///
        /// @return A reference to `*this`.
        ///
        /// @par Exceptions
        /// Throws `upp::invalid_char_boundary_error` if @p first or @p last isn't at a valid code point boundary (this only applies to UTF-8 and UTF-16).
        ///
        /// @pre `[first, last)` must be a valid range.
        ///
        constexpr Derived& replace(code_unit_iterator first, code_unit_iterator last, size_type insert_count, char_type ch)
        {
            validate_char_boundary(first, "upp::basic_ustring::replace", "first");
            validate_char_boundary(last, "upp::basic_ustring::replace", "last");

            return replace_unchecked(first - cbegin(), last - cbegin(), insert_count, ch);
        }

    protected:
        [[nodiscard]] constexpr code_unit_iterator cbegin() const { return m_container.begin(); }
        [[nodiscard]] constexpr code_unit_iterator cend() const { return m_container.end(); }

        /// @brief Appends a single code unit to the end of the string.
        ///
        template<typename T>
            requires code_unit_type_for<T, Encoding>
        constexpr void push_back_code_unit(T code_unit)
        {
            impl::csc::push_back(m_container, std::bit_cast<code_unit_type>(code_unit));
        }

    private:
        template<string_compatible_container<upp::encoding::ascii> C>
        friend class basic_ascii_string;

        template<upp::encoding E, string_compatible_container<E> C>
            requires unicode_encoding<E>
        friend class basic_ustring;

        constexpr basic_string_base(impl::from_container_t, const Container& other) noexcept(std::is_nothrow_copy_constructible_v<Container>)
            : m_container{other}
        {
        }

        constexpr basic_string_base(impl::from_container_t, Container&& other) noexcept(std::is_nothrow_move_constructible_v<Container>)
            : m_container{std::move(other)}
        {
        }

        [[nodiscard]] constexpr Derived&        derived() & noexcept { return static_cast<Derived&>(*this); }
        [[nodiscard]] constexpr const Derived&  derived() const& noexcept { return static_cast<const Derived&>(*this); }
        [[nodiscard]] constexpr Derived&&       derived() && noexcept { return static_cast<Derived&&>(*this); }
        [[nodiscard]] constexpr const Derived&& derived() const&& noexcept { return static_cast<const Derived&&>(*this); }

        [[nodiscard]] constexpr auto chars() const noexcept { return derived().chars(); }
        [[nodiscard]] constexpr auto char_indices() const noexcept { return derived().char_indices(); }

        constexpr void validate_char_boundary(size_type index, const char* function, const char* variable) const
        {
            if constexpr (traits_type::is_variable_width)
            {
                derived().validate_char_boundary(index, function, variable);
            }
        }

        constexpr void validate_char_boundary(code_unit_iterator it, const char* function, const char* variable) const
        {
            if constexpr (traits_type::is_variable_width)
            {
                derived().validate_char_boundary(it, function, variable);
            }
        }

        /// @pre @p pos is at a valid char boundary.
        ///
        constexpr code_unit_iterator insert_char(code_unit_iterator pos, char_type ch)
        {
            if constexpr (traits_type::is_variable_width)
            {
                const auto encoded = traits_type::encode_char(ch);

                if (encoded.size() == 1uz)
                {
                    const code_unit_type code_unit = std::bit_cast<code_unit_type>(*encoded.begin());

                    return code_unit_iterator{m_container.insert(pos, code_unit)};
                }
                else
                {
                    return code_unit_iterator{impl::csc::insert_range(m_container, pos, encoded | upp::views::cast_code_units_to<code_unit_type>)};
                }
            }
            else
            {
                const code_unit_type code_unit = std::bit_cast<code_unit_type>(ch.value());

                return code_unit_iterator{m_container.insert(pos, code_unit)};
            }
        }

        /// @pre @p pos is at a valid char boundary.
        ///
        constexpr code_unit_iterator insert_chars(code_unit_iterator pos, size_type count, char_type ch)
        {
            if (count == 0)
                return pos;

            if constexpr (traits_type::is_variable_width)
            {
                const auto encoded = traits_type::encode_char(ch);

                if (encoded.size() == 1uz)
                {
                    const code_unit_type code_unit = std::bit_cast<code_unit_type>(*encoded.begin());

                    return code_unit_iterator{m_container.insert(pos, count, code_unit)};
                }
                else
                {
                    return code_unit_iterator{impl::csc::insert_range(
                        m_container, pos, std::views::repeat(encoded, count) | std::views::join | upp::views::cast_code_units_to<code_unit_type>)};
                }
            }
            else
            {
                const code_unit_type code_unit = std::bit_cast<code_unit_type>(ch.value());

                return code_unit_iterator{m_container.insert(pos, count, code_unit)};
            }
        }

        constexpr void noexcept_erase(code_unit_iterator first, code_unit_iterator last) noexcept { m_container.erase(first, last); }

        /// @return `std::min(index + count, size())`
        ///
        constexpr size_type validate_index_and_count(size_type index, size_type count, // NOLINT(bugprone-easily-swappable-parameters)
                                                     const char* base_function,        // NOLINT(bugprone-easily-swappable-parameters)
                                                     const char* ustring_function,
                                                     const char* index_var_name, // NOLINT(bugprone-easily-swappable-parameters)
                                                     const char* end_index_var_name) const
        {
            if (index > size()) [[unlikely]]
            {
                impl::throw_index_out_of_range(base_function, index_var_name, ">", index, size());
            }

            validate_char_boundary(index, ustring_function, index_var_name);

            const size_type code_units_left_starting_at_index = size() - index;

            if (count < code_units_left_starting_at_index)
            {
                const size_type end_index = index + count;

                validate_char_boundary(end_index, ustring_function, end_index_var_name);

                return end_index;
            }
            else
                return size();
        }

        /// @pre @p start_index and @p end_index are at valid char boundaries.
        /// @pre @p code_units is a range of `code_unit_type`s specifically
        ///
        template<typename Range>
        constexpr Derived& replace_unchecked(size_type start_index, size_type end_index, Range&& code_units)
        {
            const size_type old_size = size();

            // Insert before erasing to provide the strong exception safety guarantee

            impl::csc::insert_range(m_container, cbegin() + start_index, std::forward<Range>(code_units));

            const size_type inserted = size() - old_size;

            start_index += inserted;
            end_index += inserted;

            noexcept_erase(cbegin() + start_index, cbegin() + end_index);

            return derived();
        }

        /// @pre @p start_index and @p end_index are at valid char boundaries.
        ///
        constexpr Derived& replace_unchecked(size_type start_index, size_type end_index, // NOLINT(bugprone-easily-swappable-parameters)
                                             size_type insert_count, char_type ch)
        {
            const size_type old_size = size();

            // Insert before erasing to provide the strong exception safety guarantee

            insert_chars(cbegin() + start_index, insert_count, ch);

            const size_type inserted = size() - old_size;

            start_index += inserted;
            end_index += inserted;

            noexcept_erase(cbegin() + start_index, cbegin() + end_index);

            return derived();
        }

    protected:
        Container m_container;
    };

    template<string_compatible_container<upp::encoding::ascii> Container>
    class basic_ascii_string : public basic_string_base<basic_ascii_string<Container>, upp::encoding::ascii, Container>
    {
    private:
        using base = basic_string_base<basic_ascii_string<Container>, upp::encoding::ascii, Container>;

    public:
        static constexpr upp::encoding encoding = upp::encoding::ascii;

        using traits_type        = base::traits_type;
        using container_type     = base::container_type;
        using size_type          = base::size_type;
        using code_unit_type     = base::code_unit_type;
        using char_type          = base::char_type;
        using code_unit_iterator = base::code_unit_iterator;

        static constexpr size_type npos = base::npos;

    public:
        /// @brief Default constructor. Constructs an empty string.
        ///
        constexpr basic_ascii_string() noexcept(std::is_nothrow_default_constructible_v<container_type>)
            : base()
        {
        }

        /// @brief Copy constructor. Constructs the string with a copy of the contents of `other`.
        ///
        constexpr basic_ascii_string(const basic_ascii_string& other) noexcept(std::is_nothrow_copy_constructible_v<container_type>)
            : base{other}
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
            : base{std::move(other)}
        {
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
            : base{alloc}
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
            : base{other, alloc}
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
            : base{std::move(other), alloc}
        {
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
            requires ranges::code_unit_range_for<Range, upp::encoding::ascii>
        [[nodiscard]] static constexpr std::expected<basic_ascii_string, from_ascii_error> from_ascii(Range&& range);

        /// @brief Constructs a `basic_ascii_string` from ASCII encoded data, replacing decoding errors with `ascii_char::substitute_character()`s.
        ///
        /// @see from_ascii, from_ascii_unchecked
        ///
        /// @tparam Range Input range of ASCII code units (character codes). Needs to satisfy `std::ranges::input_range` and
        /// `upp::ranges::code_unit_range_for<Range, upp::encoding::ascii>`.
        ///
        template<std::ranges::input_range Range>
            requires ranges::code_unit_range_for<Range, upp::encoding::ascii>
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
            requires ranges::code_unit_range_for<Range, upp::encoding::ascii>
        [[nodiscard]] static constexpr basic_ascii_string from_ascii_unchecked(Range&& range);

        /// @brief Copy assignment operator. Replaces the contents of this string with a copy of the contents of `other`.
        ///
        constexpr basic_ascii_string& operator=(const basic_ascii_string& other) noexcept(std::is_nothrow_copy_assignable_v<container_type>) =
            default;

        /// @brief Move assignment operator. Replaces the contents of this string with those of `other` using move semantics.
        ///
        /// After the move, `other` is **guaranteed** to be empty.
        ///
        constexpr basic_ascii_string& operator=(basic_ascii_string&& other) noexcept(std::is_nothrow_move_assignable_v<container_type>) = default;

        /// @brief Equality comparison operator.
        ///
        /// @return `underlying() == other.underlying()`.
        ///
        [[nodiscard]] constexpr bool operator==(const basic_ascii_string&) const = default;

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
        [[nodiscard]] constexpr auto chars() const noexcept { return views::decode_valid_ascii(base::code_units()); }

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
            return ranges::impl::char_indices_view<Container, upp::encoding::ascii>{base::code_units()};
        }

        /// @brief Appends a single character to the end of the string.
        ///
        constexpr void push_back(ascii_char ch) { base::push_back_code_unit(ch.value()); }

    private:
        friend base;

        /// @brief Constructs the string directly from the underlying container type.
        ///
        constexpr basic_ascii_string(impl::from_container_t, const Container& other) noexcept(std::is_nothrow_copy_constructible_v<Container>)
            : base{impl::from_container, other}
        {
        }

        /// @brief Constructs the string directly from the underlying container type.
        ///
        constexpr basic_ascii_string(impl::from_container_t, Container&& other) noexcept(std::is_nothrow_move_constructible_v<Container>)
            : base{impl::from_container, std::move(other)}
        {
        }

    private:
        using base::m_container;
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
    class basic_ustring : public basic_string_base<basic_ustring<Encoding, Container>, Encoding, Container>
    {
    private:
        using base = basic_string_base<basic_ustring<Encoding, Container>, Encoding, Container>;

    public:
        static constexpr upp::encoding encoding = Encoding;

        using traits_type        = base::traits_type;
        using container_type     = base::container_type;
        using size_type          = base::size_type;
        using code_unit_type     = base::code_unit_type;
        using char_type          = base::char_type;
        using code_unit_iterator = base::code_unit_iterator;

        static constexpr size_type npos = base::npos;

    public:
        /// @brief Default constructor. Constructs an empty string.
        ///
        constexpr basic_ustring() noexcept(std::is_nothrow_default_constructible_v<container_type>)
            : base()
        {
        }

        /// @brief Copy constructor. Constructs the string with a copy of the contents of `other`.
        ///
        constexpr basic_ustring(const basic_ustring& other) noexcept(std::is_nothrow_copy_constructible_v<container_type>)
            : base{other}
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
            : base{std::move(other)}
        {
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
            : base{alloc}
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
            : base{other, alloc}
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
            : base{std::move(other), alloc}
        {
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
            requires ranges::code_unit_range_for<Range, upp::encoding::utf8>
        [[nodiscard]] static constexpr std::expected<basic_ustring, from_utf8_error> from_utf8(Range&& range);

        /// @brief Constructs a `basic_ustring` from UTF-8 encoded data, replacing decoding errors with `uchar::replacement_character()`s.
        ///
        /// @see from_utf8, from_utf8_unchecked
        ///
        /// @tparam Range Input range of UTF-8 code units. Needs to satisfy `std::ranges::input_range` and
        /// `upp::ranges::code_unit_range_for<Range, upp::encoding::utf8>`.
        ///
        template<std::ranges::input_range Range>
            requires ranges::code_unit_range_for<Range, upp::encoding::utf8>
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
            requires ranges::code_unit_range_for<Range, upp::encoding::utf8>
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
            requires ranges::code_unit_range_for<Range, upp::encoding::utf16>
        [[nodiscard]] static constexpr std::expected<basic_ustring, from_utf16_error> from_utf16(Range&& range);

        /// @brief Constructs a `basic_ustring` from UTF-16 encoded data, replacing decoding errors with `uchar::replacement_character()`s.
        ///
        /// @see from_utf16, from_utf16_unchecked
        ///
        /// @tparam Range Input range of UTF-16 code units. Needs to satisfy `std::ranges::input_range` and
        /// `upp::ranges::code_unit_range_for<Range, upp::encoding::utf16>`.
        ///
        template<std::ranges::input_range Range>
            requires ranges::code_unit_range_for<Range, upp::encoding::utf16>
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
            requires ranges::code_unit_range_for<Range, upp::encoding::utf16>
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
            requires ranges::code_unit_range_for<Range, upp::encoding::utf32>
        [[nodiscard]] static constexpr std::expected<basic_ustring, from_utf32_error> from_utf32(Range&& range);

        /// @brief Constructs a `basic_ustring` from UTF-32 encoded data, replacing decoding errors with `uchar::replacement_character()`s.
        ///
        /// @see from_utf32, from_utf32_unchecked
        ///
        /// @tparam Range Input range of UTF-32 code units. Needs to satisfy `std::ranges::input_range` and
        /// `upp::ranges::code_unit_range_for<Range, upp::encoding::utf32>`.
        ///
        template<std::ranges::input_range Range>
            requires ranges::code_unit_range_for<Range, upp::encoding::utf32>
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
            requires ranges::code_unit_range_for<Range, upp::encoding::utf32>
        [[nodiscard]] static constexpr basic_ustring from_utf32_unchecked(Range&& range);

        /// @brief Copy assignment operator. Replaces the contents of this string with a copy of the contents of `other`.
        ///
        constexpr basic_ustring& operator=(const basic_ustring& other) noexcept(std::is_nothrow_copy_assignable_v<container_type>) = default;

        /// @brief Move assignment operator. Replaces the contents of this string with those of `other` using move semantics.
        ///
        /// After the move, `other` is **guaranteed** to be empty.
        ///
        constexpr basic_ustring& operator=(basic_ustring&& other) noexcept(std::is_nothrow_move_assignable_v<container_type>) = default;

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
        [[nodiscard]] constexpr auto chars() const noexcept { return views::decode_valid<Encoding>(base::code_units()); }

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
        [[nodiscard]] constexpr auto char_indices() const noexcept
        {
            return ranges::impl::char_indices_view<Container, Encoding>{base::code_units()};
        }

        /// @brief Encodes the @p code_point and appends it to the end of the string.
        ///
        constexpr void push_back(uchar code_point)
        {
            if constexpr (traits_type::is_variable_width)
            {
                base::append(traits_type::encode_char(code_point));
            }
            else
                base::push_back_code_unit(code_point.value());
        }

    private:
        friend base;
        friend impl::basic_ustring_impl;

        /// @brief Constructs the string directly from the underlying container type.
        ///
        constexpr basic_ustring(impl::from_container_t, const Container& other) noexcept(std::is_nothrow_copy_constructible_v<Container>)
            : base{impl::from_container, other}
        {
        }

        /// @brief Constructs the string directly from the underlying container type.
        ///
        constexpr basic_ustring(impl::from_container_t, Container&& other) noexcept(std::is_nothrow_move_constructible_v<Container>)
            : base{impl::from_container, std::move(other)}
        {
        }

        [[nodiscard]] static constexpr bool is_first_code_unit_of_code_point(code_unit_type code_unit) noexcept
        {
            if constexpr (Encoding == upp::encoding::utf8)
            {
                return !impl::utf8::is_continuation_byte(std::bit_cast<char8_t>(code_unit));
            }
            else if constexpr (Encoding == upp::encoding::utf16)
            {
                return !impl::utf16::is_low_surrogate(std::bit_cast<char16_t>(code_unit));
            }
            else
                return true;
        }

        [[nodiscard]] static constexpr std::string make_invalid_char_boundary_error_msg(
            const char* function, const char* variable, // NOLINT(bugprone-easily-swappable-parameters)
            std::string_view msg_template1, std::string_view msg_template2, std::size_t index)
        {
            constexpr std::string_view msg_template3 = [] {
                if constexpr (Encoding == upp::encoding::utf8)
                    return ") is not a valid UTF-8 code point boundary";
                else
                    return ") is not a valid UTF-16 code point boundary";
            }();

            const std::string_view function_sv{function};
            const std::string_view variable_sv{variable};

            const std::string index_str = std::to_string(index);

            std::string msg;
            msg.reserve(function_sv.size() + msg_template1.size() + variable_sv.size() + msg_template2.size() + index_str.size() +
                        msg_template3.size());

            msg.append(function_sv);
            msg.append(msg_template1);
            msg.append(variable_sv);
            msg.append(msg_template2);
            msg.append(index_str);
            msg.append(msg_template3);

            return msg;
        }

        /// @pre `index <= m_container.size()`
        ///
        constexpr void validate_char_boundary(size_type index, const char* function, const char* variable) const
        {
            if (index != m_container.size() && !is_first_code_unit_of_code_point(m_container[index])) [[unlikely]]
            {
                constexpr std::string_view msg_template1 = ": index `";
                constexpr std::string_view msg_template2 = "` (which is ";

                throw invalid_char_boundary_error{make_invalid_char_boundary_error_msg(function, variable, msg_template1, msg_template2, index)};
            }
        }

        constexpr void validate_char_boundary(code_unit_iterator it, const char* function, const char* variable) const
        {
            if (it != m_container.end() && !is_first_code_unit_of_code_point(*it)) [[unlikely]]
            {
                constexpr std::string_view msg_template1 = ": iterator `";
                constexpr std::string_view msg_template2 = "` (at index ";

                const auto index = static_cast<std::size_t>(it - m_container.begin());

                throw invalid_char_boundary_error{make_invalid_char_boundary_error_msg(function, variable, msg_template1, msg_template2, index)};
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
        template<upp::encoding SourceEncoding, typename SizeType>
            requires unicode_encoding<SourceEncoding>
        constexpr void reserve_for_transcoding_from(SizeType source_size)
            requires reservable_container<Container>
        {
            // Note: In a lot of places this function caps overflowing values at their max value.
            // This is done because the upper bound is very often severely over-allocating (which is intended).

            size_type converted_source_size;

            // Safely convert source_size to converted_source_size

            constexpr size_type max_size_type = static_cast<size_type>(-1);

            if constexpr (std::is_signed_v<SizeType> || sizeof(SizeType) > sizeof(size_type))
            {
                if (std::in_range<size_type>(source_size))
                    converted_source_size = static_cast<size_type>(source_size);
                else
                    converted_source_size = max_size_type;
            }
            else
            {
                converted_source_size = static_cast<size_type>(source_size);
            }

            // Calculate upper bound size

            size_type upper_bound_size;

            static constexpr size_type upper_bound_factor = impl::utf_transcoding_upper_bound_size_hint_factor<size_type, SourceEncoding, Encoding>;

            if (converted_source_size > max_size_type / upper_bound_factor) // check for multiplication overflow
                upper_bound_size = max_size_type;
            else
                upper_bound_size = converted_source_size * upper_bound_factor;

            // Check for upper_bound_size being greater than max_size()

            const size_type max_s = base::max_size();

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

    private:
        using base::m_container;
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