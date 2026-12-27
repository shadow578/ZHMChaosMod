#include "ZTeleportToSightEffect.h"

#include <Logging.h>
#include <imgui.h>
#include <IconsMaterialDesign.h>

#include <Glacier/ZSpatialEntity.h>

#include "Registry.h"
#include "Helpers/Utils.h"
#include "Helpers/Math.h"
#include "Helpers/PlayerUtils.h"

#include <optional>
#include <initializer_list>
#include <string_view>

#define TAG "[ZTeleportToSightEffect] "

#define DEFINE_TARGET(NAME, X, Y, Z) {NAME, float4(X, Y, Z, 0.f)}
static const SSceneTeleportTargetsInfo g_aMapInfos[] = {
#pragma region Season01
    {"assembly:/_PRO/Scenes/Missions/Paris/_Scene_FashionShowHit_01.entity", // Paris - Showstopper
     {
         DEFINE_TARGET("The Fountain", -106.13f, 14.87f, 7.52f),        // Top of Fountain at Entrance
         DEFINE_TARGET("The French Flag", -150.29f, 14.94f, 41.91f),    // Top of french flag at Entrance
         DEFINE_TARGET("The Sniper Tower", -294.50f, 78.99f, 12.46f),   // Construction (Sniper Nest)
         DEFINE_TARGET("The Runway", -195.10f, 15.05f, -0.11f),         // Fashion Show Runway
         DEFINE_TARGET("The Auction Room", -243.33f, 14.83f, 16.64f),   // Auction Room (on top of Auctioner's tablet)
         DEFINE_TARGET("The Lobster Buffet", -237.31f, 14.74f, 17.21f), // Auction Room (on top of food table / Lobster)
     }},
    {"assembly:/_PRO/Scenes/Missions/CoastalTown/Mission01.entity", // Sapienza - World of Tomorrow
     {
         DEFINE_TARGET("The Hippie's Throne", 81.18f, -36.00f, 30.89f),      // Hippie's Toilet
         DEFINE_TARGET("The Sniper Tower", 71.62f, -9.20f, 45.84f),          // Top of Tower (/w Ice Cream Shop) (Sniper Nest)
         DEFINE_TARGET("The Town Square", 43.83f, -17.36f, 18.98f),          // Top of Town Square Fountain
         DEFINE_TARGET("Francesco's Observatory", -84.15f, -11.36f, 33.75f), // Roof of Francesco's Observatory
         DEFINE_TARGET("The Church Tower", -64.98f, 92.74f, 38.42f),         // Top of Church Bell Tower
         DEFINE_TARGET("The Ruins", -126.96f, -113.94f, 36.10f),             // Top of Ruins (Sniper Nest)
     }},
    {"assembly:/_PRO/Scenes/Missions/Marrakesh/_Scene_Mission_Spider.entity", // Marrakesh - Gilded Cage
     {

     }},
    {"assembly:/_PRO/Scenes/Missions/Bangkok/_Scene_Mission_Tiger.entity", // Bangkok - Club 27
     {
         DEFINE_TARGET("The Elephant Statue", 49.12f, -45.13f, 54.10f),  // Elephant Statue at Entrance
         DEFINE_TARGET("The Hotel Roof", 69.22f, -4.53f, 79.34f),        // Hotel Rooftop (Left)
         DEFINE_TARGET("The Hotel Roof", 70.16f, -66.65f, 79.34f),       // Hotel Rooftop (Right)
         DEFINE_TARGET("The Security Office", 104.15f, -20.25f, 56.00f), // Security Room
         DEFINE_TARGET("Jordan's Mic", 76.44f, -6.75f, 65.32f),          // Jordan's Recording Booth
     }},
    {"assembly:/_PRO/Scenes/Missions/Colorado_2/_scene_mission_bull.entity", // Colorado - Freedom Fighters
     {
         DEFINE_TARGET("The Water Tower", -60.44f, 17.21f, 35.04f),   // Top of Water tower (Sniper Nest)
         DEFINE_TARGET("The Barn", 11.22f, 79.74f, 23.48f),           // Barn hanging haybale
         DEFINE_TARGET("A Safe's Space", 31.05f, 4.06f, 14.34f),      // Explosives testing area, on top of the safe
         DEFINE_TARGET("The Farmhouse", -83.27f, 93.23f, 28.41f),     // Farm house chimney
         DEFINE_TARGET("The Hostage Room", -84.07f, 110.77f, 12.63f), // Farm house basement, hostage room (cannot escape)
     }},
    {"assembly:/_PRO/Scenes/Missions/Hokkaido/_Scene_Mission_SnowCrane.entity", // Hokkaido - Situs Inversus
     {
         // DEFINE_TARGET("", -71.16f, -30.01f, 7.73f), // Hospital Rooftop (oob)
         DEFINE_TARGET("The Hospital Rooftop", -71.50f, 55.00f, 16.17f), // Hospital Rooftop (Godzilla EE Spot)
         DEFINE_TARGET("The Sauna", -35.70f, 39.68f, -0.45f),            // Sauna
         DEFINE_TARGET("The Zen Garden", -95.67f, 55.85f, 8.99f),        // Zen garden (on top of gate-thingy)
         DEFINE_TARGET("Soders", -71.06f, 60.91f, 6.50f),                // Operating Theatre (on top of the operating table)
     }},
    {"assembly:/_PRO/Scenes/Missions/Hokkaido/_scene_flu.entity", // Hokkaido - Patient Zero
     {
         DEFINE_TARGET("The Hospital Rooftop", -71.50f, 55.00f, 16.17f), // Hospital Rooftop (Godzilla EE Spot)
         DEFINE_TARGET("The Sauna", -35.70f, 39.68f, -0.45f),            // Sauna
         DEFINE_TARGET("The Zen Garden", -95.67f, 55.85f, 8.99f),        // Zen garden (on top of gate-thingy)
         DEFINE_TARGET("Kokoro", 163.01f, 309.29f, 39.90f),              // Kokoro (OOB NPC)
     }},
#pragma endregion
#pragma region Season02
    {"assembly:/_pro/scenes/missions/sheep/scene_sheep.entity", // Hawke's Bay - Nightcall
     {

     }},
    {"assembly:/_pro/scenes/missions/miami/scene_flamingo.entity", // Miami - The Finish Line
     {
         DEFINE_TARGET("The Dolphin Fountain", -213.17f, -99.06f, 3.30f), // Fountain in Front of Knox's Building
         DEFINE_TARGET("The Race Podium", -135.35f, 43.84f, 5.42f),       // Podium
         DEFINE_TARGET("The Pink Menance", -93.30f, -76.42f, 0.63f),      // Flamingo at Entrance
         DEFINE_TARGET("Knox's Heli", -169.46f, -56.34f, 22.03f),         // Top of Knox's Heli
         DEFINE_TARGET("The Flamingo Hotel", -33.24f, 105.49f, 21.72f),   // Flamingo Hotel (Top of Sign)
         DEFINE_TARGET("The Leaderboard", -129.41f, 96.90f, 22.04f),      // Top of Race Score Display
         DEFINE_TARGET("The Announcer's Booth", -102.23f, 11.85f, 7.60f), // Announcer's Booth
     }},
    {"assembly:/_pro/scenes/missions/colombia/scene_hippo.entity", // Santa Fortuna - Three-Headed Serpent
     {
         DEFINE_TARGET("The Statue", -66.88f, 278.87f, 36.50f),            // Top of village statue
         DEFINE_TARGET("The Construction Site", 119.90f, 327.09f, 39.13f), // Construction Site on top of crane
         DEFINE_TARGET("Senor Snuggles", 145.64f, 224.61f, 39.46f),        // Stone wall behind Delgardo's hippo
         DEFINE_TARGET("The Shaman's Bedroom", -63.31f, 87.38f, 30.33f),   // Sharman's Hut (on bed)
     }},
    {"assembly:/_pro/scenes/missions/Mumbai/scene_mongoose.entity", // Mumbai - Chasing a Ghost
     {
         DEFINE_TARGET("The Film Set", -13.45f, -0.06f, 15.04f),            // Bollywood Film Set center stage
         DEFINE_TARGET("The Construction Site", 9.58f, 28.62f, 89.18f),     // Top of crane
         DEFINE_TARGET("The Train Yard", -161.99f, -142.73f, 18.14f),       // Trainyard water tower
         DEFINE_TARGET("The Kashmirian's Hotel", -127.90f, -2.14f, 17.36f), // Hotel Rooftop (near Kashmirian's sniper spot)
     }},
    {"assembly:/_pro/scenes/missions/skunk/scene_skunk.entity", // Whittleton Creek - Another Life
     {
         DEFINE_TARGET("Janus's Attic", -102.50f, 15.50f, 14.00f),  // Janus's Attic
         DEFINE_TARGET("The Garage Band", -89.66f, -24.80f, 2.02f), // Basement Band Practice Room
         DEFINE_TARGET("The Treehouse", -53.66f, -29.90f, 9.63f),   // Treehouse
     }},
    {"assembly:/_pro/scenes/missions/theark/scene_magpie.entity", // Isle of Sgail - The Ark Society
     {
         DEFINE_TARGET("The Effigy", 14.00f, -11.69f, 23.97f),     // Burning Effigy
         DEFINE_TARGET("The Castle Roof", -6.01f, 72.70f, 68.22f), // On Top of castle roof (glass dome)
         DEFINE_TARGET("Dead Janus", -10.35f, 116.17f, 27.13f),    // On top of dead Janus
         DEFINE_TARGET("The Voting Room", -5.53f, 76.75f, 50.14f), // Voting Room
     }},
    {"assembly:/_pro/scenes/missions/Greedy/mission_raccoon/scene_raccoon_basic.entity", // New York - Golden Handshake
     {
         DEFINE_TARGET("Athena's Desk", -2.63f, 50.21f, 25.92f),  // Athena's office (on top of the desk)
         DEFINE_TARGET("The Vault", -2.21f, -40.29f, -2.00f),     // Inside of the vault (cannot exit if not already opened)
         DEFINE_TARGET("The Bank Lobby", -2.35f, -30.17f, 6.00f), // Bank Lobby
     }},
    {"assembly:/_pro/scenes/missions/opulent/mission_stingray/scene_stingray_basic.entity", // Haven Island - The Last Resort
     {
         DEFINE_TARGET("The Radio Tower", -38.79f, 176.90f, 74.90f),             // On top of radio tower (Sniper Nest)
         DEFINE_TARGET("Tyson's Villa", -54.15f, 254.64f, 15.16f),               // Tyson's Villa (roof beams)
         DEFINE_TARGET("Tyson's Big, Glowing Thing", -41.42f, 277.84f, -10.08f), // Main Server Room, near weird data squid hologram; Named bc Iron Man 2
         DEFINE_TARGET("The Gym", 20.56f, 137.11f, 13.11f),                      // Gym flag
     }},
#pragma endregion
#pragma region Season03
    {"assembly:/_pro/scenes/missions/golden/mission_gecko/scene_gecko_basic.entity", // Dubai - On Top of the World
     {
         // DEFINE_TARGET("", 0.05f, 52.46f, 38.18f),                      // Entrance, Speech podium
         DEFINE_TARGET("The Top of the World", 2.50f, -63.70f, 339.94f), // Top of the building (oob; can get back in bounds with some careful movement)
         DEFINE_TARGET("Carl's Heli", 49.33f, -46.58f, 59.14f),          // Helipad (Top of Heli)
         DEFINE_TARGET("Carl's Office Roof", -33.35f, -44.79f, 74.88f),  // Roof above Carl's office
         DEFINE_TARGET("The Meeting Room", -0.02f, -56.40f, 69.39f),     // Meeting Room(On top of the chandelier)
     }},
    {"assembly:/_PRO/Scenes/Missions/Ancestral/scene_bulldog.entity", // Dartmoor - Death in the Family
     {
         // DEFINE_TARGET("", 0.00f, -33.15f, 5.38f), // Entrance, Fountain (player gets stuck in the fountain)
         DEFINE_TARGET("Alexa's Screaming Room", -15.15f, 42.93f, 18.86f), // Alexa's Screaming Room
         DEFINE_TARGET("The Rooftop", -0.04f, 42.98f, 46.00f),             // Top of the Roof (oob; can get back with some careful movement)
         DEFINE_TARGET("Zachary's Deadbed", 33.88f, 46.91f, 13.56f),       // Zachary's Bed
         DEFINE_TARGET("Alexa's Grave", -138.75f, 39.05f, 3.08f),          // Alexa's Grave (Headstone)
         DEFINE_TARGET("The Well", 73.40f, 13.71f, 0.83f),                 // Well (player can fall in)
     }},
    {"assembly:/_pro/scenes/missions/edgy/mission_fox/scene_fox_basic.entity", // Berlin - Apex Predator
     {
         DEFINE_TARGET("The Radio Tower", -50.35f, -142.14f, 53.59f), // Top of the radio tower (Sniper Nest)
         DEFINE_TARGET("Starat", 5.01f, -257.69f, 16.05f),            // Gas Station ("Starat")
                                                                      // DEFINE_TARGET("The Biker's Perch", 8.43f, 105.73f, 14.59f), // In front of Biker's Sniper Spot
         DEFINE_TARGET("The Dance Floor", -48.07f, 41.52f, -20.99f),  // Dance Floor
     }},
    {"assembly:/_pro/scenes/missions/wet/scene_rat_basic.entity", // Chongqing - End of an Era
     {
         DEFINE_TARGET("The Neon Sign", -116.90f, 112.13f, 130.09f),        // Neon Sign (Sniper Nest)
         DEFINE_TARGET("Hush's Gamer Chair", -40.69f, 111.66f, 117.37f),    // Hush's Gamer chair
         DEFINE_TARGET("The Data Core", -29.10f, 47.42f, 85.00f),           // Data core terminal
         DEFINE_TARGET("The Train Tracks", -65.94f, 113.19f, 127.59f),      // Train Tracks
         DEFINE_TARGET("The Train Station", -174.33f, 160.33f, 89.00f),     // Train Station
         DEFINE_TARGET("Mr. Pritchard's Dinner", -89.89f, 40.64f, 101.76f), // Mr. Prichard's Table at the Restaurant
     }},
    {"assembly:/_pro/scenes/missions/elegant/scene_llama.entity", // Mendoza - The Farewell
     {
         DEFINE_TARGET("The Viewing Platform", -144.33f, -111.81f, 5.60f), // Viewing Platform over the vineyard (Sniper Nest)
         DEFINE_TARGET("Don Yates's House", 5.65f, -17.03f, 27.15f),       // Roof of Don's house
         DEFINE_TARGET("Vino Humano", -15.90f, -98.21f, -20.52f),          // Grape Press; RT reference
         DEFINE_TARGET("The BBQ Pit", -5.34f, -87.24f, 1.27f),             // BBQ Fireplace (player is trapped there)
         DEFINE_TARGET("The Forbidden Wine", 23.27f, -39.48f, -14.20f),    // Wine Vault (triggers alarm immediately, but player can leave)
         DEFINE_TARGET("Don Yates's Boat", -58.84f, 77.44f, -9.22f),       // Yate's Boat
     }},
    {"assembly:/_PRO/Scenes/Missions/trapped/scene_wolverine.entity", // Carpathian Mountains - Untouchable
     {
         DEFINE_TARGET("The Beginning", 1.03f, 13.53f, 1.00f),         // Start of the Map, where 47 wakes up
         DEFINE_TARGET("Edward's Train Car", 0.01f, 691.50f, 172.09f), // Edward's Office Train Car entry (does NOT softlock)
     }},
#pragma endregion
};
#undef DEFINE_TARGET

void ZTeleportToSightEffect::OnEnterScene(const std::string_view& p_sScene)
{
    m_sCurrentScene = p_sScene;

    // populate m_oCurrentMapSites based on the current scene
    m_oCurrentMapInfo.reset();
    m_oNextTarget.reset();
    for (const auto& s_MapInfo : g_aMapInfos)
    {
        if (s_MapInfo.m_sScene == p_sScene)
        {
            m_oCurrentMapInfo = s_MapInfo;
            break;
        }
    }

    // pre-pick the next site so it can show up in GetDisplayName()
    PickNextTarget();
}

void ZTeleportToSightEffect::OnClearScene()
{
    m_sCurrentScene.clear();
    m_oCurrentMapInfo.reset();
    m_oNextTarget.reset();
}

bool ZTeleportToSightEffect::Available() const
{
    return true;

    return IChaosEffect::Available()
           && m_oCurrentMapInfo.has_value()
           && m_oNextTarget.has_value();
}

std::string ZTeleportToSightEffect::GetDisplayName(const bool p_bVoting) const
{
    if (!m_oNextTarget.has_value())
    {
        // may happen in config mode.
        return "Teleport to Sight";
    }

    return fmt::format("Teleport to {}", m_oNextTarget.value().m_sName);
}

void ZTeleportToSightEffect::OnDrawDebugUI()
{
    ImGui::TextUnformatted(fmt::format("Current Scene: '{}'", m_sCurrentScene).c_str());
    ImGui::SameLine();
    if (ImGui::Button(ICON_MD_CONTENT_COPY))
    {
        Utils::CopyToClipboard(m_sCurrentScene);
    }

    if (ImGui::Button(ICON_MD_CONTENT_COPY " Copy Current Location"))
    {
        SMatrix s_mPlayerTrans;
        if (Utils::GetPlayerTransform(s_mPlayerTrans))
        {
            const auto s_vPos = s_mPlayerTrans.Pos;
            const auto s_sStr = fmt::format("DEFINE_TARGET(\"\", {:.2f}f, {:.2f}f, {:.2f}f),", s_vPos.x, s_vPos.y, s_vPos.z);

            Logger::Debug(TAG "{}", s_sStr);
            Utils::CopyToClipboard(s_sStr);
        }
    }

    if (ImGui::CollapsingHeader("Current Map Sites"))
    {
        if (m_oCurrentMapInfo.has_value())
        {
            for (const auto& s_Target : m_oCurrentMapInfo->m_aTargets)
            {
                if (ImGui::Button(fmt::format("Teleport to {}", s_Target.m_sName).c_str()))
                {
                    Utils::TeleportPlayer(s_Target.m_vPosition);
                }
            }
        }
        else
        {
            ImGui::TextUnformatted("No sites available.");
        }
    }
}

void ZTeleportToSightEffect::Start()
{
    // ensure we have a valid target
    if (!m_oNextTarget.has_value())
    {
        Logger::Warn(TAG "m_oNextTarget was nullopt during Start(), attempting re-select.");
        PickNextTarget();

        if (!m_oNextTarget.has_value())
        {
            Logger::Error(TAG "m_oNextTarget was still nullopt after re-selecting, aborting effect.");
            return;
        }
    }

    // do the teleport
    Logger::Debug(TAG "Teleporting player to '{}' @ {}", m_oNextTarget->m_sName, m_oNextTarget->m_vPosition);
    Utils::TeleportPlayer(m_oNextTarget->m_vPosition);
}

void ZTeleportToSightEffect::Stop()
{
    // prepare the next target for next voting / start
    // we need to do this here instead of in Start() as otherwise the display name would change after the effect is voted & started.
    // since we're guranteed to not be up for voting again immediately (incompatible with self), picking the next target here is safe.
    PickNextTarget();
}

void ZTeleportToSightEffect::PickNextTarget()
{
    if (!m_oCurrentMapInfo.has_value())
    {
        Logger::Error(TAG "Cannot pick next site, m_oCurrentMapInfo is nullopt");
        return;
    }

    if (m_oCurrentMapInfo->m_aTargets.empty())
    {
        Logger::Error(TAG "Cannot pick next site, m_oCurrentMapInfo has no targets");
        return;
    }

    // pick random target for current scene, ensuring it's not the same.
    // limit this to 10 attempts to avoid infinite loops in bad-luck scenarios.
    const auto s_oPrevTarget = m_oNextTarget;
    auto s_nAttempts = 0;
    for (; s_nAttempts < 10; s_nAttempts++)
    {
        const auto s_NextTarget = Math::SelectRandomElement(m_oCurrentMapInfo->m_aTargets);
        m_oNextTarget = s_NextTarget;

        // skip further checks if theres only one target available
        if (m_oCurrentMapInfo->m_aTargets.size() <= 1)
        {
            break;
        }

        // if we previously had a target, ensure we don't pick the same one again
        if (s_oPrevTarget.has_value() && s_NextTarget.m_sName == s_oPrevTarget->m_sName)
        {
            // picked the same target, retry
            continue;
        }

        // different, we're good
        break;
    }

    if (!m_oNextTarget.has_value())
    {
        Logger::Error(TAG "Failed to pick next target! this should never happen.");
        return;
    }

    Logger::Debug(TAG "Picked next target '{}' in {} attempts.", m_oNextTarget->m_sName, s_nAttempts + 1);
}

REGISTER_CHAOS_EFFECT(ZTeleportToSightEffect)
