#pragma once
#include "Effects/Base/Companion/ZActorUtilsEffectBase.h"

#include <functional>
#include <utility>

class ZSimpleAIModifierEffect : public ZActorUtilsEffectBase
{
  public:
    using FlagSetter = std::function<void(SZAIModifierActorBinding&)>;

    explicit ZSimpleAIModifierEffect(std::string p_sNameSuffix, std::string p_sDisplayName, FlagSetter p_FlagSetter)
        : m_sNameSuffix(p_sNameSuffix),
          m_sDisplayName(p_sDisplayName),
          m_FlagSetter(std::move(p_FlagSetter))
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
    const FlagSetter m_FlagSetter;
};
