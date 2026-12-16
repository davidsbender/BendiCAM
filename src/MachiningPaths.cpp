#include "MachiningPaths.h"
#include <cmath>
#include <algorithm>

LevelMachiningToolpaths computeLevelMachiningToolpaths(
    const DxfModel& model,
    const CamPart& part,
    const MachiningLevelPaths& levelPaths,
    double toolDiameter,
    double bossAvoidancePercent,
    double overcutPercent,
    double stepoverPercent)
{
    LevelMachiningToolpaths result;
    result.levelIndex = levelPaths.levelIndex;
    result.depth = levelPaths.depth;
    result.belowShapeId = levelPaths.belowShapeId;

    double toolRadius = toolDiameter * 0.5;
    if (bossAvoidancePercent < 0.0) bossAvoidancePercent = 0.0;
    if (bossAvoidancePercent > 100.0) bossAvoidancePercent = 100.0;
    double avoidanceMargin = (bossAvoidancePercent / 100.0) * toolDiameter;
    double bossAvoidanceAbsolute = avoidanceMargin;

    if (overcutPercent < 0.0) overcutPercent = 0.0;
    double overcutDist = (overcutPercent / 100.0) * toolDiameter;
    double overcutAbsolute = overcutDist;
    double reqHoleOffset = std::max(0.0, toolDiameter - overcutDist);

    // 1. Collect concrete boss wall outline milling toolpaths for EVERY boss/island on this level
    for (const auto* island : levelPaths.islands) {
        if (!island || island->island.toolPath.empty()) continue;
        for (const auto& bossLoop : island->island.toolPath) {
            if (bossLoop.size() < 2) continue;
            AnalyticalPath cleanBoss = bossLoop;
            ensureLoopOrientation(cleanBoss, true);
            result.bossToolpaths.push_back(cleanBoss);
        }
    }

    if (!levelPaths.material || levelPaths.material->material.toolPath.empty()) {
        // No floor/material shape below: this level's shapes are root bosses on the datum bed (Z = 0)
        return result;
    }

    // 2. Compute the Two Geometric Clearing Domains for Floor Clearing
    // A. allowedEnvelope
    // - outer: offset(material.outline, toolRadius + overcutAbsolute, outwards) -> cutting must be inside
    // - toolCenter: offset(material.outline, overcutAbsolute, outwards) -> tool center must be inside
    const auto& matOutlineSources = !levelPaths.material->material.outline.empty()
        ? levelPaths.material->material.outline
        : (!levelPaths.material->material.cutZoneOuter.empty()
            ? levelPaths.material->material.cutZoneOuter
            : levelPaths.material->material.toolPath);

    double allowedOuterOffset = toolRadius + overcutAbsolute;
    for (const auto& loop : matOutlineSources) {
        if (loop.size() < 2) continue;
        AnalyticalPath cleanLoop = loop;
        ensureLoopOrientation(cleanLoop, true);

        // 1. allowedEnvelope.outer (cutting limit)
        if (allowedOuterOffset <= 1e-6) {
            result.clearingZones.allowedEnvelope.outerBoundaries.push_back(cleanLoop);
        } else {
            auto outLoops = offsetAnalyticalPath(cleanLoop, -allowedOuterOffset);
            if (outLoops.empty()) {
                result.clearingZones.allowedEnvelope.outerBoundaries.push_back(cleanLoop);
            } else {
                for (auto& outLoop : outLoops) {
                    ensureLoopOrientation(outLoop, true);
                    result.clearingZones.allowedEnvelope.outerBoundaries.push_back(outLoop);
                }
            }
        }

        // 2. allowedEnvelope.toolCenter (cutter center limit)
        if (overcutAbsolute <= 1e-6) {
            result.clearingZones.allowedEnvelope.toolCenterBoundaries.push_back(cleanLoop);
        } else {
            auto tcLoops = offsetAnalyticalPath(cleanLoop, -overcutAbsolute);
            if (tcLoops.empty()) {
                result.clearingZones.allowedEnvelope.toolCenterBoundaries.push_back(cleanLoop);
            } else {
                for (auto& tcLoop : tcLoops) {
                    ensureLoopOrientation(tcLoop, true);
                    result.clearingZones.allowedEnvelope.toolCenterBoundaries.push_back(tcLoop);
                }
            }
        }
    }

    // Holes: boss outline offset outward
    // - allowedEnvelope.holes = offset(island.outline, bossAvoidanceAbsolute, outwards) -> cutting must be outside
    // - allowedEnvelope.toolCenters = offset(island.outline, bossAvoidanceAbsolute + toolRadius, outwards) -> tool center must be outside
    double allowedHoleTcOffset = bossAvoidanceAbsolute + toolRadius;
    for (const auto* island : levelPaths.islands) {
        if (!island || island->island.outline.empty()) continue;
        const auto& baseLoops = island->island.outline;
        for (const auto& loop : baseLoops) {
            if (loop.size() < 2) continue;
            AnalyticalPath cleanLoop = loop;
            ensureLoopOrientation(cleanLoop, true);

            // 1. allowedEnvelope.holes (cutting flutes must stay outside)
            if (bossAvoidanceAbsolute <= 1e-6) {
                result.clearingZones.allowedEnvelope.holeBoundaries.push_back(cleanLoop);
            } else {
                auto avoidLoops = offsetAnalyticalPath(cleanLoop, -bossAvoidanceAbsolute);
                if (avoidLoops.empty()) {
                    result.clearingZones.allowedEnvelope.holeBoundaries.push_back(cleanLoop);
                } else {
                    for (auto& avLoop : avoidLoops) {
                        ensureLoopOrientation(avLoop, true);
                        result.clearingZones.allowedEnvelope.holeBoundaries.push_back(avLoop);
                    }
                }
            }

            // 2. allowedEnvelope.toolCenters (tool center must stay outside)
            if (allowedHoleTcOffset <= 1e-6) {
                result.clearingZones.allowedEnvelope.toolCenterHoleBoundaries.push_back(cleanLoop);
            } else {
                auto tcAvoidLoops = offsetAnalyticalPath(cleanLoop, -allowedHoleTcOffset);
                if (tcAvoidLoops.empty()) {
                    result.clearingZones.allowedEnvelope.toolCenterHoleBoundaries.push_back(cleanLoop);
                } else {
                    for (auto& tcAvLoop : tcAvoidLoops) {
                        ensureLoopOrientation(tcAvLoop, true);
                        result.clearingZones.allowedEnvelope.toolCenterHoleBoundaries.push_back(tcAvLoop);
                    }
                }
            }
        }
    }

    // B. requiredCoverage (mandatory target floor platform to evacuate)
    // Outer: Stock outer cut zone
    const auto& outerSources = !levelPaths.material->material.cutZoneOuter.empty()
        ? levelPaths.material->material.cutZoneOuter
        : levelPaths.material->material.toolPath;
    for (const auto& loop : outerSources) {
        if (loop.size() < 2) continue;
        AnalyticalPath cleanLoop = loop;
        ensureLoopOrientation(cleanLoop, true);
        result.clearingZones.requiredCoverage.outerBoundaries.push_back(cleanLoop);
    }

    // Holes: island outline offset outwards by [toolDiameter - overcutDist]
    for (const auto* island : levelPaths.islands) {
        if (!island || island->island.outline.empty()) continue;
        const auto& baseLoops = island->island.outline;
        if (reqHoleOffset <= 1e-6) {
            for (const auto& loop : baseLoops) {
                if (loop.size() < 2) continue;
                AnalyticalPath cleanLoop = loop;
                ensureLoopOrientation(cleanLoop, true);
                result.clearingZones.requiredCoverage.holeBoundaries.push_back(cleanLoop);
            }
        } else {
            for (const auto& loop : baseLoops) {
                if (loop.size() < 2) continue;
                auto holeLoops = offsetAnalyticalPath(loop, -reqHoleOffset);
                if (holeLoops.empty()) {
                    AnalyticalPath cleanLoop = loop;
                    ensureLoopOrientation(cleanLoop, true);
                    result.clearingZones.requiredCoverage.holeBoundaries.push_back(cleanLoop);
                } else {
                    for (auto hLoop : holeLoops) {
                        ensureLoopOrientation(hLoop, true);
                        result.clearingZones.requiredCoverage.holeBoundaries.push_back(hLoop);
                    }
                }
            }
        }
    }

    // 3. (Legacy/Transitional) Initialize active pockets with boolean subtraction
    std::vector<MachiningPocket> activePockets;
    for (const auto& mLoop : levelPaths.material->material.toolPath) {
        if (mLoop.size() < 2) continue;
        MachiningPocket p;
        p.outerBoundary = mLoop;
        ensureLoopOrientation(p.outerBoundary, true);
        activePockets.push_back(p);
    }

    // 2. Sequentially subtract each island boss toolpath
    for (const auto* island : levelPaths.islands) {
        if (!island || island->island.toolPath.empty()) continue;

        for (const auto& bossLoop : island->island.toolPath) {
            if (bossLoop.size() < 2) continue;
            AnalyticalPath cleanBoss = bossLoop;
            ensureLoopOrientation(cleanBoss, true);

            std::vector<MachiningPocket> nextPockets;

            for (const auto& curPocket : activePockets) {
                BooleanSubtractionResult sub = subtractAnalyticalLoops(curPocket.outerBoundary, cleanBoss);

                if (sub.type == SubtractionResultType::EMPTY) {
                    // Pocket completely covered by boss; eliminated
                    continue;
                } else if (sub.type == SubtractionResultType::DISJOINT) {
                    // Boss is completely outside this pocket; keep unchanged
                    nextPockets.push_back(curPocket);
                } else if (sub.type == SubtractionResultType::ISLAND_INSIDE) {
                    // Case 2: Boss is strictly within pocket boundary -> add as island
                    MachiningPocket updatedPocket = curPocket;
                    updatedPocket.islandBoundaries.push_back(cleanBoss);
                    nextPockets.push_back(updatedPocket);
                } else if (sub.type == SubtractionResultType::CLIPPED_LOOPS) {
                    // Case 3: Boss intersects pocket boundary -> 1 or more new outer boundaries
                    for (const auto& newOuter : sub.loops) {
                        MachiningPocket newPocket;
                        newPocket.outerBoundary = newOuter;

                        // Re-distribute any existing island boundaries into the child pocket if contained
                        for (const auto& existingIsland : curPocket.islandBoundaries) {
                            if (loopContainsLoop(newPocket.outerBoundary, existingIsland)) {
                                newPocket.islandBoundaries.push_back(existingIsland);
                            }
                        }
                        nextPockets.push_back(newPocket);
                    }
                }
            }

            activePockets = nextPockets;
        }
    }

    result.pockets = activePockets;

    // 4. Generate continuous zig-zag floor clearing toolpaths covering requiredCoverage
    result.infillToolPaths = generateFloorClearingToolpaths(result.clearingZones, toolDiameter, stepoverPercent);

    return result;
}

static inline double distPt(const DxfPoint& a, const DxfPoint& b) {
    return std::hypot(a.x - b.x, a.y - b.y);
}

static bool isPointOnArcSweepLocal(const DxfPoint& pt, const DxfPoint& center, double radius, const DxfPoint& sPt, const DxfPoint& ePt, bool isCCW, double tol = 1e-2) {
    if (std::abs(distPt(pt, center) - radius) > tol) return false;
    double a = std::atan2(pt.y - center.y, pt.x - center.x);
    double a1 = std::atan2(sPt.y - center.y, sPt.x - center.x);
    double a2 = std::atan2(ePt.y - center.y, ePt.x - center.x);
    double da = a - a1;
    double sweep = a2 - a1;
    if (isCCW) {
        while (da < -1e-4) da += 2.0 * M_PI;
        while (sweep <= 1e-4) sweep += 2.0 * M_PI;
        return (da <= sweep + 1e-3);
    } else {
        while (da > 1e-4) da -= 2.0 * M_PI;
        while (sweep >= -1e-4) sweep -= 2.0 * M_PI;
        return (std::abs(da) <= std::abs(sweep) + 1e-3);
    }
}

static PathPrimitive rotatePrimitiveLocal(const PathPrimitive& p, double cosA, double sinA) {
    PathPrimitive r = p;
    auto rot = [&](const DxfPoint& pt) {
        return DxfPoint(pt.x * cosA + pt.y * sinA, -pt.x * sinA + pt.y * cosA);
    };
    r.startPt = rot(p.startPt);
    r.endPt = rot(p.endPt);
    if (p.type == PrimitiveType::ARC) {
        r.center = rot(p.center);
    }
    return r;
}

struct MonotonicArcPiece {
    DxfPoint startPt;
    DxfPoint endPt;
    DxfPoint center;
    double radius;
    bool isRightOfCenter;
};

static void decomposeArcToMonotonicY(const PathPrimitive& prim, std::vector<MonotonicArcPiece>& monoArcs) {
    if (prim.type != PrimitiveType::ARC || prim.radius <= 1e-6) return;
    double cy = prim.center.y, cx = prim.center.x, r = prim.radius;
    double a1 = std::atan2(prim.startPt.y - cy, prim.startPt.x - cx);
    double a2 = std::atan2(prim.endPt.y - cy, prim.endPt.x - cx);
    double sweep = a2 - a1;
    if (prim.isCCW) {
        while (sweep <= 0.0) sweep += 2.0 * M_PI;
    } else {
        while (sweep >= 0.0) sweep -= 2.0 * M_PI;
    }

    std::vector<double> splitAngles;
    for (double extA : { 0.5 * M_PI, 1.5 * M_PI }) {
        double da = extA - a1;
        if (prim.isCCW) {
            while (da <= 0.0) da += 2.0 * M_PI;
            while (da > 2.0 * M_PI) da -= 2.0 * M_PI;
            if (da > 1e-4 && da < sweep - 1e-4) splitAngles.push_back(a1 + da);
        } else {
            while (da >= 0.0) da -= 2.0 * M_PI;
            while (da < -2.0 * M_PI) da += 2.0 * M_PI;
            if (da < -1e-4 && da > sweep + 1e-4) splitAngles.push_back(a1 + da);
        }
    }

    std::sort(splitAngles.begin(), splitAngles.end(), [&](double a, double b) {
        double da_a = a - a1, da_b = b - a1;
        if (prim.isCCW) {
            while (da_a < 0.0) da_a += 2.0 * M_PI;
            while (da_b < 0.0) da_b += 2.0 * M_PI;
            return da_a < da_b;
        } else {
            while (da_a > 0.0) da_a -= 2.0 * M_PI;
            while (da_b > 0.0) da_b -= 2.0 * M_PI;
            return da_a > da_b;
        }
    });

    std::vector<double> keyAngles;
    keyAngles.push_back(a1);
    for (double a : splitAngles) keyAngles.push_back(a);
    keyAngles.push_back(a1 + sweep);

    for (size_t i = 0; i + 1 < keyAngles.size(); ++i) {
        MonotonicArcPiece piece;
        piece.center = prim.center;
        piece.radius = r;
        if (i == 0) piece.startPt = prim.startPt;
        else piece.startPt = DxfPoint(cx + r * std::cos(keyAngles[i]), cy + r * std::sin(keyAngles[i]));

        if (i + 2 == keyAngles.size()) piece.endPt = prim.endPt;
        else piece.endPt = DxfPoint(cx + r * std::cos(keyAngles[i+1]), cy + r * std::sin(keyAngles[i+1]));

        double midA = 0.5 * (keyAngles[i] + keyAngles[i+1]);
        piece.isRightOfCenter = (std::cos(midA) >= 0.0);

        if (std::abs(piece.startPt.y - piece.endPt.y) > 1e-6) {
            monoArcs.push_back(piece);
        }
    }
}

static void intersectLoopMonotonic(double Y, const std::vector<PathPrimitive>& loop, std::vector<double>& outX) {
    for (const auto& prim : loop) {
        if (prim.type == PrimitiveType::LINE) {
            double y1 = prim.startPt.y, y2 = prim.endPt.y;
            if ((y1 <= Y && Y < y2) || (y2 <= Y && Y < y1)) {
                double t = (Y - y1) / (y2 - y1);
                outX.push_back(prim.startPt.x + t * (prim.endPt.x - prim.startPt.x));
            }
        } else if (prim.type == PrimitiveType::ARC) {
            std::vector<MonotonicArcPiece> arcs;
            decomposeArcToMonotonicY(prim, arcs);
            for (const auto& a : arcs) {
                double y1 = a.startPt.y, y2 = a.endPt.y;
                if ((y1 <= Y && Y < y2) || (y2 <= Y && Y < y1)) {
                    double dy = Y - a.center.y;
                    double val = a.radius * a.radius - dy * dy;
                    double dx = std::sqrt(std::max(0.0, val));
                    double x = a.isRightOfCenter ? (a.center.x + dx) : (a.center.x - dx);
                    outX.push_back(x);
                }
            }
        }
    }
}

struct ClearingCutSegment {
    int segId = -1;
    int passIdx = -1;
    double y = 0.0;
    double xStart = 0.0;
    double xEnd = 0.0;
    DxfPoint worldStart;
    DxfPoint worldEnd;
    bool visited = false;
};

struct Interval1D {
    double start;
    double end;
};

static std::vector<Interval1D> mergeIntervals1D(std::vector<Interval1D> intervals) {
    if (intervals.empty()) return {};
    std::sort(intervals.begin(), intervals.end(), [](const Interval1D& a, const Interval1D& b) {
        return a.start < b.start;
    });
    std::vector<Interval1D> merged;
    merged.push_back(intervals[0]);
    for (size_t i = 1; i < intervals.size(); ++i) {
        if (intervals[i].start <= merged.back().end + 1e-4) {
            merged.back().end = std::max(merged.back().end, intervals[i].end);
        } else {
            merged.push_back(intervals[i]);
        }
    }
    return merged;
}

static std::vector<Interval1D> subtractIntervals1D(const std::vector<Interval1D>& outer, const std::vector<Interval1D>& holes) {
    std::vector<Interval1D> current = outer;
    for (const auto& h : holes) {
        std::vector<Interval1D> next;
        for (const auto& c : current) {
            if (h.end <= c.start + 1e-4 || h.start >= c.end - 1e-4) {
                // No overlap
                next.push_back(c);
            } else {
                // Overlap: carve hole out of current interval
                if (h.start > c.start + 1e-4) {
                    next.push_back({c.start, h.start});
                }
                if (h.end < c.end - 1e-4) {
                    next.push_back({h.end, c.end});
                }
            }
        }
        current = next;
    }
    std::vector<Interval1D> result;
    for (const auto& inv : current) {
        if (inv.end - inv.start > 1e-3) {
            result.push_back(inv);
        }
    }
    return result;
}

static void extractLoopIntervals1D(double Y, const std::vector<PathPrimitive>& loop, std::vector<Interval1D>& outIntervals) {
    std::vector<double> xs;
    intersectLoopMonotonic(Y, loop, xs);
    if (xs.size() < 2) return;
    std::sort(xs.begin(), xs.end());

    // Pair crossings directly according to Jordan curve theorem
    for (size_t k = 0; k + 1 < xs.size(); k += 2) {
        if (xs[k+1] - xs[k] > 1e-3) {
            outIntervals.push_back({xs[k], xs[k+1]});
        }
    }
}

static double distPointToPrimitiveLocal(const DxfPoint& pt, const PathPrimitive& prim) {
    if (prim.type == PrimitiveType::LINE) {
        double dx = prim.endPt.x - prim.startPt.x;
        double dy = prim.endPt.y - prim.startPt.y;
        double lenSq = dx * dx + dy * dy;
        if (lenSq < 1e-10) return distPt(pt, prim.startPt);
        double t = ((pt.x - prim.startPt.x) * dx + (pt.y - prim.startPt.y) * dy) / lenSq;
        t = std::max(0.0, std::min(1.0, t));
        DxfPoint proj(prim.startPt.x + t * dx, prim.startPt.y + t * dy);
        return distPt(pt, proj);
    } else if (prim.type == PrimitiveType::ARC) {
        double dCenter = distPt(pt, prim.center);
        double radialDiff = std::abs(dCenter - prim.radius);
        if (isPointOnArcSweepLocal(pt, prim.center, prim.radius, prim.startPt, prim.endPt, prim.isCCW, 0.2)) {
            return radialDiff;
        }
        return std::min(distPt(pt, prim.startPt), distPt(pt, prim.endPt));
    }
    return 1e9;
}

struct PrimitiveAnchor {
    int loopIdx = -1;
    int primIdx = -1;
    double dist = 1e9;
};

static PrimitiveAnchor findPrimitiveAnchor(const DxfPoint& pt, const std::vector<AnalyticalPath>& loops) {
    PrimitiveAnchor best;
    for (size_t l = 0; l < loops.size(); ++l) {
        for (size_t p = 0; p < loops[l].size(); ++p) {
            double d = distPointToPrimitiveLocal(pt, loops[l][p]);
            if (d < best.dist) {
                best.dist = d;
                best.loopIdx = (int)l;
                best.primIdx = (int)p;
            }
        }
    }
    return best;
}

static bool isStraightSegmentSafe(
    const DxfPoint& pA,
    const DxfPoint& pB,
    const std::vector<AnalyticalPath>& outerLoops,
    const std::vector<AnalyticalPath>& holeLoops)
{
    PathPrimitive segPrim = PathPrimitive::CreateLine(pA, pB);

    // 1. Hole penetration check
    for (const auto& holeLoop : holeLoops) {
        DxfPoint midPt((pA.x + pB.x) * 0.5, (pA.y + pB.y) * 0.5);
        if (isPointInsideAnalyticalPath(midPt, holeLoop)) return false;

        DxfPoint q1((3.0 * pA.x + pB.x) * 0.25, (3.0 * pA.y + pB.y) * 0.25);
        if (isPointInsideAnalyticalPath(q1, holeLoop)) return false;

        DxfPoint q2((pA.x + 3.0 * pB.x) * 0.25, (pA.y + 3.0 * pB.y) * 0.25);
        if (isPointInsideAnalyticalPath(q2, holeLoop)) return false;

        for (const auto& holePrim : holeLoop) {
            DxfPoint interPt;
            if (findPrimitiveIntersectionBounded(segPrim, holePrim, interPt)) {
                double d1 = distPt(interPt, pA);
                double d2 = distPt(interPt, pB);
                if (d1 > 1e-3 && d2 > 1e-3) return false;
            }
        }
    }

    // 2. Outer boundary confinement check
    if (!outerLoops.empty()) {
        DxfPoint midPt((pA.x + pB.x) * 0.5, (pA.y + pB.y) * 0.5);
        DxfPoint q1((3.0 * pA.x + pB.x) * 0.25, (3.0 * pA.y + pB.y) * 0.25);
        DxfPoint q2((pA.x + 3.0 * pB.x) * 0.25, (pA.y + 3.0 * pB.y) * 0.25);

        bool midInside = false, q1Inside = false, q2Inside = false;
        for (const auto& outLoop : outerLoops) {
            if (!midInside && isPointInsideAnalyticalPath(midPt, outLoop)) midInside = true;
            if (!q1Inside && isPointInsideAnalyticalPath(q1, outLoop)) q1Inside = true;
            if (!q2Inside && isPointInsideAnalyticalPath(q2, outLoop)) q2Inside = true;
            for (const auto& outPrim : outLoop) {
                DxfPoint interPt;
                if (findPrimitiveIntersectionBounded(segPrim, outPrim, interPt)) {
                    double d1 = distPt(interPt, pA);
                    double d2 = distPt(interPt, pB);
                    if (d1 > 1e-3 && d2 > 1e-3) return false;
                }
            }
        }
        if (!midInside || !q1Inside || !q2Inside) return false;
    }

    return true;
}

static bool createBoundaryGlidePrimitives(
    const DxfPoint& pA,
    const DxfPoint& pB,
    const std::vector<AnalyticalPath>& loops,
    double maxLinkLen,
    std::vector<PathPrimitive>& outPrimitives,
    double& outLen)
{
    if (loops.empty()) return false;
    PrimitiveAnchor aA = findPrimitiveAnchor(pA, loops);
    PrimitiveAnchor aB = findPrimitiveAnchor(pB, loops);

    if (aA.loopIdx < 0 || aA.loopIdx != aB.loopIdx || aA.dist > 0.1 || aB.dist > 0.1) {
        return false;
    }

    const auto& loop = loops[aA.loopIdx];
    size_t numPrims = loop.size();
    if (numPrims == 0) return false;

    // Case 1: Both points lie on the SAME primitive
    if (aA.primIdx == aB.primIdx) {
        const auto& prim = loop[aA.primIdx];
        if (prim.type == PrimitiveType::LINE) {
            double len = distPt(pA, pB);
            if (len <= maxLinkLen) {
                if (len > 1e-3) {
                    outPrimitives.push_back(PathPrimitive::CreateLine(pA, pB));
                }
                outLen = len;
                return true;
            }
        } else if (prim.type == PrimitiveType::ARC) {
            double a1 = std::atan2(pA.y - prim.center.y, pA.x - prim.center.x);
            double a2 = std::atan2(pB.y - prim.center.y, pB.x - prim.center.x);
            double da = a2 - a1;
            while (da <= -M_PI) da += 2.0 * M_PI;
            while (da > M_PI) da -= 2.0 * M_PI;
            bool ccw = (da > 0);
            double arcLen = std::abs(da) * prim.radius;
            if (arcLen <= maxLinkLen) {
                if (arcLen > 1e-3) {
                    outPrimitives.push_back(PathPrimitive::CreateArc(pA, pB, prim.center, prim.radius, ccw));
                }
                outLen = arcLen;
                return true;
            }
        }
        return false;
    }

    // Case 2: Adjacent primitives on the same loop
    int p1Idx = aA.primIdx;
    int p2Idx = aB.primIdx;
    if ((p1Idx + 1) % (int)numPrims == p2Idx) {
        DxfPoint V = loop[p1Idx].endPt;
        double len1 = distPt(pA, V);
        double len2 = distPt(V, pB);
        if (len1 + len2 <= maxLinkLen) {
            if (loop[p1Idx].type == PrimitiveType::ARC) {
                double a1 = std::atan2(pA.y - loop[p1Idx].center.y, pA.x - loop[p1Idx].center.x);
                double a2 = std::atan2(V.y - loop[p1Idx].center.y, V.x - loop[p1Idx].center.x);
                double da = a2 - a1;
                while (da <= -M_PI) da += 2.0 * M_PI;
                while (da > M_PI) da -= 2.0 * M_PI;
                outPrimitives.push_back(PathPrimitive::CreateArc(pA, V, loop[p1Idx].center, loop[p1Idx].radius, da > 0));
            } else {
                outPrimitives.push_back(PathPrimitive::CreateLine(pA, V));
            }
            if (loop[p2Idx].type == PrimitiveType::ARC) {
                double a1 = std::atan2(V.y - loop[p2Idx].center.y, V.x - loop[p2Idx].center.x);
                double a2 = std::atan2(pB.y - loop[p2Idx].center.y, pB.x - loop[p2Idx].center.x);
                double da = a2 - a1;
                while (da <= -M_PI) da += 2.0 * M_PI;
                while (da > M_PI) da -= 2.0 * M_PI;
                outPrimitives.push_back(PathPrimitive::CreateArc(V, pB, loop[p2Idx].center, loop[p2Idx].radius, da > 0));
            } else {
                outPrimitives.push_back(PathPrimitive::CreateLine(V, pB));
            }
            outLen = len1 + len2;
            return true;
        }
    } else if ((p2Idx + 1) % (int)numPrims == p1Idx) {
        DxfPoint V = loop[p2Idx].endPt;
        double len1 = distPt(pA, V);
        double len2 = distPt(V, pB);
        if (len1 + len2 <= maxLinkLen) {
            if (loop[p1Idx].type == PrimitiveType::ARC) {
                double a1 = std::atan2(pA.y - loop[p1Idx].center.y, pA.x - loop[p1Idx].center.x);
                double a2 = std::atan2(V.y - loop[p1Idx].center.y, V.x - loop[p1Idx].center.x);
                double da = a2 - a1;
                while (da <= -M_PI) da += 2.0 * M_PI;
                while (da > M_PI) da -= 2.0 * M_PI;
                outPrimitives.push_back(PathPrimitive::CreateArc(pA, V, loop[p1Idx].center, loop[p1Idx].radius, da > 0));
            } else {
                outPrimitives.push_back(PathPrimitive::CreateLine(pA, V));
            }
            if (loop[p2Idx].type == PrimitiveType::ARC) {
                double a1 = std::atan2(V.y - loop[p2Idx].center.y, V.x - loop[p2Idx].center.x);
                double a2 = std::atan2(pB.y - loop[p2Idx].center.y, pB.x - loop[p2Idx].center.x);
                double da = a2 - a1;
                while (da <= -M_PI) da += 2.0 * M_PI;
                while (da > M_PI) da -= 2.0 * M_PI;
                outPrimitives.push_back(PathPrimitive::CreateArc(V, pB, loop[p2Idx].center, loop[p2Idx].radius, da > 0));
            } else {
                outPrimitives.push_back(PathPrimitive::CreateLine(V, pB));
            }
            outLen = len1 + len2;
            return true;
        }
    }

    return false;
}

static bool tryCreateLinkLocal(
    const DxfPoint& fromPt,
    const DxfPoint& toPt,
    const std::vector<AnalyticalPath>& outerLoops,
    const std::vector<AnalyticalPath>& holeLoops,
    double maxLinkLen,
    std::vector<PathPrimitive>& outPrimitives,
    double& outLen)
{
    double dStraight = distPt(fromPt, toPt);
    if (dStraight > maxLinkLen) return false;

    // Tier A: Direct straight line
    if (isStraightSegmentSafe(fromPt, toPt, outerLoops, holeLoops)) {
        outPrimitives.push_back(PathPrimitive::CreateLine(fromPt, toPt));
        outLen = dStraight;
        return true;
    }

    // Tier B: Boundary glide along hole envelope
    if (createBoundaryGlidePrimitives(fromPt, toPt, holeLoops, maxLinkLen, outPrimitives, outLen)) {
        return true;
    }

    // Tier B: Boundary glide along outer envelope
    if (createBoundaryGlidePrimitives(fromPt, toPt, outerLoops, maxLinkLen, outPrimitives, outLen)) {
        return true;
    }

    return false;
}

enum class EnvelopeLoopType {
    OUTER,
    HOLE
};

struct LoopAnchor {
    EnvelopeLoopType loopType;
    int loopIdx;             // Index of loop within outerLoops or holeLoops
    int segId;               // Which ClearingCutSegment generated this endpoint
    bool isExit;             // true if seg.worldEnd / exit point, false if seg.worldStart / entry point
    int passIdx;             // Scanline pass index
    double u;                // Cumulative arc length parameter on loop [0, L_loop)
    DxfPoint projPt;         // Exact analytical projection onto the primitive
    int primIdx;             // Primitive index containing projPt
};

struct LoopAnchorList {
    EnvelopeLoopType loopType;
    int loopIdx;
    double totalPerimeter;
    std::vector<double> primStartU;  // Cumulative distance at start of each primitive
    std::vector<LoopAnchor> anchors; // Sorted ascending by u
};

static double primitiveLength(const PathPrimitive& prim) {
    if (prim.type == PrimitiveType::LINE) {
        return distPt(prim.startPt, prim.endPt);
    } else if (prim.type == PrimitiveType::ARC) {
        double a1 = std::atan2(prim.startPt.y - prim.center.y, prim.startPt.x - prim.center.x);
        double a2 = std::atan2(prim.endPt.y - prim.center.y, prim.endPt.x - prim.center.x);
        double da = prim.isCCW ? (a2 - a1) : (a1 - a2);
        while (da <= 0.0) da += 2.0 * M_PI;
        while (da > 2.0 * M_PI) da -= 2.0 * M_PI;
        return da * prim.radius;
    }
    return 0.0;
}

static double projectPointToPrimitive(const DxfPoint& pt, const PathPrimitive& prim, DxfPoint& outProj, double& outDistAlongPrim) {
    if (prim.type == PrimitiveType::LINE) {
        double dx = prim.endPt.x - prim.startPt.x;
        double dy = prim.endPt.y - prim.startPt.y;
        double lenSq = dx * dx + dy * dy;
        double t = 0.0;
        if (lenSq > 1e-10) {
            t = ((pt.x - prim.startPt.x) * dx + (pt.y - prim.startPt.y) * dy) / lenSq;
            t = std::max(0.0, std::min(1.0, t));
        }
        outProj = DxfPoint(prim.startPt.x + t * dx, prim.startPt.y + t * dy);
        outDistAlongPrim = std::sqrt(lenSq) * t;
        return distPt(pt, outProj);
    } else if (prim.type == PrimitiveType::ARC) {
        double dCenter = distPt(pt, prim.center);
        if (dCenter < 1e-9) {
            outProj = prim.startPt;
        } else {
            outProj = DxfPoint(prim.center.x + prim.radius * (pt.x - prim.center.x) / dCenter,
                               prim.center.y + prim.radius * (pt.y - prim.center.y) / dCenter);
        }
        double aStart = std::atan2(prim.startPt.y - prim.center.y, prim.startPt.x - prim.center.x);
        double aProj  = std::atan2(outProj.y - prim.center.y, outProj.x - prim.center.x);
        double da = prim.isCCW ? (aProj - aStart) : (aStart - aProj);
        while (da < 0.0) da += 2.0 * M_PI;
        while (da >= 2.0 * M_PI) da -= 2.0 * M_PI;
        outDistAlongPrim = da * prim.radius;
        return distPt(pt, outProj);
    }
    outProj = pt;
    outDistAlongPrim = 0.0;
    return 1e9;
}

static bool traceBoundarySubpath(
    const AnalyticalPath& loop,
    const DxfPoint& startPt,
    int startPrimIdx,
    double targetLength,
    bool forwardAlongLoop,
    std::vector<PathPrimitive>& outForward,
    std::vector<PathPrimitive>& outRetrace)
{
    outForward.clear();
    outRetrace.clear();
    size_t numPrims = loop.size();
    if (numPrims == 0 || targetLength <= 1e-4) return false;

    DxfPoint curPt = startPt;
    double remLen = targetLength;
    int curIdx = startPrimIdx;
    int maxIter = 2 * (int)numPrims;
    int iter = 0;

    while (remLen > 1e-4 && iter++ < maxIter) {
        const auto& prim = loop[curIdx];

        if (prim.type == PrimitiveType::LINE) {
            DxfPoint vertPt = forwardAlongLoop ? prim.endPt : prim.startPt;
            double dAvail = distPt(curPt, vertPt);
            double dStep = std::min(remLen, dAvail);

            if (dStep <= 1e-4) {
                int nextIdx = forwardAlongLoop ? (curIdx + 1) % (int)numPrims : (curIdx + (int)numPrims - 1) % (int)numPrims;
                curPt = forwardAlongLoop ? loop[nextIdx].startPt : loop[nextIdx].endPt;
                curIdx = nextIdx;
                continue;
            }

            DxfPoint nextPt;
            if (dStep >= dAvail - 1e-4) {
                nextPt = vertPt;
            } else {
                double t = dStep / dAvail;
                nextPt = DxfPoint(curPt.x + t * (vertPt.x - curPt.x), curPt.y + t * (vertPt.y - curPt.y));
            }

            outForward.push_back(PathPrimitive::CreateLine(curPt, nextPt));
            curPt = nextPt;
            remLen -= dStep;

            if (remLen > 1e-4) {
                int nextIdx = forwardAlongLoop ? (curIdx + 1) % (int)numPrims : (curIdx + (int)numPrims - 1) % (int)numPrims;
                curPt = forwardAlongLoop ? loop[nextIdx].startPt : loop[nextIdx].endPt;
                curIdx = nextIdx;
            }
        } else if (prim.type == PrimitiveType::ARC) {
            if (prim.radius < 1e-6) return false;

            DxfPoint vertPt = forwardAlongLoop ? prim.endPt : prim.startPt;
            double aCur  = std::atan2(curPt.y - prim.center.y, curPt.x - prim.center.x);
            double aVert = std::atan2(vertPt.y - prim.center.y, vertPt.x - prim.center.x);

            double sDir = (forwardAlongLoop == prim.isCCW) ? 1.0 : -1.0;
            double da = sDir * (aVert - aCur);
            while (da <= 0.0) da += 2.0 * M_PI;
            while (da > 2.0 * M_PI) da -= 2.0 * M_PI;

            double dAvail = da * prim.radius;
            double dStep = std::min(remLen, dAvail);

            if (dStep <= 1e-4) {
                int nextIdx = forwardAlongLoop ? (curIdx + 1) % (int)numPrims : (curIdx + (int)numPrims - 1) % (int)numPrims;
                curPt = forwardAlongLoop ? loop[nextIdx].startPt : loop[nextIdx].endPt;
                curIdx = nextIdx;
                continue;
            }

            bool subCCW = (sDir > 0.0);
            DxfPoint nextPt;
            if (dStep >= dAvail - 1e-4) {
                nextPt = vertPt;
            } else {
                double daStep = sDir * (dStep / prim.radius);
                double aNext = aCur + daStep;
                nextPt = DxfPoint(prim.center.x + prim.radius * std::cos(aNext),
                                  prim.center.y + prim.radius * std::sin(aNext));
            }

            outForward.push_back(PathPrimitive::CreateArc(curPt, nextPt, prim.center, prim.radius, subCCW));
            curPt = nextPt;
            remLen -= dStep;

            if (remLen > 1e-4) {
                int nextIdx = forwardAlongLoop ? (curIdx + 1) % (int)numPrims : (curIdx + (int)numPrims - 1) % (int)numPrims;
                curPt = forwardAlongLoop ? loop[nextIdx].startPt : loop[nextIdx].endPt;
                curIdx = nextIdx;
            }
        }
    }

    if (outForward.empty()) return false;

    outRetrace.clear();
    outRetrace.reserve(outForward.size());
    for (auto it = outForward.rbegin(); it != outForward.rend(); ++it) {
        outRetrace.push_back(reversePrimitive(*it));
    }

    return true;
}

std::vector<AnalyticalPath> generateFloorClearingToolpaths(
    const LevelClearingZones& zones,
    double toolDiameter,
    double stepoverPercent)
{
    std::vector<AnalyticalPath> result;
    if (zones.allowedEnvelope.toolCenterBoundaries.empty()) return result;

    if (toolDiameter <= 1e-4) toolDiameter = 2.0;
    if (stepoverPercent <= 0.0) stepoverPercent = 70.0;
    if (stepoverPercent > 95.0) stepoverPercent = 95.0;

    double maxStepover = (stepoverPercent / 100.0) * toolDiameter;

    double bestScore = 1e18;
    std::vector<AnalyticalPath> bestPaths;

    // Evaluate principal sweep axes: 0 deg (horizontal) and 90 deg (vertical)
    for (int deg : {0, 90}) {
        double cosA = (deg == 0) ? 1.0 : 0.0;
        double sinA = (deg == 0) ? 0.0 : 1.0;

        std::vector<std::vector<PathPrimitive>> rotOuterLoops;
        rotOuterLoops.reserve(zones.allowedEnvelope.toolCenterBoundaries.size());
        double minY = 1e9, maxY = -1e9;
        for (const auto& loop : zones.allowedEnvelope.toolCenterBoundaries) {
            std::vector<PathPrimitive> rotLoop;
            rotLoop.reserve(loop.size());
            for (const auto& p : loop) {
                auto rp = rotatePrimitiveLocal(p, cosA, sinA);
                rotLoop.push_back(rp);
                minY = std::min({minY, rp.startPt.y, rp.endPt.y});
                maxY = std::max({maxY, rp.startPt.y, rp.endPt.y});
                if (rp.type == PrimitiveType::ARC) {
                    minY = std::min(minY, rp.center.y - rp.radius);
                    maxY = std::max(maxY, rp.center.y + rp.radius);
                }
            }
            rotOuterLoops.push_back(rotLoop);
        }

        if (rotOuterLoops.empty() || maxY - minY <= 1e-4) continue;

        std::vector<std::vector<PathPrimitive>> rotHoleLoops;
        rotHoleLoops.reserve(zones.allowedEnvelope.toolCenterHoleBoundaries.size());
        for (const auto& loop : zones.allowedEnvelope.toolCenterHoleBoundaries) {
            std::vector<PathPrimitive> rotLoop;
            rotLoop.reserve(loop.size());
            for (const auto& p : loop) {
                rotLoop.push_back(rotatePrimitiveLocal(p, cosA, sinA));
            }
            rotHoleLoops.push_back(rotLoop);
        }

        int N = std::max(1, (int)std::ceil((maxY - minY) / maxStepover));
        double actualStep = (maxY - minY) / N;
        double maxLinkLen = 2.5 * actualStep;

        auto unrot = [&](double x, double y) {
            return DxfPoint(x * cosA - y * sinA, x * sinA + y * cosA);
        };

        std::vector<ClearingCutSegment> segments;
        for (int i = 0; i < N; ++i) {
            double Y = minY + (i + 0.5) * actualStep;

            std::vector<Interval1D> outerInv;
            for (const auto& loop : rotOuterLoops) {
                extractLoopIntervals1D(Y, loop, outerInv);
            }
            outerInv = mergeIntervals1D(outerInv);
            if (outerInv.empty()) continue;

            std::vector<Interval1D> holeInv;
            for (const auto& loop : rotHoleLoops) {
                extractLoopIntervals1D(Y, loop, holeInv);
            }
            holeInv = mergeIntervals1D(holeInv);

            auto validSegs = subtractIntervals1D(outerInv, holeInv);
            for (const auto& seg : validSegs) {
                ClearingCutSegment s;
                s.segId = (int)segments.size();
                s.passIdx = i;
                s.y = Y;
                s.xStart = seg.start;
                s.xEnd = seg.end;
                s.worldStart = unrot(seg.start, Y);
                s.worldEnd = unrot(seg.end, Y);
                s.visited = false;
                segments.push_back(s);
            }
        }

        if (segments.empty()) continue;

        // Build loop anchor lists for topological adjacency and minimal spurs
        std::vector<LoopAnchorList> loopAnchorLists;
        loopAnchorLists.reserve(zones.allowedEnvelope.toolCenterBoundaries.size() +
                                zones.allowedEnvelope.toolCenterHoleBoundaries.size());

        for (size_t l = 0; l < zones.allowedEnvelope.toolCenterBoundaries.size(); ++l) {
            const auto& loop = zones.allowedEnvelope.toolCenterBoundaries[l];
            LoopAnchorList lal;
            lal.loopType = EnvelopeLoopType::OUTER;
            lal.loopIdx = (int)l;
            lal.totalPerimeter = 0.0;
            lal.primStartU.reserve(loop.size());
            for (const auto& prim : loop) {
                lal.primStartU.push_back(lal.totalPerimeter);
                lal.totalPerimeter += primitiveLength(prim);
            }
            loopAnchorLists.push_back(lal);
        }

        for (size_t l = 0; l < zones.allowedEnvelope.toolCenterHoleBoundaries.size(); ++l) {
            const auto& loop = zones.allowedEnvelope.toolCenterHoleBoundaries[l];
            LoopAnchorList lal;
            lal.loopType = EnvelopeLoopType::HOLE;
            lal.loopIdx = (int)l;
            lal.totalPerimeter = 0.0;
            lal.primStartU.reserve(loop.size());
            for (const auto& prim : loop) {
                lal.primStartU.push_back(lal.totalPerimeter);
                lal.totalPerimeter += primitiveLength(prim);
            }
            loopAnchorLists.push_back(lal);
        }

        // Register segment endpoints as anchors
        for (const auto& s : segments) {
            for (int endpt = 0; endpt < 2; ++endpt) {
                bool isExit = (endpt == 1);
                const DxfPoint& pt = isExit ? s.worldEnd : s.worldStart;

                int bestListIdx = -1;
                int bestPrimIdx = -1;
                DxfPoint bestProj;
                double bestU = 0.0;
                double bestDist = 1e9;

                for (size_t listIdx = 0; listIdx < loopAnchorLists.size(); ++listIdx) {
                    const auto& lal = loopAnchorLists[listIdx];
                    const auto& loop = (lal.loopType == EnvelopeLoopType::OUTER) ?
                        zones.allowedEnvelope.toolCenterBoundaries[lal.loopIdx] :
                        zones.allowedEnvelope.toolCenterHoleBoundaries[lal.loopIdx];

                    for (size_t p = 0; p < loop.size(); ++p) {
                        DxfPoint proj;
                        double distAlong = 0.0;
                        double d = projectPointToPrimitive(pt, loop[p], proj, distAlong);
                        if (d < bestDist) {
                            bestDist = d;
                            bestListIdx = (int)listIdx;
                            bestPrimIdx = (int)p;
                            bestProj = proj;
                            bestU = lal.primStartU[p] + distAlong;
                        }
                    }
                }

                if (bestDist <= 0.2 && bestListIdx >= 0) {
                    LoopAnchor anc;
                    anc.loopType = loopAnchorLists[bestListIdx].loopType;
                    anc.loopIdx = loopAnchorLists[bestListIdx].loopIdx;
                    anc.segId = s.segId;
                    anc.isExit = isExit;
                    anc.passIdx = s.passIdx;
                    anc.u = bestU;
                    anc.projPt = bestProj;
                    anc.primIdx = bestPrimIdx;
                    loopAnchorLists[bestListIdx].anchors.push_back(anc);
                }
            }
        }

        // Sort anchors circularly along each loop
        for (auto& lal : loopAnchorLists) {
            std::sort(lal.anchors.begin(), lal.anchors.end(), [](const LoopAnchor& a, const LoopAnchor& b) {
                return a.u < b.u;
            });
        }

        // Map (segId, isExit) -> (listIdx, anchorIdx)
        struct EndpointAnchorRef {
            int listIdx = -1;
            int anchorIdx = -1;
        };
        std::vector<EndpointAnchorRef> endpointAnchors(2 * segments.size(), {-1, -1});
        for (size_t listIdx = 0; listIdx < loopAnchorLists.size(); ++listIdx) {
            const auto& lal = loopAnchorLists[listIdx];
            for (size_t a = 0; a < lal.anchors.size(); ++a) {
                const auto& anc = lal.anchors[a];
                int key = 2 * anc.segId + (anc.isExit ? 1 : 0);
                if (key >= 0 && key < (int)endpointAnchors.size()) {
                    endpointAnchors[key] = {(int)listIdx, (int)a};
                }
            }
        }

        // Track spurred / linked gaps on each loop
        std::vector<std::vector<bool>> loopGapSpurred(loopAnchorLists.size());
        for (size_t listIdx = 0; listIdx < loopAnchorLists.size(); ++listIdx) {
            loopGapSpurred[listIdx].assign(loopAnchorLists[listIdx].anchors.size(), false);
        }

        std::vector<AnalyticalPath> paths;
        AnalyticalPath currentPath;
        double totalCutLen = 0.0;
        double totalLinkLen = 0.0;

        auto tryEmitSpur = [&](const EndpointAnchorRef& ref, AnalyticalPath& path) {
            if (ref.listIdx < 0 || ref.anchorIdx < 0) return;
            auto& lal = loopAnchorLists[ref.listIdx];
            int M = (int)lal.anchors.size();
            if (M < 2) return;

            int idxA = ref.anchorIdx;
            const auto& ancA = lal.anchors[idxA];
            const auto& loop = (ancA.loopType == EnvelopeLoopType::OUTER) ?
                zones.allowedEnvelope.toolCenterBoundaries[ancA.loopIdx] :
                zones.allowedEnvelope.toolCenterHoleBoundaries[ancA.loopIdx];

            // Check forward neighbor
            int idxFwd = (idxA + 1) % M;
            const auto& ancFwd = lal.anchors[idxFwd];
            int gapFwd = idxA;

            if (!loopGapSpurred[ref.listIdx][gapFwd]) {
                if (std::abs(ancA.passIdx - ancFwd.passIdx) == 1) {
                    double L = (ancFwd.u >= ancA.u) ? (ancFwd.u - ancA.u) : (ancFwd.u + lal.totalPerimeter - ancA.u);
                    if (L > actualStep + 1e-3) {
                        double Lspur = L - actualStep;
                        std::vector<PathPrimitive> fwdPrims, revPrims;
                        if (traceBoundarySubpath(loop, ancA.projPt, ancA.primIdx, Lspur, true, fwdPrims, revPrims)) {
                            for (const auto& p : fwdPrims) path.push_back(p);
                            for (const auto& p : revPrims) path.push_back(p);
                            loopGapSpurred[ref.listIdx][gapFwd] = true;
                            totalCutLen += 2.0 * Lspur;
                            return;
                        }
                    }
                }
            }

            // Check backward neighbor
            int idxBwd = (idxA + M - 1) % M;
            const auto& ancBwd = lal.anchors[idxBwd];
            int gapBwd = idxBwd;

            if (!loopGapSpurred[ref.listIdx][gapBwd]) {
                if (std::abs(ancA.passIdx - ancBwd.passIdx) == 1) {
                    double L = (ancA.u >= ancBwd.u) ? (ancA.u - ancBwd.u) : (ancA.u + lal.totalPerimeter - ancBwd.u);
                    if (L > actualStep + 1e-3) {
                        double Lspur = L - actualStep;
                        std::vector<PathPrimitive> fwdPrims, revPrims;
                        if (traceBoundarySubpath(loop, ancA.projPt, ancA.primIdx, Lspur, false, fwdPrims, revPrims)) {
                            for (const auto& p : fwdPrims) path.push_back(p);
                            for (const auto& p : revPrims) path.push_back(p);
                            loopGapSpurred[ref.listIdx][gapBwd] = true;
                            totalCutLen += 2.0 * Lspur;
                            return;
                        }
                    }
                }
            }
        };

        size_t visitedCount = 0;
        DxfPoint curPt(0, 0);
        int curPass = -1;
        int curSegId = -1;
        bool curIsExit = true;
        int passDir = 1;
        bool hasCur = false;

        while (visitedCount < segments.size()) {
            if (!hasCur) {
                // Find unvisited segment with lowest passIdx
                int bestStartIdx = -1;
                for (size_t s = 0; s < segments.size(); ++s) {
                    if (segments[s].visited) continue;
                    if (bestStartIdx < 0 || segments[s].passIdx < segments[bestStartIdx].passIdx ||
                        (segments[s].passIdx == segments[bestStartIdx].passIdx && segments[s].xStart < segments[bestStartIdx].xStart)) {
                        bestStartIdx = (int)s;
                    }
                }
                if (bestStartIdx < 0) break;

                auto& seg = segments[bestStartIdx];
                seg.visited = true;
                visitedCount++;

                DxfPoint entryPt = seg.worldStart;
                DxfPoint exitPt  = seg.worldEnd;

                // Check entry spur before cut stroke
                EndpointAnchorRef refEntry = endpointAnchors[2 * seg.segId + 0];
                tryEmitSpur(refEntry, currentPath);

                PathPrimitive cutPrim = PathPrimitive::CreateLine(entryPt, exitPt);
                currentPath.push_back(cutPrim);
                totalCutLen += distPt(entryPt, exitPt);

                curPt = exitPt;
                curPass = seg.passIdx;
                curSegId = seg.segId;
                curIsExit = true;
                passDir = 1;
                hasCur = true;
                continue;
            }

            // Look for best adjacent pass segment to continue the zig-zag ribbon
            int bestNextIdx = -1;
            bool enterLeft = true;
            std::vector<PathPrimitive> bestLinkPrims;
            double bestLinkDist = 1e12;

            int targetPass = curPass + passDir;
            for (size_t s = 0; s < segments.size(); ++s) {
                if (segments[s].visited || segments[s].passIdx != targetPass) continue;

                // Try entering from worldStart
                std::vector<PathPrimitive> linkL;
                double lenL = 0.0;
                if (tryCreateLinkLocal(curPt, segments[s].worldStart,
                                       zones.allowedEnvelope.toolCenterBoundaries,
                                       zones.allowedEnvelope.toolCenterHoleBoundaries,
                                       maxLinkLen, linkL, lenL)) {
                    if (lenL < bestLinkDist) {
                        bestLinkDist = lenL;
                        bestNextIdx = (int)s;
                        enterLeft = true;
                        bestLinkPrims = linkL;
                    }
                }

                // Try entering from worldEnd
                std::vector<PathPrimitive> linkR;
                double lenR = 0.0;
                if (tryCreateLinkLocal(curPt, segments[s].worldEnd,
                                       zones.allowedEnvelope.toolCenterBoundaries,
                                       zones.allowedEnvelope.toolCenterHoleBoundaries,
                                       maxLinkLen, linkR, lenR)) {
                    if (lenR < bestLinkDist) {
                        bestLinkDist = lenR;
                        bestNextIdx = (int)s;
                        enterLeft = false;
                        bestLinkPrims = linkR;
                    }
                }
            }

            // If not found in passDir, try opposite direction (passDir = -passDir)
            if (bestNextIdx < 0) {
                targetPass = curPass - passDir;
                for (size_t s = 0; s < segments.size(); ++s) {
                    if (segments[s].visited || segments[s].passIdx != targetPass) continue;

                    std::vector<PathPrimitive> linkL;
                    double lenL = 0.0;
                    if (tryCreateLinkLocal(curPt, segments[s].worldStart,
                                           zones.allowedEnvelope.toolCenterBoundaries,
                                           zones.allowedEnvelope.toolCenterHoleBoundaries,
                                           maxLinkLen, linkL, lenL)) {
                        if (lenL < bestLinkDist) {
                            bestLinkDist = lenL;
                            bestNextIdx = (int)s;
                            enterLeft = true;
                            bestLinkPrims = linkL;
                        }
                    }

                    std::vector<PathPrimitive> linkR;
                    double lenR = 0.0;
                    if (tryCreateLinkLocal(curPt, segments[s].worldEnd,
                                           zones.allowedEnvelope.toolCenterBoundaries,
                                           zones.allowedEnvelope.toolCenterHoleBoundaries,
                                           maxLinkLen, linkR, lenR)) {
                        if (lenR < bestLinkDist) {
                            bestLinkDist = lenR;
                            bestNextIdx = (int)s;
                            enterLeft = false;
                            bestLinkPrims = linkR;
                        }
                    }
                }
                if (bestNextIdx >= 0) passDir = -passDir;
            }

            if (bestNextIdx >= 0) {
                auto& seg = segments[bestNextIdx];
                seg.visited = true;
                visitedCount++;

                DxfPoint entryPt = enterLeft ? seg.worldStart : seg.worldEnd;
                DxfPoint exitPt  = enterLeft ? seg.worldEnd   : seg.worldStart;
                int nextEntryKey = enterLeft ? 0 : 1;

                EndpointAnchorRef refCurExit = endpointAnchors[2 * curSegId + (curIsExit ? 1 : 0)];
                EndpointAnchorRef refNextEntry = endpointAnchors[2 * seg.segId + nextEntryKey];

                if (refCurExit.listIdx >= 0 && refCurExit.listIdx == refNextEntry.listIdx) {
                    int M = (int)loopAnchorLists[refCurExit.listIdx].anchors.size();
                    if (M >= 2) {
                        if ((refCurExit.anchorIdx + 1) % M == refNextEntry.anchorIdx) {
                            loopGapSpurred[refCurExit.listIdx][refCurExit.anchorIdx] = true;
                        } else if ((refNextEntry.anchorIdx + 1) % M == refCurExit.anchorIdx) {
                            loopGapSpurred[refCurExit.listIdx][refNextEntry.anchorIdx] = true;
                        }
                    }
                }

                for (const auto& lp : bestLinkPrims) {
                    currentPath.push_back(lp);
                }
                totalLinkLen += bestLinkDist;

                // Check entry spur at entryPt before cut stroke
                tryEmitSpur(refNextEntry, currentPath);

                PathPrimitive cutPrim = PathPrimitive::CreateLine(entryPt, exitPt);
                currentPath.push_back(cutPrim);
                totalCutLen += distPt(entryPt, exitPt);

                curPt = exitPt;
                curPass = seg.passIdx;
                curSegId = seg.segId;
                curIsExit = enterLeft ? true : false;
            } else {
                // Tier C: End of current branch. Break chain cleanly and take safe Z air-jump
                EndpointAnchorRef refCurExit = endpointAnchors[2 * curSegId + (curIsExit ? 1 : 0)];
                tryEmitSpur(refCurExit, currentPath);

                if (!currentPath.empty()) paths.push_back(currentPath);
                currentPath.clear();
                hasCur = false;
            }
        }

        if (hasCur) {
            EndpointAnchorRef refCurExit = endpointAnchors[2 * curSegId + (curIsExit ? 1 : 0)];
            tryEmitSpur(refCurExit, currentPath);
        }
        if (!currentPath.empty()) paths.push_back(currentPath);

        // Score: primary goal is minimal chain breaks (retracts), secondary is minimal travel
        double score = paths.size() * 1e6 + (totalCutLen + totalLinkLen);
        if (score < bestScore) {
            bestScore = score;
            bestPaths = paths;
        }
    }

    return bestPaths;
}

std::vector<LevelMachiningToolpaths> computeAllPartMachiningToolpaths(
    const DxfModel& model,
    const CamPart& part,
    const std::vector<MachiningLevel>& levels,
    const std::vector<ShapePaths>& allShapePaths)
{
    std::vector<LevelMachiningToolpaths> result;
    result.reserve(levels.size());

    for (const auto& level : levels) {
        MachiningLevelPaths lp = computeMachiningLevelPaths(model, part, level, allShapePaths);
        result.push_back(computeLevelMachiningToolpaths(model, part, lp));
    }

    return result;
}
