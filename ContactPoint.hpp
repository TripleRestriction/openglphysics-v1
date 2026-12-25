#pragma once
#include "Object3D.hpp"
#include "external/glm/ext/vector_float3.hpp"
struct Contact {
  glm::vec3 ptOnA_World;
  glm::vec3 ptOnB_World;
  glm::vec3 ptOnA_Local;
  glm::vec3 ptOnB_Local;
  float accumulatedImpulse = 0.0f;
  glm::vec3 normal;
  float separationDistance;
  Object3D *bodyA = nullptr;
  Object3D *bodyB = nullptr;
};
