#ifndef VBO_CLASS_HPP
#define VBO_CLASS_HPP
#include "external/glad/include/glad/glad.h"

class VBO
{
public:
  GLuint ID;
  VBO(const GLfloat *vertices, GLsizeiptr size);
  void Bind();
  void Unbind();
  void Delete();
};
#endif
