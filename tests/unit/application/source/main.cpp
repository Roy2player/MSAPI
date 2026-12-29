/**************************
 * @file        main.cpp
 * @date        2025-11-20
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
#include "application.inl"

int main()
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

	// Exercise the same startup macro as an application launched by Manager. Log level 3 selects Info.
	std::string name{ "UTApplication" };
	const char* const argv[]{ name.c_str(),
		R"({"port":"1234","managerPort":"1235","logLevel":"3","logInFile":"true",)"
		R"("logInConsole":"false","separateDaysLogging":"true"})",
		nullptr };
	MSAPI_PARSE_PARAMETERS_FROM_MANAGER

	return static_cast<int32_t>(!MSAPI::Test::Unit::Application());
}