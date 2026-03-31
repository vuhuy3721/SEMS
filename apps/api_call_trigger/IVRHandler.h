#ifndef IVRHandler_h
#define IVRHandler_h

#include "AmAudioFile.h"
#include "AmSession.h"
#include "AmB2BSession.h"
#include "AmConfigReader.h"
#include "AmArg.h"
#include "jsonArg.h"
#include "AmEvent.h"
#include "AmAudio.h"
#include <string>

using std::string;

/**
 * @file IVRHandler.h
 * @brief IVR (Interactive Voice Response) handler component for audio file playback during calls
 *
 * This component manages audio file playback during SIP calls, supporting both WAV and MP3 formats.
 * It integrates with SEMS' audio capabilities and provides fallback mechanisms for missing files.
 */

/**
 * @class IVRHandler
 * @brief Handles IVR audio playback functionality during calls
 */
class IVRHandler
{
private:
    string audioFilePath;
    string defaultAudioPath;
    string configFile;
    AmAudioFile wav_file;
    
public:
    IVRHandler();
    ~IVRHandler();
    
    /**
     * Initialize the IVR handler with configuration
     * @param config_file Path to the configuration file
     * @return 0 on success, negative value on error
     */
    int initialize(const string& config_file);
    
    /**
     * Load audio file for playback
     * @param file_path Path to the audio file
     * @return 0 on success, negative value on error
     */
    int loadAudioFile(const string& file_path);
    
    /**
     * Play audio file in the given session
     * @param session The session to play audio in
     * @return 0 on success, negative value on error
     */
    int playAudio(AmB2BCallerSession* session);
    
    /**
     * Check if audio file exists
     * @param file_path Path to check
     * @return true if file exists, false otherwise
     */
    bool audioFileExists(const string& file_path);
    
    /**
     * Get default audio file path from configuration
     * @return Default audio file path
     */
    string getDefaultAudioFile();
    
    /**
     * Attempt to play audio with fallback mechanism
     * @param session The session to play audio in
     * @param requested_file The requested audio file
     * @return 0 on success, negative value on error
     */
    int playAudioWithFallback(AmB2BCallerSession* session, const string& requested_file);
    
    /**
     * Set the default audio file path
     * @param default_path Path to default audio file
     */
    void setDefaultAudioPath(const string& default_path);
};

#endif /* IVRHandler_h */