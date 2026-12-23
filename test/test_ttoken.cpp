#include <gtest.h>
#include "ttoken.h"

TEST(Token, default_value_is_end_token)
{
  const Token token;

  EXPECT_EQ(token.type, TokenType::End);
  EXPECT_TRUE(token.text.empty());
  EXPECT_DOUBLE_EQ(token.number, 0.0);
  EXPECT_EQ(token.position, 0u);
  EXPECT_EQ(token.argumentCount, 0u);
}

TEST(Token, has_readable_names_for_all_types)
{
  EXPECT_STREQ(tokenTypeName(TokenType::Number), "number");
  EXPECT_STREQ(tokenTypeName(TokenType::Identifier), "identifier");
  EXPECT_STREQ(tokenTypeName(TokenType::Function), "function");
  EXPECT_STREQ(tokenTypeName(TokenType::Plus), "plus");
  EXPECT_STREQ(tokenTypeName(TokenType::Minus), "minus");
  EXPECT_STREQ(tokenTypeName(TokenType::Multiply), "multiply");
  EXPECT_STREQ(tokenTypeName(TokenType::Divide), "divide");
  EXPECT_STREQ(tokenTypeName(TokenType::Power), "power");
  EXPECT_STREQ(tokenTypeName(TokenType::UnaryMinus), "unary minus");
  EXPECT_STREQ(tokenTypeName(TokenType::UnaryPlus), "unary plus");
  EXPECT_STREQ(tokenTypeName(TokenType::LeftParen), "left parenthesis");
  EXPECT_STREQ(tokenTypeName(TokenType::RightParen), "right parenthesis");
  EXPECT_STREQ(tokenTypeName(TokenType::Comma), "comma");
  EXPECT_STREQ(tokenTypeName(TokenType::Assign), "assign");
  EXPECT_STREQ(tokenTypeName(TokenType::End), "end");
}

TEST(Token, formats_operators_and_operands_for_rpn_output)
{
  EXPECT_EQ(tokenToString(Token{TokenType::Number, "4.50", 4.5, 0, 0}),
            "4.50");
  EXPECT_EQ(tokenToString(Token{TokenType::Identifier, "alpha", 0.0, 0, 0}),
            "alpha");
  EXPECT_EQ(tokenToString(Token{TokenType::Function, "sin", 0.0, 0, 1}),
            "sin/1");
  EXPECT_EQ(tokenToString(Token{TokenType::UnaryMinus, "-", 0.0, 0, 0}),
            "u-");
  EXPECT_EQ(tokenToString(Token{TokenType::UnaryPlus, "+", 0.0, 0, 0}),
            "u+");
  EXPECT_EQ(tokenToString(Token{TokenType::Assign, "a", 0.0, 0, 0}),
            "a=");
  EXPECT_EQ(tokenToString(Token{TokenType::Power, "^", 0.0, 0, 0}), "^");
}
