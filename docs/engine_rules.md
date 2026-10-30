# Rules, representations and extension points

The reconstruction keeps the original algorithms and arithmetic. Named rules
make their relationships visible; they do not turn every native constraint into
an independently adjustable setting. A format field, a gameplay choice and an
arithmetic boundary can share a number without being the same rule.

## Where definitions belong

| Subject | Owning definitions | Consumers and relationships |
| --- | --- | --- |
| World positions | [`world_format`](../src/maths/world_coordinates.h) | Unsigned position words, eight within-cell bits and a separate movement fraction byte. Collision, flight, actor placement and save decoding all use these units. |
| Camera arithmetic | [`render_geometry`](../src/graphics/render_geometry.h) | Camera coordinates, retained projection fractions, accumulator width, signed wrapping, world-to-camera scale, near plane and projection overflow limits. |
| Scene traversal and fog | [`scene_limits`](../src/graphics/render_geometry.h) | Surface/tunnel traversal radii and distance-shade table limits. Scanner capacity is separate from representable projection distance. |
| Framebuffer dimensions | [`display_layout`, `source_sheet_layout`](../src/render/frame_layout.h) | Display bounds/strides and original resource-sheet dimensions are separate. Framebuffer templates carry both dimensions. |
| Borrowed render surfaces | [`indexed_surface`, `const_indexed_surface`](../src/render/indexed_surface.h) | Visible dimensions and storage stride travel with the pixels. Fixed framebuffers lend their storage; blits can use differently sized source and destination surfaces. |
| Raster arithmetic | [`raster_arithmetic`](../src/graphics/raster_arithmetic.h) | Shared edge-step precision and initial half-pixel bias; palette words and clipping division limits remain separate from camera fractions and screen-coordinate storage. |
| Raster clipping | [`raster_viewport`](../src/graphics/raster_viewport.h) | Zero-origin bounds shared by scene models, polygons, lines, discs and particles. Right is inclusive; bottom is excluded from raster writes but permitted for clipped vertices. |
| City scan arithmetic | [`city_scan_rules`, `collect_city_cells`](../src/graphics/city_visibility.h) | Native byte coordinates and carry/borrow stepper, isolated from placement, sorting and rasterisation. |
| Cockpit viewports | [`cockpit_view_layout`](../src/graphics/screen_layout.h) | Caero and Skimma viewport heights, centres and Caero's top strip. Original artwork coordinates remain artwork coordinates. |
| Cities and tunnels | [`world_kind`, `world_profiles`](../src/resources/world_profile.h) | Geometry resource, map resource selection, damage-stage mask and beacon lighting. Configuration identifies world independently of craft. |
| Map dimensions and cell state | [`city_map_size`, `city_cell_index`, `packed_cell_reference`, `city_cell`](../src/game/city_map.h) | The native 128×128 allocation and target permission bit. Model variants/damage and beacon intensity share the state byte deliberately. |
| Delphi power supply | [`delphi_power_rules`, `delphi_power_stations`, `delphi_power_grid`](../src/game/power_grid.h) | Transformer pairs, outage/falloff radii and fade duration. Temporary supply loss scales scripted beacon levels; authorised ruins survive between missions. See [collateral damage and repairs](collateral_damage.md#power-stations-and-beacon-supply). |
| Craft and weapon definitions | [`object_catalogue`](../src/game/object_catalogue.h), [`object_definition`](../src/game/object_definition.h) | Shared definition/model slot layout; typed craft, player and projectile data; per-slot Skimma ammunition records. |
| Authored object parameters | [`original_object_definitions`](../src/game/object_definitions.h) | Generated native values, including speeds, steering, collision dimensions, resistance, weapon cost and callback selection. Update the generator as well as generated output when changing the representation. |
| Actor behaviours | [`object_update`](../src/game/object_update.h), [`scenario_actor`](../src/game/scenario_actor.h) | Named native callbacks and mutable actor state. Mission bytecode still supplies native slot numbers. |
| Flight tuning | [`flight_rules`](../src/game/flight_rules.h), [`caero_energy_state`](../src/game/caero_energy.h) | Skimma drive settings/assist limit/default bias, Caero startup/boost rules and energy capacities. Further coupling and rounding stay beside their flight equations. |
| Projectile storage and identities | [`projectile_limits`, `native_object_layout`](../src/game/native_object_layout.h) | Separate player/hostile capacities and DOS-style reference tokens. Compile-time checks retain the adjacent native token ranges. |
| Collision | [`collision_rules`](../src/game/collision_rules.h), [`collision_box`, `collision_category`](../src/game/collision_box.h), [`city_collision_boxes`](../src/game/city_collision.h) | Authored volumes and categories, model-state selection, expansion and native wrapping intersection arithmetic. |
| Angles and lookup phases | [`angle_format`, angle helpers](../src/maths/angle.h) | Native angle words and sine-table phases; unbiased flight/orientation lookup versus biased camera lookup. |
| Weapon selections | [`caero_weapon`, `skimma_weapon`](../src/game/weapon_selection.h) | One-based Caero selections (including paired stages), zero-based Skimma slots, definition conversion and trigger families. |
| Target references | [`target_reference`](../src/game/target_reference.h) | Native object/ground encoding, no-target sentinel and the distinct air-weapon firing predicate. |
| Player flags | [`player_flag`](../src/game/player_flags.h) | Known protection/death bits, action gates and bit-preserving mutation; other native flags remain intact. |
| Simulation time | [`clock_tick`, `game_duration`, `campaign_clock`](../src/game/time.h) | Wrapping tick/deadline arithmetic is distinct from campaign elapsed time and host wall time. |
| Effects | [`effects`](../src/game/effects.h) | Original stationary-trail capacity, configurable moving-emitter capacity (`--particle-limit`, default 50), typed packed animation and effect recipes. |

The world profile deliberately does not choose the cockpit or infer the palette
from the ship family. The final Skimma mission uses Delphi. Palette selection
also involves the original cockpit/presentation resources and underground
palette; see [cockpit rendering](cockpit_rendering.md).

## Increasing draw distance

Start with `scene_limits`, then follow `render_geometry` through `camera`,
`model_projection`, `near_clip`, `model_renderer` and `city_scene`.

Redux exposes `--draw-distance` (2–182 map cells, default 64) and `--fog-start`
(0 through the draw distance, default 0). The end of the fog ramp follows the draw
distance. Equal start/end distances leave the admitted range clear. Lighting from
beacons is applied after remapping fog distance, so it remains independent.

A world cell contains 256 position units. Placement multiplies horizontal
positions by four and doubles the relative horizontal displacement again before
transformation. The runtime whole coordinate now uses 32 bits and products use
64 bits; cached projections retain 32 whole bits and eight fractional bits.
This removes the original 16-bit displacement and 24-bit projection overflow.
The world repeats every 256 cells; its occupied city map is 128×128. A radius
of 182 covers the maximum nearest-image diagonal, but additional copies can also
fall inside that circle. `visit_world_images` selects every in-range copy from
the current world and its eight neighbours. Explicit image offsets survive
projection instead of being folded back to the nearest copy.

The native scanner remains available for radii up to 15. Larger radii enumerate
each occupied map cell once as a candidate, then place every in-range image and
let model extent culling select the visible geometry. Moving objects and particle
emitters use the same image selection, without duplicating gameplay state. Sorting distances are also widened to 32 bits.
Underground visibility and resource/gameplay word formats are unchanged.

The transform-product shift is independent of coordinate storage width. The
native focal length happens to equal the projection fraction scale (256), so
direct projection divides its fixed-point numerator by whole depth without an
extra multiplication. An assertion makes that dependency explicit. Changing
FOV requires changing projection, including near-plane intersection projection,
not simply changing that constant.

Screen coordinates remain 16-bit, independently of camera coordinates and
sorting distances. Screen-origin wrapping has its own helper. Shade interpolation
still has native word arithmetic: a wider screen does not imply a wider palette
accumulator. Native reference tests compare the unaliased close-range domain;
separate tests cover distant placement, fog and traversal across the world seam.

## Software rendering cost

Large city views made polygon housekeeping dominate the renderer. The initial
Redux implementation cleared maximum-sized face buffers for every polygon and
swapped entire 260-vertex clipping arrays after each viewport plane, including
when a triangle was wholly inside the screen.

The renderer now owns reusable `model_workspace` storage. Each model resets its
vertex-validity flags, while drawing instructions overwrite only the prefixes
they consume. Standalone `draw_model` callers can still use a local workspace.
Flat and Gouraud polygons wholly inside the viewport bypass clipping; clipped
polygons alternate buffer references without copying the unused capacity.
Faces with no vertical pixel span return before clipping. Edge rounding, shade
interpolation, painter order and palette selection remain unchanged.

A fixed Delphi view on 10 October 2026 (cell 64,127; camera altitude 1500;
heading/pitch/roll zero; 320×240 viewport) measured approximately 30 → 5 ms at
radius 64 and 109 → 15 ms at radius 182 in the GCC 16 Release build. The latter
drew 4,175 models. These are local sky/city render timings, not whole-game FPS;
both distances retained exactly the same indexed-frame hashes. Original model,
clipping and city-frame reference tests also cover the optimised paths.

## Changing internal resolution

`display_layout` describes the 320×240 output; `source_sheet_layout` describes
320×200 source sheets. Neither should be derived from the other. Blits and scene
rasterisers borrow surfaces with explicit dimensions and row strides. They do not
require the 320×240 owning framebuffer, and padding is not drawn into. Original
presentation layout, sprite selection and cockpit artwork still use native asset
coordinates; making a target larger does not scale that artwork.

A higher-resolution fork needs an explicit policy for placing/scaling original
artwork, fonts, buttons and masks, and for mapping input back to that artwork.
Keep those choices separate from polygon clipping bounds, projection centres,
FOV and host-window scaling. A `raster_viewport` supplies clipping bounds, not a
projection centre or a scaling policy. Its zero origin is deliberate; an inset
view can be represented by a surface borrowing the relevant storage. Keep the
native clipping order and endpoint rounding when changing these interfaces.

The faithful game still allocates the same fixed buffers and uses the same
projection equations. Runtime allocation, focal-scale changes and artwork scaling
remain fork features, not hidden switches in these refactors.

See [software polygons](software_polygons.md),
[model rendering](model_rendering.md) and [fonts and text](fonts_and_text.md).

The city renderer owns a reusable `model_workspace`. Only emitted vertices and
populated face prefixes may be read; vertex-validity flags reset for every model.
Polygons wholly inside the viewport bypass clipping, while clipped polygons
alternate between two buffers without copying entire arrays. These optimisations
retain the native edge stepping, clipping order and indexed pixel output, checked
against the original renderer's reference frames.

## Adding craft, weapons or actors

`object_catalogue` records the shared layout used by both definitions and
special-model tables. Player definitions follow the five scenario
configurations; that is not a universal craft registry. Skimma weapon records
keep definition slots and both ammunition capacities together instead of in
parallel arrays.

A new craft requires corresponding state, flight/update behaviour, input,
weapons, cockpit and scenario setup. A new weapon requires its definition/model,
firing and target rules, damage behaviour and presentation. A new actor callback
must be handled by update dispatch and scenario decoding. Avoid adding a slot
and assuming the count alone supplies those behaviours. Existing switches make
those decisions visible without a speculative plugin architecture.

Projectile pool sizes are not independent of reference identities. The original
player and hostile pools occupy adjacent token ranges immediately before the
actor range. Enlarging either requires assigning non-overlapping identities and
reviewing token encoding/decoding and target repair. These tokens are not host
pointers; their numeric values also distinguish airborne from ground targets.

## Adding buildings or changing a world

Building type numbers belong to their geometry bank. The same number need not
mean the same object in Delphi and Halon. Keep special-case building rules
qualified by their world instead of inventing a universal building enum.

Geometry supplies collision volumes, view-dependent model bytecode, damage
variants and bounds. Collision categories describe impact handling independently
of target permission. Authored boxes may wrap in native coordinates; replacing
the collision algorithm with a conventional AABB test would change behaviour.
See [city collision](city_collision.md) and [world primitives](world_primitives.md).

A different map size affects more than allocation: cell addressing, coordinate
wrapping, beacon lattices, radar, mission placements, tunnel topology and the
original save layout all carry native assumptions. A world profile collects
resource selection and broad rules, while each subsystem retains responsibility
for its own algorithm. A larger or differently shaped map needs a format and
save-compatibility decision as well as a new size.

## Refactoring discipline

Keep rounding, truncation, signed interpretation, evaluation order and random
number consumption intact. Name an unexplained field only when evidence supports
its meaning; a precise native representation is preferable to a misleading
abstraction. Use the existing native reference fixtures for behaviour changes,
not new expected values derived from a rewritten implementation.

## Packed references and boundary decoding

`city_cell_index(column, row)` handles row-major storage only. It deliberately
neither clips nor wraps its arguments. The original callers decide whether a
coordinate is valid, whether it wraps, and whether failure should throw.
`packed_cell_reference` describes the separate native target/tunnel encoding:
the row is the high byte and decoding the column masks to seven bits. Paths
that instead inspect the entire column byte still do so. Hangar return-site
addresses use yet another convention (twice the column) and are not implicitly
converted to ordinary packed cells.

`target_reference` is a small view of the native word. The no-target sentinel
FFFF has the object bit set. Air-weapon admission uses INC followed by a sign
check: it rejects FFFF but accepts 7FFF. This is intentionally different from
classifying a word as an object reference. The named predicates preserve both
operations; callers must not substitute one for the other.

Raw selection bytes and target words remain at native storage/reference-fixture
boundaries. Firing decisions decode selections to the weapon enum and convert
back explicitly when returning a next selection. World identifiers are typed
through actor creation and ambient sound selection; test fixtures decode their
recorded numeric world at the call boundary without changing reference values.

Angles similarly have more than one representation. A native angle word spans
65536 units per turn; the sine table has 1024 phases. `angle_phase` truncates,
whereas `view_angle_phase` adds 15 and wraps the word before truncating. Neither
is a general floating-point angle conversion. The independently encoded
2048-step direction table retains its own arithmetic.

## Software rendering optimisation

The sky renderer fills constant-colour spans between the original projected band
boundaries. Model projection stores packed fixed-point contributions when a
bytecode instruction updates an axis, avoiding repeated reconstruction for every
emitted vertex. Polygon edge traversal wraps indices with endpoint checks rather
than division. These paths retain native rounding, palette indices and draw order.

Optimised builds enable first-party link-time optimisation when CMake confirms
compiler support. Debug builds retain ordinary separate compilation; configure
with `-DDARKER_IPO=OFF` to disable link-time optimisation for comparison. No
fast-maths options or host-specific instruction-set requirements are introduced.
