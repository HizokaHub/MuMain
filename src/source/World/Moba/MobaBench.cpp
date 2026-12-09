#include "stdafx.h"
#include "World/Moba/MobaBench.h"

#include "Character/CSParts.h"
#include "Character/CharacterManager.h"
#include "Engine/AI/GOBoid.h"
#include "Engine/Object/ZzzCharacter.h"
#include "Engine/Object/ZzzObject.h"
#include "GameLogic/Pets/w_PetProcess.h"
#include "Network/Server/WSclient.h"
#include "Render/Effects/EffectBudget.h"
#include "Render/Effects/CrowdMode.h"
#include "Render/Effects/ReducedEquipment.h"
#include "Scenes/MainScene.h"
#include "World/Moba/MobaBenchProfile.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <fstream>
#include <sstream>
#include <vector>

extern EGameScene SceneFlag;
BOOL ReceiveMagic(const BYTE* ReceiveBuffer, int Size, BOOL bEncrypted);
BOOL ReceiveMagicContinue(const BYTE* ReceiveBuffer, int Size, BOOL bEncrypted);

namespace World::Moba::Bench
{

namespace
{
    using Clock = std::chrono::steady_clock;

    constexpr int POOL_COUNT = static_cast<int>(Pool::Count);
    constexpr int FIRST_COPY_KEY = 30000;       // far above the ids the server hands out
    constexpr int MAX_COPIES = MAX_CHARACTERS_CLIENT - 1;
    constexpr int FAMILY_COUNT = 7;
    constexpr int TIER_COUNT = 3;
    constexpr int GRID_RADIUS_TILES = 7;        // the copies stay inside the camera view
    constexpr double WARMUP_MS = 5000.0;        // models and textures load on first use, pets fade in
    constexpr double MEASURE_MS = 8000.0;
    constexpr double CAST_PERIOD_MS = 1000.0;   // with "skills" every copy casts once per period
    constexpr int GLOW_LEVEL = 15;
    constexpr int ITEM_GROUP_SIZE = MAX_ITEM_INDEX;

    struct Item
    {
        int group;
        int number;
    };

    constexpr Item NO_ITEM = { -1, -1 };

    struct Look
    {
        CLASS_TYPE cls;
        Item right[TIER_COUNT];
        Item left[TIER_COUNT];
        int set[TIER_COUNT];
        Item wing[TIER_COUNT];
        int skill;
        bool areaSkill;                         // sent as 0x1E (on a place) instead of 0x19 (on a target)
    };

    // The standard weapon / shield / set / wings of every tier of the MOBA shop (MobaShopCatalog on the server).
    const Look LOOKS[FAMILY_COUNT] = {
        { CLASS_WIZARD, { { 5, 5 }, { 5, 9 }, { 5, 12 } }, { { 6, 0 }, { 6, 6 }, { 6, 15 } }, { 4, 18, 30 }, { { 12, 1 }, { 12, 4 }, { 12, 37 } }, AT_SKILL_EVIL_SPIRIT, true },
        { CLASS_KNIGHT, { { 0, 11 }, { 0, 16 }, { 0, 22 } }, { { 6, 1 }, { 6, 5 }, { 6, 13 } }, { 1, 34, 29 }, { { 12, 2 }, { 12, 5 }, { 12, 36 } }, AT_SKILL_TWISTING_SLASH, true },
        { CLASS_ELF, { { 4, 6 }, { 4, 17 }, { 4, 24 } }, { { 4, 15 }, { 4, 15 }, { 4, 15 } }, { 14, 19, 31 }, { { 12, 0 }, { 12, 3 }, { 12, 38 } }, AT_SKILL_TRIPLE_SHOT, true },
        { CLASS_DARK, { { 0, 31 }, { 0, 25 }, { 0, 23 } }, { { 6, 9 }, { 6, 11 }, { 6, 13 } }, { 15, 20, 32 }, { { 12, 2 }, { 12, 6 }, { 12, 39 } }, AT_SKILL_POWER_SLASH, true },
        { CLASS_DARK_LORD, { { 2, 11 }, { 2, 15 }, { 2, 18 } }, { { 6, 1 }, { 6, 7 }, { 6, 21 } }, { 25, 26, 33 }, { { 13, 30 }, { 13, 30 }, { 12, 40 } }, AT_SKILL_EARTHSHAKE, true },
        { CLASS_SUMMONER, { { 5, 16 }, { 5, 18 }, { 5, 19 } }, { { 5, 21 }, { 5, 22 }, { 5, 23 } }, { 41, 42, 43 }, { { 12, 41 }, { 12, 42 }, { 12, 43 } }, AT_SKILL_LIGHTNING_SHOCK, true },
        { CLASS_RAGEFIGHTER, { { 2, 3 }, { 2, 4 }, { 0, 35 } }, { NO_ITEM, NO_ITEM, NO_ITEM }, { 60, 61, 73 }, { { 12, 49 }, { 12, 49 }, { 12, 50 } }, AT_SKILL_DEATHSTAB, false },
    };

    // Pet of the copy per tier (item numbers of group 13): one of the pets sold at that tier, in turns.
    constexpr int PETS_PER_TIER = 3;
    constexpr int PETS[TIER_COUNT][PETS_PER_TIER] = {
        { 0, 1, 2 },        // Guardian Angel, Imp, Uniria
        { 3, 80, 106 },     // Dinorant, Panda, Unicorn
        { 37, 64, 65 },     // Fenrir, Demon, Spirit of Guardian
    };

    struct Config
    {
        std::wstring name = L"manual";
        int copies = 0;
        int tier = 3;
        bool set = true;
        bool weapons = true;
        bool wings = true;
        bool pet = true;
        bool glow = true;
        bool excellent = true;
        int glowLevel = GLOW_LEVEL;
        unsigned hiddenParts = 0;               // bit n = body part n of the set is not worn
        int petColumn = -1;                     // -1 = the three pets of the tier in turns
        bool skills = false;
        bool shadows = true;
        bool simpleShadow = false;  // "sombrasimple"
        bool particles = true;
        bool sprites = true;
        bool joints = true;
        bool effects = true;
        bool skillModels = true;
        unsigned disabledFeatures = 0;          // bit n = Feature n is not drawn
        bool reducedEffects = false;
        bool crowdMode = false;     // "multitud": the automatic crowd mode stays on (a step measures without it otherwise)
        bool coldStart = false;     // "entrada": no warm-up, the frames right after the copies appear count (model and texture loads)
        bool reservation = true;
        bool farDecoration = false; // "efectoslejanos": the Minimal tier creates its decoration as before (to compare)
        bool profile = false;
    };

    std::array<long long, POOL_COUNT> s_drops{};
    std::array<long long, POOL_COUNT> s_dropsAtStart{};
    std::array<long long, POOL_COUNT> s_dropsBeforeSpawn{};
    std::array<long long, POOL_COUNT> s_decorationDrops{};      // the part of s_drops that was only decoration
    std::array<long long, POOL_COUNT> s_decorationDropsAtStart{};
    bool s_reducedBeforeTest = false;
    bool s_crowdBeforeTest = true;
    std::array<long long, POOL_COUNT> s_skillCreated{};         // what entered the lists and was not decoration
    std::array<long long, POOL_COUNT> s_skillCreatedAtStart{};
    bool s_shadowsDisabled = false;
    bool s_drawingOtherCharacter = false;

    Config s_current;
    std::vector<Config> s_plan;
    size_t s_step = 0;
    bool s_running = false;
    bool s_spawned = false;
    Clock::time_point s_stepStart;
    Clock::time_point s_prevFrame;
    Clock::time_point s_nextCast;
    bool s_measuring = false;
    std::vector<float> s_frameMs;
    double s_drawnSum = 0.0;
    int s_aliveLast = 0;

    double MsSince(Clock::time_point from, Clock::time_point to)
    {
        return std::chrono::duration<double, std::milli>(to - from).count();
    }

    int ModelOf(const Item& item)
    {
        return MODEL_ITEM + item.group * ITEM_GROUP_SIZE + item.number;
    }

    bool IsCopy(const CHARACTER* c)
    {
        return c->Object.Live && c->Key >= FIRST_COPY_KEY && c->Key < FIRST_COPY_KEY + MAX_COPIES;
    }

    void RemoveCopies()
    {
        for (int i = 0; i < MAX_CHARACTERS_CLIENT; ++i)
        {
            CHARACTER* c = &CharactersClient[i];
            if (!IsCopy(c))
                continue;

            // The pet system keeps its own list: DeleteCharacter does not reach it.
            ThePetProcess().DeletePet(c, c->Helper.Type - MODEL_ITEM, true);
            DeleteCharacter(c->Key);
        }
    }

    // The same equipment fields that ReadEquipmentExtended fills from the server's packet.
    void Dress(CHARACTER* c, int index, const Config& config)
    {
        const Look& look = LOOKS[index % FAMILY_COUNT];
        const int tier = std::clamp(config.tier, 0, TIER_COUNT) - 1;    // -1 = no equipment at all
        const int level = (config.glow && tier >= 0) ? config.glowLevel : 0;
        const int excellent = (config.glow && config.excellent && tier >= 0) ? 1 : 0;

        const Item hands[2] = {
            (tier >= 0 && config.weapons) ? look.right[tier] : NO_ITEM,
            (tier >= 0 && config.weapons) ? look.left[tier] : NO_ITEM,
        };
        for (int hand = 0; hand < 2; ++hand)
        {
            c->Weapon[hand].Type = hands[hand].group < 0 ? -1 : ModelOf(hands[hand]);
            c->Weapon[hand].Level = level;
            c->Weapon[hand].ExcellentFlags = excellent;
            c->Weapon[hand].AncientDiscriminator = 0;
        }

        DeleteParts(c);
        constexpr short BARE[MAX_BODYPART] = { 0, MODEL_BODY_HELM, MODEL_BODY_ARMOR, MODEL_BODY_PANTS, MODEL_BODY_GLOVES, MODEL_BODY_BOOTS };
        constexpr int FIRST_SET_GROUP = 7;      // helm, armor, pants, gloves, boots are groups 7..11
        for (int part = 1; part < MAX_BODYPART; ++part)
        {
            const bool wears = tier >= 0 && config.set && (config.hiddenParts & (1u << part)) == 0;
            c->BodyPart[part].Type = wears ? ModelOf({ FIRST_SET_GROUP + part - 1, look.set[tier] }) : BARE[part] + c->SkinIndex;
            c->BodyPart[part].Level = wears ? level : 0;
            c->BodyPart[part].ExcellentFlags = wears ? excellent : 0;
            c->BodyPart[part].AncientDiscriminator = 0;
        }

        c->Wing.Type = (tier >= 0 && config.wings) ? ModelOf(look.wing[tier]) : -1;
        c->Wing.Level = 0;

        c->Helper.Type = -1;
        c->Helper.Level = 0;
        if (tier < 0 || !config.pet)
            return;

        const int petColumn = config.petColumn >= 0 ? config.petColumn : index % PETS_PER_TIER;
        c->Helper.Type = ModelOf({ 13, PETS[tier][petColumn] });
        OBJECT* o = &c->Object;
        switch (c->Helper.Type)
        {
        case MODEL_GUARDIAN_ANGEL: CreateMount(MODEL_HELPER, o->Position, o); break;
        case MODEL_HORN_OF_UNIRIA: CreateMount(MODEL_UNICON, o->Position, o); break;
        case MODEL_HORN_OF_DINORANT: CreateMount(MODEL_PEGASUS, o->Position, o); break;
        case MODEL_HORN_OF_FENRIR: CreateMount(MODEL_FENRIR_BLACK, o->Position, o); break;
        default: ThePetProcess().CreatePet(c->Helper.Type - MODEL_ITEM, c->Helper.Type, o->Position, c); break;
        }
    }

    // Positions around the hero, nearest first, so any number of copies fills the view evenly.
    void SpawnCopies(const Config& config)
    {
        RemoveCopies();
        const int copies = std::min(config.copies, MAX_COPIES);
        if (copies <= 0 || Hero == nullptr)
            return;

        constexpr int SIDE = GRID_RADIUS_TILES * 2 + 1;
        std::vector<std::pair<int, int>> offsets;
        for (int y = -GRID_RADIUS_TILES; y <= GRID_RADIUS_TILES; ++y)
            for (int x = -GRID_RADIUS_TILES; x <= GRID_RADIUS_TILES; ++x)
                offsets.emplace_back(x, y);
        std::stable_sort(offsets.begin(), offsets.end(), [](const auto& a, const auto& b)
            { return a.first * a.first + a.second * a.second < b.first * b.first + b.second * b.second; });

        for (int i = 0; i < copies; ++i)
        {
            // Past one copy per tile they share tiles, each layer shifted a bit.
            const auto& offset = offsets[(i + 1) % (SIDE * SIDE)];
            const float shift = static_cast<float>((i + 1) / (SIDE * SIDE)) * 0.3f;
            const int x = std::clamp(Hero->PositionX + offset.first, 0, 255);
            const int y = std::clamp(Hero->PositionY + offset.second, 0, 255);

            CHARACTER* c = CreateCharacter(FIRST_COPY_KEY + i, MODEL_PLAYER, static_cast<BYTE>(x), static_cast<BYTE>(y), static_cast<float>((i % 8) * 45));
            if (c == &CharactersClient[MAX_CHARACTERS_CLIENT])
                continue;

            memset(c->ID, 0, sizeof c->ID);
            swprintf_s(c->ID, L"copia%d", i);
            c->Class = LOOKS[i % FAMILY_COUNT].cls;
            c->SkinIndex = gCharacterManager.GetSkinModelIndex(c->Class);
            c->Skin = 0;
            c->MobaTeam = g_MyMobaTeam;          // same team: the fog never hides them
            c->PositionX = c->TargetX = x;
            c->PositionY = c->TargetY = y;
            c->SafeZone = false;

            OBJECT* o = &c->Object;
            o->Kind = KIND_PLAYER;
            o->Type = MODEL_PLAYER;
            o->Position[0] = (x + 0.5f + shift) * TERRAIN_SCALE;
            o->Position[1] = (y + 0.5f + shift) * TERRAIN_SCALE;
            Dress(c, i, config);
            SetCharacterScale(c);
            SetPlayerStop(c);
        }
    }

    // A fake packet of the server, so the effects are exactly the ones of a real cast.
    void Cast(int index, int copies)
    {
        const Look& look = LOOKS[index % FAMILY_COUNT];
        const int source = FIRST_COPY_KEY + index;
        const int targetIndex = (index + 1 + copies / 2) % copies;
        const int target = FIRST_COPY_KEY + targetIndex;
        if (FindCharacterIndex(source) == MAX_CHARACTERS_CLIENT || FindCharacterIndex(target) == MAX_CHARACTERS_CLIENT)
            return;

        if (look.areaSkill)
        {
            const CHARACTER& c = CharactersClient[FindCharacterIndex(source)];
            PRECEIVE_MAGIC_CONTINUE data{};
            data.MagicH = static_cast<BYTE>(look.skill >> 8);
            data.MagicL = static_cast<BYTE>(look.skill & 0xFF);
            data.KeyH = static_cast<BYTE>(source >> 8);
            data.KeyL = static_cast<BYTE>(source & 0xFF);
            data.PositionX = static_cast<BYTE>(c.PositionX);
            data.PositionY = static_cast<BYTE>(c.PositionY);
            data.Angle = static_cast<BYTE>((index * 37) % 256);
            ReceiveMagicContinue(reinterpret_cast<const BYTE*>(&data), sizeof data, FALSE);
        }
        else
        {
            PRECEIVE_MAGIC data{};
            data.MagicH = static_cast<BYTE>(look.skill >> 8);
            data.MagicL = static_cast<BYTE>(look.skill & 0xFF);
            data.SourceKeyH = static_cast<BYTE>(source >> 8);
            data.SourceKeyL = static_cast<BYTE>(source & 0xFF);
            data.TargetKeyH = static_cast<BYTE>((target >> 8) | 0x80);  // the high bit says the cast succeeded
            data.TargetKeyL = static_cast<BYTE>(target & 0xFF);
            ReceiveMagic(reinterpret_cast<const BYTE*>(&data), sizeof data, FALSE);
        }
    }

    // Spreads the casts over the period: every frame casts the copies whose turn passed.
    void CastSkills(double frameMs)
    {
        static double s_due = 0.0;
        static int s_next = 0;
        const int copies = std::min(s_current.copies, MAX_COPIES);
        if (copies < 2)
            return;

        s_due += copies * frameMs / CAST_PERIOD_MS;
        s_due = std::min(s_due, static_cast<double>(copies));
        for (; s_due >= 1.0; s_due -= 1.0)
        {
            s_next = (s_next + 1) % copies;
            Cast(s_next, copies);
        }
    }

    void ApplyToggles(const Config& config)
    {
        s_shadowsDisabled = !config.shadows;
        Render::Effects::Budget::SetReservationEnabled(config.reservation);
        Render::Effects::Budget::SetSuppressFarDecoration(!config.farDecoration);
        SetDisableParticles(!config.particles);
        SetDisableSprites(!config.sprites);
        SetDisableJoints(!config.joints);
        SetDisableEffects(!config.effects);
        SetDisableSkillEffectModels(!config.skillModels);
    }

    // "sin15modelos" ... "sinfxmascota": one part of the equipment; false when the word is another one.
    bool ReadDisabledFeature(const std::wstring& word, Config& config)
    {
        static const std::pair<const wchar_t*, Feature> FEATURES[] = {
            { L"sin15modelos", Feature::Grade15Models }, { L"sin15luces", Feature::Grade15Lights },
            { L"sinaura", Feature::SetAura }, { L"sinpasadas", Feature::SpecularPasses },
            { L"sinfxmascota", Feature::PetEffects }, { L"sinchrome4", Feature::Grade15Chrome4 },
        };
        for (const auto& [name, feature] : FEATURES)
        {
            if (word != name)
                continue;
            config.disabledFeatures |= 1u << static_cast<int>(feature);
            return true;
        }
        return false;
    }

    // "sincasco" ... "sinbotas": one piece of the set; false when the word is another one.
    bool ReadHiddenPart(const std::wstring& word, Config& config)
    {
        static const std::pair<const wchar_t*, int> PARTS[] = {
            { L"sincasco", BODYPART_HELM }, { L"sinpecho", BODYPART_ARMOR }, { L"sinpantalon", BODYPART_PANTS },
            { L"singuantes", BODYPART_GLOVES }, { L"sinbotas", BODYPART_BOOTS },
        };
        for (const auto& [name, part] : PARTS)
        {
            if (word != name)
                continue;
            config.hiddenParts |= 1u << part;
            return true;
        }
        return false;
    }

    // "nivel<n>" (item level of the glow) and "mascota<n>" (only the n-th pet of the tier); false when the word is another one.
    bool ReadNumberedFlag(const std::wstring& word, Config& config)
    {
        const size_t digits = word.find_first_of(L"0123456789");
        if (digits == std::wstring::npos)
            return false;

        const std::wstring name = word.substr(0, digits);
        const int number = _wtoi(word.c_str() + digits);
        if (name == L"nivel")
            config.glowLevel = std::clamp(number, 0, GLOW_LEVEL);
        else if (name == L"mascota")
            config.petColumn = std::clamp(number, 1, PETS_PER_TIER) - 1;
        else
            return false;
        return true;
    }

    // Reads "[t0..t3] [flags]" into the configuration; unknown words are ignored.
    void ReadFlags(std::wistringstream& words, Config& config)
    {
        std::wstring word;
        while (words >> word)
        {
            if (word.size() == 2 && word[0] == L't' && word[1] >= L'0' && word[1] <= L'3')
                config.tier = word[1] - L'0';
            else if (ReadDisabledFeature(word, config) || ReadHiddenPart(word, config) || ReadNumberedFlag(word, config))
                continue;
            else if (word == L"reducidos") config.reducedEffects = true;
            else if (word == L"multitud") config.crowdMode = true;
            else if (word == L"entrada") config.coldStart = true;
            else if (word == L"sinreserva") config.reservation = false;
            else if (word == L"efectoslejanos") config.farDecoration = true;
            else if (word == L"perfil") config.profile = true;
            else if (word == L"sinexc") config.excellent = false;
            else if (word == L"sinset") config.set = false;
            else if (word == L"sinarmas") config.weapons = false;
            else if (word == L"sinalas") config.wings = false;
            else if (word == L"sinmascota") config.pet = false;
            else if (word == L"sinbrillo") config.glow = false;
            else if (word == L"skills") config.skills = true;
            else if (word == L"sinsombras") config.shadows = false;
            else if (word == L"sombrasimple") config.simpleShadow = true;
            else if (word == L"sinparticulas") config.particles = false;
            else if (word == L"sinsprites") config.sprites = false;
            else if (word == L"sinjoints") config.joints = false;
            else if (word == L"sinefectos") config.effects = false;
            else if (word == L"sinmodelos") config.skillModels = false;
        }
    }

    void Start(const Config& config)
    {
        if (!s_spawned)
        {
            s_reducedBeforeTest = Render::Effects::ReducedEquipment::Enabled();
            s_crowdBeforeTest = Render::Effects::CrowdMode::Enabled();
        }
        Render::Effects::ReducedEquipment::SetEnabled(config.reducedEffects);
        Render::Effects::CrowdMode::SetEnabled(config.crowdMode);
        Profile::Stop();
        s_current = config;
        ApplyToggles(config);
        s_dropsBeforeSpawn = s_drops;
        SpawnCopies(config);
        s_stepStart = Clock::now();
        s_measuring = false;
        s_spawned = true;
        s_frameMs.clear();
        s_drawnSum = 0.0;
    }

    void Stop()
    {
        if (s_spawned)
        {
            Render::Effects::ReducedEquipment::SetEnabled(s_reducedBeforeTest);
            Render::Effects::CrowdMode::SetEnabled(s_crowdBeforeTest);
        }
        Profile::Stop();
        s_running = false;
        s_spawned = false;
        RemoveCopies();
        ApplyToggles(Config{});
        s_current = Config{};
    }

    void WriteResult()
    {
        if (s_frameMs.empty())
            return;

        double sum = 0.0, max = 0.0;
        for (const float ms : s_frameMs)
        {
            sum += ms;
            max = std::max(max, static_cast<double>(ms));
        }
        const double average = sum / s_frameMs.size();

        // Hitches: frames far above the typical one. The count is in frames, not time, so it does not depend on the step length.
        const size_t rank = (s_frameMs.size() - 1) * 95 / 100;
        const size_t rank99 = (s_frameMs.size() - 1) * 99 / 100;
        std::vector<float> sorted(s_frameMs);
        std::sort(sorted.begin(), sorted.end());
        const double median = sorted[sorted.size() / 2];
        int slow = 0, hitches = 0, longest = 0;
        for (const float ms : s_frameMs)
        {
            if (ms > 33.4f)
                ++slow;
            if (ms > 2.0 * median && ms > 25.0f)
                ++hitches;
        }
        // Longest run of consecutive frames above 33 ms (a stall the player feels as a freeze).
        for (int run = 0, i = 0; i < static_cast<int>(s_frameMs.size()); ++i)
        {
            run = s_frameMs[i] > 33.4f ? run + 1 : 0;
            longest = std::max(longest, run);
        }
        g_ErrorReport.Write(L"[MOBA-BENCH] step=%ls median=%.2f p99=%.2f over33=%d hitches=%d longestRun=%d\r\n",
            s_current.name.c_str(), median, sorted[rank99], slow, hitches, longest);

        std::array<long long, POOL_COUNT> drops{};
        for (int i = 0; i < POOL_COUNT; ++i)
            drops[i] = s_drops[i] - s_dropsAtStart[i];
        std::array<long long, POOL_COUNT> decoration{};
        for (int i = 0; i < POOL_COUNT; ++i)
            decoration[i] = s_decorationDrops[i] - s_decorationDropsAtStart[i];

        g_ErrorReport.Write(
            L"[MOBA-BENCH] step=%ls n=%d tier=%d ms=%.2f fps=%.1f p95=%.2f max=%.2f frames=%d drawn=%.0f alive=%d"
            L" drops chars=%lld mounts=%lld particles=%lld sprites=%lld joints=%lld effects=%lld blurs=%lld points=%lld\r\n",
            s_current.name.c_str(), s_current.copies, s_current.tier, average, 1000.0 / average, sorted[rank], max,
            static_cast<int>(s_frameMs.size()), s_drawnSum / s_frameMs.size(), s_aliveLast,
            drops[0], drops[1], drops[2], drops[3], drops[4], drops[5], drops[6], drops[7]);
        g_ErrorReport.Write(L"[MOBA-BENCH] step=%ls crowd level=%d countLevel=%d cost=%.2f players=%d\r\n", s_current.name.c_str(),
            Render::Effects::CrowdMode::Level(), Render::Effects::CrowdMode::CountLevel(), Render::Effects::CrowdMode::CostMs(),
            Render::Effects::CrowdMode::PlayerCount());
        g_ErrorReport.Write(L"[MOBA-BENCH] step=%ls decorationDrops particles=%lld sprites=%lld joints=%lld effects=%lld\r\n",
            s_current.name.c_str(), decoration[static_cast<int>(Pool::Particle)], decoration[static_cast<int>(Pool::Sprite)],
            decoration[static_cast<int>(Pool::Joint)], decoration[static_cast<int>(Pool::Effect)]);
        std::array<long long, POOL_COUNT> created{};
        for (int i = 0; i < POOL_COUNT; ++i)
            created[i] = s_skillCreated[i] - s_skillCreatedAtStart[i];
        g_ErrorReport.Write(L"[MOBA-BENCH] step=%ls skillCreated particles=%lld sprites=%lld joints=%lld effects=%lld\r\n",
            s_current.name.c_str(), created[static_cast<int>(Pool::Particle)], created[static_cast<int>(Pool::Sprite)],
            created[static_cast<int>(Pool::Joint)], created[static_cast<int>(Pool::Effect)]);
    }

    // The plan file: one step per line, "name copies [t0..t3] [flags]"; '#' starts a comment.
    bool LoadPlan(const std::wstring& file)
    {
        std::wifstream input(file.c_str());
        if (!input)
            return false;

        s_plan.clear();
        std::wstring line;
        while (std::getline(input, line))
        {
            std::wistringstream words(line);
            Config config;
            if (!(words >> config.name) || config.name[0] == L'#' || !(words >> config.copies))
                continue;
            ReadFlags(words, config);
            s_plan.push_back(config);
        }
        return !s_plan.empty();
    }
}

void CountDrop(Pool pool)
{
    ++s_drops[static_cast<int>(pool)];
    if (Render::Effects::Budget::CreatingDecoration())
        ++s_decorationDrops[static_cast<int>(pool)];
}

bool Disabled(Feature feature)
{
    return (s_current.disabledFeatures & (1u << static_cast<int>(feature))) != 0;
}

void CountCreation(Pool pool, int type)
{
    if (!Render::Effects::Budget::CreatingDecoration())
        ++s_skillCreated[static_cast<int>(pool)];
    Profile::CountCreation(pool, type);
}

void CapturePasses()
{
    if (s_measuring)
        Profile::AddFrame();
}

bool ShadowsDisabled()
{
    return s_shadowsDisabled;
}

bool SimpleShadows()
{
    return s_current.simpleShadow;
}

void SetDrawingOtherCharacter(bool other)
{
    s_drawingOtherCharacter = other;
}

bool PlanarShadowSkipped()
{
    return s_drawingOtherCharacter && s_current.simpleShadow;
}

bool Command(const std::wstring& command)
{
    std::wistringstream words(command);
    std::wstring head;
    words >> head;

    if (head == L"$copias")
    {
        Config config;
        words >> config.copies;
        ReadFlags(words, config);
        s_running = false;
        if (config.copies <= 0)
            Stop();
        else
            Start(config);
        return true;
    }

    if (head == L"$bench")
    {
        std::wstring file;
        words >> file;
        if (file == L"stop" || !LoadPlan(file))
        {
            g_ErrorReport.Write(L"[MOBA-BENCH] stopped (%ls)\r\n", file.c_str());
            Stop();
            return true;
        }
        g_ErrorReport.Write(L"[MOBA-BENCH] start %ls steps=%d\r\n", file.c_str(), static_cast<int>(s_plan.size()));
        s_step = 0;
        s_running = true;
        Start(s_plan[s_step]);
        return true;
    }

    return false;
}

void Update()
{
    const Clock::time_point now = Clock::now();
    const double frameMs = MsSince(s_prevFrame, now);
    s_prevFrame = now;

    if (!s_spawned)
        return;

    if (SceneFlag != MAIN_SCENE)
    {
        Render::Effects::ReducedEquipment::SetEnabled(s_reducedBeforeTest);
        Render::Effects::CrowdMode::SetEnabled(s_crowdBeforeTest);
        Profile::Stop();
        s_running = false;
        s_spawned = false;
        ApplyToggles(Config{});
        return;
    }

    if (s_current.skills)
        CastSkills(std::min(frameMs, 100.0));

    if (!s_running)
        return;

    if (!s_measuring)
    {
        if (!s_current.coldStart && MsSince(s_stepStart, now) < WARMUP_MS)
            return;
        s_measuring = true;
        s_stepStart = now;
        s_dropsAtStart = s_drops;
        s_decorationDropsAtStart = s_decorationDrops;
        s_skillCreatedAtStart = s_skillCreated;
        if (s_current.profile)
            Profile::Begin();
        // What did not fit when the copies were created counts for this step too.
        for (const Pool pool : { Pool::Character, Pool::Mount })
            s_dropsAtStart[static_cast<int>(pool)] = s_dropsBeforeSpawn[static_cast<int>(pool)];
        if (!s_current.coldStart)
            return;
    }

    s_frameMs.push_back(static_cast<float>(frameMs));
    s_drawnSum += g_LastRenderedCharacterCount;
    s_aliveLast = g_LastLiveCharacterCount;

    if (MsSince(s_stepStart, now) < MEASURE_MS)
        return;

    WriteResult();
    Profile::Write(s_current.name);
    s_measuring = false;
    if (++s_step < s_plan.size())
    {
        Start(s_plan[s_step]);
        return;
    }

    g_ErrorReport.Write(L"[MOBA-BENCH] done\r\n");
    Stop();
}

}
