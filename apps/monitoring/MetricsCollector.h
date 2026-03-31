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

#ifndef _METRICS_COLLECTOR_H_
#define _METRICS_COLLECTOR_H_

#include <atomic>
#include <mutex>
#include <string>
#include <map>
#include <memory>

/**
 * @brief Metrics Collector for monitoring call statistics
 * 
 * Implements counters for total calls, successful calls, failed calls, busy calls, no-answer calls
 * and gauges for current active calls, average call duration, API request rate
 */
class MetricsCollector {
public:
    MetricsCollector();
    ~MetricsCollector();

    // Singleton instance
    static MetricsCollector* instance();

    // Counters - increment methods
    void incrementTotalCalls();
    void incrementSuccessfulCalls();
    void incrementFailedCalls();
    void incrementBusyCalls();
    void incrementNoAnswerCalls();
    
    // Counter setters (for external updates)
    void setTotalCalls(long value);
    void setSuccessfulCalls(long value);
    void setFailedCalls(long value);
    void setBusyCalls(long value);
    void setNoAnswerCalls(long value);

    // Gauges - getters and setters
    void setCurrentActiveCalls(long value);
    long getCurrentActiveCalls();
    
    void setAverageCallDuration(double value);
    double getAverageCallDuration();
    
    void setApiRequestRate(double value);
    double getApiRequestRate();

    // Get all metrics as JSON string
    std::string getMetricsAsJson();

    // Reset all metrics
    void resetMetrics();

private:
    static std::unique_ptr<MetricsCollector> _instance;
    static std::mutex _mutex;

    // Counters for call statistics
    std::atomic<long> total_calls_{0};
    std::atomic<long> successful_calls_{0};
    std::atomic<long> failed_calls_{0};
    std::atomic<long> busy_calls_{0};
    std::atomic<long> no_answer_calls_{0};

    // Gauges for current state
    std::atomic<long> current_active_calls_{0};
    std::atomic<double> average_call_duration_{0.0};  // in seconds
    std::atomic<double> api_request_rate_{0.0};      // requests per second
};

#endif // _METRICS_COLLECTOR_H_