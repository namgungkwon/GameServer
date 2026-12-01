#include "pch.h"
#include "GameServerSession.h"

#include "GameServerPacketHandler.h"

#include "DummyClient.h"

void GameServerSession::OnDisconnected()
{
	DummyClientRef dummy = _owner.lock();
	if (dummy == nullptr)
		return;

	dummy->ReleaseGameServer();
}

void GameServerSession::OnRecvPacket(BYTE* buffer, int32 len)
{
	PacketSessionRef packetSession = GetPacketSessionRef();
	GameServerPacketHandler::HandlePacket(packetSession, buffer, len);
}
