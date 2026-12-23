#pragma once
#include "Effects/Base/Companion/ZActorUtilsEffectBase.h"

#include <vector>

class ZSimpleAIGoalEffect : public ZActorUtilsEffectBase
{
  public:
    explicit ZSimpleAIGoalEffect(std::string p_sNameSuffix, std::string p_sDisplayName, EAIGoal p_eGoal, float32 p_fRadius = 50.f)
        : m_sNameSuffix(p_sNameSuffix),
          m_sDisplayName(p_sDisplayName),
          m_eGoal(p_eGoal),
          m_fRadius(p_fRadius)
    {
    }

    void Start() override;
    void Stop() override;

    bool IsCompatibleWith(const IChaosEffect* p_pOther) const override;

    EDuration GetDuration() const override
    {
        return EDuration::Short;
    }

    std::string GetName() const override
    {
        return IChaosEffect::GetName() + "_" + m_sNameSuffix;
    }

    std::string GetDisplayName(const bool p_bVoting) const override
    {
        return m_sDisplayName;
    }

  private:
    const std::string m_sNameSuffix;
    const std::string m_sDisplayName;
    const EAIGoal m_eGoal;
    const float m_fRadius;

    std::vector<TEntityRef<ZActor>> m_aAffectedActors;
};
