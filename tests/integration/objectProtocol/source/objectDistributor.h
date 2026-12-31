/**************************
 * @file        objectDistributor.h
 * @date        2023-12-16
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

#ifndef MSAPI_INTEGRATION_TEST_OBJECT_DISTRIBUTOR_H
#define MSAPI_INTEGRATION_TEST_OBJECT_DISTRIBUTOR_H

#include "../../../../library/source/help/typeSignature.inl"
#include "../../../../library/source/protocol/object.inl"
#include "../../../../library/source/server/server.inl"
#include "../../../../library/source/test/actionsCounter.inl"
#include "commonStructures.h"

/**************************
 * @brief Object distributor for MSAPI tests of object protocol.
 *
 * @brief Can send objects of type: InstrumentStructure, OrderStructure.
 */
class ObjectDistributor : public MSAPI::Server, MSAPI::Protocol::Object::Distributor<FilterStructure> {
private:
	std::set<InstrumentStructure> m_instruments;
	std::set<OrderStructure> m_orders;

	MSAPI::ActionsCounter m_unhandledActions;
	uint64_t m_lastConnectionId{};
	mutable MSAPI::Lock::AtomicRW m_distributionLock;

public:
	ObjectDistributor();

	// MSAPI::Server
	void HandleBuffer(MSAPI::RecvBuffer& recvBuffer) final;
	// MSAPI::Application
	void HandleIncomeDisconnect(const std::shared_ptr<MSAPI::Connection::Data>& connectionData) final
	{
		MSAPI::Protocol::Object::Distributor<FilterStructure>::ClearActiveStreamsForConnectionId(
			connectionData->GetConnectionId());
	}
	// MSAPI::Protocol::Object::Distributor
	void HandleNewStreamOpened(MSAPI::Protocol::Object::Distributor<FilterStructure>::StreamData& streamData) final;

	void SetInstrument(const InstrumentStructure& instrument);
	void SetOrder(const OrderStructure& order);
	void Clear();

	FORCE_INLINE void StopDistribution() noexcept { Distributor::Stop(); }

	FORCE_INLINE void CloseConnection()
	{
		const auto connectionData{ GetConnectionData(m_lastConnectionId) };
		if (connectionData == nullptr) {
			LOG_ERROR("No connection data for connection id: {}", m_lastConnectionId);
			return;
		}

		connectionData->GetConnection().Close(MSAPI::Connection::CloseReason::Normal);
	}

	FORCE_INLINE [[nodiscard]] uint64_t GetUnhandledActions() const noexcept
	{
		return m_unhandledActions.GetActionsNumber();
	}

	FORCE_INLINE [[nodiscard]] MSAPI::Lock::AtomicRW& GetDistributionLock() const noexcept
	{
		return m_distributionLock;
	}

private:
	std::function<bool(const MSAPI::Protocol::Object::FilterBase* filter, const InstrumentStructure& instrument)>
		m_predicateForInstrument
		= [](const MSAPI::Protocol::Object::FilterBase* filter, const InstrumentStructure& instrument) {
			  if (filter->GetFilterObjectHash() == MSAPI::TypeSignature<FilterStructure>::GetHash()) {
				  for (const auto& filter :
					  reinterpret_cast<const MSAPI::Protocol::Object::Filter<FilterStructure>*>(filter)->GetObjects()) {

					  if (instrument.figi == filter.figi) {
						  LOG_PROTOCOL("Object figi: {} match with filter figi: {}", instrument.figi, filter.figi);
						  return true;
					  }
				  }
			  }
			  else {
				  LOG_ERROR("Unknown filter's object hash: {}", filter->GetFilterObjectHash());
			  }
			  return false;
		  };

	std::function<bool(const MSAPI::Protocol::Object::FilterBase* filter, const OrderStructure& order)>
		m_predicateForOrder = [](const MSAPI::Protocol::Object::FilterBase* filter, const OrderStructure& order) {
			if (filter->GetFilterObjectHash() == MSAPI::TypeSignature<FilterStructure>::GetHash()) {
				for (const auto& filter :
					reinterpret_cast<const MSAPI::Protocol::Object::Filter<FilterStructure>*>(filter)->GetObjects()) {

					if (order.figi == filter.figi) {
						LOG_PROTOCOL("Object figi: {} match with filter figi: {}", order.figi, filter.figi);
						return true;
					}
				}
			}
			else {
				LOG_ERROR("Unknown filter's object hash: {}", filter->GetFilterObjectHash());
			}
			return false;
		};
};

#endif // MSAPI_INTEGRATION_TEST_OBJECT_DISTRIBUTOR_H