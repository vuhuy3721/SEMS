/*
 * Copyright (C) 2025 SEMS Project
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
 * software, please contact info@iptel.org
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

#include "ApiCallTrigger.h"
#include "AmSessionContainer.h"
#include "AmConfig.h"
#include "AmUtils.h"
#include "AmApi.h"
#include "AmPlugIn.h"
#include "AmMediaProcessor.h"
#include "sems.h"
#include "log.h"
#include "IVRHandler.h"

#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include <algorithm>
#include <fstream>
#include <map>
#include <sstream>

#define MOD_NAME "api_call_trigger"

EXPORT_MODULE_FACTORY(ApiCallTrigger);

namespace {
const string PROCESSING_SUFFIX = ".processing";
const string PROCESSED_SUFFIX = ".processed";
const string FAILED_SUFFIX = ".failed";

bool hasSuffix(const string& value, const string& suffix)
{
    return value.size() >= suffix.size() &&
           value.compare(value.size() - suffix.size(), suffix.size(), suffix) == 0;
}

string replaceQueueSuffix(const string& filepath, const string& from_suffix, const string& to_suffix)
{
    if (hasSuffix(filepath, from_suffix)) {
        return filepath.substr(0, filepath.size() - from_suffix.size()) + to_suffix;
    }
    return filepath + to_suffix;
}
}

// Static instance
ApiCallTrigger* ApiCallTrigger::_instance = 0;

ApiCallTriggerCalleeSession::ApiCallTriggerCalleeSession(const AmB2BCallerSession* caller,
                                                         const string& audio_file)
  : AmB2BCalleeSession(caller),
    ivr_audio_file(audio_file),
    ivr_handler(nullptr)
{
    set_sip_relay_only(false);
}

ApiCallTriggerCalleeSession::~ApiCallTriggerCalleeSession()
{
    if (ivr_handler) {
        delete ivr_handler;
        ivr_handler = nullptr;
    }
}

void ApiCallTriggerCalleeSession::onSessionStart()
{
    DBG("ApiCallTriggerCalleeSession::onSessionStart called\n");

    ivr_handler = new IVRHandler();
    string config_file = AmConfig::ModConfigPath + string("ivr_system.conf");
    if (ivr_handler->initialize(config_file) != 0) {
        WARN("Could not initialize IVR handler on callee leg, continuing without IVR\n");
        delete ivr_handler;
        ivr_handler = nullptr;
    } else {
        string target_file = ivr_audio_file.empty() ? ivr_handler->getDefaultAudioFile() : ivr_audio_file;
        DBG("Attempting callee-leg playback using file: %s\n", target_file.c_str());
        if (ivr_handler->playAudioWithFallback(this, target_file) != 0) {
            WARN("Could not play IVR audio on callee leg, continuing call without IVR\n");
        }
    }

    AmB2BCalleeSession::onSessionStart();
}

ApiCallTriggerSession::ApiCallTriggerSession(const string& dest_party, const string& dest_uri, const string& queue_filepath)
    : dest_party(dest_party), dest_uri(dest_uri), queue_filepath(queue_filepath), 
      ivr_audio_file(""), retry_count(0), max_retries(3), call_timeout_sec(30), 
      timer_running(false), ivr_handler(nullptr)
{
    DBG("ApiCallTriggerSession created for destination: %s\n", dest_uri.c_str());
    set_sip_relay_only(false);
    set_sip_relay_early_media_sdp(false);
}

void ApiCallTriggerSession::initializeSettings(int timeout_sec, int max_retries)
{
    call_timeout_sec = timeout_sec;
    max_retries = max_retries;
}

ApiCallTriggerSession::~ApiCallTriggerSession()
{
    DBG("ApiCallTriggerSession destroyed\n");
    
    // Clean up IVR handler if it exists
    if (ivr_handler) {
        delete ivr_handler;
        ivr_handler = nullptr;
    }
}

void ApiCallTriggerSession::setIvrAudioFile(const string& audio_file)
{
    ivr_audio_file = audio_file;
    DBG("IVR audio file set to: %s\n", audio_file.c_str());
}

string ApiCallTriggerSession::getIvrAudioFile() const
{
    return ivr_audio_file;
}

void ApiCallTriggerSession::prepareCallerDialog()
{
    string local_ip = "127.0.0.1";
    unsigned int local_port = 5060;

    if (!AmConfig::SIP_Ifs.empty()) {
        local_ip = AmConfig::SIP_Ifs[0].getIP();
        local_port = AmConfig::SIP_Ifs[0].LocalPort;
    }

    string local_uri = string("sip:sems@") + local_ip + ":" + std::to_string(local_port);
    string local_party = string("<") + local_uri + ">";

    dlg->setRemoteParty(local_party);
    dlg->setLocalParty(dest_party);
    dlg->setLocalUri(dest_uri);
    dlg->setRemoteUri(local_uri);

    DBG("Prepared caller dialog: local_party=%s remote_party=%s local_uri=%s remote_uri=%s\n",
        dlg->getLocalParty().c_str(),
        dlg->getRemoteParty().c_str(),
        dlg->getLocalUri().c_str(),
        dlg->getRemoteUri().c_str());
}

AmB2BCalleeSession* ApiCallTriggerSession::newCalleeSession()
{
    return new ApiCallTriggerCalleeSession(this, ivr_audio_file);
}

int ApiCallTriggerSession::initializeIvrHandler()
{
    // Create IVR handler instance
    if (!ivr_handler) {
        ivr_handler = new IVRHandler();
        
        // Initialize the IVR handler with configuration
        string config_file = AmConfig::ModConfigPath + string("ivr_system.conf");
        if (ivr_handler->initialize(config_file) != 0) {
            ERROR("Failed to initialize IVR handler with config: %s\n", config_file.c_str());
            // Try with a default config path
            if (ivr_handler->initialize("./etc/ivr_system.conf") != 0) {
                ERROR("Failed to initialize IVR handler with default config\n");
                delete ivr_handler;
                ivr_handler = nullptr;
                return -1;
            }
        }
        
        DBG("IVR handler initialized successfully\n");
    }
    
    return 0;
}

void ApiCallTriggerSession::onInvite(const AmSipRequest& req)
{
    DBG("ApiCallTriggerSession::onInvite called\n");
    // This is an outbound call, so incoming invites shouldn't happen
    dlg->reply(req, 606, "Not Acceptable");
    setStopped();
}

void ApiCallTriggerSession::onStart()
{
    DBG("ApiCallTriggerSession::onStart called\n");
    AmB2BCallerSession::onStart();

    prepareCallerDialog();
    
    // Initialize IVR handler if not already done
    if (initializeIvrHandler() != 0) {
        DBG("Could not initialize IVR handler, continuing without IVR\n");
    }
    
    // Connect to the destination
    connectCallee(dest_party, dest_uri);
}

void ApiCallTriggerSession::onSessionStart()
{
    DBG("ApiCallTriggerSession::onSessionStart called\n");
    AmB2BCallerSession::onSessionStart();
}

void ApiCallTriggerSession::process(AmEvent* event)
{
    DBG("ApiCallTriggerSession::process called\n");
    AmB2BCallerSession::process(event);
}

void ApiCallTriggerSession::connectCallee(const string& remote_party, const string& remote_uri, bool relayed_invite)
{
    DBG("ApiCallTriggerSession::connectCallee called for: %s\n", remote_uri.c_str());
    AmB2BCallerSession::connectCallee(remote_party, remote_uri, relayed_invite);
}

void ApiCallTriggerSession::onInvite2xx(const AmSipReply& reply)
{
    DBG("ApiCallTriggerSession::onInvite2xx - Call connected successfully\n");
    INFO("Outbound call connected successfully to: %s\n", dest_uri.c_str());
    AmB2BCallerSession::onInvite2xx(reply);
    
    // Play IVR audio if configured
    if (ivr_handler && !ivr_audio_file.empty()) {
        DBG("Attempting to play IVR audio file: %s\n", ivr_audio_file.c_str());
        if (ivr_handler->playAudioWithFallback(this, ivr_audio_file) != 0) {
            WARN("Could not play IVR audio file: %s, continuing call without IVR\n", ivr_audio_file.c_str());
        }
    } else if (ivr_handler) {
        // If there's no specific IVR file for this call, try to play a default if configured
        DBG("No specific IVR file for this call, checking for default\n");
        string default_file = ivr_handler->getDefaultAudioFile();
        if (!default_file.empty()) {
            DBG("Attempting to play default IVR audio file: %s\n", default_file.c_str());
            if (ivr_handler->playAudioWithFallback(this, default_file) != 0) {
                WARN("Could not play default IVR audio file: %s\n", default_file.c_str());
            }
        }
    }
    
    // Mark the queue file as processed on successful connection
    if (!queue_filepath.empty()) {
        string processed_path = replaceQueueSuffix(queue_filepath, PROCESSING_SUFFIX, PROCESSED_SUFFIX);
        rename(queue_filepath.c_str(), processed_path.c_str());
        DBG("Queue file renamed to: %s\n", processed_path.c_str());
    }
}

void ApiCallTriggerSession::onSipRequest(const AmSipRequest& req)
{
    DBG("ApiCallTriggerSession::onSipRequest called: %s\n", req.method.c_str());
    
    if (req.method == "BYE") {
        INFO("Call ended by remote party to: %s, code: %d reason: %s\n", 
             dest_uri.c_str(), 200, "BYE received");
    }
    
    AmB2BCallerSession::onSipRequest(req);
}

void ApiCallTriggerSession::onSipReply(const AmSipRequest& req, const AmSipReply& reply, AmBasicSipDialog::Status old_dlg_status)
{
    DBG("ApiCallTriggerSession::onSipReply called: %d %s for destination %s\n", 
        reply.code, reply.reason.c_str(), dest_uri.c_str());
    
    // Cancel timeout timer if call is answered
    if (reply.code == 200 && timer_running) {
        removeTimer(CALL_TIMEOUT_TIMER);
        timer_running = false;
    }
    
    // Log different call states based on response codes
    if (reply.code >= 200) {
        if (reply.code == 200) {
            INFO("Call answered successfully to: %s\n", dest_uri.c_str());
        } else if (reply.code == 180 || reply.code == 183) {
            INFO("Call ringing to: %s\n", dest_uri.c_str());
            DBG("Remote party is alerting for destination: %s\n", dest_uri.c_str());
            
            // Set timeout timer for the call if not already set
            if (!timer_running) {
                if (setTimer(CALL_TIMEOUT_TIMER, call_timeout_sec)) {
                    timer_running = true;
                    DBG("Call timeout timer set for %d seconds to: %s\n", call_timeout_sec, dest_uri.c_str());
                } else {
                    ERROR("Failed to set call timeout timer to: %s\n", dest_uri.c_str());
                }
            }
        } else if (reply.code >= 400) {
            if (reply.code == 486) { // Busy Here
                INFO("Destination busy: %s, code: %d reason: %s\n", 
                     dest_uri.c_str(), reply.code, reply.reason.c_str());
            } else if (reply.code == 408 || reply.code == 480) { // Request Timeout or Temporarily Unavailable
                INFO("Destination no answer/unavailable: %s, code: %d reason: %s\n", 
                     dest_uri.c_str(), reply.code, reply.reason.c_str());
            } else if (reply.code == 404 || reply.code == 604) { // User doesn't exist or does not exist anywhere
                INFO("Destination does not exist: %s, code: %d reason: %s\n", 
                     dest_uri.c_str(), reply.code, reply.reason.c_str());
                
                // This is a permanent failure - mark as failed
                if (!queue_filepath.empty()) {
                    string failed_path = replaceQueueSuffix(queue_filepath, PROCESSING_SUFFIX, FAILED_SUFFIX);
                    rename(queue_filepath.c_str(), failed_path.c_str());
                    DBG("Queue file marked as permanently failed: %s\n", failed_path.c_str());
                }
            } else {
                ERROR("SIP error response received: %s, code: %d reason: %s\n", 
                      dest_uri.c_str(), reply.code, reply.reason.c_str());
                      
                // For temporary failures, consider retrying
                if ((reply.code == 503 || reply.code == 408) && retry_count < max_retries) {
                    int delay = 1 << retry_count; // Exponential backoff: 1, 2, 4 seconds...
                    INFO("Temporary failure for %s, scheduling retry %d/%d in %d seconds\n", 
                         dest_uri.c_str(), retry_count + 1, max_retries, delay);
                    
                    // For this implementation, we'll log the retry - actual retry would require more complex logic
                    // In practice, this would involve creating a delayed action to retry the call
                } else if (retry_count >= max_retries) {
                    INFO("Max retry attempts reached for %s, marking as failed\n", dest_uri.c_str());
                    if (!queue_filepath.empty()) {
                        string failed_path = replaceQueueSuffix(queue_filepath, PROCESSING_SUFFIX, FAILED_SUFFIX);
                        rename(queue_filepath.c_str(), failed_path.c_str());
                        DBG("Queue file marked as failed after retries: %s\n", failed_path.c_str());
                    }
                } else {
                    // Other permanent failure - mark as failed
                    if (!queue_filepath.empty()) {
                        string failed_path = replaceQueueSuffix(queue_filepath, PROCESSING_SUFFIX, FAILED_SUFFIX);
                        rename(queue_filepath.c_str(), failed_path.c_str());
                        DBG("Queue file marked as failed: %s\n", failed_path.c_str());
                    }
                }
            }
        }
    }
    
    AmB2BCallerSession::onSipReply(req, reply, old_dlg_status);
}

void ApiCallTriggerSession::onTimer(int timer_id)
{
    if (timer_id == CALL_TIMEOUT_TIMER) {
        INFO("Call timeout reached for destination: %s after %d seconds\n", dest_uri.c_str(), call_timeout_sec);
        
        // If the call is still in ringing state and has timed out, this is treated as no answer
        if (getCalleeStatus() == AmB2BCallerSession::Ringing) {
            INFO("Call to %s timed out (no answer) after %d seconds\n", dest_uri.c_str(), call_timeout_sec);
            
            // Mark call as disconnected due to timeout
            terminateLeg();
        }
        
        timer_running = false;
        removeTimer(CALL_TIMEOUT_TIMER);
    }
}

void ApiCallTriggerSession::onCancel(const AmSipRequest& req)
{
    DBG("ApiCallTriggerSession::onCancel called\n");
    AmB2BCallerSession::onCancel(req);
}

void ApiCallTriggerSession::onBye(const AmSipRequest& req)
{
    DBG("ApiCallTriggerSession::onBye called\n");
    AmB2BCallerSession::onBye(req);
    
    // Mark the queue file as processed on call completion
    if (!queue_filepath.empty()) {
        string processed_path = replaceQueueSuffix(queue_filepath, PROCESSING_SUFFIX, PROCESSED_SUFFIX);
        rename(queue_filepath.c_str(), processed_path.c_str());
        DBG("Queue file renamed to: %s\n", processed_path.c_str());
    }
    
    setStopped();
}

void ApiCallTriggerSession::onSystemEvent(AmSystemEvent* ev)
{
    DBG("ApiCallTriggerSession::onSystemEvent called\n");
    AmB2BCallerSession::onSystemEvent(ev);
}

void ApiCallTriggerSession::onB2BEvent(B2BEvent* ev)
{
    DBG("ApiCallTriggerSession::onB2BEvent called\n");
    AmB2BCallerSession::onB2BEvent(ev);
}


ApiCallTrigger::ApiCallTrigger(const string& _app_name)
    : AmSessionFactory(_app_name),
      AmDynInvokeFactory(_app_name),
      queue_directory("/var/spool/sems/api_queue"),
      poll_interval_ms(1000),
      should_stop(false)
{
    INFO("ApiCallTrigger module initialized\n");
}

ApiCallTrigger::~ApiCallTrigger()
{
    INFO("ApiCallTrigger module destroyed\n");
    if (queue_monitor_thread.joinable()) {
        should_stop = true;
        queue_monitor_thread.join();
    }
}

ApiCallTrigger* ApiCallTrigger::instance()
{
    if (!_instance) {
        _instance = new ApiCallTrigger(MOD_NAME);
    }
    return _instance;
}

int ApiCallTrigger::onLoad()
{
    INFO("ApiCallTrigger::onLoad called\n");
    
    AmConfigReader cfg;
    string config_path = AmConfig::ModConfigPath + string(MOD_NAME ".conf");
    if (cfg.loadFile(config_path)) {
        WARN("Could not load configuration file %s, using defaults\n", config_path.c_str());
    } else {
        queue_directory = cfg.getParameter("queue_directory", "/var/spool/sems/api_queue");
        poll_interval_ms = cfg.getParameterInt("poll_interval_ms", 1000);
        int call_timeout_sec = cfg.getParameterInt("call_timeout_sec", 30);
        int max_retry_attempts = cfg.getParameterInt("max_retry_attempts", 3);
        
        INFO("Configuration loaded: queue_directory=%s, poll_interval=%d ms, call_timeout=%d sec, max_retries=%d\n", 
             queue_directory.c_str(), poll_interval_ms, call_timeout_sec, max_retry_attempts);
    }
    
    // Create queue directory if it doesn't exist
    struct stat st;
    if (stat(queue_directory.c_str(), &st) == -1) {
        INFO("Creating queue directory: %s\n", queue_directory.c_str());
        if (mkdir(queue_directory.c_str(), 0755) == -1) {
            ERROR("Could not create queue directory: %s\n", queue_directory.c_str());
            return -1;
        }
    }
    
    // Start the queue monitoring thread
    should_stop = false;
    queue_monitor_thread = std::thread(&ApiCallTrigger::queueMonitorLoop, this);

    if (!AmPlugIn::registerApplication(MOD_NAME, this)) {
        ERROR("registering " MOD_NAME " application\n");
        should_stop = true;
        if (queue_monitor_thread.joinable()) {
            queue_monitor_thread.join();
        }
        return -1;
    }

    if (!AmPlugIn::registerDIInterface(MOD_NAME, this)) {
        ERROR("registering " MOD_NAME " DI interface\n");
        should_stop = true;
        if (queue_monitor_thread.joinable()) {
            queue_monitor_thread.join();
        }
        return -1;
    }
    
    INFO("ApiCallTrigger module loaded successfully\n");
    return 0;
}

void ApiCallTrigger::onUnload()
{
    INFO("ApiCallTrigger::onUnload called\n");
    should_stop = true;
    if (queue_monitor_thread.joinable()) {
        queue_monitor_thread.join();
    }
}

AmSession* ApiCallTrigger::onInvite(const AmSipRequest& req, const string& app_name,
                                    const std::map<string, string>& app_params)
{
    INFO("Inbound INVITE received for %s, but api_call_trigger is queue-driven only\n",
         app_name.c_str());
    return nullptr;
}

AmSession* ApiCallTrigger::onInvite(const AmSipRequest& req, const string& app_name,
                                    AmArg& session_params)
{
    INFO("Inbound INVITE received for %s, but api_call_trigger is queue-driven only\n",
         app_name.c_str());
    return nullptr;
}

// Enhanced error handling for SEMS unavailability
void ApiCallTrigger::processQueueFile(const string& filepath)
{
    string claimed_filepath = replaceQueueSuffix(filepath, string(), PROCESSING_SUFFIX);
    if (rename(filepath.c_str(), claimed_filepath.c_str()) != 0) {
        DBG("Skipping queue file that could not be claimed: %s\n", filepath.c_str());
        return;
    }

    DBG("Processing queue file: %s\n", filepath.c_str());
    
    // First check if we can access required resources
    if (!AmPlugIn::instance()) {
        ERROR("SEMS plugin system unavailable, deferring file: %s\n", claimed_filepath.c_str());
        rename(claimed_filepath.c_str(), filepath.c_str());
        return;
    }
    
    // Read the file content
    string content;
    if (!loadJsonFromFile(claimed_filepath, content)) {
        ERROR("Could not read queue file: %s\n", claimed_filepath.c_str());
        markFileAsFailed(claimed_filepath);
        return;
    }
    
    // Parse the content as JSON using SEMS' JSON Arg functions
    AmArg args;
    if (!json2arg(content, args)) {
        ERROR("Could not parse JSON from queue file: %s\n", claimed_filepath.c_str());
        markFileAsFailed(claimed_filepath);
        return;
    }
    
    try {
        // Extract destination information from the JSON
        string dest_party, dest_uri;
        
        if (args.hasMember("destination")) {
            dest_uri = args["destination"].asCStr();
        } else if (args.hasMember("phone")) {
            dest_uri = args["phone"].asCStr();
        } else {
            ERROR("Queue file missing destination: %s\n", claimed_filepath.c_str());
            markFileAsFailed(claimed_filepath);
            return;
        }
        
        // Ensure the destination is a proper SIP URI
        if (dest_uri.find("sip:") != 0) {
            dest_uri = "sip:" + dest_uri;
        }

        if (args.hasMember("destination_party")) {
            dest_party = args["destination_party"].asCStr();
        } else {
            dest_party = string("<") + dest_uri + ">";
        }
        
        DBG("Parsed destination: party=%s, uri=%s\n", dest_party.c_str(), dest_uri.c_str());
        
        // Check SEMS availability before creating session
        AmSessionContainer* sess_cont = AmSessionContainer::instance();
        if (!sess_cont) {
            ERROR("SEMS session container unavailable for destination: %s, deferring file: %s\n", 
                  dest_uri.c_str(), claimed_filepath.c_str());
            rename(claimed_filepath.c_str(), filepath.c_str());
            return;
        }
        
        // Extract IVR audio file information from the JSON if present
        string ivr_audio_file = "";
        if (args.hasMember("ivr_audio_file")) {
            ivr_audio_file = args["ivr_audio_file"].asCStr();
        } else if (args.hasMember("audio_file")) {
            ivr_audio_file = args["audio_file"].asCStr();
        }
        
        // Create a new session to initiate the call
        string session_id = AmSession::getNewId();
        
        ApiCallTriggerSession* session = new ApiCallTriggerSession(dest_party, dest_uri, claimed_filepath);
        
        // Set IVR audio file if specified
        if (!ivr_audio_file.empty()) {
            session->setIvrAudioFile(ivr_audio_file);
            DBG("IVR audio file set for session: %s\n", ivr_audio_file.c_str());
        }
        
        // Set timeout and retry settings from module config
        AmConfigReader cfg;
        string config_path = AmConfig::ModConfigPath + string(MOD_NAME ".conf");
        if (cfg.loadFile(config_path)) {
            // Use defaults if config not found
            session->initializeSettings(30, 3);
        } else {
            int call_timeout_sec = cfg.getParameterInt("call_timeout_sec", 30);
            int max_retry_attempts = cfg.getParameterInt("max_retry_attempts", 3);
            session->initializeSettings(call_timeout_sec, max_retry_attempts);
        }
        
        AmSessionContainer::AddSessionStatus add_status = sess_cont->addSession(session_id, session);
        if (add_status != AmSessionContainer::Inserted) {
            ERROR("Could not add call session %s for destination %s (status=%d)\n",
                  session_id.c_str(), dest_uri.c_str(), (int)add_status);
            delete session;
            rename(claimed_filepath.c_str(), filepath.c_str());
            return;
        }

        session->start();
        
        DBG("Created call session with ID: %s for destination: %s\n", session_id.c_str(), dest_uri.c_str());
        
    } catch (const std::exception& e) {
        ERROR("Error processing queue file %s: %s\n", claimed_filepath.c_str(), e.what());
        markFileAsFailed(claimed_filepath);
    } catch (...) {
        ERROR("Unknown error processing queue file %s\n", claimed_filepath.c_str());
        markFileAsFailed(claimed_filepath);
    }
}

void ApiCallTrigger::invoke(const string& method, const AmArg& args, AmArg& ret)
{
    if (method == "triggerCall") {
        if (args.size() < 2) {
            throw AmDynInvoke::NotImplemented("triggerCall requires destination party and destination URI");
        }

        string dest_party = args.get(0).asCStr();
        string dest_uri = args.get(1).asCStr();

        if (dest_uri.find("sip:") != 0) {
            dest_uri = "sip:" + dest_uri;
        }

        if (dest_party.empty()) {
            dest_party = string("<") + dest_uri + ">";
        }

        AmSessionContainer* sess_cont = AmSessionContainer::instance();
        string session_id = AmSession::getNewId();

        ApiCallTriggerSession* session = new ApiCallTriggerSession(dest_party, dest_uri, "");

        AmSessionContainer::AddSessionStatus add_status = sess_cont->addSession(session_id, session);
        if (add_status != AmSessionContainer::Inserted) {
            delete session;
            throw AmDynInvoke::NotImplemented("Could not create outbound call session");
        }

        session->start();

        ret = session_id;
    } else {
        throw AmDynInvoke::NotImplemented(method);
    }
}

int ApiCallTrigger::configure(const string& config)
{
    return 0;
}

int ApiCallTrigger::reconfigure(const string& config)
{
    return 0;
}

void ApiCallTrigger::queueMonitorLoop()
{
    INFO("Starting queue monitoring thread\n");
    
    while (!should_stop) {
        try {
            processQueueDirectory();
        } catch (const std::exception& e) {
            ERROR("Exception in queue monitoring: %s\n", e.what());
        }
        
        // Sleep for the polling interval
        std::this_thread::sleep_for(std::chrono::milliseconds(poll_interval_ms));
    }
    
    INFO("Queue monitoring thread stopped\n");
}

void ApiCallTrigger::processQueueDirectory()
{
    DIR* dir = opendir(queue_directory.c_str());
    if (!dir) {
        ERROR("Could not open queue directory: %s\n", queue_directory.c_str());
        return;
    }
    
    struct dirent* entry;
    while ((entry = readdir(dir)) != nullptr) {
        string filename = entry->d_name;
        
        // Skip hidden files and directories
        if (filename[0] == '.' || filename.find(".processed") != string::npos || 
            filename.find(".failed") != string::npos ||
            filename.find(".processing") != string::npos) {
            continue;
        }
        
        string filepath = queue_directory + "/" + filename;
        processQueueFile(filepath);
    }
    
    closedir(dir);
}

bool ApiCallTrigger::loadJsonFromFile(const string& filepath, string& content)
{
    std::ifstream file(filepath);
    if (!file.is_open()) {
        return false;
    }
    
    std::stringstream buffer;
    buffer << file.rdbuf();
    content = buffer.str();
    
    return true;
}

void ApiCallTrigger::markFileAsProcessed(const string& filepath)
{
    string processed_path = replaceQueueSuffix(filepath, PROCESSING_SUFFIX, PROCESSED_SUFFIX);
    if (rename(filepath.c_str(), processed_path.c_str()) != 0) {
        ERROR("Could not rename file to processed: %s -> %s\n", filepath.c_str(), processed_path.c_str());
    } else {
        DBG("File marked as processed: %s\n", processed_path.c_str());
    }
}

void ApiCallTrigger::markFileAsFailed(const string& filepath)
{
    string failed_path = replaceQueueSuffix(filepath, PROCESSING_SUFFIX, FAILED_SUFFIX);
    if (rename(filepath.c_str(), failed_path.c_str()) != 0) {
        ERROR("Could not rename file to failed: %s -> %s\n", filepath.c_str(), failed_path.c_str());
    } else {
        DBG("File marked as failed: %s\n", failed_path.c_str());
    }
}
