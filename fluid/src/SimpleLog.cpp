#include "SimpleLog.h"
#include <cstdarg>


namespace cg
{ // begin namespace cg


/////////////////////////////////////////////////////////////////////
//
// SimpleLog implementation
// =========
bool
SimpleLog::openFile(const char* filename)
{
  if (filename == nullptr)
    _file = stdout;
  else if (!(_file = fopen(filename, "a")))
    return false;
  return _open = true;
}

void
SimpleLog::printf(const char* format, ...)
{
  if (_open)
  {
    va_list args;

    va_start(args, format);
    std::vfprintf(_file, format, args);
    va_end(args);
  }
}

} // end namespace cg
