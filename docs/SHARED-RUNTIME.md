# Sharing Amber8 with games · Phase 6.8.2

**RC1 can ship with the existing C++17 API.** A host can compile a game alongside its application today. Independently upgraded binaries would need a separate interface. No runtime or RNET change is part of this review.

The [shared runtime investigation](ROADMAP.md#shared-runtime-investigation) will compare this hosted approach with a shared library and a standalone control. The interface below remains a proposal.

## What works today

In [the native showroom](../examples/showroom/native/main.cpp), key 8 requests Sound Rescue. The outer loop suspends its scan and calls [rescue::run](../examples/rescue/host.cpp) with the existing display, input wait service, frame budget, refresh limit and upload policy. The game owns its frames, handles events, uploads pixels and manages scores. A quit result ends the host. A return result restores the showroom title and first page, invalidates the screen and presents it again.

This works because both sides build together. The game currently depends on SDL and controls the event loop. Passing these objects across independently built binaries would couple their compiler, library, layout and lifetime assumptions.

## Proposed boundary after RC1

1. A host such as RNET pauses navigation, saves focus and negotiates a C entry point with an ABI major, table byte size and capability bits. Reject incompatible majors or missing required functions before allocating a session. Append optional fields and check sizes before reading them. Keep this version independent of the Amber8 source version.
2. The host owns the display, canvas, clock, storage and event pump. Give the game an opaque session and drawing callbacks using fixed-width values, explicit lengths and status codes. Translate input to plain records, pass time explicitly and let the host present dirty regions. A standalone build can supply these services locally.
3. Keep gameplay state and original sprite bytes game-owned. Validate format, bounds and lengths on registration. Copy retained assets into host storage, return session-scoped handles and borrow transient buffers only for a call. Never exchange C++ objects, exceptions or allocator ownership.
4. On return, failure or quit, stop callbacks, drain outstanding work, destroy game state with its own destructor and release handles before unloading. Restore focus and repaint on return. Propagate a host quit. Test older games on newer hosts, newer games with missing services, failed initialization and repeated launch/exit.

Freeze calling convention, layout, ownership, threading, error handling and teardown rules before promising a binary interface. Keep C++ types private to each build and retain explicit sprite format versions. This leaves the optional interface open for later design without changing the portable header-only contract.
