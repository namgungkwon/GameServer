#include "pch.h"
#include "MovementComponent.h"


///////////////////////////////////////////////////////
//	<	MovementComponent	>
///////////////////////////////////////////////////////
void MovementComponent::Init(float moveSpeed)
{
	SetMoveSpeed(moveSpeed);
	_moveDelayEndTick = 0;
}

void MovementComponent::ResetBase(const Vector3& location, float yaw)
{
	WRITE_LOCK;

	MoveJob base;
	base.location = location;
	base.velocity = Vector3();
	base.yaw = yaw;
	base.sendClientTick = 0;

	_pendingJob.clear();
	_pendingJob.push_back(base);

	_syncState = MoveSyncState();
	_syncState.awaitingResync = true;
	_syncState.resyncStartTick = ::GetTickCount64();
	_lastMoveProcessedClientTick = 0;
}

void MovementComponent::PushPendingJob(MoveJob job)
{
	WRITE_LOCK;

	if (job.sendClientTick < _pendingJob.back().sendClientTick)
		return;

	if (_pendingJob.size() >= MAX_PENDING_JOBS)
		_pendingJob.erase(_pendingJob.begin() + 1);

	_pendingJob.push_back(std::move(job));
}

Vector<MoveJob> MovementComponent::GetPendingJob()
{
	WRITE_LOCK;

	if (_pendingJob.size() < 2)
		return Vector<MoveJob>();

	Vector<MoveJob> ret = std::move(_pendingJob);

	_pendingJob.clear();
	_pendingJob.push_back(ret.back());

	return ret;
}
