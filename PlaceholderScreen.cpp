#include "PlaceholderScreen.h"
#include "StartupScreen.h"
#include "ScoreSystem.h"
#include "GameFonts.h"
#include <iostream>
#include <fstream>
#include <cmath>

using namespace std;

namespace {
    inline float phMin(float a, float b) { return (a < b) ? a : b; }
    inline float phAbs(float a) { return (a < 0.0f) ? -a : a; }
    inline bool phFileExists(const std::string& path)
    {
        std::ifstream f(path.c_str());
        return f.good();
    }
}

PlaceholderScreen::PlaceholderScreen(const std::string& title)
    : m_title(title)
    , m_windowSize(static_cast<float>(GameFonts::UI_WINDOW_WIDTH), static_cast<float>(GameFonts::UI_WINDOW_HEIGHT))
    , m_fontLoaded(false)
    , m_panelX(0.0f), m_panelY(0.0f), m_panelW(780.0f), m_panelH(420.0f), m_panelR(26.0f)
    , m_btnX(0.0f), m_btnY(0.0f), m_btnW(360.0f), m_btnH(60.0f)
    , m_btnHovered(false)
    , m_btnPressed(false)
    , m_nextScreen(ScreenID::NONE)
    , m_titleText(nullptr), m_comingText(nullptr), m_bodyText(nullptr), m_btnText(nullptr)
    , m_notImplementedMode(false)
    , m_pendingActId(1)
    , m_pendingLabel("")
{
    m_solidBackground.setFillColor(sf::Color(10, 13, 28));

    loadFont("");
    updateLayout(m_windowSize.x, m_windowSize.y);
}

PlaceholderScreen::~PlaceholderScreen() {
    destroyTexts();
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

    destroyTexts();

    m_titleText = new sf::Text(m_title, m_font, GameFonts::scaleFont(38));
    m_titleText->setStyle(sf::Text::Bold);
    m_titleText->setFillColor(sf::Color(250, 156, 223));
    m_titleText->setOutlineThickness(1.5f);
    m_titleText->setOutlineColor(sf::Color(95, 30, 95, 210));

    m_comingText = new sf::Text("COMING SOON", body, GameFonts::scaleFont(28));
    m_comingText->setFillColor(sf::Color(245, 200, 90, 240));

    m_bodyText = new sf::Text("This vault wing is still under construction.", body, GameFonts::scaleFont(18));
    m_bodyText->setFillColor(sf::Color(200, 210, 238, 220));

    m_btnText = new sf::Text("BACK TO MENU", body, GameFonts::scaleFont(19));
    m_btnText->setStyle(sf::Text::Bold);
    m_btnText->setFillColor(sf::Color(245, 240, 252, 245));

    updateLayout(m_windowSize.x, m_windowSize.y);
    return true;
}

void PlaceholderScreen::updateLayout(float windowWidth, float windowHeight) {
    m_windowSize = sf::Vector2f(windowWidth, windowHeight);

    m_solidBackground.setSize(m_windowSize);
    m_solidBackground.setPosition(0.0f, 0.0f);

    m_panelW = phMin(780.0f, windowWidth - 80.0f);
    m_panelH = phMin(420.0f, windowHeight - 120.0f);
    m_panelX = (windowWidth - m_panelW) * 0.5f;
    m_panelY = (windowHeight - m_panelH) * 0.5f;

    UIProcedural::buildRoundedRectangle(m_panelBodyVA, m_panelX, m_panelY,
                                        m_panelW, m_panelH, m_panelR,
                                        sf::Color(30, 35, 60, 170),
                                        sf::Color(22, 26, 48, 185), 12);
    UIProcedural::buildRoundedRectangleOutline(m_panelOutlineVA, m_panelX, m_panelY,
                                               m_panelW, m_panelH, m_panelR, 2.0f,
                                               sf::Color(245, 200, 90, 150),
                                               sf::Color(250, 156, 223, 130), 12);

    m_btnW = phMin(360.0f, m_panelW - 120.0f);
    m_btnH = 60.0f;
    m_btnX = m_panelX + (m_panelW - m_btnW) * 0.5f;
    m_btnY = m_panelY + m_panelH - 96.0f;
    rebuildButton();

    if (!m_fontLoaded) return;

    auto placeCenter = [](sf::Text* txt, float cx, float topY) {
        if (txt == nullptr) return;
        sf::FloatRect b = txt->getLocalBounds();
        txt->setOrigin(b.left + b.width * 0.5f, b.top);
        txt->setPosition(cx, topY);
    };

    placeCenter(m_titleText,  windowWidth * 0.5f, m_panelY + 46.0f);
    placeCenter(m_comingText, windowWidth * 0.5f, m_panelY + 132.0f);
    placeCenter(m_bodyText,   windowWidth * 0.5f, m_panelY + 188.0f);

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

void PlaceholderScreen::goBack() {
    m_nextScreen = m_notImplementedMode ? ScreenID::CAMPAIGN_MAP : ScreenID::MAIN_MENU;
}

void PlaceholderScreen::update(float dt) {
    if (m_btnText != nullptr) {
        m_btnText->setPosition(m_btnX + m_btnW * 0.5f, m_btnY + m_btnH * 0.5f);
    }
}

void PlaceholderScreen::handleEvent(const sf::Event& event, const sf::RenderWindow& window) {
    if (event.type == sf::Event::MouseMoved) {
        sf::Vector2f mp = window.mapPixelToCoords(sf::Vector2i(event.mouseMove.x, event.mouseMove.y));
        bool inside = (mp.x >= m_btnX && mp.x <= m_btnX + m_btnW &&
                       mp.y >= m_btnY && mp.y <= m_btnY + m_btnH);
        if (inside != m_btnHovered) {
            m_btnHovered = inside;
            rebuildButton();
        }
    }
    else if (event.type == sf::Event::MouseButtonPressed) {
        if (event.mouseButton.button == sf::Mouse::Left) {
            sf::Vector2f mp = window.mapPixelToCoords(sf::Vector2i(event.mouseButton.x, event.mouseButton.y));
            m_btnPressed = (mp.x >= m_btnX && mp.x <= m_btnX + m_btnW &&
                            mp.y >= m_btnY && mp.y <= m_btnY + m_btnH);
            rebuildButton();
        }
    }
    else if (event.type == sf::Event::MouseButtonReleased) {
        if (event.mouseButton.button == sf::Mouse::Left) {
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
    rebuildButton();

    if (m_title == "LEADERBOARD" && m_comingText != nullptr && m_bodyText != nullptr) {
        ScoreSystem sc;
        sc.loadLeaderboard("leaderboard.dat");
        m_comingText->setString("TOP ENDLESS SURVIVAL RUNS");
        m_comingText->setCharacterSize(GameFonts::scaleFont(18u));
        string textLines = "";
        int cnt = sc.getLeaderboardCount();
        if (cnt == 0) {
            textLines = "No survival runs recorded yet. Play ENDLESS mode from Main Menu!";
        } else {
            int maxShow = cnt < 5 ? cnt : 5;
            for (int i = 0; i < maxShow; ++i) {
                const LeaderboardEntry* e = sc.getLeaderboardEntry(i);
                if (e != nullptr) {
                    textLines += to_string(i + 1) + ". " + e->playerName +
                        " | Score: " + to_string(e->score) +
                        " | Time: " + to_string(e->survivalSeconds) +
                        "s | Ops: " + to_string(e->operationsCompleted) + "\n";
                }
            }
        }
        m_bodyText->setCharacterSize(GameFonts::scaleFont(14u));
        m_bodyText->setString(textLines);
        updateLayout(m_windowSize.x, m_windowSize.y);
    }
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
    window.draw(m_panelBodyVA);
    window.draw(m_panelOutlineVA);

    if (m_fontLoaded) {
        if (m_titleText)  window.draw(*m_titleText);
        if (m_comingText) window.draw(*m_comingText);
        if (m_bodyText)   window.draw(*m_bodyText);
    }

    window.draw(m_btnBodyVA);
    window.draw(m_btnOutlineVA);
    if (m_btnText != nullptr) window.draw(*m_btnText);
}
