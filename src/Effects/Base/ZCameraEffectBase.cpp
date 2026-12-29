#include "ZCameraEffectBase.h"

#include <imgui.h>
#include <Logging.h>
#include <Globals.h>

#include <Glacier/ZModule.h>
#include <Glacier/ZScene.h>
#include <Glacier/SExternalReferences.h>

#include "Helpers/Utils.h"
#include "Helpers/CameraUtils.h"
#include "Helpers/EntityUtils.h"
#include "Entity/EntityIds.h"

#define TAG "[ZCameraEffectBase] "

void ZCameraEffectBase::LoadResources()
{
    m_pCameraSpawner = ZTemplateEntitySpawner::Create<"[assembly:/templates/core/hm5camera.template?/compositeentity_norenderdestination.entitytemplate].pc_entitytype">();
}

bool ZCameraEffectBase::Available() const
{
    return IChaosEffect::Available() && m_pCameraSpawner && m_pCameraSpawner->IsAvailable();
}

void ZCameraEffectBase::Start()
{
    if (!EnsureCameraEntity())
    {
        Logger::Debug(TAG "Could not spawn camera entity.");
        return;
    }

    // only store the original camera once we know it's the right one, Stop() will switch back to it.
    ZEntityRef s_rActiveCamera;
    if (!Utils::GetActiveCamera(s_rActiveCamera))
    {
        Logger::Error(TAG "Could not get active camera entity.");
        return;
    }

    if (!Utils::IsMainHitmanCamera(s_rActiveCamera))
    {
        Logger::Error(TAG "Active camera entity is not the main Hitman camera, aborting");
        return;
    }

    m_OriginalCameraEntity = s_rActiveCamera;
    m_bEffectCameraActive = Utils::SetActiveCamera(m_EffectCameraEntity);
}

void ZCameraEffectBase::Stop()
{
    // if we never switched cameras, there's nothing to restore
    if (!m_bEffectCameraActive || !m_OriginalCameraEntity)
    {
        m_bEffectCameraActive = false;
        m_OriginalCameraEntity = {};
        return;
    }

    if (!Utils::SetActiveCamera(m_OriginalCameraEntity))
    {
        Logger::Error(TAG "Could not restore original camera entity.");
    }

    m_bEffectCameraActive = false;
    m_OriginalCameraEntity = {};
}

void ZCameraEffectBase::OnClearScene()
{
    m_bEffectCameraActive = false;
    m_EffectCameraEntity = {};
    m_OriginalCameraEntity = {};
    m_pCameraSpawner = nullptr;
}

void ZCameraEffectBase::OnDrawDebugUI()
{
    ImGui::TextUnformatted(fmt::format("Camera Prop: {}", m_pCameraSpawner->ToString()).c_str());

    ImGui::TextUnformatted(fmt::format("Effect Camera Active: {}", m_bEffectCameraActive ? "Yes" : "No").c_str());
    ImGui::TextUnformatted(fmt::format("Effect Camera Entity: {}", m_EffectCameraEntity ? "Valid" : "Invalid").c_str());
    ImGui::TextUnformatted(fmt::format("Original Camera Entity: {}", m_OriginalCameraEntity ? "Valid" : "Invalid").c_str());
}

bool ZCameraEffectBase::IsCompatibleWith(const IChaosEffect* p_pOther) const
{
    return IChaosEffect::IsCompatibleWith(p_pOther)
           // all camera effects are incompatible with each other
           && !Utils::IsInstanceOf<ZCameraEffectBase>(p_pOther);
}

bool ZCameraEffectBase::EnsureCameraEntity()
{
    // only once
    if (m_EffectCameraEntity)
    {
        return true;
    }

    const auto s_Scene = Globals::Hitman5Module->m_pEntitySceneContext->m_pScene;
    if (!s_Scene)
    {
        Logger::Debug(TAG "Scene not loaded.");
        return false;
    }

    if (!m_pCameraSpawner)
    {
        Logger::Debug(TAG "Camera spawner session not initialized.");
        return false;
    }

    auto m_CameraHolderEntity = m_pCameraSpawner->Spawn();
    if (!m_CameraHolderEntity)
    {
        Logger::Debug(TAG "Could not spawn camera entity.");
        return false;
    }

    // inside the template, grab camera entity "HM5MainCamera01"
    m_EffectCameraEntity = Utils::GetSubEntity(m_CameraHolderEntity, EntityId::HM3::CompositeEntityNoRenderDestination::HM5MainCamera01);
    if (!m_EffectCameraEntity)
    {
        Logger::Debug(TAG "Could not find camera entity in spawned entity.");
        return false;
    }

    // ensure the overhead camera entity implements
    auto s_CameraInterfaceRef = m_EffectCameraEntity.QueryInterface<ICameraEntity>();
    if (!s_CameraInterfaceRef)
    {
        Logger::Debug(TAG "Spawned camera entity does not implement ICameraEntity.");
        return false;
    }

    return true;
}
