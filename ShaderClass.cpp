#include "ShaderClass.hpp"
#include <cerrno>
#include <fstream>
#include <iostream>

std::string get_file_contents(const char *filename)
{
  std::ifstream in(filename, std::ios::binary);
  if (in) {
    std::string contents;
    in.seekg(0, std::ios::end);
    contents.resize(in.tellg());
    in.seekg(0, std::ios::beg);
    in.read(&contents[0], contents.size());
    in.close();
    return contents;
  }
  throw(errno);
}

Shader::Shader(const char *vertexFile, const char *fragmentFile)
{
  vertexShaderSource = get_file_contents(vertexFile);
  fragmentShaderSource = get_file_contents(fragmentFile);
  const char *vss = vertexShaderSource.c_str();
  const char *fss = fragmentShaderSource.c_str();

  GLuint vertexShader = glCreateShader(GL_VERTEX_SHADER);
  glShaderSource(vertexShader, 1, &vss, NULL);
  glCompileShader(vertexShader);
  GLuint fragShader = glCreateShader(GL_FRAGMENT_SHADER);
  glShaderSource(fragShader, 1, &fss, NULL);
  glCompileShader(fragShader);

  ID = glCreateProgram();
  glAttachShader(ID, vertexShader);
  glAttachShader(ID, fragShader);
  glLinkProgram(ID);
  glDeleteShader(vertexShader);
  glDeleteShader(fragShader);
}

void Shader::Activate()
{
  glUseProgram(ID);
}

void Shader::Delete()
{
  glDeleteProgram(ID);
}
