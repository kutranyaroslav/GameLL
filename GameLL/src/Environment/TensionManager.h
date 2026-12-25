//
// Created by mariakutran on 23.12.2026.
//

#ifndef GAMELL_TENSIONMANAGER_H
#define GAMELL_TENSIONMANAGER_H
#include "EnvironmentTypes.h"
#include "EnvironmentContext.h"
namespace gamell::environment {
    class TensionManager {
    public:
        void Update(float i_deltaTime,
            const PlayerSignals& i_signals,
            bool i_safeRoom);
        void Reset();
        float GetTention() const noexcept;
        float GetTargetTention() const noexcept;
        TensionPhase GetTentionPhase() const noexcept;
    private:
        float CalculateTarget( const PlayerSignals& i_signals,bool i_saveRoom)const;
        void UpdatePhase(float i_deltaTime);
        void SetPhase(TensionPhase i_phase);

        float m_tension = 8.f;
        float m_targetTension = 8.f;
        float m_accumulator = 0.f;
        float m_phaseTime = 0.f;
        TensionPhase m_phase = TensionPhase::Calm;

        static constexpr float UPDATE_INTERVAL = 0.5f;


    };
}

#endif //GAMELL_TENSIONMANAGER_H
