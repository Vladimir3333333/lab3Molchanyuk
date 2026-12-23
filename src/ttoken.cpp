#include "ttoken.h"

const char* tokenTypeName(TokenType type) noexcept
{
  switch (type)
  {
  case TokenType::Number:
    return "number";
  case TokenType::Identifier:
    return "identifier";
  case TokenType::Function:
    return "function";
  case TokenType::Plus:
    return "plus";
  case TokenType::Minus:
    return "minus";
  case TokenType::Multiply:
    return "multiply";
  case TokenType::Divide:
    return "divide";
  case TokenType::Power:
    return "power";
  case TokenType::UnaryMinus:
    return "unary minus";
  case TokenType::UnaryPlus:
    return "unary plus";
  case TokenType::LeftParen:
    return "left parenthesis";
  case TokenType::RightParen:
    return "right parenthesis";
  case TokenType::Comma:
    return "comma";
  case TokenType::Assign:
    return "assign";
  case TokenType::End:
    return "end";
  }
  return "unknown";
}

std::string tokenToString(const Token& token)
{
  switch (token.type)
  {
  case TokenType::Function:
    return token.text + "/" + std::to_string(token.argumentCount);
  case TokenType::UnaryMinus:
    return "u-";
  case TokenType::UnaryPlus:
    return "u+";
  case TokenType::Assign:
    return token.text + "=";
  default:
    return token.text;
  }
}
