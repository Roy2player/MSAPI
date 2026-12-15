/**************************
 * @file        main.cpp
 * @date        2024-05-01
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
#include "../../../../library/source/help/performanceTree.inl"
#include "test.inl"

int main([[maybe_unused]] int argc, [[maybe_unused]] char* argv[])
{
	std::string path;
	path.resize(512);
	MSAPI::Helper::GetExecutableDir(path);
	if (path.empty()) [[unlikely]] {
		return 1;
	}
	path += "../";
	MSAPI::logger.SetParentPath(path);
	path += "logs/";

	// Clear old files
	std::vector<std::string> files;
	if (MSAPI::IO::List<MSAPI::IO::FileType::Regular>(files, path.c_str())) {
		for (const auto& file : files) {
			(void)MSAPI::IO::Remove</*Buffer=*/512>((path + file).c_str());
		}
	}

	MSAPI::logger.SetLevelSave(MSAPI::Log::Level::INFO);
	MSAPI::logger.SetName("ITOP");
	MSAPI::logger.SetToFile(true);
	MSAPI::logger.SetToConsole(false);
	MSAPI::logger.Start();

	const auto result{ static_cast<int>(!MSAPI::Test::Integration::ObjectProtocol()) };

	MSAPI::PerformanceTree performanceTree;
	MSAPI::SString<512> ssPath;
	if (ssPath.Copy(path)) {
		if (performanceTree.Construct(ssPath)) {
			performanceTree.Print();
		}
	}

	return result;
}