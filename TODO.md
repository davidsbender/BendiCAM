# TODO

## Floor Clearing Cusp Prevention & High-Speed Boundary Linking along Boss/Island Outlines

### 1. Problem Statement & Root Cause Diagnosis
- **The Early Termination / Disconnection Phenomenon:**
  In floor clearing infill, parallel zig-zag passes terminate against curved island boundaries (e.g. in `examples/Kugellift simpel.dxf` Level 2, the vertical pass at $X = 374.989$ terminates at $Y = 155.796$ against the $R = 13.4\text{ mm}$ fillet arc, while the adjacent pass at $X = 373.599$ travels all the way to $Y = 200.958$).
  - The 1D interval subtraction ($I_{\text{valid}} = I_{\text{outer}} \setminus I_{\text{hole}}$) correctly clips $X = 374.989$ because above $Y = 155.796$ that pass falls inside the forbidden hole boundary ($X_{\text{hole}} = 374.6\text{ mm}$).
  - However, direct straight linking between $(374.989, 155.796)$ and $(373.599, 200.958)$ ($45.2\text{ mm}$) would slice straight through the solid island.
  - The linker therefore breaks the path, causing **18 unnecessary retracts to Safe Z and re-plunges** on a single level floor (fragmenting infill into 19 isolated chains), and leaving a visible gap in the blue floor.

- **The "Wrong-Side" Link Scallop & Mathematical Cusp Condition:**
  In standard zig-zag rastering, every second link occurs on the "wrong side" (the far boundary). Between passes returning to the boss boundary, the tool does not travel along the boundary, leaving an unvisited gap along the wall proportional to stepover $S$.
  - The envisioned boss wall finish pass (`bossToolpaths`) runs at distance $R = 0.5 D$ from the wall, reaching an outer cutting boundary of $D$ ($100\%$).
  - Floor clearing stops at distance $M$ from the wall ($M = \text{boss margin} = D - \text{overcut} = 100\% - \text{overcut}$).
  - The radial overlap between outline milling and floor clearing is $(D - M) = 100\% - M$.
  - **The Zero-Cusp Threshold:**
    $$\mathbf{S + M \le 100\%} \quad (\text{No Cusps Form})$$
    $$\mathbf{S + M > 100\%} \quad (\text{Uncut Cusps Guaranteed to Form})$$
    *Where $S = \text{Stepover}$ and $M = \text{Boss Margin} = (100\% - \text{Overcut})$.*
  - For example, with default Stepover $= 70\%$ and Overcut $= 30\%$ ($M = 70\%$):
    $$S + M = 70\% + 70\% = \mathbf{140\%} > 100\%$$
    This leaves an uncut triangular cusp of up to **$0.151\text{ mm}$** along the fillet arc.
  - Higher stepover (e.g. $95\%$) and larger boss margin (e.g. $30\%$) increase $S + M$ (e.g. $125\%$), widening the uncut gap.

---

### 2. Architecture & The Two-Part Solution

#### The Boss Perimeter Pass is Planned Separately (`bossToolpaths`)
- Every boss/island already has a dedicated **Wall Contour / Perimeter Milling Pass** planned as an independent machining step (`bossToolpaths`):
  - Runs at distance $R = 0.5 D$ from the island outline at stepdowns and full floor depth.
  - The cutter inner edge touches the island wall ($0.0\text{ mm}$), finish-machining the vertical wall perimeter.
  - The cutter outer cutting edge reaches **$1.0 D$** ($100\%$) away from the wall into the pocket floor area.

#### The Dual-Zone Freedom Band (Radial Overlap)
- Floor clearing infill operates on `requiredCoverage.holeBoundaries`, which is offset outward from the island wall by $M = D - \text{overcut}$ (e.g. $1.4\text{ mm}$ for $D = 2.0\text{ mm}$ and $30\%$ overcut).
- The cutter inner edge during floor clearing reaches distance:
  $$M - 0.5 D = 0.5 D - \text{overcut} = 0.4\text{ mm}$$
- Because the separately planned boss contour pass sweeps from $0.0\text{ mm}$ to $1.0 D$ ($2.0\text{ mm}$), and floor clearing reaches inward to $0.4\text{ mm}$, there is a **$0.6\text{ mm}$ radial overlap / freedom band**:
  - The floor clearing cutter can freely maneuver inside this band.
  - It is **physically separated from the island outline** by $0.4\text{ mm}$ of open space, making it impossible to gouge the finished wall.

---

#### Part A: High-Speed Boundary Linking along Islands (Zero Retracts)
- When adjacent zig-zag passes end against an obstacle boundary on the "linked side", do not break the chain and retract to Safe Z.
- Instead, link the two endpoints by **gliding along the boundary contour** (`requiredCoverage.holeBoundaries`) inside the freedom band.
- Keeps the tool down at floor depth, merging fragmented chains into continuous machining loops and eliminating plunge dwell marks.

#### Part B: Localized Boundary Spurs on the "Wrong Side" (Zero Cusps, No Second Perimeter Loop)
- **Why No Second Perimeter Loop is Needed:**
  - The perimeter pass around the boss wall is **planned separately** as the dedicated boss contour milling step (`bossToolpaths`).
  - Running a second perimeter loop in floor clearing would be completely redundant, cutting empty air over $>90\%$ of the island perimeter.
- **Handling the "Wrong Side" Scallop:**
  - In standard zig-zag rastering, every second link occurs on the far pocket boundary. On this unlinked side, the cutter does not travel along the island boundary.
  - On straight walls perpendicular to passes ($\theta \approx 90^\circ$), the radial overlap ($100\% - M$) exceeds the scallop depth ($S + M \le 100\%$). The separately planned boss contour pass and floor passes already seamlessly overlap. **Zero spurs are emitted.**
  - Where the boundary curves (fillet arcs) or slopes at a shallow angle ($S + M > 100\%$), an uncut scallop apex forms between passes outside the reach of the boss contour pass.
- **Execution via Boundary Spurs:**
  - Upon reaching the island boundary on the unlinked side, the cutter executes a localized out-and-back spur along the `requiredCoverage` boundary curve towards the previous pass to evacuate the scallop apex.
  - The cutter retraces its path through empty air back to the pass endpoint before continuing down the zig-zag pass.
  - Preserves underlying primitive geometry: spurs along curved fillets follow the circular arc (`ARC`), avoiding straight-line chord deviation into the island.
  - Delivers $0.000\text{ mm}$ cusps everywhere without running any redundant full perimeter loops.

---

### 3. Implementation Steps in `src/MachiningPaths.cpp`
1. **Boundary-Tracing Linker (Part A) - RESOLVED:**
   - Implemented 3-Tier linker in `generateFloorClearingToolpaths`: Tier A (safe straight line), Tier B (exact analytical boundary glide along circular `ARC` or `LINE` on obstacle/outer loops), and Tier C (clean chain break and safe Z air-jump between branches).
2. **Localized Boundary Spurs (Part B) - RESOLVED:**
   - Implemented minimal one-sided boundary spurs in `generateFloorClearingToolpaths`:
     - $O(1)$ topological adjacency via circular anchor parameterization ($u \in [0, L_{\text{loop}})$) and neighbor lookup on all envelope loops.
     - Exact projection snaps to underlying primitives (radial for `ARC`, orthogonal for `LINE`).
     - Minimal advance distance $L_{\text{spur}} = L - S$ with zero-length guard and vertex snapping.
     - Strict one-sided emission (`gapSpurred` tracking) and reverse retrace (`outRetrace`) down at floor depth (zero Z retracts).
3. **Verification:**
   - Verify infill chain count on Level 2 drops from 19 disconnected chains to continuous loops.
   - Verify uncut floor points drop to 0 across all stepover values ($50\% - 95\%$) and boss margins without requiring a redundant second perimeter loop.

---

## allowedEnvelope around material calculation (RESOLVED)

- `allowedEnvelope.outer = offset(material.outline, toolRadius + overcutAbsolute, outwards)` -> cutting boundary (cutting edge must stay inside)
- `allowedEnvelope.toolCenter = offset(material.outline, overcutAbsolute, outwards)` -> cutter center boundary (tool center must stay inside)

## Sharp Machining Corner Spurs Along Boss Toolpath

When a boss toolpath clips against a material floor boundary (e.g. where a boss meets or crosses the edge of a pocket floor or stock boundary), an out-and-back spur following that boss toolpath is required to completely clear the corner down to the floor depth.

### 1. Geometric Necessity (Why Stock & Boss Passes Miss the Corner)
- **The Pocket Clearing Pass:** The pocket outer boundary turns at the inward-offset corner $(+R, +R)$, leaving an unmachined fillet/cusp of radius $R$ ($0 < X < R, 0 < Y < R$) anchored at the corner apex $(0, 0)$.
- **The Outer Profile / Stock Pass ("Material in Boss Role"):** Runs outside the part at $X = -R$. The cutter edge only reaches $X \le 0$ tangentially and touches **zero percent** of the uncut cusp in $X > 0$.
- **The Boss Clearing Pass Inside the Pocket:** Was clipped at $X = +R$ by Boolean subtraction against the floor boundary and never travels into $X < +R$.
- **The Solution:** Extending a spur along the boss toolpath from the pocket corner $(+R, +R)$ outward to the toolpath of the material in its boss role ($X = -R$) cleanly evacuates the entire corner cusp.

### 2. Why Out-and-Back on the Exact Same Path is Optimal
1. **Guaranteed Gouge-Free:**
   - **Outward Stroke:** The tool follows the boss offset line, remaining strictly tangent to the boss boundary.
   - **Return Stroke:** The cutter retraces the exact path it just evacuated through open space. It is mathematically impossible to gouge the boss wall or the floor.
2. **Zero Cutting Load on Return:**
   - Because all material was removed during the outward stroke, the return stroke travels through empty air.
   - Eliminates lateral cutting forces, tool deflection, vibration, and chatter.
3. **Loop Continuity (No Retracts):**
   - The pocket loop remains a continuous 2D motion without needing to break, retract to Safe Z, or re-plunge.
   - The cutter reaches the corner, steps out to the apex, steps back, and smoothly continues around the pocket boundary.
4. **Natural Geometry Conformance:**
   - The spur inherits the underlying boss primitive: if the boss edge is a line, the spur is a straight line; if the boss edge is an arc, the spur follows that circular arc.
5. **Architectural Consistency:**
   - Matches BendiCAM's existing corner spur execution model (`PathPrimitive::hasEndSpur`, `endSpurApex`, and `G1` out-and-back emission).

---

## 1. Tangential Lead-In and Lead-Out Arcs for Boss Wall Contouring
- **Description:** When contouring boss outlines, use smooth tangential roll-in and roll-out arcs (or helical ramp entries) rather than direct radial plunges against the wall.
- **Benefits:**
  - Prevents visible dwell marks, tool deflection notches, and localized cutter stress at the start/end points of the wall contour pass.
  - Ensures a seamless blend on closed perimeter walls.

---

## 2. Separate Roughing (Coarse) and Finishing (Spring) Passes for Boss Walls
- **Description:** Support multi-pass wall machining with radial stock allowance:
  - **Coarse / Roughing Passes:** Run during stepdown clearing with a small radial offset allowance (e.g. 0.2–0.5 mm) to absorb heavy cutting loads.
  - **Final Finish / Spring Pass:** Run at full depth (or final stepdown) with zero allowance at high spindle RPM and controlled feed rate to remove deflection taper and deliver a mirror wall finish.

---

## 3. Dual Toolpath Generation Modes: High Finish vs. High Speed
- **Description:** Allow user selection of toolpath strategy in Machining Settings:
  - **Decoupled Mode (Default / High Finish):** Continuous outward boss contours with pure climb milling + separate floor clearing passes. Eliminates spurs and direction reversals.
  - **Integrated Mode (High Speed / Utility):** Single composite loop with out-and-back spurs at sharp corners to eliminate redundant cutting overlap at shared edges.

---

## 4. Floor Clearing Infill Strategies & Smooth Transitions
- **Description:** Implement raster/scanline and concentric offset infill generators consuming the Three-Zone clearing model:
  - **Scanline / Zig-Zag Clearing:** Configurable raster angle ($0^\circ$ horizontal, $90^\circ$ vertical, or along principal bounding box axis).
  - **High-Speed Smooth Reversals:** Cutter reverses direction inside the "May-Be-Cleared" freedom zone using tangential S-curves, loops, or roll-outs rather than abrupt linear stops.
  - **Concentric Offset Clearing:** Alternative offset-ring clearing strategy bounded by the Must-Clear and May-Clear zones.

---

## Precompiled wxWidgets Library Support

- Investigate if and how precompiled wxWidgets libraries can be integrated into the build configuration (Code::Blocks / MinGW Makefile).
- Enables building and developing BendiCAM on machines where wxWidgets source trees are not present.

---

## Margins

### allowedEnvelope

Element: [Boss 1 outline] -> Operation: [offset outwards by bossAvoidanceAbsolute] -> Element: [Boss 1 allowed envelope hole (cutting limit, outside is allowed)]
Element: [Boss 1 outline] -> Operation: [offset outwards by (bossAvoidanceAbsolute + toolRadius)] -> Element: [Boss 1 allowed envelope tool center (tool center limit, outside is allowed)]
...etc. for all bosses on stock...

Element: [Material outline] -> Operation: [offset outwards by (toolRadius + overcutAbsolute)] -> Element: [allowedEnvelope.outer (cutting limit, inside is allowed)]
Element: [Material outline] -> Operation: [offset outwards by overcutAbsolute] -> Element: [allowedEnvelope.toolCenter (tool center limit, inside is allowed)]

### requiredCoverage

Element: [Boss 1 outline] -> Operation: [offset outwards by (tool diameter - overcut)] -> Element: [Boss 1 required envelope (hole, outside is required)]
Element: [Boss 2 outline] -> Operation: [offset outwards by (tool diameter - overcut)] -> Element: [Boss 2 required envelope (hole, outside is required)]

---

## Configurable Stay-Down Linking Thresholds & UI Settings
- **Description:** Expose stay-down transit thresholds in the Machining/Tool Settings UI rather than relying on hardcoded defaults:
  - **Direct Straight Max Distance ($D_{\text{max}}$):** Multiplier of tool diameter (default $4.0 \times D_{\text{tool}}$). Controls when to transit straight at floor Z vs. taking an air retract.
  - **Boundary Glide Max Distance ($L_{\text{max}}$):** Multiplier of tool diameter (default $6.0 \times D_{\text{tool}}$). Controls how far the tool may detour along obstacle perimeters at floor Z before preferring a Safe-Z air retract.
  - **Stay-Down Feedrate Override:** Option to specify a dedicated transit feedrate at floor Z (e.g. 1.0× to 1.5× cutting feedrate) to reduce non-cutting cycle time while strictly prohibiting rapid ($G0$) moves at cutting depth.
