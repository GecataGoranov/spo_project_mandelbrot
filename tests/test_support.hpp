#pragma once

#include <exception>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace test_support {

class Failure : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

using TestFunction = void (*)();

struct TestCase {
    std::string name;
    TestFunction function;
};

inline std::vector<TestCase>& registry()
{
    static std::vector<TestCase> tests;
    return tests;
}

class Registrar {
public:
    Registrar(std::string name, TestFunction function)
    {
        registry().push_back({std::move(name), function});
    }
};

inline void fail(const std::string& message, const char* file, int line)
{
    std::ostringstream output;
    output << file << ':' << line << ": " << message;
    throw Failure(output.str());
}

inline void expect_true(bool condition,
                        const char* expression,
                        const char* file,
                        int line)
{
    if (!condition) {
        fail(std::string("expected true: ") + expression, file, line);
    }
}

template <typename Actual, typename Expected>
void expect_equal(const Actual& actual,
                  const Expected& expected,
                  const char* actual_expression,
                  const char* expected_expression,
                  const char* file,
                  int line)
{
    if (!(actual == expected)) {
        fail(std::string("expected equality: ") + actual_expression + " == "
                 + expected_expression,
             file,
             line);
    }
}

template <typename Actual, typename Expected>
void expect_not_equal(const Actual& actual,
                      const Expected& expected,
                      const char* actual_expression,
                      const char* expected_expression,
                      const char* file,
                      int line)
{
    if (actual == expected) {
        fail(std::string("expected inequality: ") + actual_expression + " != "
                 + expected_expression,
             file,
             line);
    }
}

template <typename Exception, typename Function>
void expect_throw(Function function,
                  const char* expression,
                  const char* exception_name,
                  const char* file,
                  int line)
{
    try {
        function();
    } catch (const Exception&) {
        return;
    } catch (const std::exception& error) {
        fail(std::string("expected ") + exception_name + " from " + expression
                 + ", but caught: " + error.what(),
             file,
             line);
    } catch (...) {
        fail(std::string("expected ") + exception_name + " from " + expression
                 + ", but caught an unrelated exception",
             file,
             line);
    }

    fail(std::string("expected ") + exception_name + " from " + expression,
         file,
         line);
}

inline int run_all()
{
    std::size_t failed = 0;

    for (const TestCase& test : registry()) {
        try {
            test.function();
            std::cout << "[PASS] " << test.name << '\n';
        } catch (const std::exception& error) {
            ++failed;
            std::cerr << "[FAIL] " << test.name << '\n'
                      << "       " << error.what() << '\n';
        } catch (...) {
            ++failed;
            std::cerr << "[FAIL] " << test.name
                      << "\n       unknown exception\n";
        }
    }

    std::cout << "\nExecuted " << registry().size() << " tests: "
              << registry().size() - failed << " passed, " << failed
              << " failed.\n";
    return failed == 0 ? 0 : 1;
}

} // namespace test_support

#define TEST_CASE(identifier, description)                                      \
    static void identifier();                                                   \
    static const test_support::Registrar identifier##_registrar(description,    \
                                                                identifier);     \
    static void identifier()

#define EXPECT_TRUE(expression)                                                 \
    test_support::expect_true(static_cast<bool>(expression),                    \
                              #expression,                                      \
                              __FILE__,                                         \
                              __LINE__)

#define EXPECT_EQ(actual, expected)                                             \
    test_support::expect_equal((actual),                                        \
                               (expected),                                      \
                               #actual,                                         \
                               #expected,                                       \
                               __FILE__,                                        \
                               __LINE__)

#define EXPECT_NE(actual, expected)                                             \
    test_support::expect_not_equal((actual),                                    \
                                   (expected),                                  \
                                   #actual,                                     \
                                   #expected,                                   \
                                   __FILE__,                                    \
                                   __LINE__)

#define EXPECT_THROW(expression, exception_type)                                \
    test_support::expect_throw<exception_type>(                                 \
        [&] { static_cast<void>(expression); },                                 \
        #expression,                                                            \
        #exception_type,                                                        \
        __FILE__,                                                               \
        __LINE__)

