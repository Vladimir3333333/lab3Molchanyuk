#ifndef LAB3_TEST_HELPERS_H
#define LAB3_TEST_HELPERS_H
#include <gtest.h>
#include "ttranslator.h"
#include <cstddef>
#include <exception>
#include <functional>
#include <string>
#include <vector>

namespace test_helpers
{
  constexpr double kPi = 3.141592653589793238462643383279502884;

  inline std::vector<std::string> rpnText(const std::vector<Token>& rpn)
  {
    std::vector<std::string> result;
    result.reserve(rpn.size());
    for (const Token& token : rpn)
      result.push_back(tokenToString(token));
    return result;
  }

  inline std::vector<std::string> rpnText(const Translator& translator,
                                          const std::string& input)
  {
    return rpnText(translator.toRPN(input));
  }

  inline void expectTranslatorError(
    const std::function<void()>& action,
    const std::string& messageFragment,
    std::size_t position = std::string::npos)
  {
    bool thrown = false;
    try
    {
      action();
    }
    catch (const TranslatorError& error)
    {
      thrown = true;
      EXPECT_NE(std::string(error.what()).find(messageFragment),
                std::string::npos)
        << "Фактическое сообщение: " << error.what();
      if (position != std::string::npos)
      {
        EXPECT_EQ(error.position(), position)
          << "Фактическое сообщение: " << error.what();
      }
    }
    catch (const std::exception& error)
    {
      thrown = true;
      ADD_FAILURE() << "Ожидался TranslatorError, получено std::exception: "
                    << error.what();
    }

    if (!thrown)
      ADD_FAILURE() << "Ожидалось исключение TranslatorError";
  }

  inline void expectCalculationError(
    Translator& translator,
    const std::string& input,
    const std::string& messageFragment,
    std::size_t position = std::string::npos)
  {
    expectTranslatorError([&translator, &input]() {
      static_cast<void>(translator.calculate(input));
    }, messageFragment, position);
  }

  inline void expectRPNError(
    const Translator& translator,
    const std::string& input,
    const std::string& messageFragment,
    std::size_t position = std::string::npos)
  {
    expectTranslatorError([&translator, &input]() {
      static_cast<void>(translator.toRPN(input));
    }, messageFragment, position);
  }
}

#endif 
