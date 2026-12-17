#pragma once
#include <ranges>
#include <tuple>
#include <iterator>
#include <type_traits>

namespace kf
{
    namespace backport::ranges
    {
        // Simplified backport of C++26 std::ranges::concat_view: supports only forward common ranges
        template<std::ranges::forward_range... Ranges>
            requires (sizeof...(Ranges) > 0) && (std::ranges::view<Ranges> && ...) && (std::ranges::common_range<Ranges> && ...)
        class concat_view : public std::ranges::view_interface<concat_view<Ranges...>>
        {
        private:
            static constexpr size_t N = sizeof...(Ranges);

        public:
            concat_view() requires (std::default_initializable<Ranges> && ...) = default;

            constexpr explicit concat_view(Ranges... bases)
                : m_bases(std::move(bases)...)
            {
            }

            constexpr auto begin()
            {
                iterator it{ &m_bases, 0, std::apply([](auto&... base) { return iterator_tuple{ std::ranges::begin(base)... }; }, m_bases) };
                it.satisfy();
                return it;
            }

            constexpr auto end()
            {
                return iterator{ &m_bases, N, std::apply([](auto&... base) { return iterator_tuple{ std::ranges::end(base)... }; }, m_bases) };
            }

        private:
            using base_tuple = std::tuple<Ranges...>;
            using iterator_tuple = std::tuple<std::ranges::iterator_t<Ranges>...>;

            class iterator
            {
            public:
                using iterator_concept = std::forward_iterator_tag;
                using iterator_category = std::forward_iterator_tag;
                using value_type = std::common_type_t<std::ranges::range_value_t<Ranges>...>;
                using difference_type = std::ptrdiff_t;
                using reference = std::common_reference_t<std::ranges::range_reference_t<Ranges>...>;

                iterator() = default;

                constexpr iterator(base_tuple* bases, size_t index, iterator_tuple current)
                    : m_bases(bases)
                    , m_index(index)
                    , m_current(std::move(current))
                {
                }

                constexpr reference operator*() const
                {
                    return deref();
                }

                constexpr iterator& operator++()
                {
                    next();
                    satisfy();
                    return *this;
                }

                constexpr iterator operator++(int)
                {
                    auto tmp = *this;
                    ++*this;
                    return tmp;
                }

                // Iterators of exhausted ranges are at their ends and iterators of not yet visited ranges
                // are at their begins, so two iterators are equal iff their indexes and positions are equal.
                constexpr bool operator==(const iterator& other) const
                {
                    return m_index == other.m_index && m_current == other.m_current;
                }

            private:
                friend class concat_view;

                template<size_t I = 0>
                constexpr reference deref() const
                {
                    if constexpr (I + 1 < N)
                    {
                        if (m_index != I)
                        {
                            return deref<I + 1>();
                        }
                    }

                    return *std::get<I>(m_current);
                }

                template<size_t I = 0>
                constexpr void next()
                {
                    if constexpr (I < N)
                    {
                        if (m_index == I)
                        {
                            ++std::get<I>(m_current);
                            return;
                        }

                        next<I + 1>();
                    }
                }

                // Skips exhausted (or empty) ranges
                template<size_t I = 0>
                constexpr void satisfy()
                {
                    if constexpr (I < N)
                    {
                        if (m_index == I)
                        {
                            if (std::get<I>(m_current) != std::ranges::end(std::get<I>(*m_bases)))
                            {
                                return;
                            }

                            ++m_index;
                        }

                        satisfy<I + 1>();
                    }
                }

            private:
                base_tuple* m_bases = nullptr;
                size_t m_index = N;
                iterator_tuple m_current{};
            };

        private:
            base_tuple m_bases{};
        };

        class concat_fn
        {
        public:
            template<std::ranges::viewable_range... Rs> requires (sizeof...(Rs) > 0) && (std::ranges::forward_range<Rs> && ...)
            constexpr auto operator()(Rs&&... rs) const
            {
                return concat_view<std::views::all_t<Rs>...>(std::views::all(std::forward<Rs>(rs))...);
            }
        };
    }
}

#if !defined(__cpp_lib_ranges_concat) // backport for older compilers

// Placed into std::ranges::views (not kf::views) to keep `views::concat` unambiguous with `using namespace kf; using namespace std;`
namespace std::ranges::views
{
    inline constexpr kf::backport::ranges::concat_fn concat;
}

#endif
