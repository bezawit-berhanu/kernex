#include "kernex/monitor/diagnostics_bundle.hpp"
#include "test_framework.hpp"

using namespace kernex::core;
using namespace kernex::monitor;

KX_TEST(bundle_rejects_empty_output_path) {
    DiagnosticBundle bundle;
    const auto res = bundle.write_to_file("");
    KX_ASSERT_FALSE(res.has_value());
    KX_ASSERT_EQ(res.status(), StatusCode::invalid_argument);
}

KX_TEST_MAIN()
