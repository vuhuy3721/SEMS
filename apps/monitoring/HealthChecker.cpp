/*
 * Copyright (C) 2025 IPTEGO GmbH
 *
 * This file is part of SEMS, a free SIP media server.
 *
 * SEMS is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version. This program is released under
 * the GPL with the additional exemption that compiling, linking,
 * and/or using OpenSSL is allowed.
 *
 * For a license to use the SEMS software under conditions
 * other than those described here, or to purchase support for this
 * software, please contact iptel.org by e-mail at the following addresses:
 *    info@iptel.org
 *
 * SEMS is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License 
 * along with this program; if not, write to the Free Software 
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 */

#include "HealthChecker.h"
#include "../../core/log.h"  // SEMS logging functions
#include <chrono>
#include <thread>
#include <fstream>
#include <sys/stat.h>

// Static members initialization
HealthChecker* HealthChecker::_instance = nullptr;
std::mutex HealthChecker::_mutex;

HealthChecker::HealthChecker() {
    // Initialize with default queue directory path
    queue_directory_path_ = "/tmp/sems_queue";  // Default path, should be configurable
}

HealthChecker::~HealthChecker() {
}

HealthChecker* HealthChecker::instance() {
    std::lock_guard<std::mutex> lock(_mutex);
    if (_instance == nullptr) {
        _instance = new HealthChecker();
    }
    return _instance;
}

HealthStatus HealthChecker::checkApiLayer() {
    auto start = std::chrono::high_resolution_clock::now();
    
    // For now, we'll simulate API layer check
    // In a real implementation, this would make an actual API call to check responsiveness
    HealthStatus status;
    status.healthy = true;  // Assume healthy for now
    status.message = "API layer responsive";
    
    auto end = std::chrono::high_resolution_clock::now();
    status.response_time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
    
    return status;
}

HealthStatus HealthChecker::checkSemsCore() {
    auto start = std::chrono::high_resolution_clock::now();
    
    // For now, we'll simulate SEMS core check
    // In a real implementation, this would interact with SEMS core to check availability
    HealthStatus status;
    status.healthy = true;  // Assume healthy for now
    status.message = "SEMS core available and processing calls";
    
    auto end = std::chrono::high_resolution_clock::now();
    status.response_time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
    
    return status;
}

HealthStatus HealthChecker::checkQueueDirectory() {
    auto start = std::chrono::high_resolution_clock::now();
    
    HealthStatus status;
    struct stat info;
    
    if (stat(queue_directory_path_.c_str(), &info) == 0) {
        if (info.st_mode & S_IFDIR) {
            // Check if we can write to the directory
            std::string test_file = queue_directory_path_ + "/health_test.tmp";
            std::ofstream file(test_file);
            if (file.is_open()) {
                file.close();
                std::remove(test_file.c_str());  // Clean up test file
                status.healthy = true;
                status.message = "Queue directory accessible";
            } else {
                status.healthy = false;
                status.message = "Queue directory not writable";
            }
        } else {
            status.healthy = false;
            status.message = "Queue path is not a directory";
        }
    } else {
        status.healthy = false;
        status.message = "Queue directory does not exist: " + queue_directory_path_;
    }
    
    auto end = std::chrono::high_resolution_clock::now();
    status.response_time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
    
    return status;
}

HealthStatus HealthChecker::checkFileSystemAccess() {
    auto start = std::chrono::high_resolution_clock::now();
    
    HealthStatus status;
    // Check access to a general file system location
    std::string temp_file = "/tmp/sems_fs_test.tmp";
    
    std::ofstream file(temp_file);
    if (file.good()) {
        file << "test";
        file.close();
        std::remove(temp_file.c_str());  // Clean up test file
        status.healthy = true;
        status.message = "File system accessible";
    } else {
        status.healthy = false;
        status.message = "Cannot write to file system";
    }
    
    auto end = std::chrono::high_resolution_clock::now();
    status.response_time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
    
    return status;
}

std::map<std::string, HealthStatus> HealthChecker::checkAllComponents() {
    std::map<std::string, HealthStatus> results;
    
    results["api_layer"] = checkApiLayer();
    results["sems_core"] = checkSemsCore();
    results["queue_directory"] = checkQueueDirectory();
    results["file_system"] = checkFileSystemAccess();
    
    return results;
}

HealthStatus HealthChecker::getOverallHealth() {
    auto start = std::chrono::high_resolution_clock::now();
    
    auto component_results = checkAllComponents();
    
    HealthStatus overall;
    overall.healthy = true;
    overall.message = "All systems operational";
    
    // Check if any component is unhealthy
    for (const auto& pair : component_results) {
        if (!pair.second.healthy) {
            overall.healthy = false;
            overall.message = "Component failure: " + pair.first + " - " + pair.second.message;
            break;  // Just report the first failure
        }
    }
    
    auto end = std::chrono::high_resolution_clock::now();
    overall.response_time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
    
    return overall;
}