/*
 * APILogger.cpp
 * 
 * Implements structured logging for the API layer that follows SEMS conventions
 */

#include "APILogger.h"
#include "../../core/log.h"  // SEMS logging functions
#include <ctime>
#include <iomanip>
#include <sstream>

// Helper function to get timestamp string
std::string APILogger::getTimestamp() {
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()) % 1000;

    char buffer[100];
    std::tm bt = *std::localtime(&time_t);
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", &bt);
    
    char result[110];
    std::sprintf(result, "%s.%03ld", buffer, ms.count());
    return std::string(result);
}

// Implementation of static logging methods
void APILogger::logApiRequest(const std::string& endpoint, 
                             const std::string& method, 
                             const std::string& requestBody, 
                             int responseCode, 
                             long processingTime) {
    std::ostringstream log_msg;
    log_msg << "{\"timestamp\":\"" << getTimestamp() << "\","
            << "\"event_type\":\"api_request\","
            << "\"endpoint\":\"" << endpoint << "\","
            << "\"method\":\"" << method << "\","
            << "\"response_code\":" << responseCode << ","
            << "\"processing_time_ms\":" << processingTime << ","
            << "\"component\":\"api_layer\"}";
    
    INFO("%s", log_msg.str().c_str());
}

void APILogger::logCallAttempt(const std::string& callId,
                              const std::string& destination,
                              const std::string& status,
                              long duration,
                              const std::string& errorCode) {
    std::ostringstream log_msg;
    log_msg << "{\"timestamp\":\"" << getTimestamp() << "\","
            << "\"event_type\":\"call_attempt\","
            << "\"call_id\":\"" << callId << "\","
            << "\"destination\":\"" << destination << "\","
            << "\"status\":\"" << status << "\","
            << "\"duration_seconds\":" << duration << ","
            << "\"component\":\"sems_core\"";
    
    if (!errorCode.empty()) {
        log_msg << ",\"error_code\":\"" << errorCode << "\"";
    }
    log_msg << "}";
    
    INFO("%s", log_msg.str().c_str());
}

void APILogger::logIvrPlayback(const std::string& callId,
                              const std::string& audioFile,
                              const std::string& status,
                              long duration) {
    std::ostringstream log_msg;
    log_msg << "{\"timestamp\":\"" << getTimestamp() << "\","
            << "\"event_type\":\"ivr_playback\","
            << "\"call_id\":\"" << callId << "\","
            << "\"audio_file\":\"" << audioFile << "\","
            << "\"status\":\"" << status << "\","
            << "\"duration_seconds\":" << duration << ","
            << "\"component\":\"ivr_system\"}";
    
    INFO("%s", log_msg.str().c_str());
}

void APILogger::logEvent(const std::string& component,
                         const std::string& level,
                         const std::string& message) {
    std::ostringstream log_msg;
    log_msg << "{\"timestamp\":\"" << getTimestamp() << "\","
            << "\"event_type\":\"system_event\","
            << "\"component\":\"" << component << "\","
            << "\"level\":\"" << level << "\","
            << "\"message\":\"" << message << "\"}";
    
    if (level == "ERROR" || level == "FATAL") {
        ERROR("%s", log_msg.str().c_str());
    } else if (level == "WARN" || level == "WARNING") {
        WARN("%s", log_msg.str().c_str());
    } else if (level == "DBG" || level == "DEBUG") {
        DBG("%s", log_msg.str().c_str());
    } else {
        INFO("%s", log_msg.str().c_str());
    }
}