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

#ifndef _HEALTH_CHECKER_H_
#define _HEALTH_CHECKER_H_

#include <string>
#include <map>
#include <mutex>

struct HealthStatus {
    bool healthy;
    std::string message;
    long response_time_ms;
};

/**
 * @brief Health Checker for verifying system component status
 * 
 * Implements checks for API layer availability and responsiveness, 
 * SEMS core availability and call processing capability, 
 * and queue directory accessibility.
 */
class HealthChecker {
public:
    HealthChecker();
    ~HealthChecker();

    // Singleton instance
    static HealthChecker* instance();

    // Health check methods for different components
    HealthStatus checkApiLayer();
    HealthStatus checkSemsCore();
    HealthStatus checkQueueDirectory();
    HealthStatus checkFileSystemAccess();
    
    // Comprehensive health check that checks all components
    std::map<std::string, HealthStatus> checkAllComponents();

    // Get overall system health status
    HealthStatus getOverallHealth();

private:
    static HealthChecker* _instance;
    static std::mutex _mutex;
    
    // Configuration settings
    std::string queue_directory_path_;
};

#endif // _HEALTH_CHECKER_H_