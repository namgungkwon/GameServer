#include "pch.h"
#include "GameScene.h"
#include "Zone.h"
#include "World.h"

#include "Entity.h"
#include "Player.h"


///////////////////////////////////////////////////////
//	<	GameScene	>
///////////////////////////////////////////////////////
void GameScene::StartUpdate()
{
	_lastUpdateTick = ::GetTickCount64();
	Update();
}

void GameScene::Update()
{
	Profile profile0(L"GameScene::Update()");

	const uint64 now = ::GetTickCount64();
	const uint64 updateTickMs = Config::World::WORLD_UPDATE_TICK;

	const uint64 expectedTickCount = _lastUpdateTick + updateTickMs;
	uint64 deltaTime = (now - _lastUpdateTick);
	if (deltaTime < updateTickMs)
		deltaTime = updateTickMs;
	if (deltaTime > Config::World::WORLD_UPDATE_TICK_MAX)
		deltaTime = Config::World::WORLD_UPDATE_TICK_MAX;

	_lastUpdateTick = expectedTickCount;
	const uint64 nextDelay = (expectedTickCount > now) ? expectedTickCount - now : 0;
	DoTimer(nextDelay, &GameScene::Update);

	if (GServerStats)
	{	
		if (now > expectedTickCount)
		{
			const uint64 lagMs = deltaTime - updateTickMs;
			GServerStats->game.lagTickCount.fetch_add(1);
			GServerStats->game.lagTickMs.fetch_add(lagMs);

			const uint64 prevMax = GServerStats->game.lagTickMaxMs.load();
			if (lagMs > prevMax)
			{
				GServerStats->game.lagTickMaxMs.store(lagMs);
			}
		}

		GServerStats->game.tickCount.fetch_add(1);
	}


	
	{
		Profile profile(L"ZoneUpdate");
		for (const ZoneRef& zone : _zones)
		{
			zone->Update(_lastUpdateTick, deltaTime);
		}
	}
	
	{
		Profile profile(L"ProcessMovingEntity");
		ProcessMovingEntity();
	}

	{
		Profile profile(L"ClearPendingJobs");
		for (const ZoneRef& zone : _zones)
		{
			zone->ClearPengingJobs();
		}
	}

	{
		if (now < _lastDBUpdateTick)
			return;

		_lastDBUpdateTick = now + Config::Player::DB_UPDATE_TICK;

		Profile profile(L"DB Save");
		for (const ZoneRef& zone : _zones)
		{
			zone->UpdatePlayerDB();
		}
	}
}

void GameScene::ProcessMovingEntity()
{
	for (const ZoneRef& zone : _zones)
	{
		Vector<EntityRef>& movingEntityList = zone->GetMovingEntity();

		for (const EntityRef& entity : movingEntityList)
		{
			ZoneRef oldZone = entity->GetZone();
			ZoneRef newZone = GWorld->GetZoneByPos(entity->GetLocation());

			MoveResultRef result = GWorld->GetMoveResult(oldZone, newZone);
			if (result == nullptr)
				continue;

			if (oldZone != newZone)
				HandleZoneChanged(entity, oldZone, newZone);

			BroadcastMoveResult(result->enterZones, entity, VISION_TYPE::SPAWN);
			BroadcastMoveResult(result->leaveZones, entity, VISION_TYPE::DESPAWN);
			BroadcastMoveResult(result->keepZones, entity, VISION_TYPE::MOVE);
		}

		movingEntityList.clear();
	}
}

void GameScene::HandleZoneChanged(EntityRef entity, ZoneRef oldZone, ZoneRef newZone)
{
	if (oldZone == nullptr || newZone == nullptr)
		return;

	GameSceneRef oldScene = oldZone->GetScene();
	GameSceneRef newScene = newZone->GetScene();

	oldZone->LeaveZone(entity);

	if (oldScene != newScene)
	{
		newScene->DoAsync([newScene = std::move(newScene), newZone = std::move(newZone), entity = std::move(entity)]()
			{
				entity->SetZone(newZone);
				entity->SetScene(newScene);
				newZone->EnterZone(entity);
			});
	}
	else
	{
		entity->SetZone(newZone);
		newZone->EnterZone(entity);
	}
}

EntityRef GameScene::FindNearestPlayer(const Vector<ZoneRef>& zones, Vector3 location, float searchRange)
{
	float searchRangeSq = searchRange * searchRange;
	EntityRef target = nullptr;
	float minRangeSq = 1000000000.f;
	for (const ZoneRef& zone : zones)
	{
		for (auto& [id, player] : zone->GetPlayers())
		{
			if (player->GetState() == EntityState::Dead)
				continue;

			float rangeSq = location.DistanceSq(player->GetLocation());
			if (rangeSq < minRangeSq)
			{
				minRangeSq = rangeSq;
				target = player;
			}
		}
	}

	return minRangeSq < searchRangeSq ? target : nullptr;
}

void GameScene::BroadcastMoveResult(const Vector<ZoneRef>& zones, EntityRef entity, VISION_TYPE type)
{
	if (zones.size() == 0)
		return;

	auto fn = [type](const Vector<ZoneRef>& zones, const EntityRef& entity) {

		switch (type)
		{
		case VISION_TYPE::SPAWN:
		{
			for (const ZoneRef& zone : zones)
			{
				zone->AddPendingSpawn(entity);

				if (entity->GetType() == Protocol::OBJECT_CATEGORY_PLAYER)
				{
					zone->SpawnPktToEnterPlayer(static_pointer_cast<Player>(entity));
				}
			}
		}
		break;
		case VISION_TYPE::DESPAWN:
		{
			for (const ZoneRef& zone : zones)
			{
				zone->AddPendingDespawn(entity->GetObjectId());

				if (entity->GetType() == Protocol::OBJECT_CATEGORY_PLAYER)
				{
					zone->DespawnPktToLeavePlayer(static_pointer_cast<Player>(entity));
				}
			}
		}
		break;
		case VISION_TYPE::MOVE:
		{
			for (const ZoneRef& zone : zones)
				zone->AddPendingMove(entity);
		}
		break;
		}
		};

	HashMap<GameScene*, Vector<ZoneRef>> list;
	for (const ZoneRef& zone : zones)
		list[zone->GetScene().get()].push_back(zone);

	for (auto& [scene, zones] : list)
	{
		if (scene == this)
		{
			fn(zones, entity);
		}
		else
		{
			scene->DoAsync([fn, zones = std::move(zones), entity]() { fn(zones, entity); });
		}
	}
}

void GameScene::BroadCastAdjacentZone(const ZoneRef& zone, const SendBufferRef& sendBuffer, uint64 exceptId)
{
	HashMap<GameScene*, Vector<ZoneRef>> adjacentZoneInfo;
	zone->GetAdjacentZoneInfo(OUT adjacentZoneInfo);


	for (auto& [scene, zones] : adjacentZoneInfo)
	{
		if (scene == this)
		{
			for (const ZoneRef& zone : zones)
				zone->BufferBroadCast(sendBuffer, exceptId);
		}
		else
		{
			scene->DoAsync([zones = std::move(zones), sendBuffer, exceptId]() {
				for (const ZoneRef& zone : zones)
					zone->BufferBroadCast(sendBuffer, exceptId);
				});
		}
	}
}

void GameScene::BroadCast(SendBufferRef sendBuffer, uint64 exceptId)
{
	for (const auto& zone : _zones)
	{
		zone->BufferBroadCast(sendBuffer, exceptId);
	}
}
