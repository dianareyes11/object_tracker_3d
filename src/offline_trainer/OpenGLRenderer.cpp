#include "object_tracker_3d/OpenGLRenderer.hpp"
#include <iostream>
#include <fstream>
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include <opencv2/imgproc.hpp>
#include <glm/gtc/matrix_transform.hpp>  // For glm::perspective, glm::lookAt
#include <glm/gtc/type_ptr.hpp>          // For glm::value_ptr

// Constructor
OpenGLRenderer::OpenGLRenderer(const std::string& model_path, int window_width, int window_height)
    : model_path_(model_path), window_width_(window_width), window_height_(window_height),
      framebuffer_id_(0), color_texture_id_(0), depth_texture_id_(0),
      vertex_buffer_id_(0), vertex_array_id_(0) {
    
    std::cout << "Initializing OpenGLRenderer with model: " << model_path_ << std::endl;
    
    // Initialize GLUT (required for OpenGL context)
    int argc = 1;
    char* argv[] = {(char*)"template_generator", nullptr};
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DEPTH | GLUT_DOUBLE | GLUT_RGBA);
    glutInitWindowSize(window_width_, window_height_);
    glutCreateWindow("Template Generator - Offscreen Renderer");
    
    // Initialize GLEW
    GLenum err = glewInit();
    if (err != GLEW_OK) {
        std::cerr << "GLEW initialization failed: " << glewGetErrorString(err) << std::endl;
        return;
    }
    
    // Load the 3D model
    if (!loadModel(model_path_)) {
        std::cerr << "Failed to load model: " << model_path_ << std::endl;
        return;
    }
    
    // Initialize OpenGL resources
    if (!initOpenGL()) {
        std::cerr << "Failed to initialize OpenGL resources" << std::endl;
        return;
    }
    
    std::cout << "OpenGLRenderer initialized successfully" << std::endl;
}

// Destructor
OpenGLRenderer::~OpenGLRenderer() {
    // Clean up OpenGL resources
    if (vertex_buffer_id_ != 0) {
        glDeleteBuffers(1, &vertex_buffer_id_);
    }
    if (vertex_array_id_ != 0) {
        glDeleteVertexArrays(1, &vertex_array_id_);
    }
    if (color_texture_id_ != 0) {
        glDeleteTextures(1, &color_texture_id_);
    }
    if (depth_texture_id_ != 0) {
        glDeleteTextures(1, &depth_texture_id_);
    }
    if (framebuffer_id_ != 0) {
        glDeleteFramebuffers(1, &framebuffer_id_);
    }
}

// Load model using Assimp
bool OpenGLRenderer::loadModel(const std::string& model_path) {
    std::cout << "Loading model: " << model_path << std::endl;
    
    Assimp::Importer importer;
    const aiScene* scene = importer.ReadFile(model_path, 
        aiProcess_Triangulate | aiProcess_GenSmoothNormals | aiProcess_FlipUVs);
    
    if (!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode) {
        std::cerr << "Assimp error: " << importer.GetErrorString() << std::endl;
        return false;
    }
    
    // For simplicity, we'll just load the first mesh
    if (scene->mNumMeshes == 0) {
        std::cerr << "No meshes found in the model" << std::endl;
        return false;
    }
    
    aiMesh* mesh = scene->mMeshes[0];
    
    // Extract vertices
    vertices_.clear();
    float min_x = 1e9, max_x = -1e9;
    float min_y = 1e9, max_y = -1e9;
    float min_z = 1e9, max_z = -1e9;

    for (unsigned int i = 0; i < mesh->mNumVertices; i++) {
        aiVector3D vertex = mesh->mVertices[i];
        vertices_.push_back(glm::vec3(vertex.x, vertex.y, vertex.z));
        
        // Track bounds
        if (vertex.x < min_x) min_x = vertex.x;
        if (vertex.x > max_x) max_x = vertex.x;
        if (vertex.y < min_y) min_y = vertex.y;
        if (vertex.y > max_y) max_y = vertex.y;
        if (vertex.z < min_z) min_z = vertex.z;
        if (vertex.z > max_z) max_z = vertex.z;
    }

    // Print bounds
    std::cout << "Model bounding box:\n";
    std::cout << "  X: [" << min_x << " to " << max_x << "], width: " << (max_x - min_x) << "\n";
    std::cout << "  Y: [" << min_y << " to " << max_y << "], height: " << (max_y - min_y) << "\n";
    std::cout << "  Z: [" << min_z << " to " << max_z << "], depth: " << (max_z - min_z) << "\n";
    std::cout << "  Center: (" << (min_x + max_x)/2.0f << ", " 
            << (min_y + max_y)/2.0f << ", " << (min_z + max_z)/2.0f << ")\n";
        
    // Extract indices (triangles)
    indices_.clear();
    for (unsigned int i = 0; i < mesh->mNumFaces; i++) {
        aiFace face = mesh->mFaces[i];
        for (unsigned int j = 0; j < face.mNumIndices; j++) {
            indices_.push_back(face.mIndices[j]);
        }
    }
    
    std::cout << "Loaded model with " << vertices_.size() << " vertices and " 
              << indices_.size() << " indices" << std::endl;
    
    return true;
}

// Initialize OpenGL resources
bool OpenGLRenderer::initOpenGL() {
    // Generate and bind a Vertex Array Object
    glGenVertexArrays(1, &vertex_array_id_);
    glBindVertexArray(vertex_array_id_);
    
    // Generate and bind a Vertex Buffer Object
    glGenBuffers(1, &vertex_buffer_id_);
    glBindBuffer(GL_ARRAY_BUFFER, vertex_buffer_id_);
    glBufferData(GL_ARRAY_BUFFER, vertices_.size() * sizeof(glm::vec3), 
                 vertices_.data(), GL_STATIC_DRAW);
    
    // Set up vertex attribute pointers
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void*)0);
    glEnableVertexAttribArray(0);
    
    // Create off-screen framebuffer for rendering
    glGenFramebuffers(1, &framebuffer_id_);
    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer_id_);
    
    // Create color texture
    glGenTextures(1, &color_texture_id_);
    glBindTexture(GL_TEXTURE_2D, color_texture_id_);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, window_width_, window_height_, 
                 0, GL_RGB, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, 
                           GL_TEXTURE_2D, color_texture_id_, 0);
    
    // Create depth texture
    glGenTextures(1, &depth_texture_id_);
    glBindTexture(GL_TEXTURE_2D, depth_texture_id_);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT32F, window_width_, window_height_,
                 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, 
                           GL_TEXTURE_2D, depth_texture_id_, 0);
    
    // Check framebuffer completeness
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        std::cerr << "Framebuffer is not complete!" << std::endl;
        return false;
    }
    
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    
    // Basic OpenGL settings
    glEnable(GL_DEPTH_TEST);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f); // Black background
    
    return true;
}

// Setup camera 
void OpenGLRenderer::setupCamera(const glm::vec3& camera_position,
                                const glm::vec3& look_at,
                                const glm::vec3& up_vector,
                                float fov_degrees) {
    // Set viewport
    glViewport(0, 0, window_width_, window_height_);
    
    // Calculate perspective projection matrix
    float aspect_ratio = static_cast<float>(window_width_) / window_height_;
    glm::mat4 projection = glm::perspective(
        glm::radians(fov_degrees), 
        aspect_ratio, 
        0.1f,  // near plane
        100.0f // far plane
    );
    
    // Calculate view matrix (camera look-at)
    glm::mat4 view = glm::lookAt(
        camera_position,  // camera position
        look_at,          // look at point (object center)
        up_vector         // up direction
    );
    
    // Set the projection and view matrices
    glMatrixMode(GL_PROJECTION);
    glLoadMatrixf(glm::value_ptr(projection));
    
    glMatrixMode(GL_MODELVIEW);
    glLoadMatrixf(glm::value_ptr(view));
}

// Render scene

void OpenGLRenderer::renderScene() {
    // Clear buffers with black background (better for edge detection)
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);  // Black background
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    
    // Enable simple lighting
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_COLOR_MATERIAL);
    
    // Set light position (above and behind camera)
    GLfloat light_position[] = {2.0f, 2.0f, 2.0f, 1.0f};
    glLightfv(GL_LIGHT0, GL_POSITION, light_position);
    
    // Render object with white color (maximum contrast against black)
    GLfloat material_color[] = {1.0f, 1.0f, 1.0f, 1.0f};  // White
    glMaterialfv(GL_FRONT, GL_DIFFUSE, material_color);
    
    // Bind vertex array and buffer
    glBindVertexArray(vertex_array_id_);
    glBindBuffer(GL_ARRAY_BUFFER, vertex_buffer_id_);
    
    // Draw the model
    glDrawElements(GL_TRIANGLES, indices_.size(), GL_UNSIGNED_INT, indices_.data());
    
    // Disable lighting for next render
    glDisable(GL_LIGHTING);
    glDisable(GL_LIGHT0);
    
    // Unbind
    glBindVertexArray(0);
}

// Read Frame Buffer

void OpenGLRenderer::readFramebuffer(cv::Mat& color_image, cv::Mat& depth_image) {
    // Read color buffer
    color_image.create(window_height_, window_width_, CV_8UC3);
    glReadPixels(0, 0, window_width_, window_height_, GL_BGR, GL_UNSIGNED_BYTE, color_image.data);
    
    // Flip vertically (OpenGL has origin at bottom-left, OpenCV at top-left)
    cv::flip(color_image, color_image, 0);
    
    // Read depth buffer
    depth_image.create(window_height_, window_width_, CV_32FC1);
    glReadPixels(0, 0, window_width_, window_height_, GL_DEPTH_COMPONENT, GL_FLOAT, depth_image.data);
    cv::flip(depth_image, depth_image, 0);
    
    // Convert depth from normalized [0,1] to actual depth values
    // The depth buffer stores normalized values based on near/far planes
    float near_plane = 0.1f;
    float far_plane = 100.0f;
    depth_image = near_plane * far_plane / (far_plane - depth_image * (far_plane - near_plane));
    
    // Convert to 16-bit for LINEMOD (scale to millimeters)
    cv::Mat depth_16bit;
    depth_image.convertTo(depth_16bit, CV_16UC1, 1000.0); // Convert meters to millimeters
    depth_image = depth_16bit;
}

// Main render function 
bool OpenGLRenderer::renderFromViewpoint(const glm::vec3& camera_position,
                                        const glm::vec3& look_at,
                                        const glm::vec3& up_vector,
                                        float fov_degrees,
                                        cv::Mat& color_image,
                                        cv::Mat& depth_image) {
    // Bind the framebuffer for off-screen rendering
    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer_id_);
    
    // Setup camera for this viewpoint
    setupCamera(camera_position, look_at, up_vector, fov_degrees);
    
    // Render the scene
    renderScene();
    
    // Read the rendered images
    readFramebuffer(color_image, depth_image);
    
    // Unbind framebuffer (back to default)
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    
    // Check if rendering produced valid images
    if (color_image.empty() || depth_image.empty()) {
        std::cerr << "Rendering failed: empty images produced" << std::endl;
        return false;
    }
    
    return true;
}
