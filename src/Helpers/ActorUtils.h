#pragma once

#include <Globals.h>

#include <Glacier/ZActor.h>
#include <Glacier/ZMath.h>

#include <Helpers/BitmaskEnum.h>

class ZSpatialEntity;

namespace Utils
{
    enum class EActorStateFlags : uint8_t
    {
        /**
         * Nothing.
         */
        None = 0,

        /**
         * Actor is enabled in the scene.
         */
        Enabled = 1 << 0,

        /**
         * Actor is considered alive (walking and stuff).
         */
        Alive = 1 << 1,

        /**
         * Actor is actually pacified, and not dead. Can revive still.
         */
        Pacified = 1 << 2,

        /**
         * Actor is fully dead.
         */
        Dead = 1 << 3,

        /**
         * Actor is armed (has a main weapon equipped).
         */
        Armed = 1 << 4,
    };
}; // namespace Utils

MAKE_BITMASK_ENUM(Utils::EActorStateFlags);

namespace Utils
{
    /**
     * Get actors in the scene matching the specified state flags.
     * @param p_eIncludeIf Flags that all returned actors must have.
     * @param p_eExcludeIf Flags that returned actors must not have.
     */
    std::vector<TEntityRef<ZActor>> GetActors(
        const EActorStateFlags p_eIncludeIf = EActorStateFlags::Enabled,
        const EActorStateFlags p_eExcludeIf = EActorStateFlags::None
    );

    /**
     * Get a random actor in the current scene matching the specified state flags.
     * @param p_eIncludeIf Flags that the actor must have.
     */
    TEntityRef<ZActor> GetRandomActor(const EActorStateFlags p_eIncludeIf = EActorStateFlags::Enabled);

    /**
     * Get nearby actors given a center point that match the specified state flags.
     * List is sorted by ascending distance to center point.
     * @param p_vPosition Center position.
     * @param p_nMaxCount Maximum number of actors.
     * @param p_fRadius Maximum distance a actor may be to be included.
     * @param p_eIncludeIf Flags that all returned actors must have.
     * @param p_eExcludeIf Flags that returned actors must not have.
     */
    std::vector<std::pair<TEntityRef<ZActor>, float32>> GetNearbyActors(
        const float4& p_vPosition,
        const int p_nMaxCount = INT_MAX,
        const float32 p_fRadius = FLT_MAX,
        const EActorStateFlags p_eIncludeIf = EActorStateFlags::Enabled,
        const EActorStateFlags p_eExcludeIf = EActorStateFlags::Dead | EActorStateFlags::Pacified
    );

    /**
     * Get the head attachment point entity for a actor.
     * @param p_rActor Actor to get head attach for.
     * @return Entity ref of head attach, or empty if not found.
     */
    TEntityRef<ZSpatialEntity> GetActorHeadAttachEntity(const TEntityRef<ZActor> p_rActor);

    /**
     * Get the main weapon of an actor.
     * @param p_rActor Actor to get main weapon for.
     * @return Entity ref of main weapon, or empty if not found.
     */
    TEntityRef<ZHM5ItemWeapon> GetMainWeapon(const TEntityRef<ZActor> p_rActor);

    /**
     * Check if an actor is armed (has a main weapon equipped).
     * @param p_rActor Actor to check.
     */
    inline bool IsArmed(const TEntityRef<ZActor> p_rActor)
    {
        return !!GetMainWeapon(p_rActor);
    }

    /**
     * Add a weapon to the actor's inventory and equip it.
     * @param p_rActor Actor to add weapon to.
     * @param p_ridWeapon Repository ID of the weapon to add. Requires EEntryType::Weapon.
     * @param p_bReplaceMainWeapon Replace the currently equipped main weapon. if false, the weapon will only be equipped if the actor doesn't have a main weapon already.
     * @return Was the weapon successfully queued for equipping?
     * @note Depending on the actor, actually trying to use the weapon (e.g. via WeaponCustomControl) may crash the game.
     * @note When a weapon is already equipped and p_bReplaceMainWeapon is false, this function will return false.
     */
    bool AddAndEquipWeapon(TEntityRef<ZActor> p_rActor, const ZRepositoryID& p_ridWeapon, bool p_bReplaceMainWeapon = true);

    /**
     * Enable or disable ragdoll physics for an actor.
     * @param p_rActor Actor to enable/disable ragdoll physics for.
     * @param p_bEnablePhysicsSystem Whether to enable or disable the physics system.
     */
    bool SetRagdollPhysicsEnabled(TEntityRef<ZActor> p_rActor, const bool p_bEnablePhysicsSystem);

    /**
     * Set actor outfit by common name.
     * @param p_rActor Actor to set outfit for.
     * @param p_sCommonName Outfit common name (e.g. "Crowd_Civilian_European_Casual_Male").
     *                      Only Outfits with CharacterType "Actor" are supported.
     *                      Note that the global outfit kit must be available. This method will not load it!
     * @param p_nCharsetIndex Index of the charset to use. Only used if the outfit has multiple charsets.
     * @param p_nOutfitVariationIndex Index of the outfit variation to use.
     */
    bool SetActorOutfit(TEntityRef<ZActor> p_rActor, const std::string& p_sCommonName, const uint8_t p_nCharsetIndex = 0, const uint8_t p_nOutfitVariationIndex = 0);

    /**
     * Helper to get the actual healt stauts of an actor, as ZActor::IsDead() and ZActor::IsPacified() are quite unintuitive.
     * @param p_rActor Actor to get health status for.
     */
    EActorStateFlags GetActorState(const TEntityRef<ZActor> p_rActor);

    /**
     * Deactivate an actor in preparation for deleting its entity.
     * Must be called before deleting a runtime-spawned actor, otherwise the game will crash.
     * @param p_rActor Actor to deactivate. Not usable afterwards.
     */
    void DeactivateActor(TEntityRef<ZActor> p_rActor);
}; // namespace Utils
