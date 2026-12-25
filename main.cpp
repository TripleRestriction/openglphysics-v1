#include "Camera.hpp"
#include "Cube.hpp"
#include "EBO.hpp"
#include "Object3D.hpp"
#include "ObjectHandler.hpp"
#include "ShaderClass.hpp"
#include "Sphere.hpp"
#include "VAO.hpp"
#include "VBO.hpp"
#include "external/glad/include/glad/glad.h"
#include "external/glm/common.hpp"
#include "external/glm/ext/vector_float3.hpp"
#include "external/glm/gtc/type_ptr.hpp"
#include "external/imgui/imgui.h"
#include "external/imgui/imgui_impl_glfw.h"
#include "external/imgui/imgui_impl_opengl3.h"
#include "external/stb_image.h"
#include "textures.hpp"
#include <GLFW/glfw3.h>
#include <array>
#include <cstddef>
#include <iostream>

constexpr int width = 1280;
constexpr int height = 720;
const unsigned int SHADOW_WIDTH = 1024, SHADOW_HEIGHT = 1024;
static int spawnItem = 0;
std::array<const char *, 2> shapes = {"Cube", "Sphere"};
int main()
{
  glfwInit();
  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

  GLFWwindow *window = glfwCreateWindow(width, height, "OpenGLPhysics-v1", NULL,
                                        NULL);
  if (window == NULL) {
    std::cerr << "Failed to create window!" << std::endl;
    glfwTerminate();
    return 1;
  }

  glfwMakeContextCurrent(window);

  gladLoadGL();
  glViewport(0, 0, width, height);
  Shader shader("./shaders/default.vert", "./shaders/default.frag");
  Shader depthShader("./shaders/depth.vert", "./shaders/depth.frag");
  ImGui::CreateContext();
  ImGui_ImplGlfw_InitForOpenGL(window, true);
  ImGui_ImplOpenGL3_Init("#version 460");

  // VBO: Raw vertex data
  // VAO: How to interpret that raw data
  // EBO: How many times to visit each vertex (element array
  // buffer)
  VAO cubeVao;
  VBO cubeVbo(verticesCube, sizeof(verticesCube));
  EBO cubeEbo(indicesCube, sizeof(indicesCube));

  VAO sphereVao;
  VBO sphereVbo(sphereVertexData, sizeof(sphereVertexData));
  EBO sphereEbo(sphereIndexData, sizeof(sphereIndexData));

  // bind VAO beforeVBO
  cubeVao.Bind();
  cubeVbo.Bind();
  cubeEbo.Bind();

  // call link attrib once: send vertices
  cubeVao.LinkAttrib(cubeVbo, 0, 3, GL_FLOAT, 11 * sizeof(GLfloat), (void *)0);
  // call second time: send colors
  // need to call twice as layout can send only max of a
  // 3rd call: tex coords
  cubeVao.LinkAttrib(cubeVbo, 1, 3, GL_FLOAT, 11 * sizeof(GLfloat),
                     (void *)(3 * sizeof(GLfloat)));
  cubeVao.LinkAttrib(cubeVbo, 2, 2, GL_FLOAT, 11 * sizeof(GLfloat),
                     (void *)(6 * sizeof(GLfloat)));
  cubeVao.LinkAttrib(cubeVbo, 3, 3, GL_FLOAT, 11 * sizeof(GLfloat),
                     (void *)(8 * sizeof(GLfloat)));

  cubeVbo.Unbind();
  cubeVao.Unbind();
  cubeEbo.Unbind();

  sphereVao.Bind();
  sphereVbo.Bind();
  sphereEbo.Bind();

  sphereVao.LinkAttrib(sphereVbo, 0, 3, GL_FLOAT, 11 * sizeof(GLfloat),
                       (void *)0);
  sphereVao.LinkAttrib(sphereVbo, 1, 3, GL_FLOAT, 11 * sizeof(GLfloat),
                       (void *)(3 * sizeof(GLfloat)));
  sphereVao.LinkAttrib(sphereVbo, 2, 2, GL_FLOAT, 11 * sizeof(GLfloat),
                       (void *)(6 * sizeof(GLfloat)));
  sphereVao.LinkAttrib(sphereVbo, 3, 3, GL_FLOAT, 11 * sizeof(GLfloat),
                       (void *)(8 * sizeof(GLfloat)));

  sphereVbo.Unbind();
  sphereVao.Unbind();
  sphereEbo.Unbind();

  glEnable(GL_DEPTH_TEST);
  glDepthFunc(GL_LESS);
  glEnable(GL_CULL_FACE);
  glCullFace(GL_FRONT);
  glFrontFace(GL_CW);
  Texture tex("./textures/blocks1.jpg");

  Camera camera(width, height, glm::vec3(0.0f, 2.0f, 20.0f));
  ObjectHandler world;

  world.SpawnObject(OBJECT_TYPE::BOX, glm::vec3(10.0f, 10.0f, 10.0f),
                    glm::vec3(10.0f, -5.0f, 0.0f), cubeVao, cubeEbo, cubeVbo,
                    0.0f);
  world.SpawnObject(OBJECT_TYPE::BOX, glm::vec3(1.0f, 1.0f, 1.0f),
                    glm::vec3(10.0f, 5.0f, 0.0f), cubeVao, cubeEbo, cubeVbo,
                    1.0f / 10.0f);
  world.SpawnObject(OBJECT_TYPE::SPHERE, glm::vec3(10.0f, 10.0f, 10.0f),
                    glm::vec3(0.0f, -5.0f, 0.0f), sphereVao, sphereEbo,
                    sphereVbo, 0.0f);
  world.SpawnObject(OBJECT_TYPE::SPHERE, glm::vec3(1.0f, 1.0f, 1.0f),
                    glm::vec3(0.0f, 5.0f, 0.0f), sphereVao, sphereEbo,
                    sphereVbo, (float)1 / 10);
  world.SpawnObject(OBJECT_TYPE::SPHERE, glm::vec3(1.0f, 1.0f, 1.0f),
                    glm::vec3(0.0f, 4.0f, 0.0f), sphereVao, sphereEbo,
                    sphereVbo, (float)1 / 10);
  world.SpawnObject(OBJECT_TYPE::SPHERE, glm::vec3(1.0f, 1.0f, 1.0f),
                    glm::vec3(0.0f, 3.0f, 0.0f), sphereVao, sphereEbo,
                    sphereVbo, (float)1 / 10);
  world.SpawnObject(OBJECT_TYPE::SPHERE, glm::vec3(1.0f, 1.0f, 1.0f),
                    glm::vec3(0.0f, 2.0f, 0.0f), sphereVao, sphereEbo,
                    sphereVbo, (float)1 / 10);
  world.SpawnObject(OBJECT_TYPE::SPHERE, glm::vec3(1.0f, 1.0f, 1.0f),
                    glm::vec3(1.0f, 2.0f, 0.0f), sphereVao, sphereEbo,
                    sphereVbo, (float)1 / 10);
  world.SpawnObject(OBJECT_TYPE::SPHERE, glm::vec3(1.0f, 1.0f, 1.0f),
                    glm::vec3(1.0f, 3.0f, 0.0f), sphereVao, sphereEbo,
                    sphereVbo, (float)1 / 10);
  world.SpawnObject(OBJECT_TYPE::SPHERE, glm::vec3(1.0f, 1.0f, 1.0f),
                    glm::vec3(1.0f, 4.0f, 0.0f), sphereVao, sphereEbo,
                    sphereVbo, (float)1 / 10);
  // world.SpawnObject(OBJECT_TYPE::BOX, glm::vec3(1.0f, 1.0f, 1.0f),
  //                   glm::vec3(0.0f, 1.0f, 0.0f), cubeVao, cubeEbo, cubeVbo,
  //                   (float)1 / 10);

  shader.Activate();

  glm::vec3 lightPos(-25.0f, 10.0f, 22.0f);

  unsigned int depthMapFBO;
  glGenFramebuffers(1, &depthMapFBO);
  unsigned int depthMap;
  glGenTextures(1, &depthMap);
  glBindTexture(GL_TEXTURE_2D, depthMap);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, SHADOW_WIDTH,
               SHADOW_HEIGHT, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
  float borderColor[] = {1.0f, 1.0f, 1.0f, 1.0f};
  glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor);
  glBindFramebuffer(GL_FRAMEBUFFER, depthMapFBO);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D,
                         depthMap, 0);
  glDrawBuffer(GL_NONE);
  glReadBuffer(GL_NONE);
  glBindFramebuffer(GL_FRAMEBUFFER, 0);

  bool wasLeftPressed = false;
  float deltaTime = 0.0f;
  float lastFrame = 0.0f;
  while (!glfwWindowShouldClose(window)) {
    float crntFrame = static_cast<float>(glfwGetTime());
    deltaTime = crntFrame - lastFrame;
    lastFrame = crntFrame;
    if (deltaTime > 0.05f) {
      deltaTime = 0.05f;
    }
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
    ImGui::Begin("Basic Shapes");
    ImGui::Combo("##", &spawnItem, shapes.data(),
                 static_cast<int>(shapes.size()));
    ImGui::End();
    ImGui::Begin("Light");
    ImGui::SliderFloat("x pos", &lightPos.x, -25.0f, 25.0f);
    ImGui::SliderFloat("y pos", &lightPos.y, -25.0f, 25.0f);
    ImGui::SliderFloat("z pos", &lightPos.z, -25.0f, 25.0f);
    ImGui::End();

    glm::mat4 lightView = glm::lookAt(lightPos, glm::vec3(0.0f),
                                      glm::vec3(0, 1, 0));
    glm::mat4 lightProjection = glm::ortho(-15.0f, 15.0f, -15.0f, 15.0f, 0.1f,
                                           50.0f);
    glm::mat4 lightSpaceMatrix = lightProjection * lightView;

    camera.Inputs(window);
    bool isLeftPressed = (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) ==
                          GLFW_PRESS);
    if (isLeftPressed && !wasLeftPressed && !ImGui::GetIO().WantCaptureMouse) {
      glm::vec3 rayDir = camera.GetMouseRay(window);
      if (glm::abs(rayDir.y) > 0.0001f) {
        float groundY = 0.0f;
        float t = (groundY - camera.Position.y) / rayDir.y;
        if (t > 0.0f) {
          if (t > 20.0f)
            t = 20.0f;
          glm::vec3 spawnPos = camera.Position + rayDir * t;
          spawnPos.y += 1.0f;
          if (spawnItem == OBJECT_TYPE::BOX) {
            world.SpawnObject(OBJECT_TYPE::BOX, glm::vec3(1.0f, 1.0f, 1.0f),
                              spawnPos, cubeVao, cubeEbo, cubeVbo,
                              (float)1 / 10);
          } else if (spawnItem == OBJECT_TYPE::SPHERE) {
            world.SpawnObject(OBJECT_TYPE::SPHERE, glm::vec3(1.0f, 1.0f, 1.0f),
                              spawnPos, sphereVao, sphereEbo, sphereVbo,
                              (float)1 / 10);
          }
        }
      }
    }
    wasLeftPressed = isLeftPressed;
    camera.MoveBox(world, window);

    glViewport(0, 0, SHADOW_WIDTH, SHADOW_HEIGHT);
    glBindFramebuffer(GL_FRAMEBUFFER, depthMapFBO);
    glClear(GL_DEPTH_BUFFER_BIT);
    depthShader.Activate();
    glUniformMatrix4fv(glGetUniformLocation(depthShader.ID, "lightSpaceMatrix"),
                       1, GL_FALSE, glm::value_ptr(lightSpaceMatrix));

    world.DrawAll(depthShader, 0.0f);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    glViewport(0, 0, width, height);
    glClearColor(0.3f, 0.1f, 0.17f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    shader.Activate();
    glUniform3f(glGetUniformLocation(shader.ID, "lightPos"), lightPos.x,
                lightPos.y, lightPos.z);
    glUniformMatrix4fv(glGetUniformLocation(shader.ID, "lightSpaceMatrix"), 1,
                       GL_FALSE, glm::value_ptr(lightSpaceMatrix));
    glUniform1i(glGetUniformLocation(shader.ID, "shadowMap"), 1);
    glUniform3f(glGetUniformLocation(shader.ID, "camPos"), camera.Position.x,
                camera.Position.y, camera.Position.z);
    camera.Matrix(45.0f, 0.1f, 100.0f, shader, "camMatrix");
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, depthMap);
    glActiveTexture(GL_TEXTURE0);
    tex.Bind();
    world.DrawAll(shader, deltaTime);

    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    glfwSwapBuffers(window);
    glfwPollEvents();
  }
  cubeVao.Delete();
  cubeVbo.Delete();
  cubeEbo.Delete();
  shader.Delete();
  tex.Delete();
  glfwDestroyWindow(window);
  glfwTerminate();
  return 0;
}
