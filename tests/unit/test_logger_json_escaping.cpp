#include "kernex/core/logging.hpp"
#include "test_framework.hpp"

using namespace kernex::core;

KX_TEST(log_record_to_json_escapes_quotes_and_newlines) {
    LogRecord rec{"2026-11-27T12:00:00.000Z", LogSeverity::info, "core", "KX-1",
                  "line1\n\"quoted\"", "ctx\\path"};
    const std::string json = rec.to_json();
    KX_ASSERT_TRUE(json.find("\\n\\\"quoted\\\"") != std::string::npos);
    KX_ASSERT_TRUE(json.find("ctx\\\\path") != std::string::npos);
}

KX_TEST_MAIN()
