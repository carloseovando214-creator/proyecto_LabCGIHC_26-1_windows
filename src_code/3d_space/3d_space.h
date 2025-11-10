#pragma once

#include <glew.h>
#include <glfw3.h>
#include <glm/glm.hpp>
#include <vector>
#include <memory>
#include <array>
#include <string>

//handmade includes
#include "../camera/camera.h"
#include "../utils/gameObject/gameObject.h"

class Space3D {
    public:

        /*constructors*/
        Space3D(float size = 10.0f);

        /*destructors*/
        ~Space3D();

        // Getters
        float GetSize() const { return size; }
        const std::vector<std::unique_ptr<GameObject>>& GetObjects() const { return objects; }

        /*general methods to the class*/
        void Initialize();
        void Render(Camera& camera);
        void Update(float deltaTime);
        void Cleanup();

        // Métodos para manejar objetos
        void DrawMeterGrid(Camera& camera);
        void DrawCoordinateAxes(Camera& camera);
        void SetupMeterGrid();
        void AddObject(std::unique_ptr<GameObject> object);
        void RemoveObject(GameObject* object);
        void ClearObjects();

        GLuint GetShaderProgram() const { return shaderProgram; }

    private:

        /*
            List of game objects in the scene
            Using unique_ptr to manage the memory automatically
            This list helps to organize and manage all objects in the 3D space, allowing to
            instantiate, update, render and delete them as needed in the scene or current 3D space
        */
        std::vector<std::unique_ptr<GameObject>> objects;

        //variables to use with the grid
        //this grid will helps at the same to make the "AI" of the game objects
        //and also to give a better sense of 3D space to the user
        unsigned int gridVAO, gridVBO;
        unsigned int gridShaderProgram;
        int gridVertexCount;

        //Floor rendering
        GLuint floorVAO, floorVBO;
        GLuint floorShaderProgram;
        GLuint floorTextureID;
        std::vector<float> floorVertices;

        // Bounding box rendering
        GLuint boundingBoxVAO, boundingBoxVBO;
        GLuint boundingBoxShaderProgram;
        GLuint wallTextureID;
        std::vector<float> boundingBoxVertices;

        GLuint shaderProgram = 0;
        float size;

        //fondo de la escena (fullscreen quad)
        GLuint bgVAO = 0, bgVBO = 0;
        GLuint bgShaderProgram = 0;
        GLuint bgTextureID = 0;

        // Skybox (cubemap)
        GLuint skyboxVAO = 0, skyboxVBO = 0, skyboxEBO = 0;
        GLuint skyboxShaderProgram = 0;
        GLuint skyboxTextureID = 0;

        /*private setup methods for rendering*/
        void setupBackground();
        void renderBackground();
        void setupSkyBox();
        void renderSkyBox(Camera& camera);
        void setupShaders();
        void setupFloor();
        void setupBoundingBox();
        void initializeTextures();
        void renderFloor(Camera& camera);
        void renderBoundingBox(Camera& camera);
        GLuint createTextureFromFile(const char* imagePath);
        GLuint createCubemapTexture(const std::array<std::string, 6>& faces);

};