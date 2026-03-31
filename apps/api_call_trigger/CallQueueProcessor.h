#ifndef CallQueueProcessor_h
#define CallQueueProcessor_h


#include <string>
#include <queue>
#include <fstream>
#include <streambuf>

using std::string;

/**
 * @file CallQueueProcessor.h
 * @brief Processor for handling call queue files with IVR parameters
 *
 * This component extends the queue processing system to handle IVR-enabled call requests
 * that include audio file parameters as specified in decision D-08.
 */

/**
 * @class CallQueueProcessor
 * @brief Processes queue files for IVR-enabled call requests
 */
class CallQueueProcessor
{
private:
    string queueDirectory;
    string processedSuffix;
    string failedSuffix;
    
public:
    CallQueueProcessor();
    ~CallQueueProcessor();
    
    /**
     * Initialize the processor with a queue directory
     * @param queue_dir The directory to monitor for queue files
     * @return 0 on success, negative value on error
     */
    int initialize(const string& queue_dir);
    
    /**
     * Process a queue file containing call request information
     * @param filepath Path to the queue file to process
     * @return 0 on success, negative value on error
     */
    int processQueueFile(const string& filepath);
    
    /**
     * Load JSON content from a file
     * @param filepath Path to the file to load
     * @param content Output parameter to store the loaded content
     * @return true if successful, false otherwise
     */
    bool loadJsonFromFile(const string& filepath, string& content);
    
    /**
     * Mark a processed file with the appropriate suffix
     * @param filepath Path to the original file
     * @param success Whether the processing was successful
     * @return 0 on success, negative value on error
     */
    int markFileProcessed(const string& filepath, bool success);
    
    /**
     * Extract call information including IVR parameters from JSON
     * @param json_content JSON string containing call information
     * @param destination Output parameter for the destination
     * @param destination_party Output parameter for the destination party
     * @param ivr_audio_file Output parameter for the IVR audio file
     * @return true if successful, false otherwise
     */
    bool extractCallInfo(const string& json_content, string& destination, 
                        string& destination_party, string& ivr_audio_file);
};

#endif /* CallQueueProcessor_h */