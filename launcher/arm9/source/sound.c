#include "sound.h"

#include <nds.h>

#include "ds_eject_bin.h"
#include "ds_insert_bin.h"
#include "eject_bin.h"
#include "insert_bin.h"

#define SOUND_HZ 48000
#define LOUDEST 127

void sound_init(void)
{
    soundEnable();
}

void sound_play(system_id_t system, bool insert)
{
    const void *data = insert ? insert_bin : eject_bin;
    u32 size = insert ? insert_bin_size : eject_bin_size;
    if (system == SYSTEM_NDS)
    {
        data = insert ? ds_insert_bin : ds_eject_bin;
        size = insert ? ds_insert_bin_size : ds_eject_bin_size;
    }
    soundPlaySample(data, SoundFormat_16Bit, size, SOUND_HZ, LOUDEST, 0, false, 0);
    soundPlaySample(data, SoundFormat_16Bit, size, SOUND_HZ, LOUDEST, 127, false, 0);
}
