#include "ObjectHandler.hpp"
#include "ContactPoint.hpp"
#include "Object3D.hpp"
#include "external/glm/common.hpp"
#include "external/glm/ext/matrix_float3x3.hpp"
#include "external/glm/ext/vector_float3.hpp"
#include "external/glm/geometric.hpp"
#include <algorithm>
#include <array>
#include <cfloat>
#include <vector>
ObjectHandler::ObjectHandler()
{
}

void ObjectHandler::SpawnObject(OBJECT_TYPE type, glm::vec3 scale,
                                glm::vec3 position, VAO &v, EBO &e, VBO &vb,
                                float iMass)
{
  TotalObjects++;
  Objects.push_back(
      Object3D(type, scale, position, v, e, vb, TotalObjects, iMass));
}

// SAT!!
bool BoxesIntersect(Object3D &A, Object3D &B, float dt,
                    std::vector<Contact> &contacts)
{
  Contact contact;
  glm::vec3 T = B.Position - A.Position;
  glm::vec3 e = A.GetScale() / 2.0f;
  glm::vec3 f = B.GetScale() / 2.0f;
  contact.bodyA = &A;
  contact.bodyB = &B;
  float minOverlap = FLT_MAX;
  int whoseAxis = -1;
  glm::vec3 bestAxis(0.0f);
  size_t bestI;
  size_t bestJ;

  // checking A's local axes
  for (size_t i = 0; i < 3; i++) {
    glm::vec3 L = A.Orientation_Matrix[i];
    float d = std::abs(glm::dot(T, L));
    float rA = e.x * std::abs(glm::dot(A.Orientation_Matrix[0], L)) +
               e.y * std::abs(glm::dot(A.Orientation_Matrix[1], L)) +
               e.z * std::abs(glm::dot(A.Orientation_Matrix[2], L));
    float rB = f.x * std::abs(glm::dot(B.Orientation_Matrix[0], L)) +
               f.y * std::abs(glm::dot(B.Orientation_Matrix[1], L)) +
               f.z * std::abs(glm::dot(B.Orientation_Matrix[2], L));
    if (d > (rA + rB)) {
      return false;
    }
    float overlap = rA + rB - d;
    if (overlap < minOverlap) {
      minOverlap = overlap;
      bestAxis = L;
      whoseAxis = 0;
    }
  }

  // checking B's local axes
  for (size_t i = 0; i < 3; i++) {
    glm::vec3 L = B.Orientation_Matrix[i];
    float d = std::abs(glm::dot(T, L));
    float rA = e.x * std::abs(glm::dot(A.Orientation_Matrix[0], L)) +
               e.y * std::abs(glm::dot(A.Orientation_Matrix[1], L)) +
               e.z * std::abs(glm::dot(A.Orientation_Matrix[2], L));
    float rB = f.x * std::abs(glm::dot(B.Orientation_Matrix[0], L)) +
               f.y * std::abs(glm::dot(B.Orientation_Matrix[1], L)) +
               f.z * std::abs(glm::dot(B.Orientation_Matrix[2], L));
    if (d > (rA + rB)) {
      return false;
    }
    float overlap = rA + rB - d;
    if (overlap < minOverlap) {
      minOverlap = overlap;
      bestAxis = L;
      whoseAxis = 1;
    }
  }

  // checking Ai cross Bj axes
  for (size_t i = 0; i < 3; i++) {
    for (size_t j = 0; j < 3; j++) {
      glm::vec3 Ai = A.Orientation_Matrix[i];
      glm::vec3 Bj = B.Orientation_Matrix[j];
      glm::vec3 L = glm::cross(Ai, Bj);
      if (glm::dot(L, L) < 1e-6f)
        continue;
      L = glm::normalize(L);
      float d = std::abs(glm::dot(T, L));
      float rA = e.x * std::abs(glm::dot(A.Orientation_Matrix[0], L)) +
                 e.y * std::abs(glm::dot(A.Orientation_Matrix[1], L)) +
                 e.z * std::abs(glm::dot(A.Orientation_Matrix[2], L));
      float rB = f.x * std::abs(glm::dot(B.Orientation_Matrix[0], L)) +
                 f.y * std::abs(glm::dot(B.Orientation_Matrix[1], L)) +
                 f.z * std::abs(glm::dot(B.Orientation_Matrix[2], L));
      if (d > (rA + rB)) {
        return false;
      }
      float overlap = rA + rB - d;
      if (overlap < minOverlap * 0.95f) {
        minOverlap = overlap;
        bestAxis = L;
        bestI = i;
        bestJ = j;
        whoseAxis = 2;
      }
    }
  }
  contact.separationDistance = minOverlap;

  if (glm::dot(bestAxis, T) < 0.0f)
    bestAxis = -bestAxis;

  contact.normal = -bestAxis;

  if (minOverlap < 0.0f) {
    return false;
  }

  auto constructCorners = [](glm::vec3 pos, glm::mat3 &orien, glm::vec3 e) {
    std::array<glm::vec3, 8> corners;

    for (int i = 0; i < 8; ++i) {
      float sx = (i & 1) ? 1.0f : -1.0f;
      float sy = (i & 2) ? 1.0f : -1.0f;
      float sz = (i & 4) ? 1.0f : -1.0f;
      glm::vec3 ax = orien[0];
      glm::vec3 ay = orien[1];
      glm::vec3 az = orien[2];

      corners.at(i) = pos + sx * (e.x * ax) + sy * (e.y * ay) + sz * (e.z * az);
    }

    return corners;
  };

  if (whoseAxis == 0 || whoseAxis == 1) {
    std::array<glm::vec3, 8> cornersA = constructCorners(
        A.Position, A.Orientation_Matrix, e);
    std::array<glm::vec3, 8> cornersB = constructCorners(
        B.Position, B.Orientation_Matrix, f);
    std::array<glm::vec3, 16> cornersInside = {};
    size_t totalCornersInside = 0;
    // check A's corners
    for (glm::vec3 v : cornersA) {
      bool inside = true;
      for (size_t i = 0; i < 3; i++) {
        float val = glm::dot(v - B.Position, B.Orientation_Matrix[i]);
        if (std::abs(val) > f[i] + 1e-4f)
          inside = false;
      }
      if (inside) {
        cornersInside.at(totalCornersInside) = v;
        totalCornersInside++;
      }
    }
    // check B's corners
    for (glm::vec3 v : cornersB) {
      bool inside = true;
      for (size_t i = 0; i < 3; i++) {
        float val = glm::dot(v - A.Position, A.Orientation_Matrix[i]);
        if (std::abs(val) > e[i] + 1e-4f)
          inside = false;
      }
      if (inside) {
        cornersInside.at(totalCornersInside) = v;
        totalCornersInside++;
      }
    }
    // compute average point
    if (totalCornersInside > 0) {
      // glm::vec3 avg(0.0f);
      for (size_t i = 0; i < totalCornersInside; i++) {
        Contact c = contact;
        // avg += cornersInside.at(i);
        glm::vec3 p = cornersInside.at(i);
        c.ptOnA_World = p + bestAxis * (minOverlap * 0.5f);
        c.ptOnB_World = p - bestAxis * (minOverlap * 0.5f);
        contacts.push_back(c);
      }
      // avg /= static_cast<float>(totalCornersInside);
      // contact.ptOnA_World = avg;
      // contact.ptOnB_World = avg;
      return true;

    } else {
      // if A won
      if (whoseAxis == 0) {
        float lowest = FLT_MAX;
        glm::vec3 bestCorner;
        for (glm::vec3 v : cornersB) {
          float val = glm::dot(v, bestAxis);
          if (val < lowest) {
            lowest = val;
            bestCorner = v;
          }
        }
        contact.ptOnA_World = bestCorner;
        contact.ptOnB_World = bestCorner;
      } else if (whoseAxis == 1) {
        // if B won
        float lowest = -FLT_MAX;
        glm::vec3 bestCorner;
        for (glm::vec3 v : cornersA) {
          float val = glm::dot(v, bestAxis);
          if (val > lowest) {
            lowest = val;
            bestCorner = v;
          }
        }
        contact.ptOnA_World = bestCorner;
        contact.ptOnB_World = bestCorner;
      } else {
        std::cout << "is this supposed to happen? @ObjectHandler.cpp"
                  << std::endl;
      }
    }
  }

  else if (whoseAxis == 2) {
    glm::vec3 pA = A.Position;
    glm::vec3 pB = B.Position;
    for (size_t i = 0; i < 3; i++) {
      if (i == bestI)
        continue;
      pA += glm::sign(dot(A.Orientation_Matrix[i], bestAxis)) * (e[i]) *
            A.Orientation_Matrix[i];
    }
    for (size_t i = 0; i < 3; i++) {
      if (i == bestJ)
        continue;
      pB -= glm::sign(dot(B.Orientation_Matrix[i], bestAxis)) * (f[i]) *
            B.Orientation_Matrix[i];
    }
    glm::vec3 u = A.Orientation_Matrix[bestI];
    glm::vec3 v = B.Orientation_Matrix[bestJ];
    glm::vec3 r = pA - pB;
    float b = glm::dot(u, v);
    float c = glm::dot(u, r);
    float g = glm::dot(v, r);
    float s = (b * g - c) / (1 - b * b);
    float t = (g - b * c) / (1 - b * b);
    contact.ptOnA_World = ((pA + s * u) + (pB + t * v)) / 2.0f;
    contact.ptOnB_World = contact.ptOnA_World;
  }

  glm::vec3 p = contact.ptOnA_World;
  contact.ptOnA_World = p + bestAxis * (minOverlap * 0.5f);
  contact.ptOnB_World = p - bestAxis * (minOverlap * 0.5f);
  contacts.push_back(contact);
  return true;
}

bool SphereBoxIntersect(Object3D &sphere, Object3D &box, float dt,
                        std::vector<Contact> &contacts)
{
  Contact contact;
  glm::vec3 q = box.Position;
  glm::vec3 v = sphere.Position;
  glm::vec3 d = v - q;
  glm::vec3 f = box.GetScale() / 2.0f;
  contact.bodyA = &sphere;
  contact.bodyB = &box;
  for (size_t k = 0; k < 3; k++) {
    float x = glm::dot(d, box.Orientation_Matrix[k]);
    x = std::clamp(x, -f[k], f[k]);
    q += x * box.Orientation_Matrix[k];
  }
  v = sphere.Position - q;
  float dist = glm::length(v);
  if (dist > sphere.GetScale().x / 2.0f || dist < 1e-6f) {
    return false;
  }
  contact.normal = v / dist;
  contact.ptOnA_World = sphere.Position -
                        contact.normal * sphere.GetScale().x / 2.0f;
  contact.ptOnB_World = q;
  contacts.push_back(contact);
  return true;
}

bool SpheresIntersect(Object3D &s1, Object3D &s2, float dt,
                      std::vector<Contact> &v)
{
  Contact contact;
  float r1 = s1.GetScale().x / 2;
  float r2 = s2.GetScale().x / 2;
  glm::vec3 diff = s1.Position - s2.Position;
  float dist = glm::length(diff);
  if (dist > r1 + r2) {
    return false;
  }

  contact.bodyA = &s1;
  contact.bodyB = &s2;
  // small check just in case s1 Position = s2 Position
  contact.normal = (dist > 0.001f) ? diff / dist : glm::vec3(0.0f, 1.0f, 0.0f);
  contact.ptOnA_World = s1.Position - contact.normal * r1;
  contact.ptOnB_World = s2.Position + contact.normal * r2;
  contact.separationDistance = dist - (r1 + r2);
  v.push_back(contact);
  return true;
}

void ResolveContact(Contact &contact, bool fixPos)
{
  Object3D *a = contact.bodyA;
  Object3D *b = contact.bodyB;

  float totalInvMass = a->inverseMass + b->inverseMass;
  if (totalInvMass <= 0.0f)
    return;

  float elasticity = a->Elasticity * b->Elasticity;
  float friction = a->Friction * b->Friction;
  glm::vec3 &n = contact.normal;

  glm::vec3 ra = contact.ptOnA_World - a->Position;
  glm::vec3 rb = contact.ptOnB_World - b->Position;

  glm::mat3 invWorldInertiaA = a->GetInverseInertiaTensorGlobal();
  glm::mat3 invWorldInertiaB = b->GetInverseInertiaTensorGlobal();

  glm::vec3 raxn = glm::cross(ra, n);
  glm::vec3 angularJA = glm::cross(invWorldInertiaA * raxn, ra);

  glm::vec3 rbxn = glm::cross(rb, n);
  glm::vec3 angularJB = glm::cross(invWorldInertiaB * rbxn, rb);

  float angularFactor = glm::dot(angularJA + angularJB, n);

  glm::vec3 velA = a->LinearVelocity + glm::cross(a->AngularVelocity, ra);
  glm::vec3 velB = b->LinearVelocity + glm::cross(b->AngularVelocity, rb);
  glm::vec3 vab = velA - velB;

  float velAlongNormal = glm::dot(vab, n);
  if (velAlongNormal > -0.5f) {
    elasticity = 0.0f;
  }

  if (fixPos) {
    float tA = a->inverseMass / totalInvMass;
    float tB = b->inverseMass / totalInvMass;
    glm::vec3 ds = (contact.ptOnB_World - contact.ptOnA_World) * 0.1f;
    a->Position += ds * tA;
    b->Position -= ds * tB;
  }

  // if (velAlongNormal >= 0.0f)
  //   return;

  float impulseJ = -(1.0f + elasticity) * velAlongNormal /
                   (totalInvMass + angularFactor);
  float oldImpulse = contact.accumulatedImpulse;
  contact.accumulatedImpulse = std::max(oldImpulse + impulseJ, 0.0f);
  impulseJ = contact.accumulatedImpulse - oldImpulse;
  if (impulseJ == 0.0f)
    return;
  glm::vec3 vectorImpulseJ = n * impulseJ;

  a->ApplyImpulse(contact.ptOnA_World, vectorImpulseJ);
  b->ApplyImpulse(contact.ptOnB_World, -vectorImpulseJ);

  velA = a->LinearVelocity + glm::cross(a->AngularVelocity, ra);
  velB = b->LinearVelocity + glm::cross(b->AngularVelocity, rb);
  vab = velA - velB;

  glm::vec3 vabNormal = n * glm::dot(vab, n);
  glm::vec3 vabTangent = vab - vabNormal;

  float tangentSpeedSq = glm::dot(vabTangent, vabTangent);
  if (tangentSpeedSq > 0.00001f) {
    glm::vec3 t = glm::normalize(vabTangent);

    glm::vec3 raxt = glm::cross(ra, t);
    glm::vec3 rbxt = glm::cross(rb, t);
    glm::vec3 tangentAngularJA = glm::cross(invWorldInertiaA * raxt, ra);
    glm::vec3 tangentAngularJB = glm::cross(invWorldInertiaB * rbxt, rb);
    float tangentAngularFactor = glm::dot(tangentAngularJA + tangentAngularJB,
                                          t);

    float impulseJt = -glm::dot(vab, t) / (totalInvMass + tangentAngularFactor);

    float maxFriction = friction * contact.accumulatedImpulse;
    impulseJt = glm::clamp(impulseJt, -maxFriction, maxFriction);

    glm::vec3 vectorImpulseJt = t * impulseJt;
    a->ApplyImpulse(contact.ptOnA_World, vectorImpulseJt);
    b->ApplyImpulse(contact.ptOnB_World, -vectorImpulseJt);
  }
}

void ObjectHandler::DrawAll(Shader &shader, float dt)
{

  for (Object3D &o : Objects) {
    o.ApplyGravity(dt);
  }

  std::vector<Contact> contacts;
  for (size_t i = 0; i < Objects.size(); i++) {
    Object3D &o = Objects[i];
    for (size_t j = i + 1; j < Objects.size(); j++) {
      Object3D &p = Objects[j];
      if (o.Type == OBJECT_TYPE::SPHERE && p.Type == OBJECT_TYPE::SPHERE) {
        if (SpheresIntersect(o, p, dt, contacts)) {
        }
      } else if (o.Type == OBJECT_TYPE::BOX && p.Type == OBJECT_TYPE::BOX) {
        if (BoxesIntersect(o, p, dt, contacts)) {
        }
      } else if (o.Type == OBJECT_TYPE::SPHERE && p.Type == OBJECT_TYPE::BOX) {
        if (SphereBoxIntersect(o, p, dt, contacts)) {
        }
      } else if (o.Type == OBJECT_TYPE::BOX && p.Type == OBJECT_TYPE::SPHERE) {
        if (SphereBoxIntersect(p, o, dt, contacts)) {
        }
      }
    }
  }

  // change this
  size_t totalIters = 40;
  for (int iter = 0; iter < totalIters; iter++) {
    for (Contact &contact : contacts) {
      ResolveContact(contact, iter == totalIters - 1);
    }
  }

  for (Object3D &o : Objects) {
    o.Integrate(dt);
  }

  for (Object3D &o : Objects) {
    o.Draw(shader);
  }
}
