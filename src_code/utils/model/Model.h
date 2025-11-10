
#pragma once

#include <string>
#include <vector>
#include <glew.h>
#include <glm/glm.hpp>
#include <mutex>  // Added for thread safety

class Model {

public:
    Model() = default;
    ~Model();
    bool LoadFromFile(const std::string& path); // usa Assimp
    void Draw(GLuint shaderProgram, const glm::mat4& model = glm::mat4(1.0f));

    struct MeshGL {
        GLuint VAO = 0;
        GLuint VBO = 0;
        GLuint EBO = 0;
        GLuint diffuseTex = 0; // ID de la textura (0 = sin textura)
        GLsizei indexCount = 0;

        //propiedades para material desde mtl
        glm::vec3 diffuseColor = glm::vec3(1.0f);
        glm::vec3 specularColor = glm::vec3(1.0f);
        glm::vec3 emissionColor = glm::vec3(0.0f);
        float shininess = 32.0f;
        float opacity = 1.0f;
    };

    void SetInstanceData(const std::vector<glm::mat4>& instanceMatrices);
    void SetTexture(GLuint textureID); // asigna una textura a todos los meshes   

private:

    std::vector<MeshGL> meshes;
    void clear();

    //helper para cargar textura desde archivo devuelve 0 si falla
    static GLuint LoadTextureFromFile(const std::string& filename);

    GLuint instanceVBO = 0;
    int instanceCount = 0;

    // Mutex for thread-safe OpenGL calls
    static std::mutex glMutex;
};