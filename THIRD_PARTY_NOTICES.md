# Licensing boundaries

Duck ToolBox's independently written management code remains under the root MIT
license. The Play Integrity engine is a separate program distributed in the same
installation archive and a regular embedded source directory, without a Git submodule.
Its native library is loaded by Zygisk into selected Android
processes; it is not linked into the `duckd` management executable. Management uses
the documented engine CLI and configuration formats.

All code derived from Play Integrity Fork, including translated or adapted code,
is kept in the `components/play-integrity` source component under GPLv3,
except dependencies with their own notices. See its LICENSE, NOTICE and UPSTREAM.json.
The root MIT license does not replace those terms.

Binary distributions include engine licenses, dependency notices, build metadata
and source revision identifiers. The Play Integrity source link
points to the exact build commit in this repository. Build scripts and lockfiles
record the dependency versions used by that commit.

The Zygisk library statically links the Play Integrity engine and the shared
callback dispatcher. This combined library is distributed under
GPL-3.0-only; original dependency licenses and copyright notices still apply.
The `duckd` executable communicates with the separate management process and does
not link the GPL engine. The root MIT license does not replace component terms.
