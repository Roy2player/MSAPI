/**************************
 * @file        objectDistributor.cpp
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

#include "objectDistributor.h"

ObjectDistributor::ObjectDistributor()
	: MSAPI::Protocol::Object::Distributor<FilterStructure>{ *static_cast<const Application*>(this) }
{
	MSAPI::Application::SetState(MSAPI::Application::State::Running);
}

void ObjectDistributor::HandleBuffer(MSAPI::RecvBuffer& recvBuffer)
{
	m_lastConnectionId = recvBuffer.GetConnectionId();

	MSAPI::DataHeader header{ recvBuffer.GetBuffer() };

	if (header.GetCipher() == 2666999999) {
		if (!recvBuffer.RecvAdditional(header.GetBufferSize())) {
			return;
		}

		MSAPI::Protocol::Object::Data data{ std::move(header), recvBuffer.GetBuffer() };

		const void* object;
		MSAPI::Protocol::Object::Data::GetPointerToObjectInBuffer(&object, recvBuffer.GetData());

		if (data.GetObjectHash() == MSAPI::TypeSignature<MSAPI::Protocol::Object::StreamStateResponse>::GetHash()) {
			Distributor::StreamExternalAction(data.GetStreamId(), recvBuffer.GetConnectionId(),
				reinterpret_cast<const MSAPI::Protocol::Object::StreamStateResponse*>(object));
			return;
		}

		if (data.GetObjectHash() == MSAPI::TypeSignature<MSAPI::Protocol::Object::Filter<FilterStructure>>::GetHash()
			|| data.GetObjectHash() == MSAPI::TypeSignature<FilterStructure>::GetHash()) {

			Distributor::Collect<FilterStructure>(recvBuffer.GetConnectionData(), data, object);
			return;
		}

		m_unhandledActions.IncrementActionsNumber();
		LOG_ERROR("Unknown object protocol data: {}", data.ToString());
	}

	m_unhandledActions.IncrementActionsNumber();
	LOG_ERROR("Unknown protocol: {}", header.ToString());
}

void ObjectDistributor::SetInstrument(const InstrumentStructure& instrument)
{
	LOG_DEBUG("New instrument is added");
	{
		const MSAPI::Lock::AtomicRW::Guard<MSAPI::Lock::WRITE> _{ m_distributionLock };
		Distributor::SendNewObject(instrument, m_predicateForInstrument);
	}
	m_instruments.emplace(instrument);
}

void ObjectDistributor::SetOrder(const OrderStructure& order)
{
	LOG_DEBUG("New order is added");
	{
		const MSAPI::Lock::AtomicRW::Guard<MSAPI::Lock::WRITE> _{ m_distributionLock };
		Distributor::SendNewObject(order, m_predicateForOrder);
	}
	m_orders.emplace(order);
}

void ObjectDistributor::HandleNewStreamOpened(
	MSAPI::Protocol::Object::Distributor<FilterStructure>::StreamData& streamData)
{
	const auto streamObjectHash{ streamData.GetStreamObjectHash() };

	{
		const MSAPI::Lock::AtomicRW::Guard<MSAPI::Lock::WRITE> _{ m_distributionLock };

		if (MSAPI::TypeSignature<InstrumentStructure>::GetHash() == streamObjectHash) {
			(void)Distributor::SendObjectsToStream(streamData, m_instruments, m_predicateForInstrument);
			return;
		}
		if (MSAPI::TypeSignature<OrderStructure>::GetHash() == streamObjectHash) {
			(void)Distributor::SendObjectsToStream(streamData, m_orders, m_predicateForOrder);
			return;
		}
	}

	m_unhandledActions.IncrementActionsNumber();
	LOG_ERROR("Unknown hash for opening stream: {}", streamObjectHash);
}

void ObjectDistributor::Clear()
{
	m_instruments.clear();
	m_orders.clear();
}