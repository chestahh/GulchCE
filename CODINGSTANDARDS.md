# GulchCE coding standards

Read [AGENTS.md](AGENTS.md) first. Apply these standards to the work at
hand. Leave unrelated code alone.

## Scope and implementation boundaries

Use [the ownership rules](AGENTS.md#engine-preservation-and-module-ownership)
to decide where a change belongs. Trace the input through the code and
check the actual data, bounds, lifetime and host or client responsibilities.
Use this table to find the MCC code and check its callers. Keep the table
current when responsibilities change.

| Boundary | Existing MCC-owned modules in `port/linux/game/` |
| --- | --- |
| Map selection, loading, packages and resources | `mcc_main`, `mcc_maps`, `mcc_cache`, `mcc_loading`, `mcc_errors`, `mcc_precache`, `mcc_validation.inl`, `mcc_identity`, `mcc_cache_format`, `mcc_package`, `mcc_resources`, `mcc_tags`, `mcc_tag_validate` |
| Script interpretation, parameters and object names | `mcc_scripts`, `mcc_syntax`, `mcc_script_parameters`, `mcc_script_runtime.inl`, `mcc_script_threads.inl`, `mcc_object_names`, `mcc_game_speed` |
| Checkpoints and campaign state | `mcc_checkpoint`, `mcc_campaign`, `mcc_script_effects`, `mcc_progress` |
| Local package layouts, explicit campaigns and progression | `mcc_maps`, `mcc_main`, with `port/linux/src/mcc_local_package.c` and `mcc_manifest.c`; Android imports in `MccPackageImporter` and `MccImportActivity` |
| Weapon-authored camera selection | `mcc_camera` |
| Camera-relative player projectile rays | `mcc_projectiles` |
| Networking and named-object synchronization | `mcc_server` (dedicated rotation/header validation and catalog), `mcc_network`, `mcc_object_names_network`, `mcc_admission`, `mcc_admission_game`, `mcc_load_network`, `mcc_load_network_game`, `mcc_workshop`, `mcc_share`, `mcc_share_package`, `mcc_share_session`, `mcc_share_stage`, `mcc_share_storage`, `mcc_share_list`, `mcc_share_rules`; metadata planning/validation in `port/linux/src/mcc_share_metadata.c`, native contained publication in `posix_mcc_share.c` |
| Player inventory, objects, movement penalties, damage impulses, seats and recordings | `mcc_player`, `mcc_first_person.inl`, `mcc_grenades`, `mcc_objects`, `mcc_movement`, `mcc_damage`, `mcc_seats`, `mcc_recordings` |
| Rendering, HUD and audio conversion | `mcc_geometry`, `mcc_bitmaps`, `mcc_texture_cache`, `mcc_environment_shader` (with `port/linux/src/mcc_environment_shader_gl.c`), `mcc_chicago.inl`, `mcc_hud`, `mcc_hud_draw`, `mcc_sprites`, `mcc_particles`, `mcc_audio`, `mcc_vorbis` |
| Menus and pause UI | `mcc_ui`, `mcc_ui_teams`, `mcc_pause`, `mcc_pause_runtime`, `mcc_menu_preview`, `mcc_menu_text`, `mcc_xbox_menu.inl` |

## Evidence and unsupported data

- Record the public format reference, inspected map structure or observed
  behavior supporting a compatibility decision. Put durable evidence in
  the relevant MCC documentation or a concise comment where necessary.
  Do not present an inferred layout or behavior as confirmed.
- Independently implement compatibility logic. Do not copy proprietary
  MCC source or prohibited SDK material. Preserve the licensing,
  attribution and provenance requirements for permitted dependencies in
  `AGENTS.md`; vendored code remains unchanged.
- Treat map files and network input as untrusted. Validate lengths,
  arithmetic, indices and ownership before reading or allocating.
- Refuse unsupported or unsafe data with an actionable diagnostic. Include
  the map, tag or script context and the reason where available. Do not
  silently discard scripts, substitute resources or change gameplay merely
  to make a map load. An intentional compatibility fallback needs a defined
  rationale, evidence, diagnostics and verification within authorized scope.

## Investigating systemic fixes

Apply AGENTS.md's systemic-fix policy to behavior changes. Scale the
investigation to the defect; keep durable findings in the relevant existing
guide, test or concise code comment.

### Establish the behavior

- Describe the observed failure and expected result. Identify the reference:
  the existing engine contract, documented format semantics or observed
  behavior of a specified reference implementation and configuration.
  Distinguish stock behavior from fixes introduced by extensions.
- Trace the relevant input through loading, conversion and runtime use.
  Inspect authored values, flags, units, ownership and lifetime. Check for
  omitted interpretation, repeated conversion and interactions with existing
  exceptions before adding another correction.
- Separate independent causes even when one map exposes them together.
  For example, HUD glyph size, digit advance and meter channel ordering
  require their own evidence; a correct screenshot does not establish that
  all three follow the same rule.
- State why the proposed selector identifies the affected class of inputs.
  Map format alone may not identify an author's historical workaround.
  Texture resolution alone does not establish intended display size.
  If evidence is insufficient, report the uncertainty rather than treating
  a plausible heuristic as established semantics.

### Verify the general rule

- Prefer a minimal synthetic reproduction exercising the real implementation.
  For a defect, demonstrate failure before the fix where feasible. Retain
  the reported map as a runtime regression case when available.
- Check identity independence: equivalent relevant content must receive the
  same correction under unrelated map names and checksums. Change only
  identity fields that are not themselves part of the required semantics,
  keeping fixtures valid.
- Include counterexamples that must remain unchanged, boundary and malformed
  inputs where relevant, and interactions with existing conversion rules.
  Verify observable results rather than only selected flags or table entries.
- For a retained exception, test both the intended match and near misses.
  Tests proving that an exception activates do not establish that its
  behavior is correct or that a general replacement is impossible.
- Verify relevant load, failed-load, unload and map-family transitions.
  Renderer changes require actual visual checks alongside automated coverage.
  The platform, networking and regression requirements in AGENTS.md still apply.

### Make remaining exceptions explainable

- Keep exception selection and rationale discoverable in the owning module.
  Expose the selected behavior and reason through appropriate load or debug
  diagnostics without logging repeatedly in draw or simulation loops.
- Record unresolved root-cause work in an existing project document or issue,
  including the evidence needed to resolve it. Do not describe an exception
  as temporary without recording what remains to be established.
- When replacing an exception, remove obsolete selection logic and update
  its tests and documentation in the same change. Preserve behavioral
  coverage, attribution and useful evidence.

## Readability

### Original engine vocabulary

- Keep original names for functions, macros, constants, types, fields and
  variables. Use the same engine term for the same thing at every call site.
  Rename only to correct a misleading name, resolve a real conflict or
  reflect a necessary change in meaning. Explain any non-obvious rename.
- Keep compile-time constants intact. For example, if MCC needs more
  storage, manage it in the MCC module. Leave `MAXIMUM_SQUADS_PER_MAP`
  and `MAXIMUM_PLATOONS_PER_MAP` in place for the original engine.

### References and source provenance

When a name, type or behaviour is uncertain, check nearby callers and
consult the relevant references.

- Use matching program database (PDB) symbols to check original names and
  types where the build records them.
- Publicly available human-authored source code can show how a subsystem
  groups state and how callers use it.
- Publicly available human-authored documentation, such as a format
  specification, can explain what a field represents and which units it uses.

Identify the build, source revision or document section you relied on.
State what remains uncertain. Follow the project's licensing, source
provenance and Xbox SDK rules in `AGENTS.md`.

### Plain language and simple code

- Write names, comments and diagnostics in the words a programmer working
  on this subsystem would use. Say what the function does or the value
  holds. Distinguish an index from a count and ticks from seconds.
- Prefer `player_ui_end_editing_profile()` to inventing a wrapper called
  `invalidate_profile_editing_session()`. Avoid vague labels like
  `context`, `payload` or `manager` when the engine already has a precise
  name. Keep technical terms that carry a specific meaning.
- Keep decisions close to the state they change. Prefer direct conditions,
  early returns and short call paths. Extract a helper for a meaningful
  operation. Avoid chains of wrappers, deep nesting and abstractions for
  hypothetical future uses.
- Keep related fields with the same lifetime together. Use the narrowest
  scope that works. Make it clear who sets, reads and clears shared state.
- Explain constraints in ordinary English. For example, “Saving the
  profile ends the edit.” Skip filler and invented jargon. If a simple
  operation needs a long explanation, simplify the code first.

## Code and comments

- Match the surrounding naming, layout and comment density. Follow the
  C89, ABI and deterministic-maths requirements in `AGENTS.md`.
- Comments should explain hidden constraints, invariants, workarounds or
  important API contracts. Avoid narrating obvious statements, repeating
  agent instructions or recording a chronological account of edits.
- Keep enough explanation to prevent a future change from reintroducing a
  bug. Comment length follows the reasoning; remove padding, not evidence.
- For new project C comments, use ordinary `/* ... */` comments and the
  surrounding plain style, without Doxygen tags or decorative doc blocks.
  Follow the local header and `/* ---------- name */` section conventions
  when applicable. Other languages retain their own conventions.
- Follow the [source rules](AGENTS.md#the-games-sources). Keep existing
  Xbox and Custom Edition formatting. Leave generated files and vendored
  dependencies alone when making style changes.

## Working and review method

- Resolve routine implementation choices within the user's authorized
  scope. Ask about missing requirements or consequential tradeoffs that
  cannot be resolved from the instructions and evidence; explain why the
  answer matters. Do not repeatedly request approval already given.
- For reproducible bugs and new logic, prefer a regression test that fails
  before the fix and exercises the real implementation. Documentation-only
  edits, investigations and upstream merges do not require artificial
  failing tests. Scale verification to the change without waiving required
  platform or networking checks.
- Use relevant available skills through the tools the environment actually
  provides, reading their instructions when applying them. Do not require
  Superpowers, a particular skill tool or a plugin installation by default.
- Mutation tests can establish that a regression test catches the intended
  fault. Use them selectively in isolated temporary copies; never leave
  intentional faults in a shared working tree or run them concurrently with
  another person's build or review of that checkout.
- Communicate concise findings, decisions and remaining uncertainty. Use
  lists where helpful, without imposing a checklist on every response.

## Design, maintainability and final implementation review

### During implementation

Check the design against existing interfaces, state ownership, failure
handling and platform constraints as each part takes shape. Test each
part before building on it. Record decisions and unresolved issues in
proportion to the change. Follow the [final review](AGENTS.md#final-review)
for the complete assignment.

### Final pass

- Read the combined diff from its callers, including declarations, settings,
  build changes, tests and docs. Keep unrelated renames and formatting out.
- Remove dead code, redundant checks, conversions, aliases, temporary
  variables, wrappers and unused includes. Reuse existing functions and
  constants where their meaning matches. Remove temporary instrumentation,
  abandoned approaches and stale comments.
- Check for repeated work, allocations and retained resources, especially
  in rendering, simulation and networking. Justify changes with concrete
  evidence and measure any claimed speedup. Preserve deterministic results.
- Check all supported configurations before dropping a stub or dependency.
  Keep bounds checks, diagnostics, compatibility paths, source credits and
  evidence. Keep separate implementations where isolation requires them.
- Share test setup and duplicate controls where practical. Keep distinct
  failure, boundary, lifecycle, platform and map cases. Never weaken a test
  to make it pass.
- Simplify only within scope. A smaller diff is useful when it is still
  correct and easy to read. A sound implementation needs no cosmetic rewrite.

## Verification and reporting

Check each affected map format, including Xbox and Custom Edition when
changing MCC. Run the platform and networking checks in `AGENTS.md`.

Select checks according to the affected path:

- Feature activation and state: default settings, enabled and disabled
  behavior, supported activation changes, initialization, cleanup and
  relevant map or session transitions.
- Loading/resource work: supported and malformed inputs, failure recovery,
  package isolation, unload/reload and transitions between map families.
- Script/state work: representative execution, supported limits,
  checkpoints, restart and cleanup of feature or MCC state at the relevant
  lifecycle boundaries.
- Network work: host/client agreement, joining, synchronization and relevant
  co-op/multiplayer paths, plus the required transport checks and protocol
  version review.
- Renderer/UI work: real visual output at relevant resolutions and layouts,
  alongside automated checks where they provide meaningful coverage.
- Existing behavior fixes: evidence of the defect, verification of the
  intended correction and checks of related behavior that must remain
  unchanged. Prefer a regression test exercising the real implementation.
- Upstream conflict resolution: identify the behavior affected by each
  resolution and verify the resulting upstream and fork integration.

These are risk-based examples, not a demand to replay every map for every
edit. Record the tested revision, build configuration, relevant feature
settings, maps, modes and outcomes. Clearly distinguish conversion success,
entry into gameplay, tested transitions and full campaign completion.
Report skipped checks, failures, unavailable tools and CI results
accurately. Compilation alone does not establish runtime compatibility,
and passing tests do not prove the absence of regressions.

Briefly report the review scope and outcome, improvements made or why none
were necessary, and unresolved limitations. Distinguish self-review from
independent review; review requirements do not themselves authorize
delegation or additional agents.

## Git, upstream contributions and code reduction

- Follow the branch, commit, PR-description and merge conventions in
  `AGENTS.md`. Keep commit messages concise but include the reason for the
  change and what was checked.
- For contributions to OpenCE, prepare focused branches against current
  upstream `testing`, excluding unrelated fork changes and unnecessary upstream
  merge commits. Rebasing an existing published branch requires appropriate
  authorization; do not silently rewrite shared history. Revalidate affected
  builds after resolving conflicts or changing the base.
- Merging OpenCE updates into GulchCE is a different operation: preserve
  upstream history with a merge and review conflicts against MCC support.
  PRs themselves retain the merge-commit convention in `AGENTS.md`.
- Keep tests and documentation maintained locally even when intentionally
  excluded from an upstream contribution. Do not delete them merely to
  reduce the contribution's size. The current upstream contribution target
  is at most 2,000 changed lines per PR, ideally under 1,000, unless the
  maintainers agree otherwise. Keep each phase reviewable and verifiable
  on its own; the size target never overrides correctness or isolation.
