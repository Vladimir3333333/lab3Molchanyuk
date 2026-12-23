#include <gtest.h>
#include "test_helpers.h"
#include <string>
#include <vector>

using test_helpers::expectTranslatorError;

TEST(Lexer, tokenizes_decimal_subtraction_and_tracks_positions)
{
  const Translator translator;

  const std::vector<Token> tokens = translator.tokenize("4.5-1.2");

  ASSERT_EQ(tokens.size(), 4u);
  EXPECT_EQ(tokens[0].type, TokenType::Number);
  EXPECT_EQ(tokens[0].text, "4.5");
  EXPECT_DOUBLE_EQ(tokens[0].number, 4.5);
  EXPECT_EQ(tokens[0].position, 0u);

  EXPECT_EQ(tokens[1].type, TokenType::Minus);
  EXPECT_EQ(tokens[1].text, "-");
  EXPECT_EQ(tokens[1].position, 3u);

  EXPECT_EQ(tokens[2].type, TokenType::Number);
  EXPECT_EQ(tokens[2].text, "1.2");
  EXPECT_DOUBLE_EQ(tokens[2].number, 1.2);
  EXPECT_EQ(tokens[2].position, 4u);

  EXPECT_EQ(tokens[3].type, TokenType::End);
  EXPECT_EQ(tokens[3].position, 7u);
}

TEST(Lexer, recognizes_all_operators_parentheses_comma_and_assign)
{
  const Translator translator;

  const std::vector<Token> tokens = translator.tokenize("+-*/^(),=");

  const std::vector<TokenType> expectedTypes = {
    TokenType::Plus,
    TokenType::Minus,
    TokenType::Multiply,
    TokenType::Divide,
    TokenType::Power,
    TokenType::LeftParen,
    TokenType::RightParen,
    TokenType::Comma,
    TokenType::Assign,
    TokenType::End
  };

  ASSERT_EQ(tokens.size(), expectedTypes.size());
  for (std::size_t i = 0; i < expectedTypes.size(); ++i)
  {
    SCOPED_TRACE(i);
    EXPECT_EQ(tokens[i].type, expectedTypes[i]);
    EXPECT_EQ(tokens[i].position, i);
  }
  EXPECT_EQ(tokens[2].text, "*");
  EXPECT_EQ(tokens[4].text, "^");
}

TEST(Lexer, skips_whitespace_but_keeps_source_positions)
{
  const Translator translator;

  const std::vector<Token> tokens = translator.tokenize(" \t2 +\n3 ");

  ASSERT_EQ(tokens.size(), 4u);
  EXPECT_EQ(tokens[0].type, TokenType::Number);
  EXPECT_EQ(tokens[0].position, 2u);
  EXPECT_EQ(tokens[1].type, TokenType::Plus);
  EXPECT_EQ(tokens[1].position, 4u);
  EXPECT_EQ(tokens[2].type, TokenType::Number);
  EXPECT_EQ(tokens[2].position, 6u);
  EXPECT_EQ(tokens[3].type, TokenType::End);
  EXPECT_EQ(tokens[3].position, 8u);
}

TEST(Lexer, tokenizes_identifiers_with_letters_digits_and_underscore)
{
  const Translator translator;

  const std::vector<Token> tokens = translator.tokenize("alpha_1 + _x2 - A");

  ASSERT_EQ(tokens.size(), 6u);
  EXPECT_EQ(tokens[0].type, TokenType::Identifier);
  EXPECT_EQ(tokens[0].text, "alpha_1");
  EXPECT_EQ(tokens[0].position, 0u);
  EXPECT_EQ(tokens[1].type, TokenType::Plus);
  EXPECT_EQ(tokens[2].type, TokenType::Identifier);
  EXPECT_EQ(tokens[2].text, "_x2");
  EXPECT_EQ(tokens[2].position, 10u);
  EXPECT_EQ(tokens[3].type, TokenType::Minus);
  EXPECT_EQ(tokens[4].type, TokenType::Identifier);
  EXPECT_EQ(tokens[4].text, "A");
  EXPECT_EQ(tokens[5].type, TokenType::End);
}

TEST(Lexer, accepts_decimal_and_scientific_number_forms)
{
  struct Case
  {
    const char* input;
    double expected;
  };

  const Case cases[] = {
    {".5", 0.5},
    {"5.", 5.0},
    {"0.125", 0.125},
    {"1e3", 1000.0},
    {"2.5E-2", 0.025},
    {"7.5e+2", 750.0}
  };

  const Translator translator;
  for (const Case& item : cases)
  {
    SCOPED_TRACE(item.input);
    const std::vector<Token> tokens = translator.tokenize(item.input);
    ASSERT_EQ(tokens.size(), 2u);
    ASSERT_EQ(tokens[0].type, TokenType::Number);
    EXPECT_DOUBLE_EQ(tokens[0].number, item.expected);
    EXPECT_EQ(tokens[0].text, item.input);
    EXPECT_EQ(tokens[1].type, TokenType::End);
  }
}

TEST(Lexer, does_not_insert_implicit_multiplication_between_number_and_name)
{
  const Translator translator;

  const std::vector<Token> tokens = translator.tokenize("2x");

  ASSERT_EQ(tokens.size(), 3u);
  EXPECT_EQ(tokens[0].type, TokenType::Number);
  EXPECT_EQ(tokens[0].number, 2.0);
  EXPECT_EQ(tokens[1].type, TokenType::Identifier);
  EXPECT_EQ(tokens[1].text, "x");
  EXPECT_EQ(tokens[1].position, 1u);
}

TEST(Lexer, empty_or_blank_input_contains_only_end_token)
{
  const Translator translator;

  const std::vector<Token> empty = translator.tokenize("");
  ASSERT_EQ(empty.size(), 1u);
  EXPECT_EQ(empty[0].type, TokenType::End);
  EXPECT_EQ(empty[0].position, 0u);

  const std::vector<Token> blank = translator.tokenize(" \t\n ");
  ASSERT_EQ(blank.size(), 1u);
  EXPECT_EQ(blank[0].type, TokenType::End);
  EXPECT_EQ(blank[0].position, 4u);
}

TEST(Lexer, rejects_cyrillic_letters_in_problem_example)
{
  const Translator translator;

  expectTranslatorError(
    [&translator]() { static_cast<void>(translator.tokenize("76гпрооо")); },
    "Недопустимый символ", 2u);
}

TEST(Lexer, rejects_unknown_ascii_symbols_and_reports_position)
{
  const Translator translator;

  expectTranslatorError(
    [&translator]() { static_cast<void>(translator.tokenize("2 @ 3")); },
    "Недопустимый символ '@'", 2u);
  expectTranslatorError(
    [&translator]() { static_cast<void>(translator.tokenize("2;3")); },
    "Недопустимый символ ';'", 1u);
}

TEST(Lexer, rejects_exponent_without_digits)
{
  const Translator translator;

  struct Case
  {
    const char* input;
    std::size_t position;
  };
  const Case invalid[] = {{"1e", 1u}, {"1E+", 1u}, {"2.5e-", 3u}};
  for (const Case& item : invalid)
  {
    SCOPED_TRACE(item.input);
    expectTranslatorError(
      [&translator, &item]() {
        static_cast<void>(translator.tokenize(item.input));
      },
      "после экспоненты", item.position);
  }
}

TEST(Lexer, rejects_number_overflow)
{
  const Translator translator;

  expectTranslatorError(
    [&translator]() { static_cast<void>(translator.tokenize("1e9999")); },
    "за пределы допустимого диапазона", 0u);
}
