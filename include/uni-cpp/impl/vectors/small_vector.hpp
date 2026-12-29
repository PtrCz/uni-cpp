#ifndef UNI_CPP_IMPL_VECTORS_SMALL_VECTOR_HPP
#define UNI_CPP_IMPL_VECTORS_SMALL_VECTOR_HPP

#include "base.hpp"
#include "../no_unique_address.hpp"

#include <cstddef>
#include <array>
#include <memory>
#include <type_traits>
#include <concepts>
#include <stdexcept>
#include <iterator>
#include <initializer_list>

#ifdef _LIBCPP_VERSION
#if __has_include(<__algorithm/copy.h>)
#include <__algorithm/copy.h>
#else
#include <algorithm>
#endif
#endif

namespace upp::impl::vectors_impl
{
    template<std::integral T>
    [[nodiscard]] constexpr T(min)(T a, T b) noexcept
    {
        return a < b ? a : b;
    }

    template<std::integral T>
    [[nodiscard]] constexpr T(max)(T a, T b) noexcept
    {
        return a > b ? a : b;
    }

    template<typename T, std::size_t InplaceCapacity>
    class small_vector
    {
    private:
        struct tag_type
        {
        };

        using storage_value_type = std::conditional_t<char_like<T>, uninitialized<T>, T>;
        using inplace_storage    = std::array<storage_value_type, InplaceCapacity>;
        using allocator_type     = std::allocator<storage_value_type>;
        using alloc_traits       = std::allocator_traits<allocator_type>;

    public:
        using value_type      = T;
        using size_type       = std::size_t;
        using difference_type = std::ptrdiff_t;
        using reference       = value_type&;
        using const_reference = const value_type&;
        using pointer         = value_type*;
        using const_pointer   = const value_type*;

        using iterator       = std::conditional_t<char_like<T>, iterator_to_uninitialized<tag_type, T, false>, pointer>;
        using const_iterator = std::conditional_t<char_like<T>, iterator_to_uninitialized<tag_type, T, true>, const_pointer>;

    public:
        constexpr small_vector() noexcept
        {
            if consteval
            {
                // In constant evaluation the array can't be uninitialized.
                m_inplace_storage.fill(storage_value_type{});
            }

            m_begin = m_end = m_inplace_storage.data();
            m_storage_end   = m_inplace_storage.data() + InplaceCapacity;
        }

        constexpr small_vector(const small_vector& other)
            : m_allocator(alloc_traits::select_on_container_copy_construction(other.m_allocator))
        {
            if consteval
            {
                // In constant evaluation the array can't be uninitialized.
                m_inplace_storage.fill(storage_value_type{});
            }

            const size_type other_size = other.size();

            if (other_size <= InplaceCapacity)
            {
                m_begin       = m_inplace_storage.data();
                m_end         = m_begin + other_size;
                m_storage_end = m_inplace_storage.data() + InplaceCapacity;

                std::copy(other.m_begin, other.m_end, m_begin);
            }
            else
            {
                const auto allocation = allocate_at_least_and_copy_from(other_size, other.m_begin, other.m_end);

                m_begin       = allocation.ptr;
                m_end         = allocation.ptr + other_size;
                m_storage_end = allocation.ptr + allocation.count;
            }
        }

        constexpr small_vector(small_vector&& other) noexcept
            : m_allocator(std::move(other.m_allocator))
        {
            if consteval
            {
                // In constant evaluation the array can't be uninitialized.
                m_inplace_storage.fill(storage_value_type{});
            }

            move_semantics_steal_data_from(std::move(other));
        }

        /// @pre `ilist.size() <= InplaceCapacity`
        ///
        constexpr small_vector(std::initializer_list<T> ilist) noexcept
        {
            if consteval
            {
                // In constant evaluation the array can't be uninitialized.
                m_inplace_storage.fill(storage_value_type{});
            }

            m_begin       = m_inplace_storage.data();
            m_end         = m_begin + ilist.size();
            m_storage_end = m_begin + InplaceCapacity;

            if constexpr (char_like<T>)
            {
                auto       first = ilist.begin();
                const auto last  = ilist.end();

                for (auto it = m_begin; first != last; static_cast<void>(++first), static_cast<void>(++it))
                {
                    std::construct_at(&it->value, *first);
                }
            }
            else
            {
                std::copy(ilist.begin(), ilist.end(), m_begin);
            }
        }

        constexpr small_vector& operator=(const small_vector& other)
        {
            if (this == std::addressof(other))
                return *this;

            const size_type other_size = other.size();

            if (capacity() < other_size)
            {
                const auto allocation = allocate_at_least_and_copy_from(other_size, other.m_begin, other.m_end);

                free_current_storage();

                m_begin       = allocation.ptr;
                m_end         = allocation.ptr + other_size;
                m_storage_end = allocation.ptr + allocation.count;
            }
            else
            {
                std::copy(other.m_begin, other.m_end, m_begin);

                m_end = m_begin + other_size;
            }

            return *this;
        }

        constexpr small_vector& operator=(small_vector&& other) noexcept
        {
            if (this == std::addressof(other))
                return *this;

            free_current_storage();

            m_allocator = std::move(other.m_allocator);

            move_semantics_steal_data_from(std::move(other));

            return *this;
        }

        constexpr ~small_vector() noexcept { free_current_storage(); }

        constexpr void swap(small_vector& other) noexcept
        {
            if (this == std::addressof(other))
                return;

            const bool this_uses_heap  = uses_heap_storage();
            const bool other_uses_heap = other.uses_heap_storage();

            if (this_uses_heap && other_uses_heap)
            {
                std::ranges::swap(m_begin, other.m_begin);
                std::ranges::swap(m_end, other.m_end);
                std::ranges::swap(m_storage_end, other.m_storage_end);
            }
            else if (this_uses_heap)
            {
                swap_mixed_storage(*this, other);
            }
            else if (other_uses_heap)
            {
                swap_mixed_storage(other, *this);
            }
            else
            {
                const size_type this_size  = size();
                const size_type other_size = other.size();

                std::ranges::swap(m_inplace_storage, other.m_inplace_storage);

                m_end       = m_begin + other_size;
                other.m_end = other.m_begin + this_size;
            }
        }

        [[nodiscard]] constexpr size_type size() const noexcept { return static_cast<size_type>(m_end - m_begin); }
        [[nodiscard]] constexpr size_type capacity() const noexcept { return static_cast<size_type>(m_storage_end - m_begin); }
        [[nodiscard]] constexpr bool      empty() const noexcept { return m_begin == m_end; }

        [[nodiscard]] constexpr size_type max_size() const noexcept
        {
            constexpr size_type max_size_type = static_cast<size_type>(-1);
            constexpr size_type max_diff_type = max_size_type >> 1u;

            const size_type max_allocation = alloc_traits::max_size(m_allocator);

            return (vectors_impl::min)(max_allocation, max_diff_type);
        }

        constexpr void reserve(size_type new_capacity)
        {
            const size_type current_capacity = capacity();

            if (current_capacity >= new_capacity)
                return;

            grow_by_at_least(new_capacity - current_capacity);
        }

        constexpr void shrink_to_fit()
        {
            if (uses_inplace_storage())
                return;

            const size_type sz = size();

            if (sz <= InplaceCapacity)
            {
                std::copy(m_begin, m_end, m_inplace_storage.data());

                free_current_storage();

                m_begin       = m_inplace_storage.data();
                m_end         = m_begin + sz;
                m_storage_end = m_inplace_storage.data() + InplaceCapacity;
            }
            else
            {
                if (sz == capacity())
                    return;

                const auto allocation_ptr = alloc_traits::allocate(m_allocator, sz);

                // Note: storage_value_type is trivially copy constructible/assignable
                // Note: storage_value_type satisfies ImplicitLifetimeType requirements

                // Clang workaround
                if consteval
                {
                    const auto end = allocation_ptr + sz;

                    for (auto ptr = allocation_ptr; ptr != end; ++ptr)
                        std::construct_at(ptr);
                }

                std::copy(m_begin, m_end, allocation_ptr);

                free_current_storage();

                m_begin       = allocation_ptr;
                m_end         = allocation_ptr + sz;
                m_storage_end = m_end;
            }
        }

        constexpr void clear() noexcept
        {
            // storage_value_type is trivially destructible
            m_end = m_begin;
        }

        constexpr void push_back(T value)
        {
            if (m_end == m_storage_end)
                grow_by_at_least(1uz);

            if constexpr (char_like<T>)
                std::construct_at(&m_end->value, value);
            else
                std::construct_at(m_end, value);

            ++m_end;
        }

        template<std::forward_iterator It>
        constexpr void append(It first, It last)
        {
            const size_type range_size = static_cast<size_type>(std::ranges::distance(first, last));

            reserve(size() + range_size);

            for (auto out = m_end; first != last; static_cast<void>(++first), static_cast<void>(++out))
            {
                if constexpr (char_like<T>)
                    std::construct_at(&out->value, *first);
                else
                    std::construct_at(out, *first);
            }

            m_end += range_size;
        }

        constexpr iterator erase(const_iterator pos) noexcept
        {
            const size_type           offset = static_cast<size_type>(pos - cbegin());
            storage_value_type* const ptr    = m_begin + offset;

            std::copy(ptr + 1, m_end, ptr);

            --m_end;

            if constexpr (char_like<T>)
                return make_iterator_to_uninitialized<tag_type, T, false>(ptr);
            else
                return ptr;
        }

        constexpr void pop_back() noexcept
        {
            // storage_value_type is trivially destructible
            --m_end;
        }

        /// @pre `n <= size()`
        ///
        constexpr void erase_n_last_elements(size_type n) noexcept { m_end -= n; }

        [[nodiscard]] constexpr reference operator[](size_type index) noexcept
        {
            if constexpr (char_like<T>)
                return m_begin[index].value;
            else
                return m_begin[index];
        }
        [[nodiscard]] constexpr const_reference operator[](size_type index) const noexcept
        {
            if constexpr (char_like<T>)
                return m_begin[index].value;
            else
                return m_begin[index];
        }

        [[nodiscard]] friend constexpr bool operator==(const small_vector& x, const small_vector& y) noexcept
        {
            if (x.size() != y.size())
                return false;

            return std::equal(x.cbegin(), x.cend(), y.cbegin());
        }

        [[nodiscard]] constexpr iterator begin() noexcept
        {
            if constexpr (char_like<T>)
                return make_iterator_to_uninitialized<tag_type, T, false>(m_begin);
            else
                return m_begin;
        }
        [[nodiscard]] constexpr const_iterator begin() const noexcept
        {
            if constexpr (char_like<T>)
                return make_iterator_to_uninitialized<tag_type, T, true>(m_begin);
            else
                return m_begin;
        }
        [[nodiscard]] constexpr const_iterator cbegin() const noexcept { return begin(); }

        [[nodiscard]] constexpr iterator end() noexcept
        {
            if constexpr (char_like<T>)
                return make_iterator_to_uninitialized<tag_type, T, false>(m_end);
            else
                return m_end;
        }
        [[nodiscard]] constexpr const_iterator end() const noexcept
        {
            if constexpr (char_like<T>)
                return make_iterator_to_uninitialized<tag_type, T, true>(m_end);
            else
                return m_end;
        }
        [[nodiscard]] constexpr const_iterator cend() const noexcept { return end(); }

    private:
        [[nodiscard]] constexpr bool uses_inplace_storage() const noexcept { return m_begin == m_inplace_storage.data(); }
        [[nodiscard]] constexpr bool uses_heap_storage() const noexcept { return m_begin != m_inplace_storage.data(); }

        constexpr void move_semantics_steal_data_from(small_vector&& other) noexcept
        {
            const size_type other_size = other.size();

            if (other.uses_inplace_storage())
            {
                m_begin       = m_inplace_storage.data();
                m_end         = m_begin + other_size;
                m_storage_end = m_begin + InplaceCapacity;

                std::copy(other.m_begin, other.m_end, m_begin);

                other.clear();
            }
            else
            {
                m_begin       = other.m_begin;
                m_end         = other.m_end;
                m_storage_end = other.m_storage_end;

                other.m_begin       = other.m_inplace_storage.data();
                other.m_end         = other.m_begin;
                other.m_storage_end = other.m_begin + InplaceCapacity;
            }
        }

        static constexpr void swap_mixed_storage(small_vector& heap_storage, small_vector& inplace_storage) noexcept
        {
            const auto heap_begin       = heap_storage.m_begin;
            const auto heap_end         = heap_storage.m_end;
            const auto heap_storage_end = heap_storage.m_storage_end;

            heap_storage.m_begin       = heap_storage.m_inplace_storage.data();
            heap_storage.m_end         = heap_storage.m_begin + inplace_storage.size();
            heap_storage.m_storage_end = heap_storage.m_begin + InplaceCapacity;

            std::copy(inplace_storage.m_begin, inplace_storage.m_end, heap_storage.m_begin);

            inplace_storage.m_begin       = heap_begin;
            inplace_storage.m_end         = heap_end;
            inplace_storage.m_storage_end = heap_storage_end;
        }

        /// @pre @p minimum_new_capacity <= `max_size()`
        ///
        [[nodiscard]] constexpr size_type calculate_new_capacity(size_type minimum_new_capacity) const noexcept
        {
            const size_type old_capacity     = capacity();
            const size_type doubled_capacity = old_capacity + old_capacity; // overflow safe, see `max_size()` impl

            const size_type new_capacity = (vectors_impl::max)(minimum_new_capacity, doubled_capacity);

            return (vectors_impl::min)(new_capacity, max_size());
        }

        /// @pre @p new_capacity != 0
        /// @pre @p new_capacity <= `max_size()`
        ///
        [[nodiscard]] constexpr auto allocate_at_least(size_type new_capacity)
        {
            auto alloc_result = alloc_traits::allocate_at_least(m_allocator, new_capacity);

            if (alloc_result.count > new_capacity)
            {
                const size_type max = max_size();

                if (alloc_result.count > max) [[unlikely]]
                    alloc_result.count = max;
            }

            return alloc_result;
        }

        /// @pre @p new_capacity != 0
        /// @pre @p new_capacity <= `max_size()`
        ///
        [[nodiscard]] constexpr auto allocate_at_least_and_copy_from(size_type new_capacity, storage_value_type* first, storage_value_type* last)
        {
            const auto allocation = allocate_at_least(new_capacity);

            // Note: storage_value_type is trivially copy constructible/assignable
            // Note: storage_value_type satisfies ImplicitLifetimeType requirements

            // Clang workaround
            if consteval
            {
                const auto end = allocation.ptr + allocation.count;

                for (auto ptr = allocation.ptr; ptr != end; ++ptr)
                    std::construct_at(ptr);
            }

            std::copy(first, last, allocation.ptr);

            return allocation;
        }

        /// @pre @p n != 0
        ///
        constexpr void grow_by_at_least(size_type n)
        {
            constexpr size_type max_size_type = static_cast<size_type>(-1);
            constexpr size_type max_diff_type = max_size_type >> 1u;

            const size_type old_capacity = capacity();
            const size_type max_capacity = max_size();

            const size_type old_size = size();

            if (n > max_diff_type || old_capacity + n > max_capacity)
                throw std::length_error{"small_vector: new_capacity > max_size()"};

            const size_type new_capacity = calculate_new_capacity(old_capacity + n);

            const auto allocation = allocate_at_least_and_copy_from(new_capacity, m_begin, m_end);

            free_current_storage();

            m_begin       = allocation.ptr;
            m_end         = allocation.ptr + old_size;
            m_storage_end = allocation.ptr + allocation.count;
        }

        constexpr void deallocate_current_heap_storage() noexcept
        {
            // storage_value_type is trivially destructible

            m_allocator.deallocate(m_begin, capacity());
        }

        constexpr void free_current_storage() noexcept
        {
            if (uses_heap_storage())
                deallocate_current_heap_storage();
        }

    private:
        storage_value_type* m_begin;
        storage_value_type* m_end;
        storage_value_type* m_storage_end;

        inplace_storage m_inplace_storage;

        UNI_CPP_IMPL_NO_UNIQUE_ADDRESS allocator_type m_allocator{};
    };

    template<typename T, std::size_t InplaceCapacity>
    constexpr void swap(small_vector<T, InplaceCapacity>& lhs, small_vector<T, InplaceCapacity>& rhs) noexcept
    {
        lhs.swap(rhs);
    }
} // namespace upp::impl::vectors_impl

namespace upp::impl
{
    template<typename T, std::size_t InplaceCapacity>
        requires(InplaceCapacity != 0uz) && (std::integral<T> || vectors_impl::char_like<T>)
    using small_vector = vectors_impl::small_vector<T, InplaceCapacity>;
}

#endif // UNI_CPP_IMPL_VECTORS_SMALL_VECTOR_HPP