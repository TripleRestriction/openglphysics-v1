#ifndef CAMERA_CLASS_HPP
#define CAMERA_CLASS_HPP
#include "ObjectHandler.hpp"
#define GLM_ENABLE_EXPERIMENTAL
#include "ShaderClass.hpp"
#include "external/glad/include/glad/glad.h"
#include "external/glm/ext/vector_float3.hpp"
#include "external/glm/gtx/rotate_vector.hpp"
#include "external/glm/gtx/vector_angle.hpp"
#include <GLFW/glfw3.h>
class Camera
{
public:
  glm::vec3 Position;
  glm::vec3 Orientation = glm::vec3(0.0f, 0.0f, -1.0f);
  glm::vec3 Up = glm::vec3(0.0f, 1.0f, 0.0f);
  glm::mat4 View;
  glm::mat4 Projection;
  int width;
  int height;
  float speed = 0.1f;
  float senstivity = 30.0f;

  Camera(int w, int h, glm::vec3 position);
  void Matrix(float FOVdeg, float nearPlane, float farPlane, Shader &shader,
              const char *uniform);
  void Inputs(GLFWwindow *window);
  glm::vec3 GetMouseRay(GLFWwindow *window);
  void MoveBox(ObjectHandler &world, GLFWwindow *window);
};
#endif
