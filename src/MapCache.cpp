// 배틀 맵 준비를 맡는 캐시. GD 서버에서 레벨 데이터를 받고, 필요한 노래/효과음을 내려받으며,
// 재시도, 타임아웃, 오디오 건너뛰기(Ranked) 규칙을 적용해 완료 콜백을 호출한다.
// 내려받은 레벨은 최대 8개까지 메모리에 두고, 배틀용으로만 받은 레벨은 GD Saved 목록에 나타나지 않게 받기 전 상태로
// 되돌려 둔다(없던 맵은 비우고, 플레이한 뒤 지워서 기록만 남아 있던 맵은 그 기록 객체를 다시 둔다).
#include "MapCache.hpp"
#include "BattleLevelData.hpp"
#include "compat/Compat.hpp"
#include "GdRequests.hpp"
#include <Geode/Geode.hpp>
#include <Geode/binding/GameLevelManager.hpp>
#include <Geode/binding/GJGameLevel.hpp>
#include <Geode/binding/GJSearchObject.hpp>
#include <Geode/binding/LevelManagerDelegate.hpp>
#include <Geode/binding/LevelDownloadDelegate.hpp>
#include <Geode/binding/MusicDownloadManager.hpp>
#include <Geode/binding/MusicDownloadDelegate.hpp>
#include <Geode/binding/SongInfoObject.hpp>
#include <Geode/cocos/extensions/network/HttpRequest.h>
#include <algorithm>
#include <charconv>
#include <chrono>
#include <deque>
#include <limits>
#include <map>
#include <set>
#include <utility>
#include <vector>

using namespace geode::prelude;
namespace {
using Clock = std::chrono::steady_clock;
// "1,2,3" 형태의 ID 목록을 파싱해 양수 ID만 result에 넣는다.
void ids(std::set<int>& result, std::string const& source) {
    std::string value(source);
    for (size_t start = 0; start < value.size();) {
        auto end = value.find(',', start);
        if (end == std::string::npos) end = value.size();
        int id = 0;
        auto parsed = std::from_chars(value.data() + start, value.data() + end, id);
        if (parsed.ec == std::errc() && parsed.ptr == value.data() + end && id > 0) result.insert(id);
        start = end + 1;
    }
}
// 레벨이 쓰는 (노래 ID 집합, 효과음 ID 집합).
std::pair<std::set<int>, std::set<int>> assets(GJGameLevel* level) {
    std::pair<std::set<int>, std::set<int>> result;
    if (level->m_songID > 0) result.first.insert(level->m_songID);
    ids(result.first, level->m_songIDs);
    ids(result.second, level->m_sfxIDs);
    return result;
}
using versus::AudioNeed;
// 작업 대기열을 처리하는 싱글턴. 레벨/음악 다운로드 델리게이트를 겸한다.
// 맵 하나씩(current) 순서대로 처리하며 같은 맵의 호출자는 하나의 작업에 합쳐진다.
class Cache final : public CCNode, public LevelDownloadDelegate, public MusicDownloadDelegate {
    // 호출자: 완료 콜백, 오디오 요구 수준, 미리 받기 여부.
    struct Caller {
        versus::Done done;
        AudioNeed need;
        bool prefetch;
    };
    struct Job {
        int id;
        std::vector<Caller> callbacks;
    };
    // Ranked에서 오디오 건너뛰기로 한 기록(맵별 노래/효과음, 전체 무음). 일정 시간 동안만 유효.
    struct Waiver {
        std::map<int, Clock::time_point> songs, sounds;
        std::optional<Clock::time_point> noAudio;
    };
    // 맵별 건너뛰기 기록.
    std::map<int, Waiver> waivers;
    std::string skippedRoom, skippedDraw;
    int64_t skippedLevel = 0;
    // 미리 받기 중 포기한 오디오(맵과 무관하게 현재 작업 동안만 유지).
    std::set<int> droppedSongs, droppedSounds;
    Clock::time_point waitFrom;
    std::deque<Job> queue;
    std::optional<Job> current;
    // 메모리에 보관한 레벨(최대 8개)과 최근 사용 순번(LRU).
    std::map<int, Ref<GJGameLevel>> levels;
    std::map<int, std::pair<std::set<int>, std::set<int>>> dependencies;
    std::map<int, uint64_t> levelUse;
    // Platformer 판정 결과 캐시.
    std::map<int, bool> platformers;
    // 배틀용으로만 받아서 GD Saved 목록에서 곧 뺄 레벨 / Versus가 목록 밖에 둔 맵 / 계속 남길 레벨.
    std::map<int, Ref<GJGameLevel>> unsaveSoon;
    std::set<int> hidden;
    std::set<int> keepSaved;
    // Versus가 받기 전에 GD에 남아 있던 그 맵의 기록. GD는 플레이한 맵을 Saved에서 지워도 진행도가 있으면 레벨 데이터만
    // 비운 객체를 남겨 두고(m_levelNotDownloaded: Saved 목록에는 안 보인다), 그 맵을 다시 받을 때 기록을 새 객체로 옮긴다.
    // 캐시에 둔 레벨은 이 객체의 기록과 맞춰져 있다(받을 때 GD가 합쳤다). 그런 기록이 없던 맵은 항목이 없다.
    std::map<int, Ref<GJGameLevel>> records;
    // 별·오브 대결 동안 Saved에 둔 맵. ours: Versus가 올린 것(대결 뒤에 다시 내린다 - 플레이어가 Saved에 두었던 맵이나
    // LIVE에서 직접 고른 맵은 아니다). replaced: 올리기 전에 그 자리에 있던 기록 객체(없었으면 nullptr).
    // played: 아직 내리지 않은 앞 대결이 있었다(그 대결의 기록이 맵에 있으므로 올리기 전 상태로 되돌리면 안 된다).
    struct Borrow {
        bool ours = false, played = false;
        Ref<GJGameLevel> replaced;
    };
    std::map<int, Borrow> borrowed;
    // 레벨 다운로드를 보내기 전의 GD Saved 상태(레벨 ID별: 늦게 온 응답도 정리한다). listed: Saved 목록에 있었는지,
    // records: 목록에는 없지만 남아 있던 기록 객체.
    struct Prior {
        bool listed = false;
        Ref<GJGameLevel> records;
    };
    std::map<int, Prior> wasSaved;
    uint64_t useCounter = 0;
    // 지금 작업의 레벨 요청(pendingKey는 GD의 다운로드 키, pendingSince는 보낸 시각).
    bool pending = false;
    int pendingID = 0;
    std::string pendingKey;
    Clock::time_point pendingSince;
    // generation은 작업 번호, requestGeneration은 진행 중 레벨 요청이 속한 작업 번호(취소 감지용).
    uint64_t generation = 0, requestGeneration = 0;
    bool watchingMusic = false, askedURL = false;
    // 현재 작업이 필요로 하는 오디오와 이미 요청한 항목들.
    std::set<int> songs, sounds, requestedSongs, requestedSounds, requestedInfo;
    // 항목별 시도 횟수와 다음 재시도 가능 시각.
    std::map<int, unsigned> songAttempts, soundAttempts, infoAttempts;
    std::map<int, Clock::time_point> songRetryAt, soundRetryAt, infoRetryAt;
    unsigned levelAttempts = 0;
    Clock::time_point began, progressed, levelRetryAt, audioBegan;
    std::string failure;
    size_t completedAssets = 0;
    int lastProgress = 0;
    float timer = 0.f;

public:
    // 맵 작업을 취소한다. 대기열에서 빼고 진행 중이면 실패로 마무리한다.
    void cancel(int64_t id) {
        if (skippedLevel == id) skippedLevel = 0;
        std::erase_if(queue, [id](auto const& job) { return job.id == id; });
        if (current && current->id == id) {
            // 1.0.8: 미리 받기만 하던 맵이면 받고 있던 노래 / 효과음도 멈춰 다음 맵의 다운로드와 다투지 않게 한다.
            if (prefetchOnly()) stopQueuedAudio();
            finish(false, "Map selection changed.");
        }
    }
    // 선택 범위는 방/레벨/추첨에 묶고, 장면 전환 중에는 유지한다.
    bool audioSkipped(int64_t id) {
        auto const& room = versus::Service::get().room();
        if (!room || room->id != skippedRoom || room->level.id != skippedLevel ||
            (room->mapDraw ? room->mapDraw->id : std::string()) != skippedDraw)
            skippedLevel = 0;
        return id > 0 && skippedLevel == id;
    }
    bool skipAudio(int64_t id) {
        auto const& room = versus::Service::get().room();
        if (!room || room->level.id != id || id <= 0 || id > std::numeric_limits<int>::max()) return false;
        if ((!current || current->id != id) &&
            std::none_of(queue.begin(), queue.end(), [id](auto const& job) { return job.id == id; }))
            return false;
        skippedRoom = room->id;
        skippedDraw = room->mapDraw ? room->mapDraw->id : std::string();
        skippedLevel = id;
        if (current && current->id == id) {
            auto* music = MusicDownloadManager::sharedState();
            // 이 작업이 요청한 오디오만 취소한다.
            for (int song : requestedSongs) stopRequest(music, music->getSongDownloadKey(song));
            for (int sound : requestedSounds) stopRequest(music, music->getSFXDownloadKey(sound));
            requestedSongs.clear();
            requestedSounds.clear();
            // 노래 정보 요청은 메타데이터만 받으므로 완료되어도 오디오를 시작하지 않는다.
            requestedInfo.clear();
            // 오디오 실패 직후 눌러도 레벨 오류까지 숨기지는 않는다.
            if (auto* value = level(static_cast<int>(id)); value && !platformer(value)) {
                failure.clear();
                began = progressed = Clock::now();
            }
        }
        return true;
    }
    // 싱글턴 생성. 스케줄러에 등록해 매 프레임 update를 받는다.
    static Cache& get() {
        static auto* instance = [] {
            auto* cache = new Cache;
            cache->init();
            CCDirector::sharedDirector()->getScheduler()->scheduleUpdateForTarget(cache, 1, false);
            cache->release();
            return cache;
        }();
        return *instance;
    }
    // 레벨을 메모리에 보관하고 사용 순번을 갱신한다. 8개를 넘으면 가장 오래 쓰지 않은 것을 버린다(현재 작업 제외).
    void remember(GJGameLevel* value) {
        int const id = value->m_levelID.value();
        levels[id] = value;
        levelUse[id] = ++useCounter;
        dependencies.erase(id);
        while (levels.size() > 8) {
            auto oldest = levelUse.end();
            for (auto it = levelUse.begin(); it != levelUse.end(); ++it) {
                if (it->first == id || (current && it->first == current->id)) continue;
                if (oldest == levelUse.end() || it->second < oldest->second) oldest = it;
            }
            if (oldest == levelUse.end()) break;
            dependencies.erase(oldest->first);
            levels.erase(oldest->first);
            levelUse.erase(oldest);
        }
    }
    // Platformer 레벨인지 판정한다. 결과는 캐시에 둔다. 레벨 데이터가 압축 상태면 풀어서 검사한다.
    bool platformer(GJGameLevel* value) {
        int const id = value->m_levelID.value();
        if (auto found = platformers.find(id); found != platformers.end()) return found->second;
        bool result = value->isPlatformer();
        if (!result && !value->m_levelString.empty()) {
            auto const& original = value->m_levelString;
            bool const compressed = std::string_view(original.c_str()).find(';') == std::string_view::npos;
            auto const decoded = compressed ? ZipUtils::decompressString(original, false, 11) : original;
            result = versus::platformerLevelData(std::string_view(decoded.c_str()));
        }
        if (result) log::warn("Versus map {} is a Platformer level; refusing it", id);
        platformers[id] = result;
        return result;
    }
    // 메모리 -> GD Saved 순으로 레벨을 찾는다. 레벨 데이터가 없으면 nullptr.
    GJGameLevel* level(int id) {
        if (auto found = levels.find(id); found != levels.end()) {
            if (!found->second->m_levelString.empty()) {
                levelUse[id] = ++useCounter;
                return found->second.data();
            }
            // (GD가 그 객체를 Saved에서 지우면 레벨 데이터가 비워진다: 버리고 다시 찾는다)
            forget(id);
        }
        auto* saved = GameLevelManager::sharedState()->getSavedLevel(id);
        if (!saved || saved->m_levelString.empty()) return nullptr;
        remember(saved);
        return saved;
    }
    // 메모리에 둔 레벨을 잊는다(다음에 필요하면 다시 받는다).
    void forget(int id) {
        levels.erase(id);
        levelUse.erase(id);
        dependencies.erase(id);
    }
    // 레벨이 쓰는 오디오 ID 목록(캐시).
    auto const& assetsFor(GJGameLevel* value) {
        int const id = value->m_levelID.value();
        auto found = dependencies.find(id);
        if (found == dependencies.end()) found = dependencies.emplace(id, assets(value)).first;
        return found->second;
    }
    // 건너뛰기 기록이 아직 유효한지.
    static bool fresh(Clock::time_point at) {
        return Clock::now() - at <= std::chrono::seconds(versus::kRankedAudioWaiverSeconds);
    }
    // 이 오디오를 건너뛰기로 한 상태인지(전체 무음 포함).
    bool waived(int id, int asset, bool sound) const {
        auto found = waivers.find(id);
        if (found == waivers.end()) return false;
        auto const& waiver = found->second;
        if (waiver.noAudio && fresh(*waiver.noAudio)) return true;
        auto const& assets = sound ? waiver.sounds : waiver.songs;
        auto at = assets.find(asset);
        return at != assets.end() && fresh(at->second);
    }
    // 오디오 하나를 건너뛰기로 기록한다.
    void waive(int id, int asset, bool sound) {
        (sound ? waivers[id].sounds : waivers[id].songs)[asset] = Clock::now();
        log::warn("Versus Ranked map {}: playing without {} {}", id, sound ? "sound" : "song", asset);
    }
    void waiveAudio(int id) { waivers[id].noAudio = Clock::now(); }
    // Always Download Song 이 꺼져 이 맵을 무음으로 하기로 한 상태인지.
    bool noAudioWaived(int id) const {
        auto found = waivers.find(id);
        return found != waivers.end() && found->second.noAudio && fresh(*found->second.noAudio);
    }
    bool dropped(int asset, bool sound) const { return (sound ? droppedSounds : droppedSongs).contains(asset); }
    // 오디오를 포기한다. 미리 받기면 이번 작업에서만 제외하고, 아니면 건너뛰기로 기록한다.
    void giveUp(int asset, bool sound) {
        if (prefetchOnly())
            (sound ? droppedSounds : droppedSongs).insert(asset);
        else
            waive(current->id, asset, sound);
    }
    // 요구 수준에 맞게 맵이 준비됐는지: 레벨 데이터가 있고 Platformer가 아니며 오디오가 모두 있거나 건너뛰기 상태.
    bool ready(int id, AudioNeed need = AudioNeed::All) {
        auto* value = level(id);
        if (!value || value->m_levelString.empty() || platformer(value)) return false;
        if (audioSkipped(id)) return true;
        auto const& [audio, effects] = assetsFor(value);
        auto* manager = MusicDownloadManager::sharedState();
        bool const ranked = need != AudioNeed::All, noAudio = need == AudioNeed::RankedNoAudio;
        return std::all_of(audio.begin(), audio.end(),
                           [&](int i) {
                               return noAudio || manager->isSongDownloaded(i) || (ranked && waived(id, i, false));
                           }) &&
               std::all_of(effects.begin(), effects.end(), [&](int i) {
                   return noAudio || manager->isSFXDownloaded(i) || (ranked && waived(id, i, true));
               });
    }
    // Ranked에서 건너뛴 오디오가 있으면 사용자에게 보여 줄 안내 문구를 만든다(없으면 빈 문자열).
    // RankedNoAudio면 이 맵을 무음으로 기록한다.
    std::string skipped(int id, AudioNeed need) {
        if (audioSkipped(id)) return {};
        if (need == AudioNeed::All) return {};
        auto* value = level(id);
        if (!value) return {};
        auto const& [audio, effects] = assetsFor(value);
        auto* manager = MusicDownloadManager::sharedState();
        int songsOut = 0, soundsOut = 0;
        for (int i : audio)
            if (!manager->isSongDownloaded(i)) ++songsOut;
        for (int i : effects)
            if (!manager->isSFXDownloaded(i)) ++soundsOut;
        if (!songsOut && !soundsOut) return {};
        if (need == AudioNeed::RankedNoAudio) {
            if (!current || current->id != id || jobNeed() == AudioNeed::RankedNoAudio) waiveAudio(id);
            if (songsOut && soundsOut) return "Always Download Song off: no song or sounds this match.";
            return songsOut ? "Always Download Song off: no song this match."
                            : "Always Download Song off: missing sounds skipped.";
        }
        if (songsOut && soundsOut) return "Song and sounds unavailable: playing without them.";
        if (songsOut) return "Song unavailable: this match plays without music.";
        return "Some sounds unavailable: playing without them.";
    }
    // 현재 작업 호출자들의 요구를 합친 수준: 하나라도 All이면 All, 모두 무음이면 RankedNoAudio.
    AudioNeed jobNeed() const {
        if (!current || current->callbacks.empty()) return AudioNeed::All;
        bool noAudio = true;
        for (auto const& caller : current->callbacks) {
            if (caller.need == AudioNeed::All) return AudioNeed::All;
            noAudio = noAudio && caller.need == AudioNeed::RankedNoAudio;
        }
        return noAudio ? AudioNeed::RankedNoAudio : AudioNeed::Ranked;
    }
    // 현재 작업이 모두 미리 받기 호출자뿐인지.
    bool prefetchOnly() const {
        return current && std::all_of(current->callbacks.begin(), current->callbacks.end(),
                                      [](Caller const& caller) { return caller.prefetch; });
    }
    // GD의 stopDownload와 같은 방식으로 오디오 요청 하나를 취소한다.
    static void stopRequest(MusicDownloadManager* music, char const* key) {
        if (auto* request = static_cast<cocos2d::extension::CCHttpRequest*>(versus::compat::musicRequest(music, key)))
            request->setShouldCancel(true);
        versus::compat::forgetMusicRequest(music, key);
    }
    // 지금 작업이 요청한 오디오 중 대기열의 다른 맵이 쓰지 않는 것을 멈춘다.
    void stopQueuedAudio() {
        std::set<int> keepSongs, keepSounds;
        for (auto const& job : queue)
            if (auto* next = level(job.id)) {
                auto const& [audio, effects] = assetsFor(next);
                keepSongs.insert(audio.begin(), audio.end());
                keepSounds.insert(effects.begin(), effects.end());
            }
        auto* music = MusicDownloadManager::sharedState();
        for (int song : requestedSongs)
            if (!keepSongs.contains(song) && !music->isSongDownloaded(song))
                stopRequest(music, music->getSongDownloadKey(song));
        for (int sound : requestedSounds)
            if (!keepSounds.contains(sound) && !music->isSFXDownloaded(sound))
                stopRequest(music, music->getSFXDownloadKey(sound));
    }
    // 맵 준비를 요청한다. Platformer면 거부하고, 이미 준비돼 있으면 바로 완료,
    // 같은 맵이 진행 중이거나 대기 중이면 호출자를 합치고, 아니면 대기열에 넣는다.
    void add(int id, versus::Done callback, AudioNeed need, bool prefetch) {
        if (auto* known = level(id); known && platformer(known)) {
            callback(false, versus::kPlatformerMapMessage);
            return;
        }
        if (need == AudioNeed::All)
            waivers.erase(id);
        else if (need == AudioNeed::Ranked)
            if (auto found = waivers.find(id); found != waivers.end()) found->second.noAudio.reset();
        if (ready(id, need)) {
            callback(true, skipped(id, need));
            return;
        }
        // 미리 받기 작업에 실제 호출자가 붙으면 대기 기준 시각과 재시도 기록을 초기화한다.
        if (current && current->id == id) {
            if (!prefetch && prefetchOnly()) {
                waitFrom = Clock::now();
                droppedSongs.clear();
                droppedSounds.clear();
                songAttempts.clear();
                soundAttempts.clear();
                infoAttempts.clear();
                songRetryAt.clear();
                soundRetryAt.clear();
                infoRetryAt.clear();
            }
            lastProgress = 0;
            progressed = Clock::now();
            current->callbacks.push_back({std::move(callback), need, prefetch});
            return;
        }
        for (auto& job : queue)
            if (job.id == id) {
                job.callbacks.push_back({std::move(callback), need, prefetch});
                return;
            }
        queue.push_back({id, {}});
        queue.back().callbacks.push_back({std::move(callback), need, prefetch});
    }
    // 현재 작업이 끝낼 수 있는 상태인지: 준비 완료이거나, Ranked에서 남은 오디오가 모두 건너뛰기/포기 상태.
    bool settled(AudioNeed need) {
        if (ready(current->id, need)) return true;
        if (need == AudioNeed::All || (droppedSongs.empty() && droppedSounds.empty())) return false;
        auto* value = level(current->id);
        if (!value || value->m_levelString.empty() || platformer(value)) return false;
        auto const& [audio, effects] = assetsFor(value);
        auto* manager = MusicDownloadManager::sharedState();
        return std::all_of(audio.begin(), audio.end(),
                           [&](int i) {
                               return need == AudioNeed::RankedNoAudio || manager->isSongDownloaded(i) ||
                                      waived(current->id, i, false) || dropped(i, false);
                           }) &&
               std::all_of(effects.begin(), effects.end(), [&](int i) {
                   return need == AudioNeed::RankedNoAudio || manager->isSFXDownloaded(i) ||
                          waived(current->id, i, true) || dropped(i, true);
               });
    }
    // 현재 작업을 마무리하고 모든 호출자에게 결과를 알린다. 작업 상태를 모두 초기화한다.
    void finish(bool success, std::string detail) {
        if (!current) return;
        if (success && detail.empty()) detail = skipped(current->id, jobNeed());
        if (watchingMusic) MusicDownloadManager::sharedState()->removeMusicDownloadDelegate(this);
        watchingMusic = false;
        auto callbacks = std::move(current->callbacks);
        current.reset();
        songs.clear();
        sounds.clear();
        requestedSongs.clear();
        requestedSounds.clear();
        requestedInfo.clear();
        songAttempts.clear();
        soundAttempts.clear();
        infoAttempts.clear();
        songRetryAt.clear();
        soundRetryAt.clear();
        infoRetryAt.clear();
        droppedSongs.clear();
        droppedSounds.clear();
        for (auto& caller : callbacks)
            if (caller.done) caller.done(success, detail);
    }
    // 레벨 다운로드 완료. 1.0.8: 응답은 GdRequests 라우터로 Versus가 보낸 요청의 것만 오며, 지금 작업의 요청이
    // 아니면(취소된 미리 받기 등) 받은 레벨을 캐시에만 넣는다. 배틀용으로만 받은 레벨은 GD Saved에서 뺄 예약을 건다.
    // 지금 작업의 레벨인데 데이터가 없거나 Platformer이면 재시도 또는 실패 처리한다.
    void levelDownloadFinished(GJGameLevel* value) override {
        int const id = value && value->m_levelID.value() > 0 ? value->m_levelID.value()
                                                             : versus::gdnet::levelOfKey(versus::gdnet::deliveringKey());
        if (value && value->m_levelID.value() == id && !value->m_levelString.empty()) {
            remember(value);
            settle(id, value);
        }
        if (!pending || id != pendingID) return;
        pending = false;
        if (!current || current->id != pendingID || generation != requestGeneration) return;
        if (!value)
            retryLevel("The selected map returned no data.");
        else if (value->m_levelString.empty())
            retryLevel("The selected map contains no level data.");
        else if (platformer(value))
            failure = versus::kPlatformerMapMessage;
    }
    // 레벨 다운로드 재시도 예약. 최대 3회, 대기 시간은 2초 x 시도 횟수.
    void retryLevel(std::string const& detail) {
        log::warn("Versus map {} download attempt {} failed: {}", pendingID, levelAttempts, detail);
        if (levelAttempts >= 3)
            failure = detail;
        else
            levelRetryAt = Clock::now() + std::chrono::seconds(2 * levelAttempts);
    }
    // GD가 넘기는 값은 레벨 ID가 아니라 서버 응답 코드(-1 등)다. 1.0.8 전에는 이것을 레벨 ID로 걸러 실패를 버렸고,
    // 그러면 다시 받지 않고 120초(서버는 60초) 동안 "Map ..."에 멈춰 있었다. 이제 라우터가 알려 주는 키로 맵을 찾는다.
    void levelDownloadFailed(int response) override {
        int const id = versus::gdnet::levelOfKey(versus::gdnet::deliveringKey());
        wasSaved.erase(id);
        if (!pending || id != pendingID) return;
        pending = false;
        if (current && current->id == pendingID && generation == requestGeneration)
            retryLevel(fmt::format("Map {} could not be downloaded from the level server ({}).", pendingID, response));
    }
    // 오디오 다운로드/정보 실패 처리. 사용할 수 없는 오디오(오류 2)이거나 3회 실패하면
    // Ranked는 건너뛰고, 그 외에는 작업 실패로 한다. 아니면 2초 x 시도 횟수 후 재시도.
    void audioFailed(int id, GJSongError error, bool sound, bool info = false) {
        auto& requested = info ? requestedInfo : sound ? requestedSounds : requestedSongs;
        if (!current || !requested.erase(id)) return;
        auto& attempts = info ? infoAttempts : sound ? soundAttempts : songAttempts;
        auto& retryAt = info ? infoRetryAt : sound ? soundRetryAt : songRetryAt;
        auto kind = info ? "Song information" : sound ? "Sound" : "Song";
        log::warn("Versus {} {} failed ({}), attempt {}", kind, id, static_cast<int>(error), attempts[id]);
        bool const lost = static_cast<int>(error) == 2 || attempts[id] >= 3;
        if (lost && jobNeed() != AudioNeed::All) {
            giveUp(id, sound);
            return;
        }
        if (static_cast<int>(error) == 2)
            failure = fmt::format("{} {} is unavailable or not allowed by the audio provider.", kind, id);
        else if (attempts[id] >= 3)
            failure = fmt::format("{} {} could not be fetched from the audio provider (error {}).", kind, id,
                                  static_cast<int>(error));
        else
            retryAt[id] = Clock::now() + std::chrono::seconds(2 * attempts[id]);
    }
    void loadSongInfoFinished(SongInfoObject* song) override {
        if (current && song && requestedInfo.erase(song->m_songID)) progressed = Clock::now();
    }
    void loadSongInfoFailed(int id, GJSongError error) override { audioFailed(id, error, false, true); }
    void downloadSongFailed(int id, GJSongError error) override { audioFailed(id, error, false); }
    void downloadSFXFailed(int id, GJSongError error) override { audioFailed(id, error, true); }
    // GD의 온라인 레벨 캐시(Saved 목록에 쓰는 딕셔너리).
    static CCDictionary* savedLevels() {
        auto* manager = GameLevelManager::sharedState();
        return manager ? manager->m_onlineLevels : nullptr;
    }
    // 딕셔너리에서 이 레벨의 키를 찾는다(없으면 빈 문자열).
    static std::string savedKey(CCDictionary* saved, int id) {
        if (!saved) return {};
        std::string const direct = std::to_string(id);
        if (auto* found = typeinfo_cast<GJGameLevel*>(saved->objectForKey(std::string(direct)));
            found && found->m_levelID.value() == id)
            return direct;
        for (auto [key, value] : CCDictionaryExt<std::string, CCObject*>(saved)) {
            auto* level = typeinfo_cast<GJGameLevel*>(value);
            if (level && level->m_levelID.value() == id) return key;
        }
        return {};
    }

    // 딕셔너리에 있는 이 레벨의 객체(없으면 nullptr).
    static GJGameLevel* savedObject(CCDictionary* saved, int id) {
        auto const key = savedKey(saved, id);
        return key.empty() ? nullptr : static_cast<GJGameLevel*>(saved->objectForKey(std::string(key)));
    }
    // GD가 Saved 목록에 보여 주는 레벨인지. 플레이한 뒤 지워서 기록만 남은 객체(m_levelNotDownloaded)는 아니다.
    static bool listed(GJGameLevel* level) { return level && !level->m_levelNotDownloaded; }
    // 지금 GD Saved에서의 상태.
    static Prior prior(int id) {
        auto* found = savedObject(savedLevels(), id);
        Prior state;
        state.listed = listed(found);
        if (found && !state.listed) state.records = found;
        return state;
    }
    // 받기 전에 목록에 없던 맵이면, 그때 남아 있던 기록(없었으면 없었다는 것)을 기억한다.
    void note(int id, Prior const& before) {
        if (before.listed) return;
        if (before.records)
            records[id] = before.records;
        else
            records.erase(id);
    }
    // 받은 레벨의 뒤처리: 받기 전에 Saved 목록에 없던 맵이면 곧 받기 전 상태로 되돌린다.
    void settle(int id, GJGameLevel* value) {
        auto saved = wasSaved.find(id);
        if (saved == wasSaved.end()) return;
        if (!saved->second.listed) {
            note(id, saved->second);
            dropSoon(id, value);
        }
        wasSaved.erase(saved);
    }
    // 이 맵을 Versus가 받기 전 상태로 되돌린다: 남아 있던 기록이 있으면 그 객체를 다시 두고, 없었으면 비운다.
    void putBack(CCDictionary* saved, int id, std::string const& key) {
        auto kept = records.find(id);
        if (kept != records.end() && kept->second) {
            saved->setObject(kept->second, std::string(key));
            log::info("Versus map {}: out of GD's Saved list again (downloaded only for Versus); the records GD kept "
                      "for it are back in place ({}%, {} attempts)", id, kept->second->m_normalPercent.value(),
                      kept->second->m_attempts.value());
        } else {
            saved->removeObjectForKey(std::string(key));
            log::info("Versus map {}: taken out of GD's Saved (downloaded only for Versus)", id);
        }
        hidden.insert(id);
    }
    // 이 객체를 캐시의 레벨로 쓴다.
    void adopt(GJGameLevel* value) {
        auto found = levels.find(value->m_levelID.value());
        if (found == levels.end() || found->second.data() != value) remember(value);
    }
    // Versus가 목록 밖에 둔 맵을 GD Saved에 올린다. 돌려주는 것은 Saved에 있게 된 레벨(없으면 nullptr), replaced에는
    // 그 자리에 있던 객체. 받을 때 GD가 이미 합친 기록 그대로면 받은 직후의 상태로 돌아가는 것이고, 그 뒤에 GD 쪽 기록이
    // 달라졌으면(플레이어가 GD에서 받아 플레이한 뒤 지움) GD의 saveLevel이 그 기록을 다시 합친다.
    GJGameLevel* list(int id, Ref<GJGameLevel>* replaced = nullptr) {
        auto* saved = savedLevels();
        if (!saved) return nullptr;
        auto const key = savedKey(saved, id);
        auto* there = key.empty() ? nullptr : static_cast<GJGameLevel*>(saved->objectForKey(std::string(key)));
        if (listed(there) && !there->m_levelString.empty()) {  // (플레이어가 그 사이 직접 받은 맵: 그 객체를 쓴다)
            adopt(there);
            hidden.erase(id);
            records.erase(id);
            return there;
        }
        auto* value = level(id);
        if (!value) return nullptr;
        if (there == value) return value;
        if (replaced) *replaced = there;
        auto known = records.find(id);
        if (there && (known == records.end() || known->second.data() != there))
            GameLevelManager::sharedState()->saveLevel(value);
        else
            saved->setObject(value, key.empty() ? std::to_string(id) : std::string(key));
        hidden.erase(id);
        return value;
    }

public:
    // 배틀용으로만 받은 레벨을 곧 Saved 목록에서 빼도록 예약한다(유지 대상이면 제외).
    void dropSoon(int id, GJGameLevel* value) {
        if (value && !keepSaved.contains(id)) unsaveSoon[id] = value;
    }
    // Versus가 레벨을 받기 직전의 상태를 본다: Saved 목록에 있는지 돌려주고, 없으면 남아 있던 기록을 기억한다.
    bool before(int id) {
        auto const state = prior(id);
        note(id, state);
        return state.listed;
    }
    // 이 레벨을 Saved에 계속 남긴다. Versus가 목록 밖에 두었다면 다시 올린다.
    void keep(int id) {
        if (!keepSaved.insert(id).second) return;
        unsaveSoon.erase(id);
        if (!hidden.contains(id)) return;
        if (list(id)) log::info("Versus map {}: back in GD's Saved (played from LIVE)", id);
    }
    // 플레이어가 GD에서 이 맵의 화면을 연다. GD Saved 목록에 받아 둔 맵이면 그 객체를 돌려준다(아니면 nullptr).
    // Versus가 방금 받아 곧 목록에서 내리려던 맵이면 내리지 않는다: GD가 그 화면을 열면서 받은 것과 같은 상태다
    // (받기 전에 남아 있던 기록은 GD가 받을 때 이미 합쳤다).
    GJGameLevel* opened(int id) {
        auto* there = savedObject(savedLevels(), id);
        if (!listed(there) || there->m_levelString.empty()) return nullptr;
        if (unsaveSoon.erase(id) > 0) {
            records.erase(id);
            hidden.erase(id);
            log::info("Versus map {}: stays in GD's Saved (its GD page was opened right after Versus downloaded it)", id);
        }
        return there;
    }
    // 별·오브(진짜 맵) 대결에 쓸 레벨 객체: 플레이어가 Saved에 둔 맵이면 GD의 그 객체, 아니면 Versus가 받아 둔 객체.
    // 아무것도 바꾸지 않는다.
    GJGameLevel* real(int id) {
        auto* there = savedObject(savedLevels(), id);
        if (listed(there) && !there->m_levelString.empty()) return there;
        return level(id);
    }
    // 별·오브(진짜 맵) 대결 동안 이 맵을 GD Saved에 둔다(GD가 그 레벨 객체에 평소처럼 기록하도록). 플레이어가 Saved에 둔
    // 맵은 그대로 쓰고, 아닌 맵(Versus가 대결용으로 받은 맵)은 올렸다가 대결 뒤 giveBack이 다시 내린다.
    GJGameLevel* borrow(int id) {
        auto* saved = savedLevels();
        if (!saved) return nullptr;
        bool const leaving = unsaveSoon.erase(id) > 0;  // (받은 직후라 곧 내릴 예정이던 맵 = Versus가 받은 맵)
        auto* there = savedObject(saved, id);
        Borrow entry;
        GJGameLevel* value = nullptr;
        if (leaving && there) {
            // GD가 방금 받아 Saved에 넣은 그대로다(받기 전에 남아 있던 기록은 GD가 이미 합쳤다).
            value = there;
            entry.ours = true;
            if (auto kept = records.find(id); kept != records.end()) entry.replaced = kept->second;
        } else {
            entry.ours = !listed(there);
            value = list(id, &entry.replaced);
        }
        if (!value) return nullptr;
        // (바로 앞 대결이 올린 맵을 아직 내리기 전에 같은 맵으로 다시 하는 경우: 여전히 Versus가 올린 맵이고,
        //  앞 대결의 기록이 그 맵에 있다)
        if (auto earlier = borrowed.find(id); earlier != borrowed.end() && earlier->second.ours) {
            entry = earlier->second;
            entry.played = true;
        }
        if (keepSaved.contains(id)) entry.ours = false;  // (LIVE에서 직접 고른 맵: 플레이어의 것)
        log::info("Versus map {}: the real map for this battle ({}; best {}%, {} attempts)", id,
                  entry.ours ? "in GD's Saved for the battle" : "the player's own saved level",
                  value->m_normalPercent.value(), value->m_attempts.value());
        borrowed[id] = std::move(entry);
        return value;
    }
    // 대결 뒤. 플레이어의 맵은 그대로 둔다. Versus가 올린 맵은, 출발 전에 취소됐으면(played가 false) 대결 전 상태
    // 그대로 되돌리고, 플레이했으면 "Saved에 남기기" 설정에 따라 그대로 두거나 GD의 deleteLevel로 지운다. deleteLevel은
    // 플레이어가 GD에서 그 맵을 지울 때와 같은 일을 한다: 진행도(최고 %, 연습 %)가 있으면 레벨 데이터와 사망 위치만
    // 비운 기록 객체를 남기고(Saved 목록에는 안 보이고, 그 맵을 다시 받으면 GD가 기록을 새 객체로 옮긴다), 없으면 지운다.
    void giveBack(int id, bool played) {
        auto found = borrowed.find(id);
        if (found == borrowed.end()) return;
        auto const entry = std::move(found->second);
        borrowed.erase(found);
        if (!entry.ours || keepSaved.contains(id)) return;  // (그 사이 LIVE에서 직접 플레이한 맵도 플레이어의 것)
        auto* saved = savedLevels();
        auto const key = savedKey(saved, id);
        if (key.empty()) return;
        Ref<GJGameLevel> const there = static_cast<GJGameLevel*>(saved->objectForKey(std::string(key)));
        if (!listed(there.data())) return;
        if (!played && !entry.played) {
            if (entry.replaced)
                records[id] = entry.replaced;
            else
                records.erase(id);
            putBack(saved, id, key);
            return;
        }
        records.erase(id);
        hidden.erase(id);
        if (versus::keepPlayedMaps()) {
            log::info("Versus map {}: stays in GD's Saved (Keep map in Saved is on)", id);
            return;
        }
        GameLevelManager::sharedState()->deleteLevel(there.data());
        forget(id);
        auto* left = savedObject(saved, id);
        if (left)
            log::info("Versus map {}: out of GD's Saved list after the battle; GD keeps its records ({}%, {} attempts) "
                      "and brings them back when the map is downloaded again", id, left->m_normalPercent.value(),
                      left->m_attempts.value());
        else
            log::info("Versus map {}: out of GD's Saved after the battle (no progress on it for GD to keep)", id);
    }

private:
    // 예약된 레벨을 GD Saved 목록에서 실제로 내린다.
    void unsaveNow() {
        if (unsaveSoon.empty()) return;
        auto* saved = savedLevels();
        for (auto& [id, value] : std::exchange(unsaveSoon, {})) {
            if (!saved || keepSaved.contains(id)) continue;
            auto const key = savedKey(saved, id);
            if (key.empty()) continue;
            // (그 자리에 다른 객체가 있으면 - 그 사이 GD가 이 맵을 다시 받았다 - 건드리지 않는다)
            if (saved->objectForKey(std::string(key)) != value.data()) continue;
            putBack(saved, id, key);
        }
    }

public:
    // 매 프레임(0.2초 간격으로 진행): 대기열에서 작업을 꺼내고, 레벨을 받고, 필요한 오디오를 최대 3개씩 동시에 내려받는다.
    void update(float dt) override {
        unsaveNow();
        audioSkipped(skippedLevel);
        timer -= dt;
        if (timer > 0.f) return;
        timer = .2f;
        // 작업이 바뀌었으면 그 작업의 레벨 요청은 더 기다리지 않는다(늦게 온 응답은 캐시에만 들어간다).
        // 기다리는 요청이 없으면 요청하며 쥐었던 GD의 다운로드 델리게이트 자리를 비운다.
        if (pending && (!current || generation != requestGeneration)) pending = false;
        if (!pending) versus::gdnet::release(this);
        // 다음 작업 시작: 상태를 초기화한다.
        if (!current) {
            if (queue.empty()) return;
            current = std::move(queue.front());
            queue.pop_front();
            ++generation;
            began = progressed = waitFrom = Clock::now();
            levelRetryAt = began;
            levelAttempts = 0;
            completedAssets = 0;
            lastProgress = 0;
            failure.clear();
            askedURL = false;
        }
        if (!failure.empty()) {
            finish(false, std::exchange(failure, {}));
            return;
        }
        // 진행 없이 120초, 또는 전체 10분이 지나면 시간 초과로 실패시킨다.
        if (Clock::now() - progressed > std::chrono::seconds(120) || Clock::now() - began > std::chrono::minutes(10)) {
            finish(false, "Map/audio download timed out. Try again.");
            return;
        }
        auto* value = level(current->id);
        // 응답 콜백 없이 레벨이 생겼으면(GD가 받은 레벨을 저장해 두었다) 그 요청은 받은 것으로 친다.
        if (value && pending && pendingID == current->id) {
            pending = false;
            settle(pendingID, value);
            if (platformer(value)) {
                finish(false, versus::kPlatformerMapMessage);
                return;
            }
        }
        // 레벨 데이터가 없으면 다운로드를 요청한다. 1.0.8: GD의 다운로드 델리게이트 자리가 비기를 기다리지 않는다
        // (응답은 라우터로 온다). GD가 이 레벨을 이미 받는 중이면(다른 곳의 요청 포함) 그 응답을 기다린다 - 받은
        // 레벨은 GD가 저장해 두므로 위의 level()이 찾는다. 응답 없이 요청이 끝났거나 45초가 지나도 답이 없으면
        // 그 요청을 버리고 다시 보낸다(최대 3번).
        if (!value) {
            auto const now = Clock::now();
            if (pending) {
                bool const inFlight = versus::gdnet::active(pendingKey);
                if (now - pendingSince < (inFlight ? std::chrono::seconds(45) : std::chrono::seconds(2))) return;
                pending = false;
                if (inFlight) versus::gdnet::forget(pendingKey);
                retryLevel(inFlight ? "GD's level server did not answer." : "The download ended without the map.");
                return;
            }
            if (now < levelRetryAt) return;
            pending = true;
            pendingID = current->id;
            pendingKey = versus::gdnet::downloadKey(pendingID);
            pendingSince = now;
            requestGeneration = generation;
            ++levelAttempts;
            // GD Saved의 상태는 새로 보내는 요청에서만 다시 본다(이미 받는 중인 요청에 기대면 처음 값을 둔다).
            if (!versus::gdnet::active(pendingKey) || !wasSaved.contains(pendingID))
                wasSaved[pendingID] = prior(pendingID);
            if (!versus::gdnet::download(pendingID, this))
                log::info("Versus map {}: GD is already downloading it; waiting for that answer", pendingID);
            return;
        }
        // v1.2.0: 미리 받기는 레벨부터. 미리 받기만 하는 작업의 레벨이 왔는데 대기열에 아직 레벨이 없는 맵이
        // 있으면, 이 작업의 오디오는 뒤로 미루고 그 맵의 레벨을 먼저 받는다. 맵 하나의 노래를 다 받아야 다음 맵의
        // 레벨을 물었기 때문에, 시즌 2 밴 카드의 맵 정보(업로드 시기 등)가 맵 수만큼 늦게 떴다. 미룬 작업은 레벨을
        // 받아 둔 작업들 뒤에 두어 오디오는 거의 원래 순서대로 받는다. 실제로 플레이할 맵(미리 받기가 아닌 호출자)은
        // 미루지 않는다.
        if (!watchingMusic && prefetchOnly()) {
            auto waiting = std::find_if(queue.begin(), queue.end(), [&](Job const& job) { return !level(job.id); });
            if (waiting != queue.end()) {
                Job next = std::move(*waiting);
                auto const at = queue.erase(waiting);
                queue.insert(at, std::move(*current));
                queue.push_front(std::move(next));
                current.reset();
                timer = 0.f;
                return;
            }
        }
        // 건너뛰기는 레벨 다운로드/검증 후에만 완료하며, 추가 오디오 요청을 만들지 않는다.
        if (audioSkipped(current->id)) {
            bool const valid = !value->m_levelString.empty() && !platformer(value);
            finish(valid, valid ? std::string() : versus::kPlatformerMapMessage);
            return;
        }
        // 레벨이 준비됐으면 필요한 오디오 목록을 잡고 음악 다운로드 델리게이트를 등록한다.
        auto* music = MusicDownloadManager::sharedState();
        AudioNeed const need = jobNeed();
        if (!watchingMusic) {
            auto const& required = assetsFor(value);
            songs = required.first;
            sounds = required.second;
            versus::compat::loadAudioLibraries(music);
            music->addMusicDownloadDelegate(this);
            watchingMusic = true;
            progressed = audioBegan = Clock::now();
            if (need == AudioNeed::RankedNoAudio) waiveAudio(current->id);
        }
        if (settled(need)) {
            finish(true, {});
            return;
        }
        // Ranked 오디오 대기 제한: 오디오 단계 25초 경과 + 8초 이상 진행 없음, 또는 시작 후 40초 경과이면
        // 못 받은 오디오를 건너뛰기로 기록하고 완료 처리한다(미리 받기는 기록하지 않음).
        if (need != AudioNeed::All) {
            auto const from = std::max(began, waitFrom), audioFrom = std::max(audioBegan, from);
            if ((Clock::now() - audioFrom >= std::chrono::seconds(versus::kRankedAudioSeconds) &&
                 Clock::now() - progressed >= std::chrono::seconds(versus::kRankedAudioStallSeconds)) ||
                Clock::now() - from >= std::chrono::seconds(versus::kRankedAudioCapSeconds)) {
                if (!prefetchOnly()) {
                    if (need == AudioNeed::Ranked)
                        for (int i : songs)
                            if (!music->isSongDownloaded(i) && !waived(current->id, i, false))
                                waive(current->id, i, false);
                    for (int i : sounds)
                        if (!music->isSFXDownloaded(i) && !waived(current->id, i, true)) waive(current->id, i, true);
                }
                finish(true, {});
                return;
            }
        }
        // 아직 받아야 하는 오디오인지(건너뛰었거나 포기한 것은 제외).
        auto const wanted = [&](int i, bool sound) {
            return need == AudioNeed::All || (!waived(current->id, i, sound) && !dropped(i, sound));
        };
        // 전체 진행 퍼센트가 늘면 진행 시각을 갱신한다(정지 판정용).
        auto const progress = versus::mapDownloadProgress(current->id, need != AudioNeed::All);
        if (progress.percent > lastProgress) {
            lastProgress = progress.percent;
            progressed = Clock::now();
        }
        // 커스텀 콘텐츠 URL이 필요한 오디오(외부 노래, 효과음)가 있는데 아직 모르면 요청하고 기다린다.
        bool needsURL =
            std::any_of(songs.begin(), songs.end(),
                        [&](int i) { return i > 10000000 && !music->isSongDownloaded(i) && wanted(i, false); }) ||
            std::any_of(sounds.begin(), sounds.end(),
                        [&](int i) { return !music->isSFXDownloaded(i) && wanted(i, true); });
        if (needsURL && music->m_customContentURL.empty()) {
            if (!askedURL) {
                askedURL = true;
                music->getCustomContentURL();
            }
            return;
        }
        // 완료된 오디오 수가 늘면 진행 시각을 갱신한다.
        size_t const completed =
            std::count_if(songs.begin(), songs.end(), [music](int id) { return music->isSongDownloaded(id); }) +
            std::count_if(sounds.begin(), sounds.end(), [music](int id) { return music->isSFXDownloaded(id); });
        if (completed > completedAssets) {
            completedAssets = completed;
            progressed = Clock::now();
        }
        // 동시에 최대 3개까지만 요청한다. 노래는 정보(URL)를 먼저 받아야 하며, 정보가 3회 실패하면 실패 처리한다.
        int pendingAssets = static_cast<int>(requestedInfo.size());
        for (int i : requestedSongs)
            if (!music->isSongDownloaded(i)) ++pendingAssets;
        for (int i : requestedSounds)
            if (!music->isSFXDownloaded(i)) ++pendingAssets;
        for (int i : songs) {
            if (pendingAssets >= 3) break;
            if (music->isSongDownloaded(i) || requestedSongs.contains(i) || music->isRunningActionForSongID(i) ||
                !wanted(i, false))
                continue;
            if (i <= 10000000) {
                auto* info = music->getSongInfoObject(i);
                if (!info || info->m_songUrl.empty() || info->m_unloaded) {
                    if (requestedInfo.contains(i) || Clock::now() < infoRetryAt[i]) continue;
                    if (infoAttempts[i] >= 3) {
                        if (need != AudioNeed::All) {
                            giveUp(i, false);
                            continue;
                        }
                        failure = fmt::format("Song {} has no downloadable audio URL.", i);
                        return;
                    }
                    requestedInfo.insert(i);
                    ++infoAttempts[i];
                    ++pendingAssets;
                    music->getSongInfo(i, false);
                    continue;
                }
            }
            if (Clock::now() < songRetryAt[i]) continue;
            requestedSongs.insert(i);
            ++songAttempts[i];
            ++pendingAssets;
            music->downloadSong(i);
        }
        // 효과음 다운로드 요청.
        for (int i : sounds) {
            if (pendingAssets >= 3) break;
            if (music->isSFXDownloaded(i) || requestedSounds.contains(i) ||
                versus::compat::musicRequest(music, music->getSFXDownloadKey(i)) || !wanted(i, true))
                continue;
            if (Clock::now() < soundRetryAt[i]) continue;
            requestedSounds.insert(i);
            ++soundAttempts[i];
            ++pendingAssets;
            music->downloadSFX(i);
        }
    }
};
// v1.2.0: 맵 정보(버전, 좋아요, 길이 등)만 GD 검색 한 번으로 받아 두는 싱글턴. 레벨 데이터를 받기 전에도 맵 카드에
// 정보를 보일 수 있게 한다. 업로드 시기는 검색 응답에 없어서 레벨을 받은 뒤에 채워진다. 응답이 12초 안에 없거나
// 실패하면 2초 뒤 한 번 더 묻고, 그래도 안 되면 레벨 다운로드를 기다린다. 응답은 GdRequests 라우터로 받는다.
class InfoLookup final : public CCNode, public LevelManagerDelegate {
    std::map<int, Ref<GJGameLevel>> m_infos;
    std::vector<int> m_wanted, m_asking;
    std::map<int, int> m_tries;
    std::string m_key;
    Ref<GJSearchObject> m_search;
    bool m_pending = false;
    Clock::time_point m_askedAt, m_retryAt;

    bool owns(char const* key) const { return m_pending && key && m_key == key; }
    // 요청을 끝낸다. 실패면 물었던 ID를 다시 물을 목록에 넣는다(ID마다 2번까지).
    void done(bool failed) {
        if (m_pending) versus::gdnet::drop(m_key);
        m_pending = false;
        versus::gdnet::release(this);
        m_search = nullptr;
        if (failed) {
            for (int id : std::exchange(m_asking, {}))
                if (m_tries[id] < 2 && !m_infos.contains(id)) m_wanted.push_back(id);
            m_retryAt = Clock::now() + std::chrono::seconds(2);
        }
        m_asking.clear();
    }

public:
    static InfoLookup& get() {
        static auto* value = [] {
            auto* node = new InfoLookup;
            node->init();
            CCDirector::sharedDirector()->getScheduler()->scheduleUpdateForTarget(node, 1, false);
            node->release();
            return node;
        }();
        return *value;
    }
    GJGameLevel* find(int id) {
        auto found = m_infos.find(id);
        return found == m_infos.end() ? nullptr : found->second.data();
    }
    void want(std::vector<int64_t> const& ids) {
        for (auto const value : ids) {
            if (value <= 0 || value > std::numeric_limits<int>::max()) continue;
            int const id = static_cast<int>(value);
            if (m_infos.contains(id) || m_tries[id] >= 2 ||
                std::find(m_wanted.begin(), m_wanted.end(), id) != m_wanted.end() ||
                std::find(m_asking.begin(), m_asking.end(), id) != m_asking.end())
                continue;
            m_wanted.push_back(id);
        }
    }
    void loadLevelsFinished(CCArray* levels, char const* key) override {
        if (!owns(key)) return;
        if (m_infos.size() > 200) m_infos.clear();
        if (levels)
            for (auto* level : CCArrayExt<GJGameLevel*>(levels))
                if (level && level->m_levelID.value() > 0) m_infos[level->m_levelID.value()] = level;
        done(false);
    }
    void loadLevelsFinished(CCArray* levels, char const* key, int) override { loadLevelsFinished(levels, key); }
    void loadLevelsFailed(char const* key) override {
        if (owns(key)) done(true);
    }
    void loadLevelsFailed(char const* key, int) override { loadLevelsFailed(key); }
    void setupPageInfo(versus::compat::String, char const*) override {}
    void update(float) override {
        auto const now = Clock::now();
        if (m_pending) {
            if (now - m_askedAt > std::chrono::seconds(12)) done(true);
            return;
        }
        if (m_wanted.empty() || now < m_retryAt) return;
        // 한 번에 최대 10개(GD 검색 한 페이지).
        std::string list;
        std::vector<int> asking;
        for (int id : m_wanted) {
            if (asking.size() >= 10) break;
            if (m_infos.contains(id)) continue;
            list += (list.empty() ? "" : ",") + std::to_string(id);
            asking.push_back(id);
        }
        if (asking.empty()) {
            m_wanted.clear();
            return;
        }
        m_search = GJSearchObject::create(SearchType::Type19, std::string(list + "&gameVersion=22"));
        m_key = m_search->getKey();
        // GD가 같은 검색을 이미 하고 있으면 1초 뒤 다시 본다.
        if (versus::gdnet::active(m_key)) {
            m_retryAt = now + std::chrono::seconds(1);
            return;
        }
        for (int id : asking) {
            ++m_tries[id];
            std::erase(m_wanted, id);
        }
        m_asking = std::move(asking);
        m_pending = true;
        m_askedAt = now;
        if (!versus::gdnet::search(m_search, this)) done(true);
    }
};
}
namespace versus {
// 진행 단계별 화면 문구.
std::string MapDownloadProgress::caption() const {
    if (!mapReady) return "LOCAL: Downloading map...";
    if (complete())
        return songsSkipped || soundsSkipped ? "LOCAL: Map ready (missing audio skipped)" : "LOCAL: Map + audio ready";
    return fmt::format("LOCAL: Preparing {}%", percent);
}
// 음악/SFX 개수까지 포함한 상세 문구.
std::string MapDownloadProgress::detail() const {
    if (!mapReady) return "Map ...  |  Music / SFX: checking";
    auto const music = songsSkipped ? std::string("Music skipped") : fmt::format("Music {}/{}", songsDone, songsTotal);
    auto const sfx = soundsSkipped ? fmt::format("SFX {}/{} ({} skipped)", soundsDone, soundsTotal, soundsSkipped)
                                   : fmt::format("SFX {}/{}", soundsDone, soundsTotal);
    return fmt::format("Map OK  |  {}  |  {}", music, sfx);
}
// "항상 노래 다운로드" 설정. 기본값은 켜짐.
bool alwaysDownloadSong() {
    return Mod::get()->getSavedValue<bool>("ranked-always-download-song", true);
}
void setAlwaysDownloadSong(bool value) {
    Mod::get()->setSavedValue<bool>("ranked-always-download-song", value);
}
AudioNeed rankedAudioNeed() {
    return alwaysDownloadSong() ? AudioNeed::Ranked : AudioNeed::RankedNoAudio;
}
// 레벨 1 + 오디오 항목 수를 분모로 한 진행도. 다운로드 중인 항목은 진행률로 부분 반영한다(완료 전에는 99% 상한).
MapDownloadProgress mapDownloadProgress(int64_t id, bool ranked) {
    MapDownloadProgress result;
    auto* level = cachedLevel(id);
    if (!level || level->m_levelString.empty()) return result;
    result.mapReady = true;
    auto const& [songs, sounds] = Cache::get().assetsFor(level);
    result.songsTotal = static_cast<int>(songs.size());
    result.soundsTotal = static_cast<int>(sounds.size());
    auto* music = MusicDownloadManager::sharedState();
    auto& cache = Cache::get();
    bool const skipAudio = cache.audioSkipped(id);
    int const map = static_cast<int>(id);
    double units = 1.;
    for (int song : songs) {
        bool const skipped =
            !music->isSongDownloaded(song) && (skipAudio || (ranked && cache.waived(map, song, false)));
        bool const done = music->isSongDownloaded(song) || skipped;
        result.songsDone += done;
        result.songsSkipped += skipped;
        units += done ? 1. : std::clamp(music->getDownloadProgress(song), 0, 99) / 100.;
    }
    for (int sound : sounds) {
        bool const skipped =
            !music->isSFXDownloaded(sound) && (skipAudio || (ranked && cache.waived(map, sound, true)));
        bool const done = music->isSFXDownloaded(sound) || skipped;
        result.soundsDone += done;
        result.soundsSkipped += skipped;
        units += done ? 1. : std::clamp(music->getSFXDownloadProgress(sound), 0, 99) / 100.;
    }
    result.percent =
        result.complete()
            ? 100
            : std::clamp(static_cast<int>(100. * units / (1 + result.songsTotal + result.soundsTotal)), 0, 99);
    return result;
}
// 캐시된 레벨을 돌려준다. int 범위를 벗어난 ID는 nullptr.
GJGameLevel* cachedLevel(int64_t id) {
    return id > 0 && id <= std::numeric_limits<int>::max() ? Cache::get().level(static_cast<int>(id)) : nullptr;
}
void prefetchMapInfo(std::vector<int64_t> const& levelIDs) {
    InfoLookup::get().want(levelIDs);
}
GJGameLevel* mapInfoLevel(int64_t id) {
    if (auto* level = cachedLevel(id)) return level;
    return id > 0 && id <= std::numeric_limits<int>::max() ? InfoLookup::get().find(static_cast<int>(id)) : nullptr;
}
// 맵 플레이 시간(초). 레벨의 측정 길이가 길이 분류와 맞으면 그것을 쓰고,
// 아니면 레벨 데이터를 풀어 속도 포탈로 추정한다. 3시간 초과나 불명은 음수. 결과는 캐시한다.
double mapPlaySeconds(int64_t id) {
    static std::map<int64_t, double> known;
    if (auto found = known.find(id); found != known.end()) return found->second;
    auto* level = cachedLevel(id);
    if (!level || level->m_levelString.empty()) return -1.;
    double seconds = level->m_timestamp > 0 ? level->m_timestamp / 240. : -1.;
    if (!versus::timeMatchesLength(seconds, level->m_levelLength)) {
        auto const& original = level->m_levelString;
        bool const compressed = std::string_view(original.c_str()).find(';') == std::string_view::npos;
        auto const decoded = compressed ? ZipUtils::decompressString(original, false, 11) : original;
        seconds = versus::levelDataSeconds(std::string_view(decoded.c_str()));
    }
    if (seconds > 3. * 3600.) seconds = -1.;
    known[id] = seconds < 0. ? -2. : seconds;
    return known[id];
}
// 2인 모드 여부(1/0). 레벨을 모르면 -1.
int mapTwoPlayer(int64_t id) {
    auto* level = cachedLevel(id);
    if (!level || level->m_levelString.empty()) return -1;
    return level->m_twoPlayerMode ? 1 : 0;
}
// GD에 저장된 이 맵의 최고 퍼센트. 저장이 없거나 플레이 기록이 전혀 없으면 -1.
int mapLocalBest(int64_t id) {
    if (id <= 0 || id > std::numeric_limits<int>::max()) return -1;
    auto* manager = GameLevelManager::sharedState();
    auto* level = manager ? manager->getSavedLevel(static_cast<int>(id)) : nullptr;
    if (!level) return -1;
    int const best = std::clamp(level->m_normalPercent.value(), 0, 100);
    if (best <= 0 && level->m_attempts.value() <= 0) return -1;
    return best;
}
// 요구 수준에 맞게 이미 준비된 맵인지.
bool mapCached(int64_t id, AudioNeed need) {
    return id > 0 && id <= std::numeric_limits<int>::max() && Cache::get().ready(static_cast<int>(id), need);
}
bool skipMapAudio(int64_t id) {
    return Cache::get().skipAudio(id);
}
bool mapAudioSkipped(int64_t id) {
    return Cache::get().audioSkipped(id);
}
MapSilence mapSilence(int64_t id) {
    auto* level = cachedLevel(id);
    if (!level || level->m_levelString.empty()) return MapSilence::None;
    auto& cache = Cache::get();
    auto const& songs = cache.assetsFor(level).first;
    auto* music = MusicDownloadManager::sharedState();
    if (std::all_of(songs.begin(), songs.end(), [music](int song) { return music->isSongDownloaded(song); }))
        return MapSilence::None;
    if (cache.audioSkipped(id)) return MapSilence::Skipped;
    if (cache.noAudioWaived(static_cast<int>(id))) return MapSilence::Setting;
    return MapSilence::Unavailable;
}
std::string mapSilenceText(MapSilence silence) {
    switch (silence) {
    case MapSilence::None: return {};
    case MapSilence::Skipped: return "You skipped the music for this map.";
    case MapSilence::Setting: return "Always Download Song is off (Ranked settings).";
    case MapSilence::Unavailable: break;
    }
    return "The song could not be downloaded - this battle plays without it.";
}
// 맵 준비 요청의 공개 진입점. keepSaved이면 GD Saved에 계속 남긴다.
void ensureMapCached(int64_t id, Done callback, AudioNeed need, bool prefetch, bool keepSaved) {
    if (id <= 0 || id > std::numeric_limits<int>::max()) {
        callback(false, "Invalid map ID.");
        return;
    }
    if (keepSaved) Cache::get().keep(static_cast<int>(id));
    Cache::get().add(static_cast<int>(id), std::move(callback), need, prefetch);
}
// 별·오브(진짜 맵): 대결에 쓸 레벨 / 대결 동안 GD Saved에 둔다 / 대결 뒤에 정리한다.
GJGameLevel* realMapLevel(int64_t id) {
    return id > 0 && id <= std::numeric_limits<int>::max() ? Cache::get().real(static_cast<int>(id)) : nullptr;
}
GJGameLevel* borrowSaved(int64_t id) {
    return id > 0 && id <= std::numeric_limits<int>::max() ? Cache::get().borrow(static_cast<int>(id)) : nullptr;
}
void giveBackSaved(int64_t id, bool played) {
    if (id > 0 && id <= std::numeric_limits<int>::max()) Cache::get().giveBack(static_cast<int>(id), played);
}
// "플레이한 맵을 Saved에 남기기" 설정. 기본값은 꺼짐.
bool keepPlayedMaps() {
    return Mod::get()->getSavedValue<bool>("rewards-keep-saved", false);
}
void setKeepPlayedMaps(bool value) {
    Mod::get()->setSavedValue<bool>("rewards-keep-saved", value);
}
// GD의 레벨 화면에 넘길 레벨. 데이터 없는 레벨은 GD의 검색 결과와 같은 종류(SearchResult)로 만든다: GD는 그런 레벨의
// 화면을 열면 바로 내려받는다. Saved 종류로 만들면 GD가 "저장해 둔 레벨의 데이터를 다시 받기"(업데이트 확인)로 처리할 수
// 있고, 그 응답은 GD Saved에 그 레벨이 있어야 받아들여서 실패한다(1.2.0 전의 View Map이 그랬다).
GJGameLevel* levelForGdPage(int64_t id, std::string const& name) {
    if (id <= 0 || id > std::numeric_limits<int>::max()) return nullptr;
    if (auto* saved = Cache::get().opened(static_cast<int>(id))) return saved;
    auto* level = GJGameLevel::create();
    level->m_levelID = static_cast<int>(id);
    level->m_levelName = name;
    level->m_levelType = GJLevelType::SearchResult;
    return level;
}
// 레벨을 GD Saved 목록에서 곧 내릴 예약.
void dropFromSaved(int64_t id, GJGameLevel* level) {
    if (id > 0 && id <= std::numeric_limits<int>::max()) Cache::get().dropSoon(static_cast<int>(id), level);
}
bool savedBeforeDownload(int64_t id) {
    return id > 0 && id <= std::numeric_limits<int>::max() && Cache::get().before(static_cast<int>(id));
}
// 배틀 화면에서 처음 쓸 때 끊김이 없도록 폰트와 스프라이트를 미리 로드한다.
void preloadBattleAssets() {
    CCLabelBMFont::create("VERSUS 0123456789%", "bigFont.fnt");
    CCLabelBMFont::create("Starting / Spectating / Paused", "chatFont.fnt");
    CCSprite::createWithSpriteFrameName("GJ_versusBtn_001.png");
}
// 해당 맵의 준비를 취소한다.
void cancelMapPreparation(int64_t id) {
    Cache::get().cancel(id);
}
}
