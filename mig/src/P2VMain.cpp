//[]---------------------------------------------------------------[]
//|                                                                 |
//| Copyright (C) 2022 Paulo Pagliosa.                              |
//|                                                                 |
//| This software is provided 'as-is', without any express or       |
//| implied warranty. In no event will the authors be held liable   |
//| for any damages arising from the use of this software.          |
//|                                                                 |
//| Permission is granted to anyone to use this software for any    |
//| purpose, including commercial applications, and to alter it and |
//| redistribute it freely, subject to the following restrictions:  |
//|                                                                 |
//| 1. The origin of this software must not be misrepresented; you  |
//| must not claim that you wrote the original software. If you use |
//| this software in a product, an acknowledgment in the product    |
//| documentation would be appreciated but is not required.         |
//|                                                                 |
//| 2. Altered source versions must be plainly marked as such, and  |
//| must not be misrepresented as being the original software.      |
//|                                                                 |
//| 3. This notice may not be removed or altered from any source    |
//| distribution.                                                   |
//|                                                                 |
//[]---------------------------------------------------------------[]
//
// OVERVIEW: P2VMain.cpp
// ========
// Main function for P2V.
//
// Author: Paulo Pagliosa
// Last revision: 15/10/2022

#include "graphics/Application.h"
#include "P2VWindow.h"

inline void
usage()
{
  printf("\nUsage: p2v [options] <scene_file> <csv_file>\n\n");
}

int
main(int argc, char** argv)
{
  puts("MIG Pixel to Vertex Converter Version 1.0\n"
    "Copyright (c) Paulo Pagliosa (ppagliosa@gmail.com)\n");
  if (argc == 3)
    return cg::Application{new cg::mig::P2VWindow{1280, 720}}.run(argc, argv);
  usage();
  return EXIT_FAILURE;
}
