#include "integration.hpp"

#include <iostream>
#include <limits>
#include <string>

using namespace integration;

namespace {
int checks = 0, failures = 0;
void check(bool ok, const std::string& label) {
    ++checks;
    if (!ok) {
        ++failures;
        std::cerr << "FAIL  " << label << '\n';
    }
}

void near(Real actual, Real expected, const std::string& label, Real tolerance = 1e-12L) {
    const bool ok = std::isfinite(actual) && std::abs(actual - expected) <= tolerance;
    check(ok, label);
    if (!ok) std::cerr << "      expected " << expected << ", got " << actual << '\n';
}

template<class Action>
void rejects(Action action, const std::string& label) {
    try {
        action();
        check(false, label);
    } catch (const std::invalid_argument&) {
        check(true, label);
    }
}
} // namespace

int main() {
    const auto trap = Rule::trapezoid, s13 = Rule::simpson13, s38 = Rule::simpson38;
    auto square = [](Real x) { return x*x; };
    auto cube = [](Real x) { return x*x*x; };

    // Compare the intermediate work as well as the final answers.
    const Grid grid = sample(square, 0, 2, 6);
    check(grid.y.size() == 7, "six intervals use seven samples");
    near(grid.h, 1.0L/3, "step size");
    near(grid.x(6), 2, "last sample");
    near(grid.y[3], 1, "middle reading");
    const int weights[][7] = {{1,2,2,2,2,2,1}, {1,4,2,4,2,4,1}, {1,3,3,2,3,3,1}};
    int row = 0;
    const Real pi = std::acos(-1.0L);
    for (Rule rule : {trap, s13, s38}) {
        const std::string id = std::string("rule ") + std::to_string(row+1) + " ";
        for (int i = 0; i <= 6; ++i)
            check(weight(rule, i, 6) == weights[row][i], id + "weight " + std::to_string(i));
        near(integrate(rule, sample([](Real x) { return 2*x+3; }, -1, 3, 6)).value,
             20, id + "linear integral");
        near(integrate(rule, sample(square, 2, 2, 6)).value, 0, id + "zero width");
        near(integrate(rule, sample(square, 2, 0, 6)).value,
             -integrate(rule, grid).value, id + "reversed bounds");
        near(integrate(rule, sample([](Real x) { return std::sin(x); }, 0, pi, 120)).value,
             2, id + "sine integral", rule == trap ? 0.00012L : 0.00000002L);
        ++row;
    }

    near(integrate(trap, grid).value, 73.0L/27, "quadratic trapezoids");
    near(integrate(s13, grid).value, 8.0L/3, "quadratic Simpson 1/3");
    near(integrate(s38, grid).value, 8.0L/3, "quadratic Simpson 3/8");
    near(integrate(trap, grid).sum, 146.0L/9, "trapezoid sum");
    near(integrate(s13, grid).sum, 24, "Simpson 1/3 sum");
    near(integrate(s38, grid).sum, 64.0L/3, "Simpson 3/8 sum");
    near(integrate(trap, sample(square, 0, 2, 1)).value, 4, "one trapezoid");
    near(integrate(s13, sample(cube, 0, 2, 2)).value, 4, "single 1/3 panel");
    near(integrate(s38, sample(cube, 0, 2, 3)).value, 4, "single 3/8 panel");
    for (Rule rule : {s13, s38})
        near(integrate(rule, sample(cube, -1, 3, 12)).value, 20, "composite cubic");
    near(integrate(trap, sample(square, 0, 2, 12)).value - 8.0L/3, 1.0L/108,
         "doubling n quarters the trapezoid error for x^2");

    // Equal-time readings and a non-polynomial example.
    std::vector<Real> v{0,16,29,40,39,35,37,27,25};
    near(integrate(s13, from_table(0, 2, v)).value, 1414.0L/3, "velocity to 16 s");
    v.push_back(1);
    near(integrate(trap, from_table(0, 2, v)).value, 497, "velocity to 18 s");
    // Three separate panels give (175 + 299 + 194) * 3/4 = 501.
    near(integrate(s38, from_table(0, 2, v)).value, 501, "velocity 3/8 to 18 s");
    auto root = [](Real x) { return std::sqrt(1+x*x); };
    near(integrate(trap, sample(root, 0, 1, 5)).value, 1.150151774357527L, "root trapezoid");
    near(integrate(s13, sample(root, 0, 1, 10)).value, 1.147793574696319L,
         "root vs analytic integral", 3e-7L);

    rejects([&] { sample(square, 0, 2, 0); }, "zero n");
    rejects([&] { sample(square, 0, 2, -6); }, "negative n");
    rejects([&] { sample(square, 0, 2, max_intervals+1); }, "too many intervals");
    rejects([&] { integrate(s13, sample(square, 0, 2, 3)); }, "odd n for 1/3");
    rejects([&] { integrate(s38, sample(square, 0, 2, 4)); }, "bad n for 3/8");
    rejects([] { from_table(0, 1, {1}); }, "one reading");
    rejects([] { from_table(0, 0, {1,2}); }, "zero spacing");
    rejects([&] { sample(square, 0, std::numeric_limits<Real>::infinity(), 2); }, "infinite bound");
    rejects([&] { integrate(trap, from_table(0, 1, {0, std::numeric_limits<Real>::quiet_NaN()})); },
            "nonfinite sample");

    std::cout << checks-failures << "/" << checks << " checks passed\n";
    return failures == 0 ? 0 : 1;
}
