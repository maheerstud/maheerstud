#include "numerical-integration/integration.hpp"

#include <iomanip>
#include <iostream>
#include <optional>
#include <sstream>
#include <string>

using namespace integration;
using Arguments = std::vector<std::string>;

namespace {
struct Method {
    std::string key, title, factor, explanation;
    Rule rule;
};

const Method methods[] = {
    {"trap", "Trapezoidal", "h/2", "Join adjacent points with straight lines.", Rule::trapezoid},
    {"s13", "Simpson's 1/3", "h/3", "Fit a parabola over each pair of intervals.", Rule::simpson13},
    {"s38", "Simpson's 3/8", "3h/8", "Fit a cubic over each group of three intervals.", Rule::simpson38}
};

struct Exercise {
    std::string name;
    Grid grid;
    std::optional<Real> reference;
};

void help() {
    std::cout << R"(Numerical integration practice
  Method    trap | s13 (even n) | s38 (multiple of 3) | all
  Function  square (x^2) | cube (x^3) | sin (radians) | root (sqrt(1+x^2))

  METHOD FUNCTION a b n     n = number of equal intervals
  METHOD table a h y0 y1 ... yn     h = spacing between readings

  all square 0 2 6
  s13 root 0 1 10
  trap table 0 2 0 16 29 40 39 35 37 27 25 1
)";
}

template<class Number>
Number parse(const std::string& word) {
    std::istringstream input(word);
    Number number{};
    if (!(input >> number) || !input.eof() || !std::isfinite(number))
        throw std::invalid_argument("Invalid number '" + word + "'. Use decimals and a whole n.");
    return number;
}

Exercise exercise(const Arguments& args) {
    if (args.size() < 5)
        throw std::invalid_argument("Missing inputs. See --help for examples.");
    const auto& name = args[1];
    const Real a = parse<Real>(args[2]);
    const Real b_or_h = parse<Real>(args[3]);
    if (name == "table") {
        std::vector<Real> readings;
        for (std::size_t i = 4; i < args.size(); ++i)
            readings.push_back(parse<Real>(args[i]));
        return {"Table of readings", from_table(a, b_or_h, readings), std::nullopt};
    }
    if (args.size() != 5)
        throw std::invalid_argument("Expected METHOD FUNCTION a b n.");
    const Real b = b_or_h;
    const int n = parse<int>(args[4]);

    // The reference comes from calculus, independently of the numerical rule.
    if (name == "square")
        return {"x^2", sample([](Real x) { return x*x; }, a, b, n),
                (b-a) * (b*b + a*b + a*a) / 3};
    if (name == "cube")
        return {"x^3", sample([](Real x) { return x*x*x; }, a, b, n),
                (b-a) * (b+a) * (b*b + a*a) / 4};
    if (name == "sin")
        return {"sin(x)", sample([](Real x) { return std::sin(x); }, a, b, n),
                std::cos(a) - std::cos(b)};
    if (name == "root") {
        auto f = [](Real x) { return std::hypot(1.0L, x); };
        auto F = [f](Real x) { return (x*f(x) + std::asinh(x)) / 2; };
        return {"sqrt(1+x^2)", sample(f, a, b, n), F(b) - F(a)};
    }
    throw std::invalid_argument("Choose square, cube, sin, root or table.");
}

void explain(const Method& method, const Exercise& problem) {
    const Grid& g = problem.grid;
    const int n = g.intervals();
    const Result result = integrate(method.rule, g);
    std::cout << "\n" << method.title << "  |  " << method.explanation
              << "\n2. Multiply each reading by its weight w.\n"
              << "     i             x_i          y_i=f(x_i)      w             w*y_i\n";
    for (int i = 0; i <= n; ++i) {
        if (n > 30 && i == 10) {
            std::cout << "  ... " << n - 19 << " middle rows included in the sum ...\n";
            i = n - 9;
        }
        const int w = weight(method.rule, i, n);
        std::cout << std::setw(6) << i << " " << std::setw(15) << g.x(i)
                  << " " << std::setw(19) << g.y[i] << std::setw(7) << w
                  << " " << std::setw(17) << w * g.y[i] << '\n';
    }
    std::cout << "3. Add the last column. S = " << result.sum
              << "\n4. Integral ~ (" << method.factor << ") * S = "
              << result.factor << " * " << result.sum << " = " << result.value << '\n';
    if (problem.reference && std::isfinite(*problem.reference))
        std::cout << "   Reference = " << *problem.reference << "   Absolute error = "
                  << std::abs(result.value - *problem.reference) << '\n';
}

void solve(const Arguments& args) {
    const Exercise problem = exercise(args);
    const Grid& g = problem.grid;
    const int n = g.intervals();
    std::cout << std::setprecision(12) << "\n" << problem.name << " on [" << g.a << ", " << g.b
              << "]\n1. Use " << n << " intervals and " << n+1 << " points. "
              << "h = (b-a)/n = " << g.h << ", x_i = a + i*h\n";
    if (!problem.reference)
        std::cout << "   Measurements alone give no exact reference value.\n";
    bool matched = false;
    for (const auto& method : methods) {
        if (args[0] != "all" && args[0] != method.key) continue;
        matched = true;
        try {
            validate_rule(method.rule, n);
        } catch (const std::invalid_argument& error) {
            if (args[0] != "all") throw;
            std::cout << "\nSkipped. " << error.what() << '\n';
            continue;
        }
        explain(method, problem);
    }
    if (!matched) throw std::invalid_argument("Choose trap, s13, s38 or all.");
}
} // namespace

int main(int argc, char* argv[]) {
    if (argc > 1) {
        const Arguments args(argv + 1, argv + argc);
        if (args[0] == "--help") { help(); return 0; }
        try {
            solve(args);
            return 0;
        } catch (const std::exception& error) {
            std::cerr << "Error. " << error.what() << '\n';
            return 1;
        }
    }

    help();
    std::string line;
    while (std::cout << "\nEnter a problem, press Enter for x^2, or type q to quit\n> "
           && std::getline(std::cin, line)) {
        std::istringstream input(line);
        Arguments args;
        for (std::string word; input >> word;) args.push_back(word);
        if (args.empty()) args = {"all", "square", "0", "2", "6"};
        if (args[0] == "q") break;
        try {
            solve(args);
        } catch (const std::exception& error) {
            std::cout << "Try again. " << error.what() << '\n';
        }
    }
}
