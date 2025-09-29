// common.cpp
#include "../include/common.hpp"  // Adjust path to match your folder structure
#include <iostream>

namespace CommonUtils {

    // Example utility function for logging
    void log_message(const std::string& msg) {
        std::cout << "[LOG] " << msg << std::endl;
    }

    // You can add other non-inline utility function definitions here if needed
}
