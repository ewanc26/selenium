#include <catch2/catch_test_macros.hpp>

#include <cstdlib>
#include <filesystem>
#include <sstream>

#include "support_notice.hpp"

namespace fs = std::filesystem;
using namespace selenium::support;

namespace {
constexpr long long DAY = 24LL * 60 * 60;
}

TEST_CASE("support hint due rules", "[support]") {
    REQUIRE_FALSE(isDue(NoticeState{}, 1000 * DAY));
    REQUIRE_FALSE(isDue(NoticeState{.first_seen = 0}, 13 * DAY));
    REQUIRE(isDue(NoticeState{.first_seen = 0}, 14 * DAY));
    REQUIRE_FALSE(isDue(NoticeState{.first_seen = 0, .last_shown = 20 * DAY}, 199 * DAY));
    REQUIRE(isDue(NoticeState{.first_seen = 0, .last_shown = 20 * DAY}, 200 * DAY));
    REQUIRE_FALSE(isDue(NoticeState{.first_seen = 0, .opted_out = true}, 1000 * DAY));
}

TEST_CASE("support hint state round-trips and tolerates junk", "[support]") {
    NoticeState back = parseState(serializeState(NoticeState{.first_seen = 5, .last_shown = 9, .opted_out = true}));
    REQUIRE(back.first_seen == 5);
    REQUIRE(back.last_shown == 9);
    REQUIRE(back.opted_out);
    NoticeState junk = parseState("garbage\nfirst_seen=abc\nlast_shown=7x\n");
    REQUIRE_FALSE(junk.first_seen.has_value());
    REQUIRE_FALSE(junk.last_shown.has_value());
}

TEST_CASE("support hint shows only when interactive, after the delay, once per interval", "[support]") {
    fs::path dir = fs::temp_directory_path() / "selenium-support-test";
    fs::remove_all(dir);
    fs::path path = dir / "support-notice";

    std::ostringstream out;
    REQUIRE_FALSE(maybeShowSupportHint(out, false, path, 0));
    REQUIRE(out.str().empty());
    REQUIRE_FALSE(fs::exists(path));

    REQUIRE_FALSE(maybeShowSupportHint(out, true, path, 0));
    REQUIRE(fs::exists(path));

    REQUIRE(maybeShowSupportHint(out, true, path, 14 * DAY));
    REQUIRE(out.str().find("ko-fi.com/ewancroft") != std::string::npos);

    std::ostringstream again;
    REQUIRE_FALSE(maybeShowSupportHint(again, true, path, 100 * DAY));
    REQUIRE(again.str().empty());

    fs::remove_all(dir);
}

TEST_CASE("support hint honours the opt-out environment variable", "[support]") {
    fs::path dir = fs::temp_directory_path() / "selenium-support-optout";
    fs::remove_all(dir);
    fs::path path = dir / "support-notice";
    setenv("SELENIUM_NO_SUPPORT_NOTICE", "1", 1);
    std::ostringstream out;
    REQUIRE_FALSE(maybeShowSupportHint(out, true, path, 0));
    REQUIRE_FALSE(fs::exists(path));
    unsetenv("SELENIUM_NO_SUPPORT_NOTICE");
    fs::remove_all(dir);
}
