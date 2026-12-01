#pragma once
#include "Entity.h"

struct MoveJob
{
	Vector3 location;
	Vector3 velocity;
	float yaw;
	uint64 sendClientTick;
};

// 이동 검증 상태 (게임 틱 스레드에서만 접근)
struct MoveSyncState
{
	// 서버가 보정 패킷을 보낸 뒤, 클라가 보정 위치에서 보낸 첫 보고(ack)를 기다리는 중.
	// 이 동안은 보정 적용 전에 보낸 옛 보고를 모두 버린다.
	bool	awaitingResync = false;
	uint64	resyncStartTick = 0;

	// 스킬 후딜(CanMove == false) 동안 클라 보고를 수용하지 않았다. 후딜이 끝난 뒤 첫 구간은 연속성 한도를 넓게 본다.
	// (후딜 동안 서버 위치는 멈춰 있고 클라는 후딜 직전까지 이동했기 때문에 그만큼 뒤처져 있다)
	bool	frozen = false;

	// 시간 예산: 서버의 실제 경과 시간만큼 쌓이고, 이동 구간의 클라 시간만큼 소모된다.
	// 클라가 tick을 실제보다 빠르게 흘려 보내는 스피드핵을 막는다.
	int64	timeBudgetMs = 1000;
	uint64	budgetServerTick = 0;
};

///////////////////////////////////////////////////////
//	<	MovementComponent	>
///////////////////////////////////////////////////////
class MovementComponent final : public IObjectComponent
{
public:
	static constexpr size_t MAX_PENDING_JOBS = 64;

public:
	MovementComponent(EntityRef& owner) : IObjectComponent(owner) {};
public:
	void			Init(float moveSpeed);

	void			ResetBase(const Vector3& location, float yaw);

public:
	bool			CanMove(uint64 now)						{ return now > _moveDelayEndTick; }

	MoveSyncState& GetSyncState() { return _syncState; }

	void			PushPendingJob(MoveJob job);
	Vector<MoveJob>	GetPendingJob();

	void			SetMoveSpeed(float moveSpeed)			{ _moveSpeed = UtilMath::Max(moveSpeed, 0.f); }
	float			GetMoveSpeed()							{ return _moveSpeed; }

	void			SetMoveDelayEndTick(uint64 endTick)		{ if (endTick > _moveDelayEndTick) _moveDelayEndTick = endTick; }
	uint64			GetMoveDelayEndTick()					{ return _moveDelayEndTick; }

private:
	USE_LOCK;
	Vector<MoveJob>	_pendingJob;

private:
	MoveSyncState			_syncState;
	GETSET(uint64,			_lastMoveProcessedClientTick, LastMoveProcessedClientTick);

private:
	float			_moveSpeed					= 0.f;
	uint64			_moveDelayEndTick			= 0;// 스킬을 썼을때나 이상이 있을 때 moveDelay를 설정
};