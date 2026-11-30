# HCBF FSMP integration

This fork adds one narrow, versioned extension point to FSMP for the
HairCollisionBodyFollow (HCBF) SKSE plugin. It does not expose FSMP's private
`Vertex` layout or `SkinnedMeshBody` object to third-party code.

## What changed relative to upstream

Plugin API `INTERFACE_VERSION` goes from 2.0.0 to 2.1.0. A plugin may register an
`IPreSkinningListener` and receive a `PreSkinningEvent` just before FSMP applies
bone transforms in `SkinnedMeshBody::internalUpdate()`.

The event provides:

- `bodyId`: unique identity of this body instance; a rebuilt body receives a new ID.
- `ownerFormId`: skeleton-owner FormID captured at body construction; zero if UserData is unavailable.
- `bodyName`: FSMP body name.
- `vertexCount`: current compacted FSMP skin-vertex count.
- `usesBoundingSphere`: current update mode.
- `getSkinPosition` / `setSkinPosition`: bounded access to skin-space positions.
- `context`: opaque callback context, valid only until the event returns.

Source changes are limited to:

- `src/PluginAPI.h`
- `src/PluginInterfaceImpl.h` / `.cpp`
- `src/hdtSkinnedMesh/hdtSkinnedMeshBody.h` / `.cpp`
- skeleton-owner FormID capture in `src/hdtSkyrimSystem.cpp`

Bone-skinning math, Bullet collision behavior, vertex compaction and physics update
scheduling are not modified.

## Threading contract

The callback runs on FSMP's physics/update threads. `BSTEventSource::SendEvent` holds its
spin lock while listeners run, so callbacks sent through this dispatcher are serialized, but
they must stay short and real-time safe.

Do not block, allocate memory, perform file I/O, log synchronously, call game-thread-only
APIs, or register/unregister listeners from inside the callback. Do not retain `context`,
`bodyName` or any other event-owned pointer. Publish precomputed deformation data as an
immutable snapshot and do only bounded reads/writes in the callback. Unregister listeners
during plugin shutdown, outside the callback.

## Compatibility

A plugin must require interface major version 2 and minor version at least 1 before
registering. On older FSMP versions it should log a warning and leave the feature disabled.
No private function hooks, signature scanning or hard-coded addresses are used as a fallback.

## Upstream maintenance

- Upstream: `https://github.com/DaymareOn/hdtSMP64`, tracking branch `dev`.
- Fork base of this branch: `e52ad960048c14e637d14fcbd65314ca017fc3b8`.
- Branch: `hcbf-integration` (kept rebased on, or merged with, upstream `dev`).

When upstream advances, fetch `dev`, merge or rebase it into `hcbf-integration`, resolve
only the integration points listed above, and verify: the interface version, the dispatch
location (immediately before the skinning loop), the body id / owner metadata, the
threading rules and all target builds. If upstream changes `SkinnedMeshBody::internalUpdate()`
or its threading/scheduling model, re-evaluate the event location instead of mechanically
resolving the conflict.

## Zero cost without listeners

`PreSkinningEvent` is only built and dispatched while at least one listener is registered
(`PluginInterfaceImpl::hasPreSkinningListeners()`, an atomic counter). Without a listener (HCBF not installed)
the skinning path only performs one relaxed-cost atomic load per body update.

## ABI note: unique virtual names

Plugin API virtual functions added after 2.0 must NOT be overloads of `addListener`/`removeListener`.
MSVC groups overloaded virtuals of the same name in the vtable, so a plugin compiled against a header with more
overloads than the running FSMP registers its listener on the wrong dispatcher (observed: a pre-skinning listener
received `PostStepEvent` and crashed). The pre-skinning listener functions are therefore named
`addPreSkinningListener` / `removePreSkinningListener`, and every later addition is appended at the end of the
interface with a unique name.
