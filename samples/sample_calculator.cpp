#include "ttranslator.h"
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace
{
#ifdef _WIN32
  class ConsoleUtf8Guard
  {
  public:
    ConsoleUtf8Guard()
      : oldOutput_(GetConsoleOutputCP()), oldInput_(GetConsoleCP())
    {
      SetConsoleOutputCP(CP_UTF8);
      SetConsoleCP(CP_UTF8);
    }

    ~ConsoleUtf8Guard()
    {
      if (oldOutput_ != 0)
        SetConsoleOutputCP(oldOutput_);
      if (oldInput_ != 0)
        SetConsoleCP(oldInput_);
    }

    ConsoleUtf8Guard(const ConsoleUtf8Guard&) = delete;
    ConsoleUtf8Guard& operator=(const ConsoleUtf8Guard&) = delete;

  private:
    UINT oldOutput_;
    UINT oldInput_;
  };
#endif

  void printHelp()
  {
    std::cout
      << "Введите арифметическое выражение \n"
      << "Доступны: + - * / ^, скобки, унарные + и -, переменные,\n"
      << "а также функции sin cos tan asin acos atan sinh cosh tanh\n"
      << "sqrt cbrt abs fabs exp log log10 log2 floor ceil round pow atan2.\n"
      << "Команды: :rpn <выражение>, :clear, :help, :quit.\n";
  }

  void printRPN(const std::vector<Token>& rpn)
  {
    for (std::size_t i = 0; i < rpn.size(); ++i)
    {
      if (i != 0)
        std::cout << ' ';
      std::cout << tokenToString(rpn[i]);
    }
    std::cout << '\n';
  }
}

int main()
{
#ifdef _WIN32
  ConsoleUtf8Guard consoleGuard;
#endif

  Translator translator;
  std::cout << "Калькулятор арифметических выражений\n";

  std::string line;
  while (true)
  {
    std::cout << "> " << std::flush;
    if (!std::getline(std::cin, line))
    {
      std::cout << '\n';
      break;
    }

    if (line == ":quit" || line == ":exit")
      break;
    if (line == ":clear")
    {
      translator.clearVariables();
      std::cout << "Переменные очищены.\n";
      continue;
    }
    if (line == ":help")
    {
      printHelp();
      continue;
    }
    if (line.rfind(":rpn", 0) == 0)
    {
      const std::string expression =
        line.size() > 4 ? line.substr(4) : std::string();
      try
      {
        printRPN(translator.toRPN(expression));
      }
      catch (const TranslatorError& error)
      {
        std::cout << "Ошибка: " << error.what() << '\n';
      }
      continue;
    }

    try
    {
      const std::vector<Token> rpn = translator.toRPN(line);
      const double result = translator.evaluate(rpn);
      std::cout << "= " << std::setprecision(12) << result << '\n';
    }
    catch (const TranslatorError& error)
    {
      std::cout << "Ошибка: " << error.what() << '\n';
    }
  }

  return 0;
}
