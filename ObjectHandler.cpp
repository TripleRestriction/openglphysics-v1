#include "ObjectHandler.hpp"
#include "ContactPoint.hpp"
#include "Object3D.hpp"
#include "external/glm/common.hpp"
#include "external/glm/ext/matrix_float3x3.hpp"
#include "external/glm/ext/vector_float3.hpp"
#include "external/glm/geometric.hpp"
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

// a is taken as ray start, b is taken assphere
// m = distance vector between both spheres
// a = v dot v
// b = m dot v
// c = m dot m - R ^ 2
bool RaySphere(const glm::vec3 &rayStart, const glm::vec3 &raydir,
               const glm::vec3 &sphereCenter, const float sphereRadius,
               float &t1, float &t2)
{
  glm::vec3 m = sphereCenter - rayStart;
  float a = glm::dot(raydir, raydir);
  float b = glm::dot(m, raydir);
  float c = glm::dot(m, m) - sphereRadius * sphereRadius;
  float delta = b * b - a * c;
  float invA = 1 / a;
  if (delta < 0) {
    // no real solution
    return false;
  }

  const float deltaRoot = sqrtf(delta);
  t1 = invA * (b - deltaRoot);
  t2 = invA * (b + deltaRoot);
  return true;
}

bool SphereSphereDynamic(const Object3D *sphereA, const Object3D *sphereB,
                         const glm::vec3 &posA, const glm::vec3 &posB,
                         const glm::vec3 &velA, const glm::vec3 &velB,
                         const float dt, glm::vec3 &ptOnA, glm::vec3 &ptOnB,
                         float &toi)
{
  // "freeze" sphere B
  glm::vec3 relativeVelocity = velA - velB;
  // find how far A moved, relative to B
  glm::vec3 endPtA = posA + relativeVelocity * dt;
  glm::vec3 startPtA = posA;
  // calculate displacement vector of ray
  glm::vec3 rayDir = endPtA - startPtA;

  float t0 = 0;
  float t1 = 0;
  if (glm::dot(rayDir, rayDir) < 0.001 * 0.001) {
    // ray too short
    // prevents division by zero
    glm::vec3 ab = posB - posA;
    float radius = sphereA->GetScale().x / 2 + sphereB->GetScale().x / 2 +
                   0.001f;
    if (glm::dot(ab, ab) > radius * radius) {
      return false;
    }
  } else if (!RaySphere(posA, rayDir, posB,
                        sphereA->GetScale().x / 2 + sphereB->GetScale().x / 2,
                        t0, t1)) {
    // return false if ray misses
    return false;
  }

  // ray did hit
  // convert frame fraction to actual seconds
  // t0 will be mathematically smaller than t1
  t0 *= dt;
  t1 *= dt;

  if (t1 < 0.0f) {
    // collision in past
    return false;
  }

  // get earliest positive of the toi
  toi = (t0 < 0.0f) ? 0.0f : t0;

  if (toi > dt) {
    // too far in the future, no need right now
    return false;
  }

  glm::vec3 newPosA = posA + velA * dt;
  glm::vec3 newPosB = posB + velB * dt;
  glm::vec3 ab = newPosB - newPosA;
  ab = glm::normalize(ab);
  ptOnA = newPosA + ab * (sphereA->GetScale().x / 2);
  ptOnB = newPosB - ab * (sphereB->GetScale().x / 2);
  return true;
}

// SAT!!
bool BoxesIntersect(Object3D &A, Object3D &B, Contact &contact, float dt)
{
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
      glm::vec3 avg(0.0f);
      for (size_t i = 0; i < totalCornersInside; i++) {
        avg += cornersInside.at(i);
      }
      avg /= static_cast<float>(totalCornersInside);
      contact.ptOnA_World = avg;
      contact.ptOnB_World = avg;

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

  return true;
}

bool SpheresIntersect(Object3D &s1, Object3D &s2, Contact &contact, float dt)
{
  glm::vec3 posA = s1.Position;
  glm::vec3 posB = s2.Position;
  glm::vec3 velA = s1.LinearVelocity;
  glm::vec3 velB = s2.LinearVelocity;
  contact.bodyA = &s1;
  contact.bodyB = &s2;
  if (SphereSphereDynamic(&s1, &s2, posA, posB, velA, velB, dt,
                          contact.ptOnA_World, contact.ptOnB_World,
                          contact.timeOfImpact)) {
    contact.ptOnA_Local = s1.GlobalToLocal(contact.ptOnA_World);
    contact.ptOnB_Local = s2.GlobalToLocal(contact.ptOnB_World);

    // small check just in case s1 Postion = s2 Position
    glm::vec3 diff = s1.Position - s2.Position;
    contact.normal = (glm::dot(diff, diff) > 0.00001f)
                         ? glm::normalize(diff)
                         : glm::vec3(0.0f, 1.0f, 0.0f);

    glm::vec3 ab = s2.Position - s1.Position;
    float r = glm::length(ab) - (s1.GetScale().x / 2 + s2.GetScale().x / 2);
    contact.separationDistance = r;
    return true;
  }
  return false;
}

void ResolveContact(Contact &contact)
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

  if (velAlongNormal >= 0.0f)
    return;

  float impulseJ = -(1.0f + elasticity) * velAlongNormal /
                   (totalInvMass + angularFactor);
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

    float maxFriction = friction * impulseJ;
    impulseJt = glm::clamp(impulseJt, -maxFriction, maxFriction);

    glm::vec3 vectorImpulseJt = t * impulseJt;
    a->ApplyImpulse(contact.ptOnA_World, vectorImpulseJt);
    b->ApplyImpulse(contact.ptOnB_World, -vectorImpulseJt);
  }

  float tA = a->inverseMass / totalInvMass;
  float tB = b->inverseMass / totalInvMass;
  glm::vec3 ds = (contact.ptOnB_World - contact.ptOnA_World) * 0.4f;
  a->Position += ds * tA;
  b->Position -= ds * tB;
}

void ObjectHandler::DrawAll(Shader &shader, float dt)
{
  for (Object3D &o : Objects) {
    o.ApplyGravity(dt);
    o.Integrate(dt);
  }

  for (size_t i = 0; i < Objects.size(); i++) {
    Object3D &o = Objects[i];
    for (size_t j = i + 1; j < Objects.size(); j++) {
      Object3D &p = Objects[j];
      Contact contact;
      if (o.Type == OBJECT_TYPE::SPHERE && p.Type == OBJECT_TYPE::SPHERE) {
        if (SpheresIntersect(o, p, contact, dt)) {
          ResolveContact(contact);
        }
      } else if (o.Type == OBJECT_TYPE::BOX && p.Type == OBJECT_TYPE::BOX) {
        if (BoxesIntersect(o, p, contact, dt)) {
          ResolveContact(contact);
        }
      }
    }
  }

  for (Object3D &o : Objects) {
    o.Draw(shader);
  }
}
