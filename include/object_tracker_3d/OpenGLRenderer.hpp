#pragma once

#include <string>
#include <vector>
#include <GL/glew.h>
#include <GL/glut.h>
#include <glm/glm.hpp>
#include <opencv2/core.hpp>

class OpenGLRenderer {
public:
    /**
     * @brief Constructor - initializes the renderer with a 3D model
     * @param model_path Path to the .ply file
     * @param window_width Width of the rendering window
     * @param window_height Height of the rendering window
     */
    OpenGLRenderer(const std::string& model_path, int window_width = 640, int window_height = 480);
    
    /**
     * @brief Destructor - cleans up OpenGL resources
     */
    ~OpenGLRenderer();
    
    /**
     * @brief Renders the model from a specific camera viewpoint
     * @param camera_position 3D position of the camera
     * @param look_at 3D point the camera is looking at (usually object center)
     * @param up_vector Up direction for the camera
     * @param fov_degrees Field of view in degrees
     * @param[out] color_image Output color image (BGR format)
     * @param[out] depth_image Output depth image (16-bit)
     * @return true if rendering succeeded, false otherwise
     */
    bool renderFromViewpoint(const glm::vec3& camera_position,
                            const glm::vec3& look_at,
                            const glm::vec3& up_vector,
                            float fov_degrees,
                            cv::Mat& color_image,
                            cv::Mat& depth_image);

private:
    /**
     * @brief Loads the 3D model from a .ply file using Assimp
     */
    bool loadModel(const std::string& model_path);
    
    /**
     * @brief Initializes OpenGL context and settings
     */
    bool initOpenGL();
    
    /**
     * @brief Sets up the camera projection and view matrices
     */
    void setupCamera(const glm::vec3& camera_position,
                     const glm::vec3& look_at,
                     const glm::vec3& up_vector,
                     float fov_degrees);
    
    /**
     * @brief Renders the scene to the current framebuffer
     */
    void renderScene();
    
    /**
     * @brief Reads pixels from the framebuffer into OpenCV matrices
     */
    void readFramebuffer(cv::Mat& color_image, cv::Mat& depth_image);
    
    // Private member variables
    std::string model_path_;
    int window_width_;
    int window_height_;
    GLuint framebuffer_id_;
    GLuint color_texture_id_;
    GLuint depth_texture_id_;
    GLuint vertex_buffer_id_;
    GLuint vertex_array_id_;
    std::vector<glm::vec3> vertices_;
    std::vector<unsigned int> indices_;
};
