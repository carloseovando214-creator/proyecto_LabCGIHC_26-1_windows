
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtc/constants.hpp>
#include <iostream>

#include "wallFence.h"
#include "../src_code/camera/camera.h"

WallFence::WallFence(
    const std::string& objPath,
    const std::string& texturePath,
    const glm::vec3& position_,
    const glm::vec3& rotationDeg_,
    const glm::vec3& scale_)
    : position(position_), rotationDeg(rotationDeg_), scaleV(scale_), modelMatrix(1.0f)
{
    if (!model.LoadFromFile(objPath)) {
        std::cerr << "WallFence: fallo al cargar " << objPath << std::endl;
    }

    updateModelMatrix();
}

void WallFence::Draw(GLuint shaderProgram, Camera& camera) {
    glUseProgram(shaderProgram);
    
    // Configura las matrices view y projection
    glm::mat4 view = camera.GetViewMatrix();
    glm::mat4 projection = camera.GetProjectionMatrix(16.0f/9.0f);  // Asume aspect ratio 16:9; ajusta si es necesario
    
    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "view"), 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
    
    model.Draw(shaderProgram, modelMatrix);
}

void WallFence::SetPosition(const glm::vec3& pos) {
    position = pos;
    updateModelMatrix();
}

void WallFence::SetRotation(const glm::vec3& rotationDeg_) {
    rotationDeg = rotationDeg_;
    updateModelMatrix();
}

void WallFence::SetScale(const glm::vec3& scale_) {
    scaleV = scale_;
    updateModelMatrix();
}

glm::mat4 WallFence::GetModelMatrix() const {
    return modelMatrix;
}

void WallFence::updateModelMatrix() {
    glm::mat4 m(1.0f);
    m = glm::translate(m, position);

    // aplica rotaciones en orden Z, Y, X (grados -> radianes)
    m = glm::rotate(m, glm::radians(rotationDeg.z), glm::vec3(0.0f, 0.0f, 1.0f));
    m = glm::rotate(m, glm::radians(rotationDeg.y), glm::vec3(0.0f, 1.0f, 0.0f));
    m = glm::rotate(m, glm::radians(rotationDeg.x), glm::vec3(1.0f, 0.0f, 0.0f));

    m = glm::scale(m, scaleV);
    modelMatrix = m;
}