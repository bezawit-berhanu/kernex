#include "kernex/core/result.hpp"
#include "test_framework.hpp"

using namespace kernex::core;

KX_TEST(result_void_ok_and_error) {
    auto ok = Result<void>::ok();
    KX_ASSERT_TRUE(ok.has_value());
    KX_ASSERT_EQ(ok.status(), StatusCode::ok);

    auto err = Result<void>::err(StatusCode::not_found, "missing", "db");
    KX_ASSERT_FALSE(err.has_value());
    KX_ASSERT_EQ(err.status(), StatusCode::not_found);
}

KX_TEST_MAIN()
