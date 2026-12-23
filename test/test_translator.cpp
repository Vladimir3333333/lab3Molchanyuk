#include <gtest.h>
#include "test_helpers.h"
#include <cmath>
#include <cstddef>
#include <string>
#include <vector>

using test_helpers::expectCalculationError;
using test_helpers::expectTranslatorError;

TEST(Translator, evaluates_fractional_subtraction_from_the_task)
{
  Translator translator;

  EXPECT_NEAR(translator.calculate("4.5-1.2"), 3.3, 1e-12);
}

TEST(Translator, respects_arithmetic_operator_precedence)
{
  Translator translator;

  EXPECT_DOUBLE_EQ(translator.calculate("2+3*4"), 14.0);
  EXPECT_DOUBLE_EQ(translator.calculate("2*3+4"), 10.0);
  EXPECT_DOUBLE_EQ(translator.calculate("2+3*4^2"), 50.0);
  EXPECT_DOUBLE_EQ(translator.calculate("100-20/5+2*3"), 102.0);
}

TEST(Translator, subtraction_and_division_are_left_associative)
{
  Translator translator;

  EXPECT_DOUBLE_EQ(translator.calculate("8-3-2"), 3.0);
  EXPECT_DOUBLE_EQ(translator.calculate("8/4/2"), 1.0);
  EXPECT_DOUBLE_EQ(translator.calculate("10-2+3"), 11.0);
  EXPECT_DOUBLE_EQ(translator.calculate("7/2"), 3.5);
}

TEST(Translator, parentheses_override_precedence)
{
  Translator translator;

  EXPECT_DOUBLE_EQ(translator.calculate("(2+3)*4"), 20.0);
  EXPECT_DOUBLE_EQ(translator.calculate("2*(3+4)"), 14.0);
  EXPECT_DOUBLE_EQ(translator.calculate("((2+3)*(4-1))^2"), 225.0);
  EXPECT_DOUBLE_EQ(translator.calculate("((10+2)*3-6)/5"), 6.0);
}

TEST(Translator, accepts_whitespace_decimal_and_scientific_numbers)
{
  Translator translator;

  EXPECT_DOUBLE_EQ(translator.calculate(" .5 + 5. "), 5.5);
  EXPECT_DOUBLE_EQ(translator.calculate("1e2+2.5E1"), 125.0);
  EXPECT_DOUBLE_EQ(translator.calculate("0.125*8"), 1.0);
  EXPECT_DOUBLE_EQ(translator.calculate("1e-3*1000"), 1.0);
}

TEST(Translator, handles_unary_plus_minus_and_repeated_signs)
{
  Translator translator;

  EXPECT_DOUBLE_EQ(translator.calculate("+5"), 5.0);
  EXPECT_DOUBLE_EQ(translator.calculate("2++3"), 5.0);
  EXPECT_DOUBLE_EQ(translator.calculate("2+-3"), -1.0);
  EXPECT_DOUBLE_EQ(translator.calculate("2-+3"), -1.0);
  EXPECT_DOUBLE_EQ(translator.calculate("--2"), 2.0);
  EXPECT_DOUBLE_EQ(translator.calculate("---2"), -2.0);
}

TEST(Translator, unary_minus_negates_its_whole_operand)
{
  Translator translator;

  EXPECT_DOUBLE_EQ(translator.calculate("-5"), -5.0);
  EXPECT_DOUBLE_EQ(translator.calculate("-(2+3)"), -5.0);
  EXPECT_DOUBLE_EQ(translator.calculate("2*-3"), -6.0);
  EXPECT_DOUBLE_EQ(translator.calculate("10/-2"), -5.0);
  EXPECT_DOUBLE_EQ(translator.calculate("-4.5+1.5"), -3.0);
}

TEST(Translator, unary_minus_has_lower_priority_than_power)
{
  Translator translator;

  EXPECT_DOUBLE_EQ(translator.calculate("-2^2"), -4.0);
  EXPECT_DOUBLE_EQ(translator.calculate("(-2)^2"), 4.0);
  EXPECT_DOUBLE_EQ(translator.calculate("-(2^2)"), -4.0);
  EXPECT_DOUBLE_EQ(translator.calculate("(-2)^3"), -8.0);
  EXPECT_DOUBLE_EQ(translator.calculate("-2^-2"), -0.25);
}

TEST(Translator, power_is_right_associative)
{
  Translator translator;

  EXPECT_DOUBLE_EQ(translator.calculate("2^3^2"), 512.0);
  EXPECT_DOUBLE_EQ(translator.calculate("(2^3)^2"), 64.0);
}

TEST(Translator, supports_fractional_and_negative_exponents)
{
  Translator translator;

  EXPECT_DOUBLE_EQ(translator.calculate("2^-2"), 0.25);
  EXPECT_NEAR(translator.calculate("9^0.5"), 3.0, 1e-12);
  EXPECT_NEAR(translator.calculate("2^0.5"), std::sqrt(2.0), 1e-12);
  EXPECT_DOUBLE_EQ(translator.calculate("2^-3^2"), 0.001953125);
}

TEST(Translator, division_by_zero_is_an_error)
{
  Translator translator;

  const char* const inputs[] = {"1/0", "0/0", "1/(2-2)", "5/(3*0)"};
  for (const char* input : inputs)
  {
    SCOPED_TRACE(input);
    expectCalculationError(translator, input, "Деление на ноль");
  }
}

TEST(Translator, non_finite_arithmetic_result_is_an_error)
{
  Translator translator;

  const char* const inputs[] = {"1e308*10", "10^400", "(-10)^401"};
  for (const char* input : inputs)
  {
    SCOPED_TRACE(input);
    expectCalculationError(translator, input, "выходит за пределы");
  }
}

TEST(Translator, assignment_returns_value_and_stores_variable)
{
  Translator translator;

  EXPECT_DOUBLE_EQ(translator.calculate("a=2"), 2.0);
  EXPECT_TRUE(translator.isVariableDefined("a"));
  EXPECT_DOUBLE_EQ(translator.getVariable("a"), 2.0);
  EXPECT_DOUBLE_EQ(translator.calculate("a+3"), 5.0);
}

TEST(Translator, assignment_can_compute_an_expression)
{
  Translator translator;

  EXPECT_DOUBLE_EQ(translator.calculate("result = 2 + 3 * 4"), 14.0);
  EXPECT_DOUBLE_EQ(translator.getVariable("result"), 14.0);
  EXPECT_DOUBLE_EQ(translator.calculate("result / 2"), 7.0);
}

TEST(Translator, assignment_overwrites_previous_value)
{
  Translator translator;

  EXPECT_DOUBLE_EQ(translator.calculate("a=2"), 2.0);
  EXPECT_DOUBLE_EQ(translator.calculate("a=10"), 10.0);
  EXPECT_DOUBLE_EQ(translator.calculate("a+1"), 11.0);
  EXPECT_DOUBLE_EQ(translator.getVariable("a"), 10.0);
}

TEST(Translator, variable_stores_value_at_assignment_time)
{
  Translator translator;

  EXPECT_DOUBLE_EQ(translator.calculate("a=2"), 2.0);
  EXPECT_DOUBLE_EQ(translator.calculate("b=a*3"), 6.0);
  EXPECT_DOUBLE_EQ(translator.calculate("a=10"), 10.0);
  EXPECT_DOUBLE_EQ(translator.getVariable("b"), 6.0);
  EXPECT_DOUBLE_EQ(translator.calculate("b+a"), 16.0);
}

TEST(Translator, identifiers_support_underscore_digits_and_case)
{
  Translator translator;

  EXPECT_DOUBLE_EQ(translator.calculate("_x=1.5"), 1.5);
  EXPECT_DOUBLE_EQ(translator.calculate("x1=2.5"), 2.5);
  EXPECT_DOUBLE_EQ(translator.calculate("X1=10"), 10.0);
  EXPECT_DOUBLE_EQ(translator.calculate("_x+x1+X1"), 14.0);
  EXPECT_DOUBLE_EQ(translator.getVariable("x1"), 2.5);
}

TEST(Translator, assignment_can_use_functions_and_previous_variables)
{
  Translator translator;

  EXPECT_DOUBLE_EQ(translator.calculate("a=2"), 2.0);
  EXPECT_DOUBLE_EQ(translator.calculate("b=a+3"), 5.0);
  EXPECT_DOUBLE_EQ(translator.calculate("c=sqrt(81)+sin(0)"), 9.0);
  EXPECT_DOUBLE_EQ(translator.calculate("c-b"), 4.0);
}

TEST(Translator, reading_an_unknown_variable_is_an_error)
{
  Translator translator;

  expectCalculationError(translator, "x+1", "Неизвестная переменная 'x'", 0u);
  expectCalculationError(translator, "1+unknownName",
                         "Неизвестная переменная 'unknownName'", 2u);
  EXPECT_FALSE(translator.isVariableDefined("x"));
}

TEST(Translator, failed_assignment_does_not_create_variable)
{
  Translator translator;

  expectCalculationError(translator, "a=missing+1",
                         "Неизвестная переменная 'missing'", 2u);

  EXPECT_FALSE(translator.isVariableDefined("a"));
  EXPECT_FALSE(translator.isVariableDefined("missing"));
}

TEST(Translator, failed_reassignment_keeps_previous_value)
{
  Translator translator;
  ASSERT_DOUBLE_EQ(translator.calculate("a=10"), 10.0);

  expectCalculationError(translator, "a=1/0", "Деление на ноль", 3u);

  EXPECT_DOUBLE_EQ(translator.getVariable("a"), 10.0);
}

TEST(Translator, clear_variables_removes_all_names)
{
  Translator translator;
  ASSERT_DOUBLE_EQ(translator.calculate("a=2"), 2.0);
  ASSERT_DOUBLE_EQ(translator.calculate("b=3"), 3.0);

  translator.clearVariables();

  EXPECT_FALSE(translator.isVariableDefined("a"));
  EXPECT_FALSE(translator.isVariableDefined("b"));
  expectCalculationError(translator, "a+1", "Неизвестная переменная 'a'", 0u);
  EXPECT_DOUBLE_EQ(translator.calculate("a=4"), 4.0);
}

TEST(Translator, translator_objects_have_independent_variables)
{
  Translator first;
  Translator second;

  ASSERT_DOUBLE_EQ(first.calculate("a=5"), 5.0);
  EXPECT_FALSE(second.isVariableDefined("a"));
  expectCalculationError(second, "a+1", "Неизвестная переменная 'a'", 0u);
  EXPECT_DOUBLE_EQ(second.calculate("a=7"), 7.0);
  EXPECT_DOUBLE_EQ(first.calculate("a"), 5.0);
  EXPECT_DOUBLE_EQ(second.calculate("a"), 7.0);
}

TEST(Translator, get_variable_reports_unknown_name)
{
  const Translator translator;

  expectTranslatorError(
    [&translator]() { static_cast<void>(translator.getVariable("absent")); },
    "Неизвестная переменная 'absent'");
}

TEST(Translator, reports_problem_examples_as_errors)
{
  Translator translator;

  expectCalculationError(translator, "76гпрооо", "Недопустимый символ", 2u);
  expectCalculationError(translator, "56+*67", "Ожидалось", 3u);
  expectCalculationError(translator, "", "Пустое выражение", 0u);
}

TEST(Translator, calculate_matches_manual_three_stage_pipeline)
{
  Translator translator;
  const std::string input = "2*(3+4)^2";

  const std::vector<Token> tokens = translator.tokenize(input);
  const std::vector<Token> rpn = translator.toRPN(tokens);
  const double fromPipeline = translator.evaluate(rpn);
  const double fromCalculate = translator.calculate(input);

  EXPECT_DOUBLE_EQ(fromPipeline, fromCalculate);
  EXPECT_DOUBLE_EQ(fromCalculate, 98.0);
}

TEST(Translator, evaluate_accepts_a_manually_built_rpn)
{
  Translator translator;
  const std::vector<Token> rpn = {
    Token{TokenType::Number, "4", 4.0, 0, 0},
    Token{TokenType::Number, "2", 2.0, 2, 0},
    Token{TokenType::Divide, "/", 0.0, 3, 0},
    Token{TokenType::UnaryMinus, "-", 0.0, 4, 0}
  };

  EXPECT_DOUBLE_EQ(translator.evaluate(rpn), -2.0);
}

TEST(Translator, evaluate_can_execute_manual_assignment_instruction)
{
  Translator translator;
  const std::vector<Token> rpn = {
    Token{TokenType::Number, "7", 7.0, 2, 0},
    Token{TokenType::Assign, "answer", 0.0, 0, 0}
  };

  EXPECT_DOUBLE_EQ(translator.evaluate(rpn), 7.0);
  EXPECT_DOUBLE_EQ(translator.getVariable("answer"), 7.0);
}

TEST(Translator, evaluate_rejects_empty_or_incomplete_rpn)
{
  Translator translator;

  expectTranslatorError(
    [&translator]() {
      static_cast<void>(translator.evaluate(std::vector<Token>{}));
    },
    "стек пуст");
  expectTranslatorError(
    [&translator]() {
      static_cast<void>(translator.evaluate({
        Token{TokenType::Number, "1", 1.0, 0, 0},
        Token{TokenType::Plus, "+", 0.0, 1, 0}
      }));
    },
    "недостаточно операндов", 1u);
}

TEST(Translator, evaluate_rejects_extra_operands_and_foreign_tokens)
{
  Translator translator;

  expectTranslatorError(
    [&translator]() {
      static_cast<void>(translator.evaluate({
        Token{TokenType::Number, "1", 1.0, 0, 0},
        Token{TokenType::Number, "2", 2.0, 1, 0}
      }));
    },
    "лишние операнды");
  expectTranslatorError(
    [&translator]() {
      static_cast<void>(translator.evaluate({
        Token{TokenType::Number, "1", 1.0, 0, 0},
        Token{TokenType::LeftParen, "(", 0.0, 1, 0}
      }));
    },
    "Некорректный токен", 1u);
  expectTranslatorError(
    [&translator]() {
      static_cast<void>(translator.evaluate({
        Token{TokenType::End, "", 0.0, 0, 0}
      }));
    },
    "Некорректный токен", 0u);
}

TEST(Translator, evaluate_validates_function_name_and_arity)
{
  Translator translator;

  expectTranslatorError(
    [&translator]() {
      static_cast<void>(translator.evaluate({
        Token{TokenType::Number, "1", 1.0, 0, 0},
        Token{TokenType::Function, "unknown", 0.0, 1, 1}
      }));
    },
    "Неизвестная функция 'unknown'", 1u);
  expectTranslatorError(
    [&translator]() {
      static_cast<void>(translator.evaluate({
        Token{TokenType::Number, "1", 1.0, 0, 0},
        Token{TokenType::Number, "2", 2.0, 0, 0},
        Token{TokenType::Function, "sin", 0.0, 1, 2}
      }));
    },
    "Неверное число аргументов функции 'sin'", 1u);
}

TEST(Translator, evaluate_rejects_reserved_name_in_manual_assignment)
{
  Translator translator;

  expectTranslatorError(
    [&translator]() {
      static_cast<void>(translator.evaluate({
        Token{TokenType::Number, "2", 2.0, 2, 0},
        Token{TokenType::Assign, "sin", 0.0, 0, 0}
      }));
    },
    "зарезервировано для функции", 0u);
  EXPECT_FALSE(translator.isVariableDefined("sin"));
}
