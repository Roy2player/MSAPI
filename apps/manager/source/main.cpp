/**************************
 * @file        main.cpp
 * @date        2024-02-19
 * @author      msapi.info@mail.ru
 * @copyright   © 2021–2026 Maksim Andreevich Leonov
 *
 * This file is part of MSAPI.
 * License: see LICENSE.md
 * Contributor terms: see CONTRIBUTING.md
 *
 * This software is licensed under the Polyform Noncommercial License 1.0.0.
 * You may use, copy, modify, and distribute it for noncommercial purposes only.
 *
 * For commercial use, please contact: msapi.info@mail.ru
 *
 * Required Notice: MSAPI, copyright © 2021–2026 Maksim Andreevich Leonov, msapi.info@mail.ru
 */

#include "manager.h"
#include <iostream>
#include <sys/prctl.h>
#include <sys/resource.h>

MSAPI_APPLICATION_SIGNAL_HANDLER

void CheckVforkedApps([[maybe_unused]] const int signal) { static_cast<Manager*>(app)->CheckVforkedApps(); }

int main([[maybe_unused]] int argc, [[maybe_unused]] char* argv[])
{
	MSAPI_APPLICATION_SIGNAL_ACTION
	signal(SIGCHLD, CheckVforkedApps);

	std::string path;
	path.resize(512);
	MSAPI::Helper::GetExecutableDir(path);
	if (path.empty()) [[unlikely]] {
		std::cerr << "Failed to get executable directory." << std::endl;
		return 1;
	}
	path += "../logs/";

	if (!MSAPI::Log::logger.SetLevel(MSAPI::Log::Level::Info)) [[unlikely]] {
		std::cerr << "Failed to set log level." << std::endl;
		return 1;
	}
	if (!MSAPI::Log::logger.SetToFile(true)) [[unlikely]] {
		std::cerr << "Failed to set log to file." << std::endl;
		return 1;
	}
	if (!MSAPI::Log::logger.SetToConsole(false)) [[unlikely]] {
		std::cerr << "Failed to set log to console." << std::endl;
		return 1;
	}
	if (!MSAPI::Log::logger.SetDoSeparateDays(true)) [[unlikely]] {
		std::cerr << "Failed to set separate days." << std::endl;
		return 1;
	}
	if (!MSAPI::Log::logger.Start("Manager", path)) [[unlikely]] {
		std::cerr << "Failed to start logger." << std::endl;
		return 1;
	}

	Manager manager;
	app = &manager;
	manager.SetName("MSAPI Manager");
	manager.HandleModifyRequest({ { 1000003, size_t{ 99999 } } });
	manager.HandleRunRequest();
	manager.Start(INADDR_ANY, 1134);

	return 0;
}