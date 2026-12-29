#ifndef UNI_CPP_IMPL_VECTORS_INPLACE_VECTOR_HPP
#define UNI_CPP_IMPL_VECTORS_INPLACE_VECTOR_HPP

#include "base.hpp"

#include <array>
#include <memory>
#include <initializer_list>
#include <cstdint>

namespace upp::impl::vectors_impl
{
    template<typename T, std::uint8_t N>
    class inplace_vector;

    template<std::integral T, std::uint8_t N>
    class inplace_vector<T, N>
    {
    private:
        static constexpr std::size_t capacity{N};

    public:
        using value_type      = T;
        using size_type       = std::size_t;
        using difference_type = std::ptrdiff_t;
        using reference       = value_type&;
        using const_reference = const value_type&;
        using pointer         = value_type*;
        using const_pointer   = const value_type*;
        using iterator        = pointer;
        using const_iterator  = const_pointer;

    public:
        constexpr inplace_vector() noexcept
        {
            if consteval
            {
                // In constant evaluation the array can't be uninitialized.
                m_data.fill(T{});
            }
        }

        /// @pre `ilist.size() <= N`
        ///
        constexpr inplace_vector(std::initializer_list<T> ilist) noexcept
        {
            if consteval
            {
                // In constant evaluation the array can't be uninitialized.
                m_data.fill(T{});
            }

            for (const T value : ilist)
                unchecked_push_back(value);
        }

        [[nodiscard]] constexpr size_type size() const noexcept { return static_cast<size_type>(m_size); }
        [[nodiscard]] constexpr bool      empty() const noexcept { return m_size == 0; }

        [[nodiscard]] constexpr pointer       data() noexcept { return m_data.data(); }
        [[nodiscard]] constexpr const_pointer data() const noexcept { return m_data.data(); }

        constexpr void clear() noexcept { m_size = 0; }

        constexpr reference unchecked_push_back(T value) noexcept { return m_data[static_cast<std::size_t>(m_size++)] = value; }

        [[nodiscard]] constexpr reference       operator[](size_type index) noexcept { return m_data[index]; }
        [[nodiscard]] constexpr const_reference operator[](size_type index) const noexcept { return m_data[index]; }

        [[nodiscard]] friend constexpr bool operator==(const inplace_vector& x, const inplace_vector& y) noexcept
        {
            if (x.size() != y.size())
                return false;

            return std::equal(x.cbegin(), x.cend(), y.cbegin());
        }

        [[nodiscard]] constexpr iterator       begin() noexcept { return m_data.data(); }
        [[nodiscard]] constexpr const_iterator begin() const noexcept { return m_data.data(); }
        [[nodiscard]] constexpr const_iterator cbegin() const noexcept { return begin(); }

        [[nodiscard]] constexpr iterator       end() noexcept { return m_data.data() + m_size; }
        [[nodiscard]] constexpr const_iterator end() const noexcept { return m_data.data() + m_size; }
        [[nodiscard]] constexpr const_iterator cend() const noexcept { return end(); }

    private:
        std::array<T, capacity> m_data;
        std::uint8_t            m_size{};
    };

    template<char_like T, std::uint8_t N>
    class inplace_vector<T, N>
    {
    private:
        static constexpr std::size_t capacity{N};

        using uninitialized_t = uninitialized<T>;

        struct tag_type
        {
        };

    public:
        using value_type      = T;
        using size_type       = std::size_t;
        using difference_type = std::ptrdiff_t;
        using reference       = value_type&;
        using const_reference = const value_type&;
        using pointer         = value_type*;
        using const_pointer   = const value_type*;
        using iterator        = iterator_to_uninitialized<tag_type, T, false>;
        using const_iterator  = iterator_to_uninitialized<tag_type, T, true>;

    public:
        constexpr inplace_vector() noexcept = default;

        /// @pre `ilist.size() <= N`
        ///
        constexpr inplace_vector(std::initializer_list<T> ilist) noexcept
        {
            for (T value : ilist)
                unchecked_push_back(value);
        }

        [[nodiscard]] constexpr size_type size() const noexcept { return static_cast<size_type>(m_size); }
        [[nodiscard]] constexpr bool      empty() const noexcept { return m_size == 0; }

        constexpr void clear() noexcept { m_size = 0; }

        constexpr reference unchecked_push_back(T value) noexcept
        {
            auto& storage_ref = m_data[static_cast<std::size_t>(m_size++)];

            std::construct_at(&storage_ref.value, value);

            return storage_ref.value;
        }

        [[nodiscard]] constexpr reference       operator[](size_type index) noexcept { return m_data[index].value; }
        [[nodiscard]] constexpr const_reference operator[](size_type index) const noexcept { return m_data[index].value; }

        [[nodiscard]] friend constexpr bool operator==(const inplace_vector& x, const inplace_vector& y) noexcept
        {
            if (x.size() != y.size())
                return false;

            return std::equal(x.cbegin(), x.cend(), y.cbegin());
        }

        [[nodiscard]] constexpr iterator       begin() noexcept { return make_iterator_to_uninitialized<tag_type, T, false>(m_data.data()); }
        [[nodiscard]] constexpr const_iterator begin() const noexcept { return make_iterator_to_uninitialized<tag_type, T, true>(m_data.data()); }
        [[nodiscard]] constexpr const_iterator cbegin() const noexcept { return begin(); }

        [[nodiscard]] constexpr iterator       end() noexcept { return make_iterator_to_uninitialized<tag_type, T, false>(m_data.data() + m_size); }
        [[nodiscard]] constexpr const_iterator end() const noexcept
        {
            return make_iterator_to_uninitialized<tag_type, T, true>(m_data.data() + m_size);
        }
        [[nodiscard]] constexpr const_iterator cend() const noexcept { return end(); }

    private:
        std::array<uninitialized_t, capacity> m_data;
        std::uint8_t                          m_size{};
    };
} // namespace upp::impl::vectors_impl

namespace upp::impl
{
    template<typename T, std::size_t N>
        requires(std::integral<T> || vectors_impl::char_like<T>) && (N > 0uz && N < 255uz)
    using inplace_vector = vectors_impl::inplace_vector<T, static_cast<std::uint8_t>(N)>;
}

#endif // UNI_CPP_IMPL_VECTORS_INPLACE_VECTOR_HPP