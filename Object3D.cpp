#include "Object3D.hpp"
#include "Sphere.hpp"
#include "external/glm/ext/matrix_transform.hpp"
#include "external/glm/ext/vector_float3.hpp"
#include "external/glm/fwd.hpp"
#include "external/glm/geometric.hpp"
#include "external/glm/gtc/quaternion.hpp"
#include "external/glm/gtc/type_ptr.hpp"
#include "external/glm/matrix.hpp"
#define GLM_ENABLE_EXPERIMENTAL
#include "external/glm/gtx/matrix_operation.hpp"
Object3D::Object3D(OBJECT_TYPE type, glm::vec3 scale, glm::vec3 position,
                   VAO &v, EBO &e, VBO &vb, int ID, float imass)
    : Type(type), Scale(scale), Position(position), vao(v), ebo(e), vbo(vb),
      ID(ID)
{
  inverseMass = imass;
  mass = (imass != 0.0f) ? 1.0f / imass : 0.0f;

  SetScale(scale);
  SetOrientation(glm::quat(1.0f, 0.0f, 0.0f, 0.0f));

  ModelMatrix = glm::translate(glm::mat4(1.0f), position);
  ModelMatrix = glm::scale(ModelMatrix, scale);
}

void Object3D::Draw(Shader &shader)
{
  vao.Bind();
  vbo.Bind();
  ebo.Bind();

  glm::mat4 model = glm::mat4(1.0f);

  model = glm::translate(model, Position);
  model *= glm::mat4(Orientation_Matrix);
  model = glm::scale(model, Scale);

  ModelMatrix = model;

  glUniformMatrix4fv(glGetUniformLocation(shader.ID, "model"), 1, GL_FALSE,
                     glm::value_ptr(ModelMatrix));
  if (Type == OBJECT_TYPE::BOX)
    glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0);
  else if (Type == OBJECT_TYPE::SPHERE)
    glDrawElements(GL_TRIANGLES,
                   sizeof(sphereIndexData) / sizeof(sphereIndexData[0]),
                   GL_UNSIGNED_INT, 0);
}

glm::vec3 Object3D::GlobalToLocal(const glm::vec3 &globalCoord)
{
  glm::vec3 tmp = globalCoord - Position;
  glm::vec3 bodySpace = Orientation_Matrix_Transpose * tmp;
  return bodySpace / Scale;
}

glm::vec3 Object3D::LocalToGlobal(const glm::vec3 &localCoord)
{
  // Position here is our Global COM
  // todo: compute a general center of mass
  glm::vec3 worldSpace = Position + Orientation_Matrix * (localCoord * Scale);
  return worldSpace;
}

void Object3D::ApplyGravity(float dt)
{
  // if (inverseMass < 0.0f)
  //   return;

  // if (Position.y < -5.0f) {
  //   float impulseJ = -(1 + Elasticity) *
  //                    glm::dot(LinearVelocity, glm::vec3(0.0f, 1.0f, 0.0f)) /
  //                    inverseMass;
  //   glm::vec3 vectorImpulseJ = glm::vec3(0.0f, 1.0f, 0.0f) * impulseJ;
  //   this->ApplyLinearImpulse(vectorImpulseJ);
  // }
  // dv = g * dt
  glm::vec3 impulseGravity = glm::vec3(0.0f, -10.0f, 0.0f) * dt * mass;
  ApplyLinearImpulse(impulseGravity);
}

// void Object3D::Integrate(float dt)
// {
//   // ds = v * dt
//   Position += LinearVelocity * dt;
// }

void Object3D::Integrate(float dt)
{
  if (inverseMass <= 0.0f)
    return;

  Position += LinearVelocity * dt;

  glm::mat3 inertiaTensor = Orientation_Matrix * Inertia *
                            Orientation_Matrix_Transpose;
  glm::mat3 invInertiaTensor = Orientation_Matrix * InverseInertia *
                               Orientation_Matrix_Transpose;

  glm::vec3 alpha = invInertiaTensor *
                    glm::cross(AngularVelocity,
                               inertiaTensor * AngularVelocity);
  AngularVelocity -= alpha * dt;

  glm::vec3 dAngle = AngularVelocity * dt;
  float angle = glm::length(dAngle);
  // AngularVelocity *= 0.98f;
  if (angle > 0.00001f) {
    glm::quat dq = glm::angleAxis(angle, dAngle / angle);
    SetOrientation(glm::normalize(dq * Orientation));
  }
}

void Object3D::ApplyLinearImpulse(const glm::vec3 &impulse)
{
  if (inverseMass <= 0.0f)
    return;
  LinearVelocity += impulse * inverseMass;
}

glm::mat3 Object3D::GetInverseInertiaTensorLocal()
{
  return InverseInertia * inverseMass;
}

glm::mat3 Object3D::GetInverseInertiaTensorGlobal()
{
  return Orientation_Matrix * (InverseInertia * inverseMass) *
         Orientation_Matrix_Transpose;
}

glm::quat Object3D::GetOrientation()
{
  return Orientation;
}

void Object3D::SetOrientation(const glm::quat &orientation)
{
  Orientation = orientation;
  Orientation_Matrix = glm::mat3_cast(Orientation);
  Orientation_Matrix_Transpose = glm::transpose(Orientation_Matrix);
}

glm::vec3 Object3D::GetScale() const
{
  return Scale;
}

void Object3D::SetScale(const glm::vec3 &scale)
{
  Scale = scale;
  if (Type == OBJECT_TYPE::SPHERE) {
    float radius = Scale.x / 2;
    float inertia = 2.0f / 5.0f * radius * radius;
    Inertia = glm::diagonal3x3(glm::vec3(inertia));
    InverseInertia = glm::inverse(Inertia);
  } else if (Type == OBJECT_TYPE::BOX) {
    float a = Scale.x;
    float b = Scale.y;
    float c = Scale.z;

    glm::vec3 inertia_vector = glm::vec3(b * b + c * c, a * a + c * c,
                                         a * a + b * b) *
                               1.0f / 12.0f;
    Inertia = glm::diagonal3x3(inertia_vector);
    InverseInertia = glm::inverse(Inertia);
  }
}

void Object3D::ApplyAngularImpulse(const glm::vec3 &impulse)
{
  if (inverseMass <= 0.0f) {
    return;
  }

  AngularVelocity += GetInverseInertiaTensorGlobal() * impulse;
  const float maxAngularSpeed = 40.0f;

  if (glm::dot(AngularVelocity, AngularVelocity) >
      maxAngularSpeed * maxAngularSpeed) {
    AngularVelocity = glm::normalize(AngularVelocity);
    AngularVelocity *= maxAngularSpeed;
  }
}

void Object3D::ApplyImpulse(const glm::vec3 &impulsePoint,
                            const glm::vec3 &impulse)
{
  if (inverseMass <= 0.0f) {
    return;
  }
  ApplyLinearImpulse(impulse);
  glm::vec3 r = impulsePoint - Position;
  glm::vec3 dL = glm::cross(r, impulse);
  ApplyAngularImpulse(dL);
}
