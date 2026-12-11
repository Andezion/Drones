#include "logic/audio.h"

#include "drone/drone.h"
#include "logic/acoustics.h"
#include "map/hall.h"
#include "map/machine.h"

#include "raymath.h"

#include <cmath>

namespace {

std::string find_sound_dir() {
    for (const char *start : { GetWorkingDirectory(), GetApplicationDirectory() }) {
        std::string dir = start;
        for (int up = 0; up < 6 && !dir.empty(); ++up) {
            const std::string candidate = dir + "/sound";
            if (FileExists((candidate + "/drone.mp3").c_str())) {
                return candidate;
            }
            const std::string parent = GetPrevDirectoryPath(dir.c_str());
            if (parent == dir) {
                break;
            }
            dir = parent;
        }
    }
    return {};
}

}

std::string Audio::path(const char *file) const {
    return dir_ + "/" + file;
}

void Audio::init() {
    InitAudioDevice();
    if (!IsAudioDeviceReady()) {
        return;
    }
    dir_ = find_sound_dir();
    if (dir_.empty()) {
        TraceLog(LOG_WARNING, "AUDIO: sound/ folder not found, playing without sound");
        return;
    }

    drone_ = LoadMusicStream(path("drone.mp3").c_str());
    drone_.looping = true;
    PlayMusicStream(drone_);
    SetMusicVolume(drone_, 0.0f);

    ok_ = LoadSound(path("ok.mp3").c_str());

    for (const char *f : { "good_machinery1.mp3", "good_machinery2.mp3", "good_machinery3.mp3", "machinery1.mp3" }) {
        if (FileExists(path(f).c_str())) {
            machine_files_.push_back(path(f));
        }
    }
    ready_ = true;
}

void Audio::clear_machines() {
    for (Emitter &e : emitters_) {
        UnloadMusicStream(e.music);
    }
    emitters_.clear();
}

void Audio::set_machines(const std::vector<Machine> &machines) {
    clear_machines();
    if (!ready_ || machine_files_.empty()) {
        return;
    }
    for (size_t i = 0; i < machines.size(); ++i) {
        const int pick = GetRandomValue(0, static_cast<int>(machine_files_.size()) - 1);
        Music m = LoadMusicStream(machine_files_[pick].c_str());
        if (!IsMusicValid(m)) {
            TraceLog(LOG_WARNING, "AUDIO: machine %s - failed to load %s", machines[i].def().id, machine_files_[pick].c_str());
            continue;
        }
        TraceLog(LOG_INFO, "AUDIO: machine %s -> %s", machines[i].def().id, GetFileName(machine_files_[pick].c_str()));
        m.looping = true;
        PlayMusicStream(m);
        SetMusicVolume(m, 0.0f);
        const float len = GetMusicTimeLength(m);
        if (len > 1.0f) {
            SeekMusicStream(m, len * GetRandomValue(0, 999) / 1000.0f);
        }
        emitters_.push_back({ i, m });
    }
}

void Audio::update(const Drone &drone, const std::vector<Machine> &machines, const Hall &hall, bool playing) {
    if (!ready_) {
        return;
    }

    const float k = Clamp(drone.current_speed() / drone.max_speed, 0.0f, 1.0f);
    const float drone_vol = playing ? Lerp(drone_min_volume, drone_max_volume, k) : 0.0f;
    SetMusicVolume(drone_, drone_vol * master);
    SetMusicPitch(drone_, 0.85f + 0.3f * k);
    UpdateMusicStream(drone_);

    const Vector3 ear = drone.position();
    for (Emitter &e : emitters_) {
        float vol = 0.0f;
        if (playing && e.machine < machines.size()) {
            const Machine &m = machines[e.machine];
            const Vector3 src = m.emitter();
            const float d = Vector3Distance(ear, src) * acoustics::GAME_TO_ACOUSTIC_DISTANCE;
            const bool blocked = acoustics::segment_blocked(hall, ear, src);
            const float heard_db = m.def().level_1m - acoustics::propagation_loss_db(d, m.dominant_hz(), blocked);
            vol = Clamp(powf(10.0f, (heard_db - LOUDEST_MACHINE_DB) / 20.0f), 0.0f, 1.0f) * machine_volume;
        }
        SetMusicVolume(e.music, vol * master);
        UpdateMusicStream(e.music);
    }
}

void Audio::checkpoint() {
    if (ready_) {
        SetSoundVolume(ok_, master);
        PlaySound(ok_);
    }
}

void Audio::unload() {
    clear_machines();
    if (ready_) {
        UnloadMusicStream(drone_);
        UnloadSound(ok_);
        ready_ = false;
    }
    if (IsAudioDeviceReady()) {
        CloseAudioDevice();
    }
}
