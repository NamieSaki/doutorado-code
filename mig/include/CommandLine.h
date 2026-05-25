#ifndef __CommandLine_h
#define __CommandLine_h

#include "core/Globals.h"
#include <string>

namespace cg::cmd
{ // begin namespace cg::cmd

void error(const char*, ...);


//////////////////////////////////////////////////////////
//
// Option: option class
// ======
class Option
{
public:
  const int id;
  const char* name;
  const char* shortcut;
  const bool isRequiredValue;

  // Constructor
  Option(const int i, const char* n, const char* s, bool r):
    id{i},
    name{n},
    shortcut{s},
    isRequiredValue{r}
  {
    // do nothing
  }

  template <typename T> T value() const
  {
    invalidValue("Invalid value");
  }

private:
  std::string _value;

  void invalidValue(const char* msg) const
  {
    error("'%s': %s", _value.c_str(), msg);
  }

  friend class Tokenizer;

}; // Option


//////////////////////////////////////////////////////////
//
// Tokenizer: tokenizer class
// =========
class Tokenizer
{
public:
  Tokenizer(int argc, char** argv, int optc, Option* optv):
    _argc{argc},
    _argv{argv},
    _optc{optc},
    _optv{optv},
    _current{0}
  {
    // do nothing
  }

  bool hasNext() const
  {
    return _current < _argc;
  }

  const char* next()
  {
    return _argv[_current++];
  }

  Option* nextOption();

private:
  int _argc;
  char** _argv;
  int _current;
  int _optc;
  Option* _optv;

}; // Tokenizer

} // end namespace cg::cmd

#endif // __CommandLine_h
