/**************************
 * @file        manager.cpp
 * @date        2024-02-21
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
#include "../../../library/source/help/io.inl"
#include <algorithm>
#include <spawn.h>
#include <sys/wait.h>

/*---------------------------------------------------------------------------------
Manager
---------------------------------------------------------------------------------*/

Manager::Manager(const sigset_t& childSignalMask)
	: MSAPI::Protocol::HTTP::IHandler(this)
	, MSAPI::Protocol::WebSocket::IHandler(this)
	, m_childSignalMask{ childSignalMask }
{
	if (access("/bin/bash", X_OK) != 0) {
		LOG_ERROR("Can't access to /bin/bash, terminate application");
		Server::Stop();
		return;
	}

	m_singlesDistributor.SetHandlerWithoutPermissions(MSAPI::Helper::StringHash32Uint("installedApp"),
		[this](std::string& out, const MSAPI::Protocol::WebSocket::Events::Single& single) {
			return this->FillInstalledApps(out, single);
		},
		/*terminationHandler=*/{});
	m_singlesDistributor.SetHandlerWithoutPermissions(MSAPI::Helper::StringHash32Uint("getMetadata"),
		[this](std::string& out, const MSAPI::Protocol::WebSocket::Events::Single& single) {
			return this->FillMetadata(out, single);
		},
		/*terminationHandler=*/{});
	m_singlesDistributor.SetHandlerWithoutPermissions(MSAPI::Helper::StringHash32Uint("register"),
		[this](std::string& out, const MSAPI::Protocol::WebSocket::Events::Single& single) {
			return this->Register(out, single);
		},
		/*terminationHandler=*/{});
	m_singlesDistributor.SetHandlerWithoutPermissions(MSAPI::Helper::StringHash32Uint("login"),
		[this](std::string& out, const MSAPI::Protocol::WebSocket::Events::Single& single) {
			return this->Login(out, single);
		},
		/*terminationHandler=*/{});
	m_singlesDistributor.SetHandlerWithoutPermissions(MSAPI::Helper::StringHash32Uint("logout"),
		[this](std::string& out, const MSAPI::Protocol::WebSocket::Events::Single& single) {
			return this->Logout(out, single);
		},
		/*terminationHandler=*/{});
	m_singlesDistributor.SetHandlerWithoutPermissions(MSAPI::Helper::StringHash32Uint("modifyAccount"),
		[this](std::string& out, const MSAPI::Protocol::WebSocket::Events::Single& single) {
			return this->ModifyAccount(out, single);
		},
		/*terminationHandler=*/{});
	m_singlesDistributor.SetHandlerWithPermissions(
		MSAPI::Helper::StringHash32Uint("createApp"),
		[this](std::string& out, const MSAPI::Protocol::WebSocket::Events::Single& single) {
			return this->CreateApp(out, single);
		},
		/*terminationHandler=*/{}, MSAPI::Authorization::Base::Grade::User);
	m_singlesDistributor.SetHandlerWithPermissions(
		MSAPI::Helper::StringHash32Uint("pause"),
		[this](std::string& out, const MSAPI::Protocol::WebSocket::Events::Single& single) {
			return this->PauseApp(out, single);
		},
		/*terminationHandler=*/{}, MSAPI::Authorization::Base::Grade::User);
	m_singlesDistributor.SetHandlerWithPermissions(
		MSAPI::Helper::StringHash32Uint("run"),
		[this](std::string& out, const MSAPI::Protocol::WebSocket::Events::Single& single) {
			return this->RunApp(out, single);
		},
		/*terminationHandler=*/{}, MSAPI::Authorization::Base::Grade::User);
	m_singlesDistributor.SetHandlerWithPermissions(
		MSAPI::Helper::StringHash32Uint("delete"),
		[this](std::string& out, const MSAPI::Protocol::WebSocket::Events::Single& single) {
			return this->DeleteApp(out, single);
		},
		/*terminationHandler=*/{}, MSAPI::Authorization::Base::Grade::User);
	m_singlesDistributor.SetHandlerWithPermissions(
		MSAPI::Helper::StringHash32Uint("modify"),
		[this](std::string& out, const MSAPI::Protocol::WebSocket::Events::Single& single) {
			return this->ModifyApp(out, single);
		},
		/*terminationHandler=*/{}, MSAPI::Authorization::Base::Grade::User);

	m_streamsDistributor.SetHandlerWithoutPermissions(MSAPI::Helper::StringHash32Uint("createdApps"),
		[this](std::string& out, const MSAPI::Protocol::WebSocket::Events::Stream& stream) {
			return this->FillCreatedApps(out, stream);
		},
		/*terminationHandler=*/{});
	m_streamsDistributor.SetHandlerWithoutPermissions(MSAPI::Helper::StringHash32Uint("parameters"),
		[this](std::string& out, const MSAPI::Protocol::WebSocket::Events::Stream& stream) {
			return this->FillAppParameters(out, stream);
		},
		/*terminationHandler=*/{});

	std::string path;
	path.resize(512);
	MSAPI::Helper::GetExecutableDir(path);
	if (path.empty()) [[unlikely]] {
		LOG_ERROR("Error getting executable directory path");
		HandleDeleteRequest();
	}

	path += "../web/";

	const auto buildSourcePath{ [] [[nodiscard]] (
									MSAPI::SString<MSAPI::Protocol::HTTP::IHandler::DEFAULT_PATH_CAPACITY> & sourcePath,
									const std::string_view base, const std::string_view key) noexcept {
		return !base.empty() && base.find('\0') == std::string_view::npos && sourcePath.Copy(base)
			&& (base.back() == '/' || sourcePath.Concatenate("/")) && sourcePath.Concatenate(key)
			&& sourcePath.Concatenate("/");
	} };

	for (const std::string_view key : { "html", "css", "images", "js" }) {
		MSAPI::SString<MSAPI::Protocol::HTTP::IHandler::DEFAULT_PATH_CAPACITY> sourcePath;
		if (!buildSourcePath(sourcePath, path, key)
			|| !MSAPI::Protocol::HTTP::IHandler::AddSourcePath(key, sourcePath.Get())) [[unlikely]] {

			LOG_WARNING("Cannot add path for key: \"{}\", path: \"{}\"", key, path);
		}
	}
}

void Manager::HandleBuffer(MSAPI::RecvBuffer& recvBuffer)
{
	MSAPI_HANDLER_WEBSOCKET_PRESET;

	MSAPI::DataHeader header{ recvBuffer.GetBuffer() };
	MSAPI_HANDLER_HTTP_PRESET;

	LOG_ERROR("Unknown protocol: {}", header.ToString());
}

void Manager::HandleHttp(
	const std::shared_ptr<MSAPI::Connection::Data>& connectionData, const MSAPI::Protocol::HTTP::Data& data)
{
	const std::string& url{ data.GetUrl() };
	LOG_DEBUG("Request url: {}, version: {}", url, data.GetVersion());
	if (data.GetTypeMessage() != "GET") {
		(void)data.Send404(connectionData->GetConnection(), /*body=*/"", /*contentType=*/"",
			MSAPI::Protocol::HTTP::KEEP_CONNECTION_ALIVE);
		return;
	}

	std::string_view key;
	std::string_view filename{ url };
	if (url == "/") {
		key = "html";
		filename = "/index.html";
	}
	else if (data.GetFormat() == "html") {
		key = "html";
	}
	else if (data.GetFormat() == "css") {
		key = "css";
	}
	else if (data.GetFormat() == "ico" || data.GetFormat() == "png" || data.GetFormat() == "jpg") {
		key = "images";
	}
	else if (data.GetFormat() == "js") {
		key = "js";
	}

	MSAPI::SString<512> source;
	const auto closeConnection{ data.IsConnectionClose() };

	if (!key.empty() && SourceLookup(key, filename, source)) {
		(void)data.SendSource(connectionData->GetConnection(), source.Get(), /*contentType=*/"", closeConnection);
		return;
	}

	(void)data.Send404(connectionData->GetConnection(), /*body=*/"", /*contentType=*/"", closeConnection);
}

void Manager::HandleWebSocket(
	const std::shared_ptr<MSAPI::Connection::Data>& connectionData, MSAPI::Protocol::WebSocket::Data&& data)
{
	auto payload{ data.GetPayload() };
	MSAPI::Json json{ std::string_view(reinterpret_cast<const char*>(payload.data()), payload.size()) };
	if (!json.Valid()) {
		return;
	}

	const auto* uid{ json.GetValueType<uint64_t>("uid") };
	if (uid == nullptr) {
		LOG_DEBUG("Json does not contain \"uid\" {}", json.ToString());
		return;
	}

	const auto* event{ json.GetValueType<uint64_t>("event") };
	if (event == nullptr) {
		LOG_DEBUG("Json does not contain \"event\" {}", json.ToString());
		return;
	}

	const auto* type{ json.GetValueType<uint64_t>("type") };
	if (type == nullptr) {
		LOG_DEBUG("Json does not contain \"type\" {}", json.ToString());
		return;
	}

	switch (static_cast<MSAPI::Protocol::WebSocket::Events::Type>(*type)) {
	case MSAPI::Protocol::WebSocket::Events::Type::Single:
		(void)m_singlesDistributor.Collect(*uid, *event, connectionData, std::move(json));
		return;
	case MSAPI::Protocol::WebSocket::Events::Type::Stream:
		if (*event == MSAPI::Helper::StringHash32Uint("createdApps")) {
			// Collect takes the snapshot before registering the subscriber. No update may pass between them.
			const MSAPI::Lock::Atomic::Guard _{ m_createdAppsStreamLock };
			(void)m_streamsDistributor.Collect(*uid, *event, connectionData, std::move(json));
			return;
		}
		(void)m_streamsDistributor.Collect(*uid, *event, connectionData, std::move(json));
		return;
	default:
		LOG_WARNING("Unexpected type event is reserved {}",
			MSAPI::Protocol::WebSocket::Events::EnumToString(
				static_cast<MSAPI::Protocol::WebSocket::Events::Type>(*type)));
		return;
	}
}

void Manager::HandleRunRequest()
{
	MSAPI_HANDLE_RUN_REQUEST_PRESET

	std::string path;
	path.resize(512);
	MSAPI::Helper::GetExecutableDir(path);
	path += "apps.json";

	std::string apps;
	if (!MSAPI::IO::ReadStr(apps, path.c_str())) {
		HandlePauseRequest();
		return;
	}
	MSAPI::Json appsJson{ apps };

	const auto* appsArray{ appsJson.GetValue("Apps") };
	if (!appsJson.Valid() || appsArray == nullptr || !appsArray->Valid()) {
		LOG_ERROR("apps.json is not valid");
		HandlePauseRequest();
		return;
	}

	const auto* value{ std::get_if<std::list<MSAPI::JsonNode>>(&appsArray->GetValue()) };
	if (value == nullptr) {
		LOG_ERROR("apps.json does not contain an array");
		HandlePauseRequest();
		return;
	}

	LOG_INFO("List of apps is applied: {}", appsJson.ToString());

	size_t appId{};
	for (const auto& node : *value) {
		const auto* appNode{ std::get_if<MSAPI::Json>(&node.GetValue()) };
		if (appNode == nullptr) {
			LOG_WARNING("App node is not JSON");
			continue;
		}

		const auto* app{ appNode->GetValue("App") };
		const auto* bin{ appNode->GetValue("Bin") };

		if (app == nullptr || bin == nullptr) {
			LOG_WARNING("App or bin is not found");
			continue;
		}

		const auto* appValue{ std::get_if<std::string>(&app->GetValue()) };
		const auto* binValue{ std::get_if<std::string>(&bin->GetValue()) };

		if (appValue == nullptr || binValue == nullptr) {
			LOG_WARNING("App or bin is not string");
			continue;
		}

		const auto* view{ appNode->GetValue("View") };

		const uint64_t* viewValue{ [view]() -> const uint64_t* {
			if (view == nullptr) {
				return nullptr;
			}

			const auto* viewValue{ std::get_if<uint64_t>(&view->GetValue()) };
			if (viewValue == nullptr) {
				LOG_WARNING("View is not uint64_t");
				return nullptr;
			}

			return viewValue;
		}() };

		const MSAPI::Lock::AtomicRW::Guard<MSAPI::Lock::WRITE> _{ m_hashToInstalledAppDataLock };
		appId = MSAPI::Helper::StringHash32Uint(*appValue);
		auto it{ m_hashToInstalledAppData.find(appId) };
		if (it == m_hashToInstalledAppData.end()) {
			if (viewValue == nullptr) {
				LOG_INFO("New app registered: {}, id: {}, bin: {}", *appValue, appId, *binValue);
				m_hashToInstalledAppData.emplace(
					std::move(appId), std::make_shared<InstalledAppData>(*appValue, *binValue));
				continue;
			}

			LOG_INFO("New app registered: {}, id: {}, bin: {}, parameter with port for view: {}", *appValue, appId,
				*binValue, *viewValue);
			m_hashToInstalledAppData.emplace(
				std::move(appId), std::make_shared<InstalledAppData>(*appValue, *binValue, *viewValue));
			continue;
		}

		// Is not supported
		if (it->second->bin != *binValue) {
			LOG_INFO("For app: {} bin path changed from {} to {}", *appValue, it->second->bin, *binValue);
			it->second->bin = *binValue;
			continue;
		}

		if (viewValue != nullptr && it->second->viewPortParameter != *viewValue) {
			LOG_INFO(
				"For app: {} view port changed from {} to {}", *appValue, it->second->viewPortParameter, *viewValue);
			it->second->viewPortParameter = *viewValue;
		}
	}

	{
		const MSAPI::Lock::AtomicRW::Guard<MSAPI::Lock::READ> _{ m_hashToInstalledAppDataLock };
		if (m_hashToInstalledAppData.empty()) {
			LOG_ERROR("No apps registered, manager is going to end its work");
			HandlePauseRequest();
			Server::Stop();
			return;
		}
	}

	if (!m_authorizationModule.Start()) {
		HandlePauseRequest();
		return;
	}
}

void Manager::HandlePauseRequest() noexcept
try {
	MSAPI_HANDLE_PAUSE_REQUEST_PRESET;

	(void)m_singlesDistributor.FailActiveEvents("Manager is paused");
	(void)m_streamsDistributor.FailActiveEvents("Manager is paused");

	{
		const MSAPI::Lock::AtomicRW::Guard<MSAPI::Lock::WRITE> _{ m_portToCreatedAppLock };
		for (const auto& [port, createdAppData] : m_portToCreatedApp) {
			if (createdAppData->connectionData == nullptr) [[unlikely]] {
				LOG_WARNING("Created app on port {} still did not connect and cannot be deleted", port);
				continue;
			}
			MSAPI::Protocol::Standard::SendActionDelete(createdAppData->connectionData->GetConnection());
		}
		m_portToCreatedApp.clear();
		m_portGenerator.Clear();
	}

	{
		const MSAPI::Lock::AtomicRW::Guard<MSAPI::Lock::WRITE> _{ m_hashToInstalledAppDataLock };
		m_hashToInstalledAppData.clear();
	}

	{
		const MSAPI::Lock::AtomicRW::Guard<MSAPI::Lock::WRITE> _{ m_tableIdToColumnsLock };
		m_tableIdToColumns.clear();
	}

	m_authorizationModule.Stop();
}
catch (...) {
	LOG_ERROR("Failed to pause Manager, exception: \"{}\"", MSAPI::Log::CatchAnyException());
}

void Manager::HandleParameters(const std::shared_ptr<MSAPI::Connection::Data>& connectionData,
	const std::map<uint64_t, std::variant<standardTypes>>& parameters)
{
	const auto portIt{ parameters.find(1000007) };
	if (portIt == parameters.end()) {
		LOG_WARNING("Parameters update without port, connection id: {}", connectionData->GetConnectionId());
		return;
	}

	const uint16_t* port{ std::get_if<uint16_t>(&portIt->second) };
	if (port == nullptr) {
		LOG_ERROR("Port type is unexpected");
		return;
	}

	std::shared_ptr<CreatedAppData> createdAppData;
	{
		const MSAPI::Lock::AtomicRW::Guard<MSAPI::Lock::READ> _{ m_portToCreatedAppLock };
		auto createdAppDataIt{ m_portToCreatedApp.find(*port) };
		if (createdAppDataIt == m_portToCreatedApp.end()) {
			LOG_ERROR("App with port: {} is not found", *port);
			return;
		}

		createdAppData = createdAppDataIt->second;
	}

	if (createdAppData->connectionData == nullptr) {
		LOG_DEBUG("First parameters update from app: {}, port: {}", createdAppData->appData->type, *port);
		createdAppData->connectionData = connectionData;

		if (createdAppData->appData->metadata.empty()) {
			MSAPI::Protocol::Standard::SendMetadataRequest(connectionData->GetConnection());
		}
	}
	else {
		LOG_DEBUG("Parameters update from app: {}, port: {}", createdAppData->appData->type, *port);
	}

	// That looks like a shared library function, but uses table columns descriptors and can have locking
	// All chain the chain can be abstracted then, to be populated by library itself if needed
	// -> handle metadata -> parse tables -> handle parameters -> serialize
	const auto serialize{ [&parameters, this](std::string& data) {
		data = '{';
		auto backIt{ std::back_inserter(data) };
		for (const auto& [id, value] : parameters) {
			std::format_to(backIt, "\"{}\":", id);
			std::visit(
				[&backIt, id, this](auto&& arg) {
					using T = std::remove_const_t<std::remove_reference_t<std::decay_t<decltype(arg)>>>;
					if constexpr (MSAPI::is_integer_type<T> || std::is_same_v<T, bool>) {
						std::format_to(backIt, "{}", arg);
					}
					else if constexpr (MSAPI::is_integer_type_optional<T>) {
						if (arg.has_value()) {
							std::format_to(backIt, "{}", arg.value());
						}
						else {
							std::format_to(backIt, "null");
						}
					}
					else if constexpr (MSAPI::is_float_type<T>) {
						if constexpr (std::is_same_v<float, T>) {
							std::format_to(backIt, "{:.9f}", arg);
						}
						else if constexpr (std::is_same_v<double, T>) {
							std::format_to(backIt, "{:.17f}", arg);
						}
						else if constexpr (std::is_same_v<long double, T>) {
							std::format_to(backIt, "{:.21Lf}", arg);
						}
						else {
							static_assert(sizeof(T) + 1 == 0, "Unsupported float type of parameter");
						}
					}
					else if constexpr (MSAPI::is_float_type_optional<T>) {
						if (arg.has_value()) {
							if constexpr (std::is_same_v<float, MSAPI::remove_optional_t<T>>) {
								std::format_to(backIt, "{:.9f}", arg.value());
							}
							else if constexpr (std::is_same_v<double, MSAPI::remove_optional_t<T>>) {
								std::format_to(backIt, "{:.17f}", arg.value());
							}
							else if constexpr (std::is_same_v<long double, MSAPI::remove_optional_t<T>>) {
								std::format_to(backIt, "{:.21Lf}", arg.value());
							}
							else {
								static_assert(sizeof(T) + 1 == 0, "Unsupported float type of parameter");
							}
						}
						else {
							std::format_to(backIt, "null");
						}
					}
					else if constexpr (std::is_same_v<T, std::string>) {
						std::format_to(backIt, "\"{}\"", arg);
					}
					else if constexpr (std::is_same_v<T, MSAPI::Timer> || std::is_same_v<T, MSAPI::Timer::Duration>) {
						std::format_to(backIt, "{}", arg.GetNanoseconds());
					}
					else if constexpr (std::is_same_v<T, MSAPI::TableData>) {
						std::shared_ptr<std::vector<MSAPI::StandardType::Type>> tableColumns;
						{
							const MSAPI::Lock::AtomicRW::Guard<MSAPI::Lock::READ> _{ m_tableIdToColumnsLock };
							const auto it{ m_tableIdToColumns.find(id) };
							if (it == m_tableIdToColumns.end()) [[unlikely]] {
								LOG_DEBUG("Columns for table with id: {} are not found", id);
								std::format_to(backIt, "\"\"");
								return;
							}

							tableColumns = it->second;
						}

						const std::string json{ arg.LookUpToJson(*tableColumns) };
						if (json.empty()) [[unlikely]] {
							std::format_to(backIt, "\"\"");
							return;
						}

						std::format_to(backIt, "{}", json);
					}
					else {
						static_assert(sizeof(T) + 1 == 0, "Unsupported type of parameter");
					}
				},
				value);
			std::format_to(backIt, ",");
		}
		data.pop_back();
		data += '}';

		return true;
	} };

	(void)m_streamsDistributor.SendData(
		{ MSAPI::Helper::StringHash32Uint("parameters"),
			MSAPI::Protocol::WebSocket::Events::IdentityFilter{ static_cast<uint64_t>(*port) } },
		serialize);
}

void Manager::HandleHello(const std::shared_ptr<MSAPI::Connection::Data>& connectionData)
{
	MSAPI::Protocol::Standard::SendParametersRequest(connectionData->GetConnection());
}

void Manager::HandleMetadata(
	const std::shared_ptr<MSAPI::Connection::Data>& connectionData, const std::string_view metadata)
{
	std::shared_ptr<CreatedAppData> createdAppData;
	{
		const MSAPI::Lock::AtomicRW::Guard<MSAPI::Lock::READ> _{ m_portToCreatedAppLock };
		// TODO: That is bad design. Can be changed because of new Connection::Data approach
		if (std::ranges::none_of(m_portToCreatedApp, [connectionData, &createdAppData](const auto& data) {
				if (data.second->connectionData != nullptr
					&& data.second->connectionData->GetConnectionId() == connectionData->GetConnectionId()) {
					createdAppData = data.second;
					return true;
				}
				return false;
			})) {

			LOG_ERROR("Metadata update from unknown app, connection id: {}", connectionData->GetConnectionId());
			return;
		}
	}

	LOG_DEBUG("Metadata update for app: {}", createdAppData->appData->type);
	if (!createdAppData->appData->metadata.empty()) {
		LOG_WARNING("Metadata for app: {} is already handled", createdAppData->hash);
		return;
	}

	createdAppData->appData->metadata = metadata;
	createdAppData->appData->metadataJson.Construct(metadata);
	if (!createdAppData->appData->metadataJson.Valid()) {
		LOG_ERROR("Metadata for app: {} is not valid", createdAppData->appData->type);
		return;
	}

	const auto parseTables{ [this, &connectionData](const MSAPI::Json* const parameters) {
		for (const auto& [keyStr, node] : parameters->GetKeysAndValues()) {
			const auto* nodeValue{ std::get_if<MSAPI::Json>(&node.GetValue()) };
			if (nodeValue == nullptr) {
				continue;
			}

			const auto* type{ nodeValue->GetValueType<std::string>("type") };
			if (type == nullptr || *type != "TableData") {
				continue;
			}

			const auto* columns{ nodeValue->GetValueType<MSAPI::Json>("columns") };
			if (columns == nullptr) {
				continue;
			}

			uint64_t tableId{};
			const auto error{ std::from_chars(keyStr.data(), keyStr.data() + keyStr.size(), tableId).ec };
			if (error != std::errc{}) {
				LOG_ERROR("Broken metadata, table id cannot be converted properly. Error: {}",
					std::make_error_code(error).message());
				continue;
			}

			{
				const MSAPI::Lock::AtomicRW::Guard<MSAPI::Lock::READ> _{ m_tableIdToColumnsLock };
				if (m_tableIdToColumns.find(tableId) != m_tableIdToColumns.end()) {
					continue;
				}
			}

			auto columnTypes{ std::make_shared<std::vector<MSAPI::StandardType::Type>>() };
			columnTypes->reserve(columns->GetKeysAndValues().size());
			for (const auto& [columnId, columnMetadataNode] : columns->GetKeysAndValues()) {
				const auto* columnMetadata{ std::get_if<MSAPI::Json>(&columnMetadataNode.GetValue()) };
				if (columnMetadata == nullptr) {
					LOG_ERROR("Broken metadata, impossible to find metadata of column id {} in table id: {}, "
							  "connection id: {}, columns metadata: {}",
						columnId, tableId, connectionData->GetConnectionId(), columns->ToString());
					continue;
				}

				const auto* type{ columnMetadata->GetValueType<std::string>("type") };
				if (type == nullptr) {
					LOG_ERROR("Broken metadata, absent or wrong type of column id {} in table id: {}, connection id: "
							  "{}, column metadata: {}",
						columnId, tableId, connectionData->GetConnectionId(), columnMetadata->ToString());
					continue;
				}

				if (*type == "Int8") {
					columnTypes->emplace_back(MSAPI::StandardType::Type::Int8);
				}
				else if (*type == "Int16") {
					columnTypes->emplace_back(MSAPI::StandardType::Type::Int16);
				}
				else if (*type == "Int32") {
					columnTypes->emplace_back(MSAPI::StandardType::Type::Int32);
				}
				else if (*type == "Int64") {
					columnTypes->emplace_back(MSAPI::StandardType::Type::Int64);
				}
				else if (*type == "Float") {
					columnTypes->emplace_back(MSAPI::StandardType::Type::Float);
				}
				else if (*type == "Timer") {
					columnTypes->emplace_back(MSAPI::StandardType::Type::Timer);
				}
				else if (*type == "Double") {
					columnTypes->emplace_back(MSAPI::StandardType::Type::Double);
				}
				else if (*type == "String") {
					columnTypes->emplace_back(MSAPI::StandardType::Type::String);
				}
				else if (*type == "Duration") {
					columnTypes->emplace_back(MSAPI::StandardType::Type::Duration);
				}
				else if (*type == "Uint8") {
					columnTypes->emplace_back(MSAPI::StandardType::Type::Uint8);
				}
				else if (*type == "OptionalInt8") {
					columnTypes->emplace_back(MSAPI::StandardType::Type::OptionalInt8);
				}
				else if (*type == "Uint16") {
					columnTypes->emplace_back(MSAPI::StandardType::Type::Uint16);
				}
				else if (*type == "OptionalInt16") {
					columnTypes->emplace_back(MSAPI::StandardType::Type::OptionalInt16);
				}
				else if (*type == "Uint32") {
					columnTypes->emplace_back(MSAPI::StandardType::Type::Uint32);
				}
				else if (*type == "Uint64") {
					columnTypes->emplace_back(MSAPI::StandardType::Type::Uint64);
				}
				else if (*type == "OptionalInt32") {
					columnTypes->emplace_back(MSAPI::StandardType::Type::OptionalInt32);
				}
				else if (*type == "OptionalFloat") {
					columnTypes->emplace_back(MSAPI::StandardType::Type::OptionalFloat);
				}
				else if (*type == "OptionalDouble") {
					columnTypes->emplace_back(MSAPI::StandardType::Type::OptionalDouble);
				}
				else if (*type == "OptionalInt64") {
					columnTypes->emplace_back(MSAPI::StandardType::Type::OptionalInt64);
				}
				else if (*type == "OptionalUint8") {
					columnTypes->emplace_back(MSAPI::StandardType::Type::OptionalUint8);
				}
				else if (*type == "OptionalUint16") {
					columnTypes->emplace_back(MSAPI::StandardType::Type::OptionalUint16);
				}
				else if (*type == "OptionalUint32") {
					columnTypes->emplace_back(MSAPI::StandardType::Type::OptionalUint32);
				}
				else if (*type == "OptionalUint64") {
					columnTypes->emplace_back(MSAPI::StandardType::Type::OptionalUint64);
				}
				else if (*type == "Bool") {
					columnTypes->emplace_back(MSAPI::StandardType::Type::Bool);
				}
				else {
					LOG_ERROR("Broken metadata, unknown or unsupported type of column \"{}\" id {} in table id: {}, "
							  "connection id: {}, column metadata: {}",
						*type, columnId, tableId, connectionData->GetConnectionId(), columnMetadata->ToString());
				}
			}

			if (columnTypes->empty()) [[unlikely]] {
				LOG_ERROR(
					"Broken metadata, impossible to find any column type in table id: {}, connection id: {}, JSON: {}",
					tableId, connectionData->GetConnectionId(), node.ToString());
				continue;
			}

			const MSAPI::Lock::AtomicRW::Guard<MSAPI::Lock::WRITE> _{ m_tableIdToColumnsLock };
			m_tableIdToColumns.emplace(tableId, std::move(columnTypes));
			LOG_DEBUG("Columns for table with id: {} are found, connection id: {}", tableId,
				connectionData->GetConnectionId());
		}
	} };

	if (const auto* mutableParameters{ createdAppData->appData->metadataJson.GetValueType<MSAPI::Json>("mutable") };
		mutableParameters != nullptr) {

		parseTables(mutableParameters);
	}

	if (const auto* constParameters{ createdAppData->appData->metadataJson.GetValueType<MSAPI::Json>("const") };
		constParameters != nullptr) {

		parseTables(constParameters);
	}

	(void)m_singlesDistributor.CheckDelayed(
		{ MSAPI::Helper::StringHash32Uint("getMetadata"),
			MSAPI::Protocol::WebSocket::Events::IdentityFilter{ createdAppData->hash } },
		metadata);
}

void Manager::HandleOutcomeDisconnect(const std::shared_ptr<MSAPI::Connection::Data>& connectionData)
{
	const auto connectionId{ connectionData->GetConnectionId() };
	m_authorizationModule.LogoutConnection(connectionId);
	m_singlesDistributor.ClearActiveEventsForConnectionId(connectionId);
	m_streamsDistributor.ClearActiveEventsForConnectionId(connectionId);
}

void Manager::HandleIncomeDisconnect(const std::shared_ptr<MSAPI::Connection::Data>& connectionData)
{
	const auto connectionId{ connectionData->GetConnectionId() };
	m_authorizationModule.LogoutConnection(connectionId);
	m_singlesDistributor.ClearActiveEventsForConnectionId(connectionId);
	m_streamsDistributor.ClearActiveEventsForConnectionId(connectionId);
}

uint16_t Manager::CreateApp(const uint64_t hash, const MSAPI::Json& parameters, std::string& error)
{
	std::shared_ptr<InstalledAppData> installedAppData;
	{
		const MSAPI::Lock::AtomicRW::Guard<MSAPI::Lock::READ> _{ m_hashToInstalledAppDataLock };
		auto it{ m_hashToInstalledAppData.find(hash) };
		if (it == m_hashToInstalledAppData.end()) {
			error = std::format("Unknow app type hash {}", hash);
			return 0;
		}

		installedAppData = it->second;
	}

	LOG_DEBUG("Creating app: {}, id: {} from {}", installedAppData->type, hash, installedAppData->bin);

	auto ip{ htobe32(INADDR_LOOPBACK) };
	const auto* parametersIp{ parameters.GetValue("ip") };
	if (parametersIp != nullptr) {
		auto* parametersIpValue{ std::get_if<std::string>(&parametersIp->GetValue()) };
		if (parametersIpValue != nullptr && !parametersIpValue->empty()) {
			if (!MSAPI::Helper::ValidateIpv4(parametersIpValue->c_str())) {
				error = std::format("Invalid ip address: {}", *parametersIpValue);
				return 0;
			}

			ip = inet_addr(parametersIpValue->c_str());
			if (ip == INADDR_NONE) {
				error = std::format("Invalid IP address: {}", *parametersIpValue);
				return 0;
			}
			ip = htobe32(ip);
		}
	}

	uint16_t port{};
	const auto* parametersPort{ parameters.GetValue("port") };
	if (parametersPort != nullptr) {
		const auto* parametersPortValue{ std::get_if<std::string>(&parametersPort->GetValue()) };
		if (parametersPortValue != nullptr && *parametersPortValue != "0" && !parametersPortValue->empty()) {
			const auto result{ std::from_chars(
				parametersPortValue->data(), parametersPortValue->data() + parametersPortValue->size(), port)
								   .ec };
			if (result != std::errc{}) {
				error = "Broken port in app parameters: " + *parametersPortValue
					+ ". Error: " + std::make_error_code(result).message();
				return 0;
			}
		}
	}

	if (port == 0) {
		port = m_portGenerator.Get();
		if (port == 0) [[unlikely]] {
			error = std::format("Cannot generate an unique port for app: {}, id: {}", installedAppData->type, hash);
			LOG_ERROR(error);
			return 0;
		}
	}

	int16_t logLevel{ static_cast<int16_t>(MSAPI::Log::Level::Warning) };
	const auto* parametersLogLevel{ parameters.GetValue("logLevel") };
	if (parametersLogLevel != nullptr) {
		const auto* parametersLogLevelValue{ std::get_if<std::string>(&parametersLogLevel->GetValue()) };
		if (parametersLogLevelValue != nullptr && !parametersLogLevelValue->empty()) {
			const auto result{ std::from_chars(parametersLogLevelValue->data(),
				parametersLogLevelValue->data() + parametersLogLevelValue->size(), logLevel)
								   .ec };
			if (result != std::errc{}) {
				error = "Broken log level in app parameters: " + *parametersLogLevelValue
					+ ". Error: " + std::make_error_code(result).message();
				m_portGenerator.Erase(port);
				return 0;
			}

			if (logLevel < static_cast<int16_t>(MSAPI::Log::Level::Error)
				|| logLevel > static_cast<int16_t>(MSAPI::Log::Level::Protocol)) {

				error = "Invalid log level in app parameters: " + *parametersLogLevelValue;
				m_portGenerator.Erase(port);
				return 0;
			}
		}
	}

	bool logInConsole{};
	if (const auto logInConsoleStr{ parameters.GetValueType<std::string>("logInConsole") };
		logInConsoleStr != nullptr) {
		logInConsole = *logInConsoleStr == "true";
	}

	bool logInFile{};
	if (const auto logInFileStr{ parameters.GetValueType<std::string>("logInFile") }; logInFileStr != nullptr) {
		logInFile = *logInFileStr == "true";
	}

	bool separateDaysLogging{ true };
	if (const auto* separateDaysLoggingStr{ parameters.GetValueType<std::string>("separateDaysLogging") };
		separateDaysLoggingStr != nullptr) {
		separateDaysLogging = *separateDaysLoggingStr == "false";
	}

	std::string name;
	if (const auto* nameStr{ parameters.GetValueType<std::string>("name") }; nameStr != nullptr) {
		name = *nameStr;
	}
	else {
		name = installedAppData->type;
	}

	auto normalizedParameters{ std::format(
		"{{\"name\":\"{}\",\"ip\":\"{}\",\"port\":\"{}\",\"managerPort\":\"{}\",\"logLevel\":\"{}\",\"logInConsole\":"
		"\"{}\",\"logInFile\":\"{}\",\"separateDaysLogging\":\"{}\"}}",
		name, ip, port, GetListenPort(), logLevel, logInConsole, logInFile, separateDaysLogging) };

	LOG_DEBUG("Parameters: {}", normalizedParameters);

	std::string command{ installedAppData->bin + " '" + normalizedParameters + "'" };
	pid_t pid{};
	const auto spawn{ [this, &command, &pid]() noexcept {
		// Attributes and file actions describe what the child does before it runs bash.
		// The spawn functions return zero on success or an error number directly.
		posix_spawnattr_t attributes{};
		auto result{ posix_spawnattr_init(&attributes) };
		if (result != 0) [[unlikely]] {
			return result;
		}

		posix_spawn_file_actions_t actions{};
		result = posix_spawn_file_actions_init(&actions);
		if (result == 0) {
			// By default the child inherits this thread's blocked signals, and exec preserves that mask.
			// Give only the child the mask saved before Manager blocked signals for sigwait().
			// Even briefly unblocking SIGTERM here could let it terminate Manager instead of waking sigwait().
			result = posix_spawnattr_setsigmask(&attributes, &m_childSignalMask);
			if (result == 0) {
				// SETSIGMASK applies the mask above. SETSID starts a new session and process group so that
				// Ctrl+C in Manager's terminal does not also send SIGINT to the child.
				result = posix_spawnattr_setflags(&attributes, POSIX_SPAWN_SETSIGMASK | POSIX_SPAWN_SETSID);
			}

			if (result == 0) {
				// Keep stdin (0), stdout (1) and stderr (2). Close descriptors 3 and above in the child
				// so it cannot keep Manager's listening socket or log files open after Manager closes them.
				result = posix_spawn_file_actions_addclosefrom_np(&actions, /*firstDescriptor=*/3);
			}

			if (result == 0) {
				char shell[]{ "/bin/bash" };
				char option[]{ "-c" };
				// posix_spawn() passes argv to Bash without splitting strings on whitespace.
				// argv[0] names the program. The separate -c option in argv[1] tells Bash to execute argv[2].
				// posix_spawn() takes no argument count, so nullptr marks the end of the argument list.
				char* arguments[]{ shell, option, command.data(), nullptr };
				// Pass Manager's environment through environ.
				result = posix_spawn(&pid, shell, &actions, &attributes, arguments, environ);
			}
			// Release each setup object only if its initialization succeeded, even when a later step failed.
			(void)posix_spawn_file_actions_destroy(&actions);
		}

		(void)posix_spawnattr_destroy(&attributes);
		return result;
	} };

	// A child may exit before spawn returns. Publish creation before the reaper can publish deletion.
	const MSAPI::Lock::Atomic::Guard streamGuard{ m_createdAppsStreamLock };
	std::shared_ptr<CreatedAppData> createdAppData;
	{
		const MSAPI::Lock::AtomicRW::Guard<MSAPI::Lock::WRITE> _{ m_portToCreatedAppLock };
		if (m_portToCreatedApp.contains(port)) [[unlikely]] {
			error = std::format("Port {} already belongs to a running app", port);
			return 0;
		}

		const auto result{ spawn() };
		if (result != 0) [[unlikely]] {
			error = std::format("Cannot start app \"{}\", id: {}. Error №{}: {}", installedAppData->type, hash, result,
				std::strerror(result));
			LOG_ERROR(error);
			m_portGenerator.Erase(port);
			return 0;
		}

		createdAppData = std::make_shared<CreatedAppData>(hash, pid, installedAppData);
		if (!m_portToCreatedApp.emplace(port, createdAppData).second) [[unlikely]] {
			error = std::format("Cannot register app with pid {} on port {}", pid, port);
			LOG_ERROR(error);
			return 0;
		}
	}

	LOG_INFO("App: {}, id: {} created with pid: {}", installedAppData->type, hash, pid);
	const auto serialize{ [&installedAppData, &createdAppData, port, pid](std::string& data) {
		data = std::format("{{\"created\":[{{\"type\":\"{}\",\"port\":{},\"pid\":{},\"creation time\":\"{}\"}}]}}",
			installedAppData->type, port, pid, createdAppData->created.ToString());
		return true;
	} };

	(void)m_streamsDistributor.SendData(
		{ MSAPI::Helper::StringHash32Uint("createdApps"), MSAPI::Protocol::WebSocket::Events::IdentityFilter{} },
		serialize);
	return port;
}

void Manager::CheckChildProcesses()
{
	pid_t pid [[indeterminate]];
	int status [[indeterminate]];
	uint16_t port [[indeterminate]];
	std::shared_ptr<CreatedAppData> createdAppData;

	while (true) {
		// Keep deletion ahead of the next creation on the same port, without holding the map lock during I/O.
		const MSAPI::Lock::Atomic::Guard streamGuard{ m_createdAppsStreamLock };
		pid = waitpid(-1, &status, WNOHANG);
		if (pid == 0) {
			return;
		}

		if (pid == -1) {
			const auto error{ errno };
			if (error == ECHILD) {
				return;
			}

			if (error == EINTR) {
				LOG_DEBUG("Waitpid error №{}: {}", error, std::strerror(error));
				continue;
			}

			LOG_WARNING("Waitpid error №{}: {}", error, std::strerror(error));
			return;
		}

		{
			// Remove the exact child under the same lock as lookup, before its port can be reused.
			const MSAPI::Lock::AtomicRW::Guard<MSAPI::Lock::WRITE> _{ m_portToCreatedAppLock };
			const auto it{ std::ranges::find_if(
				m_portToCreatedApp, [pid](const auto& data) { return data.second->pid == pid; }) };
			if (it == m_portToCreatedApp.end()) [[unlikely]] {
				LOG_WARNING("Reaped unregistered child process with PID {}", pid);
				continue;
			}

			port = it->first;
			createdAppData = std::move(it->second);
			m_portToCreatedApp.erase(it);
			m_portGenerator.Erase(port);
		}

		if (WIFEXITED(status)) {
			LOG_INFO("App: {}, port: {} with pid: {} is terminated with status: {}", createdAppData->appData->type,
				port, createdAppData->pid, WEXITSTATUS(status));
		}
		else {
			LOG_INFO("App: {}, port: {} with pid: {} is terminated", createdAppData->appData->type, port,
				createdAppData->pid);
		}

		const auto serialize{ [port](std::string& data) {
			data = std::format("{{\"deleted\":[{}]}}", port);
			return true;
		} };
		(void)m_streamsDistributor.SendData(
			{ MSAPI::Helper::StringHash32Uint("createdApps"), MSAPI::Protocol::WebSocket::Events::IdentityFilter{} },
			serialize);
	}
}

/*---------------------------------------------------------------------------------
Manager::InstalledAppData
---------------------------------------------------------------------------------*/

Manager::InstalledAppData::InstalledAppData(const std::string& type, const std::string& bin)
	: hasView{ false }
	, viewPortParameter{}
	, type{ type }
	, bin{ bin }
{
}

/*---------------------------------------------------------------------------------
Manager::CreatedAppData
---------------------------------------------------------------------------------*/

Manager::CreatedAppData::CreatedAppData(
	const size_t hash, const int pid, const std::shared_ptr<InstalledAppData>& appData)
	: hash{ hash }
	, pid{ pid }
	, appData{ appData }
{
}
