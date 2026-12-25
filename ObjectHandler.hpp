#ifndef OBJECT_HANDLER_CLASS_HPP
#define OBJECT_HANDLER_CLASS_HPP
#include "Object3D.hpp"
#include "ShaderClass.hpp"
#include <vector>
class ObjectHandler
{
  int TotalObjects = -1;

public:
  std::vector<Object3D> Objects;
  ObjectHandler();
  void SpawnObject(OBJECT_TYPE type, glm::vec3 scale, glm::vec3 position,
                   VAO &v, EBO &e, VBO &vb, float imass);
  void DrawAll(Shader &shader, float dt);
};
#endif
