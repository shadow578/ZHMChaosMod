#pragma once
#include "Effects/Base/Companion/ZActorUtilsEffectBase.h"

#include "Helpers/Utils.h"

#include <unordered_set>

class ZResourceProvider;

class ZWickermanEffect : public ZActorUtilsEffectBase
{
  public:
    void LoadResources() override;
    void OnClearScene() override;
    bool Available() const override;

    void OnDrawDebugUI() override;

    void Start() override
    {
        m_bActive = true;
        m_sAffectedActors.clear();
    }
    void Stop() override
    {
        m_bActive = false;
        m_sAffectedActors.clear();
    }

    void OnSlowUpdate(const float32 p_fDeltaTime, const float32 p_fEffectTimeRemaining) override;

    EDuration GetDuration() const override
    {
        return EDuration::Short;
    }

    std::string GetDisplayName(const bool p_bVoting) const override
    {
        return "Wickerman";
    }

  private:
    std::unique_ptr<ZResourceProvider> m_pDeathAnimBurnResource;
    std::unordered_set<TEntityRef<ZActor>>  m_sAffectedActors;
    bool m_bActive = false;
    float m_fRadius = 15.f;
};
