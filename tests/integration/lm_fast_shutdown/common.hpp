/********************************************************************************
 * Copyright (c) 2026 Contributors to the Eclipse Foundation
 *
 * See the NOTICE file(s) distributed with this work for additional
 * information regarding copyright ownership.
 *
 * This program and the accompanying materials are made available under the
 * terms of the Apache License Version 2.0 which is available at
 * https://www.apache.org/licenses/LICENSE-2.0
 *
 * SPDX-License-Identifier: Apache-2.0
 ********************************************************************************/
#ifndef TESTS_INTEGRATION_LM_FAST_SHUTDOWN_COMMON_HPP
#define TESTS_INTEGRATION_LM_FAST_SHUTDOWN_COMMON_HPP

#include <sys/types.h>
#include <unistd.h>
#include <chrono>
#include <fstream>
#include <string>
#include <string_view>
#include <thread>

namespace lm_fast_shutdown
{

/// @brief Component of the control client, which is the State Manager.
constexpr std::string_view kControlClient = "control_daemon";
/// @brief Component that runs in every Run Target and must survive the fast shutdown.
constexpr std::string_view kSurvivor = "survivor";
/// @brief Gated component of gated_run_target, which never reports running unless released.
constexpr std::string_view kGatedComponent = "gated_component";
/// @brief Component of gated_run_target that depends on gated_component, so it is started after it.
constexpr std::string_view kLateComponent = "late_component";
/// @brief Gated component of recovery_run_target that is restarted when it terminates.
constexpr std::string_view kRestartingComponent = "restarting_component";

/// @brief Created by the control client once its test result is written.
constexpr const char* kControlClientDone = "control_client_done";

/// @return File in which the process deployed as `component` records its PID, as decimal text.
inline std::string pidPath(const std::string_view component)
{
    return std::string{component} + ".pid";
}

/// @return File the process deployed as `component` creates when it receives SIGTERM.
inline std::string sigtermPath(const std::string_view component)
{
    return std::string{component} + "_sigterm";
}

/// @return File the process deployed as `component` creates once it has called its client library after the
///         launch manager exited, without crashing or blocking.
inline std::string clientLibraryCalledPath(const std::string_view component)
{
    return std::string{component} + "_client_library_called";
}

/// @brief Records the PID of this process, so that the test can check that it survives and kill it afterwards.
/// @return False if the file could not be written.
inline bool writePidFile(const std::string_view component)
{
    std::ofstream file{pidPath(component), std::ios::trunc};
    file << getpid() << '\n';
    return static_cast<bool>(file);
}

/// @return The PID the process deployed as `component` recorded, or -1 if it cannot be read.
inline pid_t readPid(const std::string_view component)
{
    std::ifstream file{pidPath(component)};
    pid_t pid{-1};
    if (!(file >> pid))
    {
        return -1;
    }
    return pid;
}

/// @brief Waits until the launch manager, the parent of this process, has exited.
/// @details When the parent exits, this process is reparented, so getppid() changes.
/// @param launch_manager PID of the launch manager, the parent of this process.
/// @return False if the launch manager is still running after the timeout.
inline bool waitUntilLaunchManagerExited(const pid_t launch_manager, const std::chrono::milliseconds timeout)
{
    const auto deadline = std::chrono::steady_clock::now() + timeout;
    while (getppid() == launch_manager)
    {
        if (std::chrono::steady_clock::now() >= deadline)
        {
            return false;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds{10});
    }
    return true;
}

}  // namespace lm_fast_shutdown

#endif  // TESTS_INTEGRATION_LM_FAST_SHUTDOWN_COMMON_HPP
