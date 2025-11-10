#pragma once

#include <string>
#include <glew.h>
#include <glm/glm.hpp>

#include "../src_code/camera/camera.h"
#include "../src_code/utils/gameObject/gameObject.h"
#include "../src_code/utils/model/Model.h"

class ParkBench {
public:
    // carga el .obj y fija transformaciones iniciales (posición, rotación en grados, escala)
    ParkBench(
        const std::string& objPath,
        const std::string& texturePath,
        const glm::vec3& position = glm::vec3(0.0f),
        const glm::vec3& rotationDeg = glm::vec3(0.0f),
        const glm::vec3& scale = glm::vec3(1.0f)
    );

    ~ParkBench() = default;

    // dibuja usando el shader activo (pasa el id del shader)
    void Draw(GLuint shaderProgram, Camera& camera);

    // setters para modificar transformaciones en tiempo de ejecución
    void SetPosition(const glm::vec3& pos);
    void SetRotation(const glm::vec3& rotationDeg); // Euler en grados
    void SetScale(const glm::vec3& scale);

    glm::mat4 GetModelMatrix() const;

private:
    Model model;                  // usa tu clase Model existente
    glm::vec3 position;
    glm::vec3 rotationDeg;        // Euler en grados (x,y,z)
    glm::vec3 scaleV;
    glm::mat4 modelMatrix;

    void updateModelMatrix();
};