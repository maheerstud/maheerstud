#pragma once

#include <cmath>
#include <stdexcept>
#include <vector>

namespace integration {

using Real = long double;
enum class Rule { trapezoid, simpson13, simpson38 };
constexpr int max_intervals = 100000;

// A grid with n equal subintervals has n + 1 points, including both ends.
struct Grid {
    Real a, b, h;
    std::vector<Real> y;

    int intervals() const { return static_cast<int>(y.size()) - 1; }
    Real x(int i) const { return i == intervals() ? b : a + i * h; }
};

inline void validate_count(int n) {
    if (n < 1 || n > max_intervals)
        throw std::invalid_argument("Use 1 to 100000 intervals (one fewer than the points).");
}

inline void validate_rule(Rule rule, int n) {
    validate_count(n);
    if (rule == Rule::simpson13 && n % 2 != 0)
        throw std::invalid_argument("Simpson's 1/3 needs an even n. Try 2, 4 or 6.");
    if (rule == Rule::simpson38 && n % 3 != 0)
        throw std::invalid_argument("Simpson's 3/8 needs n divisible by 3. Try 3, 6 or 9.");
}

inline void check_step(Real a, Real b, Real h, int n) {
    if (!std::isfinite(a) || !std::isfinite(b) || !std::isfinite(h))
        throw std::invalid_argument("Use finite bounds and a finite step.");
    if (n > 1 && a != b && (a + h == a || b - h == b))
        throw std::invalid_argument("Step too small for these bounds. Reduce n.");
}

template<class Function>
Grid sample(Function f, Real a, Real b, int n) {
    validate_count(n);
    const Real h = (b - a) / n;
    check_step(a, b, h, n);
    Grid grid{a, b, h, std::vector<Real>(n + 1)};
    for (int i = 0; i <= n; ++i)
        grid.y[i] = f(grid.x(i));
    return grid;
}

inline Grid from_table(Real a, Real h, const std::vector<Real>& y) {
    if (y.size() < 2 || y.size() > max_intervals + 1)
        throw std::invalid_argument("Enter 2 to 100001 equally spaced readings.");
    const int n = static_cast<int>(y.size()) - 1;
    const Real b = a + n * h;
    check_step(a, b, h, n);
    if (h == 0 || a == b)
        throw std::invalid_argument("Table spacing must separate the points.");
    return {a, b, h, y};
}

// Endpoints occur once. Where two panels meet, their endpoint weights add to 2.
inline int weight(Rule rule, int i, int n) {
    if (i == 0 || i == n) return 1;
    if (rule == Rule::trapezoid) return 2;
    if (rule == Rule::simpson13) return i % 2 == 0 ? 2 : 4;
    return i % 3 == 0 ? 2 : 3;
}

struct Result {
    Real factor, sum, value;
};

inline Result integrate(Rule rule, const Grid& grid) {
    const int n = grid.intervals();
    validate_rule(rule, n);
    check_step(grid.a, grid.b, grid.h, n);

    Real factor = grid.h / 2;
    if (rule == Rule::simpson13) factor = grid.h / 3;
    if (rule == Rule::simpson38) factor = grid.h * (3.0L / 8);

    Real sum = 0;
    for (int i = 0; i <= n; ++i) {
        if (!std::isfinite(grid.y[i]))
            throw std::invalid_argument("Every function value must be finite.");
        sum += weight(rule, i, n) * grid.y[i];
    }
    const Real value = factor * sum;
    if (!std::isfinite(sum) || !std::isfinite(value))
        throw std::overflow_error("Calculation overflow. Try smaller inputs.");
    return {factor, sum, value};
}

} // namespace integration
