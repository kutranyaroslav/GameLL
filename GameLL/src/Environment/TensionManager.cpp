//
// Created by mariakutran on 23.12.2026.
//

#include "TensionManager.h"
#include <cmath>
#include <algorithm>

namespace gamell::environment {
    namespace {
        float Normalize(float value) {
            return std::clamp(value, 0.f, 1.f);
        }
    }

    float TensionManager::CalculateTarget(
        const PlayerSignals &i_signals,
        bool i_saveRoom
    ) const {
        const float raw =
                Normalize(i_signals.healthDeficit) * 11.f +
                Normalize(i_signals.ammoDeficit) * 9.f +

                Normalize(i_signals.recentCombat) * 11.f +
                Normalize(i_signals.recentDamage) * 15.f +

                Normalize(i_signals.darkExposure) * 11.f +
                Normalize(i_signals.playerNoise) * 7.f +

                Normalize(i_signals.enemyProximity) * 14.f +

                Normalize(i_signals.sinceDanger) * 5.f +
                Normalize(i_signals.sinceSaveRoom) * 5.f +

                Normalize(i_signals.unknownArea) * 5.f +
                Normalize(i_signals.storyPressure) * 7.f;

        float target = 8.f + raw * 0.92f;
        if (i_saveRoom) {
            target -= 25.f;
        }
        return std::clamp(target, 0.f, 100.f);
    }

    void TensionManager::Update(float i_deltaTime,
                                const PlayerSignals &i_signals, bool i_saveRoom) {
        if (!std::isfinite(i_deltaTime) ||
            i_deltaTime <= 0.f ||
            !i_signals.alive) {
            return;
        }

        m_accumulator += i_deltaTime;
        while (m_accumulator >= UPDATE_INTERVAL) {
            m_accumulator -= UPDATE_INTERVAL;
            m_targetTension = CalculateTarget(i_signals, i_saveRoom);
            bool increasing = m_targetTension > m_tension;
            const float tau = increasing ? 24.f : (i_saveRoom ? 16.f : 42.f);
            const float alpha = 1.f - std::exp(-UPDATE_INTERVAL / tau);
            m_tension += (m_targetTension - m_tension) * alpha;
            m_tension = std::clamp(m_tension, 0.f, 100.f);
            UpdatePhase(UPDATE_INTERVAL);
        }
    }

    void TensionManager::SetPhase(TensionPhase i_phase) {
        if (m_phase == i_phase) { return; }
        m_phase = i_phase;
        m_phaseTime = 0;
    }

    void TensionManager::UpdatePhase(float i_deltaTime) {
        m_phaseTime += i_deltaTime;
        switch (m_phase) {
            case TensionPhase::Calm: {
                if (m_tension >= 25) {
                    SetPhase(TensionPhase::Unease);
                }
                break;
            }
            case TensionPhase::Unease: {
                if (m_tension >= 45) {
                    SetPhase(TensionPhase::BuildUp);
                } else if (m_tension <= 18.f) {
                    SetPhase(TensionPhase::Calm);
                }
                break;
            }
            case TensionPhase::BuildUp: {
                if (m_tension >= 70) {
                    SetPhase(TensionPhase::Peak);
                } else if (m_tension <= 37) {
                    SetPhase(TensionPhase::Unease);
                }
                break;
            }
            case TensionPhase::Peak: {
                if (m_tension <= 58.f ||
                    m_phaseTime >= 25.f) {
                    SetPhase(TensionPhase::Recovery);
                }
                break;
            }
            case TensionPhase::Recovery: {
                if (m_phaseTime >= 35.f) {
                    if (m_tension <= 18.f) {
                        SetPhase(TensionPhase::Calm);
                    } else if (m_tension <= 48.f) {
                        SetPhase(TensionPhase::Unease);
                    }
                }

                break;
            }
        }
    }

    void TensionManager::Reset() {
        m_tension = 8.f;
        m_targetTension = 8.f;
        m_accumulator = 0.f;
        m_phaseTime = 0.f;
        m_phase = TensionPhase::Calm;
    }

    float TensionManager::GetTention() const noexcept {
        return m_tension;
    }

    float TensionManager::GetTargetTention() const noexcept {
        return m_targetTension;
    }

    TensionPhase TensionManager::GetTentionPhase() const noexcept {
        return m_phase;
    }
}
