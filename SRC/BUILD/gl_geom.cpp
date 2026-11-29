//
// BUILD/gl_geom.cpp
// Split out of the original BUILD.CPP: gl_geom responsibilities.
//

#include "../build_common.h"
#include "../build_internal.h"

namespace buildgl
{
    static long slopeZ(short sectnum, long x, long y, bool ceiling)
    {
        if (sectnum < 0 || sectnum >= numsectors) return 0;
        sectortype& sec = sector[sectnum];
        long z = ceiling ? sec.ceilingz : sec.floorz;
        short stat = ceiling ? sec.ceilingstat : sec.floorstat;
        if ((stat & 2) == 0) return z;
        if (sec.wallptr < 0 || sec.wallptr >= numwalls) return z;
        walltype& wal = wall[sec.wallptr];
        if (wal.point2 < 0 || wal.point2 >= numwalls) return z;
        walltype& wal2 = wall[wal.point2];
        long dx = wal2.x - wal.x;
        long dy = wal2.y - wal.y;
        long len = ksqrt(dx * dx + dy * dy) << 5;
        if (len == 0) return z;
        long j = dmulscale3(dx, y - wal.y, -dy, x - wal.x);
        long heinum = ceiling ? sec.ceilingheinum : sec.floorheinum;
        return z + scale(heinum, j, len);
    }

    static std::vector<std::vector<int>> collectLoops(short sectnum)
    {
        std::vector<std::vector<int>> loops;
        if (sectnum < 0 || sectnum >= numsectors) return loops;
        int start = sector[sectnum].wallptr;
        int end = start + sector[sectnum].wallnum;
        if (start < 0 || end > numwalls) return loops;

        std::vector<char> seen(static_cast<size_t>(end - start), 0);
        for (int wi = start; wi < end; ++wi)
        {
            if (seen[static_cast<size_t>(wi - start)]) continue;
            std::vector<int> loop;
            int cur = wi;
            for (int guard = 0; guard < MAXWALLS; ++guard)
            {
                if (cur < start || cur >= end) break;
                if (seen[static_cast<size_t>(cur - start)] && cur != wi) break;
                seen[static_cast<size_t>(cur - start)] = 1;
                loop.push_back(cur);
                int next = wall[cur].point2;
                if (next == wi) break;
                cur = next;
            }
            if (loop.size() >= 3) loops.push_back(loop);
        }
        return loops;
    }

    static double area2(const std::vector<Vec2>& p)
    {
        double a = 0.0;
        for (size_t i = 0, j = p.size() - 1; i < p.size(); j = i++)
            a += (p[j].x * p[i].y - p[i].x * p[j].y);
        return a * 0.5;
    }
    static double cross(const Vec2& a, const Vec2& b, const Vec2& c)
    {
        return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
    }
    static bool pointInTri(const Vec2& p, const Vec2& a, const Vec2& b, const Vec2& c)
    {
        const double c1 = cross(a, b, p);
        const double c2 = cross(b, c, p);
        const double c3 = cross(c, a, p);
        return (c1 >= -1e-7 && c2 >= -1e-7 && c3 >= -1e-7);
    }
    static std::vector<int> triangulate(const std::vector<Vec2>& points)
    {
        std::vector<int> out;
        const int n = static_cast<int>(points.size());
        if (n < 3) return out;

        std::vector<int> idx(n);
        for (int i = 0; i < n; ++i) idx[i] = i;
        if (area2(points) < 0.0) std::reverse(idx.begin(), idx.end());

        int guard = 0;
        while (idx.size() > 3 && guard++ < n * n)
        {
            bool clipped = false;
            int m = static_cast<int>(idx.size());
            for (int i = 0; i < m; ++i)
            {
                int i0 = idx[(i + m - 1) % m], i1 = idx[i], i2 = idx[(i + 1) % m];
                const Vec2& a = points[i0]; const Vec2& b = points[i1]; const Vec2& c = points[i2];
                if (cross(a, b, c) <= 1e-7) continue;
                bool contains = false;
                for (int j = 0; j < m; ++j)
                {
                    int q = idx[j];
                    if (q == i0 || q == i1 || q == i2) continue;
                    if (pointInTri(points[q], a, b, c)) { contains = true; break; }
                }
                if (contains) continue;
                out.push_back(i0); out.push_back(i1); out.push_back(i2);
                idx.erase(idx.begin() + i);
                clipped = true;
                break;
            }
            if (!clipped) break;
        }
        if (idx.size() == 3) { out.push_back(idx[0]); out.push_back(idx[1]); out.push_back(idx[2]); }
        return out;
    }

} // namespace buildgl
