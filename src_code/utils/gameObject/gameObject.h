#pragma once

/*
    This file defines the GameObject interface
    Any game object in the scene should inherit from this class
    and implement the Render and Update methods
*/

#include <string>
#include <glew.h>
#include <glm/glm.hpp>

class Camera;

class GameObject {
    public:
        
        virtual ~GameObject() = default;

        //pure virtual methods that must be implemented by derived classes
        virtual void Render(Camera& camera) = 0;
        virtual void Render(Camera& camera, GLuint shaderProgram) = 0;
        virtual void Update(float deltaTime) = 0;
        virtual glm::vec3 GetPosition() const = 0;
        virtual void SetPosition(glm::vec3 position) = 0;

        //virtual methods with default implementations
        virtual bool IsVisible() const { return true; }
        virtual bool ShouldDestroy() const { return false; }

        // Métodos comunes útiles
        virtual glm::vec3 GetScale() const { return glm::vec3(1.0f); }
        virtual void SetScale(glm::vec3 scale) {}
        virtual glm::vec3 GetRotation() const { return glm::vec3(0.0f); }
        virtual void SetRotation(glm::vec3 rotation) {}

        //metodos para manejar texturas
        virtual bool LoadTexture(const std::string& path, bool srgb = false);
        virtual bool LoadPBRTextures(const std::string& baseDir, const std::string& texturePrefix);
        virtual bool HasTransparency() const;

    protected:

        GLuint textureID = 0; // ID de la textura base
        GLuint normalID = 0;  // ID del mapa normal
        GLuint roughnessID = 0; // ID del mapa de rugosidad
        
        float opacity = 1.0f; // Opacidad del objeto (1.0 = opaco, <1.0 = transparente)
        bool transparentFlag = false; // Indica si el objeto es transparente

};