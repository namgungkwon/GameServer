#include "pch.h"
#include "LoginServerSession.h"

#include "LoginServerPacketHandler.h"

#include "DummyClient.h"

void LoginServerSession::OnDisconnected()
{
	DummyClientRef dummy = _owner.lock();
	if (dummy == nullptr)
		return;

	dummy->ReleaseLoginserver();
}

void LoginServerSession::OnRecvPacket(BYTE* buffer, int32 len)
{
	PacketSessionRef packetSession = GetPacketSessionRef();
	LoginServerPacketHandler::HandlePacket(packetSession, buffer, len);
}
