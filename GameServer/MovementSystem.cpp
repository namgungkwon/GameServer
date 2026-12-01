#include "pch.h"
#include "MovementSystem.h"
#include "zone.h"
#include "MovementComponent.h"
#include "GridMap.h"

#include "entity.h"
#include "Player.h"


///////////////////////////////////////////////////////
//	<	MovementSystem	>
///////////////////////////////////////////////////////
void MovementSystem::Update(ZoneRef zone, uint64 nowTick, uint64 deltaTime, OUT Vector<EntityRef>& movingPlayer)
{
	if (zone == nullptr)
		return;

	for (auto& [id, player] : zone->GetPlayers())
	{
		const MoveResult result = ProcessPlayerMove(player);
		if (result.changed == false)
			continue;

		// 정지한 순간의 최종 위치는 쓰로틀에 걸려도 반드시 전송한다.
		// (이후에는 새 이동이 없어 다시 전송될 기회가 없기 때문)
		if (result.settled || player->ShouldSendMovePacket(nowTick))
			movingPlayer.push_back(player);
	}
}

MovementSystem::MoveResult MovementSystem::ProcessPlayerMove(const PlayerRef& player)
{
	MoveResult result;

	if (player == nullptr)
		return result;

	MovementComponent* mc = player->GetComponent<MovementComponent>();
	if (mc == nullptr)
		return result;

	MoveSyncState& sync = mc->GetSyncState();

	// 상태와 무관하게 큐는 먼저 비운다. (죽은 동안 job이 쌓이는 것 방지)
	const Vector<MoveJob> rawJobs = mc->GetPendingJob();

	if (player->GetState() == EntityState::Dead)
		return result;

	// tick이 엄격히 증가하는 보고만 사용한다. (역전/중복은 uint64 언더플로로 이어진다)
	Vector<MoveJob> jobs;
	jobs.reserve(rawJobs.size());
	for (const MoveJob& job : rawJobs)
	{
		if (jobs.empty() == false && job.sendClientTick <= jobs.back().sendClientTick)
			continue;

		jobs.push_back(job);
	}

	// [0]은 기준 job. 새 보고가 없으면 처리할 구간이 없다.
	if (jobs.size() < 2)
		return result;

	// 시간 기준은 실제 시간을 쓴다. (Scene 틱 시각은 밀린 만큼 뒤처질 수 있고, 스킬 후딜도 GetTickCount64 기준)
	const uint64 now = ::GetTickCount64();


	// ---------------------------------------------------------------
	// [1] 재동기화 대기: 보정 위치에서 보낸 첫 보고(ack)가 올 때까지 옛 보고를 버린다.
	// ---------------------------------------------------------------
	if (sync.awaitingResync)
	{
		const Vector3 serverLocation = player->GetLocation();

		size_t k = 0;
		while (k < jobs.size() && serverLocation.Distance2DSq(jobs[k].location) > Config::Validation::MOVE_RESYNC_ACK_DISTANCESQ)
			++k;

		if (k == jobs.size())
		{
			// 클라가 보정을 적용하지 않고 있으면 주기적으로 다시 보낸다.
			if (now - sync.resyncStartTick > Config::Validation::MOVE_RESYNC_TIMEOUT_MS)
			{
				sync.resyncStartTick = now;
				NotifyCorrection(player);
			}
			return result;
		}

		sync.awaitingResync = false;
		jobs.erase(jobs.begin(), jobs.begin() + k);

		if (jobs.size() < 2)
			return result;
	}

	// ---------------------------------------------------------------
	// [2] 시간 예산: 서버의 실제 경과 시간만큼 쌓이고(상한 있음), 이동 구간에서 소모된다.
	// ---------------------------------------------------------------
	const int64 maxBudget = Config::Validation::MOVE_TIME_BUDGET_MAX_MS;
	const uint64 elapsed = (now > sync.budgetServerTick) ? (now - sync.budgetServerTick) : 0; // 마지막 갱신 후 흐른 시간
	sync.budgetServerTick = now;

	int64 budget = UtilMath::Min(sync.timeBudgetMs + static_cast<int64>(elapsed), maxBudget); // 클라이언트가 이동할 수 있는 누적 시간 예산

	// ---------------------------------------------------------------
	// [3] 구간 검증
	// ---------------------------------------------------------------
	const bool	canMove = mc->CanMove(now);
	const float	speed = mc->GetMoveSpeed();

	const Vector3 startLocation = player->GetLocation();
	Vector3 location = startLocation;
	float yaw = player->GetYaw();
	uint64 processedTick = mc->GetLastMoveProcessedClientTick();

	bool settled = false;
	bool violated = false;

	Violation violation;

	for (size_t i = 1; i < jobs.size(); ++i)
	{
		const MoveJob& from = jobs[i - 1];
		const MoveJob& to = jobs[i];

		// 후딜 중: 클라 보고를 수용하지 않고 서버 위치를 유지한다. (위반으로 보지도 않는다)
		// 서버는 후딜 시작 시각을 클라 tick으로 알 수 없어서, 후딜 직전까지의 정상 이동 보고와 구분할 수 없기 때문이다.
		// 후딜 중에 움직인 클라는 후딜이 끝난 뒤 연속성 검사에서 걸러진다.
		if (canMove == false)
		{
			sync.frozen = true;
			continue;
		}

		// (1) 연속성: 기준 위치가 서버가 인정한 위치에서 크게 벗어나 있으면 거부 (순간이동 방어)
		//     후딜이 끝난 직후 첫 구간만 한도를 넓게 본다.
		const float continuityLimit = Config::Validation::MOVE_SNAP_DISTANCE * (sync.frozen ? Config::Validation::MOVE_FROZEN_LIMIT_MULT : 1.f);
		const float continutyLimitSq = continuityLimit * continuityLimit;
		if (from.location.Distance2DSq(location) > continutyLimitSq)
		{
			violated = true;
			violation = Violation{ L"continuity", i, from.location.Distance2D(location), continuityLimit, 0, location, from.location, false };
			break;
		}
		sync.frozen = false;

		// (2) 속도: 클라가 이 구간에서 스스로 이동했다고 주장하는 거리가 한도 이내인가
		uint64 dtMs = UtilMath::Min(to.sendClientTick - from.sendClientTick, Config::Validation::MOVE_MAX_JOB_DELTA_MS);
		float allowed = Config::Validation::MOVE_REACH_EPSILON;

		if (from.velocity.IsZero() == false)
		{
			dtMs = UtilMath::Min(dtMs, static_cast<uint64>(UtilMath::Max(budget, (int64)0)));
			budget -= static_cast<int64>(dtMs);
			allowed += speed * (static_cast<float>(dtMs) * 0.001f) * Config::Validation::MOVE_SPEED_TOLERANCE;
		}

		const float claimedSq = from.location.Distance2DSq(to.location);

		if (claimedSq > (allowed * allowed))
		{
			violated = true;
			violation = Violation{ L"speed", i, std::sqrt(claimedSq), allowed, dtMs, location, to.location, true};
			break;
		}

		// (3) 지형
		if (GGridMap->CanGo(to.location) == false)
		{
			violated = true;
			violation = Violation{ L"terrain", i, std::sqrt(claimedSq), allowed, dtMs, location, to.location, false };
			
			break;
		}

		// 수용
		location = to.location;
		yaw = to.yaw;
		processedTick = to.sendClientTick;
		settled = to.velocity.IsZero();
	}

	sync.timeBudgetMs = budget;

	// ---------------------------------------------------------------
	// [4] 결과 반영
	// ---------------------------------------------------------------
	mc->SetLastMoveProcessedClientTick(processedTick);

	const bool locationChanged = location.Distance2DSq(startLocation) > 0.f;
	const bool yawChanged = (yaw != player->GetYaw());

	if (locationChanged)
	{
		player->SetLocation(location);
		player->SetDirtyFlag(PLAYER_DIRTY_PLAYER_DETAIL);
	}

	if (yawChanged)
		player->SetYaw(yaw);

	if (violated)
	{
		LOG_WARN(L"[MoveViolation] " + std::wstring(violation.reason)
			+ L" seg: " + std::to_wstring(violation.segment)
			+ L" dt: " + std::to_wstring(violation.dtMs)
			+ L" claimed: " + std::to_wstring(violation.claimed) + L"/" + std::to_wstring(violation.allowed)
			+ L" speed: " + std::to_wstring(speed)
			+ L" server: (" + std::to_wstring(violation.serverLocation.x) + L", " + std::to_wstring(violation.serverLocation.y) + L")"
			+ L" client: (" + std::to_wstring(violation.clientLocation.x) + L", " + std::to_wstring(violation.clientLocation.y) + L")");

		if (violation.isSpeed && GServerStats)
			GServerStats->game.suspiciousPacket.fetch_add(1);

		// 보정은 한 번만 보내고, 클라가 보정 위치에서 보고할 때까지 옛 보고는 버린다.
		sync.awaitingResync = true;
		sync.resyncStartTick = now;
		NotifyCorrection(player);
	}

	result.changed = locationChanged || yawChanged;
	result.settled = settled;
	return result;
}

void MovementSystem::NotifyCorrection(const PlayerRef& player)
{
	ZoneRef zone = player->GetZone();
	if (zone == nullptr)
		return;

	Protocol::GC_MOVE_CORRECTION pkt;
	player->MakePkt(*pkt.mutable_posdata());
	zone->PacketSend(pkt, player);
}