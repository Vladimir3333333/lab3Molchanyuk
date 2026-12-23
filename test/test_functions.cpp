#include <gtest.h>
#include "test_helpers.h"
#include <cmath>
using test_helpers::expectCalculationError;
using test_helpers::kPi;

TEST(Functions, evaluates_trigonometric_functions)
{
  Translator translator;
  ASSERT_NEAR(translator.calculate("PI=3.14159265358979323846"), kPi, 1e-15);

  EXPECT_NEAR(translator.calculate("sin(PI/6)"), 0.5, 1e-12);
  EXPECT_NEAR(translator.calculate("cos(PI/3)"), 0.5, 1e-12);
  EXPECT_NEAR(translator.calculate("tan(PI/4)"), 1.0, 1e-12);
  EXPECT_NEAR(translator.calculate("sin(PI/2)"), 1.0, 1e-12);
}

TEST(Functions, evaluates_inverse_trigonometric_functions)
{
  Translator translator;

  EXPECT_NEAR(translator.calculate("asin(0.5)"), kPi / 6.0, 1e-12);
  EXPECT_NEAR(translator.calculate("acos(0.5)"), kPi / 3.0, 1e-12);
  EXPECT_NEAR(translator.calculate("atan(1)"), kPi / 4.0, 1e-12);
}

TEST(Functions, evaluates_hyperbolic_functions)
{
  Translator translator;

  EXPECT_DOUBLE_EQ(translator.calculate("sinh(0)"), 0.0);
  EXPECT_DOUBLE_EQ(translator.calculate("cosh(0)"), 1.0);
  EXPECT_DOUBLE_EQ(translator.calculate("tanh(0)"), 0.0);
  EXPECT_NEAR(translator.calculate("sinh(1)"), std::sinh(1.0), 1e-12);
  EXPECT_NEAR(translator.calculate("cosh(1)"), std::cosh(1.0), 1e-12);
  EXPECT_NEAR(translator.calculate("tanh(1)"), std::tanh(1.0), 1e-12);
}

TEST(Functions, evaluates_square_and_cube_roots)
{
  Translator translator;

  EXPECT_DOUBLE_EQ(translator.calculate("sqrt(81)"), 9.0);
  EXPECT_DOUBLE_EQ(translator.calculate("sqrt(2.25)"), 1.5);
  EXPECT_DOUBLE_EQ(translator.calculate("sqrt(0)"), 0.0);
  EXPECT_DOUBLE_EQ(translator.calculate("cbrt(-27)"), -3.0);
  EXPECT_DOUBLE_EQ(translator.calculate("cbrt(8)"), 2.0);
}

TEST(Functions, evaluates_absolute_value)
{
  Translator translator;

  EXPECT_DOUBLE_EQ(translator.calculate("abs(-3.5)"), 3.5);
  EXPECT_DOUBLE_EQ(translator.calculate("abs(2)"), 2.0);
  EXPECT_DOUBLE_EQ(translator.calculate("fabs(-2)"), 2.0);
  EXPECT_DOUBLE_EQ(translator.calculate("abs(-2)^2"), 4.0);
}

TEST(Functions, evaluates_exponential_and_logarithmic_functions)
{
  Translator translator;

  EXPECT_NEAR(translator.calculate("exp(1)"), std::exp(1.0), 1e-12);
  EXPECT_DOUBLE_EQ(translator.calculate("exp(0)"), 1.0);
  EXPECT_DOUBLE_EQ(translator.calculate("log(1)"), 0.0);
  EXPECT_NEAR(translator.calculate("log(exp(2))"), 2.0, 1e-12);
  EXPECT_DOUBLE_EQ(translator.calculate("log10(1000)"), 3.0);
  EXPECT_DOUBLE_EQ(translator.calculate("log2(1024)"), 10.0);
}

TEST(Functions, evaluates_rounding_functions)
{
  Translator translator;

  EXPECT_DOUBLE_EQ(translator.calculate("floor(2.9)"), 2.0);
  EXPECT_DOUBLE_EQ(translator.calculate("floor(-1.2)"), -2.0);
  EXPECT_DOUBLE_EQ(translator.calculate("ceil(2.1)"), 3.0);
  EXPECT_DOUBLE_EQ(translator.calculate("ceil(-1.2)"), -1.0);
  EXPECT_DOUBLE_EQ(translator.calculate("round(2.5)"), 3.0);
  EXPECT_DOUBLE_EQ(translator.calculate("round(-2.5)"), -3.0);
}

TEST(Functions, evaluates_two_argument_library_functions)
{
  Translator translator;

  EXPECT_DOUBLE_EQ(translator.calculate("pow(2,10)"), 1024.0);
  EXPECT_DOUBLE_EQ(translator.calculate("pow(9,0.5)"), 3.0);
  EXPECT_NEAR(translator.calculate("atan2(0,-1)"), kPi, 1e-12);
  EXPECT_NEAR(translator.calculate("atan2(1,1)"), kPi / 4.0, 1e-12);
}

TEST(Functions, supports_nested_calls_and_expression_arguments)
{
  Translator translator;

  EXPECT_DOUBLE_EQ(translator.calculate("sqrt(abs(-81))"), 9.0);
  EXPECT_DOUBLE_EQ(translator.calculate("pow(1+1, 3-1)"), 4.0);
  EXPECT_DOUBLE_EQ(translator.calculate("pow(sqrt(16), 2)"), 16.0);
  EXPECT_NEAR(translator.calculate("sin(cos(0))"), std::sin(1.0), 1e-12);
  EXPECT_NEAR(translator.calculate("atan2(1+1, 2*3)"),
              std::atan2(2.0, 6.0), 1e-12);
}

TEST(Functions, function_result_takes_part_in_operator_precedence)
{
  Translator translator;

  EXPECT_DOUBLE_EQ(translator.calculate("2^pow(3,2)"), 512.0);
  EXPECT_DOUBLE_EQ(translator.calculate("sqrt(100)+3*2"), 16.0);
  EXPECT_DOUBLE_EQ(translator.calculate("-sin(0)+5"), 5.0);
}

TEST(Functions, rejects_arguments_outside_real_domain)
{
  Translator translator;

  const char* const inputs[] = {
    "sqrt(-1)",
    "log(0)",
    "log(-1)",
    "log10(0)",
    "log2(-2)",
    "asin(2)",
    "acos(-2)",
    "(-1)^0.5",
    "pow(-1,0.5)"
  };

  for (const char* input : inputs)
  {
    SCOPED_TRACE(input);
    expectCalculationError(translator, input, "Результат вычисления");
  }
}

TEST(Functions, rejects_function_result_overflow)
{
  Translator translator;

  expectCalculationError(translator, "exp(1000)", "выходит за пределы");
  expectCalculationError(translator, "sinh(1000)", "выходит за пределы");
}
