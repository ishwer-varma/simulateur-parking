#include "audio_manager.h"
#include "raylib.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define MAX_SAMPLES 512
#define MAX_SAMPLES_PER_UPDATE 4096

// Structure pour mémoriser l'état d'un son en cours de lecture
typedef struct {
    bool active;        // Est-ce que ce son est en train d'être joué ?
    EffectType type;    // Le type de son (Crash, Klaxon, etc.)
    float timer;        // Depuis combien de temps le son joue
    float duration;     // Durée totale du son
    float frequency;    // Fréquence (Note) du son
} ActiveSound;

#define MAX_ACTIVE_SOUNDS 16
static ActiveSound sounds[MAX_ACTIVE_SOUNDS]; // Tableau pour gérer plusieurs sons en même temps
static AudioStream stream;                    // Flux audio Raylib
static float *data;                           // Mémoire temporaire pour le mixage

// Engine Sound State
static float engineVolume = 0.0f;
static float checkEngineTimer = 0.0f;

void InitAudioSystem() {
    InitAudioDevice();      // Initialise le périphérique audio
    SetMasterVolume(0.5f);  // Volume à 50%
    
    // Initialise tous les slots de son comme inactifs
    for(int i=0; i<MAX_ACTIVE_SOUNDS; i++) sounds[i].active = false;
    
    // Crée un flux audio standard : 48000 Hz, 16 bits, Mono (Standard macOS)
    SetAudioStreamBufferSizeDefault(4096);
    stream = LoadAudioStream(48000, 16, 1);
    PlayAudioStream(stream);
    
    // Alloue de la mémoire pour stocker les échantillons de son
    data = (float*)malloc(sizeof(float) * MAX_SAMPLES_PER_UPDATE);
    
    // Verify device readiness (optional, useful for debug)
    if (IsAudioDeviceReady()) {
        TraceLog(LOG_INFO, "AUDIO: Device initialized successfully.");
        PlaySoundEffect(SFX_MONEY); // Jingle de démarrage pour confirmer que le son marche
    } else {
        TraceLog(LOG_ERROR, "AUDIO: Failed to initialize audio device!");
    }
}

void CloseAudioSystem() {
    free(data);                 // Libère la mémoire
    UnloadAudioStream(stream);  // Ferme le flux
    CloseAudioDevice();         // Ferme le périphérique audio
}

void PlaySoundEffect(EffectType type) {
    // Cherche un slot libre pour jouer le nouveau son
    for(int i=0; i<MAX_ACTIVE_SOUNDS; i++) {
        if (!sounds[i].active) {
            sounds[i].active = true;
            sounds[i].type = type;
            sounds[i].timer = 0;
            
            // Configure le son selon son type
            switch(type) {
                case SFX_CRASH: 
                    sounds[i].duration = 0.5f;       // Dure 0.5 seconde
                    sounds[i].frequency = 100.0f; 
                    break;
                case SFX_HONK: 
                    sounds[i].duration = 0.3f;       // Dure 0.3 seconde
                    sounds[i].frequency = 400.0f + (rand()%100); // Note aléatoire pour varier les klaxons
                    break;
                case SFX_BARRIER: 
                    sounds[i].duration = 0.5f; 
                    sounds[i].frequency = 200.0f;
                    break;
                case SFX_MONEY:
                    sounds[i].duration = 0.4f;
                    sounds[i].frequency = 1200.0f;   // Son aigu
                    break;
            }
            break; // Son lancé, on arrête de chercher un slot
        }
    }
}

void SetEngineVolume(float volume) {
    if (volume < 0.0f) volume = 0.0f;
    if (volume > 1.0f) volume = 1.0f;
    engineVolume = volume;
}

// Génère UN SEUL point de son (échantillon) à un instant T
float GenerateSample(ActiveSound* s, float dt) {
    float sample = 0.0f;
    s->timer += dt;
    
    // Si le son est fini, on le désactive
    if (s->timer > s->duration) {
        s->active = false;
        return 0.0f;
    }
    
    float t = s->timer;
    
    switch(s->type) {
        case SFX_CRASH:
            // Bruit blanc (aléatoire) qui diminue avec le temps (Comme une explosion)
            sample = ((float)rand()/(float)RAND_MAX * 2.0f - 1.0f) * (1.0f - t/s->duration);
            break;
            
        case SFX_HONK:
            // Onde en dents de scie (Son agressif typique des klaxons)
            sample = (fmodf(t * s->frequency, 1.0f) * 2.0f - 1.0f) * 0.3f;
            break;
            
        case SFX_BARRIER:
            // Onde sinusoïdale dont la fréquence baisse (Bruit de moteur électrique)
            sample = sinf(2.0f * PI * t * (s->frequency - t*100.0f)) * 0.2f;
            break;
            
        case SFX_MONEY:
             // Deux bips sinusoïdaux (Ding-Ding !)
             if (t < 0.2f) sample = sinf(2.0f * PI * t * s->frequency) * 0.3f;
             else sample = sinf(2.0f * PI * t * (s->frequency * 1.5f)) * 0.3f * (1.0f - (t-0.2f)/0.2f);
             break;
    }
    
    return sample;
}

void UpdateAudioSystem() {
    // Si Raylib a besoin de nouvelles données audio
    if (IsAudioStreamProcessed(stream)) {
        int samplesNeeded = 4096; // On remplit un "paquet" de 4096 échantillons
        float dt = 1.0f / 48000.0f; // Temps qui s'écoule entre chaque échantillon (48kHz)
        
        // On nettoie le tampon (silence)
        memset(data, 0, sizeof(float) * samplesNeeded);
        
        // On mélange tous les sons actifs
        for (int i=0; i<samplesNeeded; i++) {
            for (int s=0; s<MAX_ACTIVE_SOUNDS; s++) {
                if (sounds[s].active) {
                    data[i] += GenerateSample(&sounds[s], dt);
                }
            }
            
            // Add continuous engine hum if active
            if (engineVolume > 0.01f) {
                // Low frequency rumble (smooth sine wave)
                // Using a static timer for phase would be better, but we can approximate with i for short bursts
                // Actually, we need continuous phase to avoid clicking. 
                // Let's use a simple per-frame phase increment since this runs in a dense loop.
                static float enginePhase = 0.0f;
                enginePhase += dt * 60.0f; // 60Hz (Deeper, softer)
                if (enginePhase > 1.0f) enginePhase -= 1.0f;
                
                float engineSample = sinf(2.0f*PI*enginePhase); // Pure sine wave (no sawtooth mix)
                data[i] += engineSample * engineVolume * 0.2f; // 20% intensity (softer volume)
            }
            // Limiteur : on s'assure que le volume ne dépasse pas le maximum (distorsion)
            if (data[i] > 1.0f) data[i] = 1.0f;
            if (data[i] < -1.0f) data[i] = -1.0f;
        }
        
        // Conversion : Raylib veut des entiers courts (short), nous avons des flottants (float)
        short *pcmData = (short*)malloc(sizeof(short) * samplesNeeded);
        for(int i=0; i<samplesNeeded; i++) {
            pcmData[i] = (short)(data[i] * 32000.0f); // Conversion Float -> Short
        }
        
        // On envoie les données à la carte son
        UpdateAudioStream(stream, pcmData, samplesNeeded);
        free(pcmData);
    }
}
