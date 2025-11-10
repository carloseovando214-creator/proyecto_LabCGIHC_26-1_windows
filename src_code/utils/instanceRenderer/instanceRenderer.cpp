
#include <iostream>
#include <glm/gtc/type_ptr.hpp>

#include "../src_code/camera/camera.h"
#include "instanceRenderer.h"

InstancedRenderer::InstancedRenderer(const std::string& objPath) {
    if (!model.LoadFromFile(objPath)) {
        std::cerr << "InstancedRenderer: fallo al cargar modelo base: " << objPath << std::endl;
    }
}

InstancedRenderer::~InstancedRenderer() {
    // Add cleanup logic here if needed (e.g., freeing buffers or resources).
    // For now, leave empty if no custom cleanup is required.
}

void InstancedRenderer::SetTransforms(const std::vector<glm::mat4>& transforms) {
    // La lógica de la GPU está encapsulada en la clase Model
    //glm::mat4 model = glm ::mat4(1.0f); // Matriz identidad como placeholder
    model.SetInstanceData(transforms);
}

void InstancedRenderer::Render(Camera& camera, GLuint shaderProgram) {
    glUseProgram(shaderProgram);
    
    // Configura matrices View y Projection
    glm::mat4 view = camera.GetViewMatrix();
    glm::mat4 projection = camera.GetProjectionMatrix(16.0f/9.0f);
    
    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "view"), 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
    
    // Dibuja con instancias
    model.Draw(shaderProgram, glm::mat4(1.0f));  // Model::Draw detectará instancias automáticamente
}

void InstancedRenderer::Render(Camera& camera) {
    // Instanced rendering requires a shader program, so this is a no-op.
    // If a default shader is available, call Render(camera, defaultShaderProgram) here.
}