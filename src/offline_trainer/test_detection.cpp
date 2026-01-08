#include <iostream>
#include <fstream>
#include <opencv2/opencv.hpp>
#include <opencv2/rgbd/linemod.hpp>

int main() {
    std::cout << "=== Testing Red Bull Can Detector ===\n";
    
    // 1. Create detector
    cv::Ptr<cv::linemod::Detector> detector = cv::linemod::getDefaultLINEMOD();
    
        // 2. Load templates USING LINE-MOD-PIPELINE METHOD
    std::string template_file = "redbull_can_templates.yml";
    std::cout << "Loading templates from: " << template_file << "\n";
    
    // Check if file exists
    std::ifstream file_test(template_file);
    if (!file_test.good()) {
        std::cerr << "ERROR: Template file not found: " << template_file << "\n";
        return 1;
    }
    file_test.close();
    
    // Load using LINE-MOD-Pipeline method
    cv::FileStorage fs(template_file, cv::FileStorage::READ);
    if (!fs.isOpened()) {
        std::cerr << "ERROR: Could not open template file\n";
        return 1;
    }
    
    // Read the detector
    detector->read(fs.root());
    
    // ALSO read the classes separately (KEY STEP!)
    cv::FileNode fn = fs["classes"];
    for (cv::FileNodeIterator i = fn.begin(), iend = fn.end(); i != iend; ++i) {
        detector->readClass(*i);
    }
    fs.release();
    
    std::cout << "SUCCESS: Templates loaded\n";
    std::cout << "Number of templates: " << detector->numTemplates() << "\n";
    
    // Get class IDs
    std::vector<cv::String> class_ids = detector->classIds();
    std::cout << "Class IDs found (" << class_ids.size() << "): ";
    for (const auto& id : class_ids) {
        std::cout << "'" << id << "' ";
    }
    std::cout << "\n";
    
    // Detailed template count
    for (const auto& class_id : class_ids) {
        std::cout << "Class '" << class_id << "' has " 
                  << detector->numTemplates(class_id) << " templates\n";
    }
    
    // 3. Load or create test image
    cv::Mat color_image;
    std::string test_image_path = "/home/diana/Pictures/redbull_test.jpg";
    
    color_image = cv::imread(test_image_path);
    if (color_image.empty()) {
        std::cout << "WARNING: Could not load real image at: " << test_image_path << "\n";
        std::cout << "Creating synthetic test image (white circle).\n";
        color_image = cv::Mat::zeros(480, 640, CV_8UC3);
        cv::circle(color_image, cv::Point(320, 240), 50, cv::Scalar(255, 255, 255), -1);
    } else {
        std::cout << "Real image loaded: " << color_image.size() << "\n";
    }
    
    // 4. Create fake depth image (all 1000mm = 1 meter)
    cv::Mat depth_image = cv::Mat::ones(color_image.size(), CV_16UC1) * 1000;
    
    // 5. Run detection
    std::vector<cv::Mat> sources = {color_image, depth_image};
    std::vector<cv::linemod::Match> matches;
    std::vector<cv::String> match_class_ids;
    std::vector<cv::Mat> quantized_images;
    
    float threshold = 50.0f;  // Lower threshold for testing
    detector->match(sources, threshold, matches, match_class_ids, quantized_images);
    
    std::cout << "\n=== Detection Results ===\n";
    std::cout << "Found " << matches.size() << " matches:\n";
    
    for (size_t i = 0; i < matches.size() && i < 5; ++i) {
        const cv::linemod::Match& m = matches[i];
        std::cout << "  Match " << i << ":\n";
        std::cout << "    Similarity: " << m.similarity << "%\n";
        std::cout << "    Location: (" << m.x << ", " << m.y << ")\n";
        std::cout << "    Class: " << m.class_id << "\n";
        std::cout << "    Template ID: " << m.template_id << "\n";
        
        // Draw a rectangle around the detection
        cv::rectangle(color_image, 
                     cv::Point(m.x - 50, m.y - 50),
                     cv::Point(m.x + 50, m.y + 50),
                     cv::Scalar(0, 255, 0), 2);
    }
    
    if (matches.empty()) {
        std::cout << "No matches found. Possible reasons:\n";
        std::cout << "1. Real can looks different from gray templates\n";
        std::cout << "2. Threshold (" << threshold << "%) too high\n";
        std::cout << "3. Object not in image or wrong scale\n";
    }
    
    // 6. Save and display result
    cv::imwrite("/tmp/detection_result.jpg", color_image);
    std::cout << "\nResult saved to: /tmp/detection_result.jpg\n";
    
    cv::imshow("Detection Result", color_image);
    cv::waitKey(0);
    
    return 0;
}