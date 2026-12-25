#ifndef OBJECT3D_CLASS_HPP
#define OBJECT3D_CLASS_HPP
#include "EBO.hpp"
#include "ShaderClass.hpp"
#include "VAO.hpp"
#include "VBO.hpp"
#include "external/glad/include/glad/glad.h"
#include "external/glm/ext/matrix_float3x3.hpp"
#include "external/glm/ext/matrix_float4x4.hpp"
#include "external/glm/ext/vector_float3.hpp"
#include "external/glm/fwd.hpp"
#include "external/glm/gtc/quaternion.hpp" // IWYU pragma: keep
enum OBJECT_TYPE { BOX, SPHERE };
class Object3D
{
  VAO &vao;
  VBO &vbo;
  EBO &ebo;

  glm::vec3 Scale;

  glm::mat3 Inertia;
  glm::mat3 InverseInertia;

public:
  int ID;
  OBJECT_TYPE Type;
  glm::mat4 ModelMatrix;
  glm::mat3 Orientation_Matrix;
  glm::mat3 Orientation_Matrix_Transpose;
  glm::quat Orientation;
  glm::vec3 Position;
  glm::vec3 LinearVelocity = glm::vec3(0.0f);
  glm::vec3 AngularVelocity = glm::vec3(0.0f);
  float mass = 10;
  float Friction = 0.5;
  float Elasticity = 0.7;
  float inverseMass = 1 / mass;
  Object3D(OBJECT_TYPE type, glm::vec3 scale, glm::vec3 position, VAO &v,
           EBO &e, VBO &vb, int ID, float imass);
  glm::vec3 GlobalToLocal(const glm::vec3 &globalCoord);
  glm::vec3 LocalToGlobal(const glm::vec3 &localCoord);
  glm::mat3 GetInverseInertiaTensorLocal();
  glm::mat3 GetInverseInertiaTensorGlobal();
  glm::quat GetOrientation();
  void SetOrientation(const glm::quat &orientation);
  glm::vec3 GetScale() const;
  void SetScale(const glm::vec3 &scale);
  void SetScale();
  void ApplyGravity(float dt);
  void ApplyLinearImpulse(const glm::vec3 &impulse);
  void ApplyAngularImpulse(const glm::vec3 &impulse);
  void ApplyImpulse(const glm::vec3 &impulsePoint, const glm::vec3 &impulse);
  void Draw(Shader &shader);
  void Integrate(float dt);
};
#endif
