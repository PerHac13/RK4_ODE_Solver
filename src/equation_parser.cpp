#include "equation_parser.hpp"
#include <cctype>
#include <cmath>
#include <map>
#include <stack>
#include <stdexcept>
#include <sstream>
#include <algorithm>

namespace
{
    enum class TokenType
    {
        Number,
        Var,
        Op,
        Func,
        LeftParen,
        RightParen,
        Comma
    };

    struct Token
    {
        TokenType type;
        std::string text; // number text, var name ("x","y"), op symbol, func name
        double value{};   // parsed number when type == Number

        Token(TokenType t, std::string s) : type(t), text(std::move(s)) {}
        Token(double v) : type(TokenType::Number), text(), value(v) {}
    };

    static const std::map<std::string, int> op_precedence = {
        {"^", 4},
        {"*", 3},
        {"/", 3},
        {"+", 2},
        {"-", 2}};

    static bool is_right_associative(const std::string &op)
    {
        return op == "^";
    }

    static bool is_function_name(const std::string &s)
    {
        static const std::vector<std::string> funcs = {
            "sin", "cos", "tan", "asin", "acos", "atan",
            "exp", "log", "sqrt", "abs", "pow"};
        return std::find(funcs.begin(), funcs.end(), s) != funcs.end();
    }

    // Tokenizer
    bool tokenize(const std::string &expr, std::vector<Token> &out, std::string &err)
    {
        size_t i = 0;
        const size_t n = expr.size();
        while (i < n)
        {
            if (std::isspace((unsigned char)expr[i]))
            {
                ++i;
                continue;
            }
            char c = expr[i];

            // number (integer or decimal)
            if (std::isdigit((unsigned char)c) || (c == '.' && i + 1 < n && std::isdigit((unsigned char)expr[i + 1])))
            {
                size_t start = i;
                bool dot_seen = (c == '.');
                ++i;
                while (i < n && (std::isdigit((unsigned char)expr[i]) || (!dot_seen && expr[i] == '.')))
                {
                    if (expr[i] == '.')
                        dot_seen = true;
                    ++i;
                }
                std::string num = expr.substr(start, i - start);
                try
                {
                    double v = std::stod(num);
                    out.emplace_back(v);
                }
                catch (...)
                {
                    err = "Invalid number: " + num;
                    return false;
                }
                continue;
            }

            // variable or function (letters)
            if (std::isalpha((unsigned char)c))
            {
                size_t start = i;
                ++i;
                while (i < n && (std::isalnum((unsigned char)expr[i]) || expr[i] == '_'))
                    ++i;
                std::string name = expr.substr(start, i - start);
                // to lower
                std::transform(name.begin(), name.end(), name.begin(), [](unsigned char ch)
                               { return std::tolower(ch); });

                if (name == "x" || name == "y")
                {
                    out.emplace_back(TokenType::Var, name);
                }
                else if (is_function_name(name))
                {
                    out.emplace_back(TokenType::Func, name);
                }
                else
                {
                    err = "Unknown identifier: " + name;
                    return false;
                }
                continue;
            }

            // parentheses, comma, operators
            if (c == '(')
            {
                out.emplace_back(TokenType::LeftParen, "(");
                ++i;
                continue;
            }
            if (c == ')')
            {
                out.emplace_back(TokenType::RightParen, ")");
                ++i;
                continue;
            }
            if (c == ',')
            {
                out.emplace_back(TokenType::Comma, ",");
                ++i;
                continue;
            }

            // operators: + - * / ^
            if (c == '+' || c == '-' || c == '*' || c == '/' || c == '^')
            {
                std::string s(1, c);
                out.emplace_back(TokenType::Op, s);
                ++i;
                continue;
            }

            err = std::string("Unexpected character: ") + c;
            return false;
        }
        return true;
    }

    // Convert tokens to RPN using shunting-yard. Handles unary minus by converting it to "u-" function token.
    bool shunting_yard(const std::vector<Token> &tokens, std::vector<Token> &output, std::string &err)
    {
        std::stack<Token> opstack;
        bool expect_unary = true;

        for (size_t i = 0; i < tokens.size(); ++i)
        {
            const Token &tok = tokens[i];
            switch (tok.type)
            {
            case TokenType::Number:
            case TokenType::Var:
                output.push_back(tok);
                expect_unary = false;
                break;

            case TokenType::Func:
                opstack.push(tok);
                expect_unary = true;
                break;

            case TokenType::Comma:
                // pop until left paren
                while (!opstack.empty() && opstack.top().type != TokenType::LeftParen)
                {
                    output.push_back(opstack.top());
                    opstack.pop();
                }
                if (opstack.empty() || opstack.top().type != TokenType::LeftParen)
                {
                    err = "Misplaced comma or mismatched parentheses";
                    return false;
                }
                expect_unary = true;
                break;

            case TokenType::Op:
            {
                std::string op = tok.text;
                // unary minus handling: if expect_unary and op == "-", convert to special "u-" function
                if (expect_unary && op == "-")
                {
                    // push a function token "neg" to represent unary minus
                    opstack.push(Token(TokenType::Func, "neg"));
                    break;
                }

                while (!opstack.empty())
                {
                    Token top = opstack.top();
                    if (top.type == TokenType::Op)
                    {
                        std::string topop = top.text;
                        int p1 = op_precedence.at(op);
                        int p2 = op_precedence.at(topop);
                        if ((is_right_associative(op) && p1 < p2) || (!is_right_associative(op) && p1 <= p2))
                        {
                            output.push_back(top);
                            opstack.pop();
                            continue;
                        }
                    }
                    else if (top.type == TokenType::Func)
                    {
                        output.push_back(top);
                        opstack.pop();
                        continue;
                    }
                    break;
                }
                opstack.push(tok);
                expect_unary = true;
                break;
            }

            case TokenType::LeftParen:
                opstack.push(tok);
                expect_unary = true;
                break;

            case TokenType::RightParen:
                while (!opstack.empty() && opstack.top().type != TokenType::LeftParen)
                {
                    output.push_back(opstack.top());
                    opstack.pop();
                }
                if (opstack.empty())
                {
                    err = "Mismatched parentheses";
                    return false;
                }
                // pop the left paren
                opstack.pop();
                // if function on top -> pop it to output
                if (!opstack.empty() && opstack.top().type == TokenType::Func)
                {
                    output.push_back(opstack.top());
                    opstack.pop();
                }
                expect_unary = false;
                break;

            default:
                err = "Unexpected token in shunting yard";
                return false;
            }
        }

        while (!opstack.empty())
        {
            if (opstack.top().type == TokenType::LeftParen || opstack.top().type == TokenType::RightParen)
            {
                err = "Mismatched parentheses";
                return false;
            }
            output.push_back(opstack.top());
            opstack.pop();
        }
        return true;
    }

    // Evaluate RPN at runtime
    bool evaluate_rpn(const std::vector<Token> &rpn, double x, double y, double &result, std::string &err)
    {
        std::stack<double> st;
        for (const Token &t : rpn)
        {
            switch (t.type)
            {
            case TokenType::Number:
                st.push(t.value);
                break;
            case TokenType::Var:
                if (t.text == "x")
                    st.push(x);
                else if (t.text == "y")
                    st.push(y);
                else
                {
                    err = "Unknown variable: " + t.text;
                    return false;
                }
                break;
            case TokenType::Op:
            {
                if (st.size() < 2)
                {
                    err = "Not enough operands for operator " + t.text;
                    return false;
                }
                double b = st.top();
                st.pop();
                double a = st.top();
                st.pop();
                if (t.text == "+")
                    st.push(a + b);
                else if (t.text == "-")
                    st.push(a - b);
                else if (t.text == "*")
                    st.push(a * b);
                else if (t.text == "/")
                {
                    if (b == 0.0)
                    {
                        err = "Division by zero";
                        return false;
                    }
                    st.push(a / b);
                }
                else if (t.text == "^")
                    st.push(std::pow(a, b));
                else
                {
                    err = "Unknown operator: " + t.text;
                    return false;
                }
                break;
            }
            case TokenType::Func:
            {
                std::string fn = t.text;
                if (fn == "neg")
                {
                    if (st.empty())
                    {
                        err = "Not enough operands for unary -";
                        return false;
                    }
                    double v = st.top();
                    st.pop();
                    st.push(-v);
                }
                else if (fn == "sin" || fn == "cos" || fn == "tan" ||
                         fn == "asin" || fn == "acos" || fn == "atan" ||
                         fn == "exp" || fn == "log" || fn == "sqrt" ||
                         fn == "abs")
                {
                    if (st.empty())
                    {
                        err = "Not enough operands for function " + fn;
                        return false;
                    }
                    double v = st.top();
                    st.pop();
                    if (fn == "sin")
                        st.push(std::sin(v));
                    else if (fn == "cos")
                        st.push(std::cos(v));
                    else if (fn == "tan")
                        st.push(std::tan(v));
                    else if (fn == "asin")
                        st.push(std::asin(v));
                    else if (fn == "acos")
                        st.push(std::acos(v));
                    else if (fn == "atan")
                        st.push(std::atan(v));
                    else if (fn == "exp")
                        st.push(std::exp(v));
                    else if (fn == "log")
                    {
                        if (v <= 0.0)
                        {
                            err = "Log domain error";
                            return false;
                        }
                        st.push(std::log(v));
                    }
                    else if (fn == "sqrt")
                    {
                        if (v < 0.0)
                        {
                            err = "Sqrt domain error";
                            return false;
                        }
                        st.push(std::sqrt(v));
                    }
                    else if (fn == "abs")
                        st.push(std::fabs(v));
                }
                else if (fn == "pow")
                {
                    // two-arg function
                    if (st.size() < 2)
                    {
                        err = "Not enough operands for pow";
                        return false;
                    }
                    double b = st.top();
                    st.pop();
                    double a = st.top();
                    st.pop();
                    st.push(std::pow(a, b));
                }
                else
                {
                    err = "Unknown function: " + fn;
                    return false;
                }
                break;
            }
            default:
                err = "Unexpected token in RPN evaluation";
                return false;
            }
        }
        if (st.size() != 1)
        {
            err = "Invalid expression evaluation (stack size != 1)";
            return false;
        }
        result = st.top();
        return true;
    }
} // namespace

// Public API

std::optional<std::function<double(double, double)>> EquationParser::compile(const std::string &expr,
                                                                             std::string &error_msg)
{
    std::string cleaned;
    // remove spaces (tokenizer already ignores spaces but trimming helps)
    for (char c : expr)
        if (!std::isspace((unsigned char)c))
            cleaned.push_back(c);
    if (cleaned.empty())
    {
        error_msg = "Expression is empty";
        return std::nullopt;
    }

    std::vector<Token> tokens;
    if (!tokenize(cleaned, tokens, error_msg))
        return std::nullopt;

    std::vector<Token> rpn;
    if (!shunting_yard(tokens, rpn, error_msg))
        return std::nullopt;

    // Capture rpn in lambda; evaluate at runtime
    auto fn = [rpn](double x, double y) -> double
    {
        std::string err;
        double res = 0.0;
        bool ok = evaluate_rpn(rpn, x, y, res, err);
        if (!ok)
        {
            // throw runtime_error to indicate evaluation failure (division by zero, domain, etc.)
            throw std::runtime_error("Evaluation error: " + err);
        }
        return res;
    };

    return fn;
}

std::function<double(double, double)> EquationParser::compile_or_throw(const std::string &expr)
{
    std::string err;
    auto opt = compile(expr, err);
    if (!opt)
        throw std::runtime_error("Failed to compile expression: " + err);
    return *opt;
}
