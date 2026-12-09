#include "screens/PlaceholderScreen.h"
#include "screens/StartupScreen.h"
#include "engine/ScoreSystem.h"
#include "engine/SaveManager.h"
#include "engine/GameFonts.h"
#include "engine/GameSettings.h"
#include <iostream>
#include <fstream>
#include <cmath>

using namespace std;

namespace {
    inline float phMin(float a, float b) { return (a < b) ? a : b; }
    inline float phMax(float a, float b) { return (a > b) ? a : b; }
    inline float phClamp(float v, float lo, float hi) { return (v < lo) ? lo : ((v > hi) ? hi : v); }
    inline float phAbs(float a) { return (a < 0.0f) ? -a : a; }
    inline bool phFileExists(const std::string& path)
    {
        std::ifstream f(path.c_str());
        return f.good();
    }

    std::string formatScoreCommas(int val) {
        std::string s = std::to_string(val);
        if (s.size() <= 3) return s;
        std::string out;
        int count = 0;
        for (int i = static_cast<int>(s.size()) - 1; i >= 0; --i) {
            if (count > 0 && count % 3 == 0 && s[i] != '-') {
                out = "," + out;
            }
            out = s[i] + out;
            ++count;
        }
        return out;
    }

    std::string formatDurationMMSS(int totalSec) {
        if (totalSec < 0) totalSec = 0;
        int mins = totalSec / 60;
        int secs = totalSec % 60;
        std::string mStr = (mins < 10 ? "0" : "") + std::to_string(mins);
        std::string sStr = (secs < 10 ? "0" : "") + std::to_string(secs);
        return mStr + ":" + sStr;
    }
}

PlaceholderScreen::PlaceholderScreen(const std::string& title)
    : m_title(title)
    , m_windowSize(static_cast<float>(GameFonts::UI_WINDOW_WIDTH), static_cast<float>(GameFonts::UI_WINDOW_HEIGHT))
    , m_mousePos(-1000.0f, -1000.0f)
    , m_bgSprite(nullptr)
    , m_hasBgTexture(false)
    , m_fontLoaded(false)
    , m_panelX(0.0f), m_panelY(0.0f), m_panelW(780.0f), m_panelH(420.0f), m_panelR(26.0f)
    , m_btnX(0.0f), m_btnY(0.0f), m_btnW(360.0f), m_btnH(60.0f)
    , m_btnHovered(false)
    , m_btnPressed(false)
    , m_nextScreen(ScreenID::NONE)
    , m_returnScreenId(ScreenID::MAIN_MENU)
    , m_settingsStatus("")
    , m_titleText(nullptr), m_comingText(nullptr), m_bodyText(nullptr), m_btnText(nullptr)
    , m_notImplementedMode(false)
    , m_pendingActId(1)
    , m_pendingLabel("")
    , m_lbCount(0)
    , m_lbAnimTime(0.0f)
    , m_lbScrollY(0.0f)
    , m_lbTargetScrollY(0.0f)
    , m_lbAutoPhase(0.0f)
    , m_lbManualCooldown(0.0f)
    , m_lbDraggingBar(false)
{
    m_solidBackground.setFillColor(sf::Color(10, 13, 28));
    initEmbers();

    loadFont("");
    if (isSettingsMode()) {
        loadBackground("result_screen.jpg");
    } else if (isLeaderboardMode()) {
        loadBackground("main_menu_bg.jpg");
    }
    updateLayout(m_windowSize.x, m_windowSize.y);
}

PlaceholderScreen::~PlaceholderScreen() {
    destroyTexts();
    delete m_bgSprite;
}

bool PlaceholderScreen::isSettingsMode() const {
    return (m_title == "SETTINGS") && !m_notImplementedMode;
}

bool PlaceholderScreen::isLeaderboardMode() const {
    return (m_title == "LEADERBOARD") && !m_notImplementedMode;
}

void PlaceholderScreen::initEmbers() {
    for (int i = 0; i < EMBER_COUNT; ++i) {
        float fx = static_cast<float>((i * 73 + 29) % 100) / 100.0f;
        float fy = static_cast<float>((i * 41 + 13) % 100) / 100.0f;
        m_embers[i].x = fx * m_windowSize.x;
        m_embers[i].y = fy * m_windowSize.y;
        m_embers[i].vy = 14.0f + static_cast<float>((i * 19) % 26);
        m_embers[i].vx = static_cast<float>(((i * 31) % 21) - 10) * 0.6f;
        m_embers[i].radius = 1.6f + static_cast<float>(i % 4) * 0.8f;
        m_embers[i].phase = static_cast<float>(i) * 0.77f;
        m_embers[i].gold = (i % 3 != 0);
    }
}

void PlaceholderScreen::getLeaderboardViewport(float& clipX, float& clipY, float& clipW, float& clipH) const {
    const float padX = 32.0f;
    clipX = m_panelX + padX;
    clipY = m_panelY + 62.0f;
    clipW = m_panelW - padX * 2.0f - 22.0f;
    clipH = m_panelH - 166.0f;
    if (clipH < 120.0f) clipH = 120.0f;
}

float PlaceholderScreen::getLeaderboardMaxScroll() const {
    float cx, cy, cw, ch;
    getLeaderboardViewport(cx, cy, cw, ch);
    const float rowH = 66.0f;
    const float rowGap = 10.0f;
    const float totalContentH = 10.0f + MAX_LEADERBOARD_ENTRIES * rowH + (MAX_LEADERBOARD_ENTRIES - 1) * rowGap + 14.0f;
    return phMax(0.0f, totalContentH - ch);
}

void PlaceholderScreen::destroyTexts() {
    delete m_titleText;  m_titleText  = nullptr;
    delete m_comingText; m_comingText = nullptr;
    delete m_bodyText;   m_bodyText   = nullptr;
    delete m_btnText;    m_btnText    = nullptr;
}

bool PlaceholderScreen::loadFont(const std::string& fontPath) {
    if (!fontPath.empty() && phFileExists(fontPath) && m_font.loadFromFile(fontPath))
        m_fontLoaded = true;

    if (!m_fontLoaded) {
        const char* fallbacks[] = {
            "assets/Fonts/SuperShiny-0v0rG.ttf", "SuperShiny-0v0rG.ttf",
            "../assets/Fonts/SuperShiny-0v0rG.ttf", "../../assets/Fonts/SuperShiny-0v0rG.ttf",
            "assets/font.ttf", "arial.ttf",
            "C:/Windows/Fonts/segoeui.ttf", "C:/Windows/Fonts/arial.ttf"
        };
        for (const char* path : fallbacks) {
            if (phFileExists(path) && m_font.loadFromFile(path)) {
                m_fontLoaded = true;
                break;
            }
        }
    }

    if (!m_fontLoaded) {
        cerr << "[PlaceholderScreen] Warning: no font could be loaded." << endl;
        return false;
    }

    const sf::Font* bodyFont = GameFonts::manlineSlabsFont();
    const sf::Font& body = (bodyFont != nullptr) ? *bodyFont : m_font;
    const sf::Font* gartuxFont = GameFonts::gartuxGridFont();
    const sf::Font& btnFont = (gartuxFont != nullptr) ? *gartuxFont : body;

    destroyTexts();

    unsigned int titleSz = isLeaderboardMode() ? GameFonts::scaleFont(64) : GameFonts::scaleFont(38);
    m_titleText = new sf::Text(m_title, m_font, titleSz);
    m_titleText->setStyle(sf::Text::Bold);
    m_titleText->setFillColor(sf::Color(250, 156, 223));
    m_titleText->setOutlineThickness(isLeaderboardMode() ? 2.5f : 1.5f);
    m_titleText->setOutlineColor(sf::Color(95, 30, 95, 220));

    const char* subStr = "COMING SOON";
    unsigned int subSz = 28u;
    if (isSettingsMode()) {
        subStr = "VAULT SYSTEM PREFERENCES";
        subSz = 20u;
    } else if (isLeaderboardMode()) {
        subStr = "TOP 10 ENDLESS VAULT BREAKERS";
        subSz = 18u;
    }
    m_comingText = new sf::Text(subStr, body, GameFonts::scaleFont(subSz));
    if (isLeaderboardMode()) {
        m_comingText->setStyle(sf::Text::Bold);
        m_comingText->setLetterSpacing(3.2f);
    }
    m_comingText->setFillColor(sf::Color(245, 200, 90, 245));

    m_bodyText = new sf::Text("This vault wing is still under construction.", body, GameFonts::scaleFont(18));
    m_bodyText->setFillColor(sf::Color(200, 210, 238, 220));

    m_btnText = new sf::Text("BACK TO MENU", btnFont, GameFonts::scaleFont(19));
    m_btnText->setStyle(sf::Text::Bold);
    m_btnText->setFillColor(sf::Color(245, 240, 252, 245));

    updateLayout(m_windowSize.x, m_windowSize.y);
    return true;
}

bool PlaceholderScreen::loadBackground(const std::string& texturePath) {
    std::string candidates[5] = {
        texturePath,
        "assets/Backgrounds/" + texturePath,
        "../assets/Backgrounds/" + texturePath,
        "../../assets/Backgrounds/" + texturePath,
        "assets/images/" + texturePath
    };

    for (int i = 0; i < 5; ++i) {
        if (phFileExists(candidates[i]) && m_bgTexture.loadFromFile(candidates[i])) {
            m_bgTexture.setSmooth(true);
            delete m_bgSprite;
            m_bgSprite = new sf::Sprite(m_bgTexture);
            m_hasBgTexture = true;
            updateBackgroundCover();
            return true;
        }
    }

    m_hasBgTexture = false;
    return false;
}

void PlaceholderScreen::updateBackgroundCover() {
    if (!m_hasBgTexture || m_bgSprite == nullptr) return;

    sf::Vector2u texSize = m_bgTexture.getSize();
    if (texSize.x == 0 || texSize.y == 0) return;

    float scale = phMax(m_windowSize.x / (float)texSize.x,
                        m_windowSize.y / (float)texSize.y);
    m_bgSprite->setScale(scale, scale);
    m_bgSprite->setPosition((m_windowSize.x - (float)texSize.x * scale) * 0.5f,
                            (m_windowSize.y - (float)texSize.y * scale) * 0.5f);
}

void PlaceholderScreen::updateLayout(float windowWidth, float windowHeight) {
    m_windowSize = sf::Vector2f(windowWidth, windowHeight);

    m_solidBackground.setSize(m_windowSize);
    m_solidBackground.setPosition(0.0f, 0.0f);
    updateBackgroundCover();

    if (isSettingsMode()) {
        m_panelW = phMin(920.0f, windowWidth - 80.0f);
        m_panelH = phMin(680.0f, windowHeight - 80.0f);
        m_panelX = (windowWidth - m_panelW) * 0.5f;
        m_panelY = (windowHeight - m_panelH) * 0.5f;
    } else if (isLeaderboardMode()) {
        m_panelW = phMin(1100.0f, windowWidth - 100.0f);
        m_panelH = phMin(685.0f, windowHeight - 178.0f);
        m_panelX = (windowWidth - m_panelW) * 0.5f;
        m_panelY = phMax(136.0f, (windowHeight - m_panelH) * 0.5f + 56.0f);
    } else {
        m_panelW = phMin(780.0f, windowWidth - 80.0f);
        m_panelH = phMin(420.0f, windowHeight - 120.0f);
        m_panelX = (windowWidth - m_panelW) * 0.5f;
        m_panelY = (windowHeight - m_panelH) * 0.5f;
    }

    sf::Color panelTopCol = isLeaderboardMode() ? sf::Color(20, 24, 48, 195) : sf::Color(30, 35, 60, 170);
    sf::Color panelBotCol = isLeaderboardMode() ? sf::Color(14, 17, 36, 212) : sf::Color(22, 26, 48, 185);
    UIProcedural::buildRoundedRectangle(m_panelBodyVA, m_panelX, m_panelY,
                                        m_panelW, m_panelH, m_panelR,
                                        panelTopCol, panelBotCol, 12);
    UIProcedural::buildRoundedRectangleOutline(m_panelOutlineVA, m_panelX, m_panelY,
                                               m_panelW, m_panelH, m_panelR, 2.0f,
                                               sf::Color(245, 200, 90, 165),
                                               sf::Color(250, 156, 223, 145), 12);

    m_btnW = phMin(isLeaderboardMode() ? 340.0f : 360.0f, m_panelW - 120.0f);
    m_btnH = (isSettingsMode() || isLeaderboardMode()) ? 52.0f : 60.0f;
    m_btnX = m_panelX + (m_panelW - m_btnW) * 0.5f;
    if (isLeaderboardMode()) {
        m_btnY = m_panelY + m_panelH - 68.0f;
    } else if (isSettingsMode()) {
        m_btnY = m_panelY + m_panelH - 76.0f;
    } else {
        m_btnY = m_panelY + m_panelH - 96.0f;
    }
    rebuildButton();

    if (!m_fontLoaded) return;

    auto placeCenter = [](sf::Text* txt, float cx, float topY) {
        if (txt == nullptr) return;
        sf::FloatRect b = txt->getLocalBounds();
        txt->setOrigin(b.left + b.width * 0.5f, b.top);
        txt->setPosition(cx, topY);
    };

    if (isSettingsMode()) {
        placeCenter(m_titleText,  windowWidth * 0.5f, m_panelY + 26.0f);
        placeCenter(m_comingText, windowWidth * 0.5f, m_panelY + 80.0f);
    } else if (isLeaderboardMode()) {
        placeCenter(m_titleText,  windowWidth * 0.5f, 18.0f);
        placeCenter(m_comingText, windowWidth * 0.5f, 102.0f);
    } else {
        placeCenter(m_titleText,  windowWidth * 0.5f, m_panelY + 46.0f);
        placeCenter(m_comingText, windowWidth * 0.5f, m_panelY + 132.0f);
        placeCenter(m_bodyText,   windowWidth * 0.5f, m_panelY + 188.0f);
    }

    if (m_btnText != nullptr) {
        sf::FloatRect b = m_btnText->getLocalBounds();
        m_btnText->setOrigin(b.left + b.width * 0.5f, b.top + b.height * 0.5f);
        m_btnText->setPosition(m_btnX + m_btnW * 0.5f, m_btnY + m_btnH * 0.5f);
    }
}

void PlaceholderScreen::rebuildButton() {
    float inset = m_btnPressed ? 2.0f : 0.0f;
    float x = m_btnX + inset;
    float y = m_btnY + inset;
    float w = m_btnW - inset * 2.0f;
    float h = m_btnH - inset * 2.0f;
    float r = h * 0.5f;

    sf::Color normalL(140, 66, 157);
    sf::Color normalR(211, 100, 197);
    sf::Color hoverL(170, 85, 192);
    sf::Color hoverR(235, 125, 222);

    float t = m_btnHovered ? 1.0f : 0.0f;
    sf::Color fillL = UIProcedural::lerpColor(normalL, hoverL, t);
    sf::Color fillR = UIProcedural::lerpColor(normalR, hoverR, t);
    UIProcedural::buildRoundedRectangle(m_btnBodyVA, x, y, w, h, r, fillL, fillR, 14);

    sf::Color outlineNormal(255, 235, 248, 90);
    sf::Color outlineHover(255, 240, 250, 240);
    sf::Color outlineCol = UIProcedural::lerpColor(outlineNormal, outlineHover, t);
    UIProcedural::buildRoundedRectangleOutline(m_btnOutlineVA, x, y, w, h, r,
                                               2.0f + t, outlineCol, outlineCol, 14);
}

void PlaceholderScreen::setNotImplemented(int actId, const std::string& label) {
    m_notImplementedMode = true;
    m_pendingActId = actId;
    m_pendingLabel = label;
}

void PlaceholderScreen::setReturnScreen(int screenId) {
    m_returnScreenId = screenId;
}

void PlaceholderScreen::goBack() {
    if (m_notImplementedMode) {
        m_nextScreen = ScreenID::CAMPAIGN_MAP;
    } else {
        m_nextScreen = m_returnScreenId;
        m_returnScreenId = ScreenID::MAIN_MENU;
    }
}

void PlaceholderScreen::update(float dt) {
    if (m_btnText != nullptr) {
        m_btnText->setPosition(m_btnX + m_btnW * 0.5f, m_btnY + m_btnH * 0.5f);
    }

    if (isLeaderboardMode()) {
        m_lbAnimTime += dt;

        // Float ambient golden/pink vault embers gently upward
        for (int i = 0; i < EMBER_COUNT; ++i) {
            m_embers[i].y -= m_embers[i].vy * dt;
            m_embers[i].x += (m_embers[i].vx + std::sin(m_lbAnimTime * 1.3f + m_embers[i].phase) * 9.0f) * dt;
            if (m_embers[i].y < -12.0f) {
                m_embers[i].y = m_windowSize.y + 12.0f;
                m_embers[i].x = static_cast<float>((i * 89 + static_cast<int>(m_lbAnimTime * 37.0f)) % static_cast<int>(phMax(100.0f, m_windowSize.x)));
            }
            if (m_embers[i].x < -12.0f) m_embers[i].x = m_windowSize.x + 12.0f;
            if (m_embers[i].x > m_windowSize.x + 12.0f) m_embers[i].x = -12.0f;
        }

        float clipX, clipY, clipW, clipH;
        getLeaderboardViewport(clipX, clipY, clipW, clipH);
        float maxScroll = getLeaderboardMaxScroll();
        bool mouseInList = (m_mousePos.x >= clipX && m_mousePos.x <= clipX + clipW &&
                            m_mousePos.y >= clipY && m_mousePos.y <= clipY + clipH);

        if (m_lbManualCooldown > 0.0f) {
            m_lbManualCooldown -= dt;
            if (m_lbManualCooldown <= 0.0f && maxScroll > 1.0f) {
                // Sync auto-glide phase to current scroll ratio so resume is seamless
                float r = phClamp(m_lbTargetScrollY / maxScroll, 0.0f, 1.0f);
                float p = std::acos(phClamp(1.0f - 2.0f * r, -1.0f, 1.0f)) / 3.14159265f;
                m_lbAutoPhase = 1.8f + p * 5.0f;
            }
        } else if (!m_lbDraggingBar && !mouseInList && maxScroll > 1.0f && m_lbAnimTime > 1.3f) {
            const float cycleDur = 14.0f;
            m_lbAutoPhase += dt;
            while (m_lbAutoPhase >= cycleDur) m_lbAutoPhase -= cycleDur;

            float ratio = 0.0f;
            if (m_lbAutoPhase < 1.8f) {
                ratio = 0.0f;
            } else if (m_lbAutoPhase < 6.8f) {
                float p = (m_lbAutoPhase - 1.8f) / 5.0f;
                ratio = 0.5f - 0.5f * std::cos(3.14159265f * p);
            } else if (m_lbAutoPhase < 8.8f) {
                ratio = 1.0f;
            } else if (m_lbAutoPhase < 13.8f) {
                float p = (m_lbAutoPhase - 8.8f) / 5.0f;
                ratio = 0.5f + 0.5f * std::cos(3.14159265f * p);
            } else {
                ratio = 0.0f;
            }
            m_lbTargetScrollY = ratio * maxScroll;
        }

        m_lbTargetScrollY = phClamp(m_lbTargetScrollY, 0.0f, maxScroll);
        m_lbScrollY += (m_lbTargetScrollY - m_lbScrollY) * phMin(1.0f, dt * 8.5f);
    }
}

void PlaceholderScreen::handleEvent(const sf::Event& event, const sf::RenderWindow& window) {
    if (event.type == sf::Event::MouseMoved) {
        sf::Vector2f mp = window.mapPixelToCoords(sf::Vector2i(event.mouseMove.x, event.mouseMove.y));
        m_mousePos = mp;

        if (isLeaderboardMode() && m_lbDraggingBar) {
            float clipX, clipY, clipW, clipH;
            getLeaderboardViewport(clipX, clipY, clipW, clipH);
            float maxScroll = getLeaderboardMaxScroll();
            float ratio = phClamp((mp.y - clipY) / phMax(1.0f, clipH), 0.0f, 1.0f);
            m_lbTargetScrollY = ratio * maxScroll;
            m_lbManualCooldown = 4.5f;
        }

        bool inside = (mp.x >= m_btnX && mp.x <= m_btnX + m_btnW &&
                       mp.y >= m_btnY && mp.y <= m_btnY + m_btnH);
        if (inside != m_btnHovered) {
            m_btnHovered = inside;
            rebuildButton();
        }
    }
    else if (event.type == sf::Event::MouseWheelScrolled) {
        if (isLeaderboardMode()) {
            float maxScroll = getLeaderboardMaxScroll();
            m_lbTargetScrollY = phClamp(m_lbTargetScrollY - event.mouseWheelScroll.delta * 70.0f, 0.0f, maxScroll);
            m_lbManualCooldown = 4.5f;
        }
    }
    else if (event.type == sf::Event::MouseButtonPressed) {
        if (event.mouseButton.button == sf::Mouse::Left) {
            sf::Vector2f mp = window.mapPixelToCoords(sf::Vector2i(event.mouseButton.x, event.mouseButton.y));
            if (isLeaderboardMode()) {
                float clipX, clipY, clipW, clipH;
                getLeaderboardViewport(clipX, clipY, clipW, clipH);
                float maxScroll = getLeaderboardMaxScroll();
                float trackX = clipX + clipW + 10.0f;
                if (maxScroll > 1.0f &&
                    mp.x >= trackX - 8.0f && mp.x <= trackX + 18.0f &&
                    mp.y >= clipY && mp.y <= clipY + clipH) {
                    m_lbDraggingBar = true;
                    float ratio = phClamp((mp.y - clipY) / phMax(1.0f, clipH), 0.0f, 1.0f);
                    m_lbTargetScrollY = ratio * maxScroll;
                    m_lbManualCooldown = 4.5f;
                    return;
                }
            }
            if (isSettingsMode() && handleSettingsClick(mp.x, mp.y)) {
                return;
            }
            m_btnPressed = (mp.x >= m_btnX && mp.x <= m_btnX + m_btnW &&
                            mp.y >= m_btnY && mp.y <= m_btnY + m_btnH);
            rebuildButton();
        }
    }
    else if (event.type == sf::Event::MouseButtonReleased) {
        if (event.mouseButton.button == sf::Mouse::Left) {
            m_lbDraggingBar = false;
            sf::Vector2f mp = window.mapPixelToCoords(sf::Vector2i(event.mouseButton.x, event.mouseButton.y));
            bool inside = (mp.x >= m_btnX && mp.x <= m_btnX + m_btnW &&
                           mp.y >= m_btnY && mp.y <= m_btnY + m_btnH);
            bool wasPressed = m_btnPressed;
            m_btnPressed = false;
            rebuildButton();
            if (wasPressed && inside) {
                goBack();
            }
        }
    }
    else if (event.type == sf::Event::KeyPressed) {
        if (isLeaderboardMode()) {
            float maxScroll = getLeaderboardMaxScroll();
            if (event.key.code == sf::Keyboard::Up || event.key.code == sf::Keyboard::W) {
                m_lbTargetScrollY = phClamp(m_lbTargetScrollY - 76.0f, 0.0f, maxScroll);
                m_lbManualCooldown = 4.5f;
                return;
            }
            if (event.key.code == sf::Keyboard::Down || event.key.code == sf::Keyboard::S) {
                m_lbTargetScrollY = phClamp(m_lbTargetScrollY + 76.0f, 0.0f, maxScroll);
                m_lbManualCooldown = 4.5f;
                return;
            }
            if (event.key.code == sf::Keyboard::Home) {
                m_lbTargetScrollY = 0.0f;
                m_lbManualCooldown = 4.5f;
                return;
            }
            if (event.key.code == sf::Keyboard::End) {
                m_lbTargetScrollY = maxScroll;
                m_lbManualCooldown = 4.5f;
                return;
            }
        }
        if (event.key.code == sf::Keyboard::Escape ||
            event.key.code == sf::Keyboard::Return ||
            event.key.code == sf::Keyboard::BackSpace) {
            goBack();
        }
    }
}

int PlaceholderScreen::getNextScreen() const {
    return m_nextScreen;
}

void PlaceholderScreen::resetNextScreen() {
    m_nextScreen = ScreenID::NONE;
}

void PlaceholderScreen::onEnter() {
    m_nextScreen = ScreenID::NONE;
    m_btnHovered = false;
    m_btnPressed = false;
    m_lbDraggingBar = false;
    m_mousePos = sf::Vector2f(-1000.0f, -1000.0f);
    rebuildButton();

    if (isLeaderboardMode()) {
        ScoreSystem sc;
        sc.loadLeaderboard("leaderboard.txt");
        int cnt = sc.getLeaderboardCount();
        if (cnt > MAX_LEADERBOARD_ENTRIES) cnt = MAX_LEADERBOARD_ENTRIES;
        m_lbCount = cnt;
        for (int i = 0; i < cnt; ++i) {
            const LeaderboardEntry* e = sc.getLeaderboardEntry(i);
            if (e != nullptr) {
                m_lbEntries[i] = *e;
            }
        }
        m_lbAnimTime = 0.0f;
        m_lbScrollY = 0.0f;
        m_lbTargetScrollY = 0.0f;
        m_lbAutoPhase = 0.0f;
        m_lbManualCooldown = 0.0f;
        updateLayout(m_windowSize.x, m_windowSize.y);
    }
}

bool PlaceholderScreen::handleSettingsClick(float mx, float my) {
    GameSettings& gs = GameSettings::get();
    const float padX = 44.0f;
    const float contentX = m_panelX + padX;
    const float contentW = m_panelW - padX * 2.0f;
    const float rowH = 54.0f;
    const float rowGap = 8.0f;
    const float rightEdge = contentX + contentW - 16.0f;
    const float pillH = 32.0f;

    auto hitRect = [&](float x, float y, float w, float h) -> bool {
        return (mx >= x && mx <= x + w && my >= y && my <= y + h);
    };

    float y = m_panelY + 124.0f + 24.0f;
    // Row 1: Master Music
    {
        float py = y + (rowH - pillH) * 0.5f;
        float offW = 64.0f, onW = 64.0f, stepW = 34.0f, barW = 110.0f;
        float xOff = rightEdge - offW;
        float xOn = xOff - 8.0f - onW;
        float xPlus = xOn - 16.0f - stepW;
        float xBar = xPlus - 8.0f - barW;
        float xMinus = xBar - 8.0f - stepW;

        if (hitRect(xMinus, py, stepW, pillH)) {
            gs.musicVolume -= 10;
            gs.save();
            m_settingsStatus = "Music Volume: " + std::to_string(gs.musicVolume) + "%";
            return true;
        }
        if (hitRect(xBar, py, barW, pillH)) {
            float ratio = phClamp((mx - xBar) / barW, 0.0f, 1.0f);
            gs.musicVolume = static_cast<int>(ratio * 100.0f + 0.5f);
            gs.save();
            m_settingsStatus = "Music Volume: " + std::to_string(gs.musicVolume) + "%";
            return true;
        }
        if (hitRect(xPlus, py, stepW, pillH)) {
            gs.musicVolume += 10;
            gs.save();
            m_settingsStatus = "Music Volume: " + std::to_string(gs.musicVolume) + "%";
            return true;
        }
        if (hitRect(xOn, py, onW, pillH)) {
            gs.musicEnabled = true;
            gs.save();
            m_settingsStatus = "Master Music: ON";
            return true;
        }
        if (hitRect(xOff, py, offW, pillH)) {
            gs.musicEnabled = false;
            gs.save();
            m_settingsStatus = "Master Music: OFF";
            return true;
        }
    }
    y += rowH + rowGap;

    // Row 2: Sound Effects
    {
        float py = y + (rowH - pillH) * 0.5f;
        float pillW = 64.0f;
        if (hitRect(rightEdge - pillW * 2.0f - 8.0f, py, pillW, pillH)) {
            gs.sfxEnabled = true;
            gs.save();
            m_settingsStatus = "Sound Effects: ON";
            return true;
        }
        if (hitRect(rightEdge - pillW, py, pillW, pillH)) {
            gs.sfxEnabled = false;
            gs.save();
            m_settingsStatus = "Sound Effects: OFF";
            return true;
        }
    }
    y += rowH + 16.0f + 24.0f;

    // Row 3: Default Animation Speed
    {
        float py = y + (rowH - pillH) * 0.5f;
        const float speedVals[4] = { 0.5f, 1.0f, 2.0f, 3.0f };
        const char* speedLbls[4] = { "0.5x", "1.0x", "2.0x", "3.0x" };
        const float pillW = 62.0f;
        const float gap = 8.0f;
        float startX = rightEdge - (pillW * 4.0f + gap * 3.0f);
        for (int i = 0; i < 4; ++i) {
            if (hitRect(startX + i * (pillW + gap), py, pillW, pillH)) {
                gs.defaultAnimSpeed = speedVals[i];
                gs.save();
                m_settingsStatus = std::string("Default Animation Speed: ") + speedLbls[i];
                return true;
            }
        }
    }
    y += rowH + rowGap;

    // Row 4: Colorblind Badges
    {
        float py = y + (rowH - pillH) * 0.5f;
        float pillW = 64.0f;
        if (hitRect(rightEdge - pillW * 2.0f - 8.0f, py, pillW, pillH)) {
            gs.colorblindBadges = true;
            gs.save();
            m_settingsStatus = "Colorblind Badges: ON";
            return true;
        }
        if (hitRect(rightEdge - pillW, py, pillW, pillH)) {
            gs.colorblindBadges = false;
            gs.save();
            m_settingsStatus = "Colorblind Badges: OFF";
            return true;
        }
    }
    y += rowH + rowGap;

    // Row 5: Node Hover Tooltips
    {
        float py = y + (rowH - pillH) * 0.5f;
        float pillW = 64.0f;
        if (hitRect(rightEdge - pillW * 2.0f - 8.0f, py, pillW, pillH)) {
            gs.showTooltips = true;
            gs.save();
            m_settingsStatus = "Node Hover Tooltips: ON";
            return true;
        }
        if (hitRect(rightEdge - pillW, py, pillW, pillH)) {
            gs.showTooltips = false;
            gs.save();
            m_settingsStatus = "Node Hover Tooltips: OFF";
            return true;
        }
    }
    y += rowH + 16.0f + 24.0f;

    // Row 6: Unlock All Levels & Reset Save Data
    {
        float py = y + (rowH - pillH) * 0.5f;
        float resetW = 196.0f;
        float unlockW = 152.0f;
        float xReset = rightEdge - resetW;
        float xUnlock = xReset - 12.0f - unlockW;
        if (hitRect(xUnlock, py, unlockW, pillH)) {
            gs.unlockAllLevels = !gs.unlockAllLevels;
            gs.saveResetPending = true;
            gs.save();
            m_settingsStatus = std::string("Unlock All Levels: ") + (gs.unlockAllLevels ? "ON" : "OFF");
            return true;
        }
        if (hitRect(xReset, py, resetW, pillH)) {
            SaveManager sm;
            GameSaveData freshData;
            AVLTree emptyTree;
            MaxHeap emptyHeap;
            sm.saveGame("vault_save.txt", freshData, emptyTree, emptyHeap);
            gs.unlockAllLevels = false;
            gs.saveResetPending = true;
            gs.save();
            m_settingsStatus = "Save data reset to default!";
            return true;
        }
    }
    return false;
}

void PlaceholderScreen::drawSettingsContent(sf::RenderWindow& window) {
    const GameSettings& gs = GameSettings::get();
    const sf::Font* subPtr = GameFonts::manlineSlabsFont();
    const sf::Font& subFont = (subPtr != nullptr) ? *subPtr : m_font;

    const float padX = 44.0f;
    const float contentX = m_panelX + padX;
    const float contentW = m_panelW - padX * 2.0f;
    const float rowH = 54.0f;
    const float rowGap = 8.0f;

    // Subtle divider below main subheading
    sf::RectangleShape divider(sf::Vector2f(contentW, 1.5f));
    divider.setPosition(contentX, m_panelY + 112.0f);
    divider.setFillColor(sf::Color(250, 156, 223, 70));
    window.draw(divider);

    auto drawSectionHeading = [&](const char* heading, float y) {
        sf::Text sec(heading, subFont, GameFonts::scaleFont(15u));
        sec.setStyle(sf::Text::Bold);
        sec.setFillColor(sf::Color(250, 156, 223, 235));
        sec.setPosition(contentX + 4.0f, y);
        window.draw(sec);
    };

    auto drawRowCard = [&](float y, const char* title, const char* desc) {
        sf::VertexArray cardBody, cardOut;
        UIProcedural::buildRoundedRectangle(cardBody, contentX, y, contentW, rowH, 12.0f,
            sf::Color(18, 22, 42, 210), sf::Color(26, 30, 56, 210), 8);
        UIProcedural::buildRoundedRectangleOutline(cardOut, contentX, y, contentW, rowH, 12.0f, 1.2f,
            sf::Color(120, 110, 175, 95), sf::Color(180, 120, 190, 95), 8);
        window.draw(cardBody);
        window.draw(cardOut);

        GameFonts::drawGartuxText(window, title, contentX + 18.0f, y + 9.0f,
            GameFonts::scaleFont(16u), sf::Color(242, 240, 255, 245),
            sf::Text::Bold, m_font, false, false);
        GameFonts::drawGartuxText(window, desc, contentX + 18.0f, y + 31.0f,
            GameFonts::scaleFont(12u), sf::Color(175, 186, 222, 200),
            sf::Text::Regular, m_font, false, false);
    };

    // Interactive setting pill button
    auto drawSettingPill = [&](float x, float y, float w, float h, const char* label,
                               bool active, bool danger = false) {
        bool hovered = (m_mousePos.x >= x && m_mousePos.x <= x + w &&
                        m_mousePos.y >= y && m_mousePos.y <= y + h);
        sf::Color fillL, fillR, outCol, txtCol;
        if (danger) {
            fillL = hovered ? sf::Color(175, 48, 72, 235) : sf::Color(135, 36, 56, 220);
            fillR = hovered ? sf::Color(215, 68, 92, 235) : sf::Color(175, 48, 72, 220);
            outCol = hovered ? sf::Color(255, 190, 200, 235) : sf::Color(255, 130, 150, 150);
            txtCol = sf::Color(255, 240, 244, 245);
        } else if (active) {
            fillL = hovered ? sf::Color(168, 82, 190, 240) : sf::Color(140, 66, 157, 235);
            fillR = hovered ? sf::Color(232, 120, 220, 240) : sf::Color(211, 100, 197, 235);
            outCol = hovered ? sf::Color(255, 242, 250, 240) : sf::Color(245, 200, 90, 185);
            txtCol = sf::Color(255, 248, 255, 250);
        } else {
            fillL = hovered ? sf::Color(48, 54, 88, 225) : sf::Color(32, 37, 64, 210);
            fillR = hovered ? sf::Color(58, 64, 102, 225) : sf::Color(40, 46, 78, 210);
            outCol = hovered ? sf::Color(210, 190, 235, 190) : sf::Color(130, 136, 182, 110);
            txtCol = hovered ? sf::Color(235, 232, 248, 235) : sf::Color(185, 192, 224, 210);
        }

        float r = h * 0.5f;
        sf::VertexArray body, outline;
        UIProcedural::buildRoundedRectangle(body, x, y, w, h, r, fillL, fillR, 10);
        UIProcedural::buildRoundedRectangleOutline(outline, x, y, w, h, r, 1.5f, outCol, outCol, 10);
        window.draw(body);
        window.draw(outline);

        GameFonts::drawGartuxText(window, label, x + w * 0.5f, y + h * 0.5f,
            GameFonts::scaleFont(13u), txtCol, sf::Text::Bold, m_font, true, true);
    };

    const float rightEdge = contentX + contentW - 16.0f;
    const float pillH = 32.0f;

    // --- Section 1: AUDIO ---
    float y = m_panelY + 124.0f;
    drawSectionHeading("AUDIO", y);
    y += 24.0f;

    // Row 1: Master Music (volume bar + - / + and ON / OFF pills)
    drawRowCard(y, "Master Music", "Background vault synth soundtrack");
    {
        float py = y + (rowH - pillH) * 0.5f;
        float offW = 64.0f, onW = 64.0f, stepW = 34.0f, barW = 110.0f;
        float xOff = rightEdge - offW;
        float xOn = xOff - 8.0f - onW;
        float xPlus = xOn - 16.0f - stepW;
        float xBar = xPlus - 8.0f - barW;
        float xMinus = xBar - 8.0f - stepW;

        drawSettingPill(xMinus, py, stepW, pillH, "-", false);

        float barH = 10.0f;
        float barY = y + (rowH - barH) * 0.5f;
        sf::RectangleShape track(sf::Vector2f(barW, barH));
        track.setPosition(xBar, barY);
        track.setFillColor(sf::Color(16, 19, 36, 230));
        track.setOutlineThickness(1.0f);
        track.setOutlineColor(sf::Color(120, 126, 172, 130));
        window.draw(track);

        float volRatio = phClamp(static_cast<float>(gs.musicVolume) / 100.0f, 0.0f, 1.0f);
        sf::RectangleShape fill(sf::Vector2f(barW * volRatio, barH));
        fill.setPosition(xBar, barY);
        fill.setFillColor(gs.musicEnabled ? sf::Color(245, 200, 90, 225) : sf::Color(110, 118, 145, 180));
        window.draw(fill);

        drawSettingPill(xPlus, py, stepW, pillH, "+", false);
        drawSettingPill(xOn, py, onW, pillH, "ON", gs.musicEnabled);
        drawSettingPill(xOff, py, offW, pillH, "OFF", !gs.musicEnabled);
    }
    y += rowH + rowGap;

    // Row 2: Sound Effects
    drawRowCard(y, "Sound Effects", "Alarms, rotations, and vault chimes");
    {
        float py = y + (rowH - pillH) * 0.5f;
        float pillW = 64.0f;
        drawSettingPill(rightEdge - pillW, py, pillW, pillH, "OFF", !gs.sfxEnabled);
        drawSettingPill(rightEdge - pillW * 2.0f - 8.0f, py, pillW, pillH, "ON", gs.sfxEnabled);
    }
    y += rowH + 16.0f;

    // --- Section 2: GAMEPLAY & VISUALS ---
    drawSectionHeading("GAMEPLAY & VISUALS", y);
    y += 24.0f;

    // Row 3: Default Animation Speed
    drawRowCard(y, "Animation Speed", "Default AVL and Heap transition pace");
    {
        float py = y + (rowH - pillH) * 0.5f;
        const char* speeds[4] = { "0.5x", "1.0x", "2.0x", "3.0x" };
        const float speedVals[4] = { 0.5f, 1.0f, 2.0f, 3.0f };
        const float pillW = 62.0f;
        const float gap = 8.0f;
        float startX = rightEdge - (pillW * 4.0f + gap * 3.0f);
        for (int i = 0; i < 4; ++i) {
            bool isSel = (phAbs(gs.defaultAnimSpeed - speedVals[i]) < 0.15f);
            drawSettingPill(startX + i * (pillW + gap), py, pillW, pillH, speeds[i], isSel);
        }
    }
    y += rowH + rowGap;

    // Row 4: Colorblind Badges
    drawRowCard(y, "Colorblind Badges", "High-contrast balance & heap markers");
    {
        float py = y + (rowH - pillH) * 0.5f;
        float pillW = 64.0f;
        drawSettingPill(rightEdge - pillW, py, pillW, pillH, "OFF", !gs.colorblindBadges);
        drawSettingPill(rightEdge - pillW * 2.0f - 8.0f, py, pillW, pillH, "ON", gs.colorblindBadges);
    }
    y += rowH + rowGap;

    // Row 5: Node Hover Tooltips
    drawRowCard(y, "Node Hover Tooltips", "Inspect key, height, BF, and subtree size");
    {
        float py = y + (rowH - pillH) * 0.5f;
        float pillW = 64.0f;
        drawSettingPill(rightEdge - pillW, py, pillW, pillH, "OFF", !gs.showTooltips);
        drawSettingPill(rightEdge - pillW * 2.0f - 8.0f, py, pillW, pillH, "ON", gs.showTooltips);
    }
    y += rowH + 16.0f;

    // --- Section 3: SAVE DATA ---
    drawSectionHeading("SAVE DATA", y);
    y += 24.0f;

    // Row 6: Unlock All & Reset Save Data
    drawRowCard(y, "Campaign & Endless Progress", "Unlock all levels or clear stored vault stars");
    {
        float py = y + (rowH - pillH) * 0.5f;
        float resetW = 196.0f;
        float unlockW = 152.0f;
        float xReset = rightEdge - resetW;
        float xUnlock = xReset - 12.0f - unlockW;
        drawSettingPill(xUnlock, py, unlockW, pillH,
            gs.unlockAllLevels ? "UNLOCK ALL: ON" : "UNLOCK ALL: OFF", gs.unlockAllLevels);
        drawSettingPill(xReset, py, resetW, pillH, "RESET SAVE DATA", false, true);
    }

    if (!m_settingsStatus.empty()) {
        GameFonts::drawGartuxText(window, m_settingsStatus,
            m_panelX + m_panelW * 0.5f, m_btnY - 18.0f,
            GameFonts::scaleFont(12u), sf::Color(255, 224, 110, 235),
            sf::Text::Bold, m_font, true, true);
    }
}

void PlaceholderScreen::drawLeaderboardContent(sf::RenderWindow& window) {
    const sf::Font* subPtr = GameFonts::manlineSlabsFont();
    const sf::Font& subFont = (subPtr != nullptr) ? *subPtr : m_font;

    // 1) Decorative gold flanking lines & diamond gems around the subtitle
    if (m_comingText != nullptr) {
        sf::FloatRect sb = m_comingText->getGlobalBounds();
        float lineY = sb.top + sb.height * 0.55f;
        float wingW = phMin(150.0f, (m_panelW - sb.width) * 0.35f);
        if (wingW > 24.0f) {
            auto drawWing = [&](float x0, float x1) {
                sf::VertexArray line(sf::Quads, 4);
                sf::Color cOuter(245, 200, 90, 0);
                sf::Color cInner(245, 200, 90, 210);
                bool leftSide = (x0 < x1);
                sf::Color cL = leftSide ? cOuter : cInner;
                sf::Color cR = leftSide ? cInner : cOuter;
                float lo = leftSide ? x0 : x1;
                float hi = leftSide ? x1 : x0;
                line[0] = sf::Vertex(sf::Vector2f(lo, lineY - 1.0f), cL);
                line[1] = sf::Vertex(sf::Vector2f(hi, lineY - 1.0f), cR);
                line[2] = sf::Vertex(sf::Vector2f(hi, lineY + 1.5f), cR);
                line[3] = sf::Vertex(sf::Vector2f(lo, lineY + 1.5f), cL);
                window.draw(line);
            };
            drawWing(sb.left - 18.0f - wingW, sb.left - 18.0f);
            drawWing(sb.left + sb.width + 18.0f + wingW, sb.left + sb.width + 18.0f);

            // Tiny golden diamond accents at inner tips
            auto drawDiamond = [&](float cx, float cy) {
                sf::ConvexShape d(4);
                d.setPoint(0, sf::Vector2f(cx, cy - 4.5f));
                d.setPoint(1, sf::Vector2f(cx + 4.5f, cy));
                d.setPoint(2, sf::Vector2f(cx, cy + 4.5f));
                d.setPoint(3, sf::Vector2f(cx - 4.5f, cy));
                d.setFillColor(sf::Color(250, 212, 110, 235));
                window.draw(d);
            };
            drawDiamond(sb.left - 16.0f, lineY);
            drawDiamond(sb.left + sb.width + 16.0f, lineY);
        }
    }

    float clipX, clipY, clipW, clipH;
    getLeaderboardViewport(clipX, clipY, clipW, clipH);

    // Relative column x-positions inside clipW
    const float colRankX  = clipX + 44.0f;
    const float colAgentX = clipX + 106.0f;
    const float colScoreX = clipX + clipW * 0.43f;
    const float colTimeX  = clipX + clipW * 0.65f;
    const float colOpsX   = clipX + clipW * 0.785f;
    const float colSeedX  = clipX + clipW * 0.905f;

    // 2) Column Header Bar (ManlineSlabs subheadings)
    const float hdrY = m_panelY + 18.0f;
    const float hdrH = 34.0f;
    {
        sf::VertexArray hdrBody, hdrOut;
        UIProcedural::buildRoundedRectangle(hdrBody, clipX, hdrY, clipW, hdrH, 10.0f,
            sf::Color(28, 32, 62, 215), sf::Color(20, 23, 46, 215), 8);
        UIProcedural::buildRoundedRectangleOutline(hdrOut, clipX, hdrY, clipW, hdrH, 10.0f, 1.0f,
            sf::Color(245, 200, 90, 110), sf::Color(250, 156, 223, 90), 8);
        window.draw(hdrBody);
        window.draw(hdrOut);

        auto drawColHdr = [&](const char* lbl, float x, bool centered) {
            sf::Text t(lbl, subFont, GameFonts::scaleFont(13u));
            t.setStyle(sf::Text::Bold);
            t.setLetterSpacing(1.8f);
            t.setFillColor(sf::Color(245, 206, 115, 225));
            sf::FloatRect b = t.getLocalBounds();
            t.setOrigin(centered ? (b.left + b.width * 0.5f) : b.left, b.top + b.height * 0.5f);
            t.setPosition(x, hdrY + hdrH * 0.5f);
            window.draw(t);
        };
        drawColHdr("RANK",  colRankX,  true);
        drawColHdr("AGENT", colAgentX, false);
        drawColHdr("SCORE", colScoreX, false);
        drawColHdr("TIME",  colTimeX,  true);
        drawColHdr("OPS",   colOpsX,   true);
        drawColHdr("SEED",  colSeedX,  true);
    }

    // 3) Clipped Scrollable Viewport showing Top 10 Ranks
    sf::View oldView = window.getView();
    sf::Vector2f viewSz = oldView.getSize();
    sf::Vector2f viewOrigin = oldView.getCenter() - viewSz * 0.5f;
    sf::FloatRect oldVp = oldView.getViewport();

    sf::View listView;
    listView.reset(sf::FloatRect(clipX, clipY, clipW, clipH));
    listView.setViewport(sf::FloatRect(
        oldVp.left + ((clipX - viewOrigin.x) / viewSz.x) * oldVp.width,
        oldVp.top  + ((clipY - viewOrigin.y) / viewSz.y) * oldVp.height,
        (clipW / viewSz.x) * oldVp.width,
        (clipH / viewSz.y) * oldVp.height));
    window.setView(listView);

    const float rowH = 66.0f;
    const float rowGap = 10.0f;
    const int topScore = (m_lbCount > 0 && m_lbEntries[0].score > 0) ? m_lbEntries[0].score : 1;
    const bool mouseInList = (m_mousePos.x >= clipX && m_mousePos.x <= clipX + clipW &&
                              m_mousePos.y >= clipY && m_mousePos.y <= clipY + clipH);

    for (int i = 0; i < MAX_LEADERBOARD_ENTRIES; ++i) {
        // Staggered waterfall entrance slide-in
        float enterP = phClamp((m_lbAnimTime - static_cast<float>(i) * 0.055f) / 0.44f, 0.0f, 1.0f);
        float invP = 1.0f - enterP;
        float ease = 1.0f - invP * invP * invP;
        float slideX = (1.0f - ease) * ((i % 2 == 0) ? -42.0f : 42.0f);
        float alphaMul = ease;

        float rowX = clipX + 2.0f + slideX;
        float rowW = clipW - 4.0f;
        float rowY = clipY + 10.0f + static_cast<float>(i) * (rowH + rowGap) - m_lbScrollY;

        // Skip rows completely outside viewport
        if (rowY + rowH < clipY - 12.0f || rowY > clipY + clipH + 12.0f) continue;

        bool filled = (i < m_lbCount);
        bool hovered = mouseInList && (m_mousePos.y >= rowY && m_mousePos.y <= rowY + rowH);
        float liftY = hovered ? -2.0f : 0.0f;
        float ry = rowY + liftY;

        auto scaleA = [&](sf::Color c) -> sf::Color {
            c.a = static_cast<sf::Uint8>(static_cast<float>(c.a) * alphaMul);
            return c;
        };

        // Choose podium/tier colors
        sf::Color cardL, cardR, outL, outR, badgeBg, badgeOut, rankCol;
        if (!filled) {
            cardL = sf::Color(15, 18, 35, 130);
            cardR = sf::Color(19, 23, 44, 130);
            outL  = sf::Color(86, 94, 138, 65);
            outR  = sf::Color(110, 96, 150, 65);
            badgeBg  = sf::Color(24, 28, 52, 160);
            badgeOut = sf::Color(100, 108, 152, 95);
            rankCol  = sf::Color(130, 138, 172, 150);
        } else if (i == 0) {
            // #1 Gold Champion
            cardL = hovered ? sf::Color(72, 54, 28, 232) : sf::Color(58, 44, 24, 222);
            cardR = hovered ? sf::Color(44, 34, 58, 232) : sf::Color(34, 26, 48, 222);
            outL  = sf::Color(255, 220, 105, hovered ? 255 : 225);
            outR  = sf::Color(250, 165, 110, hovered ? 245 : 195);
            badgeBg  = sf::Color(235, 182, 48, 245);
            badgeOut = sf::Color(255, 242, 185, 250);
            rankCol  = sf::Color(32, 20, 6, 255);
        } else if (i == 1) {
            // #2 Silver Runner-Up
            cardL = hovered ? sf::Color(46, 54, 80, 230) : sf::Color(36, 44, 68, 218);
            cardR = hovered ? sf::Color(32, 36, 62, 230) : sf::Color(24, 28, 50, 218);
            outL  = sf::Color(215, 228, 248, hovered ? 245 : 200);
            outR  = sf::Color(156, 178, 222, hovered ? 230 : 175);
            badgeBg  = sf::Color(192, 206, 230, 240);
            badgeOut = sf::Color(242, 248, 255, 245);
            rankCol  = sf::Color(18, 24, 42, 255);
        } else if (i == 2) {
            // #3 Bronze
            cardL = hovered ? sf::Color(60, 42, 34, 228) : sf::Color(48, 34, 28, 215);
            cardR = hovered ? sf::Color(34, 28, 52, 228) : sf::Color(26, 22, 44, 215);
            outL  = sf::Color(225, 152, 98, hovered ? 240 : 195);
            outR  = sf::Color(190, 118, 86, hovered ? 225 : 165);
            badgeBg  = sf::Color(196, 122, 68, 240);
            badgeOut = sf::Color(248, 202, 162, 240);
            rankCol  = sf::Color(32, 16, 6, 255);
        } else {
            // #4 - #10 Sleek Indigo Glass
            cardL = hovered ? sf::Color(36, 42, 78, 228) : sf::Color(22, 26, 52, 208);
            cardR = hovered ? sf::Color(48, 34, 78, 228) : sf::Color(28, 24, 54, 208);
            outL  = hovered ? sf::Color(250, 156, 223, 215) : sf::Color(118, 126, 188, 110);
            outR  = hovered ? sf::Color(245, 200, 90, 195)  : sf::Color(168, 114, 196, 105);
            badgeBg  = hovered ? sf::Color(140, 66, 157, 235) : sf::Color(36, 42, 76, 225);
            badgeOut = hovered ? sf::Color(250, 196, 238, 225) : sf::Color(162, 134, 205, 145);
            rankCol  = sf::Color(238, 234, 255, 245);
        }

        // Card body & outline
        sf::VertexArray rowBody, rowOut;
        UIProcedural::buildRoundedRectangle(rowBody, rowX, ry, rowW, rowH, 14.0f,
            scaleA(cardL), scaleA(cardR), 10);
        UIProcedural::buildRoundedRectangleOutline(rowOut, rowX, ry, rowW, rowH, 14.0f,
            (i == 0 && filled) ? 2.0f : (hovered ? 1.8f : 1.2f),
            scaleA(outL), scaleA(outR), 10);
        window.draw(rowBody);

        // Animated diagonal golden sheen sweep across Rank #1
        if (i == 0 && filled) {
            float cycle = std::fmod(m_lbAnimTime * 0.42f, 2.2f);
            if (cycle < 1.0f) {
                float sx = rowX - 90.0f + cycle * (rowW + 180.0f);
                sf::ConvexShape sheen(4);
                sheen.setPoint(0, sf::Vector2f(phClamp(sx, rowX + 6.0f, rowX + rowW - 6.0f), ry + 2.0f));
                sheen.setPoint(1, sf::Vector2f(phClamp(sx + 54.0f, rowX + 6.0f, rowX + rowW - 6.0f), ry + 2.0f));
                sheen.setPoint(2, sf::Vector2f(phClamp(sx + 26.0f, rowX + 6.0f, rowX + rowW - 6.0f), ry + rowH - 2.0f));
                sheen.setPoint(3, sf::Vector2f(phClamp(sx - 28.0f, rowX + 6.0f, rowX + rowW - 6.0f), ry + rowH - 2.0f));
                sheen.setFillColor(scaleA(sf::Color(255, 238, 170, 42)));
                window.draw(sheen);
            }
        }
        window.draw(rowOut);

        // Left vertical accent glow bar on Top 3
        if (filled && i < 3) {
            sf::RectangleShape bar(sf::Vector2f(4.0f, rowH - 20.0f));
            bar.setPosition(rowX + 6.0f, ry + 10.0f);
            bar.setFillColor(scaleA(outL));
            window.draw(bar);
        }

        // Rank Medallion Badge
        float medCX = colRankX + slideX;
        float medCY = ry + rowH * 0.5f;
        float medR = (i < 3 && filled) ? 21.0f : 18.0f;
        sf::CircleShape med(medR, 24);
        med.setOrigin(medR, medR);
        med.setPosition(medCX, medCY);
        med.setFillColor(scaleA(badgeBg));
        med.setOutlineThickness((i == 0 && filled) ? 2.2f : 1.5f);
        med.setOutlineColor(scaleA(badgeOut));
        window.draw(med);

        // Vector mini gold crown perched atop #1 medallion (triangulated for concave points)
        if (i == 0 && filled) {
            float crY = medCY - medR - 1.0f;
            sf::Color crCol = scaleA(sf::Color(255, 224, 102, 250));
            sf::VertexArray crown(sf::Triangles, 9);
            // Left spike
            crown[0] = sf::Vertex(sf::Vector2f(medCX - 9.0f,  crY + 4.0f), crCol);
            crown[1] = sf::Vertex(sf::Vector2f(medCX - 11.0f, crY - 4.0f), crCol);
            crown[2] = sf::Vertex(sf::Vector2f(medCX - 2.0f,  crY + 4.0f), crCol);
            // Center spike
            crown[3] = sf::Vertex(sf::Vector2f(medCX - 5.5f,  crY + 4.0f), crCol);
            crown[4] = sf::Vertex(sf::Vector2f(medCX,         crY - 7.0f), crCol);
            crown[5] = sf::Vertex(sf::Vector2f(medCX + 5.5f,  crY + 4.0f), crCol);
            // Right spike
            crown[6] = sf::Vertex(sf::Vector2f(medCX + 2.0f,  crY + 4.0f), crCol);
            crown[7] = sf::Vertex(sf::Vector2f(medCX + 11.0f, crY - 4.0f), crCol);
            crown[8] = sf::Vertex(sf::Vector2f(medCX + 9.0f,  crY + 4.0f), crCol);
            window.draw(crown);
        }

        std::string rankLabel = "#" + std::to_string(i + 1);
        GameFonts::drawGartuxText(window, rankLabel, medCX, medCY,
            GameFonts::scaleFont((i < 3 && filled) ? 15u : 13u), scaleA(rankCol),
            sf::Text::Bold, m_font, true, true);

        if (!filled) {
            GameFonts::drawGartuxText(window, "OPEN VAULT SLOT  -  PLAY ENDLESS TO CLAIM",
                colAgentX + slideX, medCY, GameFonts::scaleFont(14u),
                scaleA(sf::Color(135, 146, 184, 145)), sf::Text::Regular, m_font, false, true);
            continue;
        }

        const LeaderboardEntry& e = m_lbEntries[i];

        // Agent Name + tiny glowing status gem
        sf::CircleShape dot(3.5f, 12);
        dot.setOrigin(3.5f, 3.5f);
        dot.setPosition(colAgentX + slideX + 4.0f, medCY);
        dot.setFillColor(scaleA(i == 0 ? sf::Color(255, 218, 92) :
                                i == 1 ? sf::Color(200, 222, 255) :
                                i == 2 ? sf::Color(235, 155, 96) :
                                         sf::Color(250, 156, 223)));
        window.draw(dot);

        sf::Color nameCol = (i == 0) ? sf::Color(255, 245, 210, 250) : sf::Color(240, 242, 255, 245);
        GameFonts::drawGartuxText(window, e.playerName, colAgentX + slideX + 18.0f, medCY - 9.0f,
            GameFonts::scaleFont(17u), scaleA(nameCol), sf::Text::Bold, m_font, false, true);

        const char* tierTag = (i == 0) ? "GRAND VAULT MASTER" :
                              (i == 1) ? "ELITE PHANTOM" :
                              (i == 2) ? "MASTER BREAKER" : "VAULT OPERATIVE";
        GameFonts::drawGartuxText(window, tierTag, colAgentX + slideX + 18.0f, medCY + 13.0f,
            GameFonts::scaleFont(11u), scaleA(sf::Color(175, 184, 220, 185)),
            sf::Text::Regular, m_font, false, true);

        // Score + proportional score power bar
        std::string scoreStr = formatScoreCommas(e.score) + " PTS";
        sf::Color scoreCol = (i == 0) ? sf::Color(255, 224, 108, 255) :
                             (i == 1) ? sf::Color(220, 234, 255, 250) :
                             (i == 2) ? sf::Color(242, 178, 124, 250) :
                                        sf::Color(250, 180, 232, 245);
        GameFonts::drawGartuxText(window, scoreStr, colScoreX + slideX, medCY - 8.0f,
            GameFonts::scaleFont(17u), scaleA(scoreCol), sf::Text::Bold, m_font, false, true);

        float barW = phMin(155.0f, clipW * 0.16f);
        float barH = 5.5f;
        float barX = colScoreX + slideX;
        float barY = medCY + 10.0f;
        sf::RectangleShape barBg(sf::Vector2f(barW, barH));
        barBg.setPosition(barX, barY);
        barBg.setFillColor(scaleA(sf::Color(14, 16, 32, 210)));
        window.draw(barBg);

        float pct = phClamp(static_cast<float>(e.score) / static_cast<float>(topScore), 0.05f, 1.0f) * ease;
        sf::RectangleShape barFill(sf::Vector2f(barW * pct, barH));
        barFill.setPosition(barX, barY);
        barFill.setFillColor(scaleA(scoreCol));
        window.draw(barFill);

        // Survival Time (MM:SS)
        GameFonts::drawGartuxText(window, formatDurationMMSS(e.survivalSeconds),
            colTimeX + slideX, medCY, GameFonts::scaleFont(16u),
            scaleA(sf::Color(215, 228, 252, 235)), sf::Text::Bold, m_font, true, true);

        // Operations Cleared
        GameFonts::drawGartuxText(window, std::to_string(e.operationsCompleted) + " OPS",
            colOpsX + slideX, medCY, GameFonts::scaleFont(15u),
            scaleA(sf::Color(168, 232, 220, 235)), sf::Text::Bold, m_font, true, true);

        // Seed Pill Badge
        float seedW = 78.0f, seedH = 26.0f;
        float sx = colSeedX + slideX - seedW * 0.5f;
        float sy = medCY - seedH * 0.5f;
        sf::VertexArray seedBg, seedOut;
        UIProcedural::buildRoundedRectangle(seedBg, sx, sy, seedW, seedH, 13.0f,
            scaleA(sf::Color(18, 22, 44, 210)), scaleA(sf::Color(24, 28, 56, 210)), 8);
        UIProcedural::buildRoundedRectangleOutline(seedOut, sx, sy, seedW, seedH, 13.0f, 1.0f,
            scaleA(sf::Color(140, 146, 198, 125)), scaleA(sf::Color(190, 135, 210, 125)), 8);
        window.draw(seedBg);
        window.draw(seedOut);
        GameFonts::drawGartuxText(window, "#" + std::to_string(e.seed),
            colSeedX + slideX, medCY, GameFonts::scaleFont(12u),
            scaleA(sf::Color(200, 206, 238, 220)), sf::Text::Regular, m_font, true, true);
    }

    // Top & bottom soft edge fade masks so scrolling rows dissolve smoothly
    const float fadeH = 24.0f;
    sf::Color fadeSolid(18, 22, 44, 205);
    sf::Color fadeClear(18, 22, 44, 0);
    if (m_lbScrollY > 2.0f) {
        sf::VertexArray topFade(sf::Quads, 4);
        topFade[0] = sf::Vertex(sf::Vector2f(clipX, clipY), fadeSolid);
        topFade[1] = sf::Vertex(sf::Vector2f(clipX + clipW, clipY), fadeSolid);
        topFade[2] = sf::Vertex(sf::Vector2f(clipX + clipW, clipY + fadeH), fadeClear);
        topFade[3] = sf::Vertex(sf::Vector2f(clipX, clipY + fadeH), fadeClear);
        window.draw(topFade);
    }
    float maxScroll = getLeaderboardMaxScroll();
    if (m_lbScrollY < maxScroll - 2.0f) {
        sf::VertexArray botFade(sf::Quads, 4);
        botFade[0] = sf::Vertex(sf::Vector2f(clipX, clipY + clipH - fadeH), fadeClear);
        botFade[1] = sf::Vertex(sf::Vector2f(clipX + clipW, clipY + clipH - fadeH), fadeClear);
        botFade[2] = sf::Vertex(sf::Vector2f(clipX + clipW, clipY + clipH), fadeSolid);
        botFade[3] = sf::Vertex(sf::Vector2f(clipX, clipY + clipH), fadeSolid);
        window.draw(botFade);
    }

    // Restore window view
    window.setView(oldView);

    // 4) Sleek Glowing Scrollbar on the Right Edge of Viewport
    const float trackX = clipX + clipW + 10.0f;
    const float trackW = 7.0f;
    sf::VertexArray trackVA;
    UIProcedural::buildRoundedRectangle(trackVA, trackX, clipY + 4.0f, trackW, clipH - 8.0f, 3.5f,
        sf::Color(18, 22, 44, 200), sf::Color(18, 22, 44, 200), 6);
    window.draw(trackVA);

    if (maxScroll > 1.0f) {
        float totalContentH = clipH + maxScroll;
        float thumbH = phMax(44.0f, (clipH - 8.0f) * (clipH / totalContentH));
        float scrollRatio = phClamp(m_lbScrollY / maxScroll, 0.0f, 1.0f);
        float thumbY = (clipY + 4.0f) + scrollRatio * ((clipH - 8.0f) - thumbH);

        bool hoverBar = m_lbDraggingBar ||
            (m_mousePos.x >= trackX - 8.0f && m_mousePos.x <= trackX + trackW + 8.0f &&
             m_mousePos.y >= clipY && m_mousePos.y <= clipY + clipH);
        sf::Color thTop = hoverBar ? sf::Color(255, 220, 115, 245) : sf::Color(245, 200, 90, 210);
        sf::Color thBot = hoverBar ? sf::Color(255, 170, 232, 245) : sf::Color(250, 156, 223, 210);

        sf::VertexArray thumbVA;
        UIProcedural::buildRoundedRectangle(thumbVA, trackX, thumbY, trackW, thumbH, 3.5f, thTop, thBot, 6);
        window.draw(thumbVA);
    }

    // 5) Subtle Scroll Hint & Status Footer above Back Button (Gartux Grid)
    const char* scrollMode = (m_lbManualCooldown > 0.0f || m_lbDraggingBar)
        ? "MANUAL BROWSE"
        : (mouseInList ? "PAUSED ON HOVER" : "AUTO-GLIDE SHOWCASE");
    std::string hintStr = "SCROLL OR UP/DOWN TO EXPLORE TOP 10   |   " + std::string(scrollMode);
    GameFonts::drawGartuxText(window, hintStr, m_panelX + m_panelW * 0.5f, clipY + clipH + 16.0f,
        GameFonts::scaleFont(12u), sf::Color(175, 186, 226, 195),
        sf::Text::Regular, m_font, true, true);
}

void PlaceholderScreen::draw(sf::RenderWindow& window) {
    sf::Vector2u curSize = window.getSize();
    if (phAbs((float)curSize.x - m_windowSize.x) > 1.0f ||
        phAbs((float)curSize.y - m_windowSize.y) > 1.0f) {
        updateLayout((float)curSize.x, (float)curSize.y);
    }

    if (m_notImplementedMode && m_fontLoaded) {
        m_renderer.drawNotImplemented(window, m_font, m_pendingActId, m_pendingLabel,
            m_windowSize.x, m_windowSize.y, m_btnHovered,
            m_btnX, m_btnY, m_btnW, m_btnH);
        return;
    }

    window.draw(m_solidBackground);
    if ((isSettingsMode() || isLeaderboardMode()) && m_hasBgTexture && m_bgSprite != nullptr) {
        window.draw(*m_bgSprite);
        sf::VertexArray scrim(sf::Quads, 4);
        sf::Color topS = isLeaderboardMode() ? sf::Color(8, 10, 24, 132) : sf::Color(10, 13, 28, 120);
        sf::Color botS = isLeaderboardMode() ? sf::Color(12, 8, 28, 168) : sf::Color(10, 13, 28, 120);
        scrim[0] = sf::Vertex(sf::Vector2f(0.0f, 0.0f), topS);
        scrim[1] = sf::Vertex(sf::Vector2f(m_windowSize.x, 0.0f), topS);
        scrim[2] = sf::Vertex(sf::Vector2f(m_windowSize.x, m_windowSize.y), botS);
        scrim[3] = sf::Vertex(sf::Vector2f(0.0f, m_windowSize.y), botS);
        window.draw(scrim);
    }

    // Floating ambient vault embers behind the leaderboard card
    if (isLeaderboardMode()) {
        for (int i = 0; i < EMBER_COUNT; ++i) {
            float pulse = 0.55f + 0.45f * std::sin(m_lbAnimTime * 2.4f + m_embers[i].phase);
            sf::Uint8 a = static_cast<sf::Uint8>(145.0f * pulse);
            sf::Color ec = m_embers[i].gold
                ? sf::Color(255, 215, 110, a)
                : sf::Color(250, 156, 223, a);
            sf::CircleShape orb(m_embers[i].radius, 12);
            orb.setOrigin(m_embers[i].radius, m_embers[i].radius);
            orb.setPosition(m_embers[i].x, m_embers[i].y);
            orb.setFillColor(ec);
            window.draw(orb);
        }
    }

    window.draw(m_panelBodyVA);
    window.draw(m_panelOutlineVA);

    if (m_fontLoaded) {
        if (m_titleText) {
            if (isLeaderboardMode()) {
                // Soft breathing neon halo behind the big LEADERBOARD heading
                float glowPulse = 0.65f + 0.35f * std::sin(m_lbAnimTime * 2.2f);
                sf::Text halo = *m_titleText;
                halo.setFillColor(sf::Color(250, 130, 215, static_cast<sf::Uint8>(65.0f * glowPulse)));
                halo.setOutlineThickness(5.5f);
                halo.setOutlineColor(sf::Color(245, 190, 95, static_cast<sf::Uint8>(48.0f * glowPulse)));
                halo.move(0.0f, 2.0f);
                window.draw(halo);
            }
            window.draw(*m_titleText);
        }
        if (m_comingText) window.draw(*m_comingText);
        if (isSettingsMode()) {
            drawSettingsContent(window);
        } else if (isLeaderboardMode()) {
            drawLeaderboardContent(window);
        } else if (m_bodyText) {
            sf::FloatRect b = m_bodyText->getGlobalBounds();
            GameFonts::drawGartuxText(window, m_bodyText->getString().toAnsiString(),
                b.left + b.width * 0.5f, b.top,
                m_bodyText->getCharacterSize(), m_bodyText->getFillColor(),
                m_bodyText->getStyle(), m_font, true, false);
        }
    }

    window.draw(m_btnBodyVA);
    window.draw(m_btnOutlineVA);
    if (m_btnText != nullptr) window.draw(*m_btnText);
}
