#pragma once


///////////////////////////////////////////////////////
//	<	GameConfig	>
///////////////////////////////////////////////////////
namespace Config
{
	namespace Packet
	{
		static constexpr uint32 SPAWNPACKET_BYTES = 382;
		static constexpr uint32 DESPAWNPACKET_BYTES = 11;
		static constexpr uint32 MOVEPACKET_BYTES = 39; 

		static constexpr uint32 MAXCOUNT_SPAWNPKT = (Config::Buffer::SEND_BUFFER_CHUNK_SIZE - sizeof(PacketHeader)) / SPAWNPACKET_BYTES;
		static constexpr uint32 MAXCOUNT_DESPAWNPKT = (Config::Buffer::SEND_BUFFER_CHUNK_SIZE - sizeof(PacketHeader)) / DESPAWNPACKET_BYTES;
		static constexpr uint32 MAXCOUNT_MOVEPKT = (Config::Buffer::SEND_BUFFER_CHUNK_SIZE - sizeof(PacketHeader)) / MOVEPACKET_BYTES;
	}

	namespace World
	{
		static constexpr uint64 WORLD_UPDATE_TICK = 50;
		static constexpr uint64 WORLD_UPDATE_TICK_MAX = WORLD_UPDATE_TICK * 2;
	}

	namespace AI
	{
		static constexpr uint64 PLAYER_FIND_TICK = 500;
		static constexpr uint64 PATH_FIND_TICK = 500;
	}

	namespace Player
	{
		static constexpr float pos_x = 50000.f;
		static constexpr float pos_y = 50000.f;
		static constexpr float pos_z = 0.f;

		static constexpr uint64 SEND_MOVE_TERM = 500;
		static constexpr uint64 SEND_WORLDCHAT_TERM = 30000;

		static constexpr uint64 DB_UPDATE_TICK = 5000;
	}

	namespace Validation
	{
		// ---------------------------------------------------------------
		// Attack
		// ---------------------------------------------------------------
		static constexpr float		ATTACK_TOLERANCE_LENGTH = 50.f;

		// 서버 위치에 아직 반영되지 않은 이동 시간으로 인정하는 최대값(ms).
		// 오래 정지해 있다가 공격해도 허용 거리가 무한정 커지지 않게 한다.
		static constexpr uint64		ATTACK_MAX_UNPROCESSED_MS = 500;

		// 허용 거리의 "제곱"에 곱하는 배율 (4 = 거리 2배까지 허용)
		static constexpr float		ATTACK_TOLERANCE_MULT = 4.f;

		// ---------------------------------------------------------------
		// Move (클라 위치를 서버가 검증해서 수용하는 방식)
		// ---------------------------------------------------------------
		// 한 구간(보고와 보고 사이)에 인정하는 최대 시간(ms).
		// 클라가 tick을 크게 벌려서 보내는 스피드핵 방어 + 클라 프레임 끊김 허용.
		static constexpr uint64		MOVE_MAX_JOB_DELTA_MS = 1000;

		// 시간 예산 상한(ms). 서버의 실제 경과 시간만큼 쌓이고 이동 구간에서 소모된다.
		// 네트워크 지연으로 보고가 몰려 와도 이 한도까지는 처리된다.
		static constexpr int64		MOVE_TIME_BUDGET_MAX_MS = 1500;

		// 구간 이동 거리 한도 = 서버 속도 * 구간 시간 * MOVE_SPEED_TOLERANCE + MOVE_REACH_EPSILON
		// 클라는 프레임 단위로 위치를 갱신하므로 프레임 지터가 섞인다. 로그의 claimed 값을 보며 줄여 나갈 것.
		static constexpr float		MOVE_SPEED_TOLERANCE = 1.3f;
		static constexpr float		MOVE_REACH_EPSILON = 2.f;

		// 서버가 인정한 위치와 클라 보고 위치가 이 거리 이상 벗어나면 거부한다. (순간이동 방어)
		// 속도 * 0.3초 이상으로 둘 것. (속도 300이면 90 이상)
		static constexpr float		MOVE_SNAP_DISTANCE = 100.f;

		// 스킬 후딜이 끝난 직후 첫 구간의 연속성 한도 배율 (MOVE_SNAP_DISTANCE * 이 값)
		static constexpr float		MOVE_FROZEN_LIMIT_MULT = 2.f;

		// 보정 패킷을 보낸 뒤, 이 거리 이내에서 온 첫 보고를 "보정을 적용했다는 ack"로 본다.
		static constexpr float		MOVE_RESYNC_ACK_DISTANCESQ = 400.f;

		// ack가 오지 않을 때 보정 패킷을 다시 보내는 간격(ms)
		static constexpr uint64		MOVE_RESYNC_TIMEOUT_MS = 1000;
	}
};