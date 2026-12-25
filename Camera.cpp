#include "Camera.hpp"
#include "Object3D.hpp"
#include "external/glm/ext/matrix_float4x4.hpp"
#include "external/glm/ext/matrix_transform.hpp"
#include "external/glm/geometric.hpp"
#include "external/glm/gtc/type_ptr.hpp"
#include "external/glm/matrix.hpp"
#include "external/glm/trigonometric.hpp"
#include "external/imgui/imgui.h"
#include <GLFW/glfw3.h>
#include <algorithm>

bool firstClick = true;
double lastX = 0;
double lastY = 0;

Camera::Camera(int w, int h, glm::vec3 position)
    : width(w), height(h), Position(position)
{
}

void Camera::Matrix(float FOVdeg, float nearPlane, float farPlane,
                    Shader &shader, const char *uniform)
{
  View = glm::lookAt(Position, Position + Orientation, Up);
  Projection = glm::perspective(glm::radians(FOVdeg), (float)width / height,
                                nearPlane, farPlane);
  glUniformMatrix4fv(glGetUniformLocation(shader.ID, uniform), 1, GL_FALSE,
                     glm::value_ptr(Projection * View));
}

void Camera::Inputs(GLFWwindow *window)
{
  if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) {
    Position += speed * Orientation;
  }
  if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) {
    Position += speed * -glm::normalize(glm::cross(Orientation, Up));
  }
  if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) {
    Position += speed * -Orientation;
  }
  if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) {
    Position += speed * glm::normalize(glm::cross(Orientation, Up));
  }
  if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS) {
    Position += speed * Up;
  }
  if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS) {
    Position += speed * -Up;
  }

  if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS) {
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    double mouseX;
    double mouseY;
    glfwGetCursorPos(window, &mouseX, &mouseY);

    if (firstClick) {
      lastX = mouseX;
      lastY = mouseY;
      firstClick = false;
      return;
    }

    float rotx = senstivity * (float)(mouseY - lastY) / height;
    float roty = senstivity * (float)(mouseX - lastX) / width;

    lastX = mouseX;
    lastY = mouseY;

    glm::vec3 newOrientation = glm::rotate(
        Orientation, glm::radians(-rotx),
        glm::normalize(glm::cross(Orientation, Up)));
    if (std::abs(glm::angle(newOrientation, Up) - glm::radians(90.0f)) <=
        glm::radians(85.0f)) {
      Orientation = newOrientation;
    }
    Orientation = glm::rotate(Orientation, glm::radians(-roty), Up);
  } else if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) ==
             GLFW_RELEASE) {
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
    firstClick = true;
  }
}

glm::vec3 Camera::GetMouseRay(GLFWwindow *window)
{
  double xpos, ypos;
  glfwGetCursorPos(window, &xpos, &ypos);
  // screen coordinates to normalized coords [-1, 1]
  float x = (2.0f * static_cast<float>(xpos)) / width - 1.0f;
  float y = 1.0f - (2.0f * static_cast<float>(ypos)) / height;

  glm::vec4 rayClip(x, y, -1.0f, 1.0f);

  glm::vec4 rayEye = glm::inverse(Projection) * rayClip;
  rayEye = glm::vec4(rayEye.x, rayEye.y, -1.0f, 0.0f);

  glm::vec3 rayWorld = glm::vec3(glm::inverse(View) * rayEye);
  // return a unit vector in direction of mouse cursor
  return glm::normalize(rayWorld);
}

int lastPicked = 0;

void Camera::MoveBox(ObjectHandler &world, GLFWwindow *window)
{
  static int grabbedID = -1;

  glm::vec3 ray = GetMouseRay(window);
  bool isHolding = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_MIDDLE) ==
                   GLFW_PRESS;

  if (grabbedID != -1) {
    lastPicked = grabbedID;
  }

  if (lastPicked != -1) {
    Object3D &obj = world.Objects.at(lastPicked);
    ImGui::Begin("Object3D");
    ImGui::Text("ID: %d", obj.ID);
    float scale = obj.GetScale().x;
    if (ImGui::SliderFloat("scale", &scale, 1.0f, 10.0f)) {
      obj.SetScale(glm::vec3(scale));
    }
    float friction = obj.Friction;
    ImGui::SliderFloat("friction", &obj.Friction, 0.0f, 1.0f);
    ImGui::SliderFloat("elasticity", &obj.Elasticity, 0.0f, 1.0f);
    ImGui::SliderFloat("x pos", &obj.Position.x, -10.0f, 10.0f);
    ImGui::SliderFloat("y pos", &obj.Position.y, -10.0f, 10.0f);
    ImGui::SliderFloat("z pos", &obj.Position.z, -10.0f, 10.0f);
    ImGui::End();
  }

  if (!isHolding) {
    grabbedID = -1;
    return;
  }

  if (grabbedID == -1) {
    float closestT = FLT_MAX;
    for (Object3D &o : world.Objects) {
      // AABB slab method
      glm::vec3 scale = o.GetScale();
      float sx = scale.x / 2.0f;
      float t1 = ((o.Position.x - sx) - Position.x) / ray.x;
      float t2 = ((o.Position.x + sx) - Position.x) / ray.x;
      float xEnter = (t1 < t2) ? t1 : t2;
      float xExit = (t1 > t2) ? t1 : t2;

      float sy = scale.y / 2.0f;
      float t3 = ((o.Position.y - sy) - Position.y) / ray.y;
      float t4 = ((o.Position.y + sy) - Position.y) / ray.y;
      float yEnter = (t3 < t4) ? t3 : t4;
      float yExit = (t3 > t4) ? t3 : t4;

      float sz = scale.z / 2.0f;
      float t5 = ((o.Position.z - sz) - Position.z) / ray.z;
      float t6 = ((o.Position.z + sz) - Position.z) / ray.z;
      float zEnter = (t5 < t6) ? t5 : t6;
      float zExit = (t5 > t6) ? t5 : t6;

      float latestEnter = std::max({xEnter, yEnter, zEnter});
      float earliestExit = std::min({xExit, yExit, zExit});
      if (latestEnter <= earliestExit && earliestExit >= 0) {
        float hit = (latestEnter >= 0.0f) ? latestEnter : earliestExit;
        if (hit < closestT) {
          closestT = hit;
          grabbedID = o.ID;
        }
      }
    }
  }

  if (grabbedID >= 0) {
    Object3D &j = world.Objects.at(grabbedID);
    j.LinearVelocity = glm::vec3(0.0f);
    float centerDistance = glm::length(j.Position - Position);
    j.Position = Position + ray * centerDistance;
  }
}
