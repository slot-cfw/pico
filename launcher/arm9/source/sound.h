#pragma once

#include "library.h"
#include "store.h"

void sound_init(void);
int sound_play(system_id_t system, bool insert, volume_t volume);
