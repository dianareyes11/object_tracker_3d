#include <iostream>
#include <opencv2/opencv.hpp>
#include <opencv2/rgbd/linemod.hpp>
#include <glm/glm.hpp>
#include "object_tracker_3d/OpenGLRenderer.hpp"
#include <cstdlib>
#include <fstream>
#include <cmath>

int main()
{
    std::cout << "=== LINEMOD Template Generator ===\n";
    
    // 1. Initialize LINEMOD detector
    std::cout << "Initializing LINEMOD detector...\n";
    cv::Ptr<cv::linemod::Detector> detector = cv::linemod::getDefaultLINEMOD();
    if (detector.empty()) {
        std::cerr << "ERROR: Failed to create LINEMOD detector!\n";
        return 1;
    }
    std::cout << "LINEMOD detector created successfully.\n";
    
    // 2. Initialize OpenGL renderer with your model
    std::string home_dir = std::getenv("HOME");
    std::string model_path = home_dir + "/ros2_ws/src/object_tracker_3d/models/redbull_can.ply";
    std::cout << "Loading 3D model: " << model_path << "\n";
    
    OpenGLRenderer renderer(model_path, 640, 480);
    
    // Debug lines
    std::cout << "Model path resolved to: " << model_path << std::endl;
    std::ifstream test_file(model_path);
    std::cout << "File exists: " << test_file.good() << std::endl;

    // 3. Generate multiple viewpoints around the object
    glm::vec3 object_center(-1.64201f, -1.15087f, 0.407734f);
    glm::vec3 up_vector(0.0f, 1.0f, 0.0f);
    float fov_degrees = 45.0f;
    
    std::cout << "\n=== Generating templates from multiple viewpoints ===\n";
    
    int templates_added = 0;
    int total_viewpoints = 0;
    
    // Simple sphere sampling
    for (int azimuth = 0; azimuth < 360; azimuth += 45) {
        for (int elevation = -30; elevation <= 30; elevation += 30) {
            total_viewpoints++;
            
            // Convert spherical coordinates to camera position
            float distance = 1.0f;
            float az_rad = glm::radians(static_cast<float>(azimuth));
            float el_rad = glm::radians(static_cast<float>(elevation));
            
            glm::vec3 camera_position;
            camera_position.x = object_center.x + distance * cos(el_rad) * sin(az_rad);
            camera_position.y = object_center.y + distance * sin(el_rad);
            camera_position.z = object_center.z + distance * cos(el_rad) * cos(az_rad);
            
            std::cout << "\nViewpoint " << total_viewpoints 
                      << " (az=" << azimuth << "°, el=" << elevation << "°): ";
            
            // Render from this viewpoint
            cv::Mat color_image, depth_image;
            if (!renderer.renderFromViewpoint(camera_position, object_center, 
                                              up_vector, fov_degrees, 
                                              color_image, depth_image)) {
                std::cout << "Rendering failed\n";
                continue;
            }
            
            // Check if image has content
            cv::Mat gray;
            cv::cvtColor(color_image, gray, cv::COLOR_BGR2GRAY);
            double minVal, maxVal;
            cv::minMaxLoc(gray, &minVal, &maxVal);
            
            if (maxVal < 10) {
                std::cout << "Image too dark (max=" << maxVal << "), skipping\n";
                continue;
            }
            
            // Create mask (center circle)
            cv::Mat mask = cv::Mat::zeros(color_image.size(), CV_8UC1);
            cv::circle(mask, cv::Point(mask.cols/2, mask.rows/2), 
                      std::min(mask.cols, mask.rows)/4, cv::Scalar(255), -1);
            
            // DEBUG: Show what we're trying to add
            std::cout << "Adding template with mask size: " << mask.size() 
                      << ", non-zero pixels: " << cv::countNonZero(mask) << "\n";
            
            // Add as template
            std::vector<cv::Mat> sources = {color_image, depth_image};
            int template_id = detector->addTemplate(sources, "redbull_can", mask);
            
            if (template_id != -1) {
                templates_added++;
                std::cout << "Template added (ID: " << template_id << ")";
                
                // Save first few as examples
                if (templates_added <= 3) {
                    std::string filename = "/tmp/template_" + std::to_string(templates_added) + ".png";
                    cv::imwrite(filename, color_image);
                    std::cout << " - saved to " << filename;
                }
            } else {
                std::cout << "Template rejected (no features)";
            }
        }
    }
    
    std::cout << "\n\n=== Template Generation Summary ===\n";
    std::cout << "Attempted viewpoints: " << total_viewpoints << "\n";
    std::cout << "Successful templates: " << templates_added << "\n";
    
    // CRITICAL DEBUG: Check detector state BEFORE saving
    std::cout << "\n=== Detector State Before Saving ===\n";
    std::cout << "Total templates in detector: " << detector->numTemplates() << "\n";
    
    std::vector<cv::String> class_ids = detector->classIds();
    std::cout << "Number of classes: " << class_ids.size() << "\n";
    for (const auto& class_id : class_ids) {
        std::cout << "  Class '" << class_id << "': " 
                  << detector->numTemplates(class_id) << " templates\n";
    }
    
    if (templates_added == 0) {
        std::cerr << "ERROR: No templates were generated! Check camera positions.\n";
        return 1;
    }
    
    // Save the detector state - USING LINE-MOD-PIPELINE METHOD
    std::cout << "\nSaving templates to file...\n";
    
    // Save using the method from LINE-MOD-Pipeline
    cv::FileStorage fs("redbull_can_templates.yml", cv::FileStorage::WRITE);
    if (!fs.isOpened()) {
        std::cerr << "ERROR: Could not open file for writing!\n";
        return 1;
    }
    
    // 1. Write the detector basic structure
    detector->write(fs);
    
    // 2. Write each class separately (THIS IS THE KEY PART FROM LINE-MOD-PIPELINE)
    // Re-get class IDs
    std::vector<cv::String> save_class_ids = detector->classIds();  // DIFFERENT VARIABLE NAME
    fs << "classes" << "[";
    for (int i = 0; i < (int)save_class_ids.size(); ++i) {
        fs << "{";
        detector->writeClass(save_class_ids[i], fs);
        fs << "}"; // current class
    }
    fs << "]"; // classes
    
    fs.release();
    
    // Verify file was created
    std::ifstream check_file("redbull_can_templates.yml");
    if (check_file.good()) {
        check_file.seekg(0, std::ios::end);
        size_t file_size = check_file.tellg();
        check_file.close();
        std::cout << "SUCCESS: Template file created: redbull_can_templates.yml\n";
        std::cout << "File size: " << file_size << " bytes (should be > 1KB)\n";
        
        if (file_size < 1000) {
            std::cerr << "WARNING: File size still too small!\n";
        }
    } else {
        std::cerr << "ERROR: Template file was not created!\n";
        return 1;
    }
    
    // Also try saving as compressed version (like LINE-MOD-Pipeline does)
    cv::FileStorage fs2("redbull_can_templates.yml.gz", cv::FileStorage::WRITE);
    if (fs2.isOpened()) {
        detector->write(fs2);
        fs2.release();
        std::cout << "Also saved compressed version: redbull_can_templates.yml.gz\n";
    }
    
    std::cout << "=== Template generation complete ===\n";
    return 0;
}