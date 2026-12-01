#pragma once


///////////////////////////////////////////////////////
//	<	Vector	>
///////////////////////////////////////////////////////
struct Vector3
{
    Vector3() = default;
    Vector3(float x, float y, float z) : x(x), y(y), z(z) {};

    Vector3         operator+(const Vector3& rhs) const { return { x + rhs.x, y + rhs.y, z + rhs.z }; }
    Vector3         operator-(const Vector3& rhs) const { return { x - rhs.x, y - rhs.y, z - rhs.z }; }
    Vector3         operator*(float s)          const { return { x * s,   y * s,   z * s }; }
    Vector3         operator/(float s)          const { return { x / s, y / s, z / s }; }
    bool            operator==(const Vector3& rhs) const { return x == rhs.x && y == rhs.y && z == rhs.z; }

    float           LengthSq() const { return x * x + y * y + z * z; }
    float           Length() const { return ::sqrt(LengthSq()); }

    float           Length2DSq() const { return x * x + y * y; }
    float           Length2D() const { return ::sqrt(Length2DSq()); }

    float           DistanceSq(const Vector3& rhs) const { return (*this - rhs).LengthSq(); }
    float           Distance(const Vector3& ths)   const { return (*this - ths).Length(); }
    float           Distance2DSq(const Vector3& rhs) const { return (*this - rhs).Length2DSq(); }
    float           Distance2D(const Vector3& rhs) const { return (*this - rhs).Length2D(); }

    bool            IsZero() const { return LengthSq() < 1e-12f; }

    float           Dot(const Vector3& o) const { return x * o.x + y * o.y + z * o.z; }

    Vector3         Normalized() const
    {
        float len = Length();
        if (len < 1e-6f) return { 0.f, 0.f, 0.f };
        return { x / len, y / len, z / len };
    }


public:    
    float           x = 0.f;
    float           y = 0.f;
    float           z = 0.f;
};


///////////////////////////////////////////////////////
//	<	InGameStruct	>
///////////////////////////////////////////////////////
struct PlayerSummaryData
{
    uint64          dbId            = 0;
    uint64          playerId        = 0;
    wstring         name            = wstring();
    int32           templateId      = 0;
    int32           level           = 1;
};

struct PlayerLoadData
{
    Vector3         location        = Vector3();
    float           yaw             = 0.f;
    int64           hp              = 0;
    int64           mp              = 0;
    uint64          exp             = 0;
};


struct PlayerData
{
    int32           id              = 0;
    int32           level           = 1;
    int64           maxHp           = 200;
    int64           maxMp           = 100;
    int32           attack          = 10;
    int32           defense         = 5;
    uint64          requireExp      = 100;
    float           speed           = 5.f;
};

struct MonsterData
{
    int32           id              = 0;
    int32           level           = 1;
    wstring         name            = wstring();
    int64           maxHp           = 0;
    int64           attack          = 0;
    int32           defense         = 0;
    uint64          rewardExp       = 0;
    float           speed           = 0.f;
    float           searchRange     = 0.f;
    float           maxSearchRange  = 0.f;
    float           attackRange     = 0.f;
    uint64          attackDelayMs   = 0;
};

struct MonsterSpawnData
{
    int32           monsterId       = 0;
    Vector3         location        = Vector3();
    uint64          respawnMs       = 5;
    uint64          spawnCount      = 1;
    float           patrolRadius    = 300.f;
};

struct SkillData
{
    int32           id              = 0;
    int32           level           = 1;
    float           attackRate      = 1.0f;
    float           attackRange     = 10.0f;
    float           attackAngle     = 90.0f;
    uint64          cooldownMs      = 1000;
    uint64          moveDelayMs     = 500;
};


struct SpawnPointData
{
    Vector3         spawnLocation   = Vector3{ 50000.f, 50000.f, 0.f };
};