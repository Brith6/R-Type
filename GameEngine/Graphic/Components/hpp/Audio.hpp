/*
** EPITECH PROJECT, 2025
** R-Type Graphics
** File description:
** Audio Component
*/

#ifndef AUDIO_HPP_
#define AUDIO_HPP_

#include <string>

namespace component {
    enum class AudioType {
        SOUND,
        MUSIC
    };
    
    struct Audio {
        std::string audioPath;
        AudioType type;
        float volume;
        bool loop;
        bool playing;
        bool autoPlay;
        float pitch;
        bool spatialAudio;
        float minDistance;
        float attenuation;
    };
}

#endif /* !AUDIO_HPP_ */