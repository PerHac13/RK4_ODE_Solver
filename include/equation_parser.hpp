#pragma once
#include <functional>
#include <string>
#include <vector>
#include <optional>

class EquationParser
{
public:
    EquationParser() = default;

    // Compile the expression. On success returns a callable std::function<double(x,y)>.
    // On failure returns std::nullopt and sets error_msg.
    std::optional<std::function<double(double, double)>> compile(const std::string &expr,
                                                                 std::string &error_msg);

    // Convenience: compile and throw runtime_error on failure
    std::function<double(double, double)> compile_or_throw(const std::string &expr);

private:
    // internal helpers are in the .cpp
};
