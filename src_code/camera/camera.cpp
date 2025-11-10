
#include "camera.h"

/*
    Default values are given tto the camera attributes
    and then it calls the updateCameraVectors method to calculate
    the right, up and front vectors from the camera's (yaw and pitch) euler angles
*/
Camera::Camera(glm::vec3 position) : 
    front(glm::vec3(0.0f, 0.0f, -1.0f)), 
    movementSpeed(10.0f), 
    mouseSensitivity(0.3f), 
    zoom(45.0f),
    aspectRatio(16.0f/9.0f),
    nearPlane(0.1f),
    farPlane(1000.0f)
{
    this->position = position;
    worldUp = glm::vec3(0.0f, 1.0f, 0.0f);
    yaw = -90.0f;
    pitch = 0.0f;
    updateCameraVectors();
}

/*
    Returns the view matrix calculated using the LookAt Matrix
    The LookAt matrix requires the position of the camera, the point to look at
    and the up vector
*/
glm::mat4 Camera::GetViewMatrix() {
    return glm::lookAt(position, position + front, up);
}

/*
    Generates the projection matrix using the perspective function from glm
    It requires the field of view (zoom), the aspect ratio, and the near and far planes
*/
glm::mat4 Camera::GetProjectionMatrix(float aspectRatio) {
    return glm::perspective(glm::radians(zoom), aspectRatio, nearPlane, farPlane);
}

/*
    Processed keyboard input
    it accepts the direction of movement and the delta time between frames
    to calculate the velocity of the movement

    The delta time is used to make the movement independent of the frame rate, it uses the
    speed of actualization of the frames to calculate how much to move the camera.

    example:
    float velocity = movementSpeed * deltaTime;
    float position += front * velocity;
*/
void Camera::ProcessKeyboard(char key, float deltaTime) {
    float velocity = movementSpeed * deltaTime;

   switch(key){
       case 'W':
           position += front * velocity;
           break;
       case 'S':
           position -= front * velocity;
           break;
       case 'A':
           position -= right * velocity;
           break;
       case 'D':
           position += right * velocity;
           break;
       default:
           break;
   }
}

/*
    Processes input received from a mouse input system
    Expects the offset value in both the x and y direction
    and a boolean to constrain the pitch and then calls the updateCameraVectors method
    to update the front, right and up vectors
*/
void Camera::ProcessMouseMovement(float xoffset, float yoffset, GLboolean constrainPitch) {

    xoffset *= mouseSensitivity;
    yoffset *= mouseSensitivity;
    yaw += xoffset;
    pitch += yoffset;
    
    //normalize yaw to make a full rotation
    yaw = fmod(yaw + 360.0f, 360.0f);

    if (constrainPitch) {
        if (pitch > 89.0f)
            pitch = 89.0f;
        if (pitch < -89.0f)
            pitch = -89.0f;
    }

    updateCameraVectors();
}

/* 
    Processes input received from a mouse input system
    Expects a yoffset value to determine the direction of the scroll
    and then it adjusts the zoom level of the camera
*/
void Camera::ProcessMouseScroll(float yoffset) {
    zoom -= (float)yoffset;
    if (zoom < 1.0f)
        zoom = 1.0f;
    if (zoom > 45.0f)
        zoom = 45.0f;
}

/*
    This method processes all input for the camera
    It checks for the W, A, S, D keys and calls the ProcessKeyboard method
    with the corresponding key and delta time.
    It checks the 
*/
void Camera::ProcessInput(GLFWwindow* window, Camera& camera, float deltaTime) {

    //Process keyboard input
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        camera.ProcessKeyboard('W', deltaTime);
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        camera.ProcessKeyboard('S', deltaTime);
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        camera.ProcessKeyboard('A', deltaTime);
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        camera.ProcessKeyboard('D', deltaTime);
    
        //process mouse input - movement
    static double lastX = 0.0f;
    static double lastY = 0.0f;
    static bool firstMouse = true;  //variable to check if it's the first time the mouse is moved
    double xpos, ypos;
    glfwGetCursorPos(window, &xpos, &ypos);
    
    //checks if it's the first time the mouse is moved
    //otherwise it will cause a big jump in the camera view
    if (firstMouse) {
        //gets window size to set the initial position of the mouse in the center of the window
        int width, height;
        glfwGetWindowSize(window, &width, &height);
        lastX = width / 2.0;
        lastY = height / 2.0;
        //center cursor in the window
        glfwSetCursorPos(window, lastX, lastY);
        firstMouse = false;
        return; //exits the function to avoid a big jump in the camera view
    }
    
    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos; //reversed since y-coordinates go from bottom to top
    
    lastX = xpos;
    lastY = ypos;
    camera.ProcessMouseMovement(xoffset, yoffset, true);

}

// Setter for the aspect ratio
void Camera::SetAspectRatio(float aspectRatio) {
    this->aspectRatio = aspectRatio;
}

/*
    Calculates the front vector from the Camera's (updated) Euler Angles
    It also recalculates the right and up vector
*/
void Camera::updateCameraVectors() {
    glm::vec3 newFront;
    newFront.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
    newFront.y = sin(glm::radians(pitch));
    newFront.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
    front = glm::normalize(newFront);
    
    right = glm::normalize(glm::cross(front, worldUp));
    up = glm::normalize(glm::cross(right, front));
}

/*
    Function that sets the near and far clipping planes for the camera
*/
void Camera::SetClipPlanes(float nearPlane, float farPlane) {
    this->nearPlane = nearPlane;
    this->farPlane = farPlane;
}