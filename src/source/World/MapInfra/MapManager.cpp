// MapManager.cpp: implementation of the CMapManager class.
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "World/MapInfra/MapManager.h"
#include "World/Moba/MobaMapVariant.h"
#include "Camera/CameraMove.h"
#include "GameLogic/Events/Cinematic/CDirection.h"
#include "Audio/DSPlaySound.h"
#include "Render/Sprites/GlobalBitmap.h"
#include "Data/DataHandler/LoadData.h"
#include "UI/NewUI/NewUISystem.h"
#include "GameLogic/Items/PersonalShopTitleImp.h"
#include "Render/Models/ZzzBMD.h"
#include "Engine/Object/ZzzCharacter.h"
#include "Render/Effects/ZzzEffect.h"
#include "Render/Terrain/ZzzLodTerrain.h"
#include "Engine/Object/ZzzObject.h"
#include "Engine/Object/ZzzOpenData.h"
#include "Render/Textures/ZzzTexture.h"
#include "GameLogic/Events/w_CursedTemple.h"
#include "Network/Server/WSclient.h"
#include "I18N/All.h"

// Object slots used for the imported MOBA test models (files Object101..Object106 in Data\Object200).
constexpr int MOBA_TEST_MODEL_FIRST = 100;
constexpr int MOBA_TEST_MODEL_LAST = 112;
constexpr int MOBA_CITY_MODEL_FIRST = 113;   // Lorencia models used by the medieval city around the nexuses (free slots 113..159)
namespace { void LoadMobaCityModels(); }   // defined below, used while loading the arena objects


CMapManager gMapManager;

CMapManager::CMapManager() // OK
{
    this->WorldActive = -1;
}

CMapManager::~CMapManager() // OK
{
}

void CMapManager::Load() // OK
{
    int i;
    bool Temp = true;

    LoadBitmap(L"Object8\\drop01.jpg", BITMAP_BUBBLE);

    switch (gMapManager.WorldActive)
    {
    case WD_0LORENCIA:
        gLoadData.AccessModel(MODEL_BIRD01, L"Data\\Object1\\", L"Bird", 1);
        gLoadData.OpenTexture(MODEL_BIRD01, L"Object1\\");
        gLoadData.AccessModel(MODEL_FISH01, L"Data\\Object1\\", L"Fish", 1);
        gLoadData.OpenTexture(MODEL_FISH01, L"Object1\\");
        break;
    case WD_1DUNGEON:
    case WD_4LOSTTOWER:
        gLoadData.AccessModel(MODEL_DUNGEON_STONE01, L"Data\\Object2\\", L"DungeonStone", 1);
        gLoadData.OpenTexture(MODEL_DUNGEON_STONE01, L"Object2\\");
        gLoadData.AccessModel(MODEL_BAT01, L"Data\\Object2\\", L"Bat", 1);
        gLoadData.OpenTexture(MODEL_BAT01, L"Object2\\");
        gLoadData.AccessModel(MODEL_RAT01, L"Data\\Object2\\", L"Rat", 1);
        gLoadData.OpenTexture(MODEL_RAT01, L"Object2\\");
        break;
    case WD_2DEVIAS:
    {
        vec3_t Pos, Ang;
        gLoadData.AccessModel(MODEL_NPC_SERBIS_DONKEY, L"Data\\Npc\\", L"obj_donkey");
        gLoadData.OpenTexture(MODEL_NPC_SERBIS_DONKEY, L"Npc\\");
        gLoadData.AccessModel(MODEL_NPC_SERBIS_FLAG, L"Data\\Npc\\", L"obj_flag");
        gLoadData.OpenTexture(MODEL_NPC_SERBIS_FLAG, L"Npc\\");

        Vector(0.f, 0.f, 0.f, Ang);
        Vector(0.f, 0.f, 270.f, Pos);
        Pos[0] = 191 * TERRAIN_SCALE; Pos[1] = 16 * TERRAIN_SCALE;
        CreateObject(MODEL_NPC_SERBIS_DONKEY, Pos, Ang);
        Pos[0] = 191 * TERRAIN_SCALE; Pos[1] = 17 * TERRAIN_SCALE;
        CreateObject(MODEL_NPC_SERBIS_FLAG, Pos, Ang);

        gLoadData.AccessModel(MODEL_WARP, L"Data\\Npc\\", L"warp01");
        gLoadData.AccessModel(MODEL_WARP2, L"Data\\Npc\\", L"warp02");
        gLoadData.AccessModel(MODEL_WARP3, L"Data\\Npc\\", L"warp03");
        gLoadData.OpenTexture(MODEL_WARP, L"Npc\\");
        gLoadData.OpenTexture(MODEL_WARP2, L"Npc\\");
        gLoadData.OpenTexture(MODEL_WARP3, L"Npc\\");
        Vector(0.f, 0.f, 10.f, Ang);
        Vector(0.f, 0.f, 0.f, Pos);
        Pos[0] = 53 * TERRAIN_SCALE + 50.f;
        Pos[1] = 92 * TERRAIN_SCALE + 20.f;
        CreateObject(MODEL_WARP, Pos, Ang);
    }
    break;
    case WD_3NORIA:
        gLoadData.AccessModel(MODEL_BUTTERFLY01, L"Data\\Object1\\", L"Butterfly", 1);
        gLoadData.OpenTexture(MODEL_BUTTERFLY01, L"Object1\\");
        gLoadData.AccessModel(MODEL_WARP, L"Data\\Npc\\", L"warp01");
        gLoadData.AccessModel(MODEL_WARP2, L"Data\\Npc\\", L"warp02");
        gLoadData.AccessModel(MODEL_WARP3, L"Data\\Npc\\", L"warp03");

        gLoadData.OpenTexture(MODEL_WARP, L"Npc\\");
        gLoadData.OpenTexture(MODEL_WARP2, L"Npc\\");
        gLoadData.OpenTexture(MODEL_WARP3, L"Npc\\");

        vec3_t Pos, Ang;
        Vector(0.f, 0.f, 10.f, Ang);
        Vector(0.f, 0.f, 0.f, Pos);
        Pos[0] = 223 * TERRAIN_SCALE; Pos[1] = 30 * TERRAIN_SCALE;
        CreateObject(MODEL_WARP, Pos, Ang);
        break;
    case WD_5UNKNOWN:
        for (int i = 0; i < 5; i++)
            gLoadData.AccessModel(MODEL_BIG_METEO1 + i, L"Data\\Object6\\", L"Meteo", i + 1);

        gLoadData.AccessModel(MODEL_BOSS_HEAD, L"Data\\Object6\\", L"BossHead", 1);
        gLoadData.AccessModel(MODEL_PRINCESS, L"Data\\Object6\\", L"Princess", 1);
        for (int i = MODEL_BIG_METEO1; i <= MODEL_PRINCESS; i++)
            gLoadData.OpenTexture(i, L"Object6\\");
        break;
    case WD_6STADIUM:
        gLoadData.AccessModel(MODEL_BUG01, L"Data\\Object7\\", L"Bug", 1);
        gLoadData.OpenTexture(MODEL_BUG01, L"Object7\\");
        break;
    case WD_7ATLANSE:
    case WD_67DOPPLEGANGER3:
        for (int i = 1; i < 9; i++)
        {
            gLoadData.AccessModel(MODEL_FISH01 + i, L"Data\\Object8\\", L"Fish", i + 1);
            gLoadData.OpenTexture(MODEL_FISH01 + i, L"Object8\\");
        }

        for (int i = 0; i < 32; i++)
        {
            wchar_t FileName[100];
            if (i < 10)
                mu_swprintf(FileName, L"Object8\\wt0%d.jpg", i);
            else
                mu_swprintf(FileName, L"Object8\\wt%d.jpg", i);

            LoadBitmap(FileName, BITMAP_WATER + i, GL_LINEAR, GL_REPEAT, false);

            if (i < 10)
                mu_swprintf(FileName, L"wt0%d.jpg", i);
            else
                mu_swprintf(FileName, L"wt%d.jpg", i);
            wcscpy(Bitmaps[BITMAP_WATER + i].FileName, FileName);
        }
        break;
    case WD_8TARKAN:
        LoadBitmap(L"Object9\\sand01.jpg", BITMAP_CHROME + 2, GL_LINEAR, GL_REPEAT);
        LoadBitmap(L"Object9\\sand02.jpg", BITMAP_CHROME + 3, GL_LINEAR, GL_REPEAT);
        LoadBitmap(L"Object9\\Impack03.jpg", BITMAP_IMPACT, GL_LINEAR, GL_CLAMP_TO_EDGE);
        gLoadData.AccessModel(MODEL_BUG01 + 1, L"Data\\Object9\\", L"Bug", 2);
        gLoadData.OpenTexture(MODEL_BUG01 + 1, L"Object9\\");
        break;
    case WD_10HEAVEN:
        LoadBitmap(L"Effect\\clouds.jpg", BITMAP_CLOUD, GL_LINEAR, GL_CLAMP_TO_EDGE);
        gLoadData.AccessModel(MODEL_CLOUD, L"Data\\Object11\\", L"cloud");
        gLoadData.OpenTexture(MODEL_CLOUD, L"Object11\\");

        LoadBitmap(L"Effect\\cloudLight.jpg", BITMAP_CLOUD + 1, GL_LINEAR, GL_CLAMP_TO_EDGE);
        break;

    case WD_11BLOODCASTLE1:
    case WD_11BLOODCASTLE1 + 1:
    case WD_11BLOODCASTLE1 + 2:
    case WD_11BLOODCASTLE1 + 3:
    case WD_11BLOODCASTLE1 + 4:
    case WD_11BLOODCASTLE1 + 5:
    case WD_11BLOODCASTLE1 + 6:
    case WD_52BLOODCASTLE_MASTER_LEVEL:
    {
        gLoadData.AccessModel(MODEL_CROW, L"Data\\Object12\\", L"Crow", 1);
        gLoadData.OpenTexture(MODEL_CROW, L"Object12\\");

        for (int i = 0; i < 2; ++i)
            gLoadData.OpenTexture(MODEL_GATE + i, L"Monster\\");

        LoadBitmap(L"Effect\\clouds.jpg", BITMAP_CLOUD, GL_LINEAR, GL_CLAMP_TO_EDGE);
        LoadWaveFile(SOUND_BLOODCASTLE, L"Data\\Sound\\iBloodCastle.wav", 1);
    }
    break;
    case WD_200_MOBA_ARENA: // MOBA Arena reuses Crywolf assets
    case WD_34CRYWOLF_1ST:
    {
        // ambient life of the MOBA arena (GOBoid.cpp): birds and butterflies drifting around the hero
        gLoadData.AccessModel(MODEL_BIRD01, L"Data\\Object1\\", L"Bird", 1);
        gLoadData.OpenTexture(MODEL_BIRD01, L"Object1\\");
        gLoadData.AccessModel(MODEL_BUTTERFLY01, L"Data\\Object1\\", L"Butterfly", 1);
        gLoadData.OpenTexture(MODEL_BUTTERFLY01, L"Object1\\");

        gLoadData.AccessModel(MODEL_SCOLPION, L"Data\\Object35\\", L"scorpion");
        gLoadData.OpenTexture(MODEL_SCOLPION, L"Object35\\");

        LoadBitmap(L"Effect\\Map_Smoke1.jpg", BITMAP_CHROME + 2, GL_LINEAR, GL_REPEAT);
        LoadBitmap(L"Effect\\Map_Smoke2.tga", BITMAP_CHROME + 3, GL_LINEAR, GL_REPEAT);
        LoadBitmap(L"Effect\\mhoujin_R.jpg", BITMAP_MAGIC_CIRCLE, GL_LINEAR, GL_CLAMP_TO_EDGE);

        gLoadData.AccessModel(MODEL_ARROW_TANKER, L"Data\\Monster\\", L"arrowstusk");
        gLoadData.OpenTexture(MODEL_ARROW_TANKER, L"Monster\\");
        gLoadData.AccessModel(MODEL_ARROW_TANKER_HIT, L"Data\\Monster\\", L"arrowstusk");
        gLoadData.OpenTexture(MODEL_ARROW_TANKER_HIT, L"Monster\\");

        LoadBitmap(L"Effect\\Impack03.jpg", BITMAP_EXT_LOG_IN + 2);
        LoadBitmap(L"Logo\\chasellight.jpg", BITMAP_EFFECT);

        LoadWaveFile(SOUND_CRY1ST_AMBIENT, L"Data\\Sound\\w35\\crywolf_ambi.wav", 1, true);
        LoadWaveFile(SOUND_CRY1ST_WWOLF_MOVE1, L"Data\\Sound\\w35\\ww_idle1.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_WWOLF_MOVE2, L"Data\\Sound\\w35\\ww_idle2.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_WWOLF_ATTACK1, L"Data\\Sound\\w35\\ww_attack1.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_WWOLF_ATTACK2, L"Data\\Sound\\w35\\ww_attack2.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_WWOLF_DIE, L"Data\\Sound\\w35\\ww_death.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_SCOUT1_MOVE1, L"Data\\Sound\\w35\\ww_s1_idle1.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_SCOUT1_MOVE2, L"Data\\Sound\\w35\\ww_s1_idle2.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_SCOUT1_ATTACK1, L"Data\\Sound\\w35\\ww_s1_attack1.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_SCOUT1_ATTACK2, L"Data\\Sound\\w35\\ww_s1_attack2.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_SCOUT1_DIE, L"Data\\Sound\\w35\\ww_s1_death.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_SCOUT2_MOVE1, L"Data\\Sound\\w35\\ww_s2_idle1.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_SCOUT2_MOVE2, L"Data\\Sound\\w35\\ww_s2_idle2.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_SCOUT2_ATTACK1, L"Data\\Sound\\w35\\ww_s2_attack1.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_SCOUT2_ATTACK2, L"Data\\Sound\\w35\\ww_s2_attack2.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_SCOUT2_DIE, L"Data\\Sound\\w35\\ww_s2_death.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_SCOUT3_MOVE1, L"Data\\Sound\\w35\\ww_s3_idle1.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_SCOUT3_MOVE2, L"Data\\Sound\\w35\\ww_s3_idle2.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_SCOUT3_ATTACK1, L"Data\\Sound\\w35\\ww_s3_attack1.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_SCOUT3_ATTACK2, L"Data\\Sound\\w35\\ww_s3_attack2.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_SCOUT3_DIE, L"Data\\Sound\\w35\\ww_s3_death.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_SORAM_MOVE1, L"Data\\Sound\\w35\\soram_idle1.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_SORAM_MOVE2, L"Data\\Sound\\w35\\soram_idle2.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_SORAM_ATTACK1, L"Data\\Sound\\w35\\soram_attack1.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_SORAM_ATTACK2, L"Data\\Sound\\w35\\soram_attack2.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_SORAM_DIE, L"Data\\Sound\\w35\\soram_death.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_BALRAM_MOVE1, L"Data\\Sound\\w35\\balram_idle1.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_BALRAM_MOVE2, L"Data\\Sound\\w35\\balram_idle2.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_BALRAM_ATTACK1, L"Data\\Sound\\w35\\balram_attack1.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_BALRAM_ATTACK2, L"Data\\Sound\\w35\\balram_attack2.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_BALRAM_DIE, L"Data\\Sound\\w35\\balram_death.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_BALGAS_MOVE1, L"Data\\Sound\\w35\\balga_idle1.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_BALGAS_MOVE2, L"Data\\Sound\\w35\\balga_idle2.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_BALGAS_ATTACK1, L"Data\\Sound\\w35\\balga_at1.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_BALGAS_ATTACK2, L"Data\\Sound\\w35\\balga_at2.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_BALGAS_DIE, L"Data\\Sound\\w35\\balga_death.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_BALGAS_SKILL1, L"Data\\Sound\\w35\\balga_skill1.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_BALGAS_SKILL2, L"Data\\Sound\\w35\\balga_skill2.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_DARKELF_MOVE1, L"Data\\Sound\\w35\\darkelf_idle1.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_DARKELF_MOVE2, L"Data\\Sound\\w35\\darkelf_idle2.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_DARKELF_ATTACK1, L"Data\\Sound\\w35\\darkelf_at1.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_DARKELF_ATTACK2, L"Data\\Sound\\w35\\darkelf_at2.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_DARKELF_DIE, L"Data\\Sound\\w35\\darkelf_death.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_DARKELF_SKILL1, L"Data\\Sound\\w35\\darkelf_skill1.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_DARKELF_SKILL2, L"Data\\Sound\\w35\\darkelf_skill2.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_DEATHSPIRIT_MOVE1, L"Data\\Sound\\w35\\dths_idle1.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_DEATHSPIRIT_MOVE2, L"Data\\Sound\\w35\\dths_idle2.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_DEATHSPIRIT_ATTACK1, L"Data\\Sound\\w35\\dths_at1.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_DEATHSPIRIT_ATTACK2, L"Data\\Sound\\w35\\dths_at2.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_DEATHSPIRIT_DIE, L"Data\\Sound\\w35\\dths_deat.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_TANKER_ATTACK1, L"Data\\Sound\\w35\\tanker_attack.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_TANKER_DIE, L"Data\\Sound\\w35\\tanker_death.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_SUMMON, L"Data\\Sound\\w35\\spawn_single.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_SUCCESS, L"Data\\Sound\\w35\\CW_win.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_FAILED, L"Data\\Sound\\w35\\CW_lose.wav", 1);
    }
    break;
    case WD_30BATTLECASTLE:
        LoadBitmap(L"Effect\\Map_Smoke1.jpg", BITMAP_CHROME + 2, GL_LINEAR, GL_REPEAT);
        LoadBitmap(L"Effect\\Map_Smoke2.tga", BITMAP_CHROME + 3, GL_LINEAR, GL_REPEAT);
        LoadBitmap(L"World31\\Map1.jpg", BITMAP_INTERFACE_MAP + 1, GL_LINEAR, GL_CLAMP_TO_EDGE);
        LoadBitmap(L"World31\\Map2.jpg", BITMAP_INTERFACE_MAP + 2, GL_LINEAR, GL_CLAMP_TO_EDGE);

        LoadWaveFile(SOUND_BC_AMBIENT, L"Data\\Sound\\BattleCastle\\aSiegeAmbi.wav", 1, true);
        LoadWaveFile(SOUND_BC_AMBIENT_BATTLE1, L"Data\\Sound\\BattleCastle\\RanAmbi1.wav", 1, true);
        LoadWaveFile(SOUND_BC_AMBIENT_BATTLE2, L"Data\\Sound\\BattleCastle\\RanAmbi2.wav", 1, true);
        LoadWaveFile(SOUND_BC_AMBIENT_BATTLE3, L"Data\\Sound\\BattleCastle\\RanAmbi3.wav", 1, true);
        LoadWaveFile(SOUND_BC_AMBIENT_BATTLE4, L"Data\\Sound\\BattleCastle\\RanAmbi4.wav", 1, true);
        LoadWaveFile(SOUND_BC_AMBIENT_BATTLE5, L"Data\\Sound\\BattleCastle\\RanAmbi5.wav", 1, true);
        LoadWaveFile(SOUND_BC_GUARD_STONE_DIS, L"Data\\Sound\\BattleCastle\\oGuardStoneDis.wav", 1, true);
        LoadWaveFile(SOUND_BC_SHIELD_SPACE_DIS, L"Data\\Sound\\BattleCastle\\oProtectionDis.wav", 1, true);
        LoadWaveFile(SOUND_BC_CATAPULT_ATTACK, L"Data\\Sound\\BattleCastle\\oSWFire.wav", 1, true);
        LoadWaveFile(SOUND_BC_CATAPULT_HIT, L"Data\\Sound\\BattleCastle\\oSWHitG.wav", MAX_CHANNEL, true);
        LoadWaveFile(SOUND_BC_WALL_HIT, L"Data\\Sound\\BattleCastle\\oSWHit.wav", MAX_CHANNEL, true);

        LoadWaveFile(SOUND_BC_GATE_OPEN, L"Data\\Sound\\BattleCastle\\oCDoorMove.wav", 1, true);
        LoadWaveFile(SOUND_BC_GUARDIAN_ATTACK, L"Data\\Sound\\BattleCastle\\mGMercAttack.wav", 1, true);
        LoadWaveFile(SOUND_BMS_STUN, L"Data\\Sound\\BattleCastle\\sDStun.wav", MAX_CHANNEL, true);
        LoadWaveFile(SOUND_BMS_STUN_REMOVAL, L"Data\\Sound\\BattleCastle\\sDStunCancel.wav", MAX_CHANNEL, true);
        LoadWaveFile(SOUND_BMS_MANA, L"Data\\Sound\\BattleCastle\\sDSwllMana.wav", MAX_CHANNEL, true);
        LoadWaveFile(SOUND_BMS_INVISIBLE, L"Data\\Sound\\BattleCastle\\sDTrans.wav", MAX_CHANNEL, true);
        LoadWaveFile(SOUND_BMS_VISIBLE, L"Data\\Sound\\BattleCastle\\sDStunCancel.wav", MAX_CHANNEL, true);
        LoadWaveFile(SOUND_BMS_MAGIC_REMOVAL, L"Data\\Sound\\BattleCastle\\sDMagicCancel.wav", MAX_CHANNEL, true);
        LoadWaveFile(SOUND_BCS_RUSH, L"Data\\Sound\\BattleCastle\\sCHaveyBlow.wav", MAX_CHANNEL, true);
        LoadWaveFile(SOUND_BCS_JAVELIN, L"Data\\Sound\\BattleCastle\\sCShockWave.wav", MAX_CHANNEL, true);
        LoadWaveFile(SOUND_BCS_DEEP_IMPACT, L"Data\\Sound\\BattleCastle\\sCFireArrow.wav", MAX_CHANNEL, true);
        LoadWaveFile(SOUND_BCS_DEATH_CANON, L"Data\\Sound\\BattleCastle\\sCMW.wav", MAX_CHANNEL, true);
        LoadWaveFile(SOUND_BCS_ONE_FLASH, L"Data\\Sound\\BattleCastle\\sCColdAttack.wav", MAX_CHANNEL, true);
        LoadWaveFile(SOUND_BCS_SPACE_SPLIT, L"Data\\Sound\\BattleCastle\\sCDarkAttack.wav", MAX_CHANNEL, true);
        LoadWaveFile(SOUND_BCS_BRAND_OF_SKILL, L"Data\\Sound\\BattleCastle\\sCDarkAssist.wav", 1, true);
        break;

    case WD_31HUNTING_GROUND:
        gLoadData.AccessModel(MODEL_BUTTERFLY01, L"Data\\Object1\\", L"Butterfly", 1);
        gLoadData.OpenTexture(MODEL_BUTTERFLY01, L"Object1\\");

        LoadBitmap(L"Effect\\clouds.jpg", BITMAP_CLOUD, GL_LINEAR, GL_CLAMP_TO_EDGE);
        LoadBitmap(L"Monster\\bossmap1_R.jpg", BITMAP_HGBOSS_PATTERN, GL_LINEAR, GL_CLAMP_TO_EDGE);
        LoadBitmap(L"Monster\\bosswing.tga", BITMAP_HGBOSS_WING, GL_NEAREST, GL_REPEAT);
        LoadBitmap(L"Skill\\bossrock1_R.JPG", BITMAP_FISSURE_FIRE, GL_LINEAR, GL_CLAMP_TO_EDGE);

        LoadWaveFile(SOUND_BC_HUNTINGGROUND_AMBIENT, L"Data\\Sound\\w31\\aW31.wav", 1, true);
        LoadWaveFile(SOUND_BC_AXEWARRIOR_MOVE1, L"Data\\Sound\\w31\\mAWidle1.wav", 1);
        LoadWaveFile(SOUND_BC_AXEWARRIOR_MOVE2, L"Data\\Sound\\w31\\mAWidle2.wav", 1);
        LoadWaveFile(SOUND_BC_AXEWARRIOR_ATTACK1, L"Data\\Sound\\w31\\mAWattack1.wav", 1);
        LoadWaveFile(SOUND_BC_AXEWARRIOR_ATTACK2, L"Data\\Sound\\w31\\mAWattack2.wav", 1);
        LoadWaveFile(SOUND_BC_AXEWARRIOR_DIE, L"Data\\Sound\\w31\\mAWdeath.wav", 1);
        LoadWaveFile(SOUND_BC_LIZARDWARRIOR_MOVE1, L"Data\\Sound\\w31\\mLWidle1.wav", 1);
        LoadWaveFile(SOUND_BC_LIZARDWARRIOR_MOVE2, L"Data\\Sound\\w31\\mLWidle2.wav", 1);
        LoadWaveFile(SOUND_BC_LIZARDWARRIOR_ATTACK1, L"Data\\Sound\\w31\\mLWattack1.wav", 1);
        LoadWaveFile(SOUND_BC_LIZARDWARRIOR_ATTACK2, L"Data\\Sound\\w31\\mLWattack2.wav", 1);
        LoadWaveFile(SOUND_BC_LIZARDWARRIOR_DIE, L"Data\\Sound\\w31\\mLWdeath.wav", 1);
        LoadWaveFile(SOUND_BC_POISONGOLEM_MOVE1, L"Data\\Sound\\w31\\mPGidle1.wav", 1);
        LoadWaveFile(SOUND_BC_POISONGOLEM_MOVE2, L"Data\\Sound\\w31\\mPGidle2.wav", 1);
        LoadWaveFile(SOUND_BC_POISONGOLEM_ATTACK1, L"Data\\Sound\\w31\\mPGattack1.wav", 1);
        LoadWaveFile(SOUND_BC_POISONGOLEM_ATTACK2, L"Data\\Sound\\w31\\mPGattack2.wav", 1);
        LoadWaveFile(SOUND_BC_POISONGOLEM_ATTACK3, L"Data\\Sound\\w31\\mPGeff1.wav", 1);
        LoadWaveFile(SOUND_BC_POISONGOLEM_DIE, L"Data\\Sound\\w31\\mPGdeath.wav", 1);
        LoadWaveFile(SOUND_BC_QUEENBEE_MOVE1, L"Data\\Sound\\w31\\mQBidle1.wav", 1);
        LoadWaveFile(SOUND_BC_QUEENBEE_MOVE2, L"Data\\Sound\\w31\\mQBidle2.wav", 1);
        LoadWaveFile(SOUND_BC_QUEENBEE_ATTACK1, L"Data\\Sound\\w31\\mQBattack1.wav", 1);
        LoadWaveFile(SOUND_BC_QUEENBEE_ATTACK2, L"Data\\Sound\\w31\\mQBattack2.wav", 1);
        LoadWaveFile(SOUND_BC_QUEENBEE_DIE, L"Data\\Sound\\w31\\mQBdeath.wav", 1);
        LoadWaveFile(SOUND_BC_FIREGOLEM_MOVE1, L"Data\\Sound\\w31\\mFGidle1.wav", 1);
        LoadWaveFile(SOUND_BC_FIREGOLEM_MOVE2, L"Data\\Sound\\w31\\mFGidle2.wav", 1);
        LoadWaveFile(SOUND_BC_FIREGOLEM_ATTACK1, L"Data\\Sound\\w31\\mFGattack1.wav", 1);
        LoadWaveFile(SOUND_BC_FIREGOLEM_ATTACK2, L"Data\\Sound\\w31\\mFGattack2.wav", 1);
        LoadWaveFile(SOUND_BC_FIREGOLEM_DIE, L"Data\\Sound\\w31\\mFGdeath.wav", 1);
        LoadWaveFile(SOUND_BC_EROHIM_ENTER, L"Data\\Sound\\w31\\mELOidle1.wav", 1);
        LoadWaveFile(SOUND_BC_EROHIM_ATTACK1, L"Data\\Sound\\w31\\mELOattack1.wav", 1);
        LoadWaveFile(SOUND_BC_EROHIM_ATTACK2, L"Data\\Sound\\w31\\mELOattack2.wav", 1);
        LoadWaveFile(SOUND_BC_EROHIM_ATTACK3, L"Data\\Sound\\w31\\mELOeff1.wav", 1);
        LoadWaveFile(SOUND_BC_EROHIM_DIE, L"Data\\Sound\\w31\\mELOdeath.wav", 1);
        break;
    case WD_33AIDA:
        gLoadData.AccessModel(MODEL_BUTTERFLY01, L"Data\\Object1\\", L"Butterfly", 1);
        gLoadData.OpenTexture(MODEL_BUTTERFLY01, L"Object1\\");
        gLoadData.AccessModel(MODEL_TREE_ATTACK, L"Data\\Object34\\", L"tree_eff");
        gLoadData.OpenTexture(MODEL_TREE_ATTACK, L"Object34\\");
        gLoadData.AccessModel(MODEL_BUG01 + 1, L"Data\\Object9\\", L"Bug", 2);
        gLoadData.OpenTexture(MODEL_BUG01 + 1, L"Object9\\");

        LoadBitmap(L"Effect\\clouds.jpg", BITMAP_CLOUD, GL_LINEAR, GL_CLAMP_TO_EDGE);

        LoadWaveFile(SOUND_AIDA_AMBIENT, L"Data\\Sound\\w34\\aida_ambi.wav", 1, true);
        LoadWaveFile(SOUND_AIDA_BLUEGOLEM_MOVE1, L"Data\\Sound\\w34\\bg_idle1.wav", 1);
        LoadWaveFile(SOUND_AIDA_BLUEGOLEM_MOVE2, L"Data\\Sound\\w34\\bg_idle2.wav", 1);
        LoadWaveFile(SOUND_AIDA_BLUEGOLEM_ATTACK1, L"Data\\Sound\\w34\\bg_attack1.wav", 1);
        LoadWaveFile(SOUND_AIDA_BLUEGOLEM_ATTACK2, L"Data\\Sound\\w34\\bg_attack2.wav", 1);
        LoadWaveFile(SOUND_AIDA_BLUEGOLEM_DIE, L"Data\\Sound\\w34\\bg_death.wav", 1);
        LoadWaveFile(SOUND_AIDA_DEATHRAIDER_MOVE1, L"Data\\Sound\\w34\\dr_idle1.wav", 1);
        LoadWaveFile(SOUND_AIDA_DEATHRAIDER_MOVE2, L"Data\\Sound\\w34\\dr_idle2.wav", 1);
        LoadWaveFile(SOUND_AIDA_DEATHRAIDER_ATTACK1, L"Data\\Sound\\w34\\dr_attack1.wav", 1);
        LoadWaveFile(SOUND_AIDA_DEATHRAIDER_ATTACK2, L"Data\\Sound\\w34\\dr_attack2.wav", 1);
        LoadWaveFile(SOUND_AIDA_DEATHRAIDER_DIE, L"Data\\Sound\\w34\\dr_death.wav", 1);
        LoadWaveFile(SOUND_AIDA_DEATHTREE_MOVE1, L"Data\\Sound\\w34\\dt_idle1.wav", 1);
        LoadWaveFile(SOUND_AIDA_DEATHTREE_MOVE2, L"Data\\Sound\\w34\\dt_idle2.wav", 1);
        LoadWaveFile(SOUND_AIDA_DEATHTREE_ATTACK1, L"Data\\Sound\\w34\\dt_attack1.wav", 1);
        LoadWaveFile(SOUND_AIDA_DEATHTREE_ATTACK2, L"Data\\Sound\\w34\\dt_attack2.wav", 1);
        LoadWaveFile(SOUND_AIDA_DEATHTREE_DIE, L"Data\\Sound\\w34\\dt_death.wav", 1);
        LoadWaveFile(SOUND_AIDA_FORESTORC_MOVE1, L"Data\\Sound\\w34\\fo_idle1.wav", 1);
        LoadWaveFile(SOUND_AIDA_FORESTORC_MOVE2, L"Data\\Sound\\w34\\fo_idle2.wav", 1);
        LoadWaveFile(SOUND_AIDA_FORESTORC_ATTACK1, L"Data\\Sound\\w34\\fo_attack1.wav", 1);
        LoadWaveFile(SOUND_AIDA_FORESTORC_ATTACK2, L"Data\\Sound\\w34\\fo_attack2.wav", 1);
        LoadWaveFile(SOUND_AIDA_FORESTORC_DIE, L"Data\\Sound\\w34\\fo_death.wav", 1);
        LoadWaveFile(SOUND_AIDA_HELL_MOVE1, L"Data\\Sound\\w34\\hm_idle1.wav", 1);
        LoadWaveFile(SOUND_AIDA_HELL_MOVE2, L"Data\\Sound\\w34\\hm_idle2.wav", 1);
        LoadWaveFile(SOUND_AIDA_HELL_ATTACK1, L"Data\\Sound\\w34\\hm_attack1.wav", 1);
        LoadWaveFile(SOUND_AIDA_HELL_ATTACK2, L"Data\\Sound\\w34\\hm_firelay.wav", 1);
        LoadWaveFile(SOUND_AIDA_HELL_ATTACK3, L"Data\\Sound\\w34\\hm_bloodywind.wav", 1);
        LoadWaveFile(SOUND_AIDA_HELL_DIE, L"Data\\Sound\\w34\\hm_death.wav", 1);
        LoadWaveFile(SOUND_AIDA_WITCHQUEEN_MOVE1, L"Data\\Sound\\w34\\wq_idle1.wav", 1);
        LoadWaveFile(SOUND_AIDA_WITCHQUEEN_MOVE2, L"Data\\Sound\\w34\\wq_idle2.wav", 1);
        LoadWaveFile(SOUND_AIDA_WITCHQUEEN_ATTACK1, L"Data\\Sound\\w34\\wq_attack1.wav", 1);
        LoadWaveFile(SOUND_AIDA_WITCHQUEEN_ATTACK2, L"Data\\Sound\\w34\\wq_attack2.wav", 1);
        LoadWaveFile(SOUND_AIDA_WITCHQUEEN_DIE, L"Data\\Sound\\w34\\wq_death.wav", 1);
        LoadWaveFile(SOUND_CHAOS_THUNDER01, L"Data\\Sound\\eElec1.wav", 1);
        LoadWaveFile(SOUND_CHAOS_THUNDER02, L"Data\\Sound\\eElec2.wav", 1);
        break;
    case WD_68DOPPLEGANGER4:
        LoadBitmap(L"Effect\\clouds.jpg", BITMAP_CLOUD, GL_LINEAR, GL_CLAMP_TO_EDGE);
        LoadBitmap(L"effect\\water.jpg", BITMAP_TWINTAIL_WATER, GL_LINEAR, GL_CLAMP_TO_EDGE);
    case WD_37KANTURU_1ST:
        gLoadData.AccessModel(MODEL_BUTTERFLY01, L"Data\\Object1\\", L"Butterfly", 1);
        gLoadData.OpenTexture(MODEL_BUTTERFLY01, L"Object1\\");

        LoadWaveFile(SOUND_KANTURU_1ST_BG_WATERFALL, L"Data\\Sound\\w37\\kan_ruin_waterfall.wav", 1);
        LoadWaveFile(SOUND_KANTURU_1ST_BG_ELEC, L"Data\\Sound\\w37\\kan_ruin_elec.wav", 1);
        LoadWaveFile(SOUND_KANTURU_1ST_BG_WHEEL, L"Data\\Sound\\w37\\kan_ruin_wheel.wav", 1);
        LoadWaveFile(SOUND_KANTURU_1ST_BG_PLANT, L"Data\\Sound\\w37\\kan_ruin_plant.wav", 1);
        LoadWaveFile(SOUND_KANTURU_1ST_BG_GLOBAL, L"Data\\Sound\\w37\\kan_ruin_global.wav", 1);
        LoadWaveFile(SOUND_KANTURU_1ST_BER_MOVE1, L"Data\\Sound\\w37\\ber_idle-01.wav", 1);
        LoadWaveFile(SOUND_KANTURU_1ST_BER_MOVE2, L"Data\\Sound\\w37\\ber_idle-02.wav", 1);
        LoadWaveFile(SOUND_KANTURU_1ST_BER_ATTACK1, L"Data\\Sound\\w37\\ber_attack-01.wav", 1);
        LoadWaveFile(SOUND_KANTURU_1ST_BER_ATTACK2, L"Data\\Sound\\w37\\ber_attack-02.wav", 1);
        LoadWaveFile(SOUND_KANTURU_1ST_BER_DIE, L"Data\\Sound\\w37\\ber_death.wav", 1);
        LoadWaveFile(SOUND_KANTURU_1ST_GIGAN_MOVE1, L"Data\\Sound\\w37\\gigan_idle-01.wav", 1);
        LoadWaveFile(SOUND_KANTURU_1ST_GIGAN_ATTACK1, L"Data\\Sound\\w37\\gigan_attack-01.wav", 1);
        LoadWaveFile(SOUND_KANTURU_1ST_GIGAN_ATTACK2, L"Data\\Sound\\w37\\gigan_attack-02.wav", 1);
        LoadWaveFile(SOUND_KANTURU_1ST_GIGAN_DIE, L"Data\\Sound\\w37\\gigan_death.wav", 1);
        LoadWaveFile(SOUND_KANTURU_1ST_GENO_MOVE1, L"Data\\Sound\\w37\\geno_idle-01.wav", 1);
        LoadWaveFile(SOUND_KANTURU_1ST_GENO_MOVE2, L"Data\\Sound\\w37\\geno_idle-02.wav", 1);
        LoadWaveFile(SOUND_KANTURU_1ST_GENO_ATTACK1, L"Data\\Sound\\w37\\geno_attack-01.wav", 1);
        LoadWaveFile(SOUND_KANTURU_1ST_GENO_ATTACK2, L"Data\\Sound\\w37\\geno_attack-02.wav", 1);
        LoadWaveFile(SOUND_KANTURU_1ST_GENO_DIE, L"Data\\Sound\\w37\\geno_death.wav", 1);
        LoadWaveFile(SOUND_KANTURU_1ST_KENTA_MOVE1, L"Data\\Sound\\w37\\kenta_idle-01.wav", 1);
        LoadWaveFile(SOUND_KANTURU_1ST_KENTA_MOVE2, L"Data\\Sound\\w37\\kenta_idle-02.wav", 1);
        LoadWaveFile(SOUND_KANTURU_1ST_KENTA_ATTACK1, L"Data\\Sound\\w37\\kenta_attack-01.wav", 1);
        LoadWaveFile(SOUND_KANTURU_1ST_KENTA_ATTACK2, L"Data\\Sound\\w37\\kenta_skill-01.wav", 1);
        LoadWaveFile(SOUND_KANTURU_1ST_KENTA_DIE, L"Data\\Sound\\w37\\kenta_death.wav", 1);
        LoadWaveFile(SOUND_KANTURU_1ST_BLADE_MOVE1, L"Data\\Sound\\w37\\blade_idle-01.wav", 1);
        LoadWaveFile(SOUND_KANTURU_1ST_BLADE_MOVE2, L"Data\\Sound\\w37\\blade_idle-02.wav", 1);
        LoadWaveFile(SOUND_KANTURU_1ST_BLADE_ATTACK1, L"Data\\Sound\\w37\\blade_attack-01.wav", 1);
        LoadWaveFile(SOUND_KANTURU_1ST_BLADE_ATTACK2, L"Data\\Sound\\w37\\blade_attack-02.wav", 1);
        LoadWaveFile(SOUND_KANTURU_1ST_BLADE_DIE, L"Data\\Sound\\w37\\blade_death.wav", 1);
        LoadWaveFile(SOUND_KANTURU_1ST_SATI_MOVE1, L"Data\\Sound\\w37\\sati_idle-01.wav", 1);
        LoadWaveFile(SOUND_KANTURU_1ST_SATI_MOVE2, L"Data\\Sound\\w37\\sati_idle-02.wav", 1);
        LoadWaveFile(SOUND_KANTURU_1ST_SATI_ATTACK1, L"Data\\Sound\\w37\\sati_attack-01.wav", 1);
        LoadWaveFile(SOUND_KANTURU_1ST_SATI_ATTACK2, L"Data\\Sound\\w37\\sati_attack-02.wav", 1);
        LoadWaveFile(SOUND_KANTURU_1ST_SATI_DIE, L"Data\\Sound\\w37\\sati_death.wav", 1);
        LoadWaveFile(SOUND_KANTURU_1ST_SWOLF_MOVE1, L"Data\\Sound\\w37\\swolf_idle-01.wav", 1);
        LoadWaveFile(SOUND_KANTURU_1ST_SWOLF_MOVE2, L"Data\\Sound\\w37\\swolf_idle-02.wav", 1);
        LoadWaveFile(SOUND_KANTURU_1ST_SWOLF_ATTACK1, L"Data\\Sound\\w37\\swolf_attack-01.wav", 1);
        LoadWaveFile(SOUND_KANTURU_1ST_SWOLF_ATTACK2, L"Data\\Sound\\w37\\swolf_attack-02.wav", 1);
        LoadWaveFile(SOUND_KANTURU_1ST_SWOLF_DIE, L"Data\\Sound\\w37\\swolf_death.wav", 1);
        LoadWaveFile(SOUND_KANTURU_1ST_IR_MOVE1, L"Data\\Sound\\w37\\ir_idle-01.wav", 1);
        LoadWaveFile(SOUND_KANTURU_1ST_IR_MOVE2, L"Data\\Sound\\w37\\ir_idle-02.wav", 1);
        LoadWaveFile(SOUND_KANTURU_1ST_IR_ATTACK1, L"Data\\Sound\\w37\\ir_attack-01.wav", 1);
        LoadWaveFile(SOUND_KANTURU_1ST_IR_ATTACK2, L"Data\\Sound\\w37\\ir_attack-02.wav", 1);
        LoadWaveFile(SOUND_KANTURU_1ST_IR_DIE, L"Data\\Sound\\w37\\ir_death.wav", 1);
        break;
    case WD_38KANTURU_2ND:
    {
        g_TrapCanon.Open_TrapCanon();

        gLoadData.AccessModel(MODEL_STORM2, L"Data\\SKill\\", L"boswind");
        gLoadData.OpenTexture(MODEL_STORM2, L"SKill\\");
        gLoadData.AccessModel(MODEL_STORM3, L"Data\\Skill\\", L"mayatonedo");
        gLoadData.OpenTexture(MODEL_STORM3, L"Skill\\");

        LoadBitmap(L"Object39\\k_effect_01.JPG", BITMAP_KANTURU_2ND_EFFECT1, GL_LINEAR, GL_CLAMP_TO_EDGE);
        LoadBitmap(L"Npc\\khs_kan2gate001.jpg", BITMAP_KANTURU_2ND_NPC1, GL_LINEAR, GL_CLAMP_TO_EDGE);
        LoadBitmap(L"Npc\\khs_kan2gate003.jpg", BITMAP_KANTURU_2ND_NPC2, GL_LINEAR, GL_CLAMP_TO_EDGE);
        LoadBitmap(L"Npc\\khs_kan2gate004.jpg", BITMAP_KANTURU_2ND_NPC3, GL_LINEAR, GL_CLAMP_TO_EDGE);

        LoadWaveFile(SOUND_KANTURU_2ND_MAPSOUND_GEAR, L"Data\\Sound\\w38\\kan_relic_gear.wav", 1);
        LoadWaveFile(SOUND_KANTURU_2ND_MAPSOUND_INCUBATOR, L"Data\\Sound\\w38\\kan_relic_incubator.wav", 1);
        LoadWaveFile(SOUND_KANTURU_2ND_MAPSOUND_HOLE, L"Data\\Sound\\w38\\kan_relic_hole.wav", 1);
        LoadWaveFile(SOUND_KANTURU_2ND_MAPSOUND_GLOBAL, L"Data\\Sound\\w38\\kan_relic_global.wav", 1);
        LoadWaveFile(SOUND_KANTURU_2ND_PERSO_MOVE1, L"Data\\Sound\\w38\\perso_idle-01.wav", 1);
        LoadWaveFile(SOUND_KANTURU_2ND_PERSO_MOVE2, L"Data\\Sound\\w38\\perso_idle-02.wav", 1);
        LoadWaveFile(SOUND_KANTURU_2ND_PERSO_ATTACK1, L"Data\\Sound\\w38\\perso_attack-01.wav", 1);
        LoadWaveFile(SOUND_KANTURU_2ND_PERSO_ATTACK2, L"Data\\Sound\\w38\\perso_attack-02.wav", 1);
        LoadWaveFile(SOUND_KANTURU_2ND_PERSO_DIE, L"Data\\Sound\\w38\\perso_death.wav", 1);
        LoadWaveFile(SOUND_KANTURU_2ND_TWIN_MOVE1, L"Data\\Sound\\w38\\twin_idle-01.wav", 1);
        LoadWaveFile(SOUND_KANTURU_2ND_TWIN_MOVE2, L"Data\\Sound\\w38\\twin_idle-02.wav", 1);
        LoadWaveFile(SOUND_KANTURU_2ND_TWIN_ATTACK1, L"Data\\Sound\\w38\\twin_attack-01.wav", 1);
        LoadWaveFile(SOUND_KANTURU_2ND_TWIN_ATTACK2, L"Data\\Sound\\w38\\twin_attack-02.wav", 1);
        LoadWaveFile(SOUND_KANTURU_2ND_TWIN_DIE, L"Data\\Sound\\w38\\twin_death.wav", 1);
        LoadWaveFile(SOUND_KANTURU_2ND_DRED_MOVE1, L"Data\\Sound\\w38\\dred_idle-01.wav", 1);
        LoadWaveFile(SOUND_KANTURU_2ND_DRED_MOVE2, L"Data\\Sound\\w38\\dred_idle-02.wav", 1);
        LoadWaveFile(SOUND_KANTURU_2ND_DRED_ATTACK1, L"Data\\Sound\\w38\\dred_attack-01.wav", 1);
        LoadWaveFile(SOUND_KANTURU_2ND_DRED_ATTACK2, L"Data\\Sound\\w38\\dred_attack-02.wav", 1);
        LoadWaveFile(SOUND_KANTURU_2ND_DRED_DIE, L"Data\\Sound\\w38\\dred_death.wav", 1);
    }
    break;
    case WD_39KANTURU_3RD:
    {
        LoadBitmap(L"Monster\\nightmare_R.jpg", BITMAP_NIGHTMARE_EFFECT1, GL_LINEAR, GL_CLAMP_TO_EDGE);
        LoadBitmap(L"Monster\\nightmaresward_R.jpg", BITMAP_NIGHTMARE_EFFECT2, GL_LINEAR, GL_CLAMP_TO_EDGE);
        LoadBitmap(L"Monster\\nightmare_cloth.tga", BITMAP_NIGHTMARE_ROBE);
        LoadBitmap(L"Object40\\maya01_R.jpg", BITMAP_MAYA_BODY, GL_LINEAR, GL_CLAMP_TO_EDGE);
        LoadBitmap(L"Object40\\Mtowereffe.JPG", BITMAP_KANTURU3RD_OBJECT, GL_LINEAR, GL_CLAMP_TO_EDGE);
        LoadBitmap(L"Effect\\bluering0001_R.jpg", BITMAP_ENERGY_RING, GL_LINEAR, GL_CLAMP_TO_EDGE);
        LoadBitmap(L"Effect\\bluewave0001_R.jpg", BITMAP_ENERGY_FIELD, GL_LINEAR, GL_CLAMP_TO_EDGE);

        gLoadData.AccessModel(MODEL_STORM2, L"Data\\SKill\\", L"boswind");
        gLoadData.OpenTexture(MODEL_STORM2, L"SKill\\");
        gLoadData.AccessModel(MODEL_STORM3, L"Data\\Skill\\", L"mayatonedo");
        gLoadData.OpenTexture(MODEL_STORM3, L"Skill\\");
        gLoadData.AccessModel(MODEL_MAYASTAR, L"Data\\Skill\\", L"arrowsre05");
        gLoadData.OpenTexture(MODEL_MAYASTAR, L"Skill\\");
        gLoadData.AccessModel(MODEL_MAYASTONE1, L"Data\\Skill\\", L"mayastone01");
        gLoadData.OpenTexture(MODEL_MAYASTONE1, L"Skill\\");
        gLoadData.AccessModel(MODEL_MAYASTONE2, L"Data\\Skill\\", L"mayastone02");
        gLoadData.OpenTexture(MODEL_MAYASTONE2, L"Skill\\");
        gLoadData.AccessModel(MODEL_MAYASTONE3, L"Data\\Skill\\", L"mayastone03");
        gLoadData.OpenTexture(MODEL_MAYASTONE3, L"Skill\\");
        gLoadData.AccessModel(MODEL_MAYASTONE4, L"Data\\Skill\\", L"mayastone04");
        gLoadData.OpenTexture(MODEL_MAYASTONE4, L"Skill\\");
        gLoadData.AccessModel(MODEL_MAYASTONE5, L"Data\\Skill\\", L"mayastone05");
        gLoadData.OpenTexture(MODEL_MAYASTONE5, L"Skill\\");
        gLoadData.AccessModel(MODEL_MAYASTONEFIRE, L"Data\\Skill\\", L"mayastonebluefire");
        gLoadData.OpenTexture(MODEL_MAYASTONEFIRE, L"Skill\\");
        gLoadData.AccessModel(MODEL_MAYAHANDSKILL, L"Data\\Skill\\", L"hendlight02");
        gLoadData.OpenTexture(MODEL_MAYAHANDSKILL, L"Skill\\");

        LoadWaveFile(SOUND_KANTURU_3RD_MAYA_INTRO, L"Data\\Sound\\w39\\maya_intro.wav", 1);
        LoadWaveFile(SOUND_KANTURU_3RD_MAYA_END, L"Data\\Sound\\w39\\maya_death.wav", 1);
        LoadWaveFile(SOUND_KANTURU_3RD_MAYA_STORM, L"Data\\Sound\\w39\\maya_storm.wav", 1);
        LoadWaveFile(SOUND_KANTURU_3RD_MAYAHAND_ATTACK1, L"Data\\Sound\\w39\\maya_hand_attack-01.wav", 1);
        LoadWaveFile(SOUND_KANTURU_3RD_MAYAHAND_ATTACK2, L"Data\\Sound\\w39\\maya_hand_attack-02.wav", 1);
        LoadWaveFile(SOUND_KANTURU_3RD_NIGHTMARE_INTRO, L"Data\\Sound\\w39\\nightmare_intro.wav", 1);
        LoadWaveFile(SOUND_KANTURU_3RD_NIGHTMARE_ATT1, L"Data\\Sound\\w39\\nightmare_attack-01.wav", 1);
        LoadWaveFile(SOUND_KANTURU_3RD_NIGHTMARE_ATT2, L"Data\\Sound\\w39\\nightmare_skill-01", 1);
        LoadWaveFile(SOUND_KANTURU_3RD_NIGHTMARE_ATT3, L"Data\\Sound\\w39\\nightmare_skill-02", 1);
        LoadWaveFile(SOUND_KANTURU_3RD_NIGHTMARE_ATT4, L"Data\\Sound\\w39\\nightmare_skill-03", 1);
        LoadWaveFile(SOUND_KANTURU_3RD_NIGHTMARE_DIE, L"Data\\Sound\\w39\\nightmare_death.wav", 1);
        LoadWaveFile(SOUND_KANTURU_3RD_NIGHTMARE_IDLE1, L"Data\\Sound\\w39\\nightmare_idle-01.wav", 1);
        LoadWaveFile(SOUND_KANTURU_3RD_NIGHTMARE_IDLE2, L"Data\\Sound\\w39\\nightmare_idle-02.wav", 1);
        LoadWaveFile(SOUND_KANTURU_3RD_NIGHTMARE_TELE, L"Data\\Sound\\w39\\nightmare_tele.wav", 1);
        LoadWaveFile(SOUND_KANTURU_3RD_MAP_SOUND01, L"Data\\Sound\\w39\\kan_boss_crystal.wav", 1);
        LoadWaveFile(SOUND_KANTURU_3RD_MAP_SOUND02, L"Data\\Sound\\w39\\kan_boss_disfield.wav", 1);
        LoadWaveFile(SOUND_KANTURU_3RD_MAP_SOUND03, L"Data\\Sound\\w39\\kan_boss_field.wav", 1);
        LoadWaveFile(SOUND_KANTURU_3RD_MAP_SOUND04, L"Data\\Sound\\w39\\kan_boss_gear.wav", 1);
        LoadWaveFile(SOUND_KANTURU_3RD_MAP_SOUND05, L"Data\\Sound\\w39\\kan_boss_incubator.wav", 1);
        LoadWaveFile(SOUND_KANTURU_3RD_AMBIENT, L"Data\\Sound\\w39\\kan_boss_global.wav", 1);
    }
    break;
    case WD_45CURSEDTEMPLE_LV1:
    case WD_45CURSEDTEMPLE_LV2:
    case WD_45CURSEDTEMPLE_LV3:
    case WD_45CURSEDTEMPLE_LV4:
    case WD_45CURSEDTEMPLE_LV5:
    case WD_45CURSEDTEMPLE_LV6:
    {
        LoadBitmap(L"Effect\\clouds.jpg", BITMAP_CLOUD, GL_LINEAR, GL_CLAMP_TO_EDGE);
        LoadBitmap(L"Effect\\clud64.jpg", BITMAP_CLUD64, GL_LINEAR, GL_CLAMP_TO_EDGE);
        LoadBitmap(L"Effect\\ghosteffect01.jpg", BITMAP_GHOST_CLOUD1, GL_LINEAR, GL_CLAMP_TO_EDGE);
        LoadBitmap(L"Effect\\ghosteffect02.jpg", BITMAP_GHOST_CLOUD2, GL_LINEAR, GL_CLAMP_TO_EDGE);
        LoadBitmap(L"Effect\\torchfire.jpg", BITMAP_TORCH_FIRE, GL_LINEAR, GL_CLAMP_TO_EDGE);
        LoadBitmap(L"Effect\\clouds2.jpg", BITMAP_EVENT_CLOUD, GL_LINEAR, GL_CLAMP_TO_EDGE);

        //EFFECT
        gLoadData.AccessModel(MODEL_FALL_STONE_EFFECT, L"Data\\Object47\\", L"Stoneeffec");
        gLoadData.OpenTexture(MODEL_FALL_STONE_EFFECT, L"Object47\\");
        //game system sound
        LoadWaveFile(SOUND_CURSEDTEMPLE_GAMESYSTEM1, L"Data\\Sound\\w47\\cursedtemple_start01.wav", 1);
        LoadWaveFile(SOUND_CURSEDTEMPLE_GAMESYSTEM2, L"Data\\Sound\\w47\\cursedtemple_statue01.wav", 1);
        LoadWaveFile(SOUND_CURSEDTEMPLE_GAMESYSTEM3, L"Data\\Sound\\w47\\cursedtemple_holy01.wav", 1);
        LoadWaveFile(SOUND_CURSEDTEMPLE_GAMESYSTEM4, L"Data\\Sound\\w47\\cursedtemple_score01.wav", 1);
        LoadWaveFile(SOUND_CURSEDTEMPLE_GAMESYSTEM5, L"Data\\Sound\\w47\\cursedtemple_end01.wav", 1);
        //moster 1 - 2 effect sound
        LoadWaveFile(SOUND_CURSEDTEMPLE_MONSTER1_IDLE, L"Data\\Sound\\w47\\cursedtemple_idle01.wav", 1);
        LoadWaveFile(SOUND_CURSEDTEMPLE_MONSTER_MOVE, L"Data\\Sound\\w47\\cursedtemple_move01.wav", 1);
        LoadWaveFile(SOUND_CURSEDTEMPLE_MONSTER1_DAMAGE, L"Data\\Sound\\w47\\cursedtemple_damage01.wav", 1);
        LoadWaveFile(SOUND_CURSEDTEMPLE_MONSTER1_DEATH, L"Data\\Sound\\w47\\cursedtemple_death01.wav", 1);
        //moster 3 effect sound
        LoadWaveFile(SOUND_CURSEDTEMPLE_MONSTER2_IDLE, L"Data\\Sound\\w47\\cursedtemple_idle02.wav", 1);
        LoadWaveFile(SOUND_CURSEDTEMPLE_MONSTER2_ATTACK, L"Data\\Sound\\w47\\cursedtemple_Attack01.wav", 1);
        LoadWaveFile(SOUND_CURSEDTEMPLE_MONSTER2_DAMAGE, L"Data\\Sound\\w47\\cursedtemple_damage02.wav", 1);
        LoadWaveFile(SOUND_CURSEDTEMPLE_MONSTER2_DEATH, L"Data\\Sound\\w47\\cursedtemple_death02.wav", 1);
    }
    break;
    case WD_41CHANGEUP3RD_1ST:
        LoadBitmap(L"Effect\\clouds.jpg", BITMAP_CLOUD, GL_LINEAR, GL_CLAMP_TO_EDGE);
        LoadBitmap(L"Effect\\firered.jpg", BITMAP_FIRE_RED, GL_LINEAR, GL_CLAMP_TO_EDGE);
        LoadBitmap(L"Effect\\FireSnuff.jpg", BITMAP_FIRE_SNUFF, GL_LINEAR, GL_CLAMP_TO_EDGE);      //  불씨.

        LoadWaveFile(SOUND_3RD_CHANGE_UP_BG_CAGE1, L"Data\\Sound\\w42\\cage01.wav", 1);
        LoadWaveFile(SOUND_3RD_CHANGE_UP_BG_CAGE2, L"Data\\Sound\\w42\\cage02.wav", 1);
        LoadWaveFile(SOUND_3RD_CHANGE_UP_BG_VOLCANO, L"Data\\Sound\\w42\\volcano.wav", 1);
        LoadWaveFile(SOUND_3RD_CHANGE_UP_BG_FIREPILLAR, L"Data\\Sound\\w42\\firepillar.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_BALRAM_MOVE1, L"Data\\Sound\\w35\\balram_idle1.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_BALRAM_MOVE2, L"Data\\Sound\\w35\\balram_idle2.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_BALRAM_ATTACK1, L"Data\\Sound\\w35\\balram_attack1.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_BALRAM_ATTACK2, L"Data\\Sound\\w35\\balram_attack2.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_BALRAM_DIE, L"Data\\Sound\\w35\\balram_death.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_DEATHSPIRIT_MOVE1, L"Data\\Sound\\w35\\dths_idle1.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_DEATHSPIRIT_MOVE2, L"Data\\Sound\\w35\\dths_idle2.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_DEATHSPIRIT_ATTACK1, L"Data\\Sound\\w35\\dths_at1.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_DEATHSPIRIT_ATTACK2, L"Data\\Sound\\w35\\dths_at2.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_DEATHSPIRIT_DIE, L"Data\\Sound\\w35\\dths_deat.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_SORAM_MOVE1, L"Data\\Sound\\w35\\soram_idle1.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_SORAM_MOVE2, L"Data\\Sound\\w35\\soram_idle2.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_SORAM_ATTACK1, L"Data\\Sound\\w35\\soram_attack1.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_SORAM_ATTACK2, L"Data\\Sound\\w35\\soram_attack2.wav", 1);
        LoadWaveFile(SOUND_CRY1ST_SORAM_DIE, L"Data\\Sound\\w35\\soram_death.wav", 1);
        break;
    case WD_42CHANGEUP3RD_2ND:
        LoadBitmap(L"Effect\\clouds.jpg", BITMAP_CLOUD, GL_LINEAR, GL_CLAMP_TO_EDGE);
        LoadBitmap(L"Effect\\firered.jpg", BITMAP_FIRE_RED, GL_LINEAR, GL_CLAMP_TO_EDGE);
        LoadBitmap(L"Effect\\FireSnuff.jpg", BITMAP_FIRE_SNUFF, GL_LINEAR, GL_CLAMP_TO_EDGE);

        LoadWaveFile(SOUND_3RD_CHANGE_UP_BG_CAGE1, L"Data\\Sound\\w42\\cage01.wav", 1);
        LoadWaveFile(SOUND_3RD_CHANGE_UP_BG_CAGE2, L"Data\\Sound\\w42\\cage02.wav", 1);
        LoadWaveFile(SOUND_3RD_CHANGE_UP_BG_VOLCANO, L"Data\\Sound\\w42\\volcano.wav", 1);
        LoadWaveFile(SOUND_3RD_CHANGE_UP_BG_FIREPILLAR, L"Data\\Sound\\w42\\firepillar.wav", 1);
        break;
    case WD_51HOME_6TH_CHAR:
        LoadBitmap(L"Effect\\clouds.jpg", BITMAP_CLOUD, GL_LINEAR, GL_CLAMP_TO_EDGE);
        LoadBitmap(L"Effect\\Map_Smoke1.jpg", BITMAP_CHROME + 2, GL_LINEAR, GL_REPEAT);
        gLoadData.AccessModel(MODEL_EAGLE, L"Data\\Object52\\", L"sos3bi01");
        gLoadData.OpenTexture(MODEL_EAGLE, L"Object52\\");
        if (gMapManager.WorldActive == WD_51HOME_6TH_CHAR)
        {
            gLoadData.AccessModel(MODEL_MAP_TORNADO, L"Data\\Object52\\", L"typhoonall");
            gLoadData.OpenTexture(MODEL_MAP_TORNADO, L"Object52\\");

            gLoadData.AccessModel(MODEL_TOTEMGOLEM_PART1, L"Data\\Monster\\", L"totemhead");
            gLoadData.OpenTexture(MODEL_TOTEMGOLEM_PART1, L"Monster\\");
            gLoadData.AccessModel(MODEL_TOTEMGOLEM_PART2, L"Data\\Monster\\", L"totembody");
            gLoadData.OpenTexture(MODEL_TOTEMGOLEM_PART2, L"Monster\\");
            gLoadData.AccessModel(MODEL_TOTEMGOLEM_PART3, L"Data\\Monster\\", L"totemleft");
            gLoadData.OpenTexture(MODEL_TOTEMGOLEM_PART3, L"Monster\\");
            gLoadData.AccessModel(MODEL_TOTEMGOLEM_PART4, L"Data\\Monster\\", L"totemright");
            gLoadData.OpenTexture(MODEL_TOTEMGOLEM_PART4, L"Monster\\");
            gLoadData.AccessModel(MODEL_TOTEMGOLEM_PART5, L"Data\\Monster\\", L"totemleg");
            gLoadData.OpenTexture(MODEL_TOTEMGOLEM_PART5, L"Monster\\");
            gLoadData.AccessModel(MODEL_TOTEMGOLEM_PART6, L"Data\\Monster\\", L"totemleg2");
            gLoadData.OpenTexture(MODEL_TOTEMGOLEM_PART6, L"Monster\\");

            LoadWaveFile(SOUND_ELBELAND_VILLAGEPROTECTION01, L"Data\\Sound\\w52\\SE_Obj_villageprotection01.wav", 1);
            LoadWaveFile(SOUND_ELBELAND_WATERFALLSMALL01, L"Data\\Sound\\w52\\SE_Obj_waterfallsmall01.wav", 1);
            LoadWaveFile(SOUND_ELBELAND_WATERWAY01, L"Data\\Sound\\w52\\SE_Obj_waterway01.wav", 1);
            LoadWaveFile(SOUND_ELBELAND_ENTERDEVIAS01, L"Data\\Sound\\w52\\SE_Obj_enterdevias01.wav", 1);
            LoadWaveFile(SOUND_ELBELAND_WATERSMALL01, L"Data\\Sound\\w52\\SE_Obj_watersmall01.wav", 1);
            LoadWaveFile(SOUND_ELBELAND_RAVINE01, L"Data\\Sound\\w52\\SE_Amb_ravine01.wav", 1);
            LoadWaveFile(SOUND_ELBELAND_ENTERATLANCE01, L"Data\\Sound\\w52\\SE_Amb_enteratlance01.wav", 1);
        }
        break;
    case WD_66DOPPLEGANGER2:
    {
        LoadBitmap(L"Effect\\clouds.jpg", BITMAP_CLOUD, GL_LINEAR, GL_CLAMP_TO_EDGE);
        LoadBitmap(L"Effect\\FireSnuff.jpg", BITMAP_FIRE_SNUFF, GL_LINEAR, GL_CLAMP_TO_EDGE);
        LoadBitmap(L"Effect\\WATERFALL2.jpg", BITMAP_CHROME3, GL_LINEAR, GL_CLAMP_TO_EDGE);
        LoadBitmap(L"Effect\\clud64.jpg", BITMAP_CLUD64, GL_LINEAR, GL_CLAMP_TO_EDGE);
    }
    break;
    case WD_63PK_FIELD:
    {
        gLoadData.AccessModel(MODEL_PKFIELD_ASSASSIN_EFFECT_GREEN_HEAD, L"Data\\Monster\\", L"pk_manhead_green");
        gLoadData.OpenTexture(MODEL_PKFIELD_ASSASSIN_EFFECT_GREEN_HEAD, L"Monster\\");

        gLoadData.AccessModel(MODEL_PKFIELD_ASSASSIN_EFFECT_RED_HEAD, L"Data\\Monster\\", L"pk_manhead_red");
        gLoadData.OpenTexture(MODEL_PKFIELD_ASSASSIN_EFFECT_RED_HEAD, L"Monster\\");

        gLoadData.AccessModel(MODEL_PKFIELD_ASSASSIN_EFFECT_GREEN_BODY, L"Data\\Monster\\", L"assassin_dieg");
        gLoadData.OpenTexture(MODEL_PKFIELD_ASSASSIN_EFFECT_GREEN_BODY, L"Monster\\");

        gLoadData.AccessModel(MODEL_PKFIELD_ASSASSIN_EFFECT_RED_BODY, L"Data\\Monster\\", L"assassin_dier");
        gLoadData.OpenTexture(MODEL_PKFIELD_ASSASSIN_EFFECT_RED_BODY, L"Monster\\");
    }
    break;
    case WD_56MAP_SWAMP_OF_QUIET:
        LoadBitmap(L"Effect\\Map_Smoke1.jpg", BITMAP_CHROME + 2, GL_LINEAR, GL_REPEAT);
        LoadBitmap(L"Effect\\Map_Smoke2.tga", BITMAP_CHROME + 3, GL_LINEAR, GL_REPEAT);
        LoadBitmap(L"Monster\\red_shadows.jpg", BITMAP_SHADOW_PAWN_RED, GL_LINEAR, GL_REPEAT);
        LoadBitmap(L"Monster\\blue_shadows.jpg", BITMAP_SHADOW_KINGHT_BLUE, GL_LINEAR, GL_REPEAT);
        LoadBitmap(L"Monster\\green_shadows.jpg", BITMAP_SHADOW_ROOK_GREEN, GL_LINEAR, GL_REPEAT);

        gLoadData.AccessModel(MODEL_SHADOW_PAWN_ANKLE_LEFT, L"Data\\Monster\\", L"shadow_pawn_7_ankle_left");
        gLoadData.OpenTexture(MODEL_SHADOW_PAWN_ANKLE_LEFT, L"Monster\\");
        gLoadData.AccessModel(MODEL_SHADOW_PAWN_ANKLE_RIGHT, L"Data\\Monster\\", L"shadow_pawn_7_ankle_right");
        gLoadData.OpenTexture(MODEL_SHADOW_PAWN_ANKLE_RIGHT, L"Monster\\");
        gLoadData.AccessModel(MODEL_SHADOW_PAWN_BELT, L"Data\\Monster\\", L"shadow_pawn_7_belt");
        gLoadData.OpenTexture(MODEL_SHADOW_PAWN_BELT, L"Monster\\");
        gLoadData.AccessModel(MODEL_SHADOW_PAWN_CHEST, L"Data\\Monster\\", L"shadow_pawn_7_chest");
        gLoadData.OpenTexture(MODEL_SHADOW_PAWN_CHEST, L"Monster\\");
        gLoadData.AccessModel(MODEL_SHADOW_PAWN_HELMET, L"Data\\Monster\\", L"shadow_pawn_7_helmet");
        gLoadData.OpenTexture(MODEL_SHADOW_PAWN_HELMET, L"Monster\\");
        gLoadData.AccessModel(MODEL_SHADOW_PAWN_KNEE_LEFT, L"Data\\Monster\\", L"shadow_pawn_7_knee_left");
        gLoadData.OpenTexture(MODEL_SHADOW_PAWN_KNEE_LEFT, L"Monster\\");
        gLoadData.AccessModel(MODEL_SHADOW_PAWN_KNEE_RIGHT, L"Data\\Monster\\", L"shadow_pawn_7_knee_right");
        gLoadData.OpenTexture(MODEL_SHADOW_PAWN_KNEE_RIGHT, L"Monster\\");
        gLoadData.AccessModel(MODEL_SHADOW_PAWN_WRIST_LEFT, L"Data\\Monster\\", L"shadow_pawn_7_wrist_left");
        gLoadData.OpenTexture(MODEL_SHADOW_PAWN_WRIST_LEFT, L"Monster\\");
        gLoadData.AccessModel(MODEL_SHADOW_PAWN_WRIST_RIGHT, L"Data\\Monster\\", L"shadow_pawn_7_wrist_right");
        gLoadData.OpenTexture(MODEL_SHADOW_PAWN_WRIST_RIGHT, L"Monster\\");
        gLoadData.AccessModel(MODEL_SHADOW_KNIGHT_ANKLE_LEFT, L"Data\\Monster\\", L"shadow_knight_7_ankle_left");
        gLoadData.OpenTexture(MODEL_SHADOW_KNIGHT_ANKLE_LEFT, L"Monster\\");
        gLoadData.AccessModel(MODEL_SHADOW_KNIGHT_ANKLE_RIGHT, L"Data\\Monster\\", L"shadow_knight_7_ankle_right");
        gLoadData.OpenTexture(MODEL_SHADOW_KNIGHT_ANKLE_RIGHT, L"Monster\\");
        gLoadData.AccessModel(MODEL_SHADOW_KNIGHT_BELT, L"Data\\Monster\\", L"shadow_knight_7_belt");
        gLoadData.OpenTexture(MODEL_SHADOW_KNIGHT_BELT, L"Monster\\");
        gLoadData.AccessModel(MODEL_SHADOW_KNIGHT_CHEST, L"Data\\Monster\\", L"shadow_knight_7_chest");
        gLoadData.OpenTexture(MODEL_SHADOW_KNIGHT_CHEST, L"Monster\\");
        gLoadData.AccessModel(MODEL_SHADOW_KNIGHT_HELMET, L"Data\\Monster\\", L"shadow_knight_7_helmet");
        gLoadData.OpenTexture(MODEL_SHADOW_KNIGHT_HELMET, L"Monster\\");
        gLoadData.AccessModel(MODEL_SHADOW_KNIGHT_KNEE_LEFT, L"Data\\Monster\\", L"shadow_knight_7_knee_left");
        gLoadData.OpenTexture(MODEL_SHADOW_KNIGHT_KNEE_LEFT, L"Monster\\");
        gLoadData.AccessModel(MODEL_SHADOW_KNIGHT_KNEE_RIGHT, L"Data\\Monster\\", L"shadow_knight_7_knee_right");
        gLoadData.OpenTexture(MODEL_SHADOW_KNIGHT_KNEE_RIGHT, L"Monster\\");
        gLoadData.AccessModel(MODEL_SHADOW_KNIGHT_WRIST_LEFT, L"Data\\Monster\\", L"shadow_knight_7_wrist_left");
        gLoadData.OpenTexture(MODEL_SHADOW_KNIGHT_WRIST_LEFT, L"Monster\\");
        gLoadData.AccessModel(MODEL_SHADOW_KNIGHT_WRIST_RIGHT, L"Data\\Monster\\", L"shadow_knight_7_wrist_right");
        gLoadData.OpenTexture(MODEL_SHADOW_KNIGHT_WRIST_RIGHT, L"Monster\\");
        gLoadData.AccessModel(MODEL_SHADOW_ROOK_ANKLE_LEFT, L"Data\\Monster\\", L"shadow_rock_7_ankle_left");
        gLoadData.OpenTexture(MODEL_SHADOW_ROOK_ANKLE_LEFT, L"Monster\\");
        gLoadData.AccessModel(MODEL_SHADOW_ROOK_ANKLE_RIGHT, L"Data\\Monster\\", L"shadow_rock_7_ankle_right");
        gLoadData.OpenTexture(MODEL_SHADOW_ROOK_ANKLE_RIGHT, L"Monster\\");
        gLoadData.AccessModel(MODEL_SHADOW_ROOK_BELT, L"Data\\Monster\\", L"shadow_rock_7_belt");
        gLoadData.OpenTexture(MODEL_SHADOW_ROOK_BELT, L"Monster\\");
        gLoadData.AccessModel(MODEL_SHADOW_ROOK_CHEST, L"Data\\Monster\\", L"shadow_rock_7_chest");
        gLoadData.OpenTexture(MODEL_SHADOW_ROOK_CHEST, L"Monster\\");
        gLoadData.AccessModel(MODEL_SHADOW_ROOK_HELMET, L"Data\\Monster\\", L"shadow_rock_7_helmet");
        gLoadData.OpenTexture(MODEL_SHADOW_ROOK_HELMET, L"Monster\\");
        gLoadData.AccessModel(MODEL_SHADOW_ROOK_KNEE_LEFT, L"Data\\Monster\\", L"shadow_rock_7_knee_left");
        gLoadData.OpenTexture(MODEL_SHADOW_ROOK_KNEE_LEFT, L"Monster\\");
        gLoadData.AccessModel(MODEL_SHADOW_ROOK_KNEE_RIGHT, L"Data\\Monster\\", L"shadow_rock_7_knee_right");
        gLoadData.OpenTexture(MODEL_SHADOW_ROOK_KNEE_RIGHT, L"Monster\\");
        gLoadData.AccessModel(MODEL_SHADOW_ROOK_WRIST_LEFT, L"Data\\Monster\\", L"shadow_rock_7_wrist_left");
        gLoadData.OpenTexture(MODEL_SHADOW_ROOK_WRIST_LEFT, L"Monster\\");
        gLoadData.AccessModel(MODEL_SHADOW_ROOK_WRIST_RIGHT, L"Data\\Monster\\", L"shadow_rock_7_wrist_right");
        gLoadData.OpenTexture(MODEL_SHADOW_ROOK_WRIST_RIGHT, L"Monster\\");
        gLoadData.AccessModel(MODEL_EX01_SHADOW_MASTER_ANKLE_LEFT, L"Data\\Monster\\", L"ex01shadow_rock_7_ankle_left");
        gLoadData.OpenTexture(MODEL_EX01_SHADOW_MASTER_ANKLE_LEFT, L"Monster\\");
        gLoadData.AccessModel(MODEL_EX01_SHADOW_MASTER_ANKLE_RIGHT, L"Data\\Monster\\", L"ex01shadow_rock_7_ankle_right");
        gLoadData.OpenTexture(MODEL_EX01_SHADOW_MASTER_ANKLE_RIGHT, L"Monster\\");
        gLoadData.AccessModel(MODEL_EX01_SHADOW_MASTER_BELT, L"Data\\Monster\\", L"ex01shadow_rock_7_belt");
        gLoadData.OpenTexture(MODEL_EX01_SHADOW_MASTER_BELT, L"Monster\\");
        gLoadData.AccessModel(MODEL_EX01_SHADOW_MASTER_CHEST, L"Data\\Monster\\", L"ex01shadow_rock_7_chest");
        gLoadData.OpenTexture(MODEL_EX01_SHADOW_MASTER_CHEST, L"Monster\\");
        gLoadData.AccessModel(MODEL_EX01_SHADOW_MASTER_HELMET, L"Data\\Monster\\", L"ex01shadow_rock_7_helmet");
        gLoadData.OpenTexture(MODEL_EX01_SHADOW_MASTER_HELMET, L"Monster\\");
        gLoadData.AccessModel(MODEL_EX01_SHADOW_MASTER_KNEE_LEFT, L"Data\\Monster\\", L"ex01shadow_rock_7_knee_left");
        gLoadData.OpenTexture(MODEL_EX01_SHADOW_MASTER_KNEE_LEFT, L"Monster\\");
        gLoadData.AccessModel(MODEL_EX01_SHADOW_MASTER_KNEE_RIGHT, L"Data\\Monster\\", L"ex01shadow_rock_7_knee_right");
        gLoadData.OpenTexture(MODEL_EX01_SHADOW_MASTER_KNEE_RIGHT, L"Monster\\");
        gLoadData.AccessModel(MODEL_EX01_SHADOW_MASTER_WRIST_LEFT, L"Data\\Monster\\", L"ex01shadow_rock_7_wrist_left");
        gLoadData.OpenTexture(MODEL_EX01_SHADOW_MASTER_WRIST_LEFT, L"Monster\\");
        gLoadData.AccessModel(MODEL_EX01_SHADOW_MASTER_WRIST_RIGHT, L"Data\\Monster\\", L"ex01shadow_rock_7_wrist_right");
        gLoadData.OpenTexture(MODEL_EX01_SHADOW_MASTER_WRIST_RIGHT, L"Monster\\");
        break;
    case WD_65DOPPLEGANGER1:
        LoadBitmap(L"Effect\\clouds.jpg", BITMAP_CLOUD, GL_LINEAR, GL_CLAMP_TO_EDGE);
        LoadBitmap(L"Effect\\Map_Smoke1.jpg", BITMAP_CHROME + 2, GL_LINEAR, GL_REPEAT);
        LoadBitmap(L"Object9\\sand02.jpg", BITMAP_CHROME + 3, GL_LINEAR, GL_REPEAT);
        LoadBitmap(L"Effect\\Chrome08.jpg", BITMAP_CHROME8, GL_LINEAR, GL_CLAMP_TO_EDGE);
        break;
    case WD_57ICECITY:
    case WD_58ICECITY_BOSS:
        LoadBitmap(L"Effect\\Map_Smoke1.jpg", BITMAP_CHROME + 2, GL_LINEAR, GL_REPEAT);
        LoadBitmap(L"Object9\\sand02.jpg", BITMAP_CHROME + 3, GL_LINEAR, GL_REPEAT);
        LoadBitmap(L"Effect\\Chrome08.jpg", BITMAP_CHROME8, GL_LINEAR, GL_CLAMP_TO_EDGE);

        gLoadData.AccessModel(MODEL_FALL_STONE_EFFECT, L"Data\\Object47\\", L"Stoneeffec");
        gLoadData.OpenTexture(MODEL_FALL_STONE_EFFECT, L"Object47\\");
        gLoadData.AccessModel(MODEL_WARP, L"Data\\Npc\\", L"warp01");
        gLoadData.AccessModel(MODEL_WARP2, L"Data\\Npc\\", L"warp02");
        gLoadData.AccessModel(MODEL_WARP3, L"Data\\Npc\\", L"warp03");
        gLoadData.OpenTexture(MODEL_WARP, L"Npc\\");
        gLoadData.OpenTexture(MODEL_WARP2, L"Npc\\");
        gLoadData.OpenTexture(MODEL_WARP3, L"Npc\\");
        gLoadData.AccessModel(MODEL_WARP4, L"Data\\Npc\\", L"warp01");
        gLoadData.AccessModel(MODEL_WARP5, L"Data\\Npc\\", L"warp02");
        gLoadData.AccessModel(MODEL_WARP6, L"Data\\Npc\\", L"warp03");
        gLoadData.OpenTexture(MODEL_WARP4, L"Npc\\");
        gLoadData.OpenTexture(MODEL_WARP5, L"Npc\\");
        gLoadData.OpenTexture(MODEL_WARP6, L"Npc\\");
        gLoadData.AccessModel(MODEL_SUMMON, L"Data\\SKill\\", L"nightmaresum");
        gLoadData.OpenTexture(MODEL_SUMMON, L"SKill\\");
        gLoadData.AccessModel(MODEL_STORM2, L"Data\\SKill\\", L"boswind");
        gLoadData.OpenTexture(MODEL_STORM2, L"SKill\\");

        LoadWaveFile(SOUND_KANTURU_3RD_MAYAHAND_ATTACK2, L"Data\\Sound\\w39\\maya_hand_attack-02.wav", 1);

        vec3_t vPos, vAngle;
        if (gMapManager.WorldActive == WD_57ICECITY)
        {
            Vector(0.f, 0.f, 35.f, vAngle);
            Vector(0.f, 0.f, 0.f, vPos);
            vPos[0] = 162 * TERRAIN_SCALE;
            vPos[1] = 83 * TERRAIN_SCALE;
            CreateObject(MODEL_WARP, vPos, vAngle);

            Vector(0.f, 0.f, 80.f, vAngle);
            Vector(0.f, 0.f, 0.f, vPos);
            vPos[0] = 171 * TERRAIN_SCALE;
            vPos[1] = 24 * TERRAIN_SCALE;
            CreateObject(MODEL_WARP4, vPos, vAngle);
        }
        else if (gMapManager.WorldActive == WD_58ICECITY_BOSS)
        {
            Vector(0.f, 0.f, 85.f, vAngle);
            Vector(0.f, 0.f, 0.f, vPos);
            vPos[0] = 169 * TERRAIN_SCALE;
            vPos[1] = 24 * TERRAIN_SCALE;
            CreateObject(MODEL_WARP4, vPos, vAngle);

            Vector(0.f, 0.f, 85.f, vAngle);
            Vector(0.f, 0.f, 0.f, vPos);
            vPos[0] = 170 * TERRAIN_SCALE;
            vPos[1] = 24 * TERRAIN_SCALE;
            CreateObject(MODEL_WARP4, vPos, vAngle);
        }
        break;

    case WD_69EMPIREGUARDIAN1:
    case WD_70EMPIREGUARDIAN2:
    case WD_71EMPIREGUARDIAN3:
    case WD_72EMPIREGUARDIAN4:
        gLoadData.AccessModel(MODEL_PROJECTILE, L"Data\\Effect\\", L"choarms_06");
        gLoadData.OpenTexture(MODEL_PROJECTILE, L"Effect\\");
        gLoadData.AccessModel(MODEL_DOOR_CRUSH_EFFECT_PIECE01, L"Data\\Effect\\", L"piece01_01");
        gLoadData.AccessModel(MODEL_DOOR_CRUSH_EFFECT_PIECE02, L"Data\\Effect\\", L"piece01_02");
        gLoadData.AccessModel(MODEL_DOOR_CRUSH_EFFECT_PIECE03, L"Data\\Effect\\", L"piece01_03");
        gLoadData.AccessModel(MODEL_DOOR_CRUSH_EFFECT_PIECE04, L"Data\\Effect\\", L"piece01_04");
        gLoadData.AccessModel(MODEL_DOOR_CRUSH_EFFECT_PIECE05, L"Data\\Effect\\", L"piece01_05");
        gLoadData.AccessModel(MODEL_DOOR_CRUSH_EFFECT_PIECE06, L"Data\\Effect\\", L"piece01_06");
        gLoadData.AccessModel(MODEL_DOOR_CRUSH_EFFECT_PIECE07, L"Data\\Effect\\", L"piece01_07");
        gLoadData.AccessModel(MODEL_DOOR_CRUSH_EFFECT_PIECE08, L"Data\\Effect\\", L"piece01_08");
        gLoadData.AccessModel(MODEL_DOOR_CRUSH_EFFECT_PIECE09, L"Data\\Effect\\", L"newdoor_break_01");
        gLoadData.OpenTexture(MODEL_DOOR_CRUSH_EFFECT_PIECE01, L"Effect\\");
        gLoadData.OpenTexture(MODEL_DOOR_CRUSH_EFFECT_PIECE02, L"Effect\\");
        gLoadData.OpenTexture(MODEL_DOOR_CRUSH_EFFECT_PIECE03, L"Effect\\");
        gLoadData.OpenTexture(MODEL_DOOR_CRUSH_EFFECT_PIECE04, L"Effect\\");
        gLoadData.OpenTexture(MODEL_DOOR_CRUSH_EFFECT_PIECE05, L"Effect\\");
        gLoadData.OpenTexture(MODEL_DOOR_CRUSH_EFFECT_PIECE06, L"Effect\\");
        gLoadData.OpenTexture(MODEL_DOOR_CRUSH_EFFECT_PIECE07, L"Effect\\");
        gLoadData.OpenTexture(MODEL_DOOR_CRUSH_EFFECT_PIECE08, L"Effect\\");
        gLoadData.OpenTexture(MODEL_DOOR_CRUSH_EFFECT_PIECE09, L"Effect\\");
        gLoadData.AccessModel(MODEL_STATUE_CRUSH_EFFECT_PIECE01, L"Data\\Effect\\", L"NpcGagoil_Crack01");
        gLoadData.AccessModel(MODEL_STATUE_CRUSH_EFFECT_PIECE02, L"Data\\Effect\\", L"NpcGagoil_Crack02");
        gLoadData.AccessModel(MODEL_STATUE_CRUSH_EFFECT_PIECE03, L"Data\\Effect\\", L"NpcGagoil_Crack03");
        gLoadData.AccessModel(MODEL_STATUE_CRUSH_EFFECT_PIECE04, L"Data\\Effect\\", L"NpcGagoil_Ruin");
        gLoadData.OpenTexture(MODEL_STATUE_CRUSH_EFFECT_PIECE01, L"Effect\\");
        gLoadData.OpenTexture(MODEL_STATUE_CRUSH_EFFECT_PIECE02, L"Effect\\");
        gLoadData.OpenTexture(MODEL_STATUE_CRUSH_EFFECT_PIECE03, L"Effect\\");
        gLoadData.OpenTexture(MODEL_STATUE_CRUSH_EFFECT_PIECE04, L"Effect\\");
        gLoadData.AccessModel(MODEL_DOOR_CRUSH_EFFECT_PIECE10, L"Data\\Effect\\", L"sojghmoon02");
        gLoadData.AccessModel(MODEL_DOOR_CRUSH_EFFECT_PIECE11, L"Data\\Effect\\", L"sojghmj01");
        gLoadData.AccessModel(MODEL_DOOR_CRUSH_EFFECT_PIECE12, L"Data\\Effect\\", L"sojghmj02");
        gLoadData.AccessModel(MODEL_DOOR_CRUSH_EFFECT_PIECE13, L"Data\\Effect\\", L"sojghmj03");
        gLoadData.OpenTexture(MODEL_DOOR_CRUSH_EFFECT_PIECE10, L"Effect\\");
        gLoadData.OpenTexture(MODEL_DOOR_CRUSH_EFFECT_PIECE11, L"Effect\\");
        gLoadData.OpenTexture(MODEL_DOOR_CRUSH_EFFECT_PIECE12, L"Effect\\");
        gLoadData.OpenTexture(MODEL_DOOR_CRUSH_EFFECT_PIECE13, L"Effect\\");

        LoadBitmap(L"Effect\\clouds.jpg", BITMAP_CLOUD, GL_LINEAR, GL_CLAMP_TO_EDGE);
        LoadBitmap(L"Effect\\flare.jpg", BITMAP_FLARE, GL_LINEAR, GL_CLAMP_TO_EDGE);
        LoadBitmap(L"Effect\\Map_Smoke1.jpg", BITMAP_CHROME + 2, GL_LINEAR, GL_REPEAT);

        LoadWaveFile(SOUND_EMPIREGUARDIAN_WEATHER_RAIN, L"Data\\Sound\\w69w70w71w72\\ImperialGuardianFort_out1.wav");
        LoadWaveFile(SOUND_EMPIREGUARDIAN_WEATHER_FOG, L"Data\\Sound\\w69w70w71w72\\ImperialGuardianFort_out2.wav");
        LoadWaveFile(SOUND_EMPIREGUARDIAN_WEATHER_STORM, L"Data\\Sound\\w69w70w71w72\\ImperialGuardianFort_out3.wav");
        LoadWaveFile(SOUND_EMPIREGUARDIAN_INDOOR_SOUND, L"Data\\Sound\\w69w70w71w72\\ImperialGuardianFort_in.wav");
        LoadWaveFile(SOUND_EMPIREGUARDIAN_BOSS_GAION_MONSTER_MOVE, L"Data\\Sound\\w69w70w71w72\\GaionKalein_move.wav");
        LoadWaveFile(SOUND_EMPIREGUARDIAN_BOSS_GAION_MONSTER_RAGE, L"Data\\Sound\\w69w70w71w72\\GaionKalein_rage.wav");
        LoadWaveFile(SOUND_EMPIREGUARDIAN_BOSS_GAION_MONSTER_DEATH, L"Data\\Sound\\w69w70w71w72\\GrandWizard_death.wav");
        LoadWaveFile(SOUND_EMPIREGUARDIAN_JERINT_MONSTER_ATTACK01, L"Data\\Sound\\w69w70w71w72\\Jelint_attack1.wav");
        LoadWaveFile(SOUND_EMPIREGUARDIAN_JERINT_MONSTER_ATTACK03, L"Data\\Sound\\w69w70w71w72\\Jelint_attack3.wav");
        LoadWaveFile(SOUND_EMPIREGUARDIAN_JERINT_MONSTER_MOVE01, L"Data\\Sound\\w69w70w71w72\\Jelint_move01.wav");
        LoadWaveFile(SOUND_EMPIREGUARDIAN_JERINT_MONSTER_MOVE02, L"Data\\Sound\\w69w70w71w72\\Jelint_move02.wav");
        LoadWaveFile(SOUND_EMPIREGUARDIAN_JERINT_MONSTER_RAGE, L"Data\\Sound\\w69w70w71w72\\Jelint_rage.wav");
        LoadWaveFile(SOUND_EMPIREGUARDIAN_JERINT_MONSTER_DEATH, L"Data\\Sound\\w69w70w71w72\\Jelint_death.wav");
        LoadWaveFile(SOUND_EMPIREGUARDIAN_RAYMOND_MONSTER_ATTACK02, L"Data\\Sound\\w69w70w71w72\\Raymond_attack2.wav");
        LoadWaveFile(SOUND_EMPIREGUARDIAN_RAYMOND_MONSTER_RAGE, L"Data\\Sound\\w69w70w71w72\\Raymond_rage.wav");
        LoadWaveFile(SOUND_EMPIREGUARDIAN_ERCANNE_MONSTER_ATTACK03, L"Data\\Sound\\w69w70w71w72\\Ercanne_attack3.wav");
        LoadWaveFile(SOUND_EMPIREGUARDIAN_1CORP_DEASULER_MONSTER_ATTACK02, L"Data\\Sound\\w69w70w71w72\\1Deasuler_attack2.wav");
        LoadWaveFile(SOUND_EMPIREGUARDIAN_1CORP_DEASULER_MONSTER_ATTACK03, L"Data\\Sound\\w69w70w71w72\\1Deasuler_attack3.wav");
        LoadWaveFile(SOUND_EMPIREGUARDIAN_2CORP_VERMONT_MONSTER_ATTACK01, L"Data\\Sound\\w69w70w71w72\\2Vermont_attack1.wav");
        LoadWaveFile(SOUND_EMPIREGUARDIAN_2CORP_VERMONT_MONSTER_ATTACK02, L"Data\\Sound\\w69w70w71w72\\2Vermont_attack2.wav");
        LoadWaveFile(SOUND_EMPIREGUARDIAN_2CORP_VERMONT_MONSTER_DEATH, L"Data\\Sound\\w69w70w71w72\\2Vermont_death.wav");
        LoadWaveFile(SOUND_EMPIREGUARDIAN_3CORP_CATO_ATTACK02, L"Data\\Sound\\w69w70w71w72\\3Cato_attack2.wav");
        LoadWaveFile(SOUND_EMPIREGUARDIAN_3CORP_CATO_MOVE, L"Data\\Sound\\w69w70w71w72\\3Cato_move.wav");
        LoadWaveFile(SOUND_EMPIREGUARDIAN_4CORP_GALLIA_ATTACK02, L"Data\\Sound\\w69w70w71w72\\4Gallia_attack2.wav");
        LoadWaveFile(SOUND_EMPIREGUARDIAN_QUATERMASTER_ATTACK02, L"Data\\Sound\\w69w70w71w72\\QuaterMaster_attack2.wav");
        LoadWaveFile(SOUND_EMPIREGUARDIAN_COMBATMASTER_ATTACK01, L"Data\\Sound\\w69w70w71w72\\CombatMaster_attack1.wav");
        LoadWaveFile(SOUND_EMPIREGUARDIAN_COMBATMASTER_ATTACK02, L"Data\\Sound\\w69w70w71w72\\CombatMaster_attack2.wav");
        LoadWaveFile(SOUND_EMPIREGUARDIAN_COMBATMASTER_ATTACK03, L"Data\\Sound\\w69w70w71w72\\CombatMaster_attack3.wav");
        LoadWaveFile(SOUND_EMPIREGUARDIAN_GRANDWIZARD_DEATH, L"Data\\Sound\\w69w70w71w72\\GrandWizard_death.wav");
        LoadWaveFile(SOUND_EMPIREGUARDIAN_ASSASSINMASTER_DEATH, L"Data\\Sound\\w69w70w71w72\\AssassinMaster_Death.wav");
        LoadWaveFile(SOUND_EMPIREGUARDIAN_CAVALRYLEADER_ATTACK01, L"Data\\Sound\\w69w70w71w72\\CavalryLeader_attack1.wav");
        LoadWaveFile(SOUND_EMPIREGUARDIAN_CAVALRYLEADER_ATTACK02, L"Data\\Sound\\w69w70w71w72\\CavalryLeader_attack2.wav");
        LoadWaveFile(SOUND_EMPIREGUARDIAN_CAVALRYLEADER_MOVE01, L"Data\\Sound\\w69w70w71w72\\CavalryLeader_move01.wav");
        LoadWaveFile(SOUND_EMPIREGUARDIAN_CAVALRYLEADER_MOVE02, L"Data\\Sound\\w69w70w71w72\\CavalryLeader_move02.wav");
        LoadWaveFile(SOUND_EMPIREGUARDIAN_DEFENDER_ATTACK02, L"Data\\Sound\\w69w70w71w72\\GrandWizard_death.wav");
        LoadWaveFile(SOUND_EMPIREGUARDIAN_PRIEST_STOP, L"Data\\Sound\\w69w70w71w72\\Priest_stay.wav");
        break;
    case WD_73NEW_LOGIN_SCENE:
    case WD_74NEW_CHARACTER_SCENE:
    {
        LoadBitmap(L"Logo\\MU-logo.tga", BITMAP_LOG_IN + 16, GL_LINEAR);
        LoadBitmap(L"Logo\\MU-logo_g.jpg", BITMAP_LOG_IN + 17, GL_LINEAR);
    }
    break;
    case WD_55LOGINSCENE:
        gLoadData.AccessModel(MODEL_DRAGON, L"Data\\Object56\\", L"Dragon");
        gLoadData.OpenTexture(MODEL_DRAGON, L"Object56\\");

        Vector(0.f, 0.f, 0.f, Ang);
        Vector(0.f, 0.f, 0.f, Pos);
        Pos[0] = 56 * TERRAIN_SCALE; Pos[1] = 230 * TERRAIN_SCALE;
        CreateObject(MODEL_DRAGON, Pos, Ang);
        break;

#ifdef ASG_ADD_KARUTAN_MONSTERS
    case WD_80KARUTAN1:
    case WD_81KARUTAN2:
        LoadBitmap(L"Object9\\sand02.jpg", BITMAP_CHROME + 3, GL_LINEAR, GL_REPEAT);
        LoadBitmap(L"Effect\\clouds.jpg", BITMAP_CLOUD, GL_LINEAR, GL_CLAMP_TO_EDGE);

        gLoadData.AccessModel(MODEL_CONDRA_ARM_L, L"Data\\Monster\\", L"condra_7_arm_left");
        gLoadData.OpenTexture(MODEL_CONDRA_ARM_L, L"Monster\\");
        gLoadData.AccessModel(MODEL_CONDRA_ARM_L2, L"Data\\Monster\\", L"condra_7_arm_left_2");
        gLoadData.OpenTexture(MODEL_CONDRA_ARM_L2, L"Monster\\");
        gLoadData.AccessModel(MODEL_CONDRA_SHOULDER, L"Data\\Monster\\", L"condra_7_shoulder_right");
        gLoadData.OpenTexture(MODEL_CONDRA_SHOULDER, L"Monster\\");
        gLoadData.AccessModel(MODEL_CONDRA_ARM_R, L"Data\\Monster\\", L"condra_7_arm_right");
        gLoadData.OpenTexture(MODEL_CONDRA_ARM_R, L"Monster\\");
        gLoadData.AccessModel(MODEL_CONDRA_ARM_R2, L"Data\\Monster\\", L"condra_7_arm_right_2");
        gLoadData.OpenTexture(MODEL_CONDRA_ARM_R2, L"Monster\\");
        gLoadData.AccessModel(MODEL_CONDRA_CONE_L, L"Data\\Monster\\", L"condra_7_cone_left");
        gLoadData.OpenTexture(MODEL_CONDRA_CONE_L, L"Monster\\");
        gLoadData.AccessModel(MODEL_CONDRA_CONE_R, L"Data\\Monster\\", L"condra_7_cone_right");
        gLoadData.OpenTexture(MODEL_CONDRA_CONE_R, L"Monster\\");
        gLoadData.AccessModel(MODEL_CONDRA_PELVIS, L"Data\\Monster\\", L"condra_7_pelvis");
        gLoadData.OpenTexture(MODEL_CONDRA_PELVIS, L"Monster\\");
        gLoadData.AccessModel(MODEL_CONDRA_STOMACH, L"Data\\Monster\\", L"condra_7_stomach");
        gLoadData.OpenTexture(MODEL_CONDRA_STOMACH, L"Monster\\");
        gLoadData.AccessModel(MODEL_CONDRA_NECK, L"Data\\Monster\\", L"condra_7_neck");
        gLoadData.OpenTexture(MODEL_CONDRA_NECK, L"Monster\\");
        gLoadData.AccessModel(MODEL_NARCONDRA_ARM_L, L"Data\\Monster\\", L"nar_condra_7_arm_left");
        gLoadData.OpenTexture(MODEL_NARCONDRA_ARM_L, L"Monster\\");
        gLoadData.AccessModel(MODEL_NARCONDRA_ARM_L2, L"Data\\Monster\\", L"nar_condra_7_arm_left_2");
        gLoadData.OpenTexture(MODEL_NARCONDRA_ARM_L2, L"Monster\\");
        gLoadData.AccessModel(MODEL_NARCONDRA_SHOULDER_L, L"Data\\Monster\\", L"nar_condra_7_shoulder_left");
        gLoadData.OpenTexture(MODEL_NARCONDRA_SHOULDER_L, L"Monster\\");
        gLoadData.AccessModel(MODEL_NARCONDRA_SHOULDER_R, L"Data\\Monster\\", L"nar_condra_7_shoulder_right");
        gLoadData.OpenTexture(MODEL_NARCONDRA_SHOULDER_R, L"Monster\\");
        gLoadData.AccessModel(MODEL_NARCONDRA_ARM_R, L"Data\\Monster\\", L"nar_condra_7_arm_right");
        gLoadData.OpenTexture(MODEL_NARCONDRA_ARM_R, L"Monster\\");
        gLoadData.AccessModel(MODEL_NARCONDRA_ARM_R2, L"Data\\Monster\\", L"nar_condra_7_arm_right_2");
        gLoadData.OpenTexture(MODEL_NARCONDRA_ARM_R2, L"Monster\\");
        gLoadData.AccessModel(MODEL_NARCONDRA_ARM_R3, L"Data\\Monster\\", L"nar_condra_7_arm_right_3");
        gLoadData.OpenTexture(MODEL_NARCONDRA_ARM_R3, L"Monster\\");
        gLoadData.AccessModel(MODEL_NARCONDRA_CONE_1, L"Data\\Monster\\", L"nar_condra_7_cone_1");
        gLoadData.OpenTexture(MODEL_NARCONDRA_CONE_1, L"Monster\\");
        gLoadData.AccessModel(MODEL_NARCONDRA_CONE_2, L"Data\\Monster\\", L"nar_condra_7_cone_2");
        gLoadData.OpenTexture(MODEL_NARCONDRA_CONE_2, L"Monster\\");
        gLoadData.AccessModel(MODEL_NARCONDRA_CONE_3, L"Data\\Monster\\", L"nar_condra_7_cone_3");
        gLoadData.OpenTexture(MODEL_NARCONDRA_CONE_3, L"Monster\\");
        gLoadData.AccessModel(MODEL_NARCONDRA_CONE_4, L"Data\\Monster\\", L"nar_condra_7_cone_4");
        gLoadData.OpenTexture(MODEL_NARCONDRA_CONE_4, L"Monster\\");
        gLoadData.AccessModel(MODEL_NARCONDRA_CONE_5, L"Data\\Monster\\", L"nar_condra_7_cone_5");
        gLoadData.OpenTexture(MODEL_NARCONDRA_CONE_5, L"Monster\\");
        gLoadData.AccessModel(MODEL_NARCONDRA_CONE_6, L"Data\\Monster\\", L"nar_condra_7_cone_6");
        gLoadData.OpenTexture(MODEL_NARCONDRA_CONE_6, L"Monster\\");
        gLoadData.AccessModel(MODEL_NARCONDRA_PELVIS, L"Data\\Monster\\", L"nar_condra_7_pelvis");
        gLoadData.OpenTexture(MODEL_NARCONDRA_PELVIS, L"Monster\\");
        gLoadData.AccessModel(MODEL_NARCONDRA_STOMACH, L"Data\\Monster\\", L"nar_condra_7_stomach");
        gLoadData.OpenTexture(MODEL_NARCONDRA_STOMACH, L"Monster\\");
        gLoadData.AccessModel(MODEL_NARCONDRA_NECK, L"Data\\Monster\\", L"nar_condra_7_neck");
        gLoadData.OpenTexture(MODEL_NARCONDRA_NECK, L"Monster\\");

        LoadWaveFile(SOUND_KARUTAN_DESERT_ENV, L"Data\\Sound\\Karutan\\Karutan_desert_env.wav", 1);
        LoadWaveFile(SOUND_KARUTAN_INSECT_ENV, L"Data\\Sound\\Karutan\\Karutan_insect_env.wav", 1);
        LoadWaveFile(SOUND_KARUTAN_KARDAMAHAL_ENV, L"Data\\Sound\\Karutan\\Kardamahal_entrance_env.wav", 1);
        break;
#endif	// ASG_ADD_KARUTAN_MONSTERS
    }

    if (this->InChaosCastle() == true)
    {
        gLoadData.AccessModel(MODEL_ANGEL, L"Data\\Player\\", L"Angel");
        gLoadData.OpenTexture(MODEL_ANGEL, L"Npc\\");

        LoadBitmap(L"Effect\\clouds.jpg", BITMAP_CLOUD, GL_LINEAR, GL_CLAMP_TO_EDGE);

        LoadWaveFile(SOUND_CHAOSCASTLE, L"Data\\Sound\\iChaosCastle.wav", 1);
    }

    if (this->InHellas())
    {
        LoadBitmap(L"Object25\\water1.tga", BITMAP_MAPTILE, GL_LINEAR, GL_REPEAT, false);
        LoadBitmap(L"Object25\\water2.jpg", BITMAP_MAPTILE + 1, GL_NEAREST, GL_CLAMP_TO_EDGE);

        gLoadData.AccessModel(MODEL_CUNDUN_PART1, L"Data\\Monster\\", L"cd71a", -1);
        gLoadData.OpenTexture(MODEL_CUNDUN_PART1, L"Monster\\");
        gLoadData.AccessModel(MODEL_CUNDUN_PART2, L"Data\\Monster\\", L"cd71b", -1);
        gLoadData.OpenTexture(MODEL_CUNDUN_PART2, L"Monster\\");
        gLoadData.AccessModel(MODEL_CUNDUN_PART3, L"Data\\Monster\\", L"cd71c", -1);
        gLoadData.OpenTexture(MODEL_CUNDUN_PART3, L"Monster\\");
        gLoadData.AccessModel(MODEL_CUNDUN_PART4, L"Data\\Monster\\", L"cd71d", -1);
        gLoadData.OpenTexture(MODEL_CUNDUN_PART4, L"Monster\\");
        gLoadData.AccessModel(MODEL_CUNDUN_PART5, L"Data\\Monster\\", L"cd71e", -1);
        gLoadData.OpenTexture(MODEL_CUNDUN_PART5, L"Monster\\");
        gLoadData.AccessModel(MODEL_CUNDUN_PART6, L"Data\\Monster\\", L"cd71f", -1);
        gLoadData.OpenTexture(MODEL_CUNDUN_PART6, L"Monster\\");
        gLoadData.AccessModel(MODEL_CUNDUN_PART7, L"Data\\Monster\\", L"cd71g", -1);
        gLoadData.OpenTexture(MODEL_CUNDUN_PART7, L"Monster\\");
        gLoadData.AccessModel(MODEL_CUNDUN_PART8, L"Data\\Monster\\", L"cd71h", -1);
        gLoadData.OpenTexture(MODEL_CUNDUN_PART8, L"Monster\\");
        gLoadData.AccessModel(MODEL_CUNDUN_DRAGON_HEAD, L"Data\\Skill\\", L"dragonhead", -1);
        gLoadData.OpenTexture(MODEL_CUNDUN_DRAGON_HEAD, L"Skill\\");
        gLoadData.AccessModel(MODEL_CUNDUN_PHOENIX, L"Data\\Skill\\", L"phoenix", -1);
        gLoadData.OpenTexture(MODEL_CUNDUN_PHOENIX, L"Skill\\");
        gLoadData.AccessModel(MODEL_CUNDUN_GHOST, L"Data\\Monster\\", L"cundun_gone", -1);
        gLoadData.OpenTexture(MODEL_CUNDUN_GHOST, L"Monster\\");
        Models[MODEL_CUNDUN_PART6].Actions[0].Loop = false;
        Models[MODEL_CUNDUN_PART6].Actions[0].PlaySpeed = 0.13f;
        Models[MODEL_CUNDUN_PART7].Actions[0].Loop = false;
        Models[MODEL_CUNDUN_PART7].Actions[0].PlaySpeed = 0.13f;
        Models[MODEL_CUNDUN_PHOENIX].Actions[0].Loop = true;
        Models[MODEL_CUNDUN_GHOST].Actions[0].Loop = false;

        LoadWaveFile(SOUND_KALIMA_AMBIENT, L"Data\\Sound\\aKalima.wav", 1);
        LoadWaveFile(SOUND_KALIMA_AMBIENT2, L"Data\\Sound\\aKalima01.wav", 1);
        LoadWaveFile(SOUND_KALIMA_AMBIENT3, L"Data\\Sound\\aKalima02.wav", 1);
        LoadWaveFile(SOUND_KALIMA_WATER_FALL, L"Data\\Sound\\aKalimaWaterFall.wav", 3);
        LoadWaveFile(SOUND_KALIMA_FALLING_STONE, L"Data\\Sound\\aKalimaStone.wav", 3);
        LoadWaveFile(SOUND_DEATH_BUBBLE, L"Data\\Sound\\mDeathBubble.wav", 1);

        LoadWaveFile(SOUND_KUNDUN_AMBIENT1, L"Data\\Sound\\mKundunAmbient1.wav", 1);
        LoadWaveFile(SOUND_KUNDUN_AMBIENT2, L"Data\\Sound\\mKundunAmbient2.wav", 1);
        LoadWaveFile(SOUND_KUNDUN_ROAR, L"Data\\Sound\\mKundunRoar.wav", 1);
        LoadWaveFile(SOUND_KUNDUN_SIGHT, L"Data\\Sound\\mKundunSight.wav", 1);
        LoadWaveFile(SOUND_KUNDUN_SHUDDER, L"Data\\Sound\\mKundunShudder.wav", 1);
        LoadWaveFile(SOUND_KUNDUN_DESTROY, L"Data\\Sound\\mKundunDestory.wav", 1);

        LoadWaveFile(SOUND_SKILL_SKULL, L"Data\\Sound\\eSkull.wav", 1);
        LoadWaveFile(SOUND_GREAT_POISON, L"Data\\Sound\\eGreatPoison.wav", 1);
        LoadWaveFile(SOUND_GREAT_SHIELD, L"Data\\Sound\\eGreatShield.wav", 1);
    }

    if (this->WorldActive != WD_7ATLANSE)
    {
        for (int i = 0; i < 32; i++)
        {
            wchar_t FileName[100];
            if (i < 10)
                mu_swprintf(FileName, L"Object8\\wt0%d.jpg", i);
            else
                mu_swprintf(FileName, L"Object8\\wt%d.jpg", i);

            LoadBitmap(FileName, BITMAP_WATER + i, GL_LINEAR, GL_REPEAT, false);
        }
    }

    LoadBitmap(L"Object8\\light01.jpg", BITMAP_SHINES, GL_LINEAR, GL_REPEAT);

    if (this->WorldActive == 0)
    {
        for (i = 0; i < 13; i++)
            gLoadData.AccessModel(MODEL_TREE01 + i, L"Data\\Object1\\", L"Tree", i + 1);
        for (i = 0; i < 8; i++)
            gLoadData.AccessModel(MODEL_GRASS01 + i, L"Data\\Object1\\", L"Grass", i + 1);
        for (i = 0; i < 5; i++)
            gLoadData.AccessModel(MODEL_STONE01 + i, L"Data\\Object1\\", L"Stone", i + 1);

        for (i = 0; i < 3; i++)
            gLoadData.AccessModel(MODEL_STONE_STATUE01 + i, L"Data\\Object1\\", L"StoneStatue", i + 1);
        gLoadData.AccessModel(MODEL_STEEL_STATUE, L"Data\\Object1\\", L"SteelStatue", 1);
        for (i = 0; i < 3; i++)
            gLoadData.AccessModel(MODEL_TOMB01 + i, L"Data\\Object1\\", L"Tomb", i + 1);
        for (i = 0; i < 2; i++)
            gLoadData.AccessModel(MODEL_FIRE_LIGHT01 + i, L"Data\\Object1\\", L"FireLight", i + 1);
        gLoadData.AccessModel(MODEL_BONFIRE, L"Data\\Object1\\", L"Bonfire", 1);
        gLoadData.AccessModel(MODEL_DUNGEON_GATE, L"Data\\Object1\\", L"DoungeonGate", 1);
        gLoadData.AccessModel(MODEL_TREASURE_DRUM, L"Data\\Object1\\", L"TreasureDrum", 1);
        gLoadData.AccessModel(MODEL_TREASURE_CHEST, L"Data\\Object1\\", L"TreasureChest", 1);
        gLoadData.AccessModel(MODEL_SHIP, L"Data\\Object1\\", L"Ship", 1);

        for (i = 0; i < 6; i++)
            gLoadData.AccessModel(MODEL_STONE_WALL01 + i, L"Data\\Object1\\", L"StoneWall", i + 1);
        for (i = 0; i < 4; i++)
            gLoadData.AccessModel(MODEL_MU_WALL01 + i, L"Data\\Object1\\", L"StoneMuWall", i + 1);
        for (i = 0; i < 3; i++)
            gLoadData.AccessModel(MODEL_STEEL_WALL01 + i, L"Data\\Object1\\", L"SteelWall", i + 1);
        gLoadData.AccessModel(MODEL_STEEL_DOOR, L"Data\\Object1\\", L"SteelDoor", 1);
        for (i = 0; i < 3; i++)
            gLoadData.AccessModel(MODEL_CANNON01 + i, L"Data\\Object1\\", L"Cannon", i + 1);
        gLoadData.AccessModel(MODEL_BRIDGE, L"Data\\Object1\\", L"Bridge", 1);
        for (i = 0; i < 4; i++)
            gLoadData.AccessModel(MODEL_FENCE01 + i, L"Data\\Object1\\", L"Fence", i + 1);
        gLoadData.AccessModel(MODEL_BRIDGE_STONE, L"Data\\Object1\\", L"BridgeStone", 1);

        gLoadData.AccessModel(MODEL_STREET_LIGHT, L"Data\\Object1\\", L"StreetLight", 1);
        gLoadData.AccessModel(MODEL_CURTAIN, L"Data\\Object1\\", L"Curtain", 1);
        for (i = 0; i < 4; i++)
            gLoadData.AccessModel(MODEL_CARRIAGE01 + i, L"Data\\Object1\\", L"Carriage", i + 1);
        for (i = 0; i < 2; i++)
            gLoadData.AccessModel(MODEL_STRAW01 + i, L"Data\\Object1\\", L"Straw", i + 1);
        for (i = 0; i < 2; i++)
            gLoadData.AccessModel(MODEL_SIGN01 + i, L"Data\\Object1\\", L"Sign", i + 1);
        for (i = 0; i < 2; i++)
            gLoadData.AccessModel(MODEL_MERCHANT_ANIMAL01 + i, L"Data\\Object1\\", L"MerchantAnimal", i + 1);
        gLoadData.AccessModel(MODEL_WATERSPOUT, L"Data\\Object1\\", L"Waterspout", 1);
        for (i = 0; i < 4; i++)
            gLoadData.AccessModel(MODEL_WELL01 + i, L"Data\\Object1\\", L"Well", i + 1);
        gLoadData.AccessModel(MODEL_HANGING, L"Data\\Object1\\", L"Hanging", 1);

        for (i = 0; i < 5; i++)
            gLoadData.AccessModel(MODEL_HOUSE01 + i, L"Data\\Object1\\", L"House", i + 1);
        gLoadData.AccessModel(MODEL_TENT, L"Data\\Object1\\", L"Tent", 1);
        gLoadData.AccessModel(MODEL_STAIR, L"Data\\Object1\\", L"Stair", 1);

        for (i = 0; i < 6; i++)
            gLoadData.AccessModel(MODEL_HOUSE_WALL01 + i, L"Data\\Object1\\", L"HouseWall", i + 1);
        for (i = 0; i < 3; i++)
            gLoadData.AccessModel(MODEL_HOUSE_ETC01 + i, L"Data\\Object1\\", L"HouseEtc", i + 1);
        for (i = 0; i < 3; i++)
            gLoadData.AccessModel(MODEL_LIGHT01 + i, L"Data\\Object1\\", L"Light", i + 1);
        gLoadData.AccessModel(MODEL_POSE_BOX, L"Data\\Object1\\", L"PoseBox", 1);

        for (i = 0; i < 7; i++)
            gLoadData.AccessModel(MODEL_FURNITURE01 + i, L"Data\\Object1\\", L"Furniture", i + 1);
        gLoadData.AccessModel(MODEL_CANDLE, L"Data\\Object1\\", L"Candle", 1);
        for (i = 0; i < 3; i++)
            gLoadData.AccessModel(MODEL_BEER01 + i, L"Data\\Object1\\", L"Beer", i + 1);

        for (i = MODEL_WORLD_OBJECT; i < MAX_WORLD_OBJECTS; i++)
            gLoadData.OpenTexture(i, L"Object1\\");
    }
    else
    {
        wchar_t DirName[32];
        int iMapWorld = this->WorldActive + 1;

        if (this->InBloodCastle() == true)
        {
            iMapWorld = WD_11BLOODCASTLE1 + 1;
        }
        else if (this->InChaosCastle() == true)
        {
            iMapWorld = WD_18CHAOS_CASTLE + 1;
        }
        else if (this->InHellas() == true)
        {
            iMapWorld = WD_24HELLAS + 1;
        }
        else if (gMapManager.IsCursedTemple())
        {
            iMapWorld = WD_45CURSEDTEMPLE_LV1 + 2;
        }
        else if (this->WorldActive == WD_200_MOBA_ARENA)
        {
            // MOBA Arena reuses the Crywolf object models (otherwise Object201 does not exist and
            // the map objects would render with whatever models the previous scene left loaded).
            iMapWorld = WD_34CRYWOLF_1ST + 1;
        }

        mu_swprintf(DirName, L"Data\\Object%d\\", iMapWorld);
        for (i = MODEL_WORLD_OBJECT; i < MAX_WORLD_OBJECTS; i++)
            gLoadData.AccessModel(i, DirName, L"Object", i + 1);

        mu_swprintf(DirName, L"Object%d\\", iMapWorld);
        for (i = MODEL_WORLD_OBJECT; i < MAX_WORLD_OBJECTS; i++)
        {
            gLoadData.OpenTexture(i, DirName);
        }

        if (this->WorldActive == WD_200_MOBA_ARENA)
        {
            // MOBA test models (Arca War obelisks A/B/C, brazier, guardian statue, totem) imported from a later season,
            // in free object slots 100..105 (files Object101..Object106 in Data\Object200).
            LoadMobaCityModels();
            for (i = MOBA_TEST_MODEL_FIRST; i <= MOBA_TEST_MODEL_LAST; i++)
            {
                gLoadData.AccessModel(i, L"Data\\Object200\\", L"Object", i + 1);
                gLoadData.OpenTexture(i, L"Object200\\");
            }
        }

        if (this->WorldActive == WD_1DUNGEON)
        {
            Models[40].Actions[1].PlaySpeed = 0.4f;
        }
        else if (this->WorldActive == WD_8TARKAN)
        {
            Models[11].StreamMesh = 0;
            Models[12].StreamMesh = 0;
            Models[13].StreamMesh = 0;
            Models[73].StreamMesh = 0;
            Models[75].StreamMesh = 0;
            Models[79].StreamMesh = 0;
        }
        if (this->WorldActive == WD_51HOME_6TH_CHAR
            )
        {
            Models[MODEL_EAGLE].Actions[0].PlaySpeed = 0.5f;
            if (this->WorldActive == WD_51HOME_6TH_CHAR)
            {
                Models[MODEL_MAP_TORNADO].Actions[0].PlaySpeed = 0.1f;
            }
        }
        else if (this->WorldActive == WD_57ICECITY)
        {
            Models[16].Actions[0].PlaySpeed = 0.8f;
            Models[16].Actions[1].PlaySpeed = 0.8f;
            Models[17].Actions[0].PlaySpeed = 0.8f;
            Models[17].Actions[1].PlaySpeed = 0.8f;
            Models[17].Actions[2].PlaySpeed = 1.f;
            Models[17].Actions[3].PlaySpeed = 1.f;

            Models[68].Actions[0].PlaySpeed = 0.05f;
        }
#ifdef ASG_ADD_MAP_KARUTAN
        else if (IsKarutanMap())
        {
            Models[66].Actions[0].PlaySpeed = 0.15f;
            Models[66].Actions[1].PlaySpeed = 0.15f;

            Models[107].Actions[0].PlaySpeed = 5.f;
        }
#endif	// ASG_ADD_MAP_KARUTAN
    }
}

// ---------------------------------------------------------------------------
// MOBA arena relief: generated from the walk mask (TerrainWall & TW_NOMOVE) so a
// single drawing (tools/moba-map-editor.html) drives collision AND visuals.
//   - open cells keep a flattened version of the Crywolf ground;
//   - wall cells rise with distance to the nearest open cell (smooth slopes, noise);
//   - wall cells get rock tiles; old Crywolf ridges that are now open get ground tiles;
//   - map objects are shifted by the height change under them.
// Tune the constants below, rebuild, look at the map.
// ---------------------------------------------------------------------------
namespace
{
    constexpr float MOBA_RELIEF_HEIGHT = 550.f;     // wall height above the lane (100 = one cell)
    constexpr float MOBA_RELIEF_RADIUS = 2.f;       // cells a wall needs to reach full height
    constexpr float MOBA_FLOOR_VARIATION = 25.f;    // original ground undulation kept on open cells
    constexpr float MOBA_RIDGE_STEP = 100.f;        // old Crywolf ridge detection (same as the old mask)
    // Crywolf's base ground is tile 7 (Rock01), so the mountains use the other rock tiles.
    constexpr unsigned char MOBA_TILE_ROCK_EDGE = 8;
    constexpr unsigned char MOBA_TILE_ROCK_DEEP = 9;

    float MobaHash01(int x, int y)
    {
        unsigned int h = (unsigned int)(x * 374761393 + y * 668265263);
        h = (h ^ (h >> 13)) * 1274126177u;
        h ^= (h >> 16);
        return (float)(h & 0xFFFF) / 65535.f;
    }

    float MobaNoise(float fx, float fy)
    {
        const int x0 = (int)floorf(fx), y0 = (int)floorf(fy);
        const float tx = fx - x0, ty = fy - y0;
        const float sx = tx * tx * (3.f - 2.f * tx), sy = ty * ty * (3.f - 2.f * ty);
        const float a = MobaHash01(x0, y0), b = MobaHash01(x0 + 1, y0);
        const float c = MobaHash01(x0, y0 + 1), d = MobaHash01(x0 + 1, y0 + 1);
        const float top = a + (b - a) * sx;
        const float bottom = c + (d - c) * sx;
        return top + (bottom - top) * sy;
    }

    // Crywolf object model types (Object35): grass 15-18, trees 24-28/35, stones 19-23/33/34/38/39/52-55.
    // Everything else (walls, roofs, poles, gates, bridges, shadows...) is hidden in the arena.
    bool MobaIsGrass(int t) { return t >= 15 && t <= 18; }
    bool MobaIsTree(int t) { return t == 24 || t == 25 || t == 26 || t == 27 || t == 28 || t == 35; }
    // The native trees are huge from the MOBA camera (up to 5.7x for the dead branches): they hide the fight below them.
    // Their scale is capped so the ground under them stays readable.
    float MobaTreeScaleCap(int t)
    {
        switch (t)
        {
        case 24: return 0.6f;
        case 25: return 0.3f;
        case 27: return 0.6f;
        case 28: return 0.35f;
        case 35: return 1.0f;
        default: return 1e9f;
        }
    }

    bool MobaIsStone(int t)
    {
        switch (t)
        {
        case 19: case 20: case 21: case 22: case 23: case 33: case 34: case 38: case 39:
        case 52: case 53: case 54: case 55:
            return true;
        default:
            return false;
        }
    }

    // Grass stays everywhere; trees and stones only next to a wall (they mark it).
    // Native trees / stones are kept only next to real terrain walls: solid decoration (decor) does not count.
    bool MobaKeepObject(int type, int cx, int cy, const unsigned char* decor)
    {
        if (MobaIsGrass(type)) return true;
        // Types 34 and 38 are the giant mossy mounds with hanging vines (scale 13 to 16 in Crywolf): they bury the camera.
        if (type == 34 || type == 38) return false;
        if (!MobaIsTree(type) && !MobaIsStone(type)) return false;
        for (int dy = -2; dy <= 2; ++dy)
        {
            for (int dx = -2; dx <= 2; ++dx)
            {
                const int nx = cx + dx, ny = cy + dy;
                if (nx < 0 || ny < 0 || nx >= TERRAIN_SIZE || ny >= TERRAIN_SIZE) continue;
                if ((TerrainWall[ny * TERRAIN_SIZE + nx] & TW_NOMOVE) && !decor[ny * TERRAIN_SIZE + nx]) return true;
            }
        }
        return false;
    }

    // Cells of the walk mask that are solid DECORATION (lamp posts, houses, the fountain...), not terrain walls:
    // 256x256 bytes, 1 = decoration (written by tools/solidify_decor.py in openmu-aram). All zero when the file is missing.
    void LoadMobaDecorCells(unsigned char* cells)
    {
        memset(cells, 0, TERRAIN_SIZE * TERRAIN_SIZE);
        FILE* cf = nullptr;
        if (_wfopen_s(&cf, MOBA_DATA_PATH(L"MobaDecorCells.bin"), L"rb") == 0 && cf != nullptr)
        {
            if (fread(cells, 1, TERRAIN_SIZE * TERRAIN_SIZE, cf) != (size_t)(TERRAIN_SIZE * TERRAIN_SIZE))
                memset(cells, 0, TERRAIN_SIZE * TERRAIN_SIZE);
            fclose(cf);
        }
    }


    // The roads of the arena minimap (Data\World200\MobaRoads.bin, written by tools/make_minimap_art.py: 256x256
    // coverage bytes, index y * 256 + x) painted over the ground in the sandy Rock04 tile, blended by the coverage.
    // Only the road cells change; the Crywolf ground stays. Without the file nothing changes.
    // The road coverage (0..255 per tile, index y * 256 + x) with an organic wobble: the file is sampled at a noise-shifted
    // position and its width swells and shrinks with noise, so the road meanders and its edge is ragged instead of ruler-straight.
    // Loaded once; null when the file is missing.
    const unsigned char* MobaRoadCoverage()
    {
        constexpr int N = TERRAIN_SIZE;
        constexpr float SHIFT_TILES = 3.2f;
        static unsigned char s_raw[N * N];
        static unsigned char s_cov[N * N];
        static int s_state = 0;   // 0 not tried, 1 loaded, 2 missing
        static unsigned int s_arena = 0;
        if (s_arena != World::Moba::ArenaGeneration())
        {
            s_arena = World::Moba::ArenaGeneration();
            s_state = 0;
            memset(s_cov, 0, sizeof(s_cov));
        }
        if (s_state == 0)
        {
            FILE* rf = nullptr;
            s_state = 2;
            if (_wfopen_s(&rf, MOBA_DATA_PATH(L"MobaRoads.bin"), L"rb") == 0 && rf != nullptr)
            {
                if (fread(s_raw, 1, sizeof(s_raw), rf) == sizeof(s_raw))
                    s_state = 1;
                fclose(rf);
            }
            if (s_state == 1)
            {
                auto raw = [&](int x, int y) -> float
                {
                    x = x < 0 ? 0 : (x > N - 1 ? N - 1 : x);
                    y = y < 0 ? 0 : (y > N - 1 ? N - 1 : y);
                    return s_raw[y * N + x] / 255.f;
                };
                for (int y = 0; y < N; ++y)
                {
                    for (int x = 0; x < N; ++x)
                    {
                        const float sx = x + (MobaNoise(x * 0.13f + 17.f, y * 0.13f) - 0.5f) * SHIFT_TILES;
                        const float sy = y + (MobaNoise(x * 0.13f, y * 0.13f + 53.f) - 0.5f) * SHIFT_TILES;
                        const int x0 = (int)floorf(sx), y0 = (int)floorf(sy);
                        const float fx = sx - x0, fy = sy - y0;
                        const float top = raw(x0, y0) * (1.f - fx) + raw(x0 + 1, y0) * fx;
                        const float bottom = raw(x0, y0 + 1) * (1.f - fx) + raw(x0 + 1, y0 + 1) * fx;
                        float v = top * (1.f - fy) + bottom * fy;
                        v *= 0.55f + 0.9f * MobaNoise(x * 0.33f + 7.f, y * 0.33f + 3.f);
                        v = v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
                        // Crumbled edge: each tile becomes road, half road or field at random, more likely road the
                        // higher its coverage, so the edge has teeth and loose patches instead of a smooth line.
                        if (v > 0.f)
                        {
                            v = MobaHash01(x, y + 5000) < powf(v, 0.8f) ? 1.f : (MobaHash01(x + 7000, y) < v * 0.7f ? 0.55f : 0.f);
                        }
                        s_cov[y * N + x] = (unsigned char)(255.f * v);
                    }
                }
            }
        }
        return s_state == 1 ? s_cov : nullptr;
    }

    void ApplyMobaRoads(const unsigned char* walls)
    {
        constexpr int N = TERRAIN_SIZE;
        constexpr unsigned char TILE_ROAD = 10;     // TileRock04 (sandy stones)
        const unsigned char* roads = MobaRoadCoverage();
        if (roads == nullptr)
            return;

        // The old Crywolf roads are second-layer blends over the open ground: clear them.
        for (int i = 0; i < N * N; ++i)
        {
            if (!walls[i] && TerrainMappingLayer2[i] != 255)
            {
                TerrainMappingLayer2[i] = 255;
                TerrainMappingAlpha[i] = 0.f;
            }
        }

        for (int i = 0; i < N * N; ++i)
        {
            if (walls[i] || roads[i] < 6)
                continue;
            TerrainMappingLayer2[i] = TILE_ROAD;
            TerrainMappingAlpha[i] = roads[i] / 255.f;
        }

        // A terrain quad takes its second tile from its first corner only, so every cell around a road cell needs the road
        // tile as well (with alpha 0 it stays invisible); otherwise the road edge would end on the quad grid as hard squares.
        for (int y = 1; y < N - 1; ++y)
        {
            for (int x = 1; x < N - 1; ++x)
            {
                const int i = y * N + x;
                if (walls[i] || roads[i] < 6)
                    continue;
                for (int dy = -1; dy <= 1; ++dy)
                {
                    for (int dx = -1; dx <= 1; ++dx)
                    {
                        const int j = i + dy * N + dx;
                        if (!walls[j] && TerrainMappingLayer2[j] == 255)
                            TerrainMappingLayer2[j] = TILE_ROAD;
                    }
                }
            }
        }
    }

    // A thin wall: a wall cell with few wall cells around it (5x5), i.e. the walls of the jungle camps and not the mass of the
    // mountains. The 3x3 blur of the relief flattens them to a third of their height, so they read as low bumps.
    bool MobaIsThinWall(int x, int y, const unsigned char* wall)
    {
        constexpr int N = TERRAIN_SIZE;
        if (!wall[y * N + x])
            return false;
        int count = 0;
        for (int dy = -2; dy <= 2; ++dy)
        {
            for (int dx = -2; dx <= 2; ++dx)
            {
                const int nx = x + dx, ny = y + dy;
                if (nx >= 0 && ny >= 0 && nx < N && ny < N && wall[ny * N + nx])
                    ++count;
            }
        }
        return count <= 12;
    }

    void ApplyMobaRelief()
    {
        constexpr int N = TERRAIN_SIZE;
        static float s_old[N * N];
        static float s_new[N * N];
        static float s_dist[N * N];
        static unsigned char s_wall[N * N];
        static unsigned char s_ridge[N * N];
        static unsigned char s_done[N * N];
        static unsigned char s_decor[N * N];
        static int s_queue[N * N];

        memcpy(s_old, BackTerrainHeight, sizeof(s_old));
        // Solid decoration is not a mountain: its cells stay flat ground in the relief (the model stands on the floor).
        LoadMobaDecorCells(s_decor);
        for (int i = 0; i < N * N; ++i)
            s_wall[i] = ((TerrainWall[i] & TW_NOMOVE) && !s_decor[i]) ? 1 : 0;

        // Lane height: mean of the original ground along the central corridor.
        double sum = 0.0;
        int cnt = 0;
        for (int y = 60; y < 205; ++y)
        {
            const int corridor = World::Moba::IsEclipseMap() ? 124 : 112;
            for (int x = corridor; x <= corridor + 8; ++x)
            {
                if (!s_wall[y * N + x]) { sum += s_old[y * N + x]; ++cnt; }
            }
        }
        const float base = cnt > 0 ? (float)(sum / cnt) : 195.f;

        // Old Crywolf ridges (steep original heights), used to repaint ground that is now open.
        for (int y = 0; y < N; ++y)
        {
            for (int x = 0; x < N; ++x)
            {
                float maxDelta = 0.f;
                for (int oy = -1; oy <= 1; ++oy)
                {
                    for (int ox = -1; ox <= 1; ++ox)
                    {
                        const int nx = x + ox, ny = y + oy;
                        if (nx < 0 || ny < 0 || nx >= N || ny >= N) continue;
                        const float d = fabsf(s_old[ny * N + nx] - s_old[y * N + x]);
                        if (d > maxDelta) maxDelta = d;
                    }
                }
                s_ridge[y * N + x] = maxDelta > MOBA_RIDGE_STEP ? 1 : 0;
            }
        }

        // Distance (in cells) from every cell to the nearest open cell: two-pass chamfer.
        for (int i = 0; i < N * N; ++i) s_dist[i] = s_wall[i] ? 1e6f : 0.f;
        for (int y = 0; y < N; ++y)
        {
            for (int x = 0; x < N; ++x)
            {
                float& d = s_dist[y * N + x];
                if (x > 0) d = fminf(d, s_dist[y * N + x - 1] + 1.f);
                if (y > 0) d = fminf(d, s_dist[(y - 1) * N + x] + 1.f);
                if (x > 0 && y > 0) d = fminf(d, s_dist[(y - 1) * N + x - 1] + 1.414f);
                if (x < N - 1 && y > 0) d = fminf(d, s_dist[(y - 1) * N + x + 1] + 1.414f);
            }
        }
        for (int y = N - 1; y >= 0; --y)
        {
            for (int x = N - 1; x >= 0; --x)
            {
                float& d = s_dist[y * N + x];
                if (x < N - 1) d = fminf(d, s_dist[y * N + x + 1] + 1.f);
                if (y < N - 1) d = fminf(d, s_dist[(y + 1) * N + x] + 1.f);
                if (x < N - 1 && y < N - 1) d = fminf(d, s_dist[(y + 1) * N + x + 1] + 1.414f);
                if (x > 0 && y < N - 1) d = fminf(d, s_dist[(y + 1) * N + x - 1] + 1.414f);
            }
        }

        // Heights.
        for (int y = 0; y < N; ++y)
        {
            for (int x = 0; x < N; ++x)
            {
                const int i = y * N + x;
                if (!s_wall[i])
                {
                    float dv = s_old[i] - base;
                    if (dv > MOBA_FLOOR_VARIATION) dv = MOBA_FLOOR_VARIATION;
                    if (dv < -MOBA_FLOOR_VARIATION) dv = -MOBA_FLOOR_VARIATION;
                    s_new[i] = base + dv;
                }
                else
                {
                    // Every wall cell rises to at least 75 % of the full height (so thin walls are real
                    // mountains), and thicker walls keep climbing to the full height.
                    float t = (s_dist[i] - 1.f) / MOBA_RELIEF_RADIUS;
                    if (t < 0.f) t = 0.f;
                    if (t > 1.f) t = 1.f;
                    const float s = 0.75f + 0.25f * (t * t * (3.f - 2.f * t));
                    const float n = MobaNoise(x * 0.3f, y * 0.3f);
                    const float rough = (MobaHash01(x, y) - 0.5f) * 16.f;
                    s_new[i] = base + (MOBA_RELIEF_HEIGHT * (0.75f + 0.5f * n) + rough) * s;
                }
            }
        }

        // One light 3x3 blur pass so slopes are not faceted.
        for (int y = 0; y < N; ++y)
        {
            for (int x = 0; x < N; ++x)
            {
                float acc = 0.f;
                int c = 0;
                for (int oy = -1; oy <= 1; ++oy)
                {
                    for (int ox = -1; ox <= 1; ++ox)
                    {
                        const int nx = x + ox, ny = y + oy;
                        if (nx < 0 || ny < 0 || nx >= N || ny >= N) continue;
                        acc += s_new[ny * N + nx];
                        ++c;
                    }
                }
                BackTerrainHeight[y * N + x] = acc / c;
            }
        }

        // Ground tiles: spread the nearest non-ridge open tile into open cells that used to be ridge.
        int qh = 0, qt = 0;
        for (int i = 0; i < N * N; ++i)
        {
            s_done[i] = (!s_wall[i] && !s_ridge[i]) ? 1 : 0;
            if (s_done[i]) s_queue[qt++] = i;
        }
        while (qh < qt)
        {
            const int i = s_queue[qh++];
            const int x = i % N, y = i / N;
            const int nb[4] = { x > 0 ? i - 1 : -1, x < N - 1 ? i + 1 : -1, y > 0 ? i - N : -1, y < N - 1 ? i + N : -1 };
            for (int k = 0; k < 4; ++k)
            {
                const int n = nb[k];
                if (n < 0 || s_done[n]) continue;
                s_done[n] = 1;
                if (!s_wall[n])
                {
                    TerrainMappingLayer1[n] = TerrainMappingLayer1[i];
                    TerrainMappingLayer2[n] = TerrainMappingLayer2[i];
                    TerrainMappingAlpha[n] = TerrainMappingAlpha[i];
                }
                s_queue[qt++] = n;
            }
        }
        for (int i = 0; i < N * N; ++i)
        {
            if (!s_wall[i]) continue;
            const float h = MobaHash01(i % N, i / N);
            const bool edge = s_dist[i] < 2.f;
            TerrainMappingLayer1[i] = edge ? MOBA_TILE_ROCK_EDGE : (h < 0.25f ? 10 : (h < 0.5f ? 8 : MOBA_TILE_ROCK_DEEP));
            TerrainMappingLayer2[i] = TerrainMappingLayer1[i];
            TerrainMappingAlpha[i] = 0.f;
        }

        ApplyMobaRoads(s_wall);

        // Keep map decoration attached to the ground: shift each object by the height change under it.
        for (int bi = 0; bi < 256; ++bi)
        {
            for (OBJECT* o = ObjectBlock[bi].Head; o != NULL; o = o->Next)
            {
                const int cx = (int)(o->Position[0] / TERRAIN_SCALE);
                const int cy = (int)(o->Position[1] / TERRAIN_SCALE);
                if (cx < 0 || cy < 0 || cx >= N || cy >= N) continue;
                // The new arena starts bare: none of the Crywolf objects.
                if (World::Moba::IsEclipseMap() || !MobaKeepObject(o->Type, cx, cy, s_decor)) { o->Live = false; continue; }
                // The big native grass clumps (types 15-18, scale 1.2+) look like mossy mounds: only keep them
                // on real wall cells (where they hide the wall edge); on open ground they go.
                if (MobaIsGrass(o->Type) && o->Scale >= 1.2f)
                {
                    const bool wallCell = (TerrainWall[cy * N + cx] & TW_NOMOVE) && !s_decor[cy * N + cx];
                    if (!wallCell) { o->Live = false; continue; }
                }
                if (MobaIsTree(o->Type))
                    o->Scale = std::min(o->Scale, MobaTreeScaleCap(o->Type));
                o->Position[2] += BackTerrainHeight[cy * N + cx] - s_old[cy * N + cx];
            }
        }
    }
}

namespace
{
    // Marks the border of every wall with trees (and a few rocks) so the invisible walls can be seen.
    // Crywolf object types: 24 = tree, 23 / 19 = stones.
    void PlaceMobaWallDecoration()
    {
        constexpr int N = TERRAIN_SIZE;
        constexpr float TREE_CHANCE = 0.35f;
        constexpr float ROCK_CHANCE = 0.06f;
        int trees = 0, rocks = 0;
        // Wall cells that are solid decoration (lamp posts, houses, the fountain...): no trees or rocks on top of them.
        static unsigned char s_decorCells[N * N];
        LoadMobaDecorCells(s_decorCells);
        for (int y = 2; y < N - 2; ++y)
        {
            for (int x = 2; x < N - 2; ++x)
            {
                const int i = y * N + x;
                if (!(TerrainWall[i] & TW_NOMOVE)) continue;
                if (s_decorCells[i]) continue;
                const bool edge = !(TerrainWall[i - 1] & TW_NOMOVE) || !(TerrainWall[i + 1] & TW_NOMOVE)
                    || !(TerrainWall[i - N] & TW_NOMOVE) || !(TerrainWall[i + N] & TW_NOMOVE);
                if (!edge) continue;
                const float h = MobaHash01(x * 7 + 3, y * 11 + 5);
                if (h > TREE_CHANCE) continue;
                const bool rock = h < ROCK_CHANCE;
                vec3_t pos, ang;
                Vector((x + 0.15f + 0.7f * MobaHash01(x + 91, y)) * TERRAIN_SCALE,
                    (y + 0.15f + 0.7f * MobaHash01(x, y + 57)) * TERRAIN_SCALE, BackTerrainHeight[i], pos);
                Vector(0.f, 0.f, MobaHash01(x + 13, y + 29) * 360.f, ang);
                const float scale = rock ? 1.1f + 0.8f * MobaHash01(x + 5, y + 71) : 0.9f + 0.6f * MobaHash01(x + 17, y + 3);
                static const int TREE_TYPES[5] = { 24, 35, 27, 25, 28 };
                static const int ROCK_TYPES[4] = { 33, 21, 19, 22 };
                const int type = rock ? ROCK_TYPES[(x * 3 + y) & 3] : TREE_TYPES[(x + y * 2) % 5];
                const float cappedScale = rock ? scale : std::min(scale, MobaTreeScaleCap(type));
                if (CreateObject(type, pos, ang, cappedScale) != NULL)
                {
                    if (rock) ++rocks; else ++trees;
                }
            }
        }
        wchar_t note[160];
        mu_swprintf(note, L"[MOBA] wall decoration: %d trees, %d rocks\r\n", trees, rocks);
        g_ErrorReport.Write(note);
    }

    // Small grass along the edges of the roads (Crywolf grass tufts, types 15-18, low only).
    // Runs after ApplyMobaRelief, which drops big grass standing on open ground.
    void PlaceMobaRoadGrass()
    {
        constexpr int N = TERRAIN_SIZE;
        constexpr unsigned char EDGE_MIN = 18;      // road coverage range of an edge cell
        constexpr unsigned char EDGE_MAX = 150;
        constexpr float TUFT_CHANCE = 0.55f;
        const unsigned char* roads = MobaRoadCoverage();
        if (roads == nullptr)
            return;

        int count = 0;
        for (int y = 1; y < N - 1; ++y)
        {
            for (int x = 1; x < N - 1; ++x)
            {
                const int i = y * N + x;
                if ((TerrainWall[i] & TW_NOMOVE) || roads[i] < EDGE_MIN || roads[i] > EDGE_MAX)
                    continue;
                if (MobaHash01(x * 5 + 101, y * 3 + 7) > TUFT_CHANCE)
                    continue;
                const float scale = 1.0f + 0.8f * MobaHash01(x + 41, y + 5);
                vec3_t pos, ang;
                Vector((x + 0.1f + 0.8f * MobaHash01(x + 71, y + 19)) * TERRAIN_SCALE,
                    (y + 0.1f + 0.8f * MobaHash01(x + 29, y + 83)) * TERRAIN_SCALE, BackTerrainHeight[i], pos);
                Vector(0.f, 0.f, MobaHash01(x + 57, y + 11) * 360.f, ang);
                if (CreateObject(15 + (x + 2 * y) % 4, pos, ang, scale) != NULL)
                    ++count;
            }
        }
        wchar_t note[160];
        mu_swprintf(note, L"[MOBA] road grass: %d tufts\r\n", count);
        g_ErrorReport.Write(note);
    }

    // Trees on the thin walls (the jungle camp walls) so they read as barriers, except around the camp entrances.
    void PlaceMobaThinWallTrees()
    {
        constexpr int N = TERRAIN_SIZE;
        constexpr float TREE_CHANCE = 0.5f;
        constexpr float DOOR_CLEAR_TILES = 4.5f;
        static unsigned char s_wall[N * N];
        static unsigned char s_decorCells[N * N];
        LoadMobaDecorCells(s_decorCells);
        for (int i = 0; i < N * N; ++i)
            s_wall[i] = ((TerrainWall[i] & TW_NOMOVE) && !s_decorCells[i]) ? 1 : 0;

        std::vector<std::pair<int, int>> doors;
        FILE* df = nullptr;
        if (_wfopen_s(&df, MOBA_DATA_PATH(L"MobaJungleDoors.txt"), L"r") == 0 && df != nullptr)
        {
            char line[64];
            while (fgets(line, sizeof(line), df))
            {
                int dx = 0, dy = 0;
                if (line[0] != '#' && sscanf_s(line, "%d %d", &dx, &dy) == 2)
                    doors.emplace_back(dx, dy);
            }
            fclose(df);
        }

        static const int TREE_TYPES[4] = { 24, 27, 28, 25 };
        int placed = 0;
        for (int y = 2; y < N - 2; ++y)
        {
            for (int x = 2; x < N - 2; ++x)
            {
                if (!MobaIsThinWall(x, y, s_wall) || MobaHash01(x * 13 + 7, y * 17 + 3) > TREE_CHANCE)
                    continue;
                bool nearDoor = false;
                for (const auto& d : doors)
                {
                    const float ddx = (float)(x - d.first), ddy = (float)(y - d.second);
                    if (ddx * ddx + ddy * ddy <= DOOR_CLEAR_TILES * DOOR_CLEAR_TILES)
                    {
                        nearDoor = true;
                        break;
                    }
                }
                if (nearDoor)
                    continue;
                const int type = TREE_TYPES[(x + 3 * y) & 3];
                const float scale = std::min(0.9f + 0.5f * MobaHash01(x + 41, y + 59), MobaTreeScaleCap(type));
                vec3_t pos, ang;
                Vector((x + 0.15f + 0.7f * MobaHash01(x + 5, y + 61)) * TERRAIN_SCALE,
                    (y + 0.15f + 0.7f * MobaHash01(x + 67, y + 9)) * TERRAIN_SCALE, BackTerrainHeight[y * N + x], pos);
                Vector(0.f, 0.f, MobaHash01(x + 23, y + 31) * 360.f, ang);
                if (CreateObject(type, pos, ang, scale) != NULL)
                    ++placed;
            }
        }
        wchar_t note[160];
        mu_swprintf(note, L"[MOBA] thin wall trees: %d\r\n", placed);
        g_ErrorReport.Write(note);
    }

    // The baked light of Crywolf (TerrainLight) has bright strips along its old roads and river banks that show through
    // on the arena's ground as ghost paths. On the open ground it is replaced by a wide local average (walls stay as
    // they are, and never take part in the average), so only broad shading is left. Run right after the light is loaded.
    void FlattenMobaBakedLight()
    {
        constexpr int N = TERRAIN_SIZE;
        constexpr int RADIUS = 7;
        constexpr float KEEP = 0.12f;    // share of the original light that stays
        static float s_sum[3][N * N];
        static float s_weight[N * N];
        static float s_tmpSum[3][N * N];
        static float s_tmpWeight[N * N];
        static unsigned char s_decor[N * N];
        LoadMobaDecorCells(s_decor);
        for (int i = 0; i < N * N; ++i)
        {
            const bool open = !((TerrainWall[i] & TW_NOMOVE) && !s_decor[i]);
            s_weight[i] = open ? 1.f : 0.f;
            for (int c = 0; c < 3; ++c)
                s_sum[c][i] = open ? TerrainLight[i][c] : 0.f;
        }
        // Two separable box passes (a masked average: sums and weights are blurred the same way).
        for (int pass = 0; pass < 2; ++pass)
        {
            for (int dir = 0; dir < 2; ++dir)
            {
                for (int y = 0; y < N; ++y)
                {
                    for (int x = 0; x < N; ++x)
                    {
                        float w = 0.f, s0 = 0.f, s1 = 0.f, s2 = 0.f;
                        for (int k = -RADIUS; k <= RADIUS; ++k)
                        {
                            const int xx = dir == 0 ? x + k : x;
                            const int yy = dir == 0 ? y : y + k;
                            if (xx < 0 || yy < 0 || xx >= N || yy >= N) continue;
                            const int j = yy * N + xx;
                            w += s_weight[j]; s0 += s_sum[0][j]; s1 += s_sum[1][j]; s2 += s_sum[2][j];
                        }
                        const int i = y * N + x;
                        s_tmpWeight[i] = w; s_tmpSum[0][i] = s0; s_tmpSum[1][i] = s1; s_tmpSum[2][i] = s2;
                    }
                }
                // Normalise back to a mean so the next pass averages means (weights stay as 0/1 of the open mask).
                for (int i = 0; i < N * N; ++i)
                {
                    const bool open = !((TerrainWall[i] & TW_NOMOVE) && !s_decor[i]);
                    s_weight[i] = open ? 1.f : 0.f;
                    for (int c = 0; c < 3; ++c)
                        s_sum[c][i] = (open && s_tmpWeight[i] > 0.f) ? s_tmpSum[c][i] / s_tmpWeight[i] : 0.f;
                }
            }
        }
        for (int i = 0; i < N * N; ++i)
        {
            if (s_weight[i] <= 0.f) continue;
            const float n = 0.94f + 0.12f * MobaNoise((i % N) * 0.21f, (i / N) * 0.21f);
            for (int c = 0; c < 3; ++c)
                TerrainLight[i][c] = std::min(1.f, (TerrainLight[i][c] * KEEP + s_sum[c][i] * (1.f - KEEP)) * n);
        }
    }
}

// MOBA jungle totems: tile x, tile y, colour (1 blue, 2 green, 3 red, 4 yellow). Players call them out by colour
// ("totem azul"). Two in the blue half and their 180 degree turn (x -> 236 - x, y -> 255 - y) in the red half.
// Read by the corner minimap.
// For the corner minimap: the solid-decoration cells (they are not drawn as walls there).
void MobaLoadDecorCells(unsigned char* cells) { LoadMobaDecorCells(cells); }

// For the minimap click router (ZzzInterface.cpp): the drawn roads, 0..255 per tile (index y * 256 + x), null when missing.
const unsigned char* MobaRoadCoverageForRouting() { return MobaRoadCoverage(); }

// MOBA fountains (capturable, see MobaFountains.cs on the server): tile x, tile y. 20 % and 80 % of the horizontal road.
extern int g_MobaFountains[2][2] = { { 52, 128 }, { 184, 127 } };

extern const int g_MobaTotemCount = 4;
extern int g_MobaTotems[4][3] = { { 86, 93, 1 }, { 158, 105, 2 }, { 150, 162, 3 }, { 78, 150, 4 } };

// The capture points of the arena being loaded (the server's MobaFountains.cs).
static void ApplyMobaArenaPoints()
{
    static const int fountains[2][2][2] = { { { 52, 128 }, { 184, 127 } }, { { 46, 127 }, { 210, 127 } } };
    static const int totems[2][4][2] = { { { 86, 93 }, { 158, 105 }, { 150, 162 }, { 78, 150 } }, { { 107, 106 }, { 149, 106 }, { 149, 149 }, { 107, 149 } } };
    const int arena = World::Moba::IsEclipseMap() ? 1 : 0;
    for (int i = 0; i < 2; ++i)
    {
        g_MobaFountains[i][0] = fountains[arena][i][0];
        g_MobaFountains[i][1] = fountains[arena][i][1];
    }
    for (int i = 0; i < 4; ++i)
    {
        g_MobaTotems[i][0] = totems[arena][i][0];
        g_MobaTotems[i][1] = totems[arena][i][1];
    }
}

// Lorencia models for the MOBA city (Data\Object1), loaded into slots MOBA_CITY_MODEL_FIRST + index.
// kind: 1 bonfire (fire), 2 fire light (fire), 4 street light (warm light on the ground); blend = glowing mesh of the model.
struct MobaCityModel { const wchar_t* name; const wchar_t* base; int index; int blend; int kind; int world; };   // world: 0 = Object1 (Lorencia), 2 = Object2 (Dungeon), -1 = already loaded slot MOBA_TEST_MODEL_FIRST + 3
static const MobaCityModel g_mobaCityModels[] = {
    { L"House01", L"House", 1, -1, 0 }, { L"House02", L"House", 2, -1, 0 }, { L"House03", L"House", 3, -1, 0 },
    { L"House04", L"House", 4, -1, 0 }, { L"House05", L"House", 5, 2, 0 }, { L"HouseEtc01", L"HouseEtc", 1, -1, 0 },
    { L"Tent01", L"Tent", 1, -1, 0 }, { L"Well01", L"Well", 1, -1, 0 }, { L"Carriage01", L"Carriage", 1, 2, 0 },
    { L"Carriage02", L"Carriage", 2, -1, 0 }, { L"Beer01", L"Beer", 1, -1, 0 }, { L"Beer02", L"Beer", 2, -1, 0 },
    { L"Sign01", L"Sign", 1, -1, 0 }, { L"StoneStatue01", L"StoneStatue", 1, -1, 0 }, { L"StoneStatue02", L"StoneStatue", 2, -1, 0 },
    { L"Bonfire01", L"Bonfire", 1, 1, 1 }, { L"FireLight01", L"FireLight", 1, -1, 2 }, { L"StreetLight01", L"StreetLight", 1, 1, 4 },
    { L"Waterspout01", L"Waterspout", 1, 3, 0 }, { L"Fence01", L"Fence", 1, -1, 0 }, { L"StoneWall01", L"StoneWall", 1, -1, 0 },
    // lights and relics along the lanes (MobaDecor.txt)
    { L"FireLight02", L"FireLight", 2, -1, 3 }, { L"DungeonTorch", L"Object", 43, -1, 5, 2 }, { L"Brazier", L"", 0, -1, 7, -1 },
    { L"StoneWall02", L"StoneWall", 2, -1, 0 }, { L"StoneWall03", L"StoneWall", 3, -1, 0 }, { L"StoneWall05", L"StoneWall", 5, -1, 0 },
    { L"StoneMuWall01", L"StoneMuWall", 1, -1, 0 }, { L"StoneMuWall03", L"StoneMuWall", 3, -1, 0 }, { L"StoneMuWall04", L"StoneMuWall", 4, -1, 0 },
    { L"StoneStatue03", L"StoneStatue", 3, -1, 0 }, { L"SteelStatue01", L"SteelStatue", 1, -1, 0 }, { L"Tomb01", L"Tomb", 1, -1, 0 },
    { L"Cannon01", L"Cannon", 1, -1, 0 }, { L"TreasureChest01", L"TreasureChest", 1, -1, 0 },
    // team flags between the lane lights, camps, soft vegetation, bridges and emitters
    { L"FlagCloth", L"Object", 49, -1, 0, 9 }, { L"Straw01", L"Straw", 1, -1, 0 }, { L"Tree05", L"Tree", 5, -1, 0 },
    { L"Tree09", L"Tree", 9, -1, 0 }, { L"Tree10", L"Tree", 10, -1, 0 }, { L"Tree12", L"Tree", 12, -1, 0 },
    { L"Grass03", L"Grass", 3, -1, 0 }, { L"Bridge01", L"Bridge", 1, -1, 9 },
    { L"MistEmitter", L"Grass", 7, -1, 12 }, { L"FireflyEmitter", L"Grass", 7, -1, 13 },
    { L"Fountain", L"Waterspout", 1, 3, 0 },   // the capturable fountains (PlaceMobaFountains), a second copy of Waterspout01
};
constexpr int MOBA_CITY_MODEL_COUNT = (int)(sizeof(g_mobaCityModels) / sizeof(g_mobaCityModels[0]));

namespace
{
    void LoadMobaCityModels()
    {
        for (int k = 0; k < MOBA_CITY_MODEL_COUNT; ++k)
        {
            if (g_mobaCityModels[k].world < 0)
                continue;
            const int w = g_mobaCityModels[k].world;
            const wchar_t* dir = w == 2 ? L"Data\\Object2\\" : w == 9 ? L"Data\\Object9\\" : L"Data\\Object1\\";
            const wchar_t* texDir = w == 2 ? L"Object2\\" : w == 9 ? L"Object9\\" : L"Object1\\";
            gLoadData.AccessModel(MOBA_CITY_MODEL_FIRST + k, dir, g_mobaCityModels[k].base, g_mobaCityModels[k].index);
            gLoadData.OpenTexture(MOBA_CITY_MODEL_FIRST + k, texDir);
        }
    }

    // Visual-only medieval city around both nexuses. Data\World200\MobaCity.txt (tools/make_city.py in openmu-aram):
    //   yawoffset <deg>                      added to every yaw
    //   <ModelName> <x> <y> <yaw> <scale>    tile position (float), yaw in degrees
    void PlaceMobaFile(const wchar_t* path)
    {
        FILE* f = nullptr;
        if (_wfopen_s(&f, path, L"r") != 0 || f == nullptr)
            return;
        float yawOffset = 0.f;
        int placed = 0;
        char line[160];
        while (fgets(line, sizeof(line), f))
        {
            if (line[0] == '#' || line[0] == '\n' || line[0] == '\r')
                continue;
            char name[48];
            float x = 0.f, y = 0.f, yaw = 0.f, scale = 1.f, zOffset = 0.f;
            int sub = 0;
            if (sscanf_s(line, "yawoffset %f", &yawOffset) == 1)
                continue;
            // <Name> x y yaw scale [zOffset [subType]]  (zOffset in world units, subType overrides the model's own)
            if (sscanf_s(line, "%47s %f %f %f %f %f %d", name, (unsigned)sizeof(name), &x, &y, &yaw, &scale, &zOffset, &sub) < 5)
                continue;
            for (int k = 0; k < MOBA_CITY_MODEL_COUNT; ++k)
            {
                wchar_t wname[48];
                mbstowcs_s(nullptr, wname, name, _TRUNCATE);
                if (wcscmp(wname, g_mobaCityModels[k].name) != 0)
                    continue;
                const int tx = (int)x, ty = (int)y;
                if (tx < 0 || ty < 0 || tx >= TERRAIN_SIZE || ty >= TERRAIN_SIZE)
                    break;
                vec3_t pos, ang;
                Vector((x + 0.5f) * TERRAIN_SCALE, (y + 0.5f) * TERRAIN_SCALE, BackTerrainHeight[ty * TERRAIN_SIZE + tx] + zOffset, pos);
                Vector(0.f, 0.f, yaw + yawOffset, ang);
                OBJECT* o = CreateObject(g_mobaCityModels[k].world < 0 ? MOBA_TEST_MODEL_FIRST + 3 : MOBA_CITY_MODEL_FIRST + k, pos, ang, scale);
                if (o != NULL)
                {
                    if (g_mobaCityModels[k].blend >= 0)
                        o->BlendMesh = g_mobaCityModels[k].blend;
                    if (g_mobaCityModels[k].kind != 0)
                        o->SubType = 1000 + g_mobaCityModels[k].kind;
                    if (sub != 0)
                        o->SubType = sub;
                    ++placed;
                }
                break;
            }
        }
        fclose(f);
        wchar_t note[96];
        mu_swprintf(note, L"[MOBA] decoration objects placed from %ls: %d\r\n", path, placed);
        g_ErrorReport.Write(note);
    }

    // The original Crywolf map has rocks, cliffs and vegetation (loaded from the .obj before this runs) all over the
    // arena; they hid the west fountain. Removes the objects whose centre is within radiusTiles of a tile.
    int ClearNativeObjectsAround(float cx, float cy, float radiusTiles)
    {
        int removed = 0;
        for (int b = 0; b < 256; ++b)
        {
            OBJECT_BLOCK* ob = &ObjectBlock[b];
            OBJECT* o = ob->Head;
            while (o != NULL)
            {
                OBJECT* next = o->Next;
                const float dx = o->Position[0] / TERRAIN_SCALE - (cx + 0.5f);
                const float dy = o->Position[1] / TERRAIN_SCALE - (cy + 0.5f);
                if (dx * dx + dy * dy <= radiusTiles * radiusTiles)
                {
                    DeleteObject(o, ob);
                    ++removed;
                }
                o = next;
            }
        }
        return removed;
    }

    void PlaceMobaFountains()
    {
        int model = -1;
        for (int k = 0; k < MOBA_CITY_MODEL_COUNT; ++k)
        {
            if (wcscmp(g_mobaCityModels[k].name, L"Fountain") == 0)
                model = k;
        }
        if (model < 0)
            return;
        for (int i = 0; i < 2; ++i)
        {
            const int tx = g_MobaFountains[i][0], ty = g_MobaFountains[i][1];
            const int removed = ClearNativeObjectsAround((float)tx, (float)ty, 9.f);
            // Stand on the highest ground of the footprint so the basin is never buried.
            float ground = BackTerrainHeight[ty * TERRAIN_SIZE + tx];
            for (int oy = -3; oy <= 3; ++oy)
                for (int ox = -3; ox <= 3; ++ox)
                    ground = std::max(ground, BackTerrainHeight[(ty + oy) * TERRAIN_SIZE + (tx + ox)]);
            wchar_t note[160];
            mu_swprintf(note, L"[MOBA] fountain %d at (%d,%d): ground %.0f (centre %.0f), %d native objects removed\r\n", i, tx, ty, ground, BackTerrainHeight[ty * TERRAIN_SIZE + tx], removed);
            g_ErrorReport.Write(note);
            vec3_t pos, ang;
            Vector((tx + 0.5f) * TERRAIN_SCALE, (ty + 0.5f) * TERRAIN_SCALE, ground, pos);
            Vector(0.f, 0.f, 0.f, ang);
            OBJECT* o = CreateObject(MOBA_CITY_MODEL_FIRST + model, pos, ang, 0.6f);
            if (o != NULL)
            {
                o->BlendMesh = 3;
                o->SubType = 2001 + i;   // MoveObject tints / lights it by its owner
            }
        }
    }

    void PlaceMobaTotems()
    {
        for (int k = 0; k < g_MobaTotemCount; ++k)
        {
            const int tx = g_MobaTotems[k][0], ty = g_MobaTotems[k][1];
            const int idx = ty * TERRAIN_SIZE + tx;
            vec3_t pos, ang;
            Vector((tx + 0.5f) * TERRAIN_SCALE, (ty + 0.5f) * TERRAIN_SCALE, BackTerrainHeight[idx], pos);
            Vector(0.f, 0.f, 0.f, ang);
            OBJECT* o = CreateObject(MOBA_TEST_MODEL_FIRST, pos, ang, 1.0f);   // Arca War obelisk A
            if (o != NULL)
                o->SubType = g_MobaTotems[k][2];
        }
    }

    // Row of imported models next to the blue nexus so the user can pick the jungle totem / event objects in game.
    // Off by default: the obelisks (with fire) and the SD sphere candidates stay loaded for later use as jungle totems.
    constexpr bool MOBA_SHOW_TEST_MODELS = false;

    void PlaceMobaTestModels()
    {
        if (!MOBA_SHOW_TEST_MODELS)
            return;
        constexpr int ROW_Y = 30;
        constexpr int FIRST_X = 98;
        constexpr int STEP_X = 8;
        int placed = 0;
        for (int k = 0; k <= MOBA_TEST_MODEL_LAST - MOBA_TEST_MODEL_FIRST; ++k)
        {
            if (k != 0 && k != 2 && k != 4 && k < 6) continue; // chosen obelisks A (98,30) and C (114,30) + SD-break effect candidates 106..112 (row y=40)
            const int tx = FIRST_X + (k >= 6 ? k - 6 : k) * STEP_X;
            const int rowY = (k >= 6) ? 40 : ROW_Y;
            const int idx = rowY * TERRAIN_SIZE + tx;
            vec3_t pos, ang;
            Vector((tx + 0.5f) * TERRAIN_SCALE, (rowY + 0.5f) * TERRAIN_SCALE, BackTerrainHeight[idx], pos);
            Vector(0.f, 0.f, 0.f, ang);
            if (CreateObject(MOBA_TEST_MODEL_FIRST + k, pos, ang, 1.0f) != NULL)
            {
                ++placed;
            }
        }
        wchar_t note[96];
        mu_swprintf(note, L"[MOBA] test models placed: %d\r\n", placed);
        g_ErrorReport.Write(note);
    }
}

void CMapManager::LoadWorld(int Map)
{
    ApplyMobaArenaPoints();

    if (Map == 32 && this->WorldActive == 32)
    {
        Map = this->WorldActive = 9;
    }

    this->DeleteObjects();
    DeleteNpcs();
    DeleteMonsters();
    if (SceneFlag != CHARACTER_SCENE)
    {
        ClearItems();
        ClearCharacters(HeroKey);
    }
    RemoveAllShopTitleExceptHero();

    g_Direction.Init();
    g_Direction.HeroFallingDownInit();
    g_Direction.DeleteMonster();
    M39Kanturu3rd::Kanturu3rdInit();
    g_Direction.m_CKanturu.m_iKanturuState = 0;
    g_Direction.m_CKanturu.m_iMayaState = 0;
    g_Direction.m_CKanturu.m_iNightmareState = 0;

    this->Load();

    wchar_t FileName[64];
    wchar_t WorldName[32];
    int  iMapWorld = this->WorldActive + 1;

    if (InBloodCastle(Map) == true)
    {
        iMapWorld = WD_11BLOODCASTLE1 + 1;
    }
    else if (gMapManager.InHellas(Map) == true)
    {
        iMapWorld = WD_24HELLAS + 1;
    }
    else if (InChaosCastle(Map) == true)
    {
        iMapWorld = WD_18CHAOS_CASTLE + 1;
    }
    else if (gMapManager.IsCursedTemple())
    {
        iMapWorld = WD_45CURSEDTEMPLE_LV1 + 2;
    }
    else if (this->WorldActive == WD_200_MOBA_ARENA)
    {
        // MOBA Arena: load Crywolf (World35) terrain / objects / minimap assets.
        iMapWorld = WD_34CRYWOLF_1ST + 1;
    }

    battleCastle::Init();

    mu_swprintf(WorldName, L"World%d", iMapWorld);
    mu_swprintf(FileName, L"Data\\%ls\\EncTerrain%d.map", WorldName, iMapWorld);

    int iResult = OpenTerrainMapping(FileName);

    if (iMapWorld != iResult && -1 != iResult)
    {
        wchar_t Text[256];
        mu_swprintf(Text, L"%ls file corrupted.", FileName);
        g_ErrorReport.Write(Text);
        g_ErrorReport.Write(L"\r\n");
        MessageBox(g_hWnd, Text, NULL, MB_OK);
        SendMessage(g_hWnd, WM_DESTROY, 0, 0);
        return;
    }

    if (this->WorldActive == WD_73NEW_LOGIN_SCENE)
    {
        mu_swprintf(FileName, L"Data\\%ls\\CWScript%d.cws", WorldName, iMapWorld);
        CCameraMove::GetInstancePtr()->LoadCameraWalkScript(FileName);
    }

    int CryWolfState = M34CryWolf1st::IsCryWolf1stMVPStart();

    if (gMapManager.InBattleCastle())
    {
        if (battleCastle::IsBattleCastleStart())
        {
            mu_swprintf(FileName, L"Data\\%ls\\EncTerrain%d.att", WorldName, iMapWorld * 10 + 2);
        }
        else
        {
            mu_swprintf(FileName, L"Data\\%ls\\EncTerrain%d.att", WorldName, iMapWorld);
        }
    }
    else

        if (this->WorldActive == WD_34CRYWOLF_1ST)
        {
            switch (CryWolfState)
            {
            case CRYWOLF_OCCUPATION_STATE_PEACE:
                mu_swprintf(FileName, L"Data\\%ls\\EncTerrain%d.att", WorldName, iMapWorld);
                break;
            case CRYWOLF_OCCUPATION_STATE_OCCUPIED:
                mu_swprintf(FileName, L"Data\\%ls\\EncTerrain%d.att", WorldName, iMapWorld * 10 + 1);
                break;
            case CRYWOLF_OCCUPATION_STATE_WAR:
                mu_swprintf(FileName, L"Data\\%ls\\EncTerrain%d.att", WorldName, iMapWorld * 10 + 2);
                break;
            }
        }
        else if (this->WorldActive == WD_39KANTURU_3RD)
        {
            if (M39Kanturu3rd::IsSuccessBattle())
            {
                mu_swprintf(FileName, L"Data\\%ls\\EncTerrain%d.att", WorldName, iMapWorld * 10 + 1);
            }
            else
            {
                mu_swprintf(FileName, L"Data\\%ls\\EncTerrain%d.att", WorldName, iMapWorld);
            }
        }
        else
        {
            mu_swprintf(FileName, L"Data\\%ls\\EncTerrain%d.att", WorldName, iMapWorld);
        }
    iResult = OpenTerrainAttribute(FileName);
    if (iMapWorld != iResult && -1 != iResult)
    {
        wchar_t Text[256];
        mu_swprintf(Text, L"%ls file corrupted.", FileName);
        g_ErrorReport.Write(Text);
        g_ErrorReport.Write(L"\r\n");
        MessageBox(g_hWnd, Text, NULL, MB_OK);
        SendMessage(g_hWnd, WM_DESTROY, 0, 0);
        return;
    }

    mu_swprintf(FileName, L"Data\\%ls\\EncTerrain%d.obj", WorldName, iMapWorld);

    iResult = OpenObjectsEnc(FileName);
    if (iMapWorld != iResult && -1 != iResult)
    {
        wchar_t Text[256];
        mu_swprintf(Text, L"%ls file corrupted.", FileName);
        g_ErrorReport.Write(Text);
        g_ErrorReport.Write(L"\r\n");
        MessageBox(g_hWnd, Text, NULL, MB_OK);
        SendMessage(g_hWnd, WM_DESTROY, 0, 0);
        return;
    }

    mu_swprintf(FileName, L"%ls\\TerrainHeight.bmp", WorldName);
    if (IsTerrainHeightExtMap(this->WorldActive) == true)
    {
        CreateTerrain(FileName, true);
    }
    else
    {
        CreateTerrain(FileName);
    }

    if (this->WorldActive == WD_200_MOBA_ARENA)
    {
        // MOBA Arena is a flat canvas built on Crywolf's terrain. A tile is blocked
        // only when it is:
        //   - on a real terrain elevation (raised ridge separating the lanes),
        //     detected by the heightmap gradient exceeding MOBA_ELEVATION_STEP;
        //   - part of the exterior void (near-zero terrain height, flood-filled
        //     inward from the map edges) -> this is the organic map border;
        //   - inside the hard outer ring (failsafe so nobody reaches the array edge).
        // Every baked wall / rock / fortress attribute is otherwise dropped; the
        // safezone bit is kept. Runs after CreateTerrain so BackTerrainHeight is
        // populated. Keep the constants in sync with the server-side Terrain201.att
        // bake (openmu-aram).
        // Preferred source: the walk mask shared with the server (Data\World200\MobaWalkMask.att,
        // same file as openmu-aram Terrain201.att: 3-byte header + 256x256, 0 walk / 1 safezone / 4 wall).
        bool maskLoaded = false;
        {
            static unsigned char s_mask[TERRAIN_SIZE * TERRAIN_SIZE];
            unsigned char hdr[3];
            FILE* mfp = nullptr;
            if (_wfopen_s(&mfp, MOBA_DATA_PATH(L"MobaWalkMask.att"), L"rb") == 0 && mfp != nullptr)
            {
                if (fread(hdr, 1, 3, mfp) == 3 && hdr[1] == 255 && hdr[2] == 255
                    && fread(s_mask, 1, sizeof(s_mask), mfp) == sizeof(s_mask))
                {
                    for (int i = 0; i < TERRAIN_SIZE * TERRAIN_SIZE; ++i)
                    {
                        const WORD safe = (s_mask[i] == 1) ? TW_SAFEZONE : 0;
                        TerrainWall[i] = (s_mask[i] == 4) ? (safe | TW_NOMOVE) : safe;
                    }
                    maskLoaded = true;
                    int walls = 0;
                    for (int i = 0; i < TERRAIN_SIZE * TERRAIN_SIZE; ++i) { if (s_mask[i] == 4) ++walls; }
                    wchar_t note[160];
                    mu_swprintf(note, L"[MOBA] walk mask loaded from Data\\World200\\MobaWalkMask.att: %d wall cells, (116,134)=%d (60,135)=%d (150,135)=%d\r\n",
                        walls, s_mask[134 * 256 + 116], s_mask[135 * 256 + 60], s_mask[135 * 256 + 150]);
                    g_ErrorReport.Write(note);
                }
                fclose(mfp);
            }
            if (!maskLoaded)
            {
                g_ErrorReport.Write(L"[MOBA] MobaWalkMask.att missing or invalid: using the derived mask.\r\n");
            }
        }
        if (!maskLoaded)
        {
        const float MOBA_ELEVATION_STEP = 100.0f;
        const float MOBA_VOID_HEIGHT = 20.0f;
        const int MOBA_BORDER_RING = 5;

        static unsigned char s_isVoid[TERRAIN_SIZE * TERRAIN_SIZE];
        static int s_stack[TERRAIN_SIZE * TERRAIN_SIZE];
        memset(s_isVoid, 0, sizeof(s_isVoid));
        int sp = 0;
        for (int tx = 0; tx < TERRAIN_SIZE; ++tx)
        {
            const int topIdx = tx;
            const int botIdx = (TERRAIN_SIZE - 1) * TERRAIN_SIZE + tx;
            if (BackTerrainHeight[topIdx] < MOBA_VOID_HEIGHT && !s_isVoid[topIdx]) { s_isVoid[topIdx] = 1; s_stack[sp++] = topIdx; }
            if (BackTerrainHeight[botIdx] < MOBA_VOID_HEIGHT && !s_isVoid[botIdx]) { s_isVoid[botIdx] = 1; s_stack[sp++] = botIdx; }
        }
        for (int ty = 0; ty < TERRAIN_SIZE; ++ty)
        {
            const int leftIdx = ty * TERRAIN_SIZE;
            const int rightIdx = ty * TERRAIN_SIZE + (TERRAIN_SIZE - 1);
            if (BackTerrainHeight[leftIdx] < MOBA_VOID_HEIGHT && !s_isVoid[leftIdx]) { s_isVoid[leftIdx] = 1; s_stack[sp++] = leftIdx; }
            if (BackTerrainHeight[rightIdx] < MOBA_VOID_HEIGHT && !s_isVoid[rightIdx]) { s_isVoid[rightIdx] = 1; s_stack[sp++] = rightIdx; }
        }
        while (sp > 0)
        {
            const int idx = s_stack[--sp];
            const int cx = idx & (TERRAIN_SIZE - 1);
            const int cy = idx >> 8;
            const int nb[4] = {
                cx > 0 ? idx - 1 : -1,
                cx < TERRAIN_SIZE - 1 ? idx + 1 : -1,
                cy > 0 ? idx - TERRAIN_SIZE : -1,
                cy < TERRAIN_SIZE - 1 ? idx + TERRAIN_SIZE : -1,
            };
            for (int k = 0; k < 4; ++k)
            {
                const int n = nb[k];
                if (n >= 0 && !s_isVoid[n] && BackTerrainHeight[n] < MOBA_VOID_HEIGHT)
                {
                    s_isVoid[n] = 1;
                    s_stack[sp++] = n;
                }
            }
        }

        for (int ty = 0; ty < TERRAIN_SIZE; ++ty)
        {
            for (int tx = 0; tx < TERRAIN_SIZE; ++tx)
            {
                const int idx = ty * TERRAIN_SIZE + tx;
                const float centre = BackTerrainHeight[idx];
                float maxDelta = 0.0f;
                for (int oy = -1; oy <= 1; ++oy)
                {
                    for (int ox = -1; ox <= 1; ++ox)
                    {
                        const int nx = tx + ox;
                        const int ny = ty + oy;
                        if (nx < 0 || ny < 0 || nx >= TERRAIN_SIZE || ny >= TERRAIN_SIZE)
                        {
                            continue;
                        }

                        float d = BackTerrainHeight[ny * TERRAIN_SIZE + nx] - centre;
                        if (d < 0.0f)
                        {
                            d = -d;
                        }

                        if (d > maxDelta)
                        {
                            maxDelta = d;
                        }
                    }
                }

                const bool ring = tx < MOBA_BORDER_RING || ty < MOBA_BORDER_RING
                    || tx >= TERRAIN_SIZE - MOBA_BORDER_RING || ty >= TERRAIN_SIZE - MOBA_BORDER_RING;
                const bool block = ring || s_isVoid[idx] != 0 || maxDelta > MOBA_ELEVATION_STEP;
                const WORD safe = TerrainWall[idx] & TW_SAFEZONE;
                TerrainWall[idx] = block ? (safe | TW_NOMOVE) : safe;
            }
        }
        }

        ApplyMobaRelief();
        if (!World::Moba::IsEclipseMap())
        {
            PlaceMobaWallDecoration();
            PlaceMobaRoadGrass();
            PlaceMobaThinWallTrees();
            PlaceMobaTestModels();
        }
        PlaceMobaTotems();
        PlaceMobaFountains();
        PlaceMobaFile(MOBA_DATA_PATH(L"MobaCity.txt"));
        PlaceMobaFile(MOBA_DATA_PATH(L"MobaDecor.txt"));
    }

    if (gMapManager.InBattleCastle())
    {
        if (battleCastle::IsBattleCastleStart())
        {
            mu_swprintf(FileName, L"%ls\\TerrainLight2.jpg", WorldName);
        }
        else
        {
            mu_swprintf(FileName, L"%ls\\TerrainLight.jpg", WorldName);
        }
    }
    else
        if (this->WorldActive == WD_34CRYWOLF_1ST)
        {
            switch (CryWolfState)
            {
            case CRYWOLF_OCCUPATION_STATE_PEACE:
                mu_swprintf(FileName, L"%ls\\TerrainLight.jpg", WorldName);
                break;
            case CRYWOLF_OCCUPATION_STATE_OCCUPIED:
                mu_swprintf(FileName, L"%ls\\TerrainLight1.jpg", WorldName);
                break;
            case CRYWOLF_OCCUPATION_STATE_WAR:
                mu_swprintf(FileName, L"%ls\\TerrainLight2.jpg", WorldName);
                break;
            }
        }
        else
        {
            mu_swprintf(FileName, L"%ls\\TerrainLight.jpg", WorldName);
        }

    OpenTerrainLight(FileName);
    if (this->WorldActive == WD_200_MOBA_ARENA)
    {
        FlattenMobaBakedLight();
        CreateTerrainLight();
    }

    if (CreateWaterTerrain(this->WorldActive) == false)
    {
        mu_swprintf(FileName, L"%ls\\TileGrass01.jpg", WorldName);
        LoadBitmap(FileName, BITMAP_MAPTILE, GL_NEAREST, GL_REPEAT, false);
        mu_swprintf(FileName, L"%ls\\TileGrass02.jpg", WorldName);
        LoadBitmap(FileName, BITMAP_MAPTILE + 1, GL_NEAREST, GL_REPEAT, false);
        if (this->WorldActive == WD_51HOME_6TH_CHAR
            )
        {
            mu_swprintf(FileName, L"%ls\\AlphaTileGround01.Tga", WorldName);
            LoadBitmap(FileName, BITMAP_MAPTILE + 2, GL_NEAREST, GL_REPEAT, false);
        }
        else
        {
            mu_swprintf(FileName, L"%ls\\TileGround01.jpg", WorldName);
            LoadBitmap(FileName, BITMAP_MAPTILE + 2, GL_NEAREST, GL_REPEAT, false);
        }

        if (this->WorldActive == WD_39KANTURU_3RD)
        {
            mu_swprintf(FileName, L"%ls\\AlphaTileGround02.Tga", WorldName);
            LoadBitmap(FileName, BITMAP_MAPTILE + 3, GL_NEAREST, GL_REPEAT, false);
        }
        else
        {
            mu_swprintf(FileName, L"%ls\\TileGround02.jpg", WorldName);
            LoadBitmap(FileName, BITMAP_MAPTILE + 3, GL_NEAREST, GL_REPEAT, false);
        }
        if (gMapManager.IsCursedTemple())
        {
            mu_swprintf(FileName, L"%ls\\AlphaTileGround03.Tga", WorldName);
            LoadBitmap(FileName, BITMAP_MAPTILE + 4, GL_NEAREST, GL_REPEAT, false);
        }
        else
        {
            mu_swprintf(FileName, L"%ls\\TileGround03.jpg", WorldName);
            LoadBitmap(FileName, BITMAP_MAPTILE + 4, GL_NEAREST, GL_REPEAT, false);
        }

        mu_swprintf(FileName, L"%ls\\TileWater01.jpg", WorldName);
        LoadBitmap(FileName, BITMAP_MAPTILE + 5, GL_NEAREST, GL_REPEAT, false);
        mu_swprintf(FileName, L"%ls\\TileWood01.jpg", WorldName);
        LoadBitmap(FileName, BITMAP_MAPTILE + 6, GL_NEAREST, GL_REPEAT, false);
        mu_swprintf(FileName, L"%ls\\TileRock01.jpg", WorldName);
        LoadBitmap(FileName, BITMAP_MAPTILE + 7, GL_NEAREST, GL_REPEAT, false);
        mu_swprintf(FileName, L"%ls\\TileRock02.jpg", WorldName);
        LoadBitmap(FileName, BITMAP_MAPTILE + 8, GL_NEAREST, GL_REPEAT, false);
        mu_swprintf(FileName, L"%ls\\TileRock03.jpg", WorldName);
        LoadBitmap(FileName, BITMAP_MAPTILE + 9, GL_NEAREST, GL_REPEAT, false);

        if (this->WorldActive == WD_73NEW_LOGIN_SCENE || this->WorldActive == WD_74NEW_CHARACTER_SCENE)
        {
            mu_swprintf(FileName, L"%ls\\AlphaTile01.Tga", WorldName);
            LoadBitmap(FileName, BITMAP_MAPTILE + 10, GL_NEAREST, GL_REPEAT, false);
        }
        else
        {
            mu_swprintf(FileName, L"%ls\\TileRock04.jpg", WorldName);
            LoadBitmap(FileName, BITMAP_MAPTILE + 10, GL_NEAREST, GL_REPEAT, false);
        }

        if (IsPKField() || IsDoppelGanger2())
        {
            LoadBitmap(L"Object64\\song_lava1.jpg", BITMAP_MAPTILE + 11, GL_NEAREST, GL_REPEAT, false);
        }
        else
        {
            mu_swprintf(FileName, L"%ls\\TileRock05.jpg", WorldName);
            LoadBitmap(FileName, BITMAP_MAPTILE + 11, GL_NEAREST, GL_REPEAT, false);
        }
#ifdef ASG_ADD_MAP_KARUTAN
        if (IsKarutanMap())
        {
            mu_swprintf(FileName, L"%ls\\AlphaTile01.Tga", WorldName);
            LoadBitmap(FileName, BITMAP_MAPTILE + 12, GL_NEAREST, GL_REPEAT, false);
        }
        else
        {
#endif	// ASG_ADD_MAP_KARUTAN
            mu_swprintf(FileName, L"%ls\\TileRock06.jpg", WorldName);
            LoadBitmap(FileName, BITMAP_MAPTILE + 12, GL_NEAREST, GL_REPEAT, false);
#ifdef ASG_ADD_MAP_KARUTAN
        }
#endif	// ASG_ADD_MAP_KARUTAN
        mu_swprintf(FileName, L"%ls\\TileRock07.jpg", WorldName);
        LoadBitmap(FileName, BITMAP_MAPTILE + 13, GL_NEAREST, GL_REPEAT, false);

        for (int i = 1; i <= 16; i++)
        {
            if (i >= 10)
                mu_swprintf(FileName, L"%ls\\ExtTile%d.jpg", WorldName, i);
            else
                mu_swprintf(FileName, L"%ls\\ExtTile0%d.jpg", WorldName, i);
            LoadBitmap(FileName, BITMAP_MAPTILE + 13 + i, GL_NEAREST, GL_REPEAT, false);
        }
        if (IsPKField() || IsDoppelGanger2())
        {
            mu_swprintf(FileName, L"%ls\\TileGrass01_R.jpg", WorldName);
            LoadBitmap(FileName, BITMAP_MAPGRASS, GL_LINEAR, GL_REPEAT, false);
        }
        else
        {
            mu_swprintf(FileName, L"%ls\\TileGrass01.tga", WorldName);
            LoadBitmap(FileName, BITMAP_MAPGRASS, GL_NEAREST, GL_REPEAT, false);
        }

        mu_swprintf(FileName, L"%ls\\TileGrass02.tga", WorldName);
        LoadBitmap(FileName, BITMAP_MAPGRASS + 1, GL_NEAREST, GL_REPEAT, false);
        mu_swprintf(FileName, L"%ls\\TileGrass03.tga", WorldName);
        LoadBitmap(FileName, BITMAP_MAPGRASS + 2, GL_NEAREST, GL_REPEAT, false);

        
        mu_swprintf(FileName, L"%ls\\leaf01.tga", WorldName);
        LoadBitmap(FileName, BITMAP_LEAF1, GL_NEAREST, GL_CLAMP_TO_EDGE, false);
        mu_swprintf(FileName,(Map==0||Map==3||Map==63)? L"%ls\\leaf01.tga": L"%ls\\leaf01.jpg",WorldName);
        LoadBitmap(FileName, BITMAP_LEAF1, GL_NEAREST, GL_CLAMP_TO_EDGE, false);
        mu_swprintf(FileName, L"%ls\\leaf02.jpg", WorldName);
        LoadBitmap(FileName, BITMAP_LEAF2, GL_NEAREST, GL_CLAMP_TO_EDGE, false);

        if (M34CryWolf1st::IsCyrWolf1st() == true)
        {
            mu_swprintf(FileName, L"%ls\\rain011.tga", L"World1");
            LoadBitmap(FileName, BITMAP_RAIN, GL_NEAREST, GL_CLAMP_TO_EDGE, false);
        }
        else
        {
            mu_swprintf(FileName, L"%ls\\rain01.tga", L"World1");
            LoadBitmap(FileName, BITMAP_RAIN, GL_NEAREST, GL_CLAMP_TO_EDGE, false);
        }
        mu_swprintf(FileName, L"%ls\\rain02.tga", L"World1");
        LoadBitmap(FileName, BITMAP_RAIN_CIRCLE, GL_NEAREST, GL_CLAMP_TO_EDGE, false);
        mu_swprintf(FileName, L"%ls\\rain03.tga", L"World10");
        LoadBitmap(FileName, BITMAP_RAIN_CIRCLE + 1, GL_NEAREST, GL_CLAMP_TO_EDGE, false);

        if (IsEmpireGuardian1() || IsEmpireGuardian2() || IsEmpireGuardian3() || IsEmpireGuardian4())
        {
            mu_swprintf(FileName, L"%ls\\AlphaTile01.Tga", WorldName);
            LoadBitmap(FileName, BITMAP_MAPTILE + 10, GL_NEAREST, GL_REPEAT, false);
        }
    }

    if (iMapWorld != 74 && iMapWorld != 75)
    {
        g_pNewUIMiniMap->UnloadImages();
        g_pNewUIMiniMap->LoadImages(WorldName);
    }

    CreateTerrainVBO();
}

void CMapManager::DeleteObjects()
{
    DestroyTerrainVBO();
    for (int i = MODEL_WORLD_OBJECT; i < MAX_WORLD_OBJECTS; i++)
    {
        Models[i].Release();
    }

    for (int i = 0; i < 16; i++)
    {
        for (int j = 0; j < 16; j++)
        {
            OBJECT_BLOCK* ob = &ObjectBlock[i * 16 + j];
            OBJECT* o = ob->Tail;
            while (1)
            {
                if (o != NULL)
                {
                    OBJECT* Temp = o->Prior;
                    DeleteObject(o, ob);
                    if (Temp == NULL) break;
                    o = Temp;
                }
                else break;
            }
            ob->Head = NULL;
            ob->Tail = NULL;
        }
    }

    for (int i = BITMAP_MAPTILE; i <= BITMAP_RAIN_CIRCLE; i++)
    {
        DeleteBitmap(i);
    }

    for (int i = 0; i < MAX_SPRITES; i++)
        Sprites[i].Live = false;
    for (int i = 0; i < MAX_BOIDS; i++)
        Boids[i].Live = false;
    for (int i = 0; i < MAX_FISHS; i++)
        Fishs[i].Live = false;
    for (int i = 0; i < MAX_LEAVES; i++)
        Leaves[i].Live = false;
    for (int i = 0; i < MAX_PARTICLES; i++)
        Particles[i].Live = false;
    for (int i = 0; i < MAX_POINTS; i++)
        Points[i].Live = false;
    for (int i = 0; i < MAX_JOINTS; i++)
        Joints[i].Live = false;
    for (int i = 0; i < MAX_OPERATES; i++)
        Operates[i].Live = false;
    for (int i = 0; i < MAX_EFFECTS; i++)
        Effects[i].Live = false;
}

bool CMapManager::InChaosCastle(int iMap)
{
    if (iMap == -1)
    {
        iMap = this->WorldActive;
    }

    if ((iMap >= WD_18CHAOS_CASTLE && iMap <= WD_18CHAOS_CASTLE_END) || iMap == WD_53CAOSCASTLE_MASTER_LEVEL)
    {
        return true;
    }

    return false;
}

bool CMapManager::InBloodCastle(int iMap)
{
    if (iMap == -1)
    {
        iMap = this->WorldActive;
    }

    if ((iMap >= WD_11BLOODCASTLE1 && iMap <= WD_11BLOODCASTLE_END) || iMap == WD_52BLOODCASTLE_MASTER_LEVEL)
    {
        return true;
    }

    return false;
}

bool CMapManager::InDevilSquare()
{
    return WD_9DEVILSQUARE == this->WorldActive ? true : false;
}

bool CMapManager::InHellas(int iMap)
{
    if (iMap == -1)
    {
        iMap = this->WorldActive;
    }

    return ((iMap >= WD_24HELLAS && iMap <= WD_24HELLAS_END)
        || (iMap == WD_24HELLAS_7));
}

bool CMapManager::InHiddenHellas(int iMap)
{
    if (iMap == -1)
    {
        iMap = this->WorldActive;
    }

    return iMap == WD_24HELLAS_7;
}

bool CMapManager::IsPKField()
{
    return (this->WorldActive == WD_63PK_FIELD) ? true : false;
}

bool CMapManager::IsCursedTemple()
{
    return (this->WorldActive >= WD_45CURSEDTEMPLE_LV1 && this->WorldActive <= WD_45CURSEDTEMPLE_LV6) ? true : false;
}

bool CMapManager::IsEmpireGuardian1()
{
    return (this->WorldActive == WD_69EMPIREGUARDIAN1) ? true : false;
}

bool CMapManager::IsEmpireGuardian2()
{
    return (this->WorldActive == WD_70EMPIREGUARDIAN2) ? true : false;
}

bool CMapManager::IsEmpireGuardian3()
{
    return (this->WorldActive == WD_71EMPIREGUARDIAN3) ? true : false;
}

bool CMapManager::IsEmpireGuardian4()
{
    if (this->WorldActive == WD_72EMPIREGUARDIAN4 || this->WorldActive == WD_73NEW_LOGIN_SCENE || this->WorldActive == WD_74NEW_CHARACTER_SCENE)
    {
        return true;
    }
    return false;
}

bool CMapManager::IsEmpireGuardian()
{
    if (this->IsEmpireGuardian1() == false &&
        this->IsEmpireGuardian2() == false &&
        this->IsEmpireGuardian3() == false &&
        this->IsEmpireGuardian4() == false)
    {
        return false;
    }

    return true;
}

bool CMapManager::InBattleCastle(int iMap)
{
    if (iMap == -1)
    {
        iMap = this->WorldActive;
    }

    return (iMap == WD_30BATTLECASTLE) ? true : false;
}

const wchar_t* CMapManager::GetMapName(int iMap)
{
    if (iMap == WD_200_MOBA_ARENA)
    {
        return L"Eclipse Arena";
    }

    if (iMap == WD_34CRYWOLF_1ST)
    {
        return(I18N::Game::CrywolfFortress);
    }
    else if (iMap == WD_33AIDA)
    {
        return(I18N::Game::Aida);
    }
    else if (iMap == WD_37KANTURU_1ST)
    {
        return(I18N::Game::Kanturu);
    }
    else if (iMap == WD_38KANTURU_2ND)
    {
        return(I18N::Game::Kanturu3);
    }
    else if (iMap == WD_39KANTURU_3RD)
    {
        return(I18N::Game::RefineryTower);
    }
    else if (iMap == WD_40AREA_FOR_GM)
    {
        return(I18N::Game::GMSummonZone);
    }
    else if (iMap == WD_51HOME_6TH_CHAR)
    {
        return(I18N::Game::Elveland);
    }
    else if (iMap == WD_57ICECITY)
    {
        return(I18N::Game::LaCleon);
    }
    else if (iMap == WD_58ICECITY_BOSS)
    {
        return(I18N::Game::Hatchery);
    }

    if (gMapManager.InBattleCastle(iMap) == true)
    {
        return (I18N::Game::ValleyOfLoren);
    }
    if (iMap == WD_31HUNTING_GROUND)
    {
        return (I18N::Game::LandOfTrials);
    }
    if (InChaosCastle(iMap) == true)
    {
        return (I18N::Game::ChaosCastle);
    }
    if (InHellas(iMap) == true)
    {
        if (InHiddenHellas(iMap) == true)
            return (I18N::Game::LostKalima);
        return (I18N::Game::Kalima);
    }
    if (InBloodCastle(iMap) == true)
    {
        return (I18N::Game::BloodCastle);
    }
    if (iMap == WD_10HEAVEN)
    {
        return (I18N::Game::Lookup(55 + iMap - WD_10HEAVEN));
    }
    if (iMap == 32)
    {
        return (I18N::Game::DevilSquare);
    }
    if (SEASON3A::CGM3rdChangeUp::Instance().IsBalgasBarrackMap())
        return I18N::Game::BalgassBarrack;
    else if (SEASON3A::CGM3rdChangeUp::Instance().IsBalgasRefugeMap())
        return I18N::Game::BalgassRestingPlace;
    if (this->IsCursedTemple())
    {
        return (I18N::Game::IllusionTemple);
    }
    if (iMap == WD_51HOME_6TH_CHAR)
    {
        return (I18N::Game::Elveland);
    }
    if (iMap == WD_56MAP_SWAMP_OF_QUIET)
    {
        return (I18N::Game::SwampOfPeace);
    }
    if (iMap == WD_62SANTA_TOWN)
    {
        return (I18N::Game::SantaSVillage);
    }
    if (iMap == WD_64DUELARENA)
    {
        return (I18N::Game::Colosseum);
    }
    if (iMap == WD_63PK_FIELD)
    {
        return (I18N::Game::Vulcanus);
    }
    if (iMap == WD_65DOPPLEGANGER1)
    {
        return (I18N::Game::Doppelganger);
    }
    if (iMap == WD_66DOPPLEGANGER2)
    {
        return (I18N::Game::Doppelganger);
    }
    if (iMap == WD_67DOPPLEGANGER3)
    {
        return (I18N::Game::Doppelganger);
    }
    if (iMap == WD_68DOPPLEGANGER4)
    {
        return (I18N::Game::Doppelganger);
    }
    if (iMap == WD_69EMPIREGUARDIAN1)
    {
        return (I18N::Game::Varka);
    }
    if (iMap == WD_70EMPIREGUARDIAN2)
    {
        return (I18N::Game::Varka);
    }
    if (iMap == WD_71EMPIREGUARDIAN3)
    {
        return (I18N::Game::Varka);
    }
    if (iMap == WD_72EMPIREGUARDIAN4)
    {
        return (I18N::Game::Varka);
    }
    if (iMap == WD_79UNITEDMARKETPLACE)
    {
        return (I18N::Game::LorenMarket);
    }
    if (iMap == WD_80KARUTAN1 || iMap == WD_81KARUTAN2)
    {
        return (I18N::Game::Karutan);
    }
    return (I18N::Game::Lookup(30 + iMap));
}
