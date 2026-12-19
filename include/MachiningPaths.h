#ifndef MACHININGPATHS_H
#define MACHININGPATHS_H

#include "AnalyticalToolpath.h"
#include "AnalyticalBoolean.h"
#include <vector>

// Generic 2D planar domain represented as outer loop(s) with hole(s)
struct ClearingDomain {
    // 1. Cutting boundary loops (cutter flutes / material removal limit)
    std::vector<AnalyticalPath> outerBoundaries;          // Cutting edge must stay INSIDE
    std::vector<AnalyticalPath> holeBoundaries;           // Cutting edge must stay OUTSIDE

    // 2. Tool center boundary loops (cutter center point limit)
    std::vector<AnalyticalPath> toolCenterBoundaries;      // Tool center must stay INSIDE
    std::vector<AnalyticalPath> toolCenterHoleBoundaries;  // Tool center must stay OUTSIDE

    // Accessors matching mathematical specification
    const std::vector<AnalyticalPath>& outer() const { return outerBoundaries; }
    std::vector<AnalyticalPath>& outer() { return outerBoundaries; }

    const std::vector<AnalyticalPath>& holes() const { return holeBoundaries; }
    std::vector<AnalyticalPath>& holes() { return holeBoundaries; }

    const std::vector<AnalyticalPath>& toolCenter() const { return toolCenterBoundaries; }
    std::vector<AnalyticalPath>& toolCenter() { return toolCenterBoundaries; }

    const std::vector<AnalyticalPath>& toolCenters() const { return toolCenterHoleBoundaries; }
    std::vector<AnalyticalPath>& toolCenters() { return toolCenterHoleBoundaries; }

    bool empty() const {
        return outerBoundaries.empty() && toolCenterBoundaries.empty()
            && holeBoundaries.empty() && toolCenterHoleBoundaries.empty();
    }
};

// Dual-domain geometric descriptors for level floor clearing
struct LevelClearingZones {
    // 1. Hard safety envelope: cutter has complete freedom to roam here
    ClearingDomain allowedEnvelope;

    // 2. Mandatory target coverage: must be completely evacuated
    ClearingDomain requiredCoverage;

    bool empty() const {
        return allowedEnvelope.empty() && requiredCoverage.empty();
    }
};

struct MachiningPocket {
    AnalyticalPath outerBoundary;                 // CCW (pocket outer boundary)
    std::vector<AnalyticalPath> islandBoundaries; // CCW (boss obstacles inside this pocket)

    bool empty() const { return outerBoundary.empty(); }

    double getNetArea() const {
        double area = std::abs(getAnalyticalPathArea(outerBoundary));
        for (const auto& isl : islandBoundaries) {
            area -= std::abs(getAnalyticalPathArea(isl));
        }
        return (area > 0.0) ? area : 0.0;
    }
};

enum class ToolpathMotionType {
    CUTTING,             // Active material clearing at floor Z (G1/G2/G3 at feedXY)
    STAY_DOWN_TRANSIT,   // Safe transit at floor Z through cleared envelope (G1/G2/G3 at feedXY)
    RETRACT_LIFT,        // Vertical lift to safe Z (G0)
    AIR_RAPID,           // Rapid transit strictly at safe Z (G0)
    RAMP_DESCENT         // Controlled ramp descent into stock at angle <= theta (G1 at F_ramp)
};

struct MachiningMovePrimitive {
    ToolpathMotionType motionType = ToolpathMotionType::CUTTING;
    PathPrimitive primitive;
    double startZ = 0.0;
    double endZ = 0.0;
    double feedrate = 0.0;
};

struct ConnectedLevelToolpath {
    int levelIndex = -1;
    double floorZ = 0.0;
    DxfPoint startPosition{0, 0};
    DxfPoint endPosition{0, 0};
    std::vector<MachiningMovePrimitive> moves;

    bool empty() const { return moves.empty(); }
};

struct LevelMachiningToolpaths {
    int levelIndex = -1;
    double depth = 0.0;
    int belowShapeId = -1;

    // Derived discrete pockets to clear on this level floor
    std::vector<MachiningPocket> pockets;

    // Concrete boss wall outline milling toolpaths (always run at level stepdowns)
    std::vector<AnalyticalPath> bossToolpaths;

    // Dual-domain clearing descriptors for floor clearing
    LevelClearingZones clearingZones;

    // Infill passes (optional concentric or raster toolpaths)
    std::vector<AnalyticalPath> infillToolPaths;

    // Connected toolpath sequence including cutting, stay-down, air rapids, and ramp entries
    ConnectedLevelToolpath connectedToolpath;

    bool empty() const {
        return pockets.empty() && bossToolpaths.empty() && clearingZones.empty();
    }
};

// Inverts an analytical path: reverses primitive sequence and geometry (endpoints and arc CCW)
AnalyticalPath invertAnalyticalPath(const AnalyticalPath& path);

// Links disjoint floor clearing paths and perimeter paths into a connected machining sequence
ConnectedLevelToolpath sequenceAndLinkLevelToolpaths(
    const std::vector<AnalyticalPath>& infillPaths,
    const std::vector<AnalyticalPath>& bossPaths,
    const LevelClearingZones& zones,
    double toolDiameter = 2.0,
    double rampAngleDeg = 20.0,
    double feedXY = 500.0,
    double feedZ = 250.0,
    double safeZ = 10.0,
    double topHeight = 10.0,
    double floorZ = 0.0);

// Emits collision-free G-code for a connected level toolpath
void emitConnectedToolpathGCode(
    std::ofstream& out,
    const ConnectedLevelToolpath& connPath,
    double safeZ,
    DxfPoint& currentToolPos,
    bool& isRetracted,
    const DxfPoint& zeroOffset = DxfPoint(0.0, 0.0));

// Generates zig-zag floor clearing toolpaths covering requiredCoverage with optimal angle
std::vector<AnalyticalPath> generateFloorClearingToolpaths(
    const LevelClearingZones& zones,
    double toolDiameter = 2.0,
    double stepoverPercent = 70.0);

// Orchestrates boolean subtraction of all islands from the material boundary for a level
LevelMachiningToolpaths computeLevelMachiningToolpaths(
    const DxfModel& model,
    const CamPart& part,
    const MachiningLevelPaths& levelPaths,
    double toolDiameter = 2.0,
    double bossAvoidancePercent = 20.0,
    double overcutPercent = 30.0,
    double stepoverPercent = 70.0,
    double rampAngle = 20.0,
    double feedXY = 500.0,
    double feedZ = 250.0,
    double safeZ = 10.0,
    double topHeight = 10.0);

// Batch compute for all levels in a part
std::vector<LevelMachiningToolpaths> computeAllPartMachiningToolpaths(
    const DxfModel& model,
    const CamPart& part,
    const std::vector<MachiningLevel>& levels,
    const std::vector<ShapePaths>& allShapePaths);

// Multi-pass stepdown toolpaths for a level
std::vector<ConnectedLevelToolpath> generateLevelMultiPassToolpaths(
    const DxfModel& model,
    const CamPart& part,
    const MachiningLevelPaths& levelPaths,
    double toolDiameter = 2.0,
    double bossAvoidancePercent = 20.0,
    double overcutPercent = 30.0,
    double stepoverPercent = 70.0,
    double stepdown = 1.0,
    double rampAngle = 20.0,
    double feedXY = 500.0,
    double feedZ = 250.0,
    double safeZ = 10.0,
    double topHeight = 10.0);

// Multi-pass stepdown toolpaths for outer part cutout profile
std::vector<ConnectedLevelToolpath> generateOuterCutoutMultiPassToolpaths(
    const std::vector<AnalyticalPath>& cutoutPaths,
    double toolDiameter = 2.0,
    double stepdown = 1.0,
    double rampAngle = 20.0,
    double feedXY = 500.0,
    double feedZ = 250.0,
    double safeZ = 10.0,
    double topHeight = 10.0,
    double targetZ = 0.0);

#endif // MACHININGPATHS_H
