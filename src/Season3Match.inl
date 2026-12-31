// 시즌 3 랭크 매치의 화면 조각 (VersusUI.cpp에 #include되는 조각): 매치 발견 연출의 격돌 장면(Season3FaceOff)과
// 맵 뽑기 판(Season3DrawBoard).

// 격돌 장면. 시즌 1의 매치 발견 연출(RankedClash)처럼 화면의 두 절반이 양쪽에서 날아와 톱니 모양으로 맞물리며 부딪친다:
// 금빛 이음선, rankedImpact의 링과 불꽃. 카드 자리에는 칼을 든 두 아이콘이 있어서, 평평한 땅을 일직선으로 달려와 부딪치고,
// 칼을 맞댄 채 얼굴을 들이밀고 서로를 노려본다. 왼쪽이 상대(붉은 쪽), 오른쪽이 나(푸른 쪽)이다. 시간표와 자세는
// FaceOff.hpp가 계산하고, 시각은 인트로(Season2Intro)가 넘겨준다.
class Season3FaceOff final : public CCNode {
    // 한쪽 편의 노드: 아이콘, 칼, 날아오는 절반과 그 안의 배경.
    struct Fighter {
        CCNode* body = nullptr;
        CCNode* blade = nullptr;
        CCNode* half = nullptr;
        CCNode* back = nullptr;
    };
    faceoff::Stage m_stage;
    CCPoint m_center;
    std::optional<CCPoint> m_from;
    std::optional<faceoff::Vec> m_cross;
    std::array<Fighter, 2> m_fighters;
    CCLayerColor* m_black = nullptr;
    CCNode* m_world = nullptr;
    CCNode* m_seam = nullptr;
    CCNode* m_spark = nullptr;

    Fighter& of(float side) { return m_fighters[side < 0.f ? 0 : 1]; }
    // 톱니의 i번째 이: 아래 끝과 위 끝.
    struct Tooth {
        CCPoint low, high;
    };
    int teeth() const { return static_cast<int>(std::ceil((m_stage.height + 90.f) / faceoff::kTooth)); }
    Tooth tooth(int i) const {
        float const y = -m_stage.height * faceoff::kContact - 45.f + static_cast<float>(i) * faceoff::kTooth,
                    bite = i % 2 ? -faceoff::kBite : faceoff::kBite;
        return {{bite, y}, {-bite, y + faceoff::kTooth}};
    }

    // 한쪽 절반: 안쪽 끝이 톱니 모양으로 잘린 색 바탕과 블럭 한 줄의 땅.
    void half(float side) {
        float const wide = m_stage.width / 2.f + 140.f, high = m_stage.height + 280.f, top = m_stage.floor();
        auto* stencil = CCDrawNode::create();
        for (int i = 0; i < teeth(); ++i) {
            auto const [low, up] = tooth(i);
            CCPoint left[] = {{-wide, low.y}, low, up, {-wide, up.y}}, right[] = {low, {wide, low.y}, {wide, up.y}, up};
            stencil->drawPolygon(side < 0.f ? left : right, 4, {1.f, 1.f, 1.f, 1.f}, 0.f, {1.f, 1.f, 1.f, 1.f});
        }
        auto* clip = CCClippingNode::create(stencil);
        m_world->addChild(clip, -10);
        auto* back = CCNode::create();
        clip->addChild(back);
        of(side).half = clip;
        of(side).back = back;
        // (이가 가운데를 넘고 경계가 밀려나는 만큼 안쪽으로 더 그린다)
        float const over = 2.f * (faceoff::kBite + faceoff::kFront * m_stage.k());
        auto* shade = CCLayerGradient::create(side < 0.f ? ccc4(196, 40, 32, 255) : ccc4(18, 92, 204, 255),
                                              side < 0.f ? ccc4(70, 10, 12, 255) : ccc4(5, 26, 78, 255), {-side, 0.f});
        shade->setContentSize({wide + over, high});
        shade->setPosition({side < 0.f ? -wide : -over, -high / 2.f});
        back->addChild(shade, 0);
        auto* ground = CCDrawNode::create();
        float const edge = side * wide, inner = -side * over, left = std::min(inner, edge),
                    right = std::max(inner, edge);
        CCPoint area[] = {{left, -high / 2.f}, {right, -high / 2.f}, {right, top}, {left, top}};
        ground->drawPolygon(area, 4, side < 0.f ? ccColor4F{.19f, .03f, .035f, 1.f} : ccColor4F{.02f, .065f, .2f, 1.f},
                            0.f, {0.f, 0.f, 0.f, 0.f});
        constexpr float kTile = 40.f;
        ccColor4F const line = side < 0.f ? ccColor4F{.42f, .08f, .08f, 1.f} : ccColor4F{.06f, .2f, .46f, 1.f};
        ground->drawSegment({left, top - kTile}, {right, top - kTile}, .6f, line);
        for (float x = -kTile / 2.f; x < wide; x += kTile)
            ground->drawSegment({side * x, top}, {side * x, top - kTile}, .6f, line);
        ground->drawSegment({left, top}, {right, top}, 1.f, {1.f, 1.f, 1.f, 1.f});
        back->addChild(ground, 1);
    }
    // 아이콘(플레이어의 모양, 색, 오라 그대로)과 그 편의 색 칼.
    void fighter(float side, PlayerProfile const& profile) {
        auto& it = of(side);
        it.body = CCNode::create();
        player(it.body, profile, {}, 1.f);
        m_world->addChild(it.body, 0);
        it.blade = CCNode::create();
        float const length = faceoff::kLength * m_stage.k();
        if (auto* sword = art::artSprite(side < 0.f ? "s3-sword-red.png" : "s3-sword-blue.png", length)) {
            sword->setAnchorPoint({.5f, faceoff::kGripAt});
            it.blade->addChild(sword);
        } else {
            auto* drawn = CCDrawNode::create();
            float const thick = length * .075f, tip = length * (1.f - faceoff::kGripAt);
            CCPoint blade[] = {{-thick, 0.f}, {thick, 0.f}, {thick, tip * .86f}, {0.f, tip}, {-thick, tip * .86f}};
            drawn->drawPolygon(blade, 5, side < 0.f ? ccColor4F{1.f, .48f, .45f, 1.f} : ccColor4F{.45f, .7f, 1.f, 1.f},
                               1.f, {0.f, 0.f, 0.f, 1.f});
            it.blade->addChild(drawn);
        }
        m_world->addChild(it.blade, 2);
    }
    // 두 절반이 맞물린 금빛 톱니 이음선 (시즌 1과 같은 굵기와 색). 부딪칠 때 나타난다.
    void seam() {
        m_seam = CCNode::create();
        m_seam->setVisible(false);
        for (int i = 0; i < teeth(); ++i) {
            auto const [low, up] = tooth(i);
            auto const delta = up - low;
            auto* piece = CCLayerColor::create(ccc4(255, 224, 153, 255), delta.getLength() + 1.f, 4.f);
            piece->ignoreAnchorPointForPosition(false);
            piece->setAnchorPoint({.5f, .5f});
            piece->setPosition((low + up) / 2.f);
            piece->setRotation(-std::atan2(delta.y, delta.x) * 180.f / faceoff::kPi);
            m_seam->addChild(piece);
        }
        m_world->addChild(m_seam, 1);
    }
    bool init(PlayerProfile const& own, PlayerProfile const& rival) {
        if (!CCNode::init()) return false;
        setID("season3-face-off"_spr);
        setVisible(false);
        auto const win = CCDirector::sharedDirector()->getWinSize();
        m_stage = faceoff::Stage::of(win.width, win.height);
        m_center = CCPoint{win.width / 2.f, win.height * faceoff::kContact};
        m_black = CCLayerColor::create(ccc4(3, 4, 8, 0));
        addChild(m_black, 0);
        m_world = CCNode::create();
        m_world->setPosition(m_center);
        addChild(m_world, 1);
        for (float side : {-1.f, 1.f}) {
            half(side);
            fighter(side, side == faceoff::kMine ? own : rival);
        }
        seam();
        m_spark = CCNode::create();
        addChild(m_spark, 2);
        return true;
    }

public:
    static Season3FaceOff* create(PlayerProfile const& own, PlayerProfile const& rival) {
        auto* node = new Season3FaceOff;
        if (node->init(own, rival)) {
            node->autorelease();
            return node;
        }
        delete node;
        return nullptr;
    }
    // 시각 t(인트로의 초)의 장면으로 맞춘다. start는 내 아이콘이 서 있던 화면 좌표로, 처음 부를 때 것만 쓴다.
    // 부딪친 프레임에만 true를 돌려준다.
    bool step(float t, CCPoint start) {
        if (!m_from) {
            m_from = start - m_center;
            setVisible(true);
        }
        m_black->setOpacity(static_cast<GLubyte>(255.f * faceoff::unit((t - faceoff::kIn) / faceoff::kInTime)));
        auto const view = faceoff::camera(m_stage, t);
        m_world->setPosition(m_center + CCPoint{0.f, view.y});
        m_world->setScale(view.zoom);
        // (내 아이콘은 라운지에서 보이던 자리와 크기에서 이어진다)
        faceoff::Vec const from{m_from->x / view.zoom, (m_from->y - view.y) / view.zoom};
        float const apart = faceoff::apart(m_stage, t), push = faceoff::push(m_stage, t), wide = faceoff::stretch(t);
        std::array<faceoff::Pose, 2> blades;
        for (float side : {-1.f, 1.f}) {
            auto& it = of(side);
            auto const body = faceoff::fighter(m_stage, side, t, side == faceoff::kMine ? &from : nullptr,
                                               faceoff::kHeldZoom / view.zoom);
            auto const blade = blades[side < 0.f ? 0 : 1] = faceoff::sword(m_stage, side, t, body);
            it.body->setPosition({body.x, body.y});
            it.body->setRotation(body.rotation);
            it.body->setScaleX(body.scale * (1.f + wide) * faceoff::facing(side, t));
            it.body->setScaleY(body.scale * (1.f - wide));
            it.blade->setPosition({blade.x, blade.y});
            it.blade->setRotation(blade.rotation);
            it.blade->setScale(blade.scale);
            it.half->setPosition({side * apart + push, 0.f});
            it.back->setPosition({-push, 0.f}); // (경계가 밀려도 배경은 제자리에 있다)
        }
        m_seam->setPositionX(push);
        if (t < faceoff::kClash) return false;
        // 링과 불꽃은 두 칼이 맞닿은 자리에서 튄다 (크기는 카메라와 상관없이 시즌 1과 같다).
        bool const first = !m_cross;
        if (first) m_cross = faceoff::crossing(blades[0], blades[1]);
        m_spark->setPosition(m_world->getPosition() + CCPoint{m_cross->x, m_cross->y} * view.zoom);
        if (!first) return false;
        m_seam->setVisible(true);
        rankedImpact(m_spark, {}, 95.f, .32f);
        return true;
    }
};

// 맵 뽑기 판의 크기 (좌표 단위).
namespace s3draw {
constexpr float kCardW = 128.f, kCardH = 88.f, kPitch = 137.f;
constexpr float kHeaderH = 32.f, kStripH = kCardH + 8.f, kBoardH = kHeaderH + kStripH + 8.f;
}

// 시즌 3의 맵 뽑기 판. 서버가 이미 정한 목록(match.candidates)을 룰렛처럼 돌려 뽑힌 맵(match.selectedMap)에서 멈춘다.
// 서버 시각을 기준으로 돌아서 두 사람이 같은 장면을 보고, 연출 때문에 늦게 열렸으면 그만큼만 늦게 돈다.
class Season3DrawBoard final : public CCNode {
    std::string m_draw;
    int64_t m_start = 0;
    int m_selected = 0, m_tick = -1;
    float m_soundRest = 0.f, m_middle = 0.f;
    bool m_revealed = false;
    // 카드 한 장 (dim: 뽑히지 않은 카드를 가리는 그림자, glow: 뽑힌 카드의 금빛).
    struct Card {
        CCNode* root = nullptr;
        CCLayerColor* dim = nullptr;
        CCLayerColor* glow = nullptr;
    };
    std::vector<Card> m_cards;
    std::string m_name;
    CCLabelBMFont* m_title = nullptr;
    CCLabelBMFont* m_hint = nullptr;
    float m_hintWidth = 100.f;

    // 카드: 난이도 얼굴, 맵 이름, 제작자, 별과 코인.
    Card build(CCNode* parent, LevelInfo const& level, ccColor3B plate) {
        using namespace s3draw;
        Card card;
        card.root = CCNode::create();
        card.root->setContentSize({kCardW, kCardH});
        card.root->setAnchorPoint({.5f, .5f});
        card.root->ignoreAnchorPointForPosition(false);
        parent->addChild(card.root);
        card.glow = CCLayerColor::create(ccc4(255, 210, 90, 0), kCardW + 6.f, kCardH + 6.f);
        card.glow->setPosition({-3.f, -3.f});
        card.root->addChild(card.glow, -1);
        auto* back = NineSlice::create("square02b_001.png");
        back->setContentSize({kCardW, kCardH});
        back->setPosition({kCardW / 2.f, kCardH / 2.f});
        back->setColor(plate);
        back->setOpacity(238);
        card.root->addChild(back, 0);
        if (auto* face = mapDifficulty(level)) {
            auto const size = face->getContentSize();
            face->setScale(std::min(30.f / std::max(1.f, size.height), 34.f / std::max(1.f, size.width)));
            face->setPosition({kCardW / 2.f, kCardH - 23.f});
            card.root->addChild(face, 1);
        }
        label(card.root, level.name.empty() ? "Unknown map" : level.name, {kCardW / 2.f, 37.f}, .36f, kCardW - 14.f)
            ->setZOrder(1);
        label(card.root, "by " + (level.creator.empty() ? std::string("Unknown") : level.creator),
              {kCardW / 2.f, 24.f}, .3f, kCardW - 16.f, ccc3(255, 214, 120), false, "goldFont.fnt")
            ->setZOrder(1);
        bool const coins = level.userCoins > 0;
        starRating(card.root, std::to_string(level.stars), {kCardW / 2.f - (coins ? 18.f : 0.f), 10.f}, .32f, 50.f);
        if (coins) mapCoinCount(card.root, level, {kCardW / 2.f + 22.f, 10.f}, .29f);
        card.dim = CCLayerColor::create(ccc4(0, 0, 0, 0), kCardW, kCardH);
        card.root->addChild(card.dim, 9);
        return card;
    }
    bool init(RankedMatch const& match, CCSize size, ccColor3B plate) {
        using namespace s3draw;
        if (!CCNode::init() || !match.selectedMap || match.candidates.size() < 2) return false;
        auto const at = std::find_if(match.candidates.begin(), match.candidates.end(),
                                     [&](LevelInfo const& level) { return level.id == match.selectedMap->id; });
        if (at == match.candidates.end()) return false;
        m_draw = match.drawId;
        m_selected = static_cast<int>(at - match.candidates.begin());
        m_name = match.selectedMap->name;
        m_start = std::max(match.selectedAt, Service::get().serverNow() - DRAW_LEAD_MS);
        setID("season3-draw-board"_spr);
        setContentSize(size);
        float const top = size.height, middle = size.width / 2.f;
        // (패널 왕관의 아래 끝이 가운데 위에 닿으므로 제목은 조금 내려 쓴다)
        m_title = label(this, "RANDOM MAP", {middle, top - 10.f}, .4f, size.width * .6f, ccc3(255, 220, 110));
        m_hintWidth = size.width - 30.f;
        m_hint = label(this, fmt::format("Rolling {} maps...", match.candidates.size()), {middle, top - 22.f}, .5f,
                       m_hintWidth, kIce, false, "chatFont.fnt");
        float const low = top - kHeaderH - kStripH;
        auto* slot = NineSlice::create("square02b_001.png");
        slot->setContentSize({size.width, kStripH});
        slot->setPosition({middle, low + kStripH / 2.f});
        slot->setColor(ccBLACK);
        slot->setOpacity(95);
        addChild(slot, 0);
        auto* clip = CCClippingNode::create();
        auto* stencil = CCLayerColor::create(ccc4(255, 255, 255, 255), size.width - 4.f, kStripH + 12.f);
        stencil->setPosition({2.f, low - 6.f});
        clip->setStencil(stencil);
        addChild(clip, 1);
        // 여섯 장이 안 되면 여섯 장이 넘도록 되풀이해 깐다 (넓은 화면에서도 띠가 비지 않게).
        size_t const count = match.candidates.size(), copies = count >= 6 ? 1 : (5 + count) / count;
        for (size_t i = 0; i < count * copies; ++i) m_cards.push_back(build(clip, match.candidates[i % count], plate));
        m_middle = middle;
        for (auto& card : m_cards) card.root->setPositionY(low + kStripH / 2.f);
        // 가운데를 가리키는 화살표 두 개.
        auto* marks = CCDrawNode::create();
        ccColor4F const gold{1.f, .84f, .36f, 1.f}, ink{.1f, .05f, .02f, 1.f};
        float const upper = low + kStripH + 1.f;
        CCPoint above[] = {{middle, upper - 8.f}, {middle + 6.5f, upper + 2.5f}, {middle - 6.5f, upper + 2.5f}};
        CCPoint below[] = {{middle - 6.5f, low - 3.5f}, {middle + 6.5f, low - 3.5f}, {middle, low + 7.f}};
        marks->drawPolygon(above, 3, gold, .8f, ink);
        marks->drawPolygon(below, 3, gold, .8f, ink);
        addChild(marks, 3);
        scheduleUpdate();
        update(0.f);
        return true;
    }
    int64_t elapsed() const { return Service::get().serverNow() - m_start; }
    // 멈춘 순간: 뽑힌 카드가 커지며 금빛으로 빛나고 나머지는 어두워진다.
    void reveal() {
        m_revealed = true;
        audio::playBuiltin("gold01.ogg");
        m_title->setString("MAP DRAWN");
        m_hint->setString(fmt::format("{} is played!", m_name.empty() ? std::string("This map") : m_name).c_str());
        m_hint->limitLabelWidth(m_hintWidth, .5f, .25f);
        m_hint->setColor(ccc3(255, 220, 110));
        for (int i = 0; i < static_cast<int>(m_cards.size()); ++i) {
            auto& card = m_cards[i];
            if (i != m_selected) {
                card.dim->runAction(CCFadeTo::create(.2f, 140));
                continue;
            }
            card.root->setZOrder(5);
            card.root->runAction(CCSequence::create(CCEaseSineOut::create(CCScaleTo::create(.12f, 1.12f)),
                                                    CCEaseSineInOut::create(CCScaleTo::create(.18f, 1.05f)), nullptr));
            card.glow->setOpacity(190);
            card.glow->runAction(CCRepeatForever::create(
                CCSequence::create(CCFadeTo::create(.35f, 90), CCFadeTo::create(.35f, 190), nullptr)));
        }
    }

public:
    // match: 맵이 뽑힌 매치 (목록에 두 장 이상), plate: 카드 배경색.
    static Season3DrawBoard* create(RankedMatch const& match, CCSize size, ccColor3B plate) {
        auto* node = new Season3DrawBoard;
        if (node->init(match, size, plate)) {
            node->autorelease();
            return node;
        }
        delete node;
        return nullptr;
    }
    bool same(RankedMatch const& match) const { return match.drawId == m_draw; }
    bool done() const { return elapsed() >= DRAW_END_MS; }
    // 매 프레임: 서버 시각으로 카드 위치를 정하고, 칸이 넘어갈 때마다 소리를 낸다.
    void update(float dt) override {
        double const position = roulettePosition(static_cast<int>(m_cards.size()), m_selected, elapsed());
        double const count = static_cast<double>(m_cards.size());
        for (size_t i = 0; i < m_cards.size(); ++i) {
            double offset = std::fmod(static_cast<double>(i) - position, count);
            if (offset < -count / 2.) offset += count;
            if (offset > count / 2.) offset -= count;
            float const x = static_cast<float>(offset) * s3draw::kPitch;
            m_cards[i].root->setPositionX(m_middle + x);
            m_cards[i].root->setVisible(std::abs(x) < m_middle + s3draw::kCardW);
        }
        m_soundRest = std::max(0.f, m_soundRest - dt);
        int const tick = static_cast<int>(position + .5);
        if (m_tick >= 0 && tick != m_tick && m_soundRest <= 0.f && !m_revealed) {
            audio::playBuiltin("counter003.ogg");
            m_soundRest = .06f;
        }
        m_tick = tick;
        if (!m_revealed && elapsed() >= DRAW_LEAD_MS + DRAW_SPIN_MS) reveal();
    }
};
