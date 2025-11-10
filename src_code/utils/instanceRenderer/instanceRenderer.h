#pragma once

#include "../src_code/utils/gameObject/gameObject.h"
#include "../src_code/utils/model/Model.h"
#include "../src_code/camera/camera.h"
#include "../src_code/utils/model/Model.h"

#include <vector>
#include <glm/glm.hpp>
#include <glew.h>

class InstancedRenderer : public GameObject {
public:
    // Carga el modelo base (un solo objeto) y el shader.
    // El shader debe estar listo para manejar el instanciado.
    InstancedRenderer(const std::string& objPath);
    ~InstancedRenderer();

    // Permite al usuario especificar todas las matrices a dibujar.
    void SetTransforms(const std::vector<glm::mat4>& transforms);

    // Métodos de GameObject
    void Render(Camera& camera) override;
    void Render(Camera& camera, GLuint shaderProgram) override;
    void Update(float deltaTime) override {}

    // Implementaciones Dummy (ya que esta clase representa un grupo)
    glm::vec3 GetPosition() const override { return glm::vec3(0.0f); }
    void SetPosition(glm::vec3 position) override {}
    
private:
    Model model; // El modelo base (un barandal, un árbol, etc.)
};