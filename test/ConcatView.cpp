#include "pch.h"
#include <kf/stl/backport/ranges/ranges>

SCENARIO("views::concat")
{
    GIVEN("single array with 3 elements: 1,2,3")
    {
        std::array<int, 3> arr = { 1, 2, 3 };

        WHEN("concat view is created")
        {
            auto view = std::views::concat(arr);

            THEN("view contains 1,2,3")
            {
                std::array<int, 3> expected = { 1, 2, 3 };

                REQUIRE(std::equal(view.begin(), view.end(), expected.begin(), expected.end()));
            }
        }
    }

    GIVEN("two arrays: 1,2 and 3,4,5")
    {
        std::array<int, 2> arr1 = { 1, 2 };
        std::array<int, 3> arr2 = { 3, 4, 5 };

        WHEN("concat view is created")
        {
            auto view = std::views::concat(arr1, arr2);

            THEN("view contains 1,2,3,4,5")
            {
                std::array<int, 5> expected = { 1, 2, 3, 4, 5 };

                REQUIRE(std::equal(view.begin(), view.end(), expected.begin(), expected.end()));
            }

            THEN("distance between begin and end is 5")
            {
                REQUIRE(std::ranges::distance(view.begin(), view.end()) == 5);
            }
        }

        WHEN("elements are modified through the view")
        {
            for (auto& x : std::views::concat(arr1, arr2))
            {
                x *= 10;
            }

            THEN("source arrays are modified")
            {
                std::array<int, 2> expected1 = { 10, 20 };
                std::array<int, 3> expected2 = { 30, 40, 50 };

                REQUIRE(arr1 == expected1);
                REQUIRE(arr2 == expected2);
            }
        }
    }

    GIVEN("empty range, array 1,2, empty range, array 3")
    {
        std::span<int> empty1;
        std::array<int, 2> arr1 = { 1, 2 };
        std::span<int> empty2;
        std::array<int, 1> arr2 = { 3 };

        WHEN("concat view is created")
        {
            auto view = std::views::concat(empty1, arr1, empty2, arr2);

            THEN("empty ranges are skipped and view contains 1,2,3")
            {
                std::array<int, 3> expected = { 1, 2, 3 };

                REQUIRE(std::equal(view.begin(), view.end(), expected.begin(), expected.end()));
            }
        }
    }

    GIVEN("two empty ranges")
    {
        std::span<int> empty1;
        std::span<int> empty2;

        WHEN("concat view is created")
        {
            auto view = std::views::concat(empty1, empty2);

            THEN("view is empty")
            {
                REQUIRE(view.begin() == view.end());
                REQUIRE(view.empty());
            }
        }
    }

    GIVEN("array, span and transform view of int")
    {
        std::array<int, 2> arr = { 1, 2 };
        int raw[] = { 3, 4 };
        std::span<int> sp{ raw };
        std::array<int, 2> src = { 5, 6 };

        WHEN("concat view of different range types is created")
        {
            auto view = std::views::concat(arr, sp, src | std::views::transform([](int x) { return x; }));

            THEN("view contains 1,2,3,4,5,6")
            {
                std::array<int, 6> expected = { 1, 2, 3, 4, 5, 6 };

                REQUIRE(std::equal(view.begin(), view.end(), expected.begin(), expected.end()));
            }
        }
    }

    GIVEN("concat view of two arrays: 1,2 and 3")
    {
        std::array<int, 2> arr1 = { 1, 2 };
        std::array<int, 1> arr2 = { 3 };
        auto view = std::views::concat(arr1, arr2);

        WHEN("iterator is post-incremented")
        {
            auto it = view.begin();
            auto old = it++;

            THEN("old iterator points to 1 and new iterator points to 2")
            {
                REQUIRE(*old == 1);
                REQUIRE(*it == 2);
            }
        }

        WHEN("iterator is incremented past the first range")
        {
            auto it = view.begin();
            ++it;
            ++it;

            THEN("iterator points to the first element of the second range")
            {
                REQUIRE(*it == 3);
            }

            THEN("incrementing once more reaches end")
            {
                ++it;
                REQUIRE(it == view.end());
            }
        }

        WHEN("view is used with ranges algorithms")
        {
            auto found = std::ranges::find(view, 3);

            THEN("element from second range is found")
            {
                REQUIRE(found != view.end());
                REQUIRE(*found == 3);
            }
        }
    }
}
