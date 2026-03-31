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

#include "IVRHandler.h"
#include "AmMediaProcessor.h"
#include "AmUtils.h"
#include "log.h"
#include <fstream>

#define IVR_MOD_NAME "ivr_handler"

IVRHandler::IVRHandler() 
    : defaultAudioPath(""), configFile("")
{
    DBG("[%s] IVRHandler constructor called\n", IVR_MOD_NAME);
}

IVRHandler::~IVRHandler()
{
    DBG("[%s] IVRHandler destructor called\n", IVR_MOD_NAME);
}

int IVRHandler::initialize(const string& config_file)
{
    DBG("[%s] Initializing IVR handler with config: %s\n", IVR_MOD_NAME, config_file.c_str());
    
    configFile = config_file;
    
    // Load configuration
    AmConfigReader cfg;
    if(cfg.loadFile(configFile)) {
        WARN("[%s] Could not load IVR configuration file %s, using defaults\n", 
             IVR_MOD_NAME, config_file.c_str());
        // Use a default path if config file is not found
        defaultAudioPath = "./default_ivr.wav";
        return 0;
    }
    
    // Read default audio file path from configuration
    defaultAudioPath = cfg.getParameter("default_audio_file", "./default_ivr.wav");
    string audio_path = cfg.getParameter("audio_path", "./audio/");
    
    DBG("[%s] Configuration loaded: default_audio_file=%s, audio_path=%s\n", 
        IVR_MOD_NAME, defaultAudioPath.c_str(), audio_path.c_str());
    
    // Ensure default audio file path is properly formatted
    if(defaultAudioPath[0] != '/' && defaultAudioPath.find("./") != 0 && defaultAudioPath.find("../") != 0) {
        defaultAudioPath = audio_path + defaultAudioPath;
    }
    
    return 0;
}

int IVRHandler::loadAudioFile(const string& file_path)
{
    DBG("[%s] Loading audio file: %s\n", IVR_MOD_NAME, file_path.c_str());
    
    // Check if file exists first
    if (!audioFileExists(file_path)) {
        ERROR("[%s] Audio file does not exist: %s\n", IVR_MOD_NAME, file_path.c_str());
        return -1;
    }
    
    // Close any previously opened file
    wav_file.close();
    
    // Open the new audio file
    if(wav_file.open(file_path, AmAudioFile::Read)) {
        ERROR("[%s] Cannot open audio file: %s\n", IVR_MOD_NAME, file_path.c_str());
        return -1;
    }
    
    DBG("[%s] Successfully loaded audio file: %s\n", IVR_MOD_NAME, file_path.c_str());
    return 0;
}

int IVRHandler::playAudio(AmB2BCallerSession* session)
{
    if (!session) {
        ERROR("[%s] Invalid session pointer\n", IVR_MOD_NAME);
        return -1;
    }
    
    DBG("[%s] Attempting to play audio in session\n", IVR_MOD_NAME);
    
    try {
        // Set the audio file as output for the session
        session->setOutput(&wav_file);
        
        DBG("[%s] Audio set as output for session\n", IVR_MOD_NAME);
        return 0;
    } catch (const std::exception& e) {
        ERROR("[%s] Exception while setting audio output: %s\n", IVR_MOD_NAME, e.what());
        return -1;
    } catch (...) {
        ERROR("[%s] Unknown exception while setting audio output\n", IVR_MOD_NAME);
        return -1;
    }
}

bool IVRHandler::audioFileExists(const string& file_path)
{
    return file_exists(file_path);
}

string IVRHandler::getDefaultAudioFile()
{
    return defaultAudioPath;
}

int IVRHandler::playAudioWithFallback(AmB2BCallerSession* session, const string& requested_file)
{
    if (!session) {
        ERROR("[%s] Invalid session pointer\n", IVR_MOD_NAME);
        return -1;
    }
    
    DBG("[%s] Attempting to play requested file: %s\n", IVR_MOD_NAME, requested_file.c_str());
    
    // First try to load and play the requested file
    if (requested_file.empty() || loadAudioFile(requested_file) != 0) {
        // If the requested file doesn't exist or fails to load, try the default
        WARN("[%s] Requested audio file not found or failed to load: %s, trying default: %s\n", 
             IVR_MOD_NAME, requested_file.c_str(), defaultAudioPath.c_str());
        
        if (loadAudioFile(defaultAudioPath) != 0) {
            ERROR("[%s] Default audio file also not found: %s\n", IVR_MOD_NAME, defaultAudioPath.c_str());
            return -1;
        }
    }
    
    // Play the loaded audio file
    return playAudio(session);
}

void IVRHandler::setDefaultAudioPath(const string& default_path)
{
    defaultAudioPath = default_path;
    DBG("[%s] Default audio path set to: %s\n", IVR_MOD_NAME, default_path.c_str());
}