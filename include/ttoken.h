#ifndef LAB3_TTOKEN_H
#define LAB3_TTOKEN_H
#include <cstddef>
#include <string>

//Тут определяется тип токена, лексер создает только number, identifier и знаки. остальное при построении ОПЗ
enum class TokenType
{
  Number,       //12, 4.5
  Identifier,   //имя переменной
  Function,     //вызов функции в ОПЗ
  Plus,
  Minus,
  Multiply,
  Divide,
  Power,        //^
  UnaryMinus,
  UnaryPlus,
  LeftParen,
  RightParen,
  Comma,
  Assign,       //присваивание в ОПЗ
  End           //конец входа первой строки
};

//Один токен на все этапы
struct Token
{
  TokenType type = TokenType::End;
  std::string text;             //исх написание токена/имя переменной
  double number = 0.0;         
  std::size_t position = 0;     
  std::size_t argumentCount = 0; //число арг для TokenType::Function
};

const char* tokenTypeName(TokenType type) noexcept;

//компактная запись токена

std::string tokenToString(const Token& token);

#endif
