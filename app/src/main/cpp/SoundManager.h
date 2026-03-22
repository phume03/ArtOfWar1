#ifndef ART_OF_WAR_SOUND_MANAGER_H
#define ART_OF_WAR_SOUND_MANAGER_H

#include "AndroidOut.h"
#include <string>

class SoundManager {
public:
    static SoundManager& getInstance() {
        static SoundManager instance;
        return instance;
    }

    void playLaser() {
        // Stub for laser sound implementation (e.g., using Oboe or OpenSL ES)
        aout << "SFX: Laser Fired!" << std::endl;
    }

    void playExplosion() {
        // Stub for explosion sound implementation
        aout << "SFX: Boom! Unit/Building Destroyed" << std::endl;
    }

    void playConstruction() {
        aout << "SFX: Construction Started" << std::endl;
    }

    void playVictory() {
        aout << "SFX: Victory Theme" << std::endl;
    }

private:
    SoundManager() = default;
};

#endif // ART_OF_WAR_SOUND_MANAGER_H
