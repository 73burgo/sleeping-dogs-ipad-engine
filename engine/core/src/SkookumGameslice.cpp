// Generated metadata tables + parser. Tables were produced
// 24.12.2026 by an offline script reading the user's own
// Global.big (metagame XML entry 406 + Skookum literal scan);
// only names/keys/indices, no proprietary text or assets.
// Regenerate by re-running that audit, do not hand-edit rows.

#include "sdie/SkookumGameslice.hpp"
#include "sdie/StoryMissions.hpp"

#include <cstring>

namespace sdie::skookum {
namespace {

std::uint32_t readU32(const std::uint8_t* data, std::size_t offset) {
    return static_cast<std::uint32_t>(data[offset]) |
           (static_cast<std::uint32_t>(data[offset + 1]) << 8U) |
           (static_cast<std::uint32_t>(data[offset + 2]) << 16U) |
           (static_cast<std::uint32_t>(data[offset + 3]) << 24U);
}

const char* const kDefChildren0[] = {"E_DS_1"};
const char* const kDefRequires0[] = {nullptr};
const char* const kDefChildren1[] = {"Race_Start_Pendrew", "Race_Start_Street_Race"};
const char* const kDefRequires1[] = {"RacerCaseUnlocker"};
const char* const kDefChildren2[] = {"R_21_Trace", "R_22_HQ", "R_23_Plant", "R_24_Follow", "R_25_Call"};
const char* const kDefRequires2[] = {"TextPreHS2"};
const char* const kDefChildren3[] = {"R_31_Text", "R_32_Find", "R_33_Question", "R_34_Photo", "R_41_Find", "R_42_Race", "C_R_Close"};
const char* const kDefRequires3[] = {"M_CK3"};
const char* const kDefChildren4[] = {"KN_Start_Pendrew"};
const char* const kDefRequires4[] = {"E_IlyanaCall"};
const char* const kDefChildren5[] = {"KC1_1", "KC1_2", "KC1_3", "KC1_4", "KC1_5"};
const char* const kDefRequires5[] = {"C_KN_Start"};
const char* const kDefChildren6[] = {"KC2_1", "KC2_2", "KC2_3", "KC2_4", "KC2_5", "KC2_6"};
const char* const kDefRequires6[] = {"C_KN1"};
const char* const kDefChildren7[] = {"KC3_1", "KC3_2", "KC3_3", "KC3_4", "KC3_5", "KC3_5b", "KC3_6", "KC3_7", "C_KN_Close"};
const char* const kDefRequires7[] = {"C_KN2"};
const char* const kDefChildren8[] = {nullptr};
const char* const kDefRequires8[] = {"E_OutToOpenWorld"};
const char* const kDefChildren9[] = {"PS_11_Pickup", "PS_12_Favor", "PS_13_Deal"};
const char* const kDefRequires9[] = {"C_PS_Start"};
const char* const kDefChildren10[] = {"PS_20_Goto", "PS_21_Rumble", "PS_22_Hack", "PS_23_Safehouse", "PS_24_Spycam", "PS_25_Teng"};
const char* const kDefRequires10[] = {"TextPrePS2"};
const char* const kDefChildren11[] = {"PS_30_Follow", "PS_30_Follow2", "PS_31_Photo", "PS_32_Chase", "PS_33_HQ", "C_PS_Close"};
const char* const kDefRequires11[] = {"TextPrePS3"};
const char* const kDefChildren12[] = {"SK_Start_Pendrew"};
const char* const kDefRequires12[] = {"M_TGA"};
const char* const kDefChildren13[] = {"SK_11_Find", "SK_12_Photo", "SK_13_Snitch"};
const char* const kDefRequires13[] = {"C_SK_Start"};
const char* const kDefChildren14[] = {"SK_21_Hospital", "SK_22_Hack", "SK_23_Bug", "SK_24_Leave"};
const char* const kDefRequires14[] = {"C_SK1"};
const char* const kDefChildren15[] = {"SK_40_Teng", "SK_41_Find", "SK_42_Stop", "SK_43_Capture", "C_SK_Close"};
const char* const kDefRequires15[] = {"C_SK2"};
const char* const kDefChildren16[] = {"TE_0_NIS_DEMO", "TE_1_Meeting_DEMO", "TE_2_Living_Room_DEMO", "TE_3_Gunmen_DEMO", "TE_3B_Shotgun_DEMO", "TE_4_Amenities_DEMO", "TE_4_Pool_DEMO", "TE_5_Enforcer_DEMO", "TE_5B_MrTong_DEMO", "TE_6_Find_BSL_DEMO"};
const char* const kDefRequires16[] = {nullptr};
const char* const kDefChildren17[] = {"FG_2_Highway_DEMO", "FG_3_Race_DEMO", "FG_4_Drop_DEMO"};
const char* const kDefRequires17[] = {nullptr};
const char* const kDefChildren18[] = {nullptr};
const char* const kDefRequires18[] = {nullptr};
const char* const kDefChildren19[] = {nullptr};
const char* const kDefRequires19[] = {nullptr};
const char* const kDefChildren20[] = {"P_CopChaseInProgress"};
const char* const kDefRequires20[] = {"M_WTHK"};
const char* const kDefChildren21[] = {"Election"};
const char* const kDefRequires21[] = {nullptr};
const char* const kDefChildren22[] = {"E_GDC_1"};
const char* const kDefRequires22[] = {nullptr};
const char* const kDefChildren23[] = {"CO_01_StealTanker", "CO_02_DriveToElection", "CO_03_ElectionBattle01", "CO_04_ElectionBattle02", "CO_05_RailShooter01", "CO_06_RailDriver", "CO_07_RailShooter02", "CO_08_Finale"};
const char* const kDefRequires23[] = {nullptr};
const char* const kDefChildren24[] = {"MPM_Game"};
const char* const kDefRequires24[] = {nullptr};
const char* const kDefChildren25[] = {"MPG_Game"};
const char* const kDefRequires25[] = {nullptr};
const char* const kDefChildren26[] = {"MPR_Game"};
const char* const kDefRequires26[] = {nullptr};
const char* const kDefChildren27[] = {"MPTW_Game"};
const char* const kDefRequires27[] = {nullptr};
const char* const kDefChildren28[] = {"AM1", "AM2", "AM3"};
const char* const kDefRequires28[] = {"C_PS2"};
const char* const kDefChildren29[] = {"CSCH0", "CSCH1"};
const char* const kDefRequires29[] = {"M_AM"};
const char* const kDefChildren30[] = {"BA_1_PhoneCall", "BA_1b_Drive", "BA_2a_Hangout", "BA_2_FirstFight", "BA_2_Interrogate", "BA_3a_PhoneTrace", "BA_3b_Store", "BA_3_Chase", "BA_4_ThirdFight", "BA_4a_Docks", "BA_5_BoatFight", "BA_5_Dig", "BA_6_RideHome"};
const char* const kDefRequires30[] = {"M_CD"};
const char* const kDefChildren31[] = {"BBC1", "BBC2", "BBC3", "BBC3a", "BBC4", "BBC5"};
const char* const kDefRequires31[] = {"M_AM", "C_PS2", "M_MB"};
const char* const kDefChildren32[] = {"BL_0_NIS", "BL_1_GoToHome", "BL_1B_Apartment", "BL_2_EnterHome", "BL_3_Checkpoint", "BL_3A_Smash", "BL_3B_Steal", "BL_3C_Clock", "BL_3D_Piano", "BL_3E_Hide", "BL_4_ExitHome", "BL_5_LeaveCommunity"};
const char* const kDefRequires32[] = {"FastGirlsSafehouse"};
const char* const kDefChildren33[] = {"BSL_1_ParkingLot", "BSL_2_GoToOffice", "BSL_3_CompoundFight", "BSL_4_DockFight", "BSL_5_RestaurantFight", "BSL_6_Chase", "BSL_7_Boat", "BSL_8_Barge", "BSL_9_Credits"};
const char* const kDefRequires33[] = {"M_DTBSL"};
const char* const kDefChildren34[] = {"BTB_1_Intro", "BTB_4_Go_Shop", "BTB_6_Go_Take", "BTB_7_Take", "BTB_7a_Go_Pick", "BTB_7b_Pick", "BTB_7c_Return", "BTB_7d_Cops", "BTB_8_Go_Deliver"};
const char* const kDefRequires34[] = {"M_CK2"};
const char* const kDefChildren35[] = {"CalibrationChild"};
const char* const kDefRequires35[] = {nullptr};
const char* const kDefChildren36[] = {"CD_1_Drive", "CD_2_ChopShop", "CD_2B_DriveToKoi", "CD_3_Restaurant", "CD_3B_InsideTheKoi", "CD_4_BackAlley", "CD_5_Walkway", "CD_6_Escape"};
const char* const kDefRequires36[] = {"TextPreCD"};
const char* const kDefChildren37[] = {"DTBSL_1_Drive"};
const char* const kDefRequires37[] = {"M_TE"};
const char* const kDefChildren38[] = {"FG_1_Girls", "FG_1_Pickup", "FG_2_Highway", "FG_3_Race", "FG_4_Drop"};
const char* const kDefRequires38[] = {"M_IV"};
const char* const kDefChildren39[] = {"FK1", "FK2", "FK4", "FK5", "FK6", "FK7", "FK8"};
const char* const kDefRequires39[] = {"M_TGA", "M_MCR"};
const char* const kDefChildren40[] = {"FU1_Intro", "FU2_Drive", "FU3_Drive2", "FU5_Shootout", "FU6_River", "FU7_Shootout2", "FU8_ParkingLot"};
const char* const kDefRequires40[] = {"E_RaymondFuneralCall"};
const char* const kDefChildren41[] = {"GU0", "GU1", "GU2", "GU3", "GU4"};
const char* const kDefRequires41[] = {"M_WTHK"};
const char* const kDefChildren42[] = {"HS0", "HS1", "HS2", "HS3", "HS3b", "HS4", "HS4b", "HS5", "HS6"};
const char* const kDefRequires42[] = {"TextPreTBM"};
const char* const kDefChildren43[] = {"IN_0_Intro", "IN_1_Meet_Jackie", "IN_1B_Massage", "IN_2_Locate_Traitor", "IN_2B_Fight_Traitor", "IN_3_Drive_To_Temple"};
const char* const kDefRequires43[] = {"TextPreIN"};
const char* const kDefChildren44[] = {"IV_1_Pickup", "IV_2_DriveToBar", "IV_3_EnterBar", "IV_4_Girl1", "IV_4_Girl2", "IV_4_Girl3", "IV_5_Sing", "IV_6_Photo", "IV_7_LeaveBar", "IV_8_ParkingLotFight", "IV_9_Hotel"};
const char* const kDefRequires44[] = {"TextPreIV"};
const char* const kDefChildren45[] = {"JA_2_Drive_1", "JA_3_Drive_2", "JA_4_Sneak", "JA_5_Drive_3", "JA_6_Search", "JA_7_Catch", "JA_8_Drive_4"};
const char* const kDefRequires45[] = {"M_CK5"};
const char* const kDefChildren46[] = {"MB_1_Meet", "MB_3_BusStopB", "MB_3_BusStopC", "MB_4_LastStop", "MB_5_Chase", "MB_6_DropOff", "MB_7_Ambush", "MB_8_DropOff"};
const char* const kDefRequires46[] = {"M_SU"};
const char* const kDefChildren47[] = {"MCR1", "MCR1a", "MCR1b", "MCR2", "MCR2a", "MCR2b", "MCR2c", "MCR2d", "MCR3", "MCR4", "MCR5"};
const char* const kDefRequires47[] = {"C_R4"};
const char* const kDefChildren48[] = {"NMC_1_Intro", "NMC_1a_FindMing", "NMC_2_Chase", "NMC_2a_Chase", "NMC_2b_Chase", "NMC_3_Fight"};
const char* const kDefRequires48[] = {"M_VE"};
const char* const kDefChildren49[] = {"PB_1_NotPing", "PB_2_ThiefChase", "PB_3_GotoRestaurant", "PB_4_SneakIn", "PB_5_PlantBug", "PB_6_ExitRestaurant"};
const char* const kDefRequires49[] = {"TextPrePB"};
const char* const kDefChildren50[] = {"GDC_SS_1_Winston", "GDC_SS_2_Drive", "GDC_SS_3_1stF", "GDC_SS_4_2ndF", "GDC_SS_5_Raid", "GDC_SS_7_Escape"};
const char* const kDefRequires50[] = {"TextPostPB"};
const char* const kDefChildren51[] = {"STARTER_1"};
const char* const kDefRequires51[] = {nullptr};
const char* const kDefChildren52[] = {"SU1", "SU2", "SU3", "SU4", "SU5"};
const char* const kDefRequires52[] = {"E_OutToOpenWorld"};
const char* const kDefChildren53[] = {"TBH_1_Intro", "TBH_1A_Drive", "TBH_1B_Doorman", "TBH_1C_Entry", "TBH_2_Bugging", "TBH_2A_Bugging", "TBH_3_Driving", "TBH_4_Social"};
const char* const kDefRequires53[] = {"E_BrokenNoseCall"};
const char* const kDefChildren54[] = {"TE_0_NIS", "TE_1_Meeting", "TE_2_Living_Room", "TE_3_Gunmen", "TE_3B_Shotgun", "TE_4_Amenities", "TE_4_Pool", "TE_5_Enforcer", "TE_5B_MrTong"};
const char* const kDefRequires54[] = {"TextPreTE"};
const char* const kDefChildren55[] = {"TG1_Meet_Tiffan", "TG2_Call_Raymond", "TG3_Shoot_Gun", "TG4_Leave"};
const char* const kDefRequires55[] = {"TextPreTiffanysGun"};
const char* const kDefChildren56[] = {"TGA_1_Intro", "TGA_2_GoToTopGlamour", "TGA_3_ChaseVan", "TGA_4_Escape"};
const char* const kDefRequires56[] = {"TextPreTG"};
const char* const kDefChildren57[] = {"TNB_1_Meeting", "TNB_2_Brawl", "TNB_3_Chase", "TNB_4_Capture", "TNB_5_Freerun", "TNB_5_PonytailFight", "TNB_6_Copescape"};
const char* const kDefRequires57[] = {"C_R4"};
const char* const kDefChildren58[] = {"UP0", "UP1", "UP1b", "UP2", "UP3", "UP4"};
const char* const kDefRequires58[] = {"SweatshopSleep"};
const char* const kDefChildren59[] = {"VE1", "VE2", "VE2a", "VE2c", "VE2d", "VE2f", "VE2g", "VE3", "VE3_Fight", "VE_4_GoToKitchen"};
const char* const kDefRequires59[] = {"M_GU"};
const char* const kDefChildren60[] = {"WED_0_Tux", "WED_1_Intro", "WED_2_Fetch", "WED_3_RescueA", "WED_3B_FindPo", "WED_4_RescueB", "WED_5_EscortA", "WED_6_EscortB"};
const char* const kDefRequires60[] = {"R_NP_03", "M_BTB"};
const char* const kDefChildren61[] = {"WTHK_1_Intro", "WTHK_2_Movement_Tutorial", "WTHK_3_First_Action", "WTHK_4_After_Crash", "WTHK_5_Final_Attempt"};
const char* const kDefRequires61[] = {"M_STARTER"};
const char* const kDefChildren62[] = {"SnitchScene_01"};
const char* const kDefRequires62[] = {"TextPreSnitch"};
const char* const kDefChildren63[] = {"CK1_1"};
const char* const kDefRequires63[] = {"M_BBC"};
const char* const kDefChildren64[] = {"CK2_1"};
const char* const kDefRequires64[] = {"M_UP"};
const char* const kDefChildren65[] = {"CK3_1"};
const char* const kDefRequires65[] = {"M_WED"};
const char* const kDefChildren66[] = {"CK4_1"};
const char* const kDefRequires66[] = {"M_TBH"};
const char* const kDefChildren67[] = {"CK5_1"};
const char* const kDefRequires67[] = {"M_IN"};
const char* const kDefChildren68[] = {"Safehouse_Tutorial"};
const char* const kDefRequires68[] = {nullptr};
const char* const kDefChildren69[] = {"CU_Screen"};
const char* const kDefRequires69[] = {nullptr};
const char* const kDefChildren70[] = {"TU_Screen"};
const char* const kDefRequires70[] = {nullptr};
const char* const kDefChildren71[] = {"OutToOpenWorld_1"};
const char* const kDefRequires71[] = {"M_NMC"};
const char* const kDefChildren72[] = {nullptr};
const char* const kDefRequires72[] = {"M_JA"};
const char* const kDefChildren73[] = {nullptr};
const char* const kDefRequires73[] = {"M_FK"};
const char* const kDefChildren74[] = {nullptr};
const char* const kDefRequires74[] = {"M_FG"};
const char* const kDefChildren75[] = {nullptr};
const char* const kDefRequires75[] = {"M_SS", "C_R2"};
const char* const kDefChildren76[] = {nullptr};
const char* const kDefRequires76[] = {"M_FU"};
const char* const kDefChildren77[] = {nullptr};
const char* const kDefRequires77[] = {nullptr};
const char* const kDefChildren78[] = {nullptr};
const char* const kDefRequires78[] = {"M_BA"};
const char* const kDefChildren79[] = {nullptr};
const char* const kDefRequires79[] = {"M_HS"};
const char* const kDefChildren80[] = {nullptr};
const char* const kDefRequires80[] = {nullptr};
const char* const kDefChildren81[] = {"TNB_1_Meeting_Demo", "TNB_2_Brawl_Demo", "TNB_3_Chase_Demo", "TNB_4_Capture_Demo"};
const char* const kDefRequires81[] = {nullptr};
// RP_M_SU: replay variant of M_SU found in the FINAL RESET
// re-audit (83rd <mission> in entry 406, previously missed;
// plaintext title not stored, no dependency-graph item, Skookum
// entry not separately identified -- M_SU binary is entry 860).
const char* const kDefChildren82[] = {"SU1", "SU2", "SU3", "SU4", "SU5", "SU6"};
const char* const kDefRequires82[] = {nullptr};
const MissionDefinition kDefinitions[] = {
    {"E_DS", "DemoStart", "$SGTITLE_DEMO_START", kDefChildren0, 1, kDefRequires0, 0, -1, 0u, 0u, 0x00000000u, "Locations-E_DS", ""},
    {"C_R_Start", "RaceStartCase", "$SGTITLE_RACE_CASE_START", kDefChildren1, 2, kDefRequires1, 1, 658, 4u, 20342u, 0x833896EAu, "Locations-C_R_Start", ""},
    {"C_R2", "R2Case", "$SGTITLE_HOTSHOT_LEAD_2", kDefChildren2, 5, kDefRequires2, 1, 1015, 7u, 32097u, 0xAE833EA2u, "Locations-C_Race2_spawn", ""},
    {"C_R4", "R4Case", "$SGTITLE_HOTSHOT_LEAD_4", kDefChildren3, 7, kDefRequires3, 1, 295, 8u, 62839u, 0xB4057310u, "Locations-C_Race3_spawn", ""},
    {"C_KN_Start", "KNStartCase", "$SGTITLE_KIDNAPPER_START", kDefChildren4, 1, kDefRequires4, 1, -1, 0u, 0u, 0x00000000u, "Locations-C_R_Start", ""},
    {"C_KN1", "KL1Case", "$SGTITLE_KIDNAPPER_1", kDefChildren5, 5, kDefRequires5, 1, -1, 0u, 0u, 0x00000000u, "Locations-C_K1_Spawn", "EndLocations-C_KN1"},
    {"C_KN2", "KL2Case", "$SGTITLE_KIDNAPPER_2", kDefChildren6, 6, kDefRequires6, 1, -1, 0u, 0u, 0x00000000u, "Locations-C_K2_Spawn", "EndLocations-C_KN2"},
    {"C_KN3", "KL3Case", "$SGTITLE_KIDNAPPER_3", kDefChildren7, 9, kDefRequires7, 1, -1, 0u, 0u, 0x00000000u, "Locations-C_K3_Spawn", "EndLocations-C_KN3"},
    {"C_PS_Start", "PSStartCase", "$SGTITLE_POPSTAR_START", kDefChildren8, 0, kDefRequires8, 1, 183, 2u, 793u, 0x4663F959u, "Locations-open_world_spawn", ""},
    {"C_PS1", "PS1Case", "$SGTITLE_POPSTAR_1", kDefChildren9, 3, kDefRequires9, 1, 723, 5u, 40680u, 0xF26CE06Du, "Locations-C_PS1_Spawn", ""},
    {"C_PS2", "PS2Case", "$SGTITLE_POPSTAR_2", kDefChildren10, 6, kDefRequires10, 1, 414, 8u, 11936u, 0xFF2FC6B4u, "Locations-C_PS2_Spawn", ""},
    {"C_PS3", "PS3Case", "$SGTITLE_POPSTAR_3", kDefChildren11, 6, kDefRequires11, 1, 711, 7u, 53959u, 0xFBEEDB03u, "Locations-C_PS3_Spawn", ""},
    {"C_SK_Start", "SKStartCase", "$SGTITLE_SERIAL_KILLER_START", kDefChildren12, 1, kDefRequires12, 1, -1, 0u, 0u, 0x00000000u, "Locations-C_SK_Start", ""},
    {"C_SK1", "SK1Case", "$SGTITLE_SERIAL_KILLER_1", kDefChildren13, 3, kDefRequires13, 1, -1, 0u, 0u, 0x00000000u, "Locations-C_SK1_1_Spawn", ""},
    {"C_SK2", "SK2Case", "$SGTITLE_SERIAL_KILLER_2", kDefChildren14, 4, kDefRequires14, 1, -1, 0u, 0u, 0x00000000u, "Locations-C_SK2_1_Spawn", ""},
    {"C_SK3", "SK3Case", "$SGTITLE_SERIAL_KILLER_3", kDefChildren15, 5, kDefRequires15, 1, -1, 0u, 0u, 0x00000000u, "Locations-C_SK3_1_Spawn", ""},
    {"M_TE_DEMO", "TEMission", "$SGTITLE_MR_TONG", kDefChildren16, 10, kDefRequires16, 0, -1, 0u, 0u, 0x00000000u, "Locations-TEMissionStart", "EndLocations-M_TE"},
    {"M_FG_DEMO", "FGMission", "$SGTITLE_FAST_GIRLS", kDefChildren17, 3, kDefRequires17, 0, -1, 0u, 0u, 0x00000000u, "Locations-FG_spawn", "EndLocations-M_FG"},
    {"DemoHandsOnNMC", "DemoHandsOnNMC", "$SGTITLE_HANDS_ON_NMC", kDefChildren18, 0, kDefRequires18, 0, -1, 0u, 0u, 0x00000000u, "ProgressionTriggers_Missions-DemoHandsOnNMC", ""},
    {"DemoHandsOnTE", "DemoHandsOnTE", "$SGTITLE_HANDS_ON_TE", kDefChildren19, 0, kDefRequires19, 0, -1, 0u, 0u, 0x00000000u, "ProgressionTriggers_Missions-DemoHandsOnTE", ""},
    {"P_CopChase", "P_CopChaseContainer", "$SGTITLE_COP_CHASE_CONDIS", kDefChildren20, 1, kDefRequires20, 1, -1, 0u, 0u, 0x00000000u, "", ""},
    {"M_TEC", "TECMission", "$SGTITLE_THE_ELECTION_CALL", kDefChildren21, 1, kDefRequires21, 0, -1, 0u, 0u, 0x00000000u, "", ""},
    {"E_GDC", "GDCDemo", "$SGTITLE_GDC_DEMO_START", kDefChildren22, 1, kDefRequires22, 0, -1, 0u, 0u, 0x00000000u, "Restore-sf2", ""},
    {"M_CO", "COMission", "$SGTITLE_CONFRONTATION", kDefChildren23, 8, kDefRequires23, 0, -1, 0u, 0u, 0x00000000u, "COMission-Restore_00", "EndLocations-M_CO"},
    {"MPMelee", "MPMMission", "$SGTITLE_MP_MELEE", kDefChildren24, 1, kDefRequires24, 0, -1, 0u, 0u, 0x00000000u, "Locations-MPM_Spawn", ""},
    {"MPGunfight", "MPGMission", "$SGTITLE_MP_GUNFIGHT", kDefChildren25, 1, kDefRequires25, 0, -1, 0u, 0u, 0x00000000u, "Locations-MPG_Spawn", ""},
    {"MPRace", "MPRMission", "$SGTITLE_MP_RACE_MISSION", kDefChildren26, 1, kDefRequires26, 0, -1, 0u, 0u, 0x00000000u, "", ""},
    {"MPTriadWar", "MPTWMission", "$SGTITLE_MP_TRIAD_WAR", kDefChildren27, 1, kDefRequires27, 0, -1, 0u, 0u, 0x00000000u, "", ""},
    {"M_AM", "AMMission", "$SGTITLE_AMANDA", kDefChildren28, 3, kDefRequires28, 1, 380, 5u, 56427u, 0xF07291BBu, "Locations-Safehouse_Exit", "EndLocations-M_MAS"},
    {"M_CSCH", "CSCHMission", "$SGTITLE_MARTIAL_ARTS_SCHOOL", kDefChildren29, 2, kDefRequires29, 1, -1, 0u, 0u, 0x00000000u, "Locations-MMA_Class", ""},
    {"M_BA", "BAMission", "$SGTITLE_BURIED_ALIVE", kDefChildren30, 13, kDefRequires30, 1, 547, 15u, 84852u, 0x5F8EF321u, "Locations-BA_Spawn", "EndLocations-M_BA"},
    {"M_BBC", "BBCMission", "$SGTITLE_BAM_BAM_CLUB", kDefChildren31, 6, kDefRequires31, 3, 623, 8u, 53749u, 0xBD42F12Au, "Locations-BBC_spawn", "EndLocations-M_BBC"},
    {"M_BL", "BLMission", "$SGTITLE_BAD_LUCK", kDefChildren32, 12, kDefRequires32, 1, 1087, 14u, 105018u, 0x9B74DD32u, "Locations-BL_Spawn", "Locations-BL_Spawn"},
    {"M_BSL", "BSLMission", "$SGTITLE_BIG_SMILE_LEE", kDefChildren33, 9, kDefRequires33, 1, 1037, 11u, 85913u, 0x5EB8FA5Au, "Locations-BSL_Start", "EndLocations-M_BSL"},
    {"M_BTB", "BTBMission", "$SGTITLE_BRIDE_TO_BE", kDefChildren34, 9, kDefRequires34, 1, 1062, 11u, 88191u, 0x6E2DCC2Fu, "Locations-BTB_Spawn", "EndLocations-M_BTB"},
    {"M_CALIBRATE", "CalibrationMission", "", kDefChildren35, 1, kDefRequires35, 0, -1, 0u, 0u, 0x00000000u, "Locations-open_world_spawn", ""},
    {"M_CD", "M_CDMission", "$SGTITLE_CIVIL_DISCORD", kDefChildren36, 8, kDefRequires36, 1, 494, 10u, 81913u, 0x58C32DE5u, "Locations-CivilDiscord_ChopShop", "EndLocations-M_CD"},
    {"M_DTBSL", "DTBSLMission", "$SGTITLE_DRIVE_TO_BIGSMILELEE", kDefChildren37, 1, kDefRequires37, 1, 85, 3u, 8814u, 0x9D0E8E03u, "Locations-M_GTBSL_Start", "EndLocations-M_BSL"},
    {"M_FG", "FGMission", "$SGTITLE_FAST_GIRLS", kDefChildren38, 5, kDefRequires38, 1, 1052, 9u, 54781u, 0x8E5D1258u, "Locations-FG_spawn", "EndLocations-M_FG"},
    {"M_FK", "FKMission", "$SGTITLE_FINAL_KILL", kDefChildren39, 7, kDefRequires39, 2, 882, 9u, 70945u, 0xD2889B1Bu, "Locations-FK_Spawn", "EndLocations-M_FK"},
    {"M_FU", "FUMission", "$SGTITLE_THE_FUNERAL", kDefChildren40, 7, kDefRequires40, 1, 816, 9u, 60568u, 0xDF2A9AD9u, "Locations-FUMission-Spawn", "EndLocations-M_FU"},
    {"M_GU", "GUMission", "$SGTITLE_GOING_UNDER", kDefChildren41, 5, kDefRequires41, 1, 149, 7u, 55158u, 0x0FA67FB2u, "Locations-GU_spawn", ""},
    {"M_HS", "HSMission", "$SGTITLE_HOSPITAL_SHOOTOUT", kDefChildren42, 9, kDefRequires42, 1, 215, 11u, 60282u, 0xE9AD323Fu, "Locations-mkrHSMissionStart", "EndLocations-M_HS"},
    {"M_IN", "INMission", "$SGTITLE_INITIATION", kDefChildren43, 6, kDefRequires43, 1, 875, 8u, 34735u, 0x252DA9D9u, "Locations-Hospital", "EndLocations-M_IN"},
    {"M_IV", "IVMission", "$SGTITLE_IMPORTANT_VISITOR", kDefChildren44, 11, kDefRequires44, 1, 16, 13u, 67493u, 0x631422BDu, "Locations-IV_spawn", "EndLocations-M_IV"},
    {"M_JA", "JAMission", "$SGTITLE_JACKIE_ARRESTED", kDefChildren45, 7, kDefRequires45, 1, 668, 9u, 73607u, 0x67731B55u, "Locations-JA_spawn", "EndLocations-M_JA"},
    {"M_MB", "MBMission", "$SGTITLE_MINI_BUS", kDefChildren46, 8, kDefRequires46, 1, 1139, 10u, 70318u, 0xFCE09DF3u, "Locations-MB_spawn", "EndLocations-M_MB"},
    {"M_MCR", "MCRMission", "$SGTITLE_MRS_CHUS_REVENGE", kDefChildren47, 11, kDefRequires47, 1, 934, 13u, 79805u, 0xEB60F9F1u, "Locations-MCR_Spawn", "EndLocations-M_MCR"},
    {"M_NMC", "NMCMission", "$SGTITLE_NIGHT_MARKET_CHASE", kDefChildren48, 6, kDefRequires48, 1, 220, 8u, 69870u, 0xA10EC3DCu, "Locations-NMC_spawn", "EndLocations-M_NMC"},
    {"M_PB", "PBMission", "$SGTITLE_PENDREWS_BUGS", kDefChildren49, 6, kDefRequires49, 1, 665, 8u, 51665u, 0x7377B691u, "Locations-RTNC_spawn", ""},
    {"M_SS", "GDCSSMission", "$SGTITLE_SWEATSHOP", kDefChildren50, 6, kDefRequires50, 1, 173, 8u, 87241u, 0xD71F82D8u, "ProgressionTriggers_Missions-GDCSSMission", "EndLocations-M_SS"},
    {"M_STARTER", "StarterMission", "$SGTITLE_WELCOME_TO_HONG_KONG", kDefChildren51, 1, kDefRequires51, 0, -1, 0u, 0u, 0x00000000u, "Locations-WTHK_Start", ""},
    {"M_SU", "SUMission", "$SGTITLE_STICK_UPANDDELIVERY", kDefChildren52, 5, kDefRequires52, 1, 860, 7u, 51131u, 0x71EB3600u, "Locations-open_world_spawn", "EndLocations-M_SU"},
    {"M_TBH", "TBHMission", "$SGTITLE_THE_BIG_HIT", kDefChildren53, 8, kDefRequires53, 1, 408, 10u, 34045u, 0x57B0D4D9u, "Locations-TBHMissionStart", "EndLocations-M_TBH"},
    {"M_TE", "TEMission", "$SGTITLE_THE_ELECTION", kDefChildren54, 9, kDefRequires54, 1, 684, 12u, 91767u, 0xA741BEA1u, "Locations-TEMissionStart", "EndLocations-M_TE"},
    {"M_TG", "TGMission", "$SGTITLE_TIFFANYS_GUN", kDefChildren55, 4, kDefRequires55, 1, 557, 6u, 70015u, 0x30027917u, "Locations-TG_Start_Location", "EndLocations-M_TG"},
    {"M_TGA", "TGAMission", "$SGTITLE_TOP_GLAMOUR_AMBUSH", kDefChildren56, 4, kDefRequires56, 1, 141, 6u, 39748u, 0xB44CD36Cu, "Locations-TGA_Spawn", "EndLocations-M_TGA"},
    {"M_TNB", "TNBMission", "$SGTITLE_THE_NEW_BOSS", kDefChildren57, 7, kDefRequires57, 1, 567, 9u, 62905u, 0x3188AABEu, "Locations-TNB_Fail_Spawn", "EndLocations-M_TNB"},
    {"M_UP", "UPMission", "$SGTITLE_UNCLE_PO", kDefChildren58, 6, kDefRequires58, 1, 886, 8u, 52318u, 0x50664739u, "Locations-UnclePo", "EndLocations-M_UP"},
    {"M_VE", "VEMission", "$SGTITLE_VENDOR_EXTORTION", kDefChildren59, 10, kDefRequires59, 1, 372, 13u, 79343u, 0xFF6053B7u, "Locations-VE_spawn", "EndLocations-M_VE"},
    {"M_WED", "WEDMission", "$SGTITLE_WEDDING", kDefChildren60, 8, kDefRequires60, 2, 488, 10u, 61930u, 0x483A3210u, "Locations-WED_spawn", "EndLocations-M_WED"},
    {"M_WTHK", "WTHKMission", "$SGTITLE_WELCOME_TO_HONG_KONG", kDefChildren61, 5, kDefRequires61, 1, 937, 7u, 80717u, 0xA0ADE653u, "Locations-WTHK_Start", ""},
    {"SnitchScene", "SnitchScene", "$SGTITLE_SNITCH_SCENE", kDefChildren62, 1, kDefRequires62, 1, -1, 0u, 0u, 0x00000000u, "", ""},
    {"M_CK1", "CK1Mission", "$SGTITLE_CHECK_IN_1", kDefChildren63, 1, kDefRequires63, 1, 362, 3u, 3414u, 0x00BDC1F6u, "ProgressionTriggers_Cases-CK1Mission", ""},
    {"M_CK2", "CK2Mission", "$SGTITLE_CHECK_IN_2", kDefChildren64, 1, kDefRequires64, 1, 652, 3u, 3629u, 0x0DFEE72Fu, "ProgressionTriggers_Cases-CK2Mission", ""},
    {"M_CK3", "CK3Mission", "$SGTITLE_CHECK_IN_3", kDefChildren65, 1, kDefRequires65, 1, 60, 3u, 2069u, 0x093FFA98u, "ProgressionTriggers_Cases-CK3Mission", ""},
    {"M_CK4", "CK4Mission", "$SGTITLE_CHECK_IN_4", kDefChildren66, 1, kDefRequires66, 1, -1, 0u, 0u, 0x00000000u, "ProgressionTriggers_Cases-CK4Mission", ""},
    {"M_CK5", "CK5Mission", "$SGTITLE_CHECK_IN_5", kDefChildren67, 1, kDefRequires67, 1, -1, 0u, 0u, 0x00000000u, "ProgressionTriggers_Cases-CK5Mission", ""},
    {"E_FirstSafehouse", "FirstSafehouse", "$SGTITLE_FIRST_SAFEHOUSE", kDefChildren68, 1, kDefRequires68, 0, -1, 0u, 0u, 0x00000000u, "ProgressionTriggers_Missions-FirstSafehouse", ""},
    {"M_CU", "CUMission", "$SGTITLE_COP_UPGRADES", kDefChildren69, 1, kDefRequires69, 0, -1, 0u, 0u, 0x00000000u, "", ""},
    {"M_TU", "TUMission", "$SGTITLE_TRIAD_UPGRADES", kDefChildren70, 1, kDefRequires70, 0, -1, 0u, 0u, 0x00000000u, "", ""},
    {"E_OutToOpenWorld", "OutToOpenWorld", "$SGTITLE_OUT_TO_OPEN_WORLD", kDefChildren71, 1, kDefRequires71, 1, -1, 0u, 0u, 0x00000000u, "Locations-open_world_spawn", ""},
    {"JackieArrestedNIS", "JackieArrestedNIS", "$SGTITLE_JACKIE_ARRESTED_NIS", kDefChildren72, 0, kDefRequires72, 1, -1, 0u, 0u, 0x00000000u, "Locations-SFNP-NP", ""},
    {"FinalKillSleep", "FinalKillSleep", "$SGTITLE_FINAL_KILL", kDefChildren73, 0, kDefRequires73, 1, -1, 0u, 0u, 0x00000000u, "Locations-SFNP-NP", ""},
    {"FastGirlsSafehouse", "FastGirlsSafehouse", "$SGTITLE_FAST_GIRLS", kDefChildren74, 0, kDefRequires74, 1, -1, 0u, 0u, 0x00000000u, "Locations-SFKT-KT", ""},
    {"SweatshopSleep", "SweatshopSleep", "$MISSION_FIRST_SAFEHOUSE_SLEEP", kDefChildren75, 0, kDefRequires75, 2, -1, 0u, 0u, 0x00000000u, "", ""},
    {"FuneralSleep", "FuneralSleep", "$SGTITLE_THE_FUNERAL", kDefChildren76, 0, kDefRequires76, 1, -1, 0u, 0u, 0x00000000u, "", ""},
    {"SafehouseSleep", "SafehouseSleep", "", kDefChildren77, 0, kDefRequires77, 0, -1, 0u, 0u, 0x00000000u, "", ""},
    {"GoSleepBeforeElection", "GoSleepBeforeElection", "$MISSION_FIRST_SAFEHOUSE_SLEEP", kDefChildren78, 0, kDefRequires78, 1, -1, 0u, 0u, 0x00000000u, "Locations-SFKT-KT", ""},
    {"GoSleepBeforeImportantVisitor", "GoSleepBeforeImportantVisitor", "$MISSION_FIRST_SAFEHOUSE_SLEEP", kDefChildren79, 0, kDefRequires79, 1, -1, 0u, 0u, 0x00000000u, "Locations-SFCT-CT", ""},
    {"DemoStartPoint", "DemoStartPoint", "$SGTITLE_DEMO_START_POINT", kDefChildren80, 0, kDefRequires80, 0, -1, 0u, 0u, 0x00000000u, "", ""},
    {"M_TNB_Demo", "TNBMission", "", kDefChildren81, 4, kDefRequires81, 0, -1, 0u, 0u, 0x00000000u, "Locations-TNB_Fail_Spawn", "EndLocations-M_TNB"},
    {"RP_M_SU", "SUMission", "", kDefChildren82, 6, kDefRequires82, 0, -1, 0u, 0u, 0x00000000u, "Locations-SU_spawn", "EndLocations-M_SU"},
};

const GamesliceEntryRef kBindEntries0[] = {{372, 13u, 79343u, 0xFF6053B7u, 805u}};
const char* const kBindNis0[] = {"VENDOR_EXTORTION_BULLY", "VENDOR_EXTORTION_OUTRO", "VENDOR_EXTORTION_INTRO"};
const ObjectiveRef kBindObjectives0[] = {{"M_VE_START", "$SGTITLE_VENDOR_EXTORTION"}, {"M_VE_GO_TO_FIRST_VENDOR", "$MISSION_VENDOREXTORTION_GO_TO_FIRST_VENDOR"}, {"M_VE_EXTORT_FIRST_VENDOR", "$MISSION_VENDOREXTORTION_OBJECTIVE_010"}, {"M_VE_GO_TO_WATCH_VENDOR", "$MISSION_VENDOREXTORTION_GO_TO_WATCH_VENDOR"}, {"M_VE_EXTORT_WATCH_VENDOR", "$MISSION_VENDOREXTORTION_OBJECTIVE_007B"}, {"M_VE_WATCH_VENDOR_GRAB_THUG", "$MISSION_VENDOREXTORTION_WATCH_VENDOR_GRAB_THUG"}, {"M_VE_WATCH_VENDOR_DEFEAT_THUG", "$MISSION_GOINGUNDER_OBJECTIVE_010"}, {"M_VE_WATCH_VENDOR_USE_COMBAT_PROP", "$MISSION_VENDOREXTORTION_WATCH_VENDOR_USE_COMBAT_PROP"}, {"M_VE_GO_TO_RATFINK_VENDOR", "$MISSION_VENDOREXTORTION_GO_TO_RATFINK_VENDOR"}, {"M_VE_DEFEAT_RATFINK_THUGS", "$MISSION_VENDOREXTORTION_OBJECTIVE_009"}, {"M_VE_EXTORT_RATFINK_VENDOR", "$MISSION_VENDOREXTORTION_COLLECT_FROM_RATFINK"}, {"M_VE_GO_TO_BULLIED_VENDOR", "$MISSION_VENDOREXTORTION_GO_TO_BULLIED_VENDOR"}, {"M_VE_HELP_BULLIED_VENDOR", "$MISSION_VENDOREXTORTION_HELP_BULLIED_VENDOR"}, {"M_VE_DEFEAT_BULLIED_THUGS", "$MISSION_VENDOREXTORTION_OBJECTIVE_013"}, {"M_VE_EXTORT_BULLIED_VENDOR", "$MISSION_VENDOREXTORTION_OBJECTIVE_014"}, {"M_VE_GO_TO_CLOTHING_VENDOR", "$MISSION_VENDOREXTORTION_GO_TO_CLOTHING_VENDOR"}, {"M_VE_BUY_CLOTHING", "$MISSION_VENDOREXTORTION_BUY_CLOTHING"}, {"M_VE_RETURN_WITH_MONEY", "$MISSION_VENDOREXTORTION_RETURN_WITH_MONEY"}, {"M_VE_TALK_TO_FAVOR_VENDOR", "$MISSION_VENDOREXTORTION_COMPLETE_FAVOR"}, {"M_VE_RUSH_PACKAGE", "$MISSION_VENDOREXTORTION_OBJECTIVE_020"}, {"M_VE_DELIVER_PACKAGE", "$MISSION_VENDOREXTORTION_FINISH_DELIVERY"}, {"M_VE_DEFEAT_FAVOR_THUGS", "$MISSION_VENDOREXTORTION_OBJECTIVE_022"}, {"M_VE_GO_TO_KITCHEN", "$MISSION_VENDOREXTORTION_GO_TO_KITCHEN"}};
const char* const kBindFail0[] = {"$MISSION_VENDOREXTORTION_FAVOR_WRONG_WAY_WARN", "$MISSION_VENDOREXTORTION_FAVOR_WRONG_WAY_FAIL", "$MISSION_VENDOREXTORTION_LEAVE_JACKIE_WARN", "$MISSION_VENDOREXTORTION_LEAVE_JACKIE_FAIL", "$MISSION_VENDOREXTORTION_WATCH_VENDOR_LEAVE_WARN", "$MISSION_VENDOREXTORTION_WATCH_VENDOR_LEAVE_FAIL", "$MISSION_VENDOREXTORTION_RETURN_WRONG_WAY_WARN", "$MISSION_VENDOREXTORTION_RETURN_WRONG_WAY_FAIL", "$MISSION_VENDOREXTORTION_FAIL_004", "$MISSION_VENDOREXTORTION_FAIL_005"};
const GamesliceEntryRef kBindEntries1[] = {{220, 8u, 69870u, 0xA10EC3DCu, 710u}};
const char* const kBindNis1[] = {"CHASE_INTRO2", "CHASE_MID", "CHASE_INTRO", "CHASE_OUTRO", "ARRESTED_INTRO", "NightMarketPopMachineClimb", "NightMarketLeapOfFaith", "NightMarketCourtyard", "NightMarketDumpster", "NightMarketFindMing"};
const ObjectiveRef kBindObjectives1[] = {{"M_NMC_START", "$SGTITLE_NIGHT_MARKET_CHASE"}, {"M_NMC_TALK_TO_PEDDLER", "$MISSION_NIGHTMARKETCHASE_OBJECTIVE_008"}, {"M_NMC_FIND_MING", "$MISSION_NIGHTMARKETCHASE_OBJECTIVE_007"}, {"M_NMC_CONFRONT_MING", "$MISSION_NIGHTMARKETCHASE_OBJECTIVE_003"}, {"M_NMC_CHASE_MING", "$MISSION_NIGHTMARKETCHASE_OBJECTIVE_004"}, {"M_NMC_DEFEAT_COURYARD", "$MISSION_NIGHTMARKETCHASE_OBJECTIVE_009"}, {"M_NMC_DUMPSTER_THUG", "$MISSION_NIGHTMARKETCHASE_OBJECTIVE_011"}, {"M_NMC_DEFEAT_ROOFTOP", "$MISSION_NIGHTMARKETCHASE_OBJECTIVE_005"}, {"M_NMC_DEFEAT_MING", "$MISSION_NIGHTMARKETCHASE_OBJECTIVE_012"}, {"M_NMC_PICK_UP_MING", "$MISSION_NIGHTMARKETCHASE_OBJECTIVE_010"}};
const char* const kBindFail1[] = {"$MISSION_NIGHTMARKETCHASE_FAIL_002", "$MISSION_NIGHTMARKETCHASE_FAIL_001", "$MISSION_NIGHTMARKETCHASE_FAIL_005", "$MISSION_NIGHTMARKETCHASE_FAIL_006", "$MISSION_NIGHTMARKETCHASE_FAIL_004", "$MISSION_NIGHTMARKETCHASE_FAIL_003", "$MISSION_NIGHTMARKETCHASE_FAIL_007", "$MISSION_NIGHTMARKETCHASE_FAIL_008"};
const GamesliceEntryRef kBindEntries2[] = {{183, 2u, 793u, 0x4663F959u, 12u}, {723, 5u, 40680u, 0xF26CE06Du, 412u}, {414, 8u, 11936u, 0xFF2FC6B4u, 111u}, {711, 7u, 53959u, 0xFBEEDB03u, 470u}};
const char* const kBindNis2[] = {"TENG_CASE_01_POPSTAR", "Popstar1_Cops", "POPSTAR_PICTURE_DEAL", "POPSTAR_PICTURE_EXECUTION"};
const ObjectiveRef kBindObjectives2[] = {{"C_PS_Start_1", "$CASE_NEW_ASSIGNMENT"}, {"C_PS_Start_2", "$CASE_POPSTAR_TEXT_MING"}, {"PS_1_Lead", "$CASE_POPSTAR_NAME_001"}, {"PS_1_TalkToMing", "$CASE_POPSTAR_TALKTO_DIRTYMING"}, {"PS_1_FindPopstar", "$CASE_PS1_FIND_POPSTAR"}, {"PS_1_FindPopstar2", "$CASE_PS1_FIND_POPSTAR"}, {"PS_1_TalkToPopstar", "$CASE_PS1_TALK_POPSTAR"}, {"PS_1_Find_Deadbeats", "$CASE_PS1_FIND_DEADBEATS"}, {"PS_1_Grab_Deadbeat", "$CASE_PS1_GRAB_DEADBEAT"}, {"PS_1_Throw_Deadbeat", "$CASE_PS1_THROW_DEADBEAT"}, {"PS_1_Beat_Deadbeat2", "$CASE_PS1_BEAT_UP_DEADBEAT"}, {"PS_1_Beat_Deadbeats", "$CASE_PS1_BEAT_UP_DEADBEATS"}, {"PS_1_Beat_Deadbeat", "$CASE_PS1_BEAT_UP_DEADBEAT"}, {"PS_1_CollectSocial1", "$CASE_PS1_EXTORT_DEADBEAT"}, {"PS_1_GetStuff", "$CASE_PS1_GOTO_POPSTAR"}, {"PS_1_DitchCops", "$CASE_PS1_LOSE_COPS"}, {"PS_1_GoMing", "$CASE_PS1_RETURN_TO_MING"}, {"PS_1_MoreTalkMing", "$CASE_POPSTAR_TALKTO_DIRTYMING"}, {"PS_1_Leave", "$CASE_PS1_LEAVE_AREA"}, {"PS_1_Call_Teng", "$CASE_PS_CALL_TENG"}, {"PS_2_Lead", "$CASE_POPSTAR_NAME_002"}, {"PS_2_Goto", "$CASE_PS2_GOTO_ROOF"}, {"PS_2_TriadWar", "$CASE_PS2_BEAT_DEADBEATS"}, {"PS_2_Hijack", "$CASE_PS2_HIJACK_CAM"}, {"PS_2_Safehouse", "$CASE_PS2_SAFEHOUSE"}, {"PS_2_Use_SpyPC", "$CASE_POPSTAR_SPYPC"}, {"PS_2_Call_Teng", "$CASE_PS_CALL_TENG"}, {"PS_2_Text_Teng", "$CASE_PS_TEXT_TENG"}, {"PS_3_Lead", "$CASE_POPSTAR_NAME_003"}, {"PS3_Disguise", "$CASE_SK1_GET_DISGUISE"}, {"PS3_Wait", "$CASE_PS3_WAIT_FOR_POPSTAR"}, {"PS_3_Follow_Car", "$CASE_PS3_MONEY_DROP"}, {"PS_3_Hang_Back", "$CASE_PS3_HANG_BACK"}, {"PS_3_Park_Car", "$CASE_PS3_PARK_NEAR_BUILDING"}, {"PS_3_Climp_Up", "$CASE_PS3_CLIMB_ONTO_ROOF"}, {"PS_3_Take_Cover", "$CASE_PS3_TAKE_COVER"}, {"PS_3_Target_Supplier", "$CASE_PS3_SETUP_SHOT_SUPPLIER"}, {"PS_3_Wait_For_Popstar", "$CASE_PS3_WAIT_FOR_MONEY_DROP"}, {"PS_3_Photo_Driver", "$CASE_PS3_PHOTO_SUPPLIER"}, {"PS_3_Photo_Poptrunk", "$CASE_PS3_PHOTO_POPSTAR_SAMPLE"}, {"PS_3_Wait_For_Deal_Over", "$CASE_PS3_WAIT_DEAL_OVER"}, {"PS_3_Wait_Gone_Down", "$CASE_PS3_WAIT_FOR_SAMPLE"}, {"PS_3_FastTalk", "$CASE_PS3_FASTTALK"}, {"PS_3_Pass_Guard", "$CASE_PS3_PASS_GUARD"}, {"PS_3_Follow_Popstar", "$CASE_PS3_MONEY_DROP"}, {"PS_3_Follow_Popstar2", "$CASE_PS3_MONEY_DROP"}, {"PS_3_Photo_Deal_Pos", "$CASE_POPSTAR_OBJECTIVE_PHOTO_SPOT"}, {"PS_3_Photo_Wait_Deal", "$CASE_PS3_WAIT_FOR_MONEY_DROP"}, {"PS_3_Target_Popstar", "$CASE_PS3_SETUP_SHOT_EXECUTION"}, {"PS_3_Photo_Deal", "$CASE_PS3_PHOTO_MONEY_DROP"}, {"PS_3_Wait_For_Deal_Over2", "$CASE_PS3_WAIT_DEAL_OVER"}, {"PS_3_Photo_Popshot", "$CASE_PS3_PHOTO_POPSTAR_SAMPLE"}, {"PS_3_Get_Car", "$CASE_PS3_ACTION_HIJACK_CAR"}, {"PS_3_Action_Hijack", "$CASE_PS3_ACTION_HIJACK_CAR"}, {"PS_3_Drive_HQ", "$CASE_PS3_RETURN_SUPPLIER_CAR"}, {"PS_3_Park_Supplier_Car", "$CASE_PS3_PARK_SUPPLIER_CAR"}};
const char* const kBindFail2[] = {"$CASE_SERIALKILLER_COP_FAIL", "$CASE_PS_TRIAD_FAIL", "$CASE_PS3_DEAL_SPOTTED_FAIL", "$MISSION_BROKENNOSEJIANG_FAIL_001", "$CASE_PS3_FAIL_MISSED_PHOTO", "$CASE_POPSTAR_FAIL_002", "$CASE_POPSTAR_PHOTO_FAIL"};
const GamesliceEntryRef kBindEntries3[] = {{380, 5u, 56427u, 0xF07291BBu, 714u}};
const char* const kBindNis3[] = {"Amanda_BBC", "Amanda_Temple", "AMANDA_STORY_MID", "AMANDA_STORY_OUTRO", "AMANDA_STORY_INTRO"};
const ObjectiveRef kBindObjectives3[] = {{"M_AM_000", "$MISSION_AMANDA_NAME_001"}, {"M_AM_Get_Car", "$MISSION_AMANDA_OBJECTIVE_GET_YOUR_CAR"}, {"M_AM_Drive_To_BamBam", "$MISSION_AMANDA_GOTO_BAMBAM"}, {"M_AM_Drive_To_Temple", "$MISSION_AMANDA_GOTO_TEMPLE"}, {"M_AM_003", "$MISSION_AMANDA_OBJECTIVE_003"}, {"M_AM_Drive_To_Dojo", "$MISSION_AMANDA_OBJECTIVE_004"}, {"M_AM_Directional_Attack", "$MISSION_AMANDA_DIRECTIONAL_ATTACK"}, {"M_AM_Directional_Attack_Again", "$MISSION_AMANDA_DIRECTIONAL_ATTACK_AGAIN"}, {"M_AM_Sweep_Attack", "$MISSION_AMANDA_SWEEP_ATTACK"}, {"M_AM_Attack_Students", "$MISSION_AMANDA_OBJECTIVE_DEFEAT_STUDENTS"}};
const char* const kBindFail3[] = {"$MISSION_AMANDA_MOOD_FAIL", "$MISSION_AMANDA_DRIVE_IN_SCHOOL_WARNING", "$MISSION_AMANDA_DRIVE_IN_SCHOOL_FAIL", "$MISSION_ANAMDA_DISTANCE_WARNING", "$MISSION_AMANDA_DISTANCE_FAIL", "$MISSION_AMANDA_ATTACK_WARNING"};
const GamesliceEntryRef kBindEntries4[] = {{623, 8u, 53749u, 0xBD42F12Au, 572u}};
const char* const kBindNis4[] = {"BAMBAM_MID", "BENNY_FLEE", "BAMBAM_OUTRO", "BAMBAM_INTRO"};
const ObjectiveRef kBindObjectives4[] = {{"M_BBC_HEAD_TO_CLUB", "$MISSION_BAMBAMBCLUB_OBJECTIVE_001"}, {"M_BBC_TALK_TO_BOUNCER", "$MISSION_BAMBAMBCLUB_OBJECTIVE_003"}, {"M_BBC_GO_INSIDE", "$MISSION_BAMBAMBCLUB_OBJECTIVE_014"}, {"M_BBC_TALK_TO_VIP_BOUNCER", "$MISSION_BAMBAMBCLUB_OBJECTIVE_013"}, {"M_BBC_TALK_TO_BARTENDER", "$MISSION_BAMBAMBCLUB_OBJECTIVE_004"}, {"M_BBC_TALK_TO_TIFFANY", "$MISSION_BAMBAMBCLUB_OBJECTIVE_018"}, {"M_BBC_FOLLOW_TIFFANY", "$MISSION_BAMBAMBCLUB_OBJECTIVE_005"}, {"M_BBC_MEET_TIFFANY", "$MISSION_BAMBAMBCLUB_OBJECTIVE_005a"}, {"M_BBC_SING_KARAOKE", "$MISSION_BAMBAMBCLUB_OBJECTIVE_015"}, {"M_BBC_GO_UPSTAIRS", "$MISSION_BAMBAMBCLUB_OBJECTIVE_006a"}, {"M_BBC_GO_TO_VIP", "$MISSION_BAMBAMBCLUB_OBJECTIVE_006"}, {"M_BBC_TAKE_OUT_DOGBOYS", "$MISSION_BAMBAMBCLUB_OBJECTIVE_007"}, {"M_BBC_DEFEAT_BENNYS_BACKUP", "$MISSION_BAMBAMBCLUB_OBJECTIVE_008"}, {"M_BBC_DEFEAT_BOUNCERS", "$MISSION_BAMBAMBCLUB_OBJECTIVE_010"}, {"M_BBC_LOOK_FOR_BENNY", "$MISSION_BAMBAMBCLUB_OBJECTIVE_012"}, {"M_BBC_CLEAR_BATHROOM", "$MISSION_BAMBAMBCLUB_OBJECTIVE_016"}, {"M_BBC_GET_BENNY_OUT", "$MISSION_BAMBAMBCLUB_OBJECTIVE_017"}};
const char* const kBindFail4[] = {"$MISSION_BAMBAMBCLUB_FAIL_001a", "$MISSION_BAMBAMBCLUB_FAIL_001", "$MISSION_BAMBAMBCLUB_FAIL_003", "$MISSION_BAMBAMBCLUB_BOUNCER_WARNING", "$MISSION_BAMBAMBCLUB_BOUNCER_FAIL", "$MISSION_BAMBAMBCLUB_CLIMBING_FAIL", "$MISSION_BAMBAMBCLUB_FAIL_004", "$MISSION_BAMBAMBCLUB_FAIL_002"};
const GamesliceEntryRef kBindEntries5[] = {{665, 8u, 51665u, 0x7377B691u, 634u}};
const char* const kBindNis5[] = {"NIS_PENDREWS_BUGS_INTRO", "PendrewsBugs_Thief", "NIS_PENDREWS_BUGS_REST_SNEAK"};
const ObjectiveRef kBindObjectives5[] = {{"M_PB_Catch_Thief", "$MISSION_PB_CATCH_THIEF"}, {"M_PB_Get_Bag", "$MISSION_PB_GET_BAG"}, {"M_PB_Call_Raymond", "$MISSION_TIFFANYSGUN_OBJECTIVE_007"}, {"M_PB_Goto_Restaurant", "$MISSION_PB_GOTO_RESTAURANT"}, {"M_PB_Goto_Construction", "$MISSION_PB_GOTO_CONSTRUCTION"}, {"M_PB_Cop_Hack", "$MISSION_PB_COP_HACK"}, {"M_PB_Climb_Here", "$MISSION_PB_CONSTRUCTION_CLIMB_HERE"}, {"M_PB_Climb_Here_Hold_My_Hand", "$MISSION_PB_CONSTRUCTION_CLIMB_HERE"}, {"M_PB_Climb_Here2", "$MISSION_PB_CONSTRUCTION_CLIMB_HERE"}, {"M_PB_Find_A_Way_In", "$MISSION_PB_FIND_WAY_INTO_KOI"}, {"M_PB_Listen_In", "$MISSION_PB_LISTEN_IN"}, {"M_PB_Use_Skylight", "$MISSION_PB_USE_SKYLIGHT"}, {"M_PB_Plant_Bug", "$MISSION_PB_PLANT_BUG"}, {"M_PB_Pick_Backdoor", "$MISSION_PB_PICK_BACKDOOR"}, {"M_PB_Get_Onto_Roof", "$MISSION_PB_CLIMB_ONTO_ROOF"}, {"M_PB_Leave_Restaurant", "$MISSION_PB_LEAVE_AREA"}};
const char* const kBindFail5[] = {"$MISSION_PENDREWSBUGS_ENTER_KITCHEN_FAIL", "$MISSION_PB_BUGTIMER_FAIL", "$CASE_SERIALKILLER_COP_FAIL", "$MISSION_PB_BACKSTAIR_FAIL", "$MISSION_PB_DROPDOWN_FAIL"};
const GamesliceEntryRef kBindEntries6[] = {{658, 4u, 20342u, 0x833896EAu, 239u}, {1015, 7u, 32097u, 0xAE833EA2u, 379u}, {295, 8u, 62839u, 0xB4057310u, 684u}};
const char* const kBindNis6[] = {"HotShotStart_RaceIntro", "TENG_CASE_02_HOTSHOT", "HotShotStart_RaceOutro", "HotShot_AceHotshotConv", "HOTSHOT_PICTURE"};
const ObjectiveRef kBindObjectives6[] = {{"C_Race_Start_1", "$CASE_HS_LEAD_01"}, {"C_Race_Start_2", "$CASE_HS_LEAD_START_02"}, {"C_R1_Case_1", "$CASE_HS_LEAD_01"}, {"C_R1_Text_Jackie", "$CASE_HS1_TEXT_JACKIE"}, {"C_R1_Call_Ace", "$CASE_HS1_CALL_ACE"}, {"C_R1_Take_Car", "$CASE_HS1_GET_CAR"}, {"C_R2_Case_1", "$CASE_HS_LEAD_02"}, {"C_R2_Disguise", "$CASE_SK1_GET_DISGUISE"}, {"C_R2_Take_Van", "$CASE_HS2_TAKE_VAN"}, {"C_R2_HQ_1", "$CASE_HS2_GOTO_HOTSHOT"}, {"C_R2_HQ_2", "$CASE_HS2_PARK_HERE"}, {"C_R2_Plant_1", "$CASE_HS2_PLANT_BUG"}, {"C_R2_Plant_2", "$CASE_HS2_PLANT_BUG"}, {"C_R2_Back_To_Van", "$CASE_HS2_BACK_TO_VAN"}, {"C_R2_Follow_1", "$CASE_HS2_TAIL_PICKUP"}, {"C_R2_Wait_For_Pickup", "$CASE_HS2_WAIT_FOR_PICKUP"}, {"C_R2_Follow_2", "$CASE_HS2_TAIL_HOTSHOT"}, {"C_R2_Call_Teng", "$CASE_PS_CALL_TENG"}, {"C_R2_Drive_HQ", "$CASE_HS2_STASH_VAN"}, {"C_R2_Park_Van", "$CASE_HS2_PARK_VAN"}, {"C_R3_Case_1", "$CASE_HS_LEAD_03"}, {"C_R3_HQ", "$CASE_HS3_MEET_TENG"}, {"C_R3_CallAce", "$CASE_HS3_TRACE_ACE"}, {"C_R3_Find", "$CASE_HS3_FIND_CRASH"}, {"C_R3_Photo_Car", "$CASE_HS3_PHOTO_CAR"}, {"C_R3_Photo_Driver", "$CASE_HS3_PHOTO_DRIVER"}, {"C_R3_Question_One", "$CASE_HS3_TALK_TO_CRYSTAL"}, {"C_R3_Leave_Crash", "$CASE_HS3_LEAVE_CRASH"}, {"C_R3_Call_Teng", "$CASE_PS_CALL_TENG"}, {"C_R4_Case_1", "$CASE_HS_LEAD_04"}, {"C_R4_Find_Fast_Car", "$CASE_HS4_FAST_CAR"}, {"C_R4_Drive_Peak", "$CASE_HS4_DRIVE_PEAK"}, {"C_R4_Text_Hotshot", "$CASE_HS4_TEXT_HOTSHOT"}, {"C_R4_Find_1", "$CASE_HS4_CHOOSE_CAR"}, {"C_R4_Chase_Hotshot", "$CASE_HS4_FOLLOW_HOTSHOT"}, {"C_R4_Disable_Hotshot", "$CASE_HS4_DISABLE_HOTSHOT"}, {"C_R4_Escape", "$CASE_HS4_ESCAPE_COPS"}, {"C_Return", ""} /* plain-text caption in XML, not stored */, {"C_R_CLOSE", "$CASE_CLOSE_R"}};
const char* const kBindFail6[] = {"$CASE_KENNYLEE_FAIL_001", "$CASE_HS2_DISTANCE_WARNING", "$CASE_HS2_DISTANCE_FAIL", "$CASE_SERIALKILLER_COP_FAIL", "$CASE_HS2_BUGPLANT_FAIL", "$CASE_HS3_TRACE_FAIL", "$MISSION_WEDDING_WARN_LEFT_AREA", "$MISSION_TIFFANYSGUN_FAIL_004", "$CASE_HS4_FAIL_TOO_SOON"};
const GamesliceEntryRef kBindEntries7[] = {{886, 8u, 52318u, 0x50664739u, 627u}};
const char* const kBindNis7[] = {"UNCLE_PO_INTRO", "UNCLE_PO_ROLAND_HO", "UnclePo_PatsyChase", "UNCLE_PO_MID_PT1", "UNCLE_PO_MID_PT2", "UNCLE_PO_MID_PT3"};
const ObjectiveRef kBindObjectives7[] = {{"M_UP_START", "$MISSION_UNCLEPO_NAME_001"}, {"M_UP_DRIVE_TO_PO", "$MISSION_UNCLEPO_OBJECTIVE_001"}, {"M_UP_LOSE_COPS", "$MISSION_UNCLEPO_OBJECTIVE_LOSE_COPS"}, {"M_UP_GET_IN_CAR", "$MISSION_UNCLEPO_OBJECTIVE_002b"}, {"M_UP_DRIVE_TO_ROLAND", "$MISSION_UNCLEPO_OBJECTIVE_002a"}, {"M_UP_WALK_TO_ROLAND", "$MISSION_UNCLEPO_OBJECTIVE_002"}, {"M_UP_FIND_PATSY", "$MISSION_UNCLEPO_OBJECTIVE_009"}, {"M_UP_DEFEAT_BACKUP", "$MISSION_UNCLEPO_DEFEAT_PATSY_BACKUP"}, {"M_UP_CHASE_VEHICLE", "$MISSION_UNCLEPO_OBJECTIVE_CHASE_PATSY"}, {"M_UP_CATCH_VEHICLE", "$MISSION_UNCLEPO_OBJECTIVE_004"}, {"M_UP_GET_IN_PATSY_CAR", "$MISSION_UNCLEPO_OBJECTIVE_GET_IN_CAR"}, {"M_UP_DELIVER_VEHICLE", "$MISSION_UNCLEPO_OBJECTIVE_DELIVER_VEHICLE"}, {"M_UP_PARK_VEHICLE", "$MISSION_UNCLEPO_OBJECTIVE_PARK_VEHICLE"}};
const char* const kBindFail7[] = {"$MISSION_UNCLEPO_FAIL_007", "$MISSION_UNCLEPO_FAIL_008", "$MISSION_UNCLEPO_DESTROY_VEHICLE_WARN", "$MISSION_UNCLEPO_DESTROY_VEHICLE_FAIL", "$MISSION_UNCLEPO_ATTACK_PATSY_WARN", "$MISSION_UNCLEPO_ATTACK_PATSY_FAIL"};
const GamesliceEntryRef kBindEntries8[] = {{1062, 11u, 88191u, 0x6E2DCC2Fu, 1066u}};
const char* const kBindNis8[] = {"BRIDE_TO_BE_MEET_PEGGY", "BRIDE_TO_BE_INTRO", "BRIDE_TO_BE_MID", "BRIDE_TO_BE_MID_TITLECARD", "BRIDE_TO_BE_MID_02", "BRIDE_TO_BE_OUTRO"};
const ObjectiveRef kBindObjectives8[] = {{"BTB_1_Intro_1", "$MISSION_BRIDETOBE_NAME_001"}, {"BTB_4_Drive_To_Shop", "$MISSION_BRIDETOBE_OBJECTIVE_005"}, {"BTB_5_Choose_Flowers", "$MISSION_BRIDETOBE_OBJECTIVE_017"}, {"BTB_5_Enter_Car", "$MISSION_BRIDETOBE_OBJECTIVE_007"}, {"BTB_6_Drive_To_Cake", "$MISSION_BRIDETOBE_OBJECTIVE_008"}, {"BTB_6_Stop_Delivery", "$MISSION_BRIDETOBE_OBJECTIVE_008A"}, {"BTB_7_Stop_The_Van_NoHijack", "$MISSION_BRIDETOBE_OBJECTIVE_016"}, {"BTB_7_Stop_The_Van", "$MISSION_BRIDETOBE_OBJECTIVE_009"}, {"BTB_7_Deliver_Cake", "$MISSION_BRIDETOBE_OBJECTIVE_010"}, {"BTB_7a_Drive_To_Temple", "$MISSION_BRIDETOBE_OBJECTIVE_013"}, {"BTB_7b_Get_Robe", "$MISSION_BRIDETOBE_OBJECTIVE_018"}, {"BTB_7b_Get_Orchid", "$MISSION_BRIDETOBE_OBJECTIVE_014"}, {"BTB_7b_Defeat_Monks", "$MISSION_BRIDETOBE_OBJECTIVE_TRIAD"}, {"BTB_7c_Return_To_Peggy", "$MISSION_BRIDETOBE_OBJECTIVE_015"}, {"BTB_7d_Lose_Cops", "$MISSION_BRIDETOBE_OBJECTIVE_004"}, {"BTB_8_Drop_Peggy_Off", "$MISSION_BRIDETOBE_OBJECTIVE_012"}};
const char* const kBindFail8[] = {"$MISSION_BRIDETOBE_FAIL_001", "$MISSION_BRIDETOBE_FAIL_002", "$MISSION_BRIDETOBE_WARNING_007", "$MISSION_BRIDETOBE_FAIL_003", "$MISSION_BRIDETOBE_WARNING_005", "$MISSION_BRIDETOBE_FAIL_005", "$MISSION_BRIDETOBE_WARNING_004", "$MISSION_BRIDETOBE_FAIL_004", "$MISSION_BRIDETOBE_WARN_006", "$MISSION_BRIDETOBE_FAIL_006"};
const GamesliceEntryRef kBindEntries9[] = {{488, 10u, 61930u, 0x483A3210u, 673u}};
const char* const kBindNis9[] = {"WEDDING_INTRO", "WEDDING_INTRO_PT2", "WEDDING_OUTRO", "WEDDING_FOYER", "WEDDING_MID_WINSTON_DIES", "WEDDING_PO_FLEES", "WEDDING_MID_3", "Wedding_Path"};
const ObjectiveRef kBindObjectives9[] = {{"M_WED_PURCHASE_TUXEDO", "$MISSION_WEDDING_OBJECTIVE_001"}, {"M_WED_DRIVE_HALL", "$MISSION_WEDDING_OBJECTIVE_002"}, {"M_WED_INSIDE_HALL", "$MISSION_WEDDING_OBJECTIVE_004"}, {"M_WED_FIND_WAY_INSIDE", "$MISSION_WEDDING_OBJECTIVE_005"}, {"M_WED_FIND_WEDDING_PARTY", "$MISSION_WEDDING_OBJECTIVE_021"}, {"M_WED_DEFEAT_ATTACKERS", "$MISSION_WEDDING_OBJECTIVE_006"}, {"M_WED_FIND_WINSTON", "$MISSION_WEDDING_OBJECTIVE_014"}, {"M_WED_DISARM_THUG", "$MISSION_WEDDING_OBJECTIVE_019"}, {"M_WED_GET_TO_WINSTON", "$MISSION_WEDDING_OBJECTIVE_022"}, {"M_WED_GET_TO_MAIN_ROOM_1", "$MISSION_WEDDING_OBJECTIVE_008"}, {"M_WED_GET_TO_MAIN_ROOM_2", "$MISSION_WEDDING_OBJECTIVE_008"}, {"M_WED_CLEAR_BALCONY", "$MISSION_WEDDING_OBJECTIVE_009"}, {"M_WED_GET_TO_STAIRS", "$MISSION_WEDDING_OBJECTIVE_020"}, {"M_WED_SAVE_HOSTAGE", "$MISSION_WEDDING_OBJECTIVE_016"}, {"M_WED_CLEAR_GROUND_FLOOR", "$MISSION_WEDDING_OBJECTIVE_017"}, {"M_WED_CLEAR_ALL_ATTACKERS", "$MISSION_WEDDING_OBJECTIVE_023"}, {"M_WED_LOOK_FOR_PO", "$MISSION_WEDDING_OBJECTIVE_018"}, {"M_WED_LOOK_FOR_PO_2", "$MISSION_WEDDING_OBJECTIVE_018"}, {"M_WED_LOOK_FOR_PO_3", "$MISSION_WEDDING_OBJECTIVE_018"}, {"M_WED_FIND_PO", "$MISSION_WEDDING_OBJECTIVE_010"}, {"M_WED_GET_TO_PO", "$MISSION_WEDDING_OBJECTIVE_011"}, {"M_WED_ESCORT_PO", "$MISSION_WEDDING_OBJECTIVE_012"}, {"M_WED_BRING_PO", "$MISSION_WEDDING_OBJECTIVE_013"}, {"M_WED_BRING_PO_HOSPITAL", "$MISSION_WEDDING_OBJECTIVE_015"}, {"M_WED_DEFEAT_HOSTAGE_TAKERS", "$MISSION_WEDDING_OBJECTIVE_006"}};
const char* const kBindFail9[] = {"$MISSION_WEDDING_WARN_PO_LEFT_BEHIND", "$MISSION_WEDDING_FAIL_PO_LEFT_BEHIND", "$MISSION_WEDDING_FAIL_PO_DIED", "$MISSION_WEDDING_WARN_LEFT_AREA", "$MISSION_WEDDING_FAIL_LEFT_AREA", "$MISSION_WEDDING_FAIL_JACKIE"};
const GamesliceEntryRef kBindEntries10[] = {{934, 13u, 79805u, 0xEB60F9F1u, 861u}};
const char* const kBindNis10[] = {"MRS_CHUS_REVENGE_ARGUE", "MRS_CHUS_REVENGE_OUTRO_DEMO", "MRS_CHUS_REVENGE_OUTRO", "MRS_CHUS_REVENGE_INTRO"};
const ObjectiveRef kBindObjectives10[] = {{"M_MCR_START", "$MISSION_MRSCHUSREVENGE_NAME_001"}, {"M_MCR_CALL_RICKY", "$MISSION_MRSCHUSREVENGE_CALL_RICKY"}, {"M_MCR_FIND_TARGET", "$MISSION_MRSCHUSREVENGE_OBJECTIVE_002"}, {"M_MCR_DRIVE_TO_TARGET", "$MISSION_MRSCHUSREVENGE_OBJECTIVE_003"}, {"M_MCR_GO_TO_FIRST_FIGHT", "$MISSION_MRSCHUSREVENGE_GO_TO_FIRST_FIGHT"}, {"M_MCR_FIRST_FIGHT", "$MISSION_MRSCHUSREVENGE_FIRST_FIGHT"}, {"M_MCR_GO_TO_SECOND_FIGHT", "$MISSION_MRSCHUSREVENGE_GO_TO_SECOND_FIGHT"}, {"M_MCR_SECOND_FIGHT", "$MISSION_MRSCHUSREVENGE_SECOND_FIGHT"}, {"M_MCR_GO_TO_DISARM_FIGHT", "$MISSION_MRSCHUSREVENGE_GO_TO_DISARM_FIGHT"}, {"M_MCR_DISARM_THE_THUG", "$MISSION_MRSCHUSREVENGE_DISARM_THE_THUG"}, {"M_MCR_DEFEAT_DISARM_THUGS", "$MISSION_MRSCHUSREVENGE_DEFEAT_DISARM_THUGS"}, {"M_MCR_GO_TO_SHOOTOUT", "$MISSION_MRSCHUSREVENGE_GO_TO_SHOOTOUT"}, {"M_MCR_FIGHT_TO_TARGET", "$MISSION_MRSCHUSREVENGE_OBJECTIVE_005"}, {"M_MCR_CHASE_TARGET", "$MISSION_MRSCHUSREVENGE_OBJECTIVE_006"}, {"M_MCR_DEFEAT_BACKUP", "$MISSION_MRSCHUSREVENGE_DEFEAT_BACKUP"}, {"M_MCR_DELIVER_TARGET", "$MISSION_MRSCHUSREVENGE_OBJECTIVE_007"}, {"M_MCR_TAKE_OUT_OF_TRUNK", "$MISSION_MRSCHUSREVENGE_OBJECTIVE_008"}};
const char* const kBindFail10[] = {"$MISSION_MRSCHUSREVENGE_FAIL_001", "$MISSION_MRSCHUSREVENGE_FAIL_003", "$MISSION_MRSCHUSREVENGE_INJURE_JOHNNY_WARN", "$MISSION_MRSCHUSREVENGE_FAIL_004"};
const GamesliceEntryRef kBindEntries11[] = {{567, 9u, 62905u, 0x3188AABEu, 532u}};
const char* const kBindNis11[] = {"NEW_BOSS_INTRO", "DEMO_MONTAGE", "NewBoss_EscapeCops", "NEW_BOSS_MID", "NEW_BOSS_JACKIE_CAR", "NEW_BOSS_CHASE", "NEW_BOSS_TACKLE", "NEW_BOSS_OUTRO", "NEW_BOSS_BROKEN_NOSE"};
const ObjectiveRef kBindObjectives11[] = {{"M_TNB_001", "$MISSION_THENEWBOSS_NAME_000"}, {"M_TNB_GET_TO_CREW", "$MISSION_THENEWBOSS_OBJECTIVE_002"}, {"M_TNB_CLEAR_CLUB", "$MISSION_THENEWBOSS_OBJECTIVE_003"}, {"M_TNB_ESCAPE_COPS", "$MISSION_THENEWBOSS_OBJECTIVE_004"}, {"M_TNB_GET_IN_LIMO", "$MISSION_THENEWBOSS_OBJECTIVE_010"}, {"M_TNB_CATCH_PONYTAIL_IN_CAR", "$MISSION_THENEWBOSS_OBJECTIVE_005"}, {"M_TNB_CATCH_PONYTAIL", "$MISSION_THENEWBOSS_OBJECTIVE_005"}, {"M_TNB_DEFEAT_THUGS", "$MISSION_THENEWBOSS_OBJECTIVE_006"}, {"M_TNB_DEFEAT_PONYTAIL", "$MISSION_THENEWBOSS_OBJECTIVE_007"}, {"M_TNB_CHECK_ENTRANCE", "$MISSION_THENEWBOSS_OBJECTIVE_009"}};
const char* const kBindFail11[] = {"$MISSION_THENEWBOSS_FAIL_002", "$MISSION_THENEWBOSS_FAIL_003", "$MISSION_THENEWBOSS_FAIL_004", "$MISSION_THENEWBOSS_FAIL_005", "$MISSION_THENEWBOSS_FAIL_009", "$MISSION_THENEWBOSS_FAIL_010", "$MISSION_THENEWBOSS_FAIL_008", "$MISSION_THENEWBOSS_LIMO_WARNING", "$MISSION_THENEWBOSS_LIMO_FAIL", "$MISSION_THENEWBOSS_FAIL_006", "$MISSION_THENEWBOSS_FAIL_007", "$MISSION_THENEWBOSS_FAIL_011", "$MISSION_THENEWBOSS_FAIL_012", "$MISSION_THENEWBOSS_FAIL_013", "$MISSION_THENEWBOSS_FAIL_014"};
const MissionBinding kBindings[] = {
    {"vendor-extortion", "M_VE", kBindEntries0, 1, kBindNis0, 3, kBindObjectives0, 23, kBindFail0, 10},
    {"night-market-chase", "M_NMC", kBindEntries1, 1, kBindNis1, 10, kBindObjectives1, 10, kBindFail1, 8},
    {"popstar-lead", "C_PS", kBindEntries2, 4, kBindNis2, 4, kBindObjectives2, 56, kBindFail2, 7},
    {"amanda", "M_AM", kBindEntries3, 1, kBindNis3, 5, kBindObjectives3, 10, kBindFail3, 6},
    {"club-bam-bam", "M_BBC", kBindEntries4, 1, kBindNis4, 4, kBindObjectives4, 17, kBindFail4, 8},
    {"not-ping-lead", "M_PB", kBindEntries5, 1, kBindNis5, 3, kBindObjectives5, 16, kBindFail5, 5},
    {"hotshot-lead", "C_R", kBindEntries6, 3, kBindNis6, 5, kBindObjectives6, 39, kBindFail6, 9},
    {"uncle-po", "M_UP", kBindEntries7, 1, kBindNis7, 6, kBindObjectives7, 13, kBindFail7, 6},
    {"bride-to-be", "M_BTB", kBindEntries8, 1, kBindNis8, 6, kBindObjectives8, 16, kBindFail8, 10},
    {"the-wedding", "M_WED", kBindEntries9, 1, kBindNis9, 8, kBindObjectives9, 25, kBindFail9, 6},
    {"mrs-chus-revenge", "M_MCR", kBindEntries10, 1, kBindNis10, 4, kBindObjectives10, 17, kBindFail10, 4},
    {"meet-the-new-boss", "M_TNB", kBindEntries11, 1, kBindNis11, 9, kBindObjectives11, 10, kBindFail11, 15},
};


const SpawnSet kSpawnSets[] = {
    {"SP_M_POP", 4180, {1145.36F, 176.23F, 17.13F}, {1146.56F, 176.56F, 17.13F}},
    {"SP_M_POP_2", 4180, {1143.19F, 172.84F, 17.13F}, {1143.32F, 174.20F, 17.13F}},
    {"SP_M_SE_2", 4180, {1561.88F, -365.63F, 1.27F}, {1562.77F, -364.35F, 1.29F}},
    {"SP_M_BBC_1", 4180, {870.06F, 41.90F, 24.02F}, {870.93F, 42.71F, 24.02F}},
    {"SP_M_BBC_3", 4180, {986.46F, -63.60F, 16.10F}, {988.36F, -63.31F, 16.10F}},
    {"SP_M_WED", 4180, {1084.69F, -41.50F, 14.59F}, {1086.75F, -40.19F, 14.59F}},
    {"SP_M_BBC_2", 4180, {941.66F, -68.26F, 18.59F}, {943.18F, -67.41F, 18.59F}},
    {"SP_M_TNB", 4180, {820.01F, 7.79F, 24.10F}, {821.44F, 10.77F, 24.10F}},
    {"SP_MP_1", 4180, {-367.86F, -406.79F, 0.30F}, {-366.12F, -405.80F, 0.30F}},
    {"SP_M_TE", 4180, {278.08F, 684.07F, 19.60F}, {278.88F, 685.87F, 19.60F}},
    {"SP_M_SU", 4180, {911.95F, -133.09F, 22.16F}, {913.38F, -132.88F, 22.16F}},
    {"SP_M_VE_1", 4180, {980.46F, -278.28F, 18.20F}, {980.54F, -276.92F, 18.20F}},
    {"SP_M_VE_2", 4180, {981.90F, -189.32F, 18.20F}, {982.25F, -188.03F, 18.20F}},
};

template <typename T, std::size_t N>
constexpr std::size_t countOf(const T (&)[N]) {
    return N;
}

} // namespace

LiteralKind classifyLiteral(const std::string& text) {
    if (text.rfind("$MISSION_", 0) == 0 || text.rfind("$CASE_", 0) == 0) {
        return LiteralKind::MissionKey;
    }
    if (text.rfind("$SGTITLE_", 0) == 0) {
        return LiteralKind::TitleKey;
    }
    if (text.rfind("$GLOBAL_", 0) == 0) {
        return LiteralKind::GlobalKey;
    }
    if (text.rfind("Play_", 0) == 0 || text.rfind("play_", 0) == 0 ||
        text.rfind("Stop_", 0) == 0 || text.rfind("stop_", 0) == 0 ||
        text.rfind("PLAY_", 0) == 0) {
        return LiteralKind::AudioEvent;
    }
    if (text.find("\\NIS\\") != std::string::npos ||
        text.rfind("\\\\Global\\NIS", 0) == 0) {
        return LiteralKind::NisPath;
    }
    if (text.rfind("SP_", 0) == 0) {
        return LiteralKind::SpawnName;
    }
    if (text.rfind("Settings_", 0) == 0) {
        return LiteralKind::Settings;
    }
    return LiteralKind::Other;
}

GamesliceBinary parseGamesliceBinary(const std::uint8_t* data,
                                     std::size_t dataSize) {
    GamesliceBinary result;
    if (data == nullptr || dataSize < 8) {
        result.error = "binary smaller than 8-byte header";
        return result;
    }
    result.classCount = readU32(data, 0);
    result.firstClassSymbol = readU32(data, 4);
    // Verified range in the 711 demand-loaded binaries is
    // 1..15 classes; anything else (incl. the entry-97 main
    // hierarchy header) is not this format.
    if (result.classCount == 0 || result.classCount > 15) {
        result.error = "implausible class count";
        return result;
    }
    // String-literal nodes: 0x04 <u16> 0x04 <u32 len> <bytes>.
    std::size_t i = 8; // literals never overlap the header
    bool haveSourceIndex = false;
    std::uint16_t previousSourceIndex = 0;
    while (i + 8 <= dataSize) {
        if (result.literals.size() >= 200000) {
            result.error = "literal count cap exceeded";
            result.valid = false;
            return result;
        }
        if (data[i] == 0x04 && data[i + 3] == 0x04) {
            const std::uint32_t length = readU32(data, i + 4);
            if (length > 0 && length < 2000 && i + 8 + length <= dataSize) {
                bool printable = true;
                for (std::uint32_t k = 0; k < length; ++k) {
                    const std::uint8_t c = data[i + 8 + k];
                    if (c < 9 || c >= 127) {
                        printable = false;
                        break;
                    }
                }
                if (printable) {
                    GamesliceLiteral literal;
                    literal.offset = i;
                    literal.text.assign(
                        reinterpret_cast<const char*>(data + i + 8),
                        length);
                    literal.kind = classifyLiteral(literal.text);
                    literal.sourceIndex = static_cast<std::uint16_t>(
                        data[i + 1] |
                        (static_cast<std::uint16_t>(data[i + 2])
                         << 8U));
                    if (haveSourceIndex &&
                        literal.sourceIndex < previousSourceIndex) {
                        ++result.sourceIndexResets;
                    }
                    haveSourceIndex = true;
                    previousSourceIndex = literal.sourceIndex;
                    // Context patterns (corpus-verified, see
                    // header): invocation head, 0x05 block start,
                    // or a single count/receiver byte.
                    const auto byteAt = [&](std::size_t pos) {
                        return pos < dataSize ? data[pos]
                                              : std::uint8_t{0};
                    };
                    if (i >= 6 && byteAt(i - 6) == 0xFF &&
                        byteAt(i - 5) == 0xFF &&
                        byteAt(i - 4) == 0xFF &&
                        byteAt(i - 3) == 0xFF &&
                        byteAt(i - 2) == 0x00 &&
                        byteAt(i - 1) == 0x00) {
                        literal.context =
                            LiteralContext::InvocationArgument;
                    } else if (i >= 5 && byteAt(i - 5) == 0xFF &&
                               byteAt(i - 4) == 0xFF &&
                               byteAt(i - 3) == 0xFF &&
                               byteAt(i - 2) == 0xFF &&
                               (byteAt(i - 1) == 0x00 ||
                                byteAt(i - 1) == 0x01)) {
                        literal.context =
                            LiteralContext::InvocationArgument;
                    } else if (i >= 6 && byteAt(i - 6) == 0x05 &&
                               static_cast<std::uint16_t>(
                                   byteAt(i - 5) |
                                   (static_cast<std::uint16_t>(
                                        byteAt(i - 4))
                                    << 8U)) ==
                                   static_cast<std::uint16_t>(
                                       literal.sourceIndex - 1) &&
                               byteAt(i - 3) == 0x00 &&
                               byteAt(i - 2) == 0x03 &&
                               byteAt(i - 1) == 0x00) {
                        literal.context = LiteralContext::BlockFirst;
                    } else if (i >= 1 && byteAt(i - 1) <= 0x02) {
                        literal.context =
                            LiteralContext::AfterCountByte;
                    }
                    if (literal.context ==
                        LiteralContext::InvocationArgument) {
                        ++result.invocationArgumentCount;
                    } else if (literal.context ==
                               LiteralContext::BlockFirst) {
                        ++result.blockFirstCount;
                    }
                    // Concat/print operator node right after the
                    // string: 0e <u16> 00 01 47 bf 8a f0 ff ff ff ff
                    const std::size_t end = i + 8 + length;
                    if (end + 13 <= dataSize && data[end] == 0x0E &&
                        data[end + 3] == 0x00 &&
                        data[end + 4] == 0x01 &&
                        data[end + 5] == 0x47 &&
                        data[end + 6] == 0xBF &&
                        data[end + 7] == 0x8A &&
                        data[end + 8] == 0xF0 &&
                        data[end + 9] == 0xFF &&
                        data[end + 10] == 0xFF &&
                        data[end + 11] == 0xFF &&
                        data[end + 12] == 0xFF) {
                        ++result.concatOperatorCount;
                    }
                    if (literal.kind == LiteralKind::MissionKey) {
                        ++result.missionKeyCount;
                    } else if (literal.kind == LiteralKind::NisPath) {
                        ++result.nisPathCount;
                    } else if (literal.kind ==
                               LiteralKind::AudioEvent) {
                        ++result.audioEventCount;
                    }
                    result.literals.push_back(std::move(literal));
                    i += 8 + length;
                    continue;
                }
            }
        }
        ++i;
    }
    // Anchored non-string literal candidates (kind 2/3/6). A
    // candidate must sit outside every string-literal span, be
    // preceded by a count byte or the invocation head, and be
    // followed by a known expression tag. Candidates only --
    // the full expression grammar is not decoded yet.
    std::size_t spanIndex = 0;
    for (std::size_t pos = 8; pos + 8 < dataSize; ++pos) {
        while (spanIndex < result.literals.size() &&
               result.literals[spanIndex].offset +
                       8 + result.literals[spanIndex].text.size() <=
                   pos) {
            ++spanIndex;
        }
        if (spanIndex < result.literals.size() &&
            pos >= result.literals[spanIndex].offset &&
            pos < result.literals[spanIndex].offset + 8 +
                      result.literals[spanIndex].text.size()) {
            continue;
        }
        if (data[pos] != 0x04) continue;
        const std::uint8_t kind = data[pos + 3];
        if (kind != 2 && kind != 3 && kind != 6) continue;
        const std::uint8_t after = data[pos + 8];
        if (!(after <= 0x06 || after == 0x0E)) continue;
        const bool anchored =
            data[pos - 1] <= 0x02 ||
            (pos >= 5 && data[pos - 5] == 0xFF &&
             data[pos - 4] == 0xFF && data[pos - 3] == 0xFF &&
             data[pos - 2] == 0xFF);
        if (!anchored) continue;
        if (kind == 2) {
            ++result.intLiteralCandidates;
        } else if (kind == 3) {
            ++result.floatLiteralCandidates;
        } else {
            ++result.symbolLiteralCandidates;
        }
        pos += 7; // skip payload; loop adds the last step
    }
    result.valid = true;
    return result;
}

const MissionDefinition* missionDefinitions(std::size_t& count) {
    count = countOf(kDefinitions);
    return kDefinitions;
}

const MissionDefinition* findMissionDefinition(const char* name) {
    if (name == nullptr) {
        return nullptr;
    }
    for (const MissionDefinition& def : kDefinitions) {
        if (std::strcmp(def.name, name) == 0) {
            return &def;
        }
    }
    return nullptr;
}

const MissionBinding* missionBindings(std::size_t& count) {
    count = countOf(kBindings);
    return kBindings;
}

const MissionBinding* findMissionBinding(const char* missionId) {
    if (missionId == nullptr) {
        return nullptr;
    }
    for (const MissionBinding& binding : kBindings) {
        if (std::strcmp(binding.missionId, missionId) == 0) {
            return &binding;
        }
    }
    return nullptr;
}

const SpawnSet* missionSpawnSets(std::size_t& count) {
    count = countOf(kSpawnSets);
    return kSpawnSets;
}

bool validateCatalog() {
    for (std::size_t i = 0; i < countOf(kDefinitions); ++i) {
        const MissionDefinition& def = kDefinitions[i];
        if (def.name == nullptr || def.name[0] == '\0' ||
            def.scriptClass == nullptr || def.scriptClass[0] == '\0') {
            return false;
        }
        for (std::size_t j = i + 1; j < countOf(kDefinitions); ++j) {
            if (std::strcmp(def.name, kDefinitions[j].name) == 0) {
                return false;
            }
        }
        if (def.globalEntry >= 0 &&
            (def.classCount == 0 || def.classCount > 15 ||
             def.byteSize == 0)) {
            return false;
        }
        // Children/prerequisites inside their counts must be
        // real names (the {nullptr} sentinel arrays carry
        // count 0); a null inside the count would crash menu
        // code walking the dependency graph.
        for (std::size_t c = 0; c < def.childCount; ++c) {
            if (def.children[c] == nullptr ||
                def.children[c][0] == '\0') {
                return false;
            }
        }
        for (std::size_t c = 0; c < def.prerequisiteCount; ++c) {
            if (def.prerequisites[c] == nullptr ||
                def.prerequisites[c][0] == '\0' ||
                std::strcmp(def.prerequisites[c], def.name) == 0) {
                return false;
            }
        }
        // Four definitions carry no $-title in the XML
        // (M_CALIBRATE, SafehouseSleep, M_TNB_Demo, RP_M_SU); a non-empty
        // title must be a $-key.
        if (def.titleKey == nullptr ||
            (def.titleKey[0] != '\0' && def.titleKey[0] != '$')) {
            return false;
        }
    }
    for (const MissionBinding& binding : kBindings) {
        const story::Mission* mission =
            story::findMission(binding.missionId);
        if (mission == nullptr || binding.entryCount == 0 ||
            binding.objectiveCount == 0 ||
            std::strcmp(binding.gamesliceId, mission->gamesliceId) !=
                0) {
            return false;
        }
        for (std::size_t e = 0; e < binding.entryCount; ++e) {
            if (binding.entries[e].globalEntry < 0 ||
                binding.entries[e].classCount == 0 ||
                binding.entries[e].classCount > 15 ||
                binding.entries[e].byteSize == 0) {
                return false;
            }
            for (std::size_t f = e + 1; f < binding.entryCount; ++f) {
                if (binding.entries[e].globalEntry ==
                    binding.entries[f].globalEntry) {
                    return false; // same binary bound twice
                }
            }
        }
        for (std::size_t i = 0; i < binding.objectiveCount; ++i) {
            for (std::size_t j = i + 1; j < binding.objectiveCount;
                 ++j) {
                if (std::strcmp(binding.objectives[i].name,
                                binding.objectives[j].name) == 0) {
                    return false;
                }
            }
        }
        for (std::size_t i = 0; i < binding.failKeyCount; ++i) {
            if (binding.failKeys[i][0] != '$') {
                return false;
            }
        }
        for (std::size_t i = 0; i < binding.objectiveCount; ++i) {
            const ObjectiveRef& objective = binding.objectives[i];
            if (objective.name[0] == '\0' || (objective.caption[0] != '$' && objective.caption[0] != '\0')) {
                return false;
            }
        }
        for (std::size_t i = 0; i < binding.nisSceneCount; ++i) {
            if (binding.nisScenes[i][0] == '\0') {
                return false;
            }
        }
    }
    for (const SpawnSet& spawn : kSpawnSets) {
        if (spawn.name == nullptr || spawn.name[0] == '\0' ||
            spawn.gameEntry < 0) {
            return false;
        }
        for (int axis = 0; axis < 3; ++axis) {
            if (!(spawn.bboxMin[axis] <= spawn.bboxMax[axis])) {
                return false;
            }
        }
    }
    return true;
}

} // namespace sdie::skookum

extern "C" {

int sdie_skookum_definition_count() {
    std::size_t count = 0;
    sdie::skookum::missionDefinitions(count);
    return static_cast<int>(count);
}

int sdie_skookum_binding_count() {
    std::size_t count = 0;
    sdie::skookum::missionBindings(count);
    return static_cast<int>(count);
}

int sdie_skookum_binding_entry(int bindingIndex) {
    std::size_t count = 0;
    const sdie::skookum::MissionBinding* all =
        sdie::skookum::missionBindings(count);
    if (bindingIndex < 0 ||
        static_cast<std::size_t>(bindingIndex) >= count) {
        return -1;
    }
    return all[bindingIndex].entries[0].globalEntry;
}

int sdie_skookum_binding_objective_count(int bindingIndex) {
    std::size_t count = 0;
    const sdie::skookum::MissionBinding* all =
        sdie::skookum::missionBindings(count);
    if (bindingIndex < 0 ||
        static_cast<std::size_t>(bindingIndex) >= count) {
        return -1;
    }
    return static_cast<int>(all[bindingIndex].objectiveCount);
}

int sdie_skookum_binding_nis_count(int bindingIndex) {
    std::size_t count = 0;
    const sdie::skookum::MissionBinding* all =
        sdie::skookum::missionBindings(count);
    if (bindingIndex < 0 ||
        static_cast<std::size_t>(bindingIndex) >= count) {
        return -1;
    }
    return static_cast<int>(all[bindingIndex].nisSceneCount);
}

const char* sdie_skookum_definition_name(int definitionIndex) {
    std::size_t count = 0;
    const sdie::skookum::MissionDefinition* all =
        sdie::skookum::missionDefinitions(count);
    if (definitionIndex < 0 ||
        static_cast<std::size_t>(definitionIndex) >= count) {
        return nullptr;
    }
    return all[definitionIndex].name;
}

int sdie_skookum_definition_child_count(int definitionIndex) {
    std::size_t count = 0;
    const sdie::skookum::MissionDefinition* all =
        sdie::skookum::missionDefinitions(count);
    if (definitionIndex < 0 ||
        static_cast<std::size_t>(definitionIndex) >= count) {
        return -1;
    }
    return static_cast<int>(all[definitionIndex].childCount);
}

int sdie_skookum_definition_prereq_count(int definitionIndex) {
    std::size_t count = 0;
    const sdie::skookum::MissionDefinition* all =
        sdie::skookum::missionDefinitions(count);
    if (definitionIndex < 0 ||
        static_cast<std::size_t>(definitionIndex) >= count) {
        return -1;
    }
    return static_cast<int>(all[definitionIndex].prerequisiteCount);
}

const char* sdie_skookum_definition_prereq(int definitionIndex,
                                           int prereqIndex) {
    std::size_t count = 0;
    const sdie::skookum::MissionDefinition* all =
        sdie::skookum::missionDefinitions(count);
    if (definitionIndex < 0 ||
        static_cast<std::size_t>(definitionIndex) >= count ||
        prereqIndex < 0 ||
        static_cast<std::size_t>(prereqIndex) >=
            all[definitionIndex].prerequisiteCount) {
        return nullptr;
    }
    return all[definitionIndex].prerequisites[prereqIndex];
}

} // extern "C"
