#ifndef __SimpleLog_h
#define __SimpleLog_h

#include "core/Exception.h"
#include <cstdio>

namespace cg
{ // begin namespace cg


/////////////////////////////////////////////////////////////////////
//
// SimpleLog: (very) simple log class
// =========
class SimpleLog
{
public:

  SimpleLog() = default;

  SimpleLog(const char* filename)
  {
    openFile(filename);
  }

  ~SimpleLog()
  {
    close();
  }

  void printf(const char* format, ...);

  bool open(const char* filename = nullptr)
  {
    close();
    return openFile(filename);
  }

  auto isOpen() const
  {
    return _open;
  }

  void close()
  {
    if (_open)
    {
      if (_file != stdout)
        std::fclose(_file);
      _open = false;
    }
  }

private:
  std::FILE* _file{stdout};
  bool _open{true};

  bool openFile(const char*);

}; // SimpleLog

} // end namespace cg

#endif // __SimpleLog_h
