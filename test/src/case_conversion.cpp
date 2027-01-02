#include "catch2.hpp"

#include <uni-cpp/uchar.hpp>

#include "test_data.hpp"
#include "utility.hpp"
#include "ranges/base.hpp"

template<typename CaseMappingFn>
static void test_case_mappings(const std::filesystem::path& filepath, CaseMappingFn&& case_mapping_for)
{
    const auto test_data = upp_test::load_test_data<std::uint32_t>(filepath);

    for (const auto& [code_point, expected] : test_data)
    {
        const upp::uchar ch = upp_test::require_value(upp::uchar::from(code_point));

        const auto actual = case_mapping_for(ch) | std::views::transform([](upp::uchar c) { return c.value(); });

        CHECK(upp_test::ranges::equal(actual, expected));
    }
}

TEST_CASE("Case conversion & case mappings", "[case conversion][upp::uchar]")
{
    SECTION("Lowercase conversion & lowercase mappings")
    {
        test_case_mappings("test_data/lowercase_mappings.txt", [](upp::uchar code_point) { return code_point.to_lowercase(); });
    }

    SECTION("Uppercase conversion & uppercase mappings")
    {
        test_case_mappings("test_data/uppercase_mappings.txt", [](upp::uchar code_point) { return code_point.to_uppercase(); });
    }

    SECTION("Titlecase conversion & titlecase mappings")
    {
        test_case_mappings("test_data/titlecase_mappings.txt", [](upp::uchar code_point) { return code_point.to_titlecase(); });
    }

    SECTION("Casefold conversion & casefold mappings")
    {
        test_case_mappings("test_data/casefold_mappings.txt", [](upp::uchar code_point) { return code_point.to_casefold(); });
    }
}