/**************************
 * @file        main.cpp
 * @date        2025-12-26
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

#include "../../../../library/source/help/io.inl"
#include "../../../../library/source/server/authorization.inl"
#include "authorization.inl"

int main([[maybe_unused]] int argc, [[maybe_unused]] char* argv[])
{
	std::string path;
	path.resize(512);
	MSAPI::Helper::GetExecutableDir(path);
	if (path.empty()) [[unlikely]] {
		std::cerr << "Failed to get executable directory." << std::endl;
		return 1;
	}
	path += "../logs/";

	// Clear old files
	std::vector<std::string> files;
	if (MSAPI::IO::List<MSAPI::IO::FileType::Regular>(files, path.c_str())) {
		for (const auto& file : files) {
			(void)MSAPI::IO::Remove</*Buffer=*/512>((path + file).c_str());
		}
	}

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
	if (!MSAPI::Log::logger.Start("UTAuthorization", path)) [[unlikely]] {
		std::cerr << "Failed to start logger." << std::endl;
		return 1;
	}

	return static_cast<int32_t>(!MSAPI::Test::Unit::Authorization());
}