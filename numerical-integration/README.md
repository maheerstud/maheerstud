# Numerical integration practice in C++17

Estimate a definite integral from a formula or a table of equally spaced readings. Follow the calculation one row at a time, then compare your answer with an independent calculus result when a formula is available.

## First run

Open a terminal in the folder containing `mycppfile.cpp`. Keep the `numerical-integration` folder beside it. A C++17 compiler and the standard library are sufficient.

```sh
g++ -std=c++17 -Wall -Wextra -Wpedantic mycppfile.cpp -o practice
./practice all square 0 2 6
```

With MinGW on Windows, use `.\practice.exe` in PowerShell. For interactive practice, run `./practice` without arguments. Press Enter to try the first example, enter another problem on one line, or type `q` to exit.

## How to choose a rule

Count the **gaps** between readings. Seven points give six intervals. With endpoints a and b, each gap has width h = (b − a)/n. At index i, use xᵢ = a + ih and yᵢ = f(xᵢ).

| Method | Allowed n | Weights for n = 6 | Multiply the weighted sum by |
| --- | --- | --- | --- |
| `trap` | Any positive integer | 1, 2, 2, 2, 2, 2, 1 | h/2 |
| `s13` | Even | 1, 4, 2, 4, 2, 4, 1 | h/3 |
| `s38` | Multiple of 3 | 1, 3, 3, 2, 3, 3, 1 | 3h/8 |

The weights come from joining smaller pieces. A trapezoid uses two points with weights 1, 1. Simpson's 1/3 uses three points with weights 1, 4, 1. Simpson's 3/8 uses four points with weights 1, 3, 3, 1. When two pieces share an endpoint, its two weights of 1 add to 2. Count that reading once with weight 2.

Use `all` to compare every valid rule. It explains skipped methods and keeps your interval count unchanged. A multiple of 6 lets you compare all three.

## Worked example — integrate x² from 0 to 2

First predict the answer. The antiderivative is x³/3, so the exact integral is (2³ − 0³)/3 = **8/3**.

1. Choose n = 6. Then h = (2 − 0)/6 = 1/3.
2. Square each x value. Multiply each resulting y by the weight in its method's column.

| i | xᵢ | yᵢ | Trapezoidal w·yᵢ | Simpson 1/3 w·yᵢ | Simpson 3/8 w·yᵢ |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 0 | 0 | 0 | 0 | 0 | 0 |
| 1 | 1/3 | 1/9 | 2/9 | 4/9 | 3/9 |
| 2 | 2/3 | 4/9 | 8/9 | 8/9 | 12/9 |
| 3 | 1 | 1 | 2 | 4 | 2 |
| 4 | 4/3 | 16/9 | 32/9 | 32/9 | 48/9 |
| 5 | 5/3 | 25/9 | 50/9 | 100/9 | 75/9 |
| 6 | 2 | 4 | 4 | 4 | 4 |
| **Sum S** | | | **146/9** | **24** | **64/3** |

3. Multiply each sum by its factor. Absolute error is the magnitude of the difference from 8/3.

| Rule | Calculation | Estimate | Absolute error |
| --- | --- | ---: | ---: |
| Trapezoidal | (1/6)(146/9) = 73/27 | 2.70370370370 | 1/27 |
| Simpson's 1/3 | (1/9)(24) = 8/3 | 2.66666666667 | 0 |
| Simpson's 3/8 | (1/8)(64/3) = 8/3 | 2.66666666667 | 0 |

Straight lines between points on the convex curve x² lie above the curve. That explains the trapezoidal overestimate. Both Simpson rules integrate polynomials through degree three exactly in exact arithmetic. Computers may show tiny rounding errors.

**Try it.** Change 6 to 12. The trapezoidal error for this quadratic drops to 1/108, one quarter of its previous value.

## Practice with formulas

Use `METHOD FUNCTION a b n`. The available functions are `square` (x²), `cube` (x³), `sin` (radians) and `root` (√(1 + x²)). Give numbers as decimals, including π. The program uses an antiderivative to calculate the reference independently.

```sh
./practice trap root 0 1 5
./practice s13 root 0 1 10
./practice s38 cube 0 2 3
./practice all sin 0 3.141592653589793 12
```

- **√(1 + x²)** lies between 1 and √2 on this unit interval. A result below 1 signals a calculation mistake. With five intervals, h = 0.2. The trapezoidal interior weights are all 2. The sum is about 11.5015177436, giving 0.1 × 11.5015177436 ≈ **1.15015177436**. Simpson's 1/3 with ten intervals gives **1.14779328052**. The reference is (√2 + ln(1 + √2))/2 ≈ 1.14779357470.
- **x³** has antiderivative x⁴/4. Over [0, 2] a single 3/8 panel gives **4**.
- **sin(x)** has antiderivative −cos(x). The integral from 0 to π is **2**. Increase n to see how each estimate changes.

## Practice with a velocity table

Use `METHOD table a h y0 y1 ... yn`. Enter the starting time, the time step, then **only the readings**. The program counts the intervals. For these exercises the spacing is two seconds.

```sh
./practice s13 table 0 2 0 16 29 40 39 35 37 27 25
./practice all table 0 2 0 16 29 40 39 35 37 27 25 1
```

- **Through 16 seconds** there are nine readings and eight intervals. Simpson's 1/3 gives (2/3)[0 + 4(16 + 40 + 35 + 27) + 2(29 + 39 + 37) + 25] = **471.333333333**.
- **Through 18 seconds** the last reading adds a ninth interval. The trapezoidal estimate is **497**. Simpson's 3/8 also applies because 9 is divisible by 3. Its estimate is **501**. Simpson's 1/3 needs an even interval count.

If velocity is in m/s, integrating gives displacement in metres. For motion in one direction with nonnegative velocity, this equals distance travelled. For changes of direction, integrate speed for total distance. Measurements alone do not determine the exact integral.

## Tests and limits

Run the following from the folder containing `mycppfile.cpp` to compile and run the C++ checks plus the command-line checks in a temporary directory. This command requires Bash.

```sh
bash numerical-integration/test.sh
```

To run only the portable C++ tests, use the following commands.

```sh
g++ -std=c++17 -Wall -Wextra -Wpedantic numerical-integration/tests.cpp -o integration-tests
./integration-tests
```

The tests check sample points, weight patterns, sums, known integrals, reversed and equal bounds, measured data, and invalid inputs. They exit with a nonzero status on failure. The usual absolute tolerance is 10⁻¹². Tests for non-polynomial approximations allow for the method's numerical error.

- Use 1 to 100,000 intervals. For more than 30 intervals the display shows the first and last ten rows. Every row contributes to the sum.
- Use finite numbers and equally spaced table data. A table needs at least two readings and nonzero spacing. Reversed bounds reverse the integral's sign.
- Calculations use `long double`. Output uses 12 significant digits. Extreme magnitudes or nearly equal bounds can lose precision.
- To try another formula in code, use `sample` with a C++ function or lambda, then call `integrate`. See `tests.cpp` for examples. The console accepts the four named functions and tables.
