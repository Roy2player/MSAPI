/**************************
 * @file        manager.h
 * @date        2024-04-10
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

#ifndef MSAPI_INTEGRATION_TEST_MANAGER_H
#define MSAPI_INTEGRATION_TEST_MANAGER_H

#include "../../../../library/source/server/server.inl"
#include "../../../../library/source/test/actionsCounter.inl"

/**************************
 * @brief Manager for MSAPI tests of application handlers based on standard protocol.
 */
class Manager : public MSAPI::Server, public MSAPI::ActionsCounter {
private:
	std::shared_ptr<MSAPI::Connection::Data> m_clientConnection;
	std::shared_ptr<MSAPI::Connection::Data> m_outcomeConnection;
	std::shared_ptr<MSAPI::Connection::Data> m_activeConnection;
	std::string m_metadata;
	std::map<uint64_t, std::variant<standardTypes>> m_parametersResponse;
	MSAPI::ActionsCounter m_unhandledActions;

	static constexpr size_t helloForHelloCipher{ 59837493028 };

public:
	// MSAPI::Server
	void HandleBuffer(MSAPI::RecvBuffer& recvBuffer) final;
	// MSAPI::Application
	void HandleRunRequest() final;
	void HandlePauseRequest() noexcept final;
	void HandleModifyRequest(const std::map<uint64_t, std::variant<standardTypes>>& parametersUpdate) final;
	void HandleHello(const std::shared_ptr<MSAPI::Connection::Data>& connectionData) final;
	void HandleMetadata(
		const std::shared_ptr<MSAPI::Connection::Data>& connectionData, std::string_view metadata) final;
	void HandleParameters(const std::shared_ptr<MSAPI::Connection::Data>& connectionData,
		const std::map<uint64_t, std::variant<standardTypes>>& parameters) final;
	void HandleIncomeDisconnect(const std::shared_ptr<MSAPI::Connection::Data>& connectionData) final;

	void UseOutcomeConnection();
	void UseClientConnection();
	void SendData(const MSAPI::Protocol::Standard::Data& data);
	void SendActionRun();
	void SendActionPause();
	void SendActionDelete();
	void SendActionHello();
	void SendMetadataRequest();
	void SendParametersRequest();
	void SendMetadataResponse();
	void SendParametersResponse();
	std::string GetParameters() const;
	const std::string& GetMetadata() const noexcept;
	const std::map<uint64_t, std::variant<standardTypes>>& GetParametersResponse() const noexcept;
	void Stop();
	size_t GetUnhandledActions() const noexcept;
};

#endif // MSAPI_INTEGRATION_TEST_MANAGER_H