
#pragma once

#include <glew.h>
#include <glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

class Camera {
    public:

        //constructor
        Camera(glm::vec3 position = glm::vec3(0.0f, 0.0f, 3.0f));

        /*setters - starts*/
        void SetAspectRatio(float aspectRatio);
        void SetClipPlanes( float nearPlane, float farPlane );
        /*setters - ends*/

        /*getters - starts*/
        glm::vec3 GetPosition() const { return position; }
        glm::vec3 GetFront() const { return front; }
        float GetZoom() const { return zoom; }
        float GetFarPlane() const { return farPlane; }       
        float GetNearPlane() const { return nearPlane; }
        /*getters - ends*/

        /*general methods to the class - starts*/
        //returns the view matrix to tranform world coordinates into camera coordinates
        glm::mat4 GetViewMatrix();
        
        //generates the projection matrix to transform 3D coordinates into 2D coordinates
        glm::mat4 GetProjectionMatrix(float aspectRatio);

        void ProcessKeyboard( char key, float deltaTime); // handles the keyboard input
        void ProcessMouseMovement(float xoffset, float yoffset, GLboolean constrainPitch = true); //controls the camera rotation eith the mouse
        void ProcessMouseScroll(float yoffset); // handles the zoom with the mouse scroll
        void ProcessInput(GLFWwindow* window, Camera &camera, float deltaTime); // handles all the input
        /*general methods to the class - ends*/

    private:
        void updateCameraVectors();

        //camera attributes
        glm::vec3 position;
        glm::vec3 front;
        glm::vec3 up;
        glm::vec3 right;
        glm::vec3 worldUp;

        // Euler angles
        float yaw;
        float pitch;

        // Camera options
        float movementSpeed;
        float mouseSensitivity;
        float zoom;

        // Projection
        float aspectRatio;
        float nearPlane;
        float farPlane;
};