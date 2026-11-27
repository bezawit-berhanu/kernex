#include "kernex/core/error.hpp"
#include "kernex/core/result.hpp"
#include "test_framework.hpp"

using namespace kernex::core;

KX_TEST(status_code_distinct_states) {
    KX_ASSERT_TRUE(is_ok(StatusCode::ok));
    KX_ASSERT_FALSE(is_ok(StatusCode::unavailable));
    KX_ASSERT_TRUE(is_unavailable_like(StatusCode::unsupported));
    KX_ASSERT_TRUE(is_unavailable_like(StatusCode::unavailable));
    KX_ASSERT_TRUE(is_unavailable_like(StatusCode::permission_denied));
    KX_ASSERT_TRUE(is_unavailable_like(StatusCode::stale_data));
    KX_ASSERT_EQ(to_string(StatusCode::permission_denied), "permission_denied");
}

KX_TEST(result_value_and_error) {
    auto ok_res = Result<int>::ok(42);
    KX_ASSERT_TRUE(ok_res.has_value());
    KX_ASSERT_EQ(ok_res.value(), 42);

    auto err_res = Result<int>::err(StatusCode::permission_denied, "EACCES", "/proc/1/status");
    KX_ASSERT_FALSE(err_res.has_value());
    KX_ASSERT_EQ(err_res.status(), StatusCode::permission_denied);
    KX_ASSERT_TRUE(err_res.error().format().find("permission_denied") != std::string::npos);
}

KX_TEST(metric_value_never_fabricates_zero_as_valid) {
    auto unavail = MetricValue<double>::make_unavailable(StatusCode::unavailable, "/proc/meminfo");
    KX_ASSERT_FALSE(unavail.valid());
    KX_ASSERT_EQ(unavail.status, StatusCode::unavailable);

    auto valid = MetricValue<double>::make_ok(73.5, "/proc/meminfo", 12345);
    KX_ASSERT_TRUE(valid.valid());
    KX_ASSERT_NEAR(valid.value, 73.5, 1e-6);
}

KX_TEST_MAIN()
