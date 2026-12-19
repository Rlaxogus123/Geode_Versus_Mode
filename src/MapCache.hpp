// 배틀 맵(레벨 데이터 + 노래/효과음)을 로컬에 내려받아 준비하고 진행도를 알려 주는 맵 캐시의 선언.
// 구현은 MapCache.cpp의 Cache 싱글턴이 맡는다.
#pragma once
#include "VersusService.hpp"
class GJGameLevel;
namespace versus {
// 맵 준비 진행 상황. 레벨 데이터, 노래, 효과음 완료 수와 건너뛴 수, 전체 퍼센트.
struct MapDownloadProgress {
    bool mapReady = false;
    int songsDone = 0, songsTotal = 0, soundsDone = 0, soundsTotal = 0;
    int songsSkipped = 0, soundsSkipped = 0;
    int percent = 0;
    // 레벨과 모든 오디오가 끝났는지(건너뛴 항목도 완료로 센다).
    bool complete() const { return mapReady && songsDone == songsTotal && soundsDone == soundsTotal; }
    // 화면에 보여 줄 한 줄 문구.
    std::string caption() const;
    // 음악/SFX 개수까지 포함한 자세한 문구.
    std::string detail() const;
};
// 오디오 요구 수준. All은 모두 받아야 함, Ranked는 시간 초과 시 못 받은 오디오를 건너뛰고 진행,
// RankedNoAudio는 오디오를 받지 않고 진행("항상 노래 다운로드" 옵션이 꺼진 경우).
enum class AudioNeed { All, Ranked, RankedNoAudio };
// Ranked에서 오디오 대기 시간 기준(초). 오디오 단계 시작 후 이 시간이 지나고 진행이 멈춰 있으면 건너뛴다.
inline constexpr int kRankedAudioSeconds = 25;
// 오디오 진행이 이 시간(초) 이상 멈추면 건너뛸 수 있다.
inline constexpr int kRankedAudioStallSeconds = 8;
// 맵 준비 시작 후 오디오 대기의 절대 상한(초).
inline constexpr int kRankedAudioCapSeconds = 40;
// 오디오를 건너뛰기로 한 결정이 유효한 시간(초).
inline constexpr int kRankedAudioWaiverSeconds = 600;
// 설정에 따른 Ranked용 오디오 요구 수준.
AudioNeed rankedAudioNeed();
// "항상 노래 다운로드" 설정 읽기/쓰기.
bool alwaysDownloadSong();
void setAlwaysDownloadSong(bool value);
// 맵 준비 진행도. ranked이면 건너뛰기로 한 오디오를 완료로 센다.
MapDownloadProgress mapDownloadProgress(int64_t levelID, bool ranked = false);
// 필요한 수준으로 준비가 끝나 있는지.
bool mapCached(int64_t levelID, AudioNeed need = AudioNeed::All);
// 맵을 내려받아 준비하고 끝나면 callback(성공 여부, 안내 문구)을 호출한다.
// prefetch는 미리 받기(건너뛴 오디오를 기억하지 않음), keepSaved는 GD 저장 목록에 남겨 둠.
void ensureMapCached(int64_t levelID, Done callback, AudioNeed need = AudioNeed::All, bool prefetch = false,
                     bool keepSaved = false);
// Versus가 직접 레벨을 받을 때(맵 캐시 밖에서): 받기 직전에 savedBeforeDownload로 GD Saved 목록에 있는 맵인지 보고
// (목록에 없으면 그때 GD에 남아 있던 그 맵의 기록을 기억해 둔다), 없던 맵이면 받은 뒤 dropFromSaved로 받기 전 상태로
// 되돌리게 예약한다.
bool savedBeforeDownload(int64_t levelID);
void dropFromSaved(int64_t levelID, GJGameLevel* level);
// 별·오브(진짜 맵으로 하는 대결)와 GD Saved.
// GD는 플레이한 맵을 Saved에서 지워도 진행도가 있으면 그 기록을 남겨 두고(레벨 데이터를 비운 객체: Saved 목록에는 안
// 보인다), 그 맵을 다시 받을 때 기록을 새 객체로 옮긴다(GameLevelManager::deleteLevel / saveLevel). Versus는 이 방식을
// 그대로 쓴다. 그래서 대결에서 한 플레이의 기록(시도·점프·최고 %·Death Tracker)은 맵이 Saved 목록에 없어도 GD에 남는다.
// - realMapLevel: 대결에 쓸 레벨 객체. 플레이어가 Saved에 둔 맵이면 GD의 그 객체, 아니면 Versus가 받아 둔 객체.
// - borrowSaved: 대결 동안 그 맵을 GD Saved에 둔다(GD가 그 레벨 객체에 평소처럼 기록한다). 대결할 레벨을 돌려준다
//   (못 하면 nullptr).
// - giveBackSaved: 대결 뒤. 플레이어가 Saved에 두었던 맵은 그대로다. Versus가 올린 맵은 played가 false(출발 전에 취소됨)면
//   대결 전 상태 그대로 되돌리고, true면 keepPlayedMaps 설정에 따라 Saved에 남기거나 GD의 deleteLevel로 지운다
//   (플레이어가 GD에서 지울 때와 같다: 진행도가 있으면 기록이 남는다).
GJGameLevel* realMapLevel(int64_t levelID);
GJGameLevel* borrowSaved(int64_t levelID);
void giveBackSaved(int64_t levelID, bool played);
// "플레이한 맵을 Saved에 남기기" 설정(별·오브 안내창의 체크박스, 기본 꺼짐).
bool keepPlayedMaps();
void setKeepPlayedMaps(bool value);
// GD의 레벨 화면(LevelInfoLayer)에 넘길 레벨. GD가 레벨 목록에서 레벨을 열 때(GameLevelManager::gotoLevelPage)와 같은
// 기준으로 고른다: GD Saved에 받아 둔 맵이면 그 객체, 아니면 데이터가 없는 "검색 결과" 종류의 레벨(GD가 화면을 열면서
// 받는다). Versus가 방금 받아 곧 목록에서 내리려던 맵이면 내리지 않고 그 객체를 넘긴다. ID가 int 범위 밖이면 nullptr.
GJGameLevel* levelForGdPage(int64_t levelID, std::string const& name);
// 해당 맵의 준비 작업(대기열 포함)을 취소한다.
void cancelMapPreparation(int64_t levelID);
// 현재 방의 선택된 맵에서 남은 음악/효과음을 건너뛴다. 레벨 데이터는 계속 받는다.
bool skipMapAudio(int64_t levelID);
// 방이나 선택된 맵(추첨)이 바뀌면 건너뛰기 선택을 해제한다.
bool mapAudioSkipped(int64_t levelID);
// 1.0.8: 받아 둔 맵을 음악 없이 하게 되는지와 그 이유. 노래가 하나라도 없으면 None 이 아니다:
// Skipped(플레이어가 음악 건너뛰기), Setting(Ranked의 Always Download Song 꺼짐), Unavailable(받지 못함).
// 다운로드가 끝난 맵(준비 완료)에서만 의미가 있다.
enum class MapSilence { None, Unavailable, Skipped, Setting };
MapSilence mapSilence(int64_t levelID);
// 그 이유를 한 줄로 (None 이면 빈 문자열).
std::string mapSilenceText(MapSilence silence);
// 배틀 화면에서 쓸 폰트/스프라이트를 미리 로드해 둔다.
void preloadBattleAssets();
// 메모리에 있거나 GD에 저장된 레벨 객체를 돌려준다(없으면 nullptr).
GJGameLevel* cachedLevel(int64_t levelID);
// v1.2.0: 맵 정보(버전, 좋아요, 길이 등)만 GD 검색으로 미리 받는다. 이미 받았거나 묻는 중인 ID는 다시 묻지 않는다.
void prefetchMapInfo(std::vector<int64_t> const& levelIDs);
// 레벨을 받았으면 그 레벨, 아니면 검색으로 받은 정보만 있는 레벨(업로드 시기는 비어 있음). 둘 다 없으면 nullptr.
GJGameLevel* mapInfoLevel(int64_t levelID);
// 맵의 플레이 시간 추정(초). 알 수 없으면 음수.
double mapPlaySeconds(int64_t levelID);
// 2인 모드 여부(1/0), 모르면 -1.
int mapTwoPlayer(int64_t levelID);
// GD에 저장된 이 맵의 로컬 최고 퍼센트. 플레이한 적 없으면 -1.
int mapLocalBest(int64_t levelID);
}
