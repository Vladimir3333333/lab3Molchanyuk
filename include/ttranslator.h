#ifndef LAB3_TTRANSLATOR_H
#define LAB3_TTRANSLATOR_H
#include "ttoken.h"
#include <cstddef>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

//Ошибка лекс анализа/синтаксиса/вычисления.
class TranslatorError : public std::runtime_error
{
public:
  explicit TranslatorError(const std::string& message,
                           std::size_t position = std::string::npos);

  std::size_t position() const noexcept { return position_; }

private:
  std::size_t position_;
};

//Транслятор арифметических выражений (tokenize->toRPN->evaluate). calculate выполняет все три этапа
class Translator
{
public:
  //Лексический анализ,возвращает токены и завершающий токен End.
  std::vector<Token> tokenize(const std::string& input) const;

  //Синтакс анализ и построение ОПЗ
  std::vector<Token> toRPN(const std::string& input) const;
  std::vector<Token> toRPN(const std::vector<Token>& tokens) const;

  double evaluate(const std::vector<Token>& rpn);

  double calculate(const std::string& input);

  void clearVariables() noexcept;
  bool isVariableDefined(const std::string& name) const noexcept;
  double getVariable(const std::string& name) const;

private:
  std::map<std::string, double> variables_;
};

#endif
