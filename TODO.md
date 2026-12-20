# TODO

## High Priority

### 1. Wall Contouring Quality & Finish

#### Tangential Lead-In and Lead-Out Arcs for Boss / Wall Contours
- **Problem:** Currently, boss perimeter passes plunge and retract directly on the finished part wall, which can cause cutter deflection notches and surface dwell marks.
- **Solution:** Add smooth tangential circular lead-in and lead-out roll arcs (or ramps starting away from the wall) when entering and exiting closed perimeter contours.
- **Benefits:** Clean wall blend with zero witness marks on finished edges.

#### Roughing Stock Allowance & Spring Finish Passes
- **Problem:** Cutting walls at final tolerance during heavy roughing stepdowns causes tool deflection and wall taper.
- **Solution:** Support radial stock allowance (e.g. 0.2–0.5 mm) during coarse clearing stepdowns, followed by a dedicated full-depth finish / spring pass with 0.0 mm allowance.
- **Benefits:** Accurate vertical walls and superior surface finish.

---

## Lower Priority

### 2. Floor Area "Outline Clearing" Toolpath (Deprioritized)
- **Status:** Deprioritized due to high geometric risk and topological complexity in narrow channels and island bottlenecks.
- **Detailed Plan & Risk Analysis:** See [`FLOOR_OUTLINE_CLEARING_PLAN.md`](FLOOR_OUTLINE_CLEARING_PLAN.md).
- **Summary:** Investigates running perimeter outline passes along floor boundaries prior to zig-zag infill. Documented with full architectural risk analysis covering infill domain shrinkage, narrow-channel collisions, and redundancy against existing boss perimeter milling.

### 3. Machining & Motion Settings

#### Configurable Stay-Down Linking Thresholds & Transit Feedrate
- **Problem:** Stay-down transit thresholds ($D_{\text{max}} = 4.0 \times D$, $L_{\text{max}} = 6.0 \times D$) and transit feedrates at floor Z are currently hardcoded in `sequenceAndLinkLevelToolpaths`.
- **Solution:** Expose these settings in the UI and project configuration:
  - **Max Straight Transit Distance:** Multiplier of tool diameter before triggering a Safe-Z air retract.
  - **Max Boundary Glide Distance:** Multiplier of tool diameter before triggering a Safe-Z air retract.
  - **Stay-Down Transit Feedrate:** Dedicated high-speed cutting feedrate for floor-level repositioning moves.

#### Configurable Infill Raster Angle
- **Problem:** Floor clearing angle is automatically determined, but specific grain orientations, surface aesthetic requirements, or long thin features may benefit from manual orientation.
- **Solution:** Add an infill angle option in Machining Settings (Auto, 0° Horizontal, 90° Vertical, or Custom Angle).

---

### 4. Build & Developer Ergonomics

#### Precompiled wxWidgets Package (Completed)
- **Status:** Done. Release archive available at [Build Dependencies & Libraries](https://github.com/davidsbender/BendiCAM/releases/tag/build-deps).
- Contains static libraries (`*.a`), interface headers (`include/wx`), and `mswu` setup headers for MinGW GCC without requiring wxWidgets source compilation.

