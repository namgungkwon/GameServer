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
//	<	GridMap	>
///////////////////////////////////////////////////////
class GridMap
{
public:
	bool			Init(const char* path);

public:
	bool			FindPath(const Vector3& from, const Vector3& to, Vector<Vector3>& outPath);
	bool			CanGo(const Vector3& to);


private:
	bool			Validation(int32 xIdx, int32 yIdx) { return xIdx >= 0 && xIdx < _xSize && yIdx >= 0 && yIdx < _ySize; }
	void			ToCell(const Vector3& location, int32* xIdx, int32* yIdx);
	bool			CellWalkable(int32 xIdx, int32 yIdx) {	return Validation(xIdx, yIdx) && (_cells[yIdx * _xSize + xIdx] == false); }
	Vector3			CellCenter(int32 cx, int32 cz);
	bool			LineOfSight(int32 x0, int32 y0, int32 x1, int32 y1);

private:
	Vector<string>	SplitLine(string str);
	Vector<string>	SplitToken(string str);

private:
	int32			_xSize		= 0;
	int32			_ySize		= 0;
	int32			_cellWidth	= 0;
	Vector<bool>	_cells;
	Vector3			_origin		= Vector3();
};
