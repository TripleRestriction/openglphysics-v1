#include "textures.hpp"
#include "external/stb_image.h"

Texture::Texture(const char *filepath)
{
  stbi_set_flip_vertically_on_load(true);
  glGenTextures(1, &ID);
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, ID);
  glTextureParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glTextureParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  glTextureParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
  glTextureParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
  unsigned char *bytes = stbi_load(filepath, &widthImg, &heightImg, &numColch,
                                   0);
  GLenum format = GL_RGBA;
  if (numColch == 1) {
    format = GL_RED;
  } else if (numColch == 3) {
    format = GL_RGB;
  }
  glTexImage2D(GL_TEXTURE_2D, 0, format, widthImg, heightImg, 0, format,
               GL_UNSIGNED_BYTE, bytes);
  glGenerateMipmap(GL_TEXTURE_2D);
  stbi_image_free(bytes);
  glBindTexture(GL_TEXTURE_2D, 0);
}

void Texture::Bind()
{
  glBindTexture(GL_TEXTURE_2D, ID);
}

void Texture::Unbind()
{
  glBindTexture(GL_TEXTURE_2D, 0);
}

void Texture::Delete()
{
  glDeleteTextures(1, &ID);
}
