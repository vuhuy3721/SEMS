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

#include "MetricsCollector.h"
#include <sstream>
#include <mutex>
#include <memory>

// Static members initialization
std::unique_ptr<MetricsCollector> MetricsCollector::_instance = nullptr;
std::mutex MetricsCollector::_mutex;

MetricsCollector::MetricsCollector() {
    // Initialize metrics
    resetMetrics();
}

MetricsCollector::~MetricsCollector() {
}

MetricsCollector* MetricsCollector::instance() {
    std::lock_guard<std::mutex> lock(_mutex);
    if (_instance == nullptr) {
        _instance = std::unique_ptr<MetricsCollector>(new MetricsCollector());
    }
    return _instance.get();
}

// Counters - increment methods
void MetricsCollector::incrementTotalCalls() {
    total_calls_.fetch_add(1);
}

void MetricsCollector::incrementSuccessfulCalls() {
    successful_calls_.fetch_add(1);
}

void MetricsCollector::incrementFailedCalls() {
    failed_calls_.fetch_add(1);
}

void MetricsCollector::incrementBusyCalls() {
    busy_calls_.fetch_add(1);
}

void MetricsCollector::incrementNoAnswerCalls() {
    no_answer_calls_.fetch_add(1);
}

// Counter setters (for external updates)
void MetricsCollector::setTotalCalls(long value) {
    total_calls_.store(value);
}

void MetricsCollector::setSuccessfulCalls(long value) {
    successful_calls_.store(value);
}

void MetricsCollector::setFailedCalls(long value) {
    failed_calls_.store(value);
}

void MetricsCollector::setBusyCalls(long value) {
    busy_calls_.store(value);
}

void MetricsCollector::setNoAnswerCalls(long value) {
    no_answer_calls_.store(value);
}

// Gauges - getters and setters
void MetricsCollector::setCurrentActiveCalls(long value) {
    current_active_calls_.store(value);
}

long MetricsCollector::getCurrentActiveCalls() {
    return current_active_calls_.load();
}

void MetricsCollector::setAverageCallDuration(double value) {
    average_call_duration_.store(value);
}

double MetricsCollector::getAverageCallDuration() {
    return average_call_duration_.load();
}

void MetricsCollector::setApiRequestRate(double value) {
    api_request_rate_.store(value);
}

double MetricsCollector::getApiRequestRate() {
    return api_request_rate_.load();
}

std::string MetricsCollector::getMetricsAsJson() {
    std::ostringstream json_stream;
    json_stream.precision(2);
    json_stream << "{\n";
    json_stream << "  \"calls\": {\n";
    json_stream << "    \"total\": " << total_calls_.load() << ",\n";
    json_stream << "    \"successful\": " << successful_calls_.load() << ",\n";
    json_stream << "    \"failed\": " << failed_calls_.load() << ",\n";
    json_stream << "    \"busy\": " << busy_calls_.load() << ",\n";
    json_stream << "    \"no_answer\": " << no_answer_calls_.load() << "\n";
    json_stream << "  },\n";
    json_stream << "  \"gauges\": {\n";
    json_stream << "    \"current_active_calls\": " << current_active_calls_.load() << ",\n";
    json_stream << "    \"average_call_duration_seconds\": " << std::fixed << average_call_duration_.load() << ",\n";
    json_stream << "    \"api_request_rate_per_second\": " << std::fixed << api_request_rate_.load() << "\n";
    json_stream << "  }\n";
    json_stream << "}";
    
    return json_stream.str();
}

void MetricsCollector::resetMetrics() {
    total_calls_.store(0);
    successful_calls_.store(0);
    failed_calls_.store(0);
    busy_calls_.store(0);
    no_answer_calls_.store(0);
    current_active_calls_.store(0);
    average_call_duration_.store(0.0);
    api_request_rate_.store(0.0);
}