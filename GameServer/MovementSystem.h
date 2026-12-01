#pragma once

#include "MovementComponent.h"


struct Violation
{
	const wchar_t* reason = nullptr;
	size_t			segment = 0;
	float			claimed = 0.f;
	float			allowed = 0.f;
	uint64			dtMs = 0;
	Vector3			serverLocation;
	Vector3			clientLocation;
	bool			isSpeed = false;	// 속도 위반(의심 패킷)인지
};

///////////////////////////////////////////////////////
//	<	MovementSystem	>
///////////////////////////////////////////////////////
class MovementSystem
{
public:
	static void			Update(ZoneRef zone, uint64 nowTick, uint64 deltaTime, OUT Vector<EntityRef>& movingPlayer);

private:
	struct MoveResult
	{
		bool changed = false;	// 위치 또는 yaw가 바뀜
		bool settled = false;	// 마지막으로 처리한 job이 정지 상태 (최종 위치는 쓰로틀과 무관하게 전송해야 함)
	};

	static MoveResult	ProcessPlayerMove(const PlayerRef& player);

	static void			NotifyCorrection(const PlayerRef& player);
};