#include "kernex/core/logging.hpp"
#include "test_framework.hpp"

using namespace kernex::core;

KX_TEST(sanitize_log_text_redacts_all_sensitive_keys) {
    const std::string s1 = sanitize_log_text("API_KEY=abc12345 secret=xyz999");
    KX_ASSERT_TRUE(s1.find("abc12345") == std::string::npos);
    KX_ASSERT_TRUE(s1.find("xyz999") == std::string::npos);
    KX_ASSERT_TRUE(s1.find("[REDACTED]") != std::string::npos);

    const std::string s2 = sanitize_log_text("private_key=pemdata credential=cred123");
    KX_ASSERT_TRUE(s2.find("pemdata") == std::string::npos);
    KX_ASSERT_TRUE(s2.find("cred123") == std::string::npos);

    const std::string safe = sanitize_log_text("normal log message without secrets");
    KX_ASSERT_EQ(safe, "normal log message without secrets");
}

KX_TEST_MAIN()
