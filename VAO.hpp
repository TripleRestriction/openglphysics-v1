#ifndef VAO_CLASS_HPP
#define VAO_CLASS_HPP
#include "VBO.hpp"
#include "external/glad/include/glad/glad.h"
class VAO
{
public:
  GLuint ID;
  VAO();
  void LinkAttrib(VBO &vbo, GLuint layout, GLuint numComponents, GLenum type,
                  GLsizeiptr stride, void *offset);
  void Bind();
  void Unbind();
  void Delete();
};
#endif
