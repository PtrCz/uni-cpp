#include "../catch2.hpp"

#include <uni-cpp/string.hpp>

#include <string>
#include <string_view>

#include "ranges.hpp"
#include "../utility.hpp"
#include "../encoding/ascii.hpp"

TEST_CASE("upp::basic_ascii_string from_ascii()", "[string types]")
{
    SECTION("Valid sequences")
    {
        for (const auto& seq : upp_test::ascii::valid_sequences())
        {
            const auto& valid_sequence = seq.sequence;

            upp_test::string_input_range<char> input_range{std::string_view{valid_sequence}};

            const auto result             = upp::ascii_string::from_ascii(valid_sequence);
            const auto input_range_result = upp::ascii_string::from_ascii(input_range);

            CHECK(upp_test::require_value(result).underlying() == valid_sequence);
            CHECK(upp_test::require_value(input_range_result).underlying() == valid_sequence);
        }
    }

    SECTION("Detecting errors")
    {
        for (const auto& test_case : upp_test::ascii::invalid_sequences())
        {
            upp_test::string_input_range<char> input_range{std::string_view{test_case.sequence}};

            const auto result             = upp::ascii_string::from_ascii(test_case.sequence);
            const auto input_range_result = upp::ascii_string::from_ascii(input_range);

            CHECK(upp_test::require_error(result) == test_case.expected_error);
            CHECK(upp_test::require_error(input_range_result) == test_case.expected_error);
        }
    }
}

TEST_CASE("upp::basic_ascii_string from_ascii_lossy()", "[string types]")
{
    for (const auto& test_case : upp_test::ascii::invalid_sequences())
    {
        upp_test::string_input_range<char> input_range{std::string_view{test_case.sequence}};

        const auto result             = upp::ascii_string::from_ascii_lossy(test_case.sequence);
        const auto input_range_result = upp::ascii_string::from_ascii_lossy(input_range);

        CHECK(result.underlying() == test_case.as_ascii_lossy);
        CHECK(input_range_result.underlying() == test_case.as_ascii_lossy);
    }
}

TEST_CASE("upp::basic_ascii_string from_ascii_unchecked()", "[string types]")
{
    for (const auto& valid_sequence : upp_test::ascii::valid_sequences())
    {
        const auto result = upp::ascii_string::from_ascii_unchecked(valid_sequence.sequence);

        CHECK(result.underlying() == valid_sequence.sequence);
    }
}