#pragma once

#include <cmath>
#include <functional>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace kernex::test {

struct TestCase {
    std::string name;
    std::function<void()> fn;
};

inline std::vector<TestCase>& registry() {
    static std::vector<TestCase> cases;
    return cases;
}

struct Registrar {
    Registrar(std::string name, std::function<void()> fn) {
        registry().push_back(TestCase{std::move(name), std::move(fn)});
    }
};

class AssertionFailure : public std::exception {
public:
    explicit AssertionFailure(std::string msg) : msg_(std::move(msg)) {}
    [[nodiscard]] const char* what() const noexcept override { return msg_.c_str(); }

private:
    std::string msg_;
};

inline int run_all_tests() {
    int passed = 0;
    int failed = 0;
    for (const auto& tc : registry()) {
        try {
            tc.fn();
            ++passed;
            std::cout << "[PASS] " << tc.name << '\n';
        } catch (const std::exception& ex) {
            ++failed;
            std::cerr << "[FAIL] " << tc.name << ": " << ex.what() << '\n';
        } catch (...) {
            ++failed;
            std::cerr << "[FAIL] " << tc.name << ": unknown exception\n";
        }
    }
    std::cout << "Summary: " << passed << " passed, " << failed << " failed.\n";
    return failed == 0 ? 0 : 1;
}

}  // namespace kernex::test

#define KX_TEST(name)                                                                           \
    static void kx_test_##name();                                                               \
    static ::kernex::test::Registrar kx_reg_##name(#name, kx_test_##name);                      \
    static void kx_test_##name()

#define KX_ASSERT_TRUE(cond)                                                                    \
    do {                                                                                        \
        if (!(cond)) {                                                                          \
            std::ostringstream _oss;                                                            \
            _oss << __FILE__ << ":" << __LINE__ << " expected true: " #cond;                    \
            throw ::kernex::test::AssertionFailure(_oss.str());                                 \
        }                                                                                       \
    } while (false)

#define KX_ASSERT_FALSE(cond) KX_ASSERT_TRUE(!(cond))

#define KX_ASSERT_EQ(a, b)                                                                      \
    do {                                                                                        \
        const auto _va = (a);                                                                   \
        const auto _vb = (b);                                                                   \
        if (!(_va == _vb)) {                                                                    \
            std::ostringstream _oss;                                                            \
            _oss << __FILE__ << ":" << __LINE__ << " expected equality: " #a " == " #b;         \
            throw ::kernex::test::AssertionFailure(_oss.str());                                 \
        }                                                                                       \
    } while (false)

#define KX_ASSERT_NEAR(a, b, eps)                                                               \
    do {                                                                                        \
        const double _va = static_cast<double>(a);                                              \
        const double _vb = static_cast<double>(b);                                              \
        if (std::fabs(_va - _vb) > (eps)) {                                                     \
            std::ostringstream _oss;                                                            \
            _oss << __FILE__ << ":" << __LINE__ << " expected " << _va << " near " << _vb;      \
            throw ::kernex::test::AssertionFailure(_oss.str());                                 \
        }                                                                                       \
    } while (false)

#define KX_TEST_MAIN()                                                                          \
    int main() { return ::kernex::test::run_all_tests(); }
