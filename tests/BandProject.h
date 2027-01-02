// Copyright (C) 2026 Fabio 'Pitch' Serra
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include "../Source/core/Project.h"
// The band as it writes itself, with no producer to hand out the jobs (Settings::producer): what the players can do is checked here, every one of them playing in every section.
// What the producer makes of them, and that a song with one keeps every promise of the program, is checked in RoleTests.cpp.
namespace samples {inline fga::Project band(int genre=(int)fga::Genre::soulful){auto p=fga::newProject(genre);p.settings.producer=false;return p;}}
