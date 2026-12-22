#include "dev/Profiler.h"
#include "Game.h"
#ifdef GAMELL_ENABLE_3D
#include "Model3D/ECS.h"
#endif
#include "SimulationTime.h"
#include <filesystem>
#include "MapGenerator.h"
#include "S_Sound.h"
#include "S_Interaction.h"
#include "S_Lighting.h"
#include "Settings.h"
#include "C_Position.h"
#include "C_State.h"
#include "C_Movable.h"
#include "InputNames.h"
#include <SFML/Audio/Listener.hpp>
#include <cmath>
#include <iostream>
#include <sstream>
#include <unordered_map>
#include <algorithm>
#include <cstdlib>
#include "C_SpriteSheet.h"

Game::Game() : m_window(),
               m_stateManager(&m_context),
               m_guiManager(m_window.GetEventManager(), &m_context), m_soundManager(&m_audioManager),
               m_world(&m_context),
               m_entityManager(&m_systemManager, &m_textureManager, &m_inventoryManager),
               m_craftManager(&m_itemManager), m_inventoryManager(&m_itemManager, &m_craftManager) {
    manualFrame = 0;
    m_systemManager.SetEntityManager(&m_entityManager);
    m_context.m_jobs = &m_jobs;
    m_context.m_wind = &m_window;
    m_context.m_eventManager = m_window.GetEventManager();
    m_context.m_eventManager->SetContext(&m_context);
    m_context.m_textbox = m_window.GetTextbox();
    m_context.m_textureManager = &m_textureManager;
    m_context.m_stateManager = &m_stateManager;
    m_context.m_entityManager = &m_entityManager;
    m_context.m_systemManager = &m_systemManager;
    m_context.m_guiManager = &m_guiManager;
    m_context.m_fontManager = &m_fontManager;
    m_context.m_soundManager = &m_soundManager;
    m_context.m_world = &m_world;
    m_context.m_shaderManager = &m_shaderManager;
    m_context.m_itemManager = &m_itemManager;
    m_context.m_inventoryManager = &m_inventoryManager;
    m_context.m_craftManager = &m_craftManager;
    m_context.m_skeletonManager = &m_skeletonManager;
    //to load materials for interaction object we must do it here 
    m_systemManager.GetSystem<S_Interaction>(System::Interaction)->LoadMaterials();
    //TO DO Erase after developement done
    m_systemManager.SetSharedContext(&m_context);
    m_context.m_errorLogManager->GetInstance()->createFile(Utils::GetWorkingDirectory() + "src/dev/devlog.txt");
    m_systemManager.GetSystem<S_Sound>(System::Sound)->SetUp(&m_audioManager, &m_soundManager);
    m_systemManager.GetSystem<S_Interaction>(System::Interaction)->InjectCallback();
    m_stateManager.SwitchTo(StateType::MainMenu);
    m_window.SetSharedContext(&m_context);
    m_window.SetGameViewSize(sf::Vector2f(480.f, 270.f));
    m_inventoryManager.SetContext(&m_context);
    ApplySettings();
}

void Game::ApplySettings() {
    GAMELL_PROFILE_SCOPE("Settings / apply");
    Settings &settings = Settings::Get();
    settings.Load();
    m_window.SetFramePacing(settings.m_verticalSync, settings.m_frameLimit);
    if (settings.m_fullscreen != m_window.IsFullScreen()) { m_window.ToggleFullScreen(nullptr); }
    sf::Listener::setGlobalVolume(static_cast<float>(settings.m_volume));
    m_window.GetFeedback().SetShakeEnabled(settings.m_screenShake);
    m_window.SetImageStyle(static_cast<Window::ImageStyle>(settings.m_imageStyle));
    if (auto *lighting = m_systemManager.GetSystem<S_Lighting>(System::Lighting)) { lighting->SetShadows(settings.m_shadows); }
}

Game::~Game() {
    m_jobs.Shutdown();
    // State GUI/font/event resources must be released while their managers live.
    m_stateManager.ClearStates();
    m_fontManager.ReleaseResource("Main");
    m_context.m_errorLogManager->GetInstance()->Close();
}

void Game::Update() {
    GAMELL_PROFILE_SCOPE("Game / update");
    m_window.Update();
    // Alt-tabbing away mid-game pauses it, as players expect.
    const bool focused = m_window.IsFocused();
    if (m_wasFocused && !focused && !m_smokeActive) {
        BaseState *current = m_stateManager.GetCurrentState();
        if (current && current->GetState() == StateType::Game) { m_stateManager.SwitchTo(StateType::Paused); }
    }
    m_wasFocused = focused;
    // A long frame (loading a map, dragging the window, a debugger pause) must not
    // move the simulation in one huge step: cap it, then advance in steps of at
    // most 1/60 s so movement and collision stay stable at any frame rate.
    const float frame = SimulationTime::Clamp(m_elapsed).asSeconds();
    GAMELL_PROFILE_COUNT(discardedUs, (m_elapsed - SimulationTime::Clamp(m_elapsed)).asMicroseconds());
    GAMELL_PROFILE_COUNT(renderSeconds, m_elapsed.asMicroseconds() / 1.e6);
    m_context.m_guiManager->Update(frame);
    {
        GAMELL_PROFILE_SCOPE("GUI / event processing");
        GUI_Event event;
        while (m_context.m_guiManager->PollEvent(event)) {
            m_window.GetEventManager()->HandleEvent(event);
        }
    }
    const int steps = SimulationTime::Advance(m_elapsed, [this](sf::Time dt) {
        if (m_smokeActive && m_smokeRate) { m_smokeSimUs += dt.asMicroseconds(); }
        GAMELL_PROFILE_SCOPE("Simulation / substep");
        m_stateManager.Update(dt);
        m_world.Update(dt.asSeconds());
    });
    GAMELL_PROFILE_PLOT("Simulation / steps", steps);
    (void)steps;
    m_soundManager.Update(frame);
    m_window.GetFeedback().Update(frame);
}

Window *Game::getWindow() {
    return &m_window;
}

void Game::Render() {
    GAMELL_PROFILE_SCOPE("Game / rendering");
    // Menus and the editor draw only GUI: skip the scene, light map, bloom and
    // composite passes when no visible state draws the world.
    const bool drawScene = m_stateManager.VisibleStatesDrawScene();
    m_window.BeginDraw(drawScene);
    m_stateManager.Draw();
    if (drawScene) {
        m_window.DisplayScene();
        m_window.DrawFlash();
    }
    // After the scene is finished, before the GUI: neither is post processed.
    m_stateManager.DrawOverlay();
    m_window.GetRenderWindow()->setView(*m_window.GetUIView());
    m_context.m_guiManager->Draw(m_window.GetRenderWindow());
    m_stateManager.DrawAboveGUI();

    if (!m_pendingScreenshot.empty()) {
        GAMELL_PROFILE_SCOPE("Screenshot / GPU readback and save");
        sf::RenderWindow *window = m_window.GetRenderWindow();
        sf::Texture capture;
        if (capture.create(window->getSize().x, window->getSize().y)) {
            capture.update(*window);
            if (capture.copyToImage().saveToFile(m_pendingScreenshot)) {
                std::cout << "Saved screenshot " << m_pendingScreenshot << std::endl;
            }
        }
        m_pendingScreenshot.clear();
    }
    m_window.EndDraw();
}

void Game::LateUpdate() {
    GAMELL_PROFILE_SCOPE("Game / late update");
    m_stateManager.ProcessRequests();
#ifdef TRACY_ENABLE
    const auto sample = m_jobs.Sample();
    GAMELL_PROFILE_PLOT("Jobs / pending at frame end", sample.pending);
    GAMELL_PROFILE_PLOT("Jobs / peak queue depth", sample.peakQueued);
    GAMELL_PROFILE_PLOT("Jobs / queued at frame end", sample.queued);
    GAMELL_PROFILE_PLOT("Jobs / peak concurrent workers", sample.peakRunning);
    GAMELL_PROFILE_PLOT("Jobs / enqueue ms", sample.submitMs);
    GAMELL_PROFILE_PLOT("Jobs / completed", sample.jobs);
    GAMELL_PROFILE_PLOT("Jobs / worker count", m_jobs.Workers());
    GAMELL_PROFILE_PLOT("Jobs / worker active ms", sample.workerMs);
    GAMELL_PROFILE_PLOT("Jobs / utilization percent", sample.utilization);
    GAMELL_PROFILE_PLOT("Jobs / main wait ms", sample.waitMs);
#endif
    AdvanceSmokeScript();
    CheckVerticalSync();
    RestartClock();
}

// Some drivers ignore the vertical sync request. If frames keep arriving much
// faster than any display refreshes, cap them instead of burning a full core.
void Game::CheckVerticalSync() {
    if (m_smokeActive || m_vsyncChecked || !m_window.IsVerticalSync()) { return; }
    m_vsyncSampleTime += m_elapsed.asSeconds();
    if (++m_vsyncSampleFrames < 240) { return; }
    const float average = m_vsyncSampleTime / static_cast<float>(m_vsyncSampleFrames);
    m_vsyncChecked = true;
    if (average < 1.f / 400.f) {
        std::cout << "Vertical sync has no effect here; capping at 240 frames per second" << std::endl;
        m_window.SetFrameLimitFallback(240);
    }
}

bool Game::SetSmokeScript(const std::string &i_script) {
    static const std::unordered_map<std::string, StateType> states = {
        {"menu", StateType::MainMenu}, {"game", StateType::Game}, {"paused", StateType::Paused},
        {"developement", StateType::Developement}, {"editor", StateType::Developement},
        {"examine", StateType::Examine},
    };
    std::vector<SmokeStep> steps;
    std::stringstream script(i_script);
    std::string step;
    while (std::getline(script, step, ',')) {
        std::vector<std::string> parts;
        std::stringstream fields(step);
        std::string field;
        while (std::getline(fields, field, ':')) { parts.push_back(field); }
        SmokeStep parsed{StateType::MainMenu, "", "", 0, 0};
        try {
#ifdef GAMELL_ENABLE_3D
            if (parts.size() == 3 && parts[0] == "clip" && !parts[1].empty()) {
                // A colon cannot occur in a normal press binding.
                parsed.m_binding = "clip:" + parts[1];
                parsed.m_frames = static_cast<unsigned int>(std::stoul(parts[2]));
            } else
#endif
            if (parts.size() == 3 && parts[0] == "press") {
                parsed.m_binding = parts[1];
                parsed.m_frames = static_cast<unsigned int>(std::stoul(parts[2]));
            } else if (parts.size() == 4 && parts[0] == "aim") {
                parsed.m_aim = true;
                parsed.m_aimAt = sf::Vector2f(std::stof(parts[1]), std::stof(parts[2]));
                parsed.m_frames = static_cast<unsigned int>(std::stoul(parts[3]));
            } else if (parts.size() == 4 && parts[0] == "give") {
                parsed.m_give = parts[1];
                parsed.m_amount = std::stoi(parts[2]);
                parsed.m_frames = static_cast<unsigned int>(std::stoul(parts[3]));
            } else if (parts.size() == 3 && parts[0] == "hurt") {
                parsed.m_damage = std::stoi(parts[1]);
                parsed.m_frames = static_cast<unsigned int>(std::stoul(parts[2]));
            } else if (parts.size() == 3 && parts[0] == "key") {
                if (InputNames::CodeFromName(InputNames::Device::Keyboard, parts[1]) < 0) { return false; }
                parsed.m_key = parts[1];
                parsed.m_frames = static_cast<unsigned int>(std::stoul(parts[2]));
            } else if (parts.size() == 3 && parts[0] == "shot") {
                parsed.m_screenshot = parts[1];
                parsed.m_frames = static_cast<unsigned int>(std::stoul(parts[2]));
            } else if (parts.size() == 2 && parts[0] == "where") {
                parsed.m_where = true;
                parsed.m_frames = static_cast<unsigned int>(std::stoul(parts[1]));
            } else if (parts.size() == 2) {
                const auto state = states.find(parts[0]);
                if (state == states.end()) { return false; }
                parsed.m_state = state->second;
                parsed.m_frames = static_cast<unsigned int>(std::stoul(parts[1]));
            } else {
                return false;
            }
        } catch (const std::exception &) {
            return false;
        }
        steps.push_back(parsed);
    }
    if (steps.empty()) { return false; }
    // Measure the engine, not the display: no vertical sync or frame cap, and
    // leave the player's saved settings alone.
    m_window.SetFramePacing(false, 0);
    // Optional real-time smoke pacing. Normal gameplay and uncapped benchmarks
    // never sleep here. Use absolute deadlines so rounding does not accumulate.
    if (const char *value = std::getenv("GAMELL_SMOKE_FPS")) {
        char *end = nullptr;
        const auto rate = std::strtoul(value,&end,10);
        if (end != value && !*end && rate >= 1 && rate <= 1000) { m_smokeRate = unsigned(rate); }
    }
    Settings::Get().SetSavingEnabled(false);
    m_smokeSteps = std::move(steps);
    m_smokeStep = 0;
    m_smokeFrame = 0;
    m_smokeActive = true;
    StartSmokeStep();
    return true;
}

void Game::PrintSmokeFrameStats() const {
    if (m_smokeFrameMs.size() < 2) { return; }
    // The first frame includes start-up; leave it out.
    std::vector<float> frames(m_smokeFrameMs.begin() + 1, m_smokeFrameMs.end());
    std::sort(frames.begin(), frames.end());
    double total = 0.0;
    for (float ms: frames) { total += ms; }
    auto at = [&frames](double i_fraction) {
        return frames[std::min(frames.size() - 1, static_cast<std::size_t>(i_fraction * frames.size()))];
    };
    std::cout << "Frame times over " << frames.size() << " frames: avg " << total / frames.size()
            << " ms, p50 " << at(0.50) << " ms, p95 " << at(0.95) << " ms, p99 " << at(0.99)
            << " ms, max " << frames.back() << " ms" << std::endl;
}

void Game::StartSmokeStep() {
    const SmokeStep &step = m_smokeSteps[m_smokeStep];
#ifdef GAMELL_ENABLE_3D
    if (step.m_binding.rfind("clip:", 0) == 0) {
        auto *map = m_world.GetCurrentMap();
        auto *model = map && map->GetPlayerId() >= 0
            ? m_entityManager.GetComponent<C_Model3D>(map->GetPlayerId(), Component::Model3D) : nullptr;
        const auto semantic = step.m_binding.substr(5);
        if (!model || !model->pose || (semantic != "auto" && model->clip(semantic) < 0)) {
            std::cerr << "Smoke: unavailable 3D clip " << semantic << std::endl;
            m_window.Close();
            return;
        }
        model->preview = semantic == "auto" ? "" : model->pose->asset->clips[model->clip(semantic)].name;
        std::cout << "[clip] " << semantic << " -> " << model->preview << std::endl;
        return;
    }
#endif
    if (step.m_aim) {
        sf::RenderWindow *window = m_window.GetRenderWindow();
        sf::Mouse::setPosition(window->mapCoordsToPixel(step.m_aimAt, *m_window.GetGameView()), *window);
    } else if (!step.m_give.empty()) {
        const Items::ItemId item = m_itemManager.GetIdByStringId(step.m_give);
        if (item == Items::INVALID_ITEM_ID || !m_inventoryManager.AddItem(item, step.m_amount)) {
            std::cout << "Smoke: could not give " << step.m_amount << " " << step.m_give << std::endl;
        }
    } else if (step.m_damage > 0) {
        Map *map = m_world.GetCurrentMap();
        if (map && map->GetPlayerId() >= 0) {
            Message hit((MessageType) EntityMessage::Attack_Finished);
            hit.m_receiver = map->GetPlayerId();
            hit.m_int = step.m_damage;
            m_systemManager.GetMessageHandler()->Dispatch(hit);
        } else {
            std::cout << "Smoke: no player to hurt" << std::endl;
        }
    } else if (step.m_where) {
        Map *map = m_world.GetCurrentMap();
        const int player = map ? map->GetPlayerId() : -1;
        auto *position = player >= 0 ? m_entityManager.GetComponent<C_Position>(player, Component::Position) : nullptr;
        auto *state = player >= 0 ? m_entityManager.GetComponent<C_State>(player, Component::State) : nullptr;
        if (position) {
            std::cout << "Smoke: player " << player << " at " << position->GetPosition().x << ' '
                      << position->GetPosition().y << " state "
                      << (state ? static_cast<int>(state->GetState()) : -1);
            if (auto *movable = m_entityManager.GetComponent<C_Movable>(player, Component::Movable)) {
                std::cout << " velocity " << movable->GetVelocity().x << ' ' << movable->GetVelocity().y;
            }
            std::cout << std::endl;
        } else {
            std::cout << "Smoke: no player" << std::endl;
        }
    } else if (!step.m_key.empty()) {
        sf::Event event{};
        event.type = sf::Event::KeyPressed;
        event.key.code = static_cast<sf::Keyboard::Key>(
            InputNames::CodeFromName(InputNames::Device::Keyboard, step.m_key));
        m_window.GetEventManager()->HandleEvent(event);
        event.type = sf::Event::KeyReleased;
        m_window.GetEventManager()->HandleEvent(event);
    } else if (!step.m_screenshot.empty()) {
        m_pendingScreenshot = step.m_screenshot;
    } else if (step.m_binding.empty()) {
        m_stateManager.SwitchTo(step.m_state);
    } else if (!m_window.GetEventManager()->Trigger(step.m_binding)) {
        std::cout << "Smoke: nothing is bound to " << step.m_binding << " in this state" << std::endl;
    }
}

void Game::AdvanceSmokeScript() {
    if (!m_smokeActive) { return; }
    if (m_smokeRate) {
        m_smokeElapsedUs += m_elapsed.asMicroseconds();
        if (m_smokeFrameMs.empty()) { m_paceClock.restart(); }
        else {
            const auto deadline = sf::microseconds(sf::Int64(m_smokeFrameMs.size())*1000000 / m_smokeRate);
            const auto remaining = deadline - m_paceClock.getElapsedTime();
            if (remaining > sf::Time::Zero) {
                GAMELL_PROFILE_SCOPE("Smoke / pace");
                sf::sleep(remaining);
            }
        }
    }
    m_smokeFrameMs.push_back(m_frameClock.restart().asSeconds() * 1000.f);
    if (++m_smokeFrame < m_smokeSteps[m_smokeStep].m_frames) { return; }
    m_smokeFrame = 0;
    if (++m_smokeStep >= m_smokeSteps.size()) {
        m_smokeActive = false;
        PrintSmokeFrameStats();
        if (m_smokeRate && m_world.GetCurrentMap()) {
            const int player = m_world.GetCurrentMap()->GetPlayerId();
            const auto sheet = player < 0 ? nullptr :
                m_entityManager.GetComponent<C_SpriteSheet>(player,Component::SpriteSheet);
            auto *clip = sheet && sheet->GetSpriteSheet() ? sheet->GetSpriteSheet()->GetCurrentAnim() : nullptr;
            if (clip) {
                std::cout << "Smoke timing: rate=" << m_smokeRate << " elapsed_us=" << m_smokeElapsedUs
                          << " simulation_us=" << m_smokeSimUs << " clip=" << clip->GetName()
                          << " period_us=" << clip->PeriodUs() << " transitions=" << clip->Transitions()
                          << " frame=" << clip->GetCurrentFrame() << " phase_us=" << clip->PhaseUs() << std::endl;
            }
        }
        std::cout << "Smoke script finished" << std::endl;
        m_window.Close();
        return;
    }
    StartSmokeStep();
}

void Game::RestartClock() {
    m_elapsed = m_clock.restart();
    if (m_context.m_mapLoaded) {
        m_context.m_mapLoaded = false;
        m_elapsed = sf::Time::Zero;
    }
}

bool Game::SetStartMap(const std::string &i_name) {
    if (i_name.empty() || i_name.find_first_of("/\\.") != std::string::npos) { return false; }
    if (i_name != MapGenerator::RandomMapName &&
        !std::filesystem::exists(Utils::GetWorkingDirectory() + "Assets/maps/" + i_name + ".map")) { return false; }
    m_world.SetStartMap(i_name);
    return true;
}

void Game::SetMapSeed(std::uint32_t i_seed) {
    m_world.SetSeed(i_seed);
}
