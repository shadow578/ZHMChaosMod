#pragma once

#include "IChaosEffect.h"

#include <Glacier/ZMath.h>

#include <optional>
#include <string_view>
#include <vector>

struct STeleportTarget
{
    std::string_view m_sName;
    float4 m_vPosition;
};

struct SSceneTeleportTargetsInfo
{
    std::string_view m_sScene;
    std::vector<STeleportTarget> m_aTargets;
};

class ZTeleportToSightEffect : public IChaosEffect
{
  public:
    void OnEnterScene(const std::string_view& p_sScene) override;
    void OnClearScene() override;
    bool Available() const override;

    void OnDrawDebugUI() override;
    void Start() override;
    void Stop() override;

    std::string GetDisplayName(const bool p_bVoting) const override;

    EDuration GetDuration() const override
    {
        return EDuration::OneShot;
    }

  private:
    std::string m_sCurrentScene;
    std::optional<SSceneTeleportTargetsInfo> m_oCurrentMapInfo;
    std::optional<STeleportTarget> m_oNextTarget;

    void PickNextTarget();
};
