#include "ZFixPlayerPositionUnlocker.h"

#include <Glacier/ZSpatialEntity.h>

#include "Registry.h"
#include "Helpers/Utils.h"
#include "Helpers/EntityUtils.h"
#include "Helpers/PlayerUtils.h"

void ZFixPlayerPositionUnlocker::Start()
{
    const auto& s_StartingLocation = Utils::ZEntityFinder()
                                         .EntityType("ZHeroSpawn")
                                         .FindFirst();

    if (!s_StartingLocation)
    {
        return;
    }

    const auto s_rPosition = Utils::GetProperty<TEntityRef<ZSpatialEntity>>(s_StartingLocation, "m_rPosition");
    if (!s_rPosition)
    {
        return;
    }

    if (const auto s_Player = Utils::GetLocalPlayer())
    {
        if (const auto s_SpatialEntity = s_Player.m_entityRef.QueryInterface<ZSpatialEntity>())
        {
            s_SpatialEntity->SetObjectToWorldMatrixFromEditor(
                s_rPosition.value().m_pInterfaceRef->GetObjectToWorldMatrix()
            );
        }
    }

    /*
    auto s_Actor = Utils::GetRandomActor(Utils::EActorStateFlags::Enabled | Utils::EActorStateFlags::Alive);
    auto s_Player = Utils::GetLocalPlayer();
    if (!s_Actor || !s_Player)
    {
        return;
    }

    ZEntityRef s_ActorRef;
    s_Actor->GetID(s_ActorRef);
    auto s_ActorSpatialEntity = s_ActorRef.QueryInterface<ZSpatialEntity>();

    auto s_PlayerSpatialEntity = s_Player.m_entityRef.QueryInterface<ZSpatialEntity>();

    if (!s_ActorSpatialEntity || !s_PlayerSpatialEntity)
    {
        return;
    }

    auto s_ActorWM = s_ActorSpatialEntity->GetObjectToWorldMatrix();
    s_PlayerSpatialEntity->SetObjectToWorldMatrixFromEditor(s_ActorWM);
    */
}

REGISTER_CHAOS_UNLOCKER(ZFixPlayerPositionUnlocker)
