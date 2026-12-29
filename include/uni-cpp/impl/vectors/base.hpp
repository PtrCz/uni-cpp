#ifndef UNI_CPP_IMPL_VECTORS_BASE_HPP
#define UNI_CPP_IMPL_VECTORS_BASE_HPP

#include <concepts>
#include <cstddef>
#include <type_traits>
#include <iterator>

namespace upp::impl::vectors_impl
{
    template<typename T>
    concept char_like = requires(T ch) {
        { ch.value() } -> std::integral;
        { T::from_unchecked(ch.value()) } -> std::same_as<T>;
    };

    template<char_like T>
    union uninitialized {
        constexpr uninitialized() noexcept {}

        constexpr uninitialized(T val) noexcept
            : value{val}
        {
        }

        T value;
    };

    template<typename ContainerTag, typename T, bool Const>
    class iterator_to_uninitialized;

    template<typename ContainerTag, typename T, bool Const>
    [[nodiscard]] constexpr iterator_to_uninitialized<ContainerTag, T, Const> make_iterator_to_uninitialized(
        std::conditional_t<Const, const uninitialized<T>*, uninitialized<T>*> p) noexcept;

    template<typename ContainerTag, typename T, bool Const>
    class iterator_to_uninitialized
    {
    private:
        using uninitialized_t         = uninitialized<T>;
        using uninitialized_pointer_t = std::conditional_t<Const, const uninitialized_t*, uninitialized_t*>;

        template<typename ContainerTag2, typename T2, bool Const2>
        friend class iterator_to_uninitialized;

    public:
        using iterator_concept  = std::random_access_iterator_tag;
        using iterator_category = std::random_access_iterator_tag;
        using value_type        = T;
        using difference_type   = std::ptrdiff_t;
        using pointer           = std::conditional_t<Const, const T*, T*>;
        using reference         = std::conditional_t<Const, const T&, T&>;

    public:
        constexpr iterator_to_uninitialized() noexcept = default;

        /// @brief Constructs a `const` iterator from a non-`const` iterator.
        ///
        constexpr iterator_to_uninitialized(iterator_to_uninitialized<ContainerTag, T, !Const> i) noexcept
            requires Const
            : m_pointer{i.m_pointer}
        {
        }

        [[nodiscard]] constexpr reference operator*() const noexcept { return m_pointer->value; }
        [[nodiscard]] constexpr pointer   operator->() const noexcept { return &m_pointer->value; }

        constexpr iterator_to_uninitialized& operator++() noexcept
        {
            ++m_pointer;
            return *this;
        }
        constexpr iterator_to_uninitialized operator++(int) noexcept
        {
            iterator_to_uninitialized tmp = *this;
            ++*this;
            return tmp;
        }

        constexpr iterator_to_uninitialized& operator--() noexcept
        {
            --m_pointer;
            return *this;
        }
        constexpr iterator_to_uninitialized operator--(int) noexcept
        {
            iterator_to_uninitialized tmp = *this;
            --*this;
            return tmp;
        }

        constexpr iterator_to_uninitialized& operator+=(difference_type n) noexcept
        {
            m_pointer += n;
            return *this;
        }
        constexpr iterator_to_uninitialized& operator-=(difference_type n) noexcept
        {
            m_pointer -= n;
            return *this;
        }

        [[nodiscard]] constexpr reference operator[](difference_type n) const noexcept { return (m_pointer + n)->value; }

        [[nodiscard]] friend constexpr bool operator==(iterator_to_uninitialized x, iterator_to_uninitialized y) noexcept
        {
            return x.m_pointer == y.m_pointer;
        }
        [[nodiscard]] friend constexpr auto operator<=>(iterator_to_uninitialized x, iterator_to_uninitialized y) noexcept
        {
            return x.m_pointer <=> y.m_pointer;
        }

        [[nodiscard]] friend constexpr iterator_to_uninitialized operator+(iterator_to_uninitialized i, difference_type n) noexcept
        {
            return iterator_to_uninitialized{i.m_pointer + n};
        }
        [[nodiscard]] friend constexpr iterator_to_uninitialized operator+(difference_type n, iterator_to_uninitialized i) noexcept
        {
            return iterator_to_uninitialized{i.m_pointer + n};
        }

        [[nodiscard]] friend constexpr iterator_to_uninitialized operator-(iterator_to_uninitialized i, difference_type n) noexcept
        {
            return iterator_to_uninitialized{i.m_pointer - n};
        }

        [[nodiscard]] friend constexpr difference_type operator-(iterator_to_uninitialized x, iterator_to_uninitialized y) noexcept
        {
            return x.m_pointer - y.m_pointer;
        }

    private:
        explicit constexpr iterator_to_uninitialized(uninitialized_pointer_t p) noexcept
            : m_pointer{p}
        {
        }

        friend constexpr uninitialized_pointer_t get_underlying_pointer(iterator_to_uninitialized it) noexcept { return it.m_pointer; }

        friend constexpr iterator_to_uninitialized<ContainerTag, T, Const> make_iterator_to_uninitialized<ContainerTag, T, Const>(
            std::conditional_t<Const, const uninitialized<T>*, uninitialized<T>*> p) noexcept;

    private:
        uninitialized_pointer_t m_pointer{};
    };

    template<typename ContainerTag, typename T, bool Const>
    [[nodiscard]] constexpr iterator_to_uninitialized<ContainerTag, T, Const> make_iterator_to_uninitialized(
        std::conditional_t<Const, const uninitialized<T>*, uninitialized<T>*> p) noexcept
    {
        return iterator_to_uninitialized<ContainerTag, T, Const>{p};
    }
} // namespace upp::impl::vectors_impl

#endif // UNI_CPP_IMPL_VECTORS_BASE_HPP