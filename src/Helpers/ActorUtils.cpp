#include "ActorUtils.h"
#include "Math.h"

#include <algorithm>

#include <Logging.h>

#include <Glacier/ZSpatialEntity.h>
#include <Glacier/ZOutfit.h>
#include <Glacier/ZContentKitManager.h>
#include <Glacier/ZDelegate.h>
#include <Glacier/TArray.h>

#include "Helpers/EntityUtils.h"
#include "Entity/EntityIds.h"

#define TAG "[ActorUtils] "

std::vector<TEntityRef<ZActor>> Utils::GetActors(
    const EActorStateFlags p_eIncludeIf,
    const EActorStateFlags p_eExcludeIf
)
{
    std::vector<TEntityRef<ZActor>> s_aActors;

    if (!Globals::ActorManager)
    {
        return s_aActors;
    }

    for (auto& s_rActor : Globals::ActorManager->m_activatedActors)
    {
        if (!s_rActor
            || !Utils::IsReasonableEntityRef(s_rActor))
        {
            continue;
        }

        const auto s_eState = GetActorState(s_rActor);
        if (!HasFlag(s_eState, p_eIncludeIf) || HasAnyFlag(s_eState, p_eExcludeIf))
        {
            continue;
        }

        s_aActors.push_back(s_rActor);
    }

    return s_aActors;
}

TEntityRef<ZActor> Utils::GetRandomActor(const EActorStateFlags p_eIncludeIf)
{
    auto s_aActors = GetActors(p_eIncludeIf);
    if (s_aActors.empty())
    {
        return {};
    }

    return Math::SelectRandomElement(s_aActors);
}

std::vector<std::pair<TEntityRef<ZActor>, float32>> Utils::GetNearbyActors(
    const float4& p_vPosition,
    const int p_nMaxCount,
    const float32 p_fRadius,
    const EActorStateFlags p_eIncludeIf,
    const EActorStateFlags p_eExcludeIf
)
{
    if (p_nMaxCount == 0)
    {
        return {};
    }

    TEntityRef<ZActor> s_rClosestActor = {};
    float32 s_fClosestDistance = FLT_MAX;
    std::vector<std::pair<TEntityRef<ZActor>, float32>> s_aNearbyActors;
    for (auto& s_rActor : Utils::GetActors(p_eIncludeIf, p_eExcludeIf))
    {
        const auto* s_pActorSpatial = s_rActor.m_entityRef.QueryInterface<ZSpatialEntity>();
        if (!s_pActorSpatial)
        {
            continue;
        }

        auto s_ActorWM = s_pActorSpatial->GetObjectToWorldMatrix();
        const auto s_fDistance = float4::Distance(p_vPosition, s_ActorWM.Trans);

        // skip if out of range
        if (s_fDistance > p_fRadius)
        {
            continue;
        }

        // track closest actor for n==1 case
        if (s_fClosestDistance > s_fDistance)
        {
            s_fClosestDistance = s_fDistance;
            s_rClosestActor = s_rActor;
        }

        // only populate list if we need more than 1
        // we use a shortcut here to avoid unnecessary calculations
        if (p_nMaxCount > 1)
        {
            s_aNearbyActors.emplace_back(s_rActor, s_fDistance);
        }
    }

    if (p_nMaxCount == 1)
    {
        if (s_rClosestActor)
        {
            s_aNearbyActors.emplace_back(s_rClosestActor, s_fClosestDistance);
        }
        return s_aNearbyActors;
    }

    // for n > 1, sort by distance and return the closest n
    std::sort(
        s_aNearbyActors.begin(),
        s_aNearbyActors.end(),
        [](const auto& a, const auto& b) {
            return a.second < b.second;
        }
    );

    if (s_aNearbyActors.size() > p_nMaxCount)
    {
        s_aNearbyActors.resize(p_nMaxCount);
    }

    return s_aNearbyActors;
}

TEntityRef<ZSpatialEntity> Utils::GetActorHeadAttachEntity(const TEntityRef<ZActor> p_rActor)
{
    return TEntityRef<ZSpatialEntity>(GetSubEntity(p_rActor.m_entityRef, EntityId::HM3::NPCActor::Head));
}

TEntityRef<ZHM5ItemWeapon> Utils::GetMainWeapon(const TEntityRef<ZActor> p_rActor)
{
    if (!p_rActor || !p_rActor.m_pInterfaceRef->m_pInventoryHandler)
    {
        return {};
    }

    return p_rActor.m_pInterfaceRef->m_pInventoryHandler->m_rMainWeapon;
}

class ZAddItemToActorInventoryHelper
{
  private:
    TEntityRef<ZActor> m_rActor;

  public:
    ZAddItemToActorInventoryHelper(TEntityRef<ZActor> p_rActor) : m_rActor(p_rActor)
    {
    }

    void ItemCreatedHandler(const uint32 p_nTicket, const TEntityRef<IItemBase> p_rItem)
    {
        if (p_rItem && m_rActor && m_rActor.m_pInterfaceRef->m_pInventoryHandler)
        {
            for (auto& s_PendingItem : m_rActor.m_pInterfaceRef->m_pInventoryHandler->m_aPendingItems)
            {
                if (s_PendingItem.m_nTicket == p_nTicket)
                {
                    const auto s_rIItem = TEntityRef<IItem>(p_rItem.m_entityRef);
                    const auto* s_pZHMItem = p_rItem.m_entityRef.QueryInterface<ZHM5Item>();
                    if (s_rIItem && s_pZHMItem && s_pZHMItem->m_pItemConfigDescriptor)
                    {
                        s_PendingItem.m_rItem = s_rIItem;
                        s_PendingItem.m_eAttachLocation = s_pZHMItem->m_pItemConfigDescriptor->m_ItemConfig.m_ItemHandsIdle == eItemHands::IH_TWOHANDED
                                                              ? EAttachLocation::eALRifle
                                                              : EAttachLocation::eALRightHand;
                    }

                    break;
                }
            }

            Functions::ZActorInventoryHandler_FinalizePendingItems->Call(m_rActor.m_pInterfaceRef->m_pInventoryHandler);

            Logger::Debug(TAG "[ZAddItemToActorInventoryHelper] Finalized Item add Ticket#{}", p_nTicket);
        }

        // this is somewhat hacky, as the delegate remains
        // however, the engine normally doesn't call the delegate more than once, so we should be fine.
        delete this;
    }
};

bool Utils::AddAndEquipWeapon(TEntityRef<ZActor> p_rActor, const ZRepositoryID& p_ridWeapon, bool p_bReplaceMainWeapon)
{
    if (!p_bReplaceMainWeapon && IsArmed(p_rActor))
    {
        return false;
    }

    if (!p_rActor || !p_rActor.m_pInterfaceRef->m_pInventoryHandler
        || !Globals::EntityManager || !Functions::ZEntityManager_GenerateDynamicObjectID
        || !Globals::WorldInventory || !Functions::ZWorldInventory_RequestNewItem
        || !Globals::WorldInventory_InvalidTicket
        || !Functions::ZActorInventoryHandler_FinalizePendingItems)
    {
        return false;
    }

    // make a copy of the actor ref bc for some reason GenerateDynamicObjectID clears it.
    auto s_rActorCopy = p_rActor.m_entityRef;
    const auto s_nNewObjectId = Functions::ZEntityManager_GenerateDynamicObjectID->Call(
        Globals::EntityManager,
        s_rActorCopy,
        EDynamicEntityType::eDET_CharacterInventoryItem,
        0
    );

    // NOTE: s_pInventoryAddHelper freed in ItemCreatedHandler
    auto* s_pInventoryAddHelper = new ZAddItemToActorInventoryHelper(p_rActor);
    const ZMemberDelegate<ZAddItemToActorInventoryHelper, void(uint32, TEntityRef<IItemBase>)> s_Delegate(
        s_pInventoryAddHelper,
        &ZAddItemToActorInventoryHelper::ItemCreatedHandler
    );

    // RequestNewItem also clears the actor ref for some reason
    s_rActorCopy = p_rActor.m_entityRef;
    const auto s_nTicket = Functions::ZWorldInventory_RequestNewItem->Call(
        Globals::WorldInventory,
        p_ridWeapon,
        s_Delegate,
        s_nNewObjectId,
        false,
        {},
        s_rActorCopy
    );

    if (s_nTicket == *Globals::WorldInventory_InvalidTicket)
    {
        // note: RequestNewItem should NEVER call the delegate if it fails, so we can
        // safely free the helper here.
        delete s_pInventoryAddHelper;
        return false;
    }

    // add pending item
    // ZAddItemToActorInventoryHelper will handle finalizing the item add
    ZActorInventoryHandler::SPendingItemInfo s_PendingItem{
        .m_nTicket = s_nTicket,
        .m_eAttachLocation = EAttachLocation::eALUndefined,
        .m_eMaxTension = EGameTension::EGT_Undefined,
        .m_bLeftHand = false,
        .m_bWeapon = true
    };
    p_rActor.m_pInterfaceRef->m_pInventoryHandler->m_aPendingItems.push_back(s_PendingItem);
    return true;
}

bool Utils::SetRagdollPhysicsEnabled(TEntityRef<ZActor> p_rActor, const bool p_bEnablePhysicsSystem)
{
    ZEntityRef s_rPhysicsSystem = Utils::GetSubEntity(p_rActor.m_entityRef, EntityId::HM3::NPCActor::PhysicsSystem);
    if (!s_rPhysicsSystem)
    {
        Logger::Debug(TAG "could not get PhysicsSystem sub-entity of NPCActor {}", p_rActor.m_pInterfaceRef ? p_rActor.m_pInterfaceRef->GetActorName() : "<null>");
        return false;
    }

    return Utils::SetProperty<bool>(s_rPhysicsSystem, "m_bActive", p_bEnablePhysicsSystem);
}

bool Utils::SetActorOutfit(TEntityRef<ZActor> p_rActor, const std::string& p_sCommonName, const uint8_t p_nCharsetIndex, const uint8_t p_nOutfitVariationIndex)
{
    if (!p_rActor)
    {
        return false;
    }

    // find outfit by common name
    const auto* s_pContentKitManager = Globals::ContentKitManager;
    if (!s_pContentKitManager)
    {
        return false;
    }

    TEntityRef<ZGlobalOutfitKit> s_rOutfitToEquip;
    for (const auto& s_KV : s_pContentKitManager->m_repositoryGlobalOutfitKits)
    {
        const auto& s_rOutfit = s_KV.second;
        if (!s_rOutfit)
        {
            continue;
        }

        const auto s_sOutfitCommonName = s_rOutfit.m_pInterfaceRef->m_sCommonName;
        if (p_sCommonName == s_sOutfitCommonName.c_str())
        {
            s_rOutfitToEquip = s_rOutfit;
            break;
        }
    }

    if (!s_rOutfitToEquip)
    {
        Logger::Error(TAG "SetActorOutfit: No outfit kit found with common name '{}'", p_sCommonName);
        return false;
    }

    if (p_nCharsetIndex >= s_rOutfitToEquip.m_pInterfaceRef->m_aCharSets.size())
    {
        Logger::Error(TAG "SetActorOutfit: Invalid charset index {} for outfit '{}'", p_nCharsetIndex, p_sCommonName);
        return false;
    }

    Functions::ZActor_SetOutfit->Call(
        p_rActor.m_pInterfaceRef,
        s_rOutfitToEquip,
        p_nCharsetIndex,
        p_nOutfitVariationIndex,
        false
    );

    return true;
}

Utils::EActorStateFlags Utils::GetActorState(const TEntityRef<ZActor> p_rActor)
{
    // ZActor's methods for detecting the state of actors are quite unintuitive:
    // - when Pacified: IsDead() = true, IsAlive = false, IsPacified() = true, m_bAlive = false
    // - when Killed:   IsDead() = true, IsAlive = false, IsPacified() = false, m_bAlive = false
    //
    // i gues for IOI, a pacified actor is considered "dead" in the sense that they cannot do anything...
    // for our purposes, we'd want a clear distinction between dead and pacified actors.
    // thus, this method does some additional checks to determine the actual state of the actor, which is then used for comparison in the effect logic.

    const auto s_bIsPacified = p_rActor.m_pInterfaceRef->IsPacified();
    const auto s_bIsDead = p_rActor.m_pInterfaceRef->IsDead();

    auto s_State = EActorStateFlags::None;
    if (p_rActor.m_pInterfaceRef->m_bEnabled)
        s_State |= EActorStateFlags::Enabled;
    if (p_rActor.m_pInterfaceRef->m_bAlive)
        s_State |= EActorStateFlags::Alive;
    if (s_bIsPacified)
        s_State |= EActorStateFlags::Pacified;
    if (s_bIsDead && !s_bIsPacified) // only consider dead when not pacified, see comment above
        s_State |= EActorStateFlags::Dead;
    if (!!GetMainWeapon(p_rActor))
        s_State |= EActorStateFlags::Armed;

    return s_State;
}

void Utils::DeactivateActor(TEntityRef<ZActor> p_rActor)
{
    if (!p_rActor)
    {
        return;
    }

    // deleting the entity tears down the entities that make up an actor one by one, which may destroy
    // ZActor::m_pAnimatedActor before ZActor::Deactivate runs. Deactivate then dereferences it without a null check.
    // so, deactivate while the actor is still fully intact.
    // ZActor::Deactivate does nothing if the actor isn't active, so the engine calling it again later is fine.
    ZActor* s_pActor = p_rActor.m_pInterfaceRef;
    s_pActor->Deactivate(0);

    // ZActor::Activate binds a callback to the character's outfit changed event *before* bailing out if there's no outfit.
    // the engine activates runtime-spawned actors before we can set the outfit, so after activating the actor again manually,
    // the callback is bound twice. ZActor::Deactivate only removes one of them.
    // the other is then invoked while the character is destroyed, and crashes since m_pAnimatedActor is gone.
    constexpr size_t c_nOutfitLoaderOffset = 0xC0; // ZCharacterTemplateAspect
    constexpr size_t c_nEventOffset = 0x48;        // outfit loader

    const auto s_pCharacter = reinterpret_cast<uintptr_t>(s_pActor->m_rCharacter.m_pInterfaceRef);
    if (!s_pCharacter)
    {
        return;
    }

    const auto s_pOutfitLoader = *reinterpret_cast<uintptr_t*>(s_pCharacter + c_nOutfitLoaderOffset);
    if (!s_pOutfitLoader)
    {
        return;
    }

    // ZDelegate is too large to be stored inline, so the inline flag is only set if the array was never used.
    auto& s_aDelegates = *reinterpret_cast<TArray<ZDelegate<void()>>*>(s_pOutfitLoader + c_nEventOffset);
    if (s_aDelegates.hasInlineFlag())
    {
        return;
    }

    s_aDelegates.m_pEnd = std::remove_if(
        s_aDelegates.m_pBegin,
        s_aDelegates.m_pEnd,
        [s_pActor](const ZDelegate<void()>& p_Delegate) {
            return p_Delegate.pInst == s_pActor;
        }
    );
}
