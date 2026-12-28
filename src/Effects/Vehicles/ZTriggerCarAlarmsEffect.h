#pragma once
#include "IChaosEffect.h"

#include <Glacier/ZEntity.h>

#include <vector>

class ZTriggerCarAlarmsEffect : public IChaosEffect
{
  public:
    void OnEnterScene(const std::string_view& p_sScene) override;
    void OnClearScene() override;
    bool Available() const override;

    void Start() override;
    void Stop() override;

    void OnSlowUpdate(const float32 p_fDeltaTime, const float32 p_fEffectTimeRemaining) override;

    std::string GetDisplayName(const bool p_bVoting) const override
    {
        return "Oops! All Car Alarms";
    }

  private:
    std::vector<ZEntityRef> m_aVehicleCores;

    bool m_bActive = false;
};
