#include "CommandLine.h"
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <stdexcept>

namespace cg::cmd
{ // begin namespace cg::cmd

void
error(const char* fmt, ...)
{
  constexpr auto maxLen = 1024;
  constexpr auto msgFmt = "Error: %s\n";
  char tmp[maxLen];
  char msg[maxLen];
  va_list args;

  va_start(args, fmt);
  vsnprintf(tmp, maxLen, fmt, args);
  snprintf(msg, maxLen + sizeof(msgFmt), msgFmt, tmp);
  va_end(args);
  throw std::runtime_error{msg};
}


//////////////////////////////////////////////////////////
//
// Option implementation
// ======
template <>
int
Option::value<int>() const
{
  try
  {
    return std::stoi(_value);
  }
  catch (const std::invalid_argument&)
  {
    invalidValue("Integer expected");
    return 0;
  }
}

template <>
double
Option::value<double>() const
{
  try
  {
    return std::stod(_value);
  }
  catch (const std::invalid_argument&)
  {
    invalidValue("Real number expected");
    return 0;
  }
}

template <>
bool
Option::value<bool>() const
{
  if (_value == "true")
    return true;
  else if (_value != "false")
    invalidValue("'true' or 'false' expected");
  return false;
}


//////////////////////////////////////////////////////////
//
// Tokenizer implementation
// =========
Option*
Tokenizer::nextOption()
{
  if (_current == _argc)
    return nullptr;

  auto arg = _argv[_current];

  if (*arg != '-')
    return nullptr;

  auto useName = false;

  if (*++arg == '-')
    ++arg, useName = true;
  if (!*arg)
    error("Option is missing");
  ++_current;

  auto token = arg;
  const char* value{};

  do
    if (*arg == '=')
    {
      *arg = 0;
      value = ++arg;
      break;
    }
  while (*++arg);
  for (int i = 0; i < _optc; ++i)
  {
    auto o = _optv + i;

    if (strcmp(token, useName ? o->name : o->shortcut) != 0)
      continue;

    if (o->isRequiredValue)
    {
      if (!value && (_current == _argc || *(value = _argv[_current++]) == '-'))
        error("Expected value for option '%s'", token);
      o->_value = value;
    }
    else if (value != 0)
      error("Unexpected value for option '%s'", token);
    return o;
  }
  error("Option '%s' is unknown", token);
  return nullptr;
}

} // end namespace CommandLine
