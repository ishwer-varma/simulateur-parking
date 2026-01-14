#ifndef AUDIO_MANAGER_H
#define AUDIO_MANAGER_H

typedef enum {
    SFX_CRASH,
    SFX_HONK,
    SFX_BARRIER,
    SFX_MONEY
} EffectType;

void InitAudioSystem();
void UpdateAudioSystem();
void CloseAudioSystem();
void PlaySoundEffect(EffectType type);
void SetEngineVolume(float volume);

#endif
