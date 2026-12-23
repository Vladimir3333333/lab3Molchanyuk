#include <gtest.h>
#include "test_helpers.h"
#include <string>
#include <vector>

using test_helpers::expectRPNError;
using test_helpers::rpnText;

TEST(RPN, respects_multiplication_priority_over_addition)
{
  const Translator translator;

  EXPECT_EQ(rpnText(translator, "2+3*4"),
            (std::vector<std::string>{"2", "3", "4", "*", "+"}));
  EXPECT_EQ(rpnText(translator, "2*3+4"),
            (std::vector<std::string>{"2", "3", "*", "4", "+"}));
}

TEST(RPN, parentheses_change_the_order_of_operations)
{
  const Translator translator;

  EXPECT_EQ(rpnText(translator, "(2+3)*4"),
            (std::vector<std::string>{"2", "3", "+", "4", "*"}));
  EXPECT_EQ(rpnText(translator, "((2+3)*4)"),
            (std::vector<std::string>{"2", "3", "+", "4", "*"}));
}

TEST(RPN, subtraction_and_division_are_left_associative)
{
  const Translator translator;

  EXPECT_EQ(rpnText(translator, "8-3-2"),
            (std::vector<std::string>{"8", "3", "-", "2", "-"}));
  EXPECT_EQ(rpnText(translator, "8/4/2"),
            (std::vector<std::string>{"8", "4", "/", "2", "/"}));
}

TEST(RPN, power_is_right_associative)
{
  const Translator translator;

  EXPECT_EQ(rpnText(translator, "2^3^2"),
            (std::vector<std::string>{"2", "3", "2", "^", "^"}));
  EXPECT_EQ(rpnText(translator, "(2^3)^2"),
            (std::vector<std::string>{"2", "3", "^", "2", "^"}));
}

TEST(RPN, unary_minus_is_emitted_as_a_separate_operation)
{
  const Translator translator;

  EXPECT_EQ(rpnText(translator, "-2^2"),
            (std::vector<std::string>{"2", "2", "^", "u-"}));
  EXPECT_EQ(rpnText(translator, "(-2)^2"),
            (std::vector<std::string>{"2", "u-", "2", "^"}));
  EXPECT_EQ(rpnText(translator, "2*-3"),
            (std::vector<std::string>{"2", "3", "u-", "*"}));
}

TEST(RPN, power_consumes_unary_expression_as_its_right_operand)
{
  const Translator translator;

  EXPECT_EQ(rpnText(translator, "2^-2"),
            (std::vector<std::string>{"2", "2", "u-", "^"}));
  EXPECT_EQ(rpnText(translator, "2^-3^2"),
            (std::vector<std::string>{"2", "3", "2", "^", "u-", "^"}));
}

TEST(RPN, keeps_unary_plus_and_repeated_signs_distinct)
{
  const Translator translator;

  EXPECT_EQ(rpnText(translator, "+5"),
            (std::vector<std::string>{"5", "u+"}));
  EXPECT_EQ(rpnText(translator, "--2"),
            (std::vector<std::string>{"2", "u-", "u-"}));
  EXPECT_EQ(rpnText(translator, "2++3"),
            (std::vector<std::string>{"2", "3", "u+", "+"}));
}

TEST(RPN, emits_function_after_its_arguments_with_argument_count)
{
  const Translator translator;

  const std::vector<Token> rpn = translator.toRPN("pow(2, 3+1)");

  ASSERT_EQ(rpn.size(), 5u);
  EXPECT_EQ(rpn[0].type, TokenType::Number);
  EXPECT_EQ(rpn[1].type, TokenType::Number);
  EXPECT_EQ(rpn[2].type, TokenType::Number);
  EXPECT_EQ(rpn[3].type, TokenType::Plus);
  EXPECT_EQ(rpn[4].type, TokenType::Function);
  EXPECT_EQ(rpn[4].text, "pow");
  EXPECT_EQ(rpn[4].argumentCount, 2u);
  EXPECT_EQ(rpn[4].position, 0u);

  EXPECT_EQ(rpnText(translator, "pow(2, 3+1)"),
            (std::vector<std::string>{"2", "3", "1", "+", "pow/2"}));
}

TEST(RPN, supports_unary_functions_inside_other_expressions)
{
  const Translator translator;

  EXPECT_EQ(rpnText(translator, "sqrt(abs(-16))+1"),
            (std::vector<std::string>{"16", "u-", "abs/1", "sqrt/1",
                                      "1", "+"}));
}

TEST(RPN, supports_two_argument_functions_and_expression_arguments)
{
  const Translator translator;

  EXPECT_EQ(rpnText(translator, "atan2(1+1, 2*3)"),
            (std::vector<std::string>{"1", "1", "+", "2", "3", "*",
                                      "atan2/2"}));
}

TEST(RPN, assignment_is_emitted_after_the_right_hand_side)
{
  const Translator translator;

  const std::vector<Token> rpn = translator.toRPN("a=2+3*4");

  ASSERT_EQ(rpn.size(), 6u);
  EXPECT_EQ(rpnText(rpn),
            (std::vector<std::string>{"2", "3", "4", "*", "+", "a="}));

  const Token& assignment = rpn.back();
  EXPECT_EQ(assignment.type, TokenType::Assign);
  EXPECT_EQ(assignment.text, "a");
  EXPECT_EQ(assignment.position, 0u);
}

TEST(RPN, end_token_is_not_part_of_reverse_polish_notation)
{
  const Translator translator;

  const std::vector<Token> rpn = translator.toRPN("1+2");

  ASSERT_FALSE(rpn.empty());
  for (const Token& token : rpn)
    EXPECT_NE(token.type, TokenType::End);
}

TEST(RPN, building_rpn_does_not_execute_assignment)
{
  Translator translator;

  static_cast<void>(translator.toRPN("a=2"));

  EXPECT_FALSE(translator.isVariableDefined("a"));
}

TEST(RPN, overload_from_token_vector_matches_string_overload)
{
  const Translator translator;
  const std::vector<Token> tokens = translator.tokenize("(x1-2)^3/4");

  EXPECT_EQ(rpnText(translator.toRPN(tokens)),
            rpnText(translator, "(x1-2)^3/4"));
}

TEST(RPN, rejects_binary_operator_without_left_or_right_operand)
{
  const Translator translator;

  expectRPNError(translator, "56+*67", "Ожидалось", 3u);
  expectRPNError(translator, "*2", "Ожидалось", 0u);
  expectRPNError(translator, "2+", "Ожидалось", 2u);
  expectRPNError(translator, "2^", "Ожидалось", 2u);
  expectRPNError(translator, "2*/3", "Ожидалось", 2u);
}

TEST(RPN, rejects_empty_input_and_empty_parentheses)
{
  const Translator translator;

  expectRPNError(translator, "", "Пустое выражение", 0u);
  expectRPNError(translator, " \t\n", "Пустое выражение", 3u);
  expectRPNError(translator, "()", "Ожидалось", 1u);
  expectRPNError(translator, "2*()", "Ожидалось", 3u);
}

TEST(RPN, rejects_unbalanced_or_misplaced_parentheses)
{
  const Translator translator;

  expectRPNError(translator, "(2+3", "закрывающая скобка", 4u);
  expectRPNError(translator, "2+(3+4", "закрывающая скобка", 6u);
  expectRPNError(translator, "2+3)", "Неожиданный токен ')'", 3u);
  expectRPNError(translator, ")2+3(", "Ожидалось", 0u);
}

TEST(RPN, rejects_missing_operator_between_operands)
{
  const Translator translator;

  expectRPNError(translator, "2 3", "Неожиданный токен '3'", 2u);
  expectRPNError(translator, "2(3)", "Неожиданный токен '('", 1u);
  expectRPNError(translator, "2x", "Неожиданный токен 'x'", 1u);
  expectRPNError(translator, "sin 1", "Неожиданный токен '1'", 4u);
  expectRPNError(translator, "2,3", "Неожиданный токен ','", 1u);
  expectRPNError(translator, "2..3", "Неожиданный токен '.3'", 2u);
}

TEST(RPN, rejects_unknown_functions_and_wrong_argument_counts)
{
  const Translator translator;

  expectRPNError(translator, "unknown(1)", "Неизвестная функция 'unknown'", 0u);
  expectRPNError(translator, "sin()", "Неверное число аргументов", 0u);
  expectRPNError(translator, "sin(1,2)", "ожидается 1, получено 2", 0u);
  expectRPNError(translator, "pow(2)", "ожидается 2, получено 1", 0u);
  expectRPNError(translator, "pow(2,3,4)", "ожидается 2, получено 3", 0u);
  expectRPNError(translator, "sin(1,)", "Ожидалось", 6u);
  expectRPNError(translator, "sin(,1)", "Ожидалось", 4u);
}

TEST(RPN, assignment_is_only_allowed_at_statement_level)
{
  const Translator translator;

  expectRPNError(translator, "1+a=2", "Неожиданный токен '='", 3u);
  expectRPNError(translator, "a+b=2", "Неожиданный токен '='", 3u);
  expectRPNError(translator, "(a=2)", "закрывающая скобка", 2u);
  expectRPNError(translator, "a=b=2", "Неожиданный токен '='", 3u);
  expectRPNError(translator, "a=", "Ожидалось", 2u);
  expectRPNError(translator, "=2", "Ожидалось", 0u);
  expectRPNError(translator, "a==2", "Ожидалось", 2u);
}

TEST(RPN, rejects_assignment_to_a_builtin_function_name)
{
  const Translator translator;

  expectRPNError(translator, "sin=2", "зарезервировано для функции", 0u);
  expectRPNError(translator, "pow=1", "зарезервировано для функции", 0u);
  expectRPNError(translator, "a=sin=2", "Неожиданный токен '='", 5u);
}
