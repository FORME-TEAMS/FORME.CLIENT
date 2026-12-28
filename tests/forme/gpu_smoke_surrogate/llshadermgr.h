/** Test-only enum surrogate: pinned LLShaderMgr reserved uniform indices, not GL texture units. */
#pragma once
class LLShaderMgr {public:enum {DIFFUSE_MAP=56,SPECULAR_MAP=58,EMISSIVE_MAP=62,BUMP_MAP=63};};
