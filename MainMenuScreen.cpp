#include "MainMenuScreen.h"
#include "StartupScreen.h"
#include "GameFonts.h"
#include <iostream>
#include <fstream>
#include <cmath>

using namespace std;

namespace {
    inline float menuMin(float a, float b) { return (a < b) ? a : b; }
    inline float menuMax(float a, float b) { return (a > b) ? a : b; }
    inline float menuAbs(float a) { return (a < 0.0f) ? -a : a; }
    inline bool menuFileExists(const std::string& path)
    {
        std::ifstream f(path.c_str());
        return f.good();
    }

    const char* MENU_LABELS[MainMenuScreen::BUTTON_COUNT] = {
        "CAMPAIGN MAP", "SANDBOX", "SETTINGS", "QUIT", "ENDLESS", "LEADERBOARD"
    };
}

MainMenuScreen::MainMenuScreen()
    : m_windowSize(static_cast<float>(GameFonts::UI_WINDOW_WIDTH), static_cast<float>(GameFonts::UI_WINDOW_HEIGHT))
    , m_animTime(0.0f)
    , m_bgSprite(nullptr)
    , m_hasBgTexture(false)
    , m_fontLoaded(false)
    , m_panelX(0.0f), m_panelY(0.0f), m_panelW(680.0f), m_panelH(520.0f), m_panelR(26.0f)
    , m_btnW(560.0f), m_btnH(64.0f)
    , m_selected(0)
    , m_pressedIndex(-1)
    , m_nextScreen(ScreenID::NONE)
    , m_titleText(nullptr), m_subtitleText(nullptr), m_taglineText(nullptr), m_footerText(nullptr)
{
    for (int i = 0; i < BUTTON_COUNT; ++i) {
        m_btnX[i] = 0.0f;
        m_btnY[i] = 0.0f;
        m_hoverProgress[i] = 0.0f;
        m_btnText[i] = nullptr;
    }

    m_solidBackground.setFillColor(sf::Color(10, 13, 28));

    m_caret.setPointCount(3);
    m_caret.setPoint(0, sf::Vector2f(0.0f, 0.0f));
    m_caret.setPoint(1, sf::Vector2f(12.0f, 8.0f));
    m_caret.setPoint(2, sf::Vector2f(0.0f, 16.0f));
    m_caret.setFillColor(sf::Color(255, 210, 110, 235));
    m_caret.setOutlineThickness(1.0f);
    m_caret.setOutlineColor(sf::Color(120, 80, 20, 220));

    loadFont("");
    loadBackground("result_screen.jpg");
    updateLayout(m_windowSize.x, m_windowSize.y);
}

MainMenuScreen::~MainMenuScreen() {
    destroyTexts();
    delete m_bgSprite;
}

void MainMenuScreen::destroyTexts() {
    delete m_titleText;    m_titleText    = nullptr;
    delete m_subtitleText; m_subtitleText = nullptr;
    delete m_taglineText;  m_taglineText  = nullptr;
    delete m_footerText;   m_footerText   = nullptr;

    for (int i = 0; i < BUTTON_COUNT; ++i) {
        delete m_btnText[i];
        m_btnText[i] = nullptr;
    }
}

bool MainMenuScreen::loadFont(const std::string& fontPath) {
    if (!fontPath.empty() && menuFileExists(fontPath) && m_font.loadFromFile(fontPath))
        m_fontLoaded = true;

    if (!m_fontLoaded) {
        const char* fallbacks[] = {
            "assets/Fonts/SuperShiny-0v0rG.ttf", "SuperShiny-0v0rG.ttf",
            "../assets/Fonts/SuperShiny-0v0rG.ttf", "../../assets/Fonts/SuperShiny-0v0rG.ttf",
            "assets/font.ttf", "arial.ttf",
            "C:/Windows/Fonts/segoeui.ttf", "C:/Windows/Fonts/arial.ttf"
        };
        for (const char* path : fallbacks) {
            if (menuFileExists(path) && m_font.loadFromFile(path)) {
                m_fontLoaded = true;
                break;
            }
        }
    }

    if (!m_fontLoaded) {
        cerr << "[MainMenuScreen] Warning: no font could be loaded." << endl;
        return false;
    }

    const sf::Font* shinyFont = GameFonts::titleFont();
    const sf::Font& headingFont = (shinyFont != nullptr) ? *shinyFont : m_font;
    const sf::Font* bodyFont = GameFonts::manlineSlabsFont();
    const sf::Font& body = (bodyFont != nullptr) ? *bodyFont : m_font;
    const sf::Font* gartuxFont = GameFonts::gartuxGridFont();
    const sf::Font& btnFont = (gartuxFont != nullptr) ? *gartuxFont : body;

    destroyTexts();

    m_titleText = new sf::Text("VAULT HEIST", headingFont, GameFonts::scaleFont(64));
    m_titleText->setStyle(sf::Text::Bold);
    m_titleText->setFillColor(sf::Color(250, 156, 223));
    m_titleText->setOutlineThickness(2.0f);
    m_titleText->setOutlineColor(sf::Color(95, 30, 95, 210));

    m_subtitleText = new sf::Text("THE LIVING VAULT", body, GameFonts::scaleFont(20));
    m_subtitleText->setStyle(sf::Text::Bold);
    m_subtitleText->setLetterSpacing(4.0f);
    m_subtitleText->setFillColor(sf::Color(245, 200, 90, 235));

    m_taglineText = new sf::Text("Choose your next heist, vault breaker.", body, GameFonts::scaleFont(18));
    m_taglineText->setFillColor(sf::Color(200, 210, 238, 220));

    m_footerText = new sf::Text("UP / DOWN  SELECT      ENTER  CONFIRM", body, GameFonts::scaleFont(15));
    m_footerText->setFillColor(sf::Color(140, 152, 188, 205));

    for (int i = 0; i < BUTTON_COUNT; ++i) {
        m_btnText[i] = new sf::Text(MENU_LABELS[i], btnFont, GameFonts::scaleFont(20));
        m_btnText[i]->setStyle(sf::Text::Bold);
        m_btnText[i]->setFillColor(sf::Color(245, 240, 252, 245));
        m_btnText[i]->setOutlineThickness(1.0f);
        m_btnText[i]->setOutlineColor(sf::Color(10, 13, 28, 190));
    }

    updateLayout(m_windowSize.x, m_windowSize.y);
    return true;
}

bool MainMenuScreen::loadBackground(const std::string& texturePath) {
    std::string candidates[3] = {
        texturePath,
        "assets/Backgrounds/" + texturePath,
        "assets/images/" + texturePath
    };

    for (int i = 0; i < 3; ++i) {
        if (menuFileExists(candidates[i]) && m_bgTexture.loadFromFile(candidates[i])) {
            m_bgTexture.setSmooth(true);
            delete m_bgSprite;
            m_bgSprite = new sf::Sprite(m_bgTexture);
            m_hasBgTexture = true;
            updateBackgroundCover();
            cout << "[MainMenuScreen] Background: " << candidates[i] << endl;
            return true;
        }
    }

    cerr << "[MainMenuScreen] Warning: background '" << texturePath
         << "' not found. Using solid colour." << endl;
    m_hasBgTexture = false;
    return false;
}

void MainMenuScreen::updateBackgroundCover() {
    if (!m_hasBgTexture || m_bgSprite == nullptr) return;

    sf::Vector2u texSize = m_bgTexture.getSize();
    if (texSize.x == 0 || texSize.y == 0) return;

    float scale = menuMax(m_windowSize.x / (float)texSize.x,
                          m_windowSize.y / (float)texSize.y);
    m_bgSprite->setScale(scale, scale);
    m_bgSprite->setPosition((m_windowSize.x - (float)texSize.x * scale) * 0.5f,
                            (m_windowSize.y - (float)texSize.y * scale) * 0.5f);
}

void MainMenuScreen::updateLayout(float windowWidth, float windowHeight) {
    m_windowSize = sf::Vector2f(windowWidth, windowHeight);

    m_solidBackground.setSize(m_windowSize);
    m_solidBackground.setPosition(0.0f, 0.0f);

    updateBackgroundCover();

    m_panelW = menuMin(680.0f, windowWidth - 80.0f);
    m_panelH = menuMin(530.0f, windowHeight - 255.0f);
    m_panelX = (windowWidth - m_panelW) * 0.5f;
    m_panelY = 205.0f;

    UIProcedural::buildRoundedRectangle(m_panelBodyVA, m_panelX, m_panelY,
                                        m_panelW, m_panelH, m_panelR,
                                        sf::Color(30, 35, 60, 165),
                                        sf::Color(22, 26, 48, 180), 12);
    UIProcedural::buildRoundedRectangleOutline(m_panelOutlineVA, m_panelX, m_panelY,
                                               m_panelW, m_panelH, m_panelR, 2.0f,
                                               sf::Color(245, 200, 90, 150),
                                               sf::Color(250, 156, 223, 130), 12);

    m_btnW = menuMin(560.0f, m_panelW - 80.0f);
    float gap = 14.0f;
    float btnH = menuMin(64.0f, (m_panelH - 44.0f - 5.0f * gap) / (float)BUTTON_COUNT);
    if (btnH < 36.0f) btnH = 36.0f;
    m_btnH = btnH;

    float totalH = BUTTON_COUNT * m_btnH + (BUTTON_COUNT - 1) * gap;
    float startY = m_panelY + (m_panelH - totalH) * 0.5f;

    for (int i = 0; i < BUTTON_COUNT; ++i) {
        m_btnX[i] = m_panelX + (m_panelW - m_btnW) * 0.5f;
        m_btnY[i] = startY + i * (m_btnH + gap);
        rebuildButton(i);

        if (m_btnText[i] != nullptr) {
            sf::FloatRect b = m_btnText[i]->getLocalBounds();
            m_btnText[i]->setOrigin(b.left + b.width * 0.5f, b.top + b.height * 0.5f);
            m_btnText[i]->setPosition(m_btnX[i] + m_btnW * 0.5f,
                                      m_btnY[i] + m_btnH * 0.5f);
        }
    }

    if (!m_fontLoaded) return;

    auto placeCenter = [](sf::Text* txt, float cx, float topY) {
        if (txt == nullptr) return;
        sf::FloatRect b = txt->getLocalBounds();
        txt->setOrigin(b.left + b.width * 0.5f, b.top);
        txt->setPosition(cx, topY);
    };

    placeCenter(m_titleText,    windowWidth * 0.5f, 20.0f);
    placeCenter(m_subtitleText, windowWidth * 0.5f, 96.0f);
    placeCenter(m_taglineText,  windowWidth * 0.5f, 142.0f);
    placeCenter(m_footerText,   windowWidth * 0.5f, windowHeight - 42.0f);
}

void MainMenuScreen::rebuildButton(int index) {
    if (index < 0 || index >= BUTTON_COUNT) return;

    float inset = (m_pressedIndex == index) ? 2.0f : 0.0f;
    float x = m_btnX[index] + inset;
    float y = m_btnY[index] + inset;
    float w = m_btnW - inset * 2.0f;
    float h = m_btnH - inset * 2.0f;
    float r = h * 0.5f;
    float t = m_hoverProgress[index];

    sf::Color normalL(140, 66, 157);
    sf::Color normalR(211, 100, 197);
    sf::Color hoverL(170, 85, 192);
    sf::Color hoverR(235, 125, 222);

    sf::Color fillL = UIProcedural::lerpColor(normalL, hoverL, t);
    sf::Color fillR = UIProcedural::lerpColor(normalR, hoverR, t);

    UIProcedural::buildRoundedRectangle(m_btnBodyVA[index], x, y, w, h, r, fillL, fillR, 14);

    sf::Color outlineNormal(255, 235, 248, 80);
    sf::Color outlineHover(255, 240, 250, 240);
    sf::Color outlineCol = UIProcedural::lerpColor(outlineNormal, outlineHover, t);

    float thickness = 2.0f + 1.0f * t;
    UIProcedural::buildRoundedRectangleOutline(m_btnOutlineVA[index], x, y, w, h, r,
                                               thickness, outlineCol, outlineCol, 14);

    if (t > 0.01f) {
        float pad = 6.0f * t;
        sf::Uint8 glowAlpha = static_cast<sf::Uint8>(85.0f * t);
        sf::Color glowCol(220, 110, 205, glowAlpha);
        UIProcedural::buildRoundedRectangleOutline(m_btnGlowVA[index], x - pad, y - pad,
                                                   w + pad * 2.0f, h + pad * 2.0f,
                                                   r + pad, pad, glowCol, glowCol, 14);
    }
    else {
        m_btnGlowVA[index].clear();
    }
}

int MainMenuScreen::hitTest(float px, float py) const {
    for (int i = 0; i < BUTTON_COUNT; ++i) {
        if (px >= m_btnX[i] && px <= m_btnX[i] + m_btnW &&
            py >= m_btnY[i] && py <= m_btnY[i] + m_btnH) {
            return i;
        }
    }
    return -1;
}

void MainMenuScreen::activate(int index) {
    if (index < 0 || index >= BUTTON_COUNT) return;

    if (index == 0)      m_nextScreen = ScreenID::CAMPAIGN_MAP;
    else if (index == 1) m_nextScreen = ScreenID::SANDBOX;
    else if (index == 2) m_nextScreen = ScreenID::SETTINGS;
    else if (index == 3) m_quitRequested = true;
    else if (index == 4) m_nextScreen = ScreenID::ENDLESS;
    else if (index == 5) m_nextScreen = ScreenID::LEADERBOARD;

    cout << "[MainMenuScreen] Selected: " << MENU_LABELS[index] << endl;
}

void MainMenuScreen::update(float dt) {
    m_animTime += dt;

    bool changed = false;
    for (int i = 0; i < BUTTON_COUNT; ++i) {
        float target = (i == m_selected) ? 1.0f : 0.0f;
        float previous = m_hoverProgress[i];

        m_hoverProgress[i] += (target - m_hoverProgress[i]) * ((dt * 12.0f < 1.0f) ? dt * 12.0f : 1.0f);

        if (m_hoverProgress[i] - target < 0.002f && target - m_hoverProgress[i] < 0.002f) {
            m_hoverProgress[i] = target;
        }

        if (m_hoverProgress[i] != previous) {
            rebuildButton(i);
            changed = true;
        }
    }

    if (changed && m_fontLoaded) {
        // keep button labels centred after a rebuild
        for (int i = 0; i < BUTTON_COUNT; ++i) {
            if (m_btnText[i] != nullptr) {
                m_btnText[i]->setPosition(m_btnX[i] + m_btnW * 0.5f,
                                          m_btnY[i] + m_btnH * 0.5f);
            }
        }
    }

    if (m_fontLoaded) {
        float pulse = (std::sin(m_animTime * 2.2f) + 1.0f) * 0.5f;
        sf::Uint8 alpha = static_cast<sf::Uint8>(110 + 45 * pulse);
        UIProcedural::buildRoundedRectangleOutline(m_panelOutlineVA, m_panelX, m_panelY,
                                                   m_panelW, m_panelH, m_panelR, 2.0f,
                                                   sf::Color(245, 200, 90, alpha),
                                                   sf::Color(250, 156, 223, alpha), 12);
    }
}

void MainMenuScreen::handleEvent(const sf::Event& event, const sf::RenderWindow& window) {
    if (event.type == sf::Event::MouseMoved) {
        sf::Vector2f mp = window.mapPixelToCoords(sf::Vector2i(event.mouseMove.x, event.mouseMove.y));
        int hit = hitTest(mp.x, mp.y);
        if (hit >= 0) m_selected = hit;
    }
    else if (event.type == sf::Event::MouseButtonPressed) {
        if (event.mouseButton.button == sf::Mouse::Left) {
            sf::Vector2f mp = window.mapPixelToCoords(sf::Vector2i(event.mouseButton.x, event.mouseButton.y));
            m_pressedIndex = hitTest(mp.x, mp.y);
            if (m_pressedIndex >= 0) {
                m_selected = m_pressedIndex;
                rebuildButton(m_pressedIndex);
            }
        }
    }
    else if (event.type == sf::Event::MouseButtonReleased) {
        if (event.mouseButton.button == sf::Mouse::Left) {
            sf::Vector2f mp = window.mapPixelToCoords(sf::Vector2i(event.mouseButton.x, event.mouseButton.y));
            int released = hitTest(mp.x, mp.y);

            int wasPressed = m_pressedIndex;
            m_pressedIndex = -1;
            if (wasPressed >= 0) rebuildButton(wasPressed);

            if (released >= 0 && released == wasPressed) {
                activate(released);
            }
        }
    }
    else if (event.type == sf::Event::KeyPressed) {
        if (event.key.code == sf::Keyboard::Up) {
            m_selected = (m_selected + BUTTON_COUNT - 1) % BUTTON_COUNT;
        }
        else if (event.key.code == sf::Keyboard::Down) {
            m_selected = (m_selected + 1) % BUTTON_COUNT;
        }
        else if (event.key.code == sf::Keyboard::Return || event.key.code == sf::Keyboard::Space) {
            activate(m_selected);
        }
        else if (event.key.code == sf::Keyboard::Escape) {
            m_quitRequested = true;
        }
    }
}

int MainMenuScreen::getNextScreen() const {
    return m_nextScreen;
}

void MainMenuScreen::resetNextScreen() {
    m_nextScreen = ScreenID::NONE;
}

void MainMenuScreen::onEnter() {
    m_nextScreen = ScreenID::NONE;
    m_selected = 0;
    m_pressedIndex = -1;
    m_animTime = 0.0f;

    for (int i = 0; i < BUTTON_COUNT; ++i) {
        m_hoverProgress[i] = (i == 0) ? 1.0f : 0.0f;
        rebuildButton(i);
    }
}

void MainMenuScreen::draw(sf::RenderWindow& window) {
    sf::Vector2u curSize = window.getSize();
    if (menuAbs((float)curSize.x - m_windowSize.x) > 1.0f ||
        menuAbs((float)curSize.y - m_windowSize.y) > 1.0f) {
        updateLayout((float)curSize.x, (float)curSize.y);
    }

    window.draw(m_solidBackground);
    if (m_hasBgTexture && m_bgSprite != nullptr) {
        window.draw(*m_bgSprite);
    }

    // Dark scrim keeps the panel and text readable over the art.
    sf::RectangleShape scrim(sf::Vector2f(m_windowSize.x, m_windowSize.y));
    scrim.setFillColor(sf::Color(10, 13, 28, 120));
    window.draw(scrim);

    window.draw(m_panelBodyVA);
    window.draw(m_panelOutlineVA);

    if (m_fontLoaded) {
        if (m_titleText)    window.draw(*m_titleText);
        if (m_subtitleText) window.draw(*m_subtitleText);
        if (m_taglineText) {
            GameFonts::drawGartuxText(window, m_taglineText->getString().toAnsiString(),
                m_taglineText->getPosition().x, m_taglineText->getPosition().y,
                m_taglineText->getCharacterSize(), m_taglineText->getFillColor(),
                m_taglineText->getStyle(), m_font, true, true);
        }
    }

    for (int i = 0; i < BUTTON_COUNT; ++i) {
        if (m_btnGlowVA[i].getVertexCount() > 0) window.draw(m_btnGlowVA[i]);
        window.draw(m_btnBodyVA[i]);
        window.draw(m_btnOutlineVA[i]);
        if (m_btnText[i] != nullptr) window.draw(*m_btnText[i]);
    }

    // Focus caret: non-colour signal for the keyboard selection.
    if (m_selected >= 0 && m_selected < BUTTON_COUNT) {
        m_caret.setPosition(m_btnX[m_selected] - 26.0f,
                            m_btnY[m_selected] + m_btnH * 0.5f - 8.0f);
        window.draw(m_caret);
    }

    if (m_fontLoaded && m_footerText) {
        GameFonts::drawGartuxText(window, m_footerText->getString().toAnsiString(),
            m_footerText->getPosition().x, m_footerText->getPosition().y,
            m_footerText->getCharacterSize(), m_footerText->getFillColor(),
            m_footerText->getStyle(), m_font, true, true);
    }
}
