#include "kernex/monitor/diagnosis.hpp"
#include "test_framework.hpp"

using namespace kernex::monitor;

KX_TEST(diagnosis_report_to_json_escapes_quotes) {
    DiagnosisReport r;
    r.classification.rule_id = "KX-RULE-1";
    r.summary = "Check \"ram\"";
    r.recommendation = "Wait";
    r.disclaimer = "No leak";
    const std::string json = r.to_json();
    KX_ASSERT_TRUE(json.find("Check \\\"ram\\\"") != std::string::npos);
}

KX_TEST_MAIN()
