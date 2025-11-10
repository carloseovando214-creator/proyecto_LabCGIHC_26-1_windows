// ...existing code...
#include "Model.h"

#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <string>
#include <mutex>  // Added for thread safety

#include "stb_image.h"
#include <glfw3.h> // <<--- Añadir esta línea

// Define the static mutex
std::mutex Model::glMutex;

Model::~Model() { clear(); }

void Model::clear() {
    std::lock_guard<std::mutex> lock(glMutex);  // Protect OpenGL calls
    for (auto& m : meshes) {
        if (m.VAO) glDeleteVertexArrays(1, &m.VAO);
        if (m.VBO) glDeleteBuffers(1, &m.VBO);
        if (m.EBO) glDeleteBuffers(1, &m.EBO);
        if (m.diffuseTex) glDeleteTextures(1, &m.diffuseTex);
    }

    if (instanceVBO) glDeleteBuffers(1, &instanceVBO);
    instanceVBO = 0;
    instanceCount = 0;

    meshes.clear();
}

GLuint Model::LoadTextureFromFile(const std::string& filename) {
    int width = 0, height = 0, nrChannels = 0;
    stbi_set_flip_vertically_on_load(1);
    unsigned char* data = stbi_load(filename.c_str(), &width, &height, &nrChannels, 0);
    if (!data) {
        std::cerr << "LoadTextureFromFile: failed to load " << filename << std::endl;
        return 0;
    }

    // Log básico para depuración
    std::cout << "LoadTextureFromFile: '" << filename << "' size=" << width << "x" << height << " channels=" << nrChannels << std::endl;

    if (width <= 0 || height <= 0 || nrChannels <= 0) {
        std::cerr << "LoadTextureFromFile: invalid image metadata for " << filename << std::endl;
        stbi_image_free(data);
        return 0;
    }

    // Verificar que hay un contexto GL activo en este hilo
    if (glfwGetCurrentContext() == nullptr) {
        std::cerr << "LoadTextureFromFile: NO GL context on this thread. Must upload textures from the GL thread. File: " << filename << std::endl;
        stbi_image_free(data);
        return 0;
    }

    // Determinar formatos
    GLenum format = GL_RGB;
    if (nrChannels == 1) format = GL_RED;
    else if (nrChannels == 2) format = GL_RG;
    else if (nrChannels == 3) format = GL_RGB;
    else if (nrChannels == 4) format = GL_RGBA;

    // Subida segura: solo llamadas GL dentro del mutex
    GLuint textureID = 0;
    {
        std::lock_guard<std::mutex> lock(glMutex);

        // Comprobar tamaño máximo soportado por el driver
        GLint maxTexSize = 0;
        glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxTexSize);
        if (width > maxTexSize || height > maxTexSize) {
            std::cerr << "LoadTextureFromFile: texture too large (" << width << "x" << height << ") for " << filename << " (max " << maxTexSize << ")" << std::endl;
            stbi_image_free(data);
            return 0;
        }

        // Alinear empacado para evitar lecturas fuera de límites en filas no alineadas
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

        // Usar internal formats explícitos
        GLenum internalFormat = (nrChannels == 4) ? GL_RGBA8 : (nrChannels == 3) ? GL_RGB8 : GL_R8;

        glGenTextures(1, &textureID);
        glBindTexture(GL_TEXTURE_2D, textureID);

        // Subida segura, con formatos verificados
        glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        // Restaurar binding
        glBindTexture(GL_TEXTURE_2D, 0);
        // Restaurar unpack alignment por si otra parte del código lo necesita (4 es el default)
        glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    }

    stbi_image_free(data);
    return textureID;
}

bool Model::LoadFromFile(const std::string& path) {

    clear();
    Assimp::Importer importer;
    const aiScene* scene = importer.ReadFile(path,
        aiProcess_Triangulate |
        aiProcess_GenNormals |
        aiProcess_CalcTangentSpace |
        aiProcess_FlipUVs |
        aiProcess_ValidateDataStructure
    );

    if (!scene || !scene->HasMeshes()) {
        std::cerr << "ObjModel: failed to load " << path << std::endl;
        return false;
    }

    // directorio base para texturas relativas
    std::string basedir = ".";
    size_t p = path.find_last_of("/\\");
    if (p != std::string::npos) basedir = path.substr(0, p);

    for (unsigned int i = 0; i < scene->mNumMeshes; i++) {

        aiMesh* am = scene->mMeshes[i];
        std::vector<float> vertexData; // pos(3) norm(3) uv(2)
        std::vector<unsigned int> indices;
        vertexData.reserve((3 + 3 + 2) * am->mNumVertices);

        for (unsigned v = 0; v < am->mNumVertices; ++v) {
            // position
            vertexData.push_back(am->mVertices[v].x);
            vertexData.push_back(am->mVertices[v].y);
            vertexData.push_back(am->mVertices[v].z);
            // normal
            if (am->HasNormals()) {
                vertexData.push_back(am->mNormals[v].x);
                vertexData.push_back(am->mNormals[v].y);
                vertexData.push_back(am->mNormals[v].z);
            }
            else { vertexData.push_back(0); vertexData.push_back(1); vertexData.push_back(0); }
            // texcoord
            if (am->HasTextureCoords(0)) {
                vertexData.push_back(am->mTextureCoords[0][v].x);
                vertexData.push_back(am->mTextureCoords[0][v].y);
            }
            else { vertexData.push_back(0.0f); vertexData.push_back(0.0f); }
        }

        for (unsigned f = 0; f < am->mNumFaces; ++f) {
            aiFace& face = am->mFaces[f];
            for (unsigned k = 0; k < face.mNumIndices; ++k) indices.push_back(face.mIndices[k]);
        }

        MeshGL mesh;
        mesh.diffuseTex = 0; // default

        //valores por defecto,si es que no hay material
        mesh.diffuseColor = glm::vec3(0.8f);
        mesh.specularColor = glm::vec3(0.0f);
        mesh.emissionColor = glm::vec3(0.0f);
        mesh.shininess = 32.0f;
        //mesh.opacity = 1.0f;

        // intentar leer material/texture
        if (scene->HasMaterials() && am->mMaterialIndex >= 0) {

            aiMaterial* mat = scene->mMaterials[am->mMaterialIndex];

            // Cargar textura difusa
            aiString texPath;
            if (mat->GetTexture(aiTextureType_DIFFUSE, 0, &texPath) == AI_SUCCESS) {
                std::string texFile = texPath.C_Str();
                std::string fullpath = basedir + "/" + texFile;
                mesh.diffuseTex = LoadTextureFromFile(fullpath);
                if (mesh.diffuseTex == 0) {
                    mesh.diffuseTex = LoadTextureFromFile(texFile);
                }
            }

            // Cargar propiedades de material
            aiColor3D color;
            float shininess, opacity;

            // Color difuso (Kd)
            if (mat->Get(AI_MATKEY_COLOR_DIFFUSE, color) == AI_SUCCESS) {
                mesh.diffuseColor = glm::vec3(color.r, color.g, color.b);
            }

            // Color especular (Ks)
            if (mat->Get(AI_MATKEY_COLOR_SPECULAR, color) == AI_SUCCESS) {
                mesh.specularColor = glm::vec3(color.r, color.g, color.b);
            }

            // Color emisivo (Ke)
            if (mat->Get(AI_MATKEY_COLOR_EMISSIVE, color) == AI_SUCCESS) {
                mesh.emissionColor = glm::vec3(color.r, color.g, color.b);
            }

            // Shininess (Ns)
            if (mat->Get(AI_MATKEY_SHININESS, shininess) == AI_SUCCESS) {
                mesh.shininess = shininess;
            }

            // Opacidad (d/Tr)
            if (mat->Get(AI_MATKEY_OPACITY, opacity) == AI_SUCCESS) {
                mesh.opacity = opacity;
            }

            std::cout << "Mesh " << i << " material: diffuse=("
                << mesh.diffuseColor.r << "," << mesh.diffuseColor.g << "," << mesh.diffuseColor.b
                << "), texture=" << (mesh.diffuseTex ? "yes" : "no") << std::endl;

            //if (mat->GetTexture(aiTextureType_DIFFUSE, 0, &texPath) == AI_SUCCESS) {
            //    std::string texFile = texPath.C_Str();
            //    std::string fullpath = basedir + "/" + texFile;
            //    mesh.diffuseTex = LoadTextureFromFile(fullpath);
            //
            //    if (mesh.diffuseTex == 0) {
            //        // prueba con solo el nombre (si el path ya es absoluto/relativo)
            //        mesh.diffuseTex = LoadTextureFromFile(texFile);
            //    }
            //}

        }

        {
            std::lock_guard<std::mutex> lock(glMutex);  // Protect OpenGL calls
            glGenVertexArrays(1, &mesh.VAO);
            glGenBuffers(1, &mesh.VBO);
            glGenBuffers(1, &mesh.EBO);

            glBindVertexArray(mesh.VAO);
            glBindBuffer(GL_ARRAY_BUFFER, mesh.VBO);
            glBufferData(GL_ARRAY_BUFFER, vertexData.size() * sizeof(float), vertexData.data(), GL_STATIC_DRAW);

            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, mesh.EBO);
            glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

            // layout: 0 pos(3), 1 normal(3), 2 uv(2)
            GLsizei stride = (3 + 3 + 2) * sizeof(float);
            glEnableVertexAttribArray(0);
            glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, (void*)0);
            glEnableVertexAttribArray(1);
            glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, (void*)(3 * sizeof(float)));
            glEnableVertexAttribArray(2);
            glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride, (void*)((3 + 3) * sizeof(float)));

            glBindVertexArray(0);
        }

        mesh.indexCount = static_cast<GLsizei>(indices.size());
        meshes.push_back(mesh);
    }

    std::cout << "ObjModel: loaded " << path << " meshes: " << meshes.size() << std::endl;
    return true;
}

void Model::Draw(GLuint shaderProgram, const glm::mat4& model) {

    if (meshes.empty()) return;
    std::lock_guard<std::mutex> lock(glMutex);  // Protect OpenGL calls
    glUseProgram(shaderProgram);

    // Obtener ubicaciones de uniforms
    GLint texLoc = glGetUniformLocation(shaderProgram, "diffuseTexture");
    GLint diffuseColorLoc = glGetUniformLocation(shaderProgram, "material.diffuse");
    GLint specularColorLoc = glGetUniformLocation(shaderProgram, "material.specular");
    GLint emissiveColorLoc = glGetUniformLocation(shaderProgram, "material.emissive");
    GLint shininessLoc = glGetUniformLocation(shaderProgram, "material.shininess");
    GLint opacityLoc = glGetUniformLocation(shaderProgram, "material.opacity");
    GLint useTextureLoc = glGetUniformLocation(shaderProgram, "useTexture");

    // Establece el uniform 'model' siempre (para evitar valores indefinidos en el shader)
    GLuint uModel = glGetUniformLocation(shaderProgram, "model");
    if (uModel >= 0) {
        glUniformMatrix4fv(uModel, 1, GL_FALSE, glm::value_ptr(model));
    }

    // Establece el uniform 'isInstanced'
    GLuint uIsInstanced = glGetUniformLocation(shaderProgram, "isInstanced");
    if (uIsInstanced >= 0) {
        glUniform1i(uIsInstanced, instanceCount > 0 ? GL_TRUE : GL_FALSE);
    }


    //si no hay instancias dibuja el modelo singular
    if (instanceCount == 0) {

        GLuint uModel = glGetUniformLocation(shaderProgram, "model");
        if (uModel >= 0) {
            glUniformMatrix4fv(uModel, 1, GL_FALSE, glm::value_ptr(model));
        }

        for (auto& m : meshes) {

            // Configurar material
            if (diffuseColorLoc >= 0) {
                glUniform3fv(diffuseColorLoc, 1, glm::value_ptr(m.diffuseColor));
            }

            if (specularColorLoc >= 0) {
                glUniform3fv(specularColorLoc, 1, glm::value_ptr(m.specularColor));
            }

            if (emissiveColorLoc >= 0) {
                glUniform3fv(emissiveColorLoc, 1, glm::value_ptr(m.emissionColor));
            }

            if (shininessLoc >= 0) {
                glUniform1f(shininessLoc, m.shininess);
            }

            if (opacityLoc >= 0) {
                glUniform1f(opacityLoc, m.opacity);
            }

            // Configurar textura
            if (useTextureLoc >= 0) {
                glUniform1i(useTextureLoc, m.diffuseTex != 0);
            }

            if (m.diffuseTex && texLoc >= 0) {
                glActiveTexture(GL_TEXTURE0);
                glBindTexture(GL_TEXTURE_2D, m.diffuseTex);
                glUniform1i(texLoc, 0);
            }
            else {
                glActiveTexture(GL_TEXTURE0);
                glBindTexture(GL_TEXTURE_2D, 0);
            }

            // Si el material es parcialmente transparente, activar blending y deshabilitar escritura en depth
            bool transparent = (m.opacity < 0.999f);
            if (transparent) {
                glEnable(GL_BLEND);
                glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
                glDepthMask(GL_FALSE); // evitar que las instancias transparentes bloqueen lo que hay detrás
            }

            glBindVertexArray(m.VAO);

            //se deshabilitan atributos de instancia para dibujo normal
            //si no se deshabilitan opengl intentará leer el VBO de instancias
            for (GLuint i = 3; i <= 6; i++) {
                glDisableVertexAttribArray(i);
            }

            //llamada de dibujado para un solo objeto
            glDrawElements(GL_TRIANGLES, m.indexCount, GL_UNSIGNED_INT, nullptr);

            // Restaurar estado si fue transparente
            if (transparent) {
                glDepthMask(GL_TRUE);
                glDisable(GL_BLEND);
            }
        }

        glBindVertexArray(0);

    }
    else {

        //si hay instancias hay matrices cargadas
        //el uniform model NO se envia porque cada instancia tiene su propia matriz
        //La transofrmacion se toma de los atributos de instancia

        for (auto& m : meshes) {

            // Configurar material
            if (diffuseColorLoc >= 0) {
                glUniform3fv(diffuseColorLoc, 1, glm::value_ptr(m.diffuseColor));
            }

            if (specularColorLoc >= 0) {
                glUniform3fv(specularColorLoc, 1, glm::value_ptr(m.specularColor));
            }

            if (emissiveColorLoc >= 0) {
                glUniform3fv(emissiveColorLoc, 1, glm::value_ptr(m.emissionColor));
            }

            if (shininessLoc >= 0) {
                glUniform1f(shininessLoc, m.shininess);
            }

            if (opacityLoc >= 0) {
                glUniform1f(opacityLoc, m.opacity);
            }

            if (m.diffuseTex && texLoc >= 0) {
                glUniform1i(useTextureLoc, m.diffuseTex != 0);
            }

            // Configurar textura (La misma lógica aplica al instanciado)
            if (m.diffuseTex && texLoc >= 0) {
                glActiveTexture(GL_TEXTURE0);
                glBindTexture(GL_TEXTURE_2D, m.diffuseTex);
                glUniform1i(texLoc, 0);
            }
            else {
                glActiveTexture(GL_TEXTURE0);
                glBindTexture(GL_TEXTURE_2D, 0);
            }

            // Si el material es parcialmente transparente, activar blending y deshabilitar escritura en depth
            bool transparent = (m.opacity < 0.999f);
            if (transparent) {
                glEnable(GL_BLEND);
                glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
                glDepthMask(GL_FALSE);
            }

            glBindVertexArray(m.VAO);
            glDrawElementsInstanced(GL_TRIANGLES, m.indexCount, GL_UNSIGNED_INT, nullptr, instanceCount);

            if (transparent) {
                glDepthMask(GL_TRUE);
                glDisable(GL_BLEND);
            }

        }

    }

    glBindVertexArray(0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, 0);

}

void Model::SetInstanceData(const std::vector<glm::mat4>& instanceMatrices) {

    instanceCount = static_cast<int>(instanceMatrices.size());
    if (instanceCount == 0) return;

    std::lock_guard<std::mutex> lock(glMutex);  // Protect OpenGL calls
    if (instanceVBO == 0) {
        glGenBuffers(1, &instanceVBO);
    }

    // 1. Cargar los datos de las matrices de transformación
    glBindBuffer(GL_ARRAY_BUFFER, instanceVBO);
    glBufferData(GL_ARRAY_BUFFER, instanceCount * sizeof(glm::mat4), instanceMatrices.data(), GL_STATIC_DRAW);

    // 2. Configurar los atributos de instancia en TODOS los VAOs
    for (auto& m : meshes) {
        if (m.VAO == 0) continue;
        glBindVertexArray(m.VAO);
        glBindBuffer(GL_ARRAY_BUFFER, instanceVBO);

        std::size_t vec4Size = sizeof(glm::vec4);
        // Cada columna de la matriz es un atributo (locations 3, 4, 5, 6)
        for (GLuint i = 0; i < 4; ++i) {
            GLuint loc = 3 + i;
            glEnableVertexAttribArray(loc);
            glVertexAttribPointer(loc, 4, GL_FLOAT, GL_FALSE, sizeof(glm::mat4), (void*)(i * vec4Size));
            // CLAVE: El divisor indica que el atributo solo avanza por instancia (1)
            // en lugar de por vértice (0 por defecto).
            glVertexAttribDivisor(loc, 1);
        }
        glBindVertexArray(0);
    }

    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void Model::SetTexture(GLuint textureID) {
    for (auto& m : meshes) {
        m.diffuseTex = textureID;
    }
}