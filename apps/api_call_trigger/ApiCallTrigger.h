#ifndef ApiCallTrigger_h
#define ApiCallTrigger_h

#include "AmSession.h"
#include "AmB2BSession.h"
#include "AmConfigReader.h"
#include "AmPlugIn.h"
#include "AmApi.h"
#include "log.h"
#include "AmArg.h"
#include "jsonArg.h"  // Using SEMS' built-in JSON handling
#include <thread>
#include <mutex>
#include <chrono>
#include <map>
#include <string>
#include <queue>
#include <fstream>
#include <streambuf>

// Forward declaration to avoid circular dependencies
class IVRHandler;

class ApiCallTriggerCalleeSession : public AmB2BCalleeSession
{
private:
    string ivr_audio_file;
    IVRHandler* ivr_handler;

public:
    ApiCallTriggerCalleeSession(const AmB2BCallerSession* caller, const string& audio_file);
    ~ApiCallTriggerCalleeSession();

    void onSessionStart();
};

using std::string;

/**
 * @file ApiCallTrigger.h
 * @brief SEMS application module for triggering outbound SIP calls from API requests
 *
 * This module monitors a queue directory for new call requests and initiates
 * outbound SIP calls based on the information in the queue files.
 */

/**
 * @class ApiCallTriggerSession
 * @brief Session class that handles the outbound call
 */
class ApiCallTriggerSession : public AmB2BCallerSession
{
private:
    string dest_uri;
    string dest_party;
    string queue_filepath; // Path to the queue file being processed
    string ivr_audio_file; // Path to IVR audio file to be played during the call
    int retry_count;
    int max_retries;
    int call_timeout_sec;
    bool timer_running;
    
    // Timer ID for call timeout
    static const int CALL_TIMEOUT_TIMER = 1;
    
private:
    IVRHandler* ivr_handler; // IVR handler for audio playback
    
public:
    ApiCallTriggerSession(const string& dest_party, const string& dest_uri, const string& queue_filepath);
    ~ApiCallTriggerSession();

    // Initialize with timeout and retry settings
    void initializeSettings(int timeout_sec, int max_retries);
    
    // Set IVR audio file path
    void setIvrAudioFile(const string& audio_file);
    
    // Get IVR audio file path
    string getIvrAudioFile() const;
    
    // Initialize IVR handler
    int initializeIvrHandler();
    
    // Overridden methods
    void onStart();
    void onInvite(const AmSipRequest& req);
    void onSessionStart();
    void process(AmEvent* event);
    void connectCallee(const string& remote_party, const string& remote_uri, bool relayed_invite = false);
    void prepareCallerDialog();
    AmB2BCalleeSession* newCalleeSession() override;
    
    // Call state handling
    void onInvite2xx(const AmSipReply& reply);
    void onCancel(const AmSipRequest& req);
    void onBye(const AmSipRequest& req);
    void onSipRequest(const AmSipRequest& req);
    void onSipReply(const AmSipRequest& req, const AmSipReply& reply, AmBasicSipDialog::Status old_dlg_status);
    void onSystemEvent(AmSystemEvent* ev);
    void onB2BEvent(B2BEvent* ev);
    
    // Timer handling for timeouts
    void onTimer(int timer_id);
};

/**
 * @class ApiCallTrigger
 * @brief Main application module that monitors the queue and creates call sessions
 */
class ApiCallTrigger
  : public AmSessionFactory,
    public AmDynInvoke,
    public AmDynInvokeFactory
{
private:
    static ApiCallTrigger* _instance;
    std::thread queue_monitor_thread;
    std::mutex queue_mutex;
    bool should_stop;
    string queue_directory;
    int poll_interval_ms;
    std::queue<string> processed_files;
    
    void queueMonitorLoop();
    void processQueueDirectory();
    void processQueueFile(const string& filepath);
    bool loadJsonFromFile(const string& filepath, string& content);
    void markFileAsProcessed(const string& filepath);
    void markFileAsFailed(const string& filepath);

public:
    ApiCallTrigger(const string& _app_name);
    ~ApiCallTrigger();
    
    static ApiCallTrigger* instance();
    AmDynInvoke* getInstance() override { return this; }
    
    int onLoad();
    void onUnload();

    AmSession* onInvite(const AmSipRequest& req, const string& app_name,
                        const std::map<string, string>& app_params);
    AmSession* onInvite(const AmSipRequest& req, const string& app_name,
                        AmArg& session_params);
    
    void invoke(const string& method, const AmArg& args, AmArg& ret);
    int configure(const string& config);
    int reconfigure(const string& config);
};

#endif /* ApiCallTrigger_h */
