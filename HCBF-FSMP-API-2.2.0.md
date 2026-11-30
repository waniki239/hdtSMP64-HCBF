# HCBF Plugin API 2.2.0 — final collision geometry diagnostics (optional)

This branch (`hcbf-diagnostics`) is `hcbf-integration` plus a read-only post-skinning diagnostic
event. It is only needed to export the final FSMP collision geometry from the HCBF plugin when its
diagnostics are enabled; HCBF's normal operation needs only API 2.1 from `hcbf-integration`.
The FSMP product/CMake version stays 3.0.0; only the Plugin API minor version changes from 2.1.0 to 2.2.0.

## Changes

- Added `PostSkinningEvent` and `IPostSkinningListener`.
- Added accessors for final FSMP collision vertex positions and for transforming arbitrary
  skin-space positions through the current vertex bone weights.
- Added active point/triangle primitive metadata, effective radii/margins/penetration and
  primitive AABBs.
- Dispatches after candidate-body skinning and the required triangle companion point-shape updates,
  immediately before BVH/narrowphase collision checks.
- Reports companion point primitives only when FSMP updated that companion shape for the current
  candidate-pair set.
- The dispatch is skipped while no post-skinning listener is registered.
- Exposes no contact points, contact depth, manifold or contact-stage data.

## Runtime and compatibility notes

- The callback is emitted only for bodies in the broadphase-selected candidate-pair list,
  not for every body every frame.
- The callback runs on the physics/update thread and must stay bounded, allocation-free,
  non-blocking, and free of I/O and logging.
- API 2.1 clients keep using the existing API prefix. API 2.2 consumers must check
  major 2 / minor >= 2 before registering the new listener.
- No bone-skinning math, Bullet collision response or physics scheduling is intentionally changed.

## Validation status

Windows/MSVC build and Skyrim in-game validation are required before relying on this branch.
