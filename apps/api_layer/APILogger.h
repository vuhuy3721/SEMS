/*
 * APILogger.h
 * 
 * Implements structured logging for the API layer that follows SEMS conventions
 */

#ifndef _APILOGGER_H_
#define _APILOGGER_H_

#include <string>
#include <sstream>
#include <chrono>

// Forward declaration of SEMS logging macros
// These should be available from "log.h" in the SEMS environment
extern "C" {
    void INFO(const char* fmt, ...);
    void WARN(const char* fmt, ...);
    void ERROR(const char* fmt, ...);
    void DBG(const char* fmt, ...);
}

/**
 * @brief API Logger for structured logging in the API layer
 * 
 * Implements structured logging with timestamp, component, call ID, status, and duration information
 * following SEMS logging conventions.
 */
class APILogger {
public:
    /**
     * @brief Log an API request event
     * @param endpoint The API endpoint that was called
     * @param method The HTTP method used
     * @param requestBody The request body (truncated if too long)
     * @param responseCode The HTTP response code
     * @param processingTime Processing time in milliseconds
     */
    static void logApiRequest(const std::string& endpoint, 
                             const std::string& method, 
                             const std::string& requestBody, 
                             int responseCode, 
                             long processingTime);

    /**
     * @brief Log a call attempt event
     * @param callId Unique identifier for the call
     * @param destination Destination number/address
     * @param status Status of the call (attempted, successful, failed, busy, etc.)
     * @param duration Duration of the call in seconds (0 for failed attempts)
     * @param errorCode Error code if call failed
     */
    static void logCallAttempt(const std::string& callId,
                              const std::string& destination,
                              const std::string& status,
                              long duration = 0,
                              const std::string& errorCode = "");

    /**
     * @brief Log an IVR playback event
     * @param callId Unique identifier for the call
     * @param audioFile Audio file that was played
     * @param status Whether playback was successful or failed
     * @param duration Duration of the playback in seconds
     */
    static void logIvrPlayback(const std::string& callId,
                              const std::string& audioFile,
                              const std::string& status,
                              long duration = 0);

    /**
     * @brief Log a general system event
     * @param component Component that generated the event
     * @param level Log level (INFO, WARN, ERROR, DBG)
     * @param message Event message
     */
    static void logEvent(const std::string& component,
                         const std::string& level,
                         const std::string& message);
private:
    // Helper function to get timestamp string
    static std::string getTimestamp();
};

#endif // _APILOGGER_H_