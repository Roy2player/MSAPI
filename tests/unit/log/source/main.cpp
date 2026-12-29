/**************************
 * @file        main.cpp
 * @date        2026-12-29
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
 *
 * @brief Sets up the test logger and the directory for the Log unit tests.
 */

#include "../../../../library/source/help/io.inl"
#include "log.inl"

int main([[maybe_unused]] int argc, [[maybe_unused]] char* argv[])
{
	std::string path;
	path.resize(512);
	MSAPI::Helper::GetExecutableDir(path);
	if (path.empty()) [[unlikely]] {
		MSAPI::Log::logger.WriteToConsole("Failed to get executable directory.");
		return 1;
	}
	path += "../logs/";

	// Clear logs from previous runs.
	std::vector<std::string> files;
	if (MSAPI::IO::List<MSAPI::IO::FileType::Regular>(files, path.c_str())) {
		for (const auto& file : files) {
			(void)MSAPI::IO::Remove</*Buffer=*/512>((path + file).c_str());
		}
	}

	if (!MSAPI::Log::logger.SetLevel(MSAPI::Log::Level::Info)) [[unlikely]] {
		MSAPI::Log::logger.WriteToConsole("Failed to set log level.");
		return 1;
	}
	if (!MSAPI::Log::logger.SetToFile(true)) [[unlikely]] {
		MSAPI::Log::logger.WriteToConsole("Failed to set log to file.");
		return 1;
	}
	if (!MSAPI::Log::logger.SetToConsole(false)) [[unlikely]] {
		MSAPI::Log::logger.WriteToConsole("Failed to set log to console.");
		return 1;
	}
	if (!MSAPI::Log::logger.SetDoSeparateDays(true)) [[unlikely]] {
		MSAPI::Log::logger.WriteToConsole("Failed to set separate days.");
		return 1;
	}
	if (!MSAPI::Log::logger.Start("UTLog", path)) [[unlikely]] {
		MSAPI::Log::logger.WriteToConsole("Failed to start logger.");
		return 1;
	}

	return static_cast<int32_t>(!MSAPI::Test::Unit::Logger(path));
}
