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

#include "CallQueueProcessor.h"
#include "AmUtils.h"
#include "log.h"
#include "AmArg.h"
#include "jsonArg.h"
#include <sys/stat.h>
#include <unistd.h>
#include <dirent.h>
#include <fstream>
#include <sstream>
#include <algorithm>

#define CQP_MOD_NAME "call_queue_processor"

CallQueueProcessor::CallQueueProcessor()
    : queueDirectory("./sems_api_queue"), processedSuffix(".processed"), failedSuffix(".failed")
{
    DBG("[%s] CallQueueProcessor constructor called\n", CQP_MOD_NAME);
}

CallQueueProcessor::~CallQueueProcessor()
{
    DBG("[%s] CallQueueProcessor destructor called\n", CQP_MOD_NAME);
}

int CallQueueProcessor::initialize(const string& queue_dir)
{
    queueDirectory = queue_dir;
    
    // Create queue directory if it doesn't exist
    struct stat st;
    if (stat(queueDirectory.c_str(), &st) == -1) {
        INFO("[%s] Creating queue directory: %s\n", CQP_MOD_NAME, queueDirectory.c_str());
        if (mkdir(queueDirectory.c_str(), 0755) == -1) {
            ERROR("[%s] Could not create queue directory: %s\n", CQP_MOD_NAME, queueDirectory.c_str());
            return -1;
        }
    }
    
    DBG("[%s] Queue processor initialized with directory: %s\n", CQP_MOD_NAME, queueDirectory.c_str());
    return 0;
}

int CallQueueProcessor::processQueueFile(const string& filepath)
{
    DBG("[%s] Processing queue file: %s\n", CQP_MOD_NAME, filepath.c_str());
    
    // Read the file content
    string content;
    if (!loadJsonFromFile(filepath, content)) {
        ERROR("[%s] Could not read queue file: %s\n", CQP_MOD_NAME, filepath.c_str());
        markFileProcessed(filepath, false);  // Mark as failed
        return -1;
    }
    
    // Extract call information including IVR parameters
    string destination, destination_party, ivr_audio_file;
    if (!extractCallInfo(content, destination, destination_party, ivr_audio_file)) {
        ERROR("[%s] Could not extract call information from file: %s\n", CQP_MOD_NAME, filepath.c_str());
        markFileProcessed(filepath, false);  // Mark as failed
        return -1;
    }
    
    DBG("[%s] Successfully extracted call info: dest=%s, ivr_audio=%s\n", 
        CQP_MOD_NAME, destination.c_str(), ivr_audio_file.c_str());
    
    // In a real implementation, this would create a call session with the extracted information
    // For now, just log the information
    if (!ivr_audio_file.empty()) {
        DBG("[%s] IVR audio file specified: %s\n", CQP_MOD_NAME, ivr_audio_file.c_str());
    }
    
    // Mark the file as processed successfully
    markFileProcessed(filepath, true);
    
    return 0;
}

bool CallQueueProcessor::loadJsonFromFile(const string& filepath, string& content)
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

int CallQueueProcessor::markFileProcessed(const string& filepath, bool success)
{
    string new_path = filepath + (success ? processedSuffix : failedSuffix);
    if (rename(filepath.c_str(), new_path.c_str()) != 0) {
        ERROR("[%s] Could not rename file: %s -> %s\n", CQP_MOD_NAME, 
              filepath.c_str(), new_path.c_str());
        return -1;
    } else {
        DBG("[%s] File renamed successfully: %s\n", CQP_MOD_NAME, new_path.c_str());
    }
    
    return 0;
}

bool CallQueueProcessor::extractCallInfo(const string& json_content, string& destination, 
                                       string& destination_party, string& ivr_audio_file)
{
    // Parse the content as JSON using SEMS' JSON Arg functions
    AmArg args;
    if (!json2arg(json_content, args)) {
        ERROR("[%s] Could not parse JSON: %s\n", CQP_MOD_NAME, json_content.c_str());
        return false;
    }
    
    try {
        // Extract destination information from the JSON
        if (args.hasMember("destination_party")) {
            destination_party = args["destination_party"].asCStr();
        } else if (args.hasMember("destination")) {
            destination_party = "sip:" + args["destination"].asCStr(); // default
        } else {
            ERROR("[%s] Queue content missing destination_party and destination\n", CQP_MOD_NAME);
            return false;
        }
        
        if (args.hasMember("destination")) {
            destination = args["destination"].asCStr();
        } else if (args.hasMember("phone")) {
            destination = args["phone"].asCStr();
        } else {
            ERROR("[%s] Queue content missing destination\n", CQP_MOD_NAME);
            return false;
        }
        
        // Extract IVR audio file information
        if (args.hasMember("ivr_audio_file")) {
            ivr_audio_file = args["ivr_audio_file"].asCStr();
            DBG("[%s] Found IVR audio file in request: %s\n", CQP_MOD_NAME, ivr_audio_file.c_str());
        } else if (args.hasMember("audio_file")) {
            ivr_audio_file = args["audio_file"].asCStr();
            DBG("[%s] Found alternative audio file in request: %s\n", CQP_MOD_NAME, ivr_audio_file.c_str());
        } else {
            DBG("[%s] No IVR audio file specified in request\n", CQP_MOD_NAME);
            // This is acceptable - IVR is optional
        }
        
        // Ensure the destination is a proper SIP URI
        if (destination.find("sip:") != 0) {
            destination = "sip:" + destination;
        }
        
        DBG("[%s] Parsed destination: party=%s, uri=%s, ivr=%s\n", 
            CQP_MOD_NAME, destination_party.c_str(), destination.c_str(), 
            ivr_audio_file.c_str());
        
    } catch (const std::exception& e) {
        ERROR("[%s] Error extracting call info: %s\n", CQP_MOD_NAME, e.what());
        return false;
    } catch (...) {
        ERROR("[%s] Unknown error extracting call info\n", CQP_MOD_NAME);
        return false;
    }
    
    return true;
}