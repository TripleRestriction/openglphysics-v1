#ifndef SHADER_CLASS_HPP
#define SHADER_CLASS_HPP
#include "external/glad/include/glad/glad.h"
#include <cerrno>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

std::string get_file_contents(const char *filename);
class Shader
{
public:
  GLuint ID;
  std::string vertexShaderSource;
  std::string fragmentShaderSource;
  Shader(const char *vertexFile, const char *fragmentFile);
  void Activate();
  void Delete();
};

#endif
