#ifndef TEXTURE_CLASS_HPP
#define TEXTURE_CLASS_HPP
#include "external/glad/include/glad/glad.h"
class Texture
{
public:
  GLuint ID;
  int widthImg, heightImg, numColch;
  Texture(const char *filepath);
  void Bind();
  void Unbind();
  void Delete();
};
#endif
