# Floor Area Outline Clearing: Architecture, Plan & Risk Analysis

## 1. Concept Overview

The **Floor Area Outline Clearing** strategy was proposed to improve pocket floor clearing by running a closed contour/perimeter clearing pass along the boundary of the floor prior to (or alongside) the raster zig-zag infill passes.

### Intended Benefits
* **Pre-clearing the perimeter channel:** Infill passes enter and exit into pre-cut open air rather than crashing directly into solid stock boundaries at pass turnaround endpoints.
* **Reduced cutting load & tool deflection:** Eliminates high shock loads on the tool when raster passes terminate perpendicularly against raw material.
* **Cleaner boundary blend:** Reduces micro-cusps along curved or slanted pocket boundaries.

---

## 2. Proposed Implementation Plan

### Geometry Generation
* **Boundary Source:** Derive closed contours along `clearingZones.allowedEnvelope.toolCenterBoundaries` (the outer cutting limit where tool center can legally travel on the floor).
* **Milling Direction:** Ensure consistent climb-milling loop orientation (CCW for external material boundary, CW for internal pocket boundaries).
* **Storage:** Introduce `floorOutlineToolpaths` in `LevelMachiningToolpaths` alongside `infillToolPaths` and `bossToolpaths`.

### Execution Order within Stepdown Passes
1. **Floor Outline Clearing (`floorOutlineToolpaths`):** Pre-cuts the outer perimeter down to pass floor $Z$ with ramped entry.
2. **Zig-Zag Floor Infill (`infillToolPaths`):** Clears the interior floor, with raster passes entering/exiting into the pre-cleared perimeter channel.
3. **Boss Wall Contouring (`bossToolpaths`):** Dedicated finish passes around island perimeters.

### UI & Visualization
* Add a dedicated checkbox in the Machining Display options (`TabMachining`): `[x] Floor perimeter outline (floorOutlineToolpaths)` with distinctive color coding (e.g., cyan/teal in 2D and 3D views).

---

## 3. Risk & Complexity Analysis (Why Deprioritized)

A detailed technical assessment revealed that transitioning from pure zig-zag rastering to a hybrid "contour-parallel + raster" engine introduces severe architectural risks:

### Risk 1: Narrow Channels, Thin Necks & Topology Collisions
* When an island/boss is situated close to an outer floor boundary (or two islands are separated by less than $2.0 \times D_{\text{tool}}$), the outer outline clearing pass and boss outline pass collide, overlap, or completely squeeze out the space required for infill.
* Handling narrow necks without gouging or redundant passes requires full medial-axis transform or complex analytical offset-curve self-intersection clipping. In an analytical geometry kernel, this is a notorious source of edge-case failures and crashes.

### Risk 2: Domain Shrinking vs. Redundant Air Cutting Dilemma
To integrate an outline pass with raster infill, one of two compromises must be made:
1. **Shrink the Infill Domain:** If the raster infill boundary is inset by tool radius $R$ to account for the outline pass, thin floor regions and narrow passageways can collapse, disconnect, or drop below the threshold of the raster generator, leaving unvisited islands of uncut material.
2. **Do Not Shrink the Infill Domain:** If the raster infill is left un-shrunk, the cutter recuts empty air over the entire perimeter during the infill phase. This almost doubles the non-productive cycle time, defeating the core goal of "improving clearing efficiency."

### Risk 3: Redundancy & Conflict with Dedicated Boss Contouring (`bossToolpaths`)
* Every island/boss already has a dedicated **Wall Contour / Perimeter Milling Pass** planned independently (`bossToolpaths`).
* Running a pre-clearing loop around islands either:
  * Duplicates the existing boss wall pass (cutting the exact same geometry twice), or
  * Runs at an arbitrary intermediate offset within the freedom band, creating overlapping circular toolpaths with minimal material removal benefit and increased machining time.

### Risk 4: Destabilization of the Watertight Stay-Down Linker & Boundary Spurs
* BendiCAM currently achieves 100% gouge-free, zero-cusp floor clearing via its 3-tier stay-down linker, exact circular arc glides, and localized one-sided boundary spurs.
* Modifying the boundary interface where raster passes terminate against the pre-cleared channel risks destabilizing this proven, mathematically verified engine.

---

## 4. Conclusion & Recommended Alternatives

Given that BendiCAM's current floor clearing engine is already robust, gouge-free, and cusp-free across all stepovers ($50\% - 95\%$), the architectural risks of hybrid outline clearing outweigh its potential benefits.

### Higher-Value Alternatives:
1. **Tangential Lead-In and Lead-Out Arcs for Boss Walls:** Eliminates tool deflection notches and dwell marks on finished part walls with minimal risk.
2. **Radial Roughing Stock Allowance & Spring Finish Passes:** Eliminates wall taper and deflection by separating coarse clearing from final wall finishing.
