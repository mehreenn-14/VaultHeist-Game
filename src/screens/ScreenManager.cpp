#include "screens/ScreenManager.h"
#include <iostream>
#include <cmath>

using namespace std;

ScreenManager::ScreenManager()
    : m_currentScreenId(ScreenID::NONE)
    , m_targetScreenId(ScreenID::NONE)
    , m_fadePhase(FadePhase::IDLE)
    , m_defaultFadeDuration(0.45f)
    , m_fadeDuration(0.45f)
    , m_fadeTimer(0.0f)
    , m_fadeAlpha(0.0f)
    , m_fadeColor(10, 13, 28) // #0A0D1C Deep indigo/navy
{
    for (int i = 0; i < MAX_SCREENS; ++i) {
        m_screens[i] = nullptr;
        m_ownsScreen[i] = false;
    }

    m_fadeOverlay.setFillColor(m_fadeColor);
}

ScreenManager::~ScreenManager() {
    if (m_currentScreenId >= 0 && m_currentScreenId < MAX_SCREENS && m_screens[m_currentScreenId] != nullptr) {
        m_screens[m_currentScreenId]->onExit();
    }
    for (int i = 0; i < MAX_SCREENS; ++i) {
        if (m_screens[i] != nullptr && m_ownsScreen[i]) {
            delete m_screens[i];
            m_screens[i] = nullptr;
        }
    }
}

void ScreenManager::registerScreen(int screenId, Screen* screen, bool takeOwnership) {
    if (screenId < 0 || screenId >= MAX_SCREENS) {
        cerr << "[ScreenManager] Error: Screen ID " << screenId << " out of valid range (0 to "
            << MAX_SCREENS - 1 << ")." << endl;
        return;
    }

    if (m_screens[screenId] == screen) {
        // Same pointer registered again: never delete it, just update ownership.
        m_ownsScreen[screenId] = takeOwnership;
    }
    else {
        if (m_screens[screenId] != nullptr) {
            if (m_currentScreenId == screenId) {
                m_screens[screenId]->onExit();
            }
            if (m_ownsScreen[screenId]) {
                delete m_screens[screenId];
            }
        }
        m_screens[screenId] = screen;
        m_ownsScreen[screenId] = takeOwnership;
    }

    // The first registered screen automatically becomes the initial screen.
    if (m_currentScreenId == ScreenID::NONE && screen != nullptr) {
        setInitialScreen(screenId);
    }
}

Screen* ScreenManager::getScreen(int screenId) {
    if (screenId >= 0 && screenId < MAX_SCREENS) {
        return m_screens[screenId];
    }
    return nullptr;
}

void ScreenManager::setInitialScreen(int screenId) {
    if (screenId < 0 || screenId >= MAX_SCREENS || m_screens[screenId] == nullptr) {
        cerr << "[ScreenManager] Error: Cannot set invalid initial screen ID: " << screenId << endl;
        return;
    }

    m_currentScreenId = screenId;
    m_fadePhase = FadePhase::IDLE;
    m_fadeAlpha = 0.0f;
    m_screens[m_currentScreenId]->onEnter();
    cout << "[ScreenManager] Initial active screen set to ID: " << screenId << endl;
}

bool ScreenManager::changeScreen(int targetScreenId, float fadeDuration) {
    if (targetScreenId < 0 || targetScreenId >= MAX_SCREENS || m_screens[targetScreenId] == nullptr) {
        cerr << "[ScreenManager] Error: Invalid target screen ID: " << targetScreenId << endl;
        return false;
    }

    if (m_currentScreenId == ScreenID::NONE) {
        setInitialScreen(targetScreenId);
        return true;
    }

    // Ignore requests while a fade is running (prevents the fade from restarting mid-way).
    if (m_fadePhase != FadePhase::IDLE) {
        return false;
    }

    if (targetScreenId == m_currentScreenId) {
        return false;
    }

    m_targetScreenId = targetScreenId;
    m_fadeDuration = (fadeDuration > 0.05f) ? fadeDuration : 0.05f;
    m_fadeTimer = 0.0f;
    m_fadePhase = FadePhase::FADE_OUT;

    cout << "[ScreenManager] Initiating fancy fade transition: Screen "
        << m_currentScreenId << " -> Screen " << m_targetScreenId << endl;
    return true;
}

bool ScreenManager::isQuitRequested() const {
    if (m_currentScreenId >= 0 && m_currentScreenId < MAX_SCREENS && m_screens[m_currentScreenId] != nullptr) {
        return m_screens[m_currentScreenId]->isQuitRequested();
    }
    return false;
}

float ScreenManager::evaluateEase(float t) const {
    if (t <= 0.0f) return 0.0f;
    if (t >= 1.0f) return 1.0f;
    const float PI = 3.14159265358979323846f;
    return 0.5f * (1.0f - std::cos(t * PI));
}

void ScreenManager::setFadeColor(const sf::Color& color) {
    m_fadeColor = color;
}

void ScreenManager::update(float dt) {
    if (m_fadePhase == FadePhase::FADE_OUT) {
        m_fadeTimer += dt;
        float progress = m_fadeTimer / m_fadeDuration;

        if (progress >= 1.0f) {
            progress = 1.0f;
            m_fadeAlpha = 255.0f;

            // Clean up the screen we are leaving so its "go to next" flag cannot linger.
            if (m_currentScreenId >= 0 && m_screens[m_currentScreenId] != nullptr) {
                m_screens[m_currentScreenId]->onExit();
                m_screens[m_currentScreenId]->resetNextScreen();
                m_screens[m_currentScreenId]->resetQuitRequest();
            }

            m_currentScreenId = m_targetScreenId;

            if (m_currentScreenId >= 0 && m_screens[m_currentScreenId] != nullptr) {
                m_screens[m_currentScreenId]->resetNextScreen();
                m_screens[m_currentScreenId]->resetQuitRequest();
                m_screens[m_currentScreenId]->onEnter();
            }

            m_fadePhase = FadePhase::FADE_IN;
            m_fadeTimer = 0.0f;
        }
        else {
            m_fadeAlpha = 255.0f * evaluateEase(progress);
        }

        if (m_currentScreenId >= 0 && m_screens[m_currentScreenId] != nullptr) {
            m_screens[m_currentScreenId]->update(dt);
        }
    }
    else if (m_fadePhase == FadePhase::FADE_IN) {
        m_fadeTimer += dt;
        float progress = m_fadeTimer / m_fadeDuration;

        if (progress >= 1.0f) {
            progress = 1.0f;
            m_fadeAlpha = 0.0f;
            m_fadePhase = FadePhase::IDLE;
            m_fadeTimer = 0.0f;
            cout << "[ScreenManager] Transition complete. Active screen is now: " << m_currentScreenId << endl;
        }
        else {
            m_fadeAlpha = 255.0f * (1.0f - evaluateEase(progress));
        }

        if (m_currentScreenId >= 0 && m_screens[m_currentScreenId] != nullptr) {
            m_screens[m_currentScreenId]->update(dt);
        }
    }
    else {
        if (m_currentScreenId >= 0 && m_currentScreenId < MAX_SCREENS && m_screens[m_currentScreenId] != nullptr) {
            Screen* current = m_screens[m_currentScreenId];
            current->update(dt);

            int nextRequested = current->getNextScreen();
            if (nextRequested != ScreenID::NONE) {
                if (nextRequested == m_currentScreenId || !changeScreen(nextRequested, m_defaultFadeDuration)) {
                    // Request was invalid or pointless: clear it so it doesn't repeat every frame.
                    current->resetNextScreen();
                }
            }
        }
    }
}

void ScreenManager::draw(sf::RenderWindow& window) {
    if (m_currentScreenId >= 0 && m_currentScreenId < MAX_SCREENS && m_screens[m_currentScreenId] != nullptr) {
        m_screens[m_currentScreenId]->draw(window);
    }

    if (m_fadePhase != FadePhase::IDLE || m_fadeAlpha > 0.5f) {
        sf::View prevView = window.getView();
        window.setView(window.getDefaultView());

        sf::Vector2u winSize = window.getSize();
        sf::Vector2f viewSize(static_cast<float>(winSize.x), static_cast<float>(winSize.y));

        m_fadeOverlay.setSize(viewSize);
        m_fadeOverlay.setPosition(0.0f, 0.0f);

        sf::Color curFadeCol = m_fadeColor;
        curFadeCol.a = static_cast<sf::Uint8>(m_fadeAlpha);
        m_fadeOverlay.setFillColor(curFadeCol);
        window.draw(m_fadeOverlay);

        float norm = m_fadeAlpha / 255.0f;
        if (norm > 0.1f) {
            float lineW = viewSize.x * norm;
            float lineH = 2.5f;
            m_neonAccentLine.setSize(sf::Vector2f(lineW, lineH));
            m_neonAccentLine.setOrigin(lineW * 0.5f, lineH * 0.5f);
            m_neonAccentLine.setPosition(viewSize.x * 0.5f, viewSize.y * 0.5f);

            sf::Uint8 lineAlpha = static_cast<sf::Uint8>(170.0f * norm);
            m_neonAccentLine.setFillColor(sf::Color(250, 156, 223, lineAlpha)); // #FA9CDF
            window.draw(m_neonAccentLine);
        }

        window.setView(prevView);
    }
}

void ScreenManager::handleEvent(const sf::Event& event, const sf::RenderWindow& window) {
    if (isTransitioning()) {
        return;
    }

    if (m_currentScreenId >= 0 && m_currentScreenId < MAX_SCREENS && m_screens[m_currentScreenId] != nullptr) {
        m_screens[m_currentScreenId]->handleEvent(event, window);
    }
}