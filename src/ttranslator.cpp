#include "ttranslator.h"
#include <cctype>
#include <charconv>
#include <cmath>
#include <memory>
#include <system_error>
#include <utility>

namespace
{
  bool isAsciiDigit(unsigned char ch) noexcept
  {
    return ch >= static_cast<unsigned char>('0') &&
           ch <= static_cast<unsigned char>('9');
  }

  bool isIdentifierStart(unsigned char ch) noexcept
  {
    return (ch >= static_cast<unsigned char>('a') &&
            ch <= static_cast<unsigned char>('z')) ||
           (ch >= static_cast<unsigned char>('A') &&
            ch <= static_cast<unsigned char>('Z')) ||
           ch == static_cast<unsigned char>('_');
  }

  bool isIdentifierPart(unsigned char ch) noexcept
  {
    return isIdentifierStart(ch) || isAsciiDigit(ch);
  }

  std::string describeToken(const Token& token)
  {
    if (!token.text.empty())
      return "'" + token.text + "'";
    return tokenTypeName(token.type);
  }

  //Таблица встроенных функций
  using BuiltinFunction = double (*)(const std::vector<double>&);

  struct BuiltinFunctionInfo
  {
    std::size_t arity;
    BuiltinFunction apply;
  };

  const std::map<std::string, BuiltinFunctionInfo>& builtins()
  {
    static const std::map<std::string, BuiltinFunctionInfo> table = {
      {"sin", {1, [](const std::vector<double>& a) { return std::sin(a[0]); }}},
      {"cos", {1, [](const std::vector<double>& a) { return std::cos(a[0]); }}},
      {"tan", {1, [](const std::vector<double>& a) { return std::tan(a[0]); }}},
      {"asin", {1, [](const std::vector<double>& a) { return std::asin(a[0]); }}},
      {"acos", {1, [](const std::vector<double>& a) { return std::acos(a[0]); }}},
      {"atan", {1, [](const std::vector<double>& a) { return std::atan(a[0]); }}},
      {"sinh", {1, [](const std::vector<double>& a) { return std::sinh(a[0]); }}},
      {"cosh", {1, [](const std::vector<double>& a) { return std::cosh(a[0]); }}},
      {"tanh", {1, [](const std::vector<double>& a) { return std::tanh(a[0]); }}},
      {"sqrt", {1, [](const std::vector<double>& a) { return std::sqrt(a[0]); }}},
      {"cbrt", {1, [](const std::vector<double>& a) { return std::cbrt(a[0]); }}},
      {"abs", {1, [](const std::vector<double>& a) { return std::fabs(a[0]); }}},
      {"fabs", {1, [](const std::vector<double>& a) { return std::fabs(a[0]); }}},
      {"exp", {1, [](const std::vector<double>& a) { return std::exp(a[0]); }}},
      {"log", {1, [](const std::vector<double>& a) { return std::log(a[0]); }}},
      {"log10", {1, [](const std::vector<double>& a) { return std::log10(a[0]); }}},
      {"log2", {1, [](const std::vector<double>& a) { return std::log2(a[0]); }}},
      {"floor", {1, [](const std::vector<double>& a) { return std::floor(a[0]); }}},
      {"ceil", {1, [](const std::vector<double>& a) { return std::ceil(a[0]); }}},
      {"round", {1, [](const std::vector<double>& a) { return std::round(a[0]); }}},
      {"pow", {2, [](const std::vector<double>& a) { return std::pow(a[0], a[1]); }}},
      {"atan2", {2, [](const std::vector<double>& a) { return std::atan2(a[0], a[1]); }}}
    };
    return table;
  }

  bool isBuiltin(const std::string& name)
  {
    return builtins().find(name) != builtins().end();
  }

  //Синтакс дерево только внутри toRPN
  enum class NodeKind
  {
    Number,
    Variable,
    Unary,
    Binary,
    Call,
    Assign
  };

  struct Node
  {
    NodeKind kind = NodeKind::Number;
    double number = 0.0;
    std::string text;
    TokenType operation = TokenType::End;
    std::size_t position = 0;
    std::vector<std::unique_ptr<Node>> children;
  };

  std::unique_ptr<Node> makeNode(NodeKind kind, std::size_t position)
  {
    auto node = std::make_unique<Node>();
    node->kind = kind;
    node->position = position;
    return node;
  }


  class Parser
  {
  public:
    explicit Parser(const std::vector<Token>& tokens)
      : tokens_(tokens), position_(0)
    {
      endToken_.type = TokenType::End;
      endToken_.position = tokens.empty() ? 0 : tokens.back().position;
    }

    std::unique_ptr<Node> parse()
    {
      if (peek().type == TokenType::End)
        throw TranslatorError("Пустое выражение", peek().position);

      std::unique_ptr<Node> result;
      if (peek().type == TokenType::Identifier &&
          peek(1).type == TokenType::Assign)
      {
        const Token name = peek();
        if (isBuiltin(name.text))
          throw TranslatorError("Имя '" + name.text +
                                "' зарезервировано для функции", name.position);

        result = makeNode(NodeKind::Assign, name.position);
        result->text = name.text;
        advance(); // имя переменной
        advance(); // '='
        result->children.push_back(parseExpression());
      }
      else
      {
        result = parseExpression();
      }

      if (peek().type != TokenType::End)
      {
        throw TranslatorError("Неожиданный токен " +
                              describeToken(peek()) + " после выражения",
                              peek().position);
      }
      return result;
    }

  private:
    const Token& peek(std::size_t offset = 0) const
    {
      const std::size_t index = position_ + offset;
      if (index >= tokens_.size())
        return endToken_;
      return tokens_[index];
    }

    const Token& advance()
    {
      const Token& token = peek();
      if (token.type != TokenType::End)
        ++position_;
      return token;
    }

    bool match(TokenType type)
    {
      if (peek().type != type)
        return false;
      ++position_;
      return true;
    }

    std::unique_ptr<Node> parseExpression()
    {
      return parseAdditive();
    }

    std::unique_ptr<Node> parseAdditive()
    {
      std::unique_ptr<Node> left = parseMultiplicative();
      while (peek().type == TokenType::Plus ||
             peek().type == TokenType::Minus)
      {
        const Token operation = peek();
        advance();
        auto node = makeNode(NodeKind::Binary, operation.position);
        node->operation = operation.type;
        node->children.push_back(std::move(left));
        node->children.push_back(parseMultiplicative());
        left = std::move(node);
      }
      return left;
    }

    std::unique_ptr<Node> parseMultiplicative()
    {
      std::unique_ptr<Node> left = parseUnary();
      while (peek().type == TokenType::Multiply ||
             peek().type == TokenType::Divide)
      {
        const Token operation = peek();
        advance();
        auto node = makeNode(NodeKind::Binary, operation.position);
        node->operation = operation.type;
        node->children.push_back(std::move(left));
        node->children.push_back(parseUnary());
        left = std::move(node);
      }
      return left;
    }

    std::unique_ptr<Node> parseUnary()
    {
      if (peek().type == TokenType::Plus ||
          peek().type == TokenType::Minus)
      {
        const Token operation = peek();
        advance();
        auto node = makeNode(NodeKind::Unary, operation.position);
        node->operation = operation.type == TokenType::Minus
                            ? TokenType::UnaryMinus
                            : TokenType::UnaryPlus;
        node->children.push_back(parseUnary());
        return node;
      }
      return parsePower();
    }

    std::unique_ptr<Node> parsePower()
    {
      std::unique_ptr<Node> base = parsePrimary();
      if (peek().type == TokenType::Power)
      {
        const Token operation = peek();
        advance();
        auto node = makeNode(NodeKind::Binary, operation.position);
        node->operation = TokenType::Power;
        node->children.push_back(std::move(base));
        node->children.push_back(parseUnary());
        return node;
      }
      return base;
    }

    std::unique_ptr<Node> parsePrimary()
    {
      if (peek().type == TokenType::Number)
      {
        const Token number = peek();
        advance();
        auto node = makeNode(NodeKind::Number, number.position);
        node->number = number.number;
        node->text = number.text;
        return node;
      }

      if (peek().type == TokenType::Identifier)
      {
        const Token name = peek();
        advance();

        if (peek().type != TokenType::LeftParen)
        {
          auto node = makeNode(NodeKind::Variable, name.position);
          node->text = name.text;
          return node;
        }

        advance(); // '('
        auto node = makeNode(NodeKind::Call, name.position);
        node->text = name.text;

        if (peek().type != TokenType::RightParen)
        {
          node->children.push_back(parseExpression());
          while (match(TokenType::Comma))
            node->children.push_back(parseExpression());
        }

        if (peek().type != TokenType::RightParen)
        {
          throw TranslatorError("Ожидалась закрывающая скобка ')'",
                                peek().position);
        }
        advance(); // ')'

        const auto function = builtins().find(name.text);
        if (function == builtins().end())
        {
          throw TranslatorError("Неизвестная функция '" + name.text + "'",
                                name.position);
        }
        if (node->children.size() != function->second.arity)
        {
          throw TranslatorError("Неверное число аргументов функции '" +
                                name.text + "': ожидается " +
                                std::to_string(function->second.arity) +
                                ", получено " +
                                std::to_string(node->children.size()),
                                name.position);
        }
        return node;
      }

      if (match(TokenType::LeftParen))
      {
        std::unique_ptr<Node> inside = parseExpression();
        if (!match(TokenType::RightParen))
        {
          throw TranslatorError("Ожидалась закрывающая скобка ')'",
                                peek().position);
        }
        return inside;
      }

      throw TranslatorError("Ожидалось число, переменная, функция или '('; "
                            "получено " + describeToken(peek()),
                            peek().position);
    }

    const std::vector<Token>& tokens_;
    std::size_t position_;
    Token endToken_;
  };

  std::string operatorText(TokenType type)
  {
    switch (type)
    {
    case TokenType::Plus:
      return "+";
    case TokenType::Minus:
      return "-";
    case TokenType::Multiply:
      return "*";
    case TokenType::Divide:
      return "/";
    case TokenType::Power:
      return "^";
    case TokenType::UnaryMinus:
      return "-";
    case TokenType::UnaryPlus:
      return "+";
    default:
      return "";
    }
  }

  void emitRPN(const Node& node, std::vector<Token>& rpn)
  {
    switch (node.kind)
    {
    case NodeKind::Number:
      rpn.push_back(Token{TokenType::Number, node.text, node.number,
                          node.position, 0});
      return;

    case NodeKind::Variable:
      rpn.push_back(Token{TokenType::Identifier, node.text, 0.0,
                          node.position, 0});
      return;

    case NodeKind::Unary:
      emitRPN(*node.children[0], rpn);
      rpn.push_back(Token{node.operation, operatorText(node.operation), 0.0,
                          node.position, 0});
      return;

    case NodeKind::Binary:
      emitRPN(*node.children[0], rpn);
      emitRPN(*node.children[1], rpn);
      rpn.push_back(Token{node.operation, operatorText(node.operation), 0.0,
                          node.position, 0});
      return;

    case NodeKind::Call:
      for (const auto& argument : node.children)
        emitRPN(*argument, rpn);
      rpn.push_back(Token{TokenType::Function, node.text, 0.0, node.position,
                          node.children.size()});
      return;

    case NodeKind::Assign:
      emitRPN(*node.children[0], rpn);
      rpn.push_back(Token{TokenType::Assign, node.text, 0.0, node.position, 0});
      return;
    }

    throw TranslatorError("Внутренняя ошибка: неизвестный вид узла",
                          node.position);
  }

  double popOperand(std::vector<double>& stack, const Token& token)
  {
    if (stack.empty())
    {
      throw TranslatorError("Некорректная ОПЗ: недостаточно операндов",
                            token.position);
    }
    const double value = stack.back();
    stack.pop_back();
    return value;
  }

  void ensureFinite(double value, std::size_t position)
  {
    if (std::isnan(value))
    {
      throw TranslatorError("Результат вычисления не является вещественным числом",
                            position);
    }
    if (!std::isfinite(value))
    {
      throw TranslatorError("Результат вычисления выходит за пределы "
                            "допустимых значений", position);
    }
  }

  double applyBinary(TokenType operation, double left, double right,
                     std::size_t position)
  {
    double result = 0.0;
    switch (operation)
    {
    case TokenType::Plus:
      result = left + right;
      break;
    case TokenType::Minus:
      result = left - right;
      break;
    case TokenType::Multiply:
      result = left * right;
      break;
    case TokenType::Divide:
      if (right == 0.0)
        throw TranslatorError("Деление на ноль", position);
      result = left / right;
      break;
    case TokenType::Power:
      result = std::pow(left, right);
      break;
    default:
      throw TranslatorError("Некорректная бинарная операция в ОПЗ", position);
    }
    ensureFinite(result, position);
    return result;
  }
}

TranslatorError::TranslatorError(const std::string& message,
                                 std::size_t position)
  : std::runtime_error(position == std::string::npos
                         ? message
                         : message + " (позиция " +
                             std::to_string(position + 1) + ")"),
    position_(position)
{
}

std::vector<Token> Translator::tokenize(const std::string& input) const
{
  std::vector<Token> tokens;
  std::size_t index = 0;

  while (index < input.size())
  {
    const unsigned char ch = static_cast<unsigned char>(input[index]);

    if (std::isspace(ch))
    {
      ++index;
      continue;
    }

    const std::size_t start = index;

    if (isAsciiDigit(ch) ||
        (ch == static_cast<unsigned char>('.') &&
         index + 1 < input.size() &&
         isAsciiDigit(static_cast<unsigned char>(input[index + 1]))))
    {
      while (index < input.size() &&
             isAsciiDigit(static_cast<unsigned char>(input[index])))
        ++index;

      if (index < input.size() && input[index] == '.')
      {
        ++index;
        while (index < input.size() &&
               isAsciiDigit(static_cast<unsigned char>(input[index])))
          ++index;
      }

      if (index < input.size() &&
          (input[index] == 'e' || input[index] == 'E'))
      {
        const std::size_t exponentPosition = index;
        ++index;
        if (index < input.size() &&
            (input[index] == '+' || input[index] == '-'))
          ++index;

        if (index >= input.size() ||
            !isAsciiDigit(static_cast<unsigned char>(input[index])))
        {
          throw TranslatorError("Некорректная запись числа: после экспоненты "
                                "ожидаются цифры", exponentPosition);
        }
        while (index < input.size() &&
               isAsciiDigit(static_cast<unsigned char>(input[index])))
          ++index;
      }

      const std::string text = input.substr(start, index - start);
      double value = 0.0;
      const char* const first = text.data();
      const char* const last = first + text.size();
      const auto conversion = std::from_chars(first, last, value,
                                               std::chars_format::general);

      if (conversion.ec == std::errc::result_out_of_range)
      {
        throw TranslatorError("Число выходит за пределы допустимого диапазона",
                              start);
      }
      if (conversion.ec != std::errc() || conversion.ptr != last ||
          !std::isfinite(value))
      {
        throw TranslatorError("Некорректная запись числа", start);
      }

      tokens.push_back(Token{TokenType::Number, text, value, start, 0});
      continue;
    }

    if (isIdentifierStart(ch))
    {
      while (index < input.size() &&
             isIdentifierPart(static_cast<unsigned char>(input[index])))
        ++index;
      tokens.push_back(Token{TokenType::Identifier,
                             input.substr(start, index - start), 0.0,
                             start, 0});
      continue;
    }

    TokenType type;
    switch (input[index])
    {
    case '+':
      type = TokenType::Plus;
      break;
    case '-':
      type = TokenType::Minus;
      break;
    case '*':
      type = TokenType::Multiply;
      break;
    case '/':
      type = TokenType::Divide;
      break;
    case '^':
      type = TokenType::Power;
      break;
    case '(':
      type = TokenType::LeftParen;
      break;
    case ')':
      type = TokenType::RightParen;
      break;
    case ',':
      type = TokenType::Comma;
      break;
    case '=':
      type = TokenType::Assign;
      break;
    default:
    {
      std::string message = "Недопустимый символ";
      if (ch >= 32 && ch <= 126)
        message += std::string(" '") + static_cast<char>(ch) + "'";
      throw TranslatorError(message, start);
    }
    }

    tokens.push_back(Token{type, std::string(1, input[index]), 0.0, start, 0});
    ++index;
  }

  tokens.push_back(Token{TokenType::End, "", 0.0, input.size(), 0});
  return tokens;
}

std::vector<Token> Translator::toRPN(const std::string& input) const
{
  return toRPN(tokenize(input));
}

std::vector<Token> Translator::toRPN(const std::vector<Token>& tokens) const
{
  Parser parser(tokens);
  const std::unique_ptr<Node> root = parser.parse();
  std::vector<Token> rpn;
  rpn.reserve(tokens.size());
  emitRPN(*root, rpn);
  return rpn;
}

double Translator::evaluate(const std::vector<Token>& rpn)
{
  std::vector<double> stack;
  stack.reserve(rpn.size());

  for (const Token& token : rpn)
  {
    switch (token.type)
    {
    case TokenType::Number:
      ensureFinite(token.number, token.position);
      stack.push_back(token.number);
      break;

    case TokenType::Identifier:
    {
      const auto variable = variables_.find(token.text);
      if (variable == variables_.end())
      {
        throw TranslatorError("Неизвестная переменная '" + token.text + "'",
                              token.position);
      }
      stack.push_back(variable->second);
      break;
    }

    case TokenType::Function:
    {
      const auto function = builtins().find(token.text);
      if (function == builtins().end())
      {
        throw TranslatorError("Неизвестная функция '" + token.text + "'",
                              token.position);
      }
      if (token.argumentCount != function->second.arity)
      {
        throw TranslatorError("Неверное число аргументов функции '" +
                              token.text + "'", token.position);
      }

      std::vector<double> arguments(token.argumentCount);
      for (std::size_t i = token.argumentCount; i > 0; --i)
        arguments[i - 1] = popOperand(stack, token);

      const double result = function->second.apply(arguments);
      ensureFinite(result, token.position);
      stack.push_back(result);
      break;
    }

    case TokenType::UnaryMinus:
    {
      const double value = popOperand(stack, token);
      stack.push_back(-value);
      break;
    }

    case TokenType::UnaryPlus:
    {
      const double value = popOperand(stack, token);
      stack.push_back(value);
      break;
    }

    case TokenType::Plus:
    case TokenType::Minus:
    case TokenType::Multiply:
    case TokenType::Divide:
    case TokenType::Power:
    {
      const double right = popOperand(stack, token);
      const double left = popOperand(stack, token);
      stack.push_back(applyBinary(token.type, left, right, token.position));
      break;
    }

    case TokenType::Assign:
    {
      if (isBuiltin(token.text))
      {
        throw TranslatorError("Имя '" + token.text +
                              "' зарезервировано для функции", token.position);
      }
      const double value = popOperand(stack, token);
      variables_[token.text] = value;
      stack.push_back(value);
      break;
    }

    default:
      throw TranslatorError("Некорректный токен " + describeToken(token) +
                            " в обратной польской записи", token.position);
    }
  }

  if (stack.empty())
    throw TranslatorError("Некорректная ОПЗ: стек пуст");
  if (stack.size() != 1)
    throw TranslatorError("Некорректная ОПЗ: лишние операнды");

  ensureFinite(stack.back(), rpn.back().position);
  return stack.back();
}

double Translator::calculate(const std::string& input)
{
  return evaluate(toRPN(tokenize(input)));
}

void Translator::clearVariables() noexcept
{
  variables_.clear();
}

bool Translator::isVariableDefined(const std::string& name) const noexcept
{
  return variables_.find(name) != variables_.end();
}

double Translator::getVariable(const std::string& name) const
{
  const auto variable = variables_.find(name);
  if (variable == variables_.end())
    throw TranslatorError("Неизвестная переменная '" + name + "'");
  return variable->second;
}
