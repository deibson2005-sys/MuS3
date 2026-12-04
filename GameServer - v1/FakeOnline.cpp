#define CA_MAP_RANGE(x) ((x) == 18)
#define CC_MAP_RANGE(x) ((x) == 11)
#define IT_MAP_RANGE(x) ((x) == 41 || (x) == 42 || (x) == 43 || (x) == 44 || (x) == 45 || (x) == 46)
#define DA_MAP_RANGE(x) ((x) == 52)
#define DG_MAP_RANGE(x) ((x) == 53)
#define IG_MAP_RANGE(x) ((x) == 55)




#include "stdafx.h"
#include "FakeOnline.h"
#include "ItemManager.h"
#include "Map.h"
//#include "MasterSkillTree.h"
#include "Notice.h"
#include "SkillManager.h"
#include "SocketManager.h"
#include "Viewport.h"
//#include "Reconnect.h"
#include "Util.h"
#include "Path.h"
#include "Party.h"
#include "EffectManager.h"
#include "MapManager.h"
#include "Message.h"
#include "Monster.h"
#include "DSProtocol.h"
//#include <iomanip>
//#include <stdlib.h>
#include "Quest.h"
#include "QuestObjective.h"
#include <list>
#include <string>
#include <ctype.h>
#include <map>
#include "JSProtocol.h"
#include "ObjectManager.h"
#include "OfflineMode.h"
#include "Move.h"
#include "CommandManager.h"
#include "Protocol.h"
#include "Gate.h"
#include "ItemLevel.h"
#include "ServerInfo.h"
#include "MapServerManager.h"
#include "CustomAttack.h"
#include "Attack.h"
#include "Log.h" // Para gLog u otra utilidad de logging
#include "User.h"
#include "Item.h"
#include "pugixml.hpp"



#if USE_FAKE_ONLINE == TRUE

//========================================================================================================================
CFakeOnline s_FakeOnline;

std::vector<std::string> g_BotPhrasesGeneral;
std::vector<std::string> g_BotPhrasesNear;
std::vector<std::string> g_BotPhrasesInParty;
std::map<int, std::vector<std::string>> g_BotPhrasesByMap;


CFakeOnline::CFakeOnline() // OK
{
	this->m_Data.clear();
	this->IndexMsgMax = 0;
	this->IndexMsgMin = 0;
	this->InitializeBotPhrases();
	for (int i = 0; i < MAX_OBJECT; ++i)																												 
	{
		this->m_dwLastCommentTick[i] = 0;
	}

}

//========================================================================================================================

void CFakeOnline::LoadFakeData(char* path)
{
	this->m_Data.clear();
	this->IndexMsgMax = 0;
	this->IndexMsgMin = 0;
	LoadBotPhrasesFromFile(".\\BotPhrases.txt");

	LogAdd(LOG_BLACK, "[FakeOnline] Starting XML load from: %s", path);

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(path);

	if (res.status != pugi::status_ok)
	{
		ErrorMessageBox("[FakeOnline] File %s load fail. Error: %s", path, res.description());
		return;
	}

	LogAdd(LOG_BLACK, "[FakeOnline] XML file loaded successfully");

	// Load message indices
	pugi::xml_node Recipe = file.child("MSGThongBao");
	if (!Recipe)
	{
		LogAdd(LOG_RED, "[FakeOnline] ERROR: MSGThongBao node not found!");
	}
	else
	{
		this->IndexMsgMin = Recipe.attribute("IndexMesMin").as_int();
		this->IndexMsgMax = Recipe.attribute("IndexMesMax").as_int();
		LogAdd(LOG_BLACK, "[FakeOnline] Message indices loaded - Min: %d, Max: %d", this->IndexMsgMin, this->IndexMsgMax);
	}

	pugi::xml_node oFakeOnlineData = file.child("FakeOnlineData");
	if (!oFakeOnlineData)
	{
		LogAdd(LOG_RED, "[FakeOnline] ERROR: FakeOnlineData node not found!");
		return;
	}

	LogAdd(LOG_BLACK, "[FakeOnline] Starting to parse bot entries...");

	for (pugi::xml_node rInfoData = oFakeOnlineData.child("Info"); rInfoData; rInfoData = rInfoData.next_sibling())
	{
		OFFEXP_DATA info;
		memset(&info, 0, sizeof(info));

		strncpy(info.Account, rInfoData.attribute("Account").as_string(), sizeof(info.Account));
		LogAdd(LOG_BLACK, "[FakeOnline] Reading bot - Account: %s", info.Account);

		strncpy(info.Password, rInfoData.attribute("Password").as_string(), sizeof(info.Password));
		strncpy(info.Name, rInfoData.attribute("Name").as_string(), sizeof(info.Name));
		LogAdd(LOG_BLACK, "[FakeOnline] Name: %s", info.Name);

		info.SkillID = rInfoData.attribute("SkillID").as_int();
		info.UseBuffs[0] = rInfoData.attribute("UseBuffs_0").as_int();
		info.UseBuffs[1] = rInfoData.attribute("UseBuffs_1").as_int();
		info.UseBuffs[2] = rInfoData.attribute("UseBuffs_2").as_int();
		LogAdd(LOG_BLACK, "[FakeOnline] SkillID: %d, Buffs: %d,%d,%d", info.SkillID, info.UseBuffs[0], info.UseBuffs[1], info.UseBuffs[2]);

		info.GateNumber = rInfoData.attribute("GateNumber").as_int();
		info.MapX = rInfoData.attribute("MapX").as_int();
		info.MapY = rInfoData.attribute("MapY").as_int();
		LogAdd(LOG_BLACK, "[FakeOnline] Gate: %d, Position: %d,%d", info.GateNumber, info.MapX, info.MapY);

		info.PhamViTrain = rInfoData.attribute("PhamViTrain").as_int();
		info.MoveRange = rInfoData.attribute("MoveRange").as_int();
		info.TimeReturn = rInfoData.attribute("TimeReturn").as_int();
		LogAdd(LOG_BLACK, "[FakeOnline] Ranges - PhamViTrain: %d, Move: %d, TimeReturn: %d", info.PhamViTrain, info.MoveRange, info.TimeReturn);

		info.TuNhatItem = rInfoData.attribute("TuNhatItem").as_int();
		info.TuDongReset = rInfoData.attribute("TuDongReset").as_int();
		info.PartyMode = rInfoData.attribute("PartyMode").as_int();
		info.PVPMode = rInfoData.attribute("PVPMode").as_int();
		info.PostKhiDie = rInfoData.attribute("PostKhiDie").as_int();
		LogAdd(LOG_BLACK, "[FakeOnline] Modes - TuNhat: %d, AutoReset: %d, Party: %d, PVP: %d, PostDie: %d",
			info.TuNhatItem, info.TuDongReset, info.PartyMode, info.PVPMode, info.PostKhiDie);

		LogAdd(LOG_BLACK, "[FakeOnline] Inserting bot into map...");
		this->m_Data.insert(std::pair<std::string, OFFEXP_DATA>(info.Account, info));
		LogAdd(LOG_GREEN, "[FakeOnline] Bot '%s' added successfully!", info.Name);
	}

	LogAdd(LOG_BLUE, "[FakeOnline] Load Data OK - Total bots: %d", this->m_Data.size());
}

// --- NUEVA FUNCIN ---
void CFakeOnline::InitializeBotPhrases()
{
	this->m_BotPhrases.clear();
	this->m_BotPhrases.push_back("Hola a todos!");
	this->m_BotPhrases.push_back("Que buen Server!");
	this->m_BotPhrases.push_back("Alguien para party?");
	this->m_BotPhrases.push_back("Esa gente, En qu estn?");
	this->m_BotPhrases.push_back("Vamos a Icarus al fondo!");
	this->m_BotPhrases.push_back("Pueden crear guas en el foro?");
	this->m_BotPhrases.push_back("De dnde son?");
	this->m_BotPhrases.push_back("Necesitan ayuda?");
	this->m_BotPhrases.push_back("Solo aqu me relajo como cuando nio");
	this->m_BotPhrases.push_back("Cuando sea 1er puesto har PVP");
	this->m_BotPhrases.push_back("Saludos people");
	this->m_BotPhrases.push_back("Alguien de Argentina?");
	this->m_BotPhrases.push_back("party?");
	this->m_BotPhrases.push_back("Cmo veo la hora de los eventos?");
	this->m_BotPhrases.push_back("Vamos a Kubera gente!");
	this->m_BotPhrases.push_back("Recin lleg del trabajo");
	this->m_BotPhrases.push_back("Yo tambin");
	this->m_BotPhrases.push_back("Dnde can joyas?");
	this->m_BotPhrases.push_back("Hay buenos premios en los bosses");
	this->m_BotPhrases.push_back("Es fase beta?");
	this->m_BotPhrases.push_back("Acepto party");
	this->m_BotPhrases.push_back("Llegando de la chamba bateria");
	this->m_BotPhrases.push_back("Todos se conocen?");
	this->m_BotPhrases.push_back("De qu mu vienen?");
	this->m_BotPhrases.push_back("Recuerdo jugar Mu Global");
	this->m_BotPhrases.push_back("Cuando escucho el sonido de una joya me relajo");
	this->m_BotPhrases.push_back("De qu parte?");
	this->m_BotPhrases.push_back("Quin es el admin?");
	this->m_BotPhrases.push_back("Algunos piensan que somos nerds jaja");
	this->m_BotPhrases.push_back("A mi no me importa lo que otro piense");
	this->m_BotPhrases.push_back("Van a jugar GTA 6?");
	this->m_BotPhrases.push_back("Cunto esta el set full de primer nivel?");
	this->m_BotPhrases.push_back("Creo que el admin hace en vivo los Sbados");
	this->m_BotPhrases.push_back("Me vacila el estilo clsico season 6 con mapas nuevos");
	this->m_BotPhrases.push_back("Si, adems es full hd");
	this->m_BotPhrases.push_back("Los pokemon mascota dan risa");
	this->m_BotPhrases.push_back("Pika Pika, pika piii");
	this->m_BotPhrases.push_back("jajaja");
	this->m_BotPhrases.push_back("T_T");
	this->m_BotPhrases.push_back("Amanecida");
	this->m_BotPhrases.push_back("Cul es la tienda de este MU?");
	this->m_BotPhrases.push_back("Cmo compra ropa full gentita?");
	this->m_BotPhrases.push_back("An no creo que dure este server pero esta bonito");
	this->m_BotPhrases.push_back("Alguna elf de energa?");
	this->m_BotPhrases.push_back("Me falta an subir de nivel");
	this->m_BotPhrases.push_back("Cmo se hace el reset?");
	this->m_BotPhrases.push_back("Cunto tiempo tiene el MU?");
	this->m_BotPhrases.push_back("Son Peruanos?");
	this->m_BotPhrases.push_back("Osea, alucina broooo");
	this->m_BotPhrases.push_back("Subo de nivel mientrs trabajo");
	this->m_BotPhrases.push_back("Creo que hay Mxicanos y Uruguayos");
	this->m_BotPhrases.push_back("No mames wey");
	this->m_BotPhrases.push_back("No contaban con mi astucia");
	this->m_BotPhrases.push_back("Por fin reset");
	this->m_BotPhrases.push_back("Hay monturas creo?");
	this->m_BotPhrases.push_back("Quin me regala una charmander?");
	this->m_BotPhrases.push_back("Voy a decirle al admin que traiga a Saidoc");
	this->m_BotPhrases.push_back("Ahahah");
	this->m_BotPhrases.push_back("-_-");
	this->m_BotPhrases.push_back("vieja escuela");
	this->m_BotPhrases.push_back("Hablen en privado");
	this->m_BotPhrases.push_back("Summoner por ah?");
	this->m_BotPhrases.push_back("Ven ps");
	this->m_BotPhrases.push_back("jaja me confund");
	this->m_BotPhrases.push_back("Usa el whisper ps gil");
	this->m_BotPhrases.push_back("Sanazo");
	this->m_BotPhrases.push_back("Habla pavo ranger");
	this->m_BotPhrases.push_back("Y ese alucinado?");
	this->m_BotPhrases.push_back("La gente viene a bajar su pepa");
	this->m_BotPhrases.push_back("Mi gato no me deja de seguir");
	this->m_BotPhrases.push_back("Viva Peter Castle");
	this->m_BotPhrases.push_back("Nada de poltica aqu");
	this->m_BotPhrases.push_back("Queremos un Alan Garca 2");
	this->m_BotPhrases.push_back("Hablen de Mu ps");
	this->m_BotPhrases.push_back("Mu antes fue un continente al frente del Callao");
	this->m_BotPhrases.push_back("si escuche algo");
	this->m_BotPhrases.push_back("me confundo al usar el whisper");
	this->m_BotPhrases.push_back("Creo que donar");
	this->m_BotPhrases.push_back("Salud");
	this->m_BotPhrases.push_back("Estoy con unas heineken");
	this->m_BotPhrases.push_back("Yo con Pilsen");
	this->m_BotPhrases.push_back("Whisky ps");
	this->m_BotPhrases.push_back("Dnde se sube ms rpido?");
	this->m_BotPhrases.push_back("Surco o Miraflores?");
	this->m_BotPhrases.push_back("En un toque voy al gym");
	this->m_BotPhrases.push_back("En mi jato tengo un mini gimnasio");
	this->m_BotPhrases.push_back("Quin creo este MU?");
	this->m_BotPhrases.push_back("Me vacilan los monster en hd");
	this->m_BotPhrases.push_back("Traer a mi clan");
	this->m_BotPhrases.push_back("Hacen cosplay?");
	this->m_BotPhrases.push_back("Verdad, Venden polos de MU?");
	this->m_BotPhrases.push_back("Mi flaca me no deja jugar");
	this->m_BotPhrases.push_back("Ando comiendo y jugando");
	this->m_BotPhrases.push_back("Hagan en vivo ps");
	this->m_BotPhrases.push_back("Quiero show");
	this->m_BotPhrases.push_back("Me voy hacer un caf");
	this->m_BotPhrases.push_back("cuenten algo ps");
	this->m_BotPhrases.push_back("Dicen que el MU es de antes del dilivuo de Noe");
	this->m_BotPhrases.push_back("Ser que MU existio de verdad?");
	this->m_BotPhrases.push_back("Elegancia de francia");
	this->m_BotPhrases.push_back("Siempre papi nunca inpapi");
	this->m_BotPhrases.push_back("lo bueno que hay gente no como otros");
	this->m_BotPhrases.push_back("Otros mu tienen puros bots");
	this->m_BotPhrases.push_back("Es que no saben mantener a su gente ps");
	this->m_BotPhrases.push_back("si me di cuenta");
	this->m_BotPhrases.push_back("si ps se anian");
	this->m_BotPhrases.push_back("Habla ps ensalada");
	this->m_BotPhrases.push_back("Che");
	this->m_BotPhrases.push_back("Cabrito");
	this->m_BotPhrases.push_back("Pronto me ir de viaje para relax");
	this->m_BotPhrases.push_back("El sbado la hago si o si");
	this->m_BotPhrases.push_back("Buenos eventos");
	this->m_BotPhrases.push_back("Che boludo");
	this->m_BotPhrases.push_back("Se va a tomar su matecito");
	this->m_BotPhrases.push_back("Aceptan mercadopago?");
	this->m_BotPhrases.push_back("Vamos a otro mapa");
	this->m_BotPhrases.push_back("Vamos a los mapas nuevos");
	this->m_BotPhrases.push_back("Dnde hago master level?");
	this->m_BotPhrases.push_back("De ley los recomiendo");
	this->m_BotPhrases.push_back("Dejar de jugar el  otro mu");
	this->m_BotPhrases.push_back("Alguien para party con buff?");
	this->m_BotPhrases.push_back("Quiero un pet");
	this->m_BotPhrases.push_back("Dnde consigo las alas nuevas?");
	this->m_BotPhrases.push_back("Qu mapa recomiendan para nuevos?");
	this->m_BotPhrases.push_back("Ayuda ps");
	this->m_BotPhrases.push_back("Qu as estamos bro?");
	this->m_BotPhrases.push_back("Bro");
	this->m_BotPhrases.push_back("Hermano ven");
	this->m_BotPhrases.push_back("Ya tengo mi set full");
	this->m_BotPhrases.push_back("Compre mi vip a 5 dlares mensual");
	this->m_BotPhrases.push_back("Apoyen porque si pasa este MU");
	this->m_BotPhrases.push_back("Mu aprobado");
	this->m_BotPhrases.push_back("Alguien tiene alguna anecdota en MU?");
	this->m_BotPhrases.push_back("Paraaaaaaaaaa che");
	this->m_BotPhrases.push_back("San Isidro presente desde mi piscina");
	this->m_BotPhrases.push_back("Ando en avin");
	this->m_BotPhrases.push_back("Deben hacer este mu para celular");


	// Puedes cambiar estas frases por las que prefieras
}
// --- FIN NUEVA FUNCIN ---

// --- NUEVA FUNCIN ---

// --- FIN NUEVA FUNCIN ---
void CFakeOnline::RestoreFakeOnline()
{
	LogAdd(LOG_BLACK, "[FakeOnline] ===== RestoreFakeOnline() STARTED =====");
	LogAdd(LOG_BLACK, "[FakeOnline] Total bots in m_Data: %d", this->m_Data.size());

	int count = 0;
	int skipped = 0;
	int added = 0;

	for (std::map<std::string, OFFEXP_DATA>::iterator it = this->m_Data.begin();
		it != this->m_Data.end(); it++)
	{
		count++;
		LogAdd(LOG_BLACK, "[FakeOnline] [%d/%d] Processing Account: %s, Name: %s",
			count, this->m_Data.size(), it->second.Account, it->second.Name);

		if (gObjFindByAcc(it->second.Account) != 0)
		{
			skipped++;
			LogAdd(LOG_BLUE, "[FakeOnline] Account %s already online, skipping", it->second.Account);
			continue;
		}

		int aIndex = gObjAddSearch(0, "127.0.0.1");
		LogAdd(LOG_BLACK, "[FakeOnline] Available slot index: %d", aIndex);

		if (aIndex >= 0)
		{
			char account[11] = { 0 };
			memcpy(account, it->second.Account, (sizeof(account) - 1));
			char password[11] = { 0 };
			memcpy(password, it->second.Password, (sizeof(password) - 1));

			LogAdd(LOG_BLACK, "[FakeOnline] Initializing bot object...");
			gObjAdd(0, "127.0.0.1", aIndex);

			// Mark as FakeOnline bot
			gObj[aIndex].IsFakeOnline = 1;
			gObj[aIndex].FakeOnline = 1;
			gObj[aIndex].Socket = INVALID_SOCKET;
			gObj[aIndex].Connected = OBJECT_CONNECTED;

			// Set account info
			memcpy(gObj[aIndex].Account, account, sizeof(gObj[aIndex].Account));
			memcpy(gObj[aIndex].Password, password, sizeof(gObj[aIndex].Password));

			// Set connection properties
			gObj[aIndex].LoginMessageSend = 2;
			gObj[aIndex].LoginMessageCount = 1;
			gObj[aIndex].ConnectTickCount = GetTickCount();
			gObj[aIndex].ClientTickCount = GetTickCount();
			gObj[aIndex].ServerTickCount = GetTickCount();
			gObj[aIndex].MapServerMoveRequest = 0;
			gObj[aIndex].LastServerCode = -1;
			gObj[aIndex].DestMap = -1;
			gObj[aIndex].DestX = 0;
			gObj[aIndex].DestY = 0;

			LogAdd(LOG_BLACK, "[FakeOnline] Creating fake JoinServer auth response...");

			// Create fake JoinServer success response
			SDHP_CONNECT_ACCOUNT_RECV pMsg;
			memset(&pMsg, 0, sizeof(pMsg));

			pMsg.index = aIndex;
			pMsg.result = 1; // Success
			pMsg.BlockCode = 0;
			pMsg.AccountLevel = 0; // Normal account, adjust if needed
			memcpy(pMsg.account, account, sizeof(pMsg.account));
			memcpy(pMsg.PersonalCode, "0000000000", sizeof(pMsg.PersonalCode));
			memcpy(pMsg.AccountExpireDate, "2099-12-31", sizeof(pMsg.AccountExpireDate));

			LogAdd(LOG_BLACK, "[FakeOnline] Calling JGConnectAccountRecv with fake auth packet...");
			JGConnectAccountRecv(&pMsg);

			gObj[aIndex].Socket = INVALID_SOCKET;

			added++;
			LogAdd(LOG_GREEN, "[FakeOnline] [TK: %s NV: %s] Bot authenticated successfully!",
				it->second.Account, it->second.Name);
		}
		else
		{
			LogAdd(LOG_RED, "[FakeOnline] ERROR - No available slot for account: %s", it->second.Account);
		}
	}

	LogAdd(LOG_GREEN, "[FakeOnline] ===== RestoreFakeOnline() FINISHED =====");
	LogAdd(LOG_GREEN, "[FakeOnline] Summary - Total: %d, Added: %d, Skipped: %d", count, added, skipped);
}
OFFEXP_DATA* CFakeOnline::GetOffExpInfo(LPOBJ lpObj)
{
	std::map<std::string, OFFEXP_DATA>::iterator it = this->m_Data.find(lpObj->Account);

	if (it != this->m_Data.end())
	{
		if (strcmp(lpObj->Name, it->second.Name) == 0)
		{
			return &it->second;

		}
	}

	return 0;
}


OFFEXP_DATA* CFakeOnline::GetOffExpInfoByAccount(LPOBJ lpObj)
{
	std::map<std::string, OFFEXP_DATA>::iterator it = this->m_Data.find(lpObj->Account);

	if (it != this->m_Data.end())
	{
		return &it->second;
	}

	return 0;
}


void FakeAnimationMove(int aIndex, int x, int y, bool dixa)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (OBJECT_RANGE(aIndex) == 0)


	{


		return;


	}

	int map_num = lpObj->Map;






	if (MAP_RANGE(map_num) == 0)


	{


		return;


	}

	if (lpObj->RegenOk > 0)
	{
		return;
	}

	if (lpObj->Teleport != 0)
	{
		return;
	}

	if (gObjCheckMapTile(lpObj, 1) != 0)
	{
		return;
	}


	if (gEffectManager->CheckStunEffect(lpObj) != 0 || gEffectManager->CheckImmobilizeEffect(lpObj) != 0)
	{
		return;
	}

	if (lpObj->SkillSummonPartyTime != 0)
	{
		lpObj->SkillSummonPartyTime = 0;
		gNotice->GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage->GetMessageA(272));
	}

	// Store old position for map attribute update

	int oldX = lpObj->X;

	int oldY = lpObj->Y;

	// Simple direct teleport for bots - no path calculation needed


	lpObj->Dir = 0;
	lpObj->Rest = 0;
	lpObj->PathCur = 0;
	lpObj->PathCount = 0;
	lpObj->LastMoveTime = GetTickCount();

	memset(lpObj->PathX, 0, sizeof(lpObj->PathX));

	memset(lpObj->PathY, 0, sizeof(lpObj->PathY));

	memset(lpObj->PathOri, 0, sizeof(lpObj->PathOri));

	lpObj->TX = x;
	lpObj->TY = y;
	lpObj->PathStartEnd = 1;
	lpObj->PathX[0] = x;
	lpObj->PathY[0] = y;
	lpObj->PathDir[0] = lpObj->Dir;

	gMap[map_num].DelStandAttr(oldX, oldY);

	// Set new position
	// Handle random movement if dixa is true



	if (dixa == true) {



		int RandX = rand() % 3 + 1;


		int RandY = rand() % 3 + 1;

		int newX = lpObj->X;


		int newY = lpObj->Y;


		if (x > lpObj->X) {


			newX = lpObj->X + RandX;


		}


		else if (x < lpObj->X) {


			newX = lpObj->X - RandX;


		}


		if (y > lpObj->Y) {


			newY = lpObj->Y + RandY;


		}


		else if (y < lpObj->Y) {


			newY = lpObj->Y - RandY;



		}





		// Bounds check for coordinates (map is typically 256x256)


		if (newX >= 0 && newX < 256 && newY >= 0 && newY < 256) {


			BYTE attr = gMap[map_num].GetAttr(newX, newY);


			if ((attr & 1) == 0) {


				lpObj->X = newX;


				lpObj->Y = newY;


			}


		}


	}


	else {


		// Direct position set with bounds check



		if (x >= 0 && x < 256 && y >= 0 && y < 256) {


			lpObj->X = x;


			lpObj->Y = y;


		}

	}





	lpObj->TX = lpObj->X;


	lpObj->TY = lpObj->Y;


	lpObj->OldX = lpObj->X;


	lpObj->OldY = lpObj->Y;
	lpObj->ViewState = 0;

	gMap[map_num].SetStandAttr(lpObj->X, lpObj->Y);

	PMSG_MOVE_SEND pMsg;

	pMsg.header.set(PROTOCOL_CODE1, sizeof(pMsg));

	pMsg.index[0] = SET_NUMBERHB(lpObj->Index);

	pMsg.index[1] = SET_NUMBERLB(lpObj->Index);

	pMsg.x = (BYTE)lpObj->X;

	pMsg.y = (BYTE)lpObj->Y;

	pMsg.dir = lpObj->Dir << 4;

	// Safety check: ensure VpPlayer2 is valid before iterating



	if (lpObj->VpPlayer2 == NULL)


	{


		LogAdd(LOG_RED, "[FakeOnline][ERROR] VpPlayer2 is NULL for bot %s", lpObj->Name);


		return;


	}


	for (int n = 0; n < MAX_VIEWPORT; n++)
	{
		if (lpObj->VpPlayer2[n].type == OBJECT_USER && lpObj->VpPlayer2[n].state != VIEWPORT_NONE)
		{
			int viewIndex = lpObj->VpPlayer2[n].index;

			if (OBJECT_RANGE(viewIndex) != 0 && gObj[viewIndex].Connected == OBJECT_ONLINE && gObj[viewIndex].IsFakeOnline == 0)
			{
				DataSend(viewIndex, (BYTE*)&pMsg, pMsg.header.size);
			}
		}
	}
}
void FakeAutoRepair(int aIndex)
{
	if (!gObjIsConnectedGP(aIndex))
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];


	// Safety check: Ensure inventory is allocated


	if (lpObj->Inventory == NULL || lpObj->Inventory1 == NULL)


	{


		return;


	}

	for (int n = 0; n < INVENTORY_WEAR_SIZE; ++n)
	{
		if (lpObj->Inventory[n].IsItem() != 0)
		{
			int money = gItemManager->RepairItem(lpObj, &lpObj->Inventory[n], n, 1, 0);

			if (money != 0)
			{
				gObjectManager->CharacterCalcAttribute(aIndex);
			}
		}
	}
}

void CFakeOnline::FakeAttackProc(LPOBJ lpObj) // OK
{
	if (lpObj->IsFakeOnline != 0)
	{
		lpObj->CheckSumTime = GetTickCount();
		lpObj->ConnectTickCount = GetTickCount();
	}
}
void CFakeOnline::OnAttackAlreadyConnected(LPOBJ lpObj) // OK
{
	if (lpObj->IsFakeOnline != 0)
	{
		lpObj->IsFakeOnline = 0;
		gObjDel(lpObj->Index);
	}
}
void CFakeOnline::Attack(int aIndex)
{
	if (OBJMAX_RANGE(aIndex) == FALSE)
	{
		return;
	}

	if (!gObjIsConnectedGP(aIndex))
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->IsFakeOnline == 0)
	{
		return;
	}

	// Safety check: Ensure viewport is allocated
	if (lpObj->VpPlayer2 == NULL)
	{
		LogAdd(LOG_RED, "[FakeOnline][ERROR] Bot %s has NULL VpPlayer2!", lpObj->Name);
		return;
	}

	// Safety check: Ensure skill array is allocated



	if (lpObj->Skill == NULL)


	{


		LogAdd(LOG_RED, "[FakeOnline][ERROR] Bot %s has NULL Skill array!", lpObj->Name);


		return;


	}

	if (!lpObj->IsFakeRegen)
	{
		return;
	}

	if (lpObj->State == OBJECT_DELCMD || lpObj->DieRegen != 0 || lpObj->Teleport != 0) {
		return;
	}

	if (gServerInfo->InSafeZone(aIndex) == true)
	{
		return;
	}



	this->SuDungMauMana(aIndex);

	this->TuDongBuffSkill(aIndex);

	this->TuDongDanhSkill(aIndex);

	//FakeAutoRepair(aIndex);
}


bool FakeisJewels(int index)
{
	if (index == GET_ITEM(12, 15) ||
		index == GET_ITEM(14, 13) ||
		index == GET_ITEM(14, 14) ||
		index == GET_ITEM(14, 16) ||
		index == GET_ITEM(14, 22) ||
		index == GET_ITEM(14, 31) ||
		index == GET_ITEM(14, 42))
	{
		return true;
	}

	return false;
}

bool FakeitemListPickUp(int Index, int Level, LPOBJ lpObj)
{
	for (int i = 0; i < lpObj->ObtainPickExtraCount; i++)
	{
		if (strstr(gItemLevel->GetItemName(Index, Level), lpObj->ObtainPickItemList[i]) != NULL)
		{
			return true;
		}
	}
	return false;
}

int CFakeOnline::NhatItem(int aIndex)
{
	if (OBJMAX_RANGE(aIndex) == FALSE)
	{
		return 0;
	}

	if (!gObjIsConnectedGP(aIndex))
	{
		return 0;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->IsFakeOnline == 0)
	{
		return 0;
	}

	if (lpObj->State == OBJECT_DELCMD || lpObj->DieRegen != 0 || lpObj->Teleport != 0) {
		return 0;
	}

	if (gServerInfo->InSafeZone(aIndex) == true)
	{
		//this->OnHelperpAlreadyConnected(lpObj);
		return 0;
	}


	CMapItem * lpMapItem;

	int distance = lpObj->ObtainRange;

	int map_num = gObj[aIndex].Map;

	if (gObj[aIndex].DieRegen != 0)
	{
		return 0;
	}

	if (MAP_RANGE(map_num) == FALSE)
	{
		return 0;
	}

	int OldX;
	int OldY;
	bool PickItem;

	for (int n = 0; n < MAX_MAP_ITEM; n++)
	{
		PickItem = false;

		lpMapItem = &gMap[map_num].m_Item[n];

		if (lpMapItem->IsItem() == TRUE  && lpMapItem->m_Give == false && lpMapItem->m_Live == true)
		{
			int dis = (int)sqrt((float)((lpObj->X - lpMapItem->m_X) * (lpObj->X - lpMapItem->m_X) + (lpObj->Y - lpMapItem->m_Y) * (lpObj->Y - lpMapItem->m_Y)));

			if (dis > distance)
			{
				continue;
			}
			OldX = lpObj->X;
			OldY = lpObj->Y;
			if (lpObj->ObtainPickSelected == 1)
			{
				if ((lpObj->ObtainPickMoney == 1 && lpMapItem->m_Index == GET_ITEM(14, 15))
					|| (lpObj->ObtainPickExcellent == 1 && lpMapItem->m_NewOption > 0)
					|| (lpObj->ObtainPickAncient == 1 && lpMapItem->m_SetOption > 0)
					|| (lpObj->ObtainPickJewels == 1 && FakeisJewels(lpMapItem->m_Index) == true))
				{
					PickItem = true;
					FakeAnimationMove(lpObj->Index, lpMapItem->m_X, lpMapItem->m_Y, false);
				}
				else if (lpObj->ObtainPickExtra == 1)
				{
					if (FakeitemListPickUp(lpMapItem->m_Index, lpMapItem->m_Level, lpObj) == true)
					{
						PickItem = true;
						FakeAnimationMove(lpObj->Index, lpMapItem->m_X, lpMapItem->m_Y, false);
					}
				}
				else
				{
					PickItem = false;
					continue;
				}
			}
			else
			{
				PickItem = false;
				continue;
			}

			if (PickItem == false)
			{
				continue;
			}

			if (lpObj->X == lpMapItem->m_X && lpObj->Y == lpMapItem->m_Y)
			{
				//zen item
				if (lpMapItem->m_Index == GET_ITEM(14, 15))
				{
					if (lpObj->ObtainPickMoney == 1)
					{
						gMap[map_num].ItemGive(aIndex, n);

						if (!gObjCheckMaxMoney(aIndex, lpMapItem->m_BuyMoney))
						{
							if (lpObj->Money < MAX_MONEY)
							{
								lpObj->Money = MAX_MONEY;
								continue;
							}
						}
						else
						{
							lpObj->Money += lpMapItem->m_BuyMoney;
						}
						continue;
					}
				}
				//all items
				if (lpMapItem->m_QuestItem != false)
				{
					if (!gQuestObjective->CheckQuestObjectiveItemCount(lpObj, lpMapItem->m_Index, lpMapItem->m_Level))
					{
						continue;
					}
				}

				CItem item = (*lpMapItem);

				BYTE result = gItemManager->InventoryInsertItemStack(&gObj[aIndex], lpMapItem);
				if (result != 0xFF)
				{
					//gPickup.MsgPickUpProc(aIndex,&item);//Thong Bao Khi nhat Item
					gMap[map_num].ItemGive(aIndex, n);
					{
						BYTE pos = gItemManager->InventoryInsertItem(aIndex, item);
						if (pos != 0xFF)
						{
							::GCPartyItemInfoSend(aIndex, lpMapItem);
						}

					}
				}
			}
		}
	}

	return 1;
}
void CFakeOnline::PostChatMSG(LPOBJ lpObj)
{
	OFFEXP_DATA *info = s_FakeOnline.GetOffExpInfo(lpObj);
	if (info != 0 && lpObj->Socket == INVALID_SOCKET)
	{
		if (info->PostKhiDie == 1) {
			Sleep(100);
			if (gServerInfo->m_CommandPostType == 0)
			{
				PostMessage1(lpObj->Name, gMessage->GetMessageA(69), gMessage->GetMessageA(rand() % (this->IndexMsgMax - this->IndexMsgMin + 1) + this->IndexMsgMin));
			}
			else if (gServerInfo->m_CommandPostType == 1)
			{
				PostMessage2(lpObj->Name, gMessage->GetMessageA(69), gMessage->GetMessageA(rand() % (this->IndexMsgMax - this->IndexMsgMin + 1) + this->IndexMsgMin));
			}
			else if (gServerInfo->m_CommandPostType == 2)
			{
				PostMessage3(lpObj->Name, gMessage->GetMessageA(69), gMessage->GetMessageA(rand() % (this->IndexMsgMax - this->IndexMsgMin + 1) + this->IndexMsgMin));
			}
			else if (gServerInfo->m_CommandPostType == 3)
			{
				PostMessage4(lpObj->Name, gMessage->GetMessageA(69), gMessage->GetMessageA(rand() % (this->IndexMsgMax - this->IndexMsgMin + 1) + this->IndexMsgMin));
			}
			else if (gServerInfo->m_CommandPostType == 4)
			{
				GDGlobalPostSend(gMapServerManager->GetMapServerGroup(), 0, 0, lpObj->Name, gMessage->GetMessageA(rand() % (this->IndexMsgMax - this->IndexMsgMin + 1) + this->IndexMsgMin));
			}
			else if (gServerInfo->m_CommandPostType == 5)
			{
				GDGlobalPostSend(gMapServerManager->GetMapServerGroup(), 1, 0, lpObj->Name, gMessage->GetMessageA(rand() % (this->IndexMsgMax - this->IndexMsgMin + 1) + this->IndexMsgMin));
			}
			else if (gServerInfo->m_CommandPostType == 6)
			{
				GDGlobalPostSend(gMapServerManager->GetMapServerGroup(), 2, 0, lpObj->Name, gMessage->GetMessageA(rand() % (this->IndexMsgMax - this->IndexMsgMin + 1) + this->IndexMsgMin));
			}
			else if (gServerInfo->m_CommandPostType == 7)
			{
				GDGlobalPostSend(gMapServerManager->GetMapServerGroup(), 3, 0, lpObj->Name, gMessage->GetMessageA(rand() % (this->IndexMsgMax - this->IndexMsgMin + 1) + this->IndexMsgMin));
			}
		}
	}
	return;
}
int random(int minN, int maxN){
	srand((int)time(0));
	return minN + rand() % (maxN + 1 - minN);
}

void CFakeOnline::QuayLaiToaDoGoc(int aIndex)
{
	if (OBJMAX_RANGE(aIndex) == FALSE)
	{
		return;
	}

	if (!gObjIsConnectedGP(aIndex))
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->IsFakeOnline == 0)
	{
		return;
	}

	// Debug: Check for invalid states



	if (lpObj->Connected < OBJECT_LOGGED)


	{


		LogAdd(LOG_RED, "[FakeOnline][ERROR] QuayLaiToaDoGoc: Bot %s has invalid Connected state: %d", lpObj->Name, lpObj->Connected);


		return;


	}





	if (!MAP_RANGE(lpObj->Map))


	{


		LogAdd(LOG_RED, "[FakeOnline][ERROR] QuayLaiToaDoGoc: Bot %s has invalid Map: %d", lpObj->Name, lpObj->Map);


		return;


	}
	OFFEXP_DATA *info = s_FakeOnline.GetOffExpInfo(lpObj);
	if (info != 0 && lpObj->Socket == INVALID_SOCKET)
	{
		if (lpObj->State == OBJECT_DELCMD || lpObj->DieRegen != 0 || lpObj->Teleport != 0) {
			return;
		}
		int PhamViDiTrain = (int)sqrt(pow(((float)lpObj->X - (float)info->MapX), 2) + pow(((float)lpObj->Y - (float)info->MapY), 2));

		if ((GetTickCount() >= lpObj->IsFakeTimeLag + 30000) && (GetTickCount() >= lpObj->AttackCustomDelay + 30000) && lpObj->IsFakeRegen && (GetTickCount() >= lpObj->m_OfflineMoveDelay + 30000))
		{
			lpObj->IsFakeRegen = false;
			lpObj->IsFakeTimeLag = GetTickCount();
			lpObj->m_OfflineMoveDelay = GetTickCount();
			lpObj->AttackCustomDelay = GetTickCount();
			PhamViDiTrain = (lpObj->IsFakeMoveRange + 10);
			LogAdd(LOG_BLUE, "[FakeOnline][%s] Fix Lag Reset Move", lpObj->Name);
		}

		if (gGate->MapIsInGate(lpObj, info->GateNumber) == 0 || (PhamViDiTrain >= 100 && !lpObj->IsFakeRegen))
		{

			gObjMoveGate(lpObj->Index, info->GateNumber);
			LogAdd(LOG_BLUE, "[FakeOnline][%s] Move Gate", lpObj->Name);
			return;
		}
		if (GetTickCount() >= lpObj->m_OfflineTimeResetMove + 2000)
		{
			bool inSafeZone = (gServerInfo->InSafeZone(lpObj->Index) == true);



			bool farFromDest = (PhamViDiTrain >= (lpObj->IsFakeMoveRange + 5));



			if ((farFromDest && !lpObj->IsFakeRegen) || inSafeZone)
			{

				// FIX: Move step by step (1-3 units per tick) instead of accumulating 16 moves at once



				// This prevents "teleporting" and makes walking smooth like real players


				int DiChuyenX = lpObj->X;
				int DiChuyenY = lpObj->Y;
				// Calculate single step movement (1-3 units towards destination)


				// Calculate direction and step towards destination



				if (lpObj->X > info->MapX) { DiChuyenX -= random(1, 3); }


				else if (lpObj->X < info->MapX) { DiChuyenX += random(1, 3); }



				if (lpObj->Y > info->MapY) { DiChuyenY -= random(1, 3); }



				else if (lpObj->Y < info->MapY) { DiChuyenY += random(1, 3); }




				// Bounds check


				if (DiChuyenX < 0) DiChuyenX = 0;


				if (DiChuyenX > 255) DiChuyenX = 255;


				if (DiChuyenY < 0) DiChuyenY = 0;


				if (DiChuyenY > 255) DiChuyenY = 255;





				// Check if reached destination


				if (DiChuyenX == info->MapX && DiChuyenY == info->MapY) {


					lpObj->IsFakeRegen = true;


				}





				// Try to find a valid position (try up to 8 times with different directions)


				for (int n = 0; n < 8; n++)


					// Try to find a valid walkable position



					if (gMap[lpObj->Map].CheckAttr(DiChuyenX, DiChuyenY, 2) == 0 &&


						gMap[lpObj->Map].CheckAttr(DiChuyenX, DiChuyenY, 4) == 0 &&


						gMap[lpObj->Map].CheckAttr(DiChuyenX, DiChuyenY, 8) == 0)

				{
						lpObj->m_OfflineTimeResetMove = GetTickCount();



						FakeAnimationMove(lpObj->Index, DiChuyenX, DiChuyenY, true);


						LogAdd(LOG_BLUE, "[FakeOnline][%s] Walking to destination (%d/%d)", lpObj->Name, DiChuyenX, DiChuyenY);


						return;


				}
				return;

			}
			else if (!lpObj->IsFakeRegen) {

				// Bot reached destination area - enable attack mode



				LogAdd(LOG_RED, "[FakeOnline][%s] Reached destination - Setting IsFakeRegen=TRUE", lpObj->Name);

				lpObj->m_OfflineTimeResetMove = GetTickCount();
				lpObj->IsFakeRegen = true;
			}

		}

		//======================================================================
		//=============== Di Chuyen Chung Quanh Dao Map
		if (lpObj->IsFakeMoveRange != 0) {
			if (GetTickCount() >= lpObj->m_OfflineTimeResetMove + 2000 && lpObj->IsFakeRegen)
			{
				int MoveRange = 3;
				//======Move Range======//
				int maxmoverange = MoveRange * 2 + 1;
				int searchc = 10;
				while (searchc-- != 0)
				{

					// Use int for calculations to avoid overflow/underflow



					int randX = GetLargeRand() % maxmoverange;


					int randY = GetLargeRand() % maxmoverange;


					int tpx = lpObj->X - MoveRange + randX;


					int tpy = lpObj->Y - MoveRange + randY;





					// Bounds check - ensure coordinates are valid (0-255)


					if (tpx < 0 || tpx > 255 || tpy < 0 || tpy > 255)

					{
						continue; // Skip invalid coordinates

					}
					BYTE attr = gMap[lpObj->Map].GetAttr(tpx, tpy);
					//LogAdd(LOG_BLUE,"[FakeOnline]DEBUG MOVE RANGE 1");
					if ((attr & 1) != 1 && (attr & 2) != 2 && (attr & 4) != 4 && (attr & 8) != 8 && GetTickCount() >= lpObj->m_OfflineMoveDelay + 2000)
					{
						LogAdd(LOG_BLUE, "[FakeOnline] Rango de movimiento (%d,%d)", tpx, tpy);
						lpObj->m_OfflineMoveDelay = GetTickCount();
						FakeAnimationMove(lpObj->Index, (BYTE)tpx, (BYTE)tpy, false);
						return;

					}
					//=======================//
				}

			}
		}
		//=========================================================================

	}


	//================ Di CHuyen Ve Toa Do Goc Khi Den Thoi Gian Cau Hinh
	if (lpObj->DistanceReturnOn != 0)
	{
		if (GetTickCount() >= lpObj->m_OfflineTimeResetMove + 1000 + ((lpObj->DistanceMin * 60) * 1000))
		{
			if (lpObj->m_OfflineCoordX != lpObj->X && lpObj->m_OfflineCoordY != lpObj->Y)
			{
				LogAdd(LOG_BLUE, "[FakeOnline] Volver a Coordenadas de esquina (%d,%d)", lpObj->m_OfflineCoordX, lpObj->m_OfflineCoordY);
				FakeAnimationMove(lpObj->Index, lpObj->m_OfflineCoordX, lpObj->m_OfflineCoordY, false);
				return;
			}
			lpObj->m_OfflineTimeResetMove = GetTickCount();
		}


	}

}

void CFakeOnline::SuDungMauMana(int aIndex)	//-- OK
{
	if (!gObjIsConnectedGP(aIndex))
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	// Only run for FakeOnline bots


	if (lpObj->IsFakeOnline == 0)


	{


		return;


	}

	//-- AUTO POTION HP
	if (lpObj->RecoveryPotionOn != 0)
	{
		if (lpObj->Life > 0 && lpObj->Life < ((lpObj->MaxLife * lpObj->RecoveryPotionPercent) / 100))
		{
			PMSG_ITEM_USE_RECV pMsg;

			pMsg.header.set(0x26, sizeof(pMsg));

			pMsg.SourceSlot = 0xFF;

			pMsg.SourceSlot = ((pMsg.SourceSlot == 0xFF) ? gItemManager->GetInventoryItemSlot(lpObj, GET_ITEM(14, 3), -1) : pMsg.SourceSlot);

			pMsg.SourceSlot = ((pMsg.SourceSlot == 0xFF) ? gItemManager->GetInventoryItemSlot(lpObj, GET_ITEM(14, 2), -1) : pMsg.SourceSlot);

			pMsg.SourceSlot = ((pMsg.SourceSlot == 0xFF) ? gItemManager->GetInventoryItemSlot(lpObj, GET_ITEM(14, 1), -1) : pMsg.SourceSlot);

			pMsg.TargetSlot = 0xFF;

			pMsg.type = 0;

			if (INVENTORY_FULL_RANGE(pMsg.SourceSlot) != 0)
			{
				gItemManager->CGItemUseRecv(&pMsg, lpObj->Index);
			}
		}
	}

	//-- RECOVERY HEALING ELF
	if (lpObj->RecoveryHealOn != 0)
	{
		CSkill* RenderSkillHealing;

		RenderSkillHealing = gSkillManager->GetSkill(lpObj, SKILL_HEAL);

		if (RenderSkillHealing != 0)
		{
			if (lpObj->Life < ((lpObj->MaxLife * lpObj->RecoveryHealPercent) / 100))
			{
				if (gEffectManager->CheckEffect(lpObj, gSkillManager->GetSkillEffect(RenderSkillHealing->m_index)) == 0)
				{
					gSkillManager->UseAttackSkill(lpObj->Index, lpObj->Index, RenderSkillHealing);
				}
			}
		}
	}
}

void CFakeOnline::TuDongBuffSkill(int aIndex)	//-- OK
{
	if (!gObjIsConnectedGP(aIndex))
	{
		return;
	}
	LPOBJ lpObj = &gObj[aIndex];
	// Only run for FakeOnline bots



	if (lpObj->IsFakeOnline == 0)


	{


		return;


	}


	LPOBJ lpTarget;

	if (gServerInfo->InSafeZone(aIndex) == true)
	{
		return;
	}

	//-- AUTOBUFF ONLY
	if (lpObj->BuffOn != 0)
	{
		CSkill* RenderBuff;
		for (int n = 0; n < 3; n++)
		{
			// FIX: Check for valid skill ID (skip -1/65535 and 0)



			if (lpObj->BuffSkill[n] > 0 && lpObj->BuffSkill[n] < 500)
			{
				RenderBuff = gSkillManager->GetSkill(lpObj, lpObj->BuffSkill[n]);

				if (RenderBuff != 0)
				{
					if (gEffectManager->CheckEffect(lpObj, gSkillManager->GetSkillEffect(RenderBuff->m_index)) == 0)
					{
						gSkillManager->UseAttackSkill(lpObj->Index, lpObj->Index, RenderBuff); //Buff Your self
					}
				}
			}
		}
	}

	//-- PARTY MODE ON
	if (lpObj->PartyModeOn != 0 && lpObj->PartyNumber >= 0)
	{
		//-- PARTY HEAL ELF
		if (lpObj->PartyModeHealOn != 0 && lpObj->Class == CLASS_FE)
		{
			CSkill* RenderPartyHealing;

			for (int i = 0; i < MAX_PARTY_USER; i++)
			{

				if (OBJECT_RANGE(gParty->m_PartyInfo[lpObj->PartyNumber].Index[i]) != 0 && gObjCalcDistance(lpObj, &gObj[gParty->m_PartyInfo[lpObj->PartyNumber].Index[i]]) < MAX_PARTY_DISTANCE)
				{
					RenderPartyHealing = gSkillManager->GetSkill(lpObj, SKILL_HEAL);

					if (RenderPartyHealing != 0)
					{
						lpTarget = &gObj[gParty->m_PartyInfo[lpObj->PartyNumber].Index[i]];

						if (lpTarget->Index == lpObj->Index)
						{
							continue;
						}
						if (lpTarget->Life < ((lpTarget->MaxLife * lpObj->PartyModeHealPercent) / 100))
						{
							if (gEffectManager->CheckEffect(lpTarget, gSkillManager->GetSkillEffect(RenderPartyHealing->m_index)) == 0)
							{
								gSkillManager->UseAttackSkill(lpObj->Index, lpTarget->Index, RenderPartyHealing);
							}
						}
					}
				}
			}
		}
		//-- PARTY BUFF
		if (lpObj->PartyModeBuffOn != 0 && lpObj->PartyNumber >= 0)
		{
			CSkill* RenderPartyBuff;

			for (int i = 0; i < MAX_PARTY_USER; i++)
			{
				if (OBJECT_RANGE(gParty->m_PartyInfo[lpObj->PartyNumber].Index[i]) != 0 && gObjCalcDistance(lpObj, &gObj[gParty->m_PartyInfo[lpObj->PartyNumber].Index[i]]) < MAX_PARTY_DISTANCE)
				{
					for (int n = 0; n < 3; n++)
					{
						if (lpObj->BuffSkill[n] > 0)
						{
							RenderPartyBuff = gSkillManager->GetSkill(lpObj, lpObj->BuffSkill[n]);

							if (RenderPartyBuff != 0)
							{
								lpTarget = &gObj[gParty->m_PartyInfo[lpObj->PartyNumber].Index[i]];

								if (gEffectManager->CheckEffect(lpTarget, gSkillManager->GetSkillEffect(RenderPartyBuff->m_index)) == 0)
								{
									gSkillManager->UseAttackSkill(lpObj->Index, gParty->m_PartyInfo[lpObj->PartyNumber].Index[i], RenderPartyBuff);
								}
							}
						}
					}
				}
			}
		}
	}
}


bool CFakeOnline::GetTargetMonster(LPOBJ lpObj, int SkillNumber, int* MonsterIndex) // OK
{


	// Safety check for VpPlayer2



	if (lpObj->VpPlayer2 == NULL)


	{

		LogAdd(LOG_RED, "[GetTargetMonster] VpPlayer2 is NULL!");
		return 0;


	}

	int NearestDistance = 100;

	for (int n = 0; n < MAX_VIEWPORT; n++)
	{
		if (lpObj->VpPlayer2[n].state == VIEWPORT_NONE || OBJECT_RANGE(lpObj->VpPlayer2[n].index) == 0 || lpObj->VpPlayer2[n].type != OBJECT_MONSTER)
		{
			continue;
		}

		if (gSkillManager->CheckSkillTarget(lpObj, lpObj->VpPlayer2[n].index, -1, lpObj->VpPlayer2[n].type) == 0)
		{
			continue;
		}

		if (gObjCalcDistance(lpObj, &gObj[lpObj->VpPlayer2[n].index]) >= NearestDistance)
		{
			continue;
		}

		if (gSkillManager->CheckSkillRange(lpObj, SkillNumber, lpObj->X, lpObj->Y, gObj[lpObj->VpPlayer2[n].index].X, gObj[lpObj->VpPlayer2[n].index].Y) != 0)
		{
			(*MonsterIndex) = lpObj->VpPlayer2[n].index;
			NearestDistance = gObjCalcDistance(lpObj, &gObj[lpObj->VpPlayer2[n].index]);
			continue;
		}

		if (gSkillManager->CheckSkillRadio(SkillNumber, lpObj->X, lpObj->Y, gObj[lpObj->VpPlayer2[n].index].X, gObj[lpObj->VpPlayer2[n].index].Y) != 0)
		{
			(*MonsterIndex) = lpObj->VpPlayer2[n].index;
			NearestDistance = gObjCalcDistance(lpObj, &gObj[lpObj->VpPlayer2[n].index]);
			continue;
		}
	}


	return ((NearestDistance == 100) ? 0 : 1);
}

bool CFakeOnline::GetTargetPlayer(LPOBJ lpObj, int SkillNumber, int* MonsterIndex) // OK
{

	// Safety check for VpPlayer2


	if (lpObj->VpPlayer2 == NULL)


	{


		return 0;


	}
	int NearestDistance = 100;
	for (int n = 0; n < MAX_VIEWPORT; n++)
	{
		if (lpObj->VpPlayer2[n].state == VIEWPORT_NONE || OBJECT_RANGE(lpObj->VpPlayer2[n].index) == 0 || lpObj->VpPlayer2[n].type != OBJECT_USER)
		{
			continue;
		}

		if (lpObj->GuildNumber == gObj[lpObj->VpPlayer2[n].index].GuildNumber && lpObj->GuildNumber != 0)
		{
			continue;
		}

		if (gObjCalcDistance(lpObj, &gObj[lpObj->VpPlayer2[n].index]) >= NearestDistance)
		{
			continue;
		}
		if (lpObj->IsFakePartyMode >= 2 && gParty->IsParty(gObj[lpObj->VpPlayer2[n].index].PartyNumber) == 0 && (GetTickCount() >= lpObj->IsFakeSendParty + 5000) && !gObjIsSelfDefense(&gObj[lpObj->VpPlayer2[n].index], lpObj->Index))
		{
			if (lpObj->IsFakePartyMode == 3 && !gObj[lpObj->VpPlayer2[n].index].IsFakeOnline) { return 0; }
			lpObj->IsFakeSendParty = GetTickCount();
			this->GuiYCParty(lpObj->Index, lpObj->VpPlayer2[n].index);
			return 0;
		}
		// FIX: Check if the BOT has self-defense rights against the player (player attacked the bot)



		// Check if the PLAYER has the BOT in their self-defense list (meaning player attacked bot first)



		// When player attacks bot, the game sets player->SelfDefense[] = botIndex


		if (gObjIsSelfDefense(&gObj[lpObj->VpPlayer2[n].index], lpObj->Index))
		{

			LogAdd(LOG_RED, "[FakeOnline][PVP] %s detected attacker: %s - counter-attacking!", lpObj->Name, gObj[lpObj->VpPlayer2[n].index].Name);

			(*MonsterIndex) = lpObj->VpPlayer2[n].index;
			NearestDistance = gObjCalcDistance(lpObj, &gObj[lpObj->VpPlayer2[n].index]);
			continue;
		}
		if (gSkillManager->CheckSkillRange(lpObj, SkillNumber, lpObj->X, lpObj->Y, gObj[lpObj->VpPlayer2[n].index].X, gObj[lpObj->VpPlayer2[n].index].Y) != 0)
		{
			if (lpObj->IsFakePVPMode == 2) {
				(*MonsterIndex) = lpObj->VpPlayer2[n].index;
				NearestDistance = gObjCalcDistance(lpObj, &gObj[lpObj->VpPlayer2[n].index]);
			}
			continue;
		}

		if (gSkillManager->CheckSkillRadio(SkillNumber, lpObj->X, lpObj->Y, gObj[lpObj->VpPlayer2[n].index].X, gObj[lpObj->VpPlayer2[n].index].Y) != 0)
		{
			if (lpObj->IsFakePVPMode == 2) {
				(*MonsterIndex) = lpObj->VpPlayer2[n].index;
				NearestDistance = gObjCalcDistance(lpObj, &gObj[lpObj->VpPlayer2[n].index]);
			}
			continue;
		}


	}

	return ((NearestDistance == 100) ? 0 : 1);
}

void CFakeOnline::TuDongDanhSkill(int aIndex)	//-- INCOMPLETO
{
	if (!gObjIsConnectedGP(aIndex))
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];


	// Only run for FakeOnline bots


	if (lpObj->IsFakeOnline == 0)


	{


		return;


	}

	// Safety check: Ensure viewport is allocated



	if (lpObj->VpPlayer2 == NULL)


	{


		return;


	}

	int caminar = 0;
	int distance = (lpObj->HuntingRange > 6) ? 6 : lpObj->HuntingRange;

	//-- SKILL ATTACK
	CSkill * SkillRender;

	/*if( lpObj->ComboOn != 0 )
	{

	SkillRender = ( lpObj->orderskill == 0 ) ? gSkillManager.GetSkill(lpObj, lpObj->SkillBasicID) : ( lpObj->orderskill == 1 ) ? gSkillManager.GetSkill(lpObj, lpObj->Skill) : gSkillManager.GetSkill(lpObj, lpObj->SkillBasicID);
	}
	else
	{*/
	SkillRender = (lpObj->Life < ((lpObj->MaxLife * lpObj->RecoveryDrainPercent) / 100) && lpObj->RecoveryDrainOn != 0) ? gSkillManager->GetSkill(lpObj, SKILL_DRAIN_LIFE) : gSkillManager->GetSkill(lpObj, lpObj->SkillBasicID);
	/*}*/


	if (SkillRender == 0)
	{
		return;
	}

	int atacar = 0;

	int tObjNum = -1;
	int KillUser = -1;
	if (this->GetTargetPlayer(lpObj, SkillRender->m_index, &KillUser) != 0 && lpObj->IsFakePVPMode >= 1)
	{
		atacar = 0;
		//LogAdd(LOG_RED,"DEBUG GetTargetPlayer %d / %d / %d",lpObj->IsFakePVPMode,gObjIsSelfDefense(&gObj[KillUser], lpObj->Index),KillUser);

		if (gObj[KillUser].Live == 0 || gObj[KillUser].State == OBJECT_EMPTY || gObj[KillUser].RegenType != 0)
		{
			//LogAdd(LOG_RED,"DEBUG GetTargetPlayer1");
			return;
		}

		if (OBJMAX_RANGE(KillUser) == FALSE)
		{
			//LogAdd(LOG_RED,"DEBUG GetTargetPlayer2");
			return;
		}

		if (gObj[KillUser].Type != OBJECT_USER)
		{
			return;
		}

		if (gServerInfo->InSafeZone(KillUser) == true)
		{
			//LogAdd(LOG_RED,"DEBUG GetTargetPlayer3");
			return;
		}

		int dis = (int)sqrt((float)((lpObj->X - gObj[KillUser].X) * (lpObj->X - gObj[KillUser].X) + (lpObj->Y - gObj[KillUser].Y) * (lpObj->Y - gObj[KillUser].Y)));

		if (dis > distance)
		{
			// Move towards player to get in attack range



			FakeAnimationMove(lpObj->Index, gObj[KillUser].X, gObj[KillUser].Y, true);
			return;
		}
		else
		{
			if (gSkillManager->CheckSkillRange(lpObj, SkillRender->m_index, lpObj->X, lpObj->Y, gObj[KillUser].X, gObj[KillUser].Y) != 0)
			{
				caminar = 0;
			}
			else
			{
				caminar = 1;

			}

			if (gSkillManager->CheckSkillRadio(SkillRender->m_index, lpObj->X, lpObj->Y, gObj[KillUser].X, gObj[KillUser].Y) != 0)
			{
				caminar = 0;
			}
			else
			{
				caminar = 1;
			}
			if (caminar == 1)
			{
				FakeAnimationMove(lpObj->Index, gObj[KillUser].X, gObj[KillUser].Y, true);
			}

			atacar = 1;
		}

		if (atacar != 0)
		{
			if (lpObj->Mana < gSkillManager->GetSkillMana(SkillRender->m_index))
			{
				//-- AUTO POTION MP PRIMERO VALIDA QUE NO ESTE MUERTO
				PMSG_ITEM_USE_RECV pMsgMP;

				pMsgMP.header.set(0x26, sizeof(pMsgMP));

				pMsgMP.SourceSlot = 0xFF;

				pMsgMP.SourceSlot = ((pMsgMP.SourceSlot == 0xFF) ? gItemManager->GetInventoryItemSlot(lpObj, GET_ITEM(14, 6), -1) : pMsgMP.SourceSlot);

				pMsgMP.SourceSlot = ((pMsgMP.SourceSlot == 0xFF) ? gItemManager->GetInventoryItemSlot(lpObj, GET_ITEM(14, 5), -1) : pMsgMP.SourceSlot);

				pMsgMP.SourceSlot = ((pMsgMP.SourceSlot == 0xFF) ? gItemManager->GetInventoryItemSlot(lpObj, GET_ITEM(14, 4), -1) : pMsgMP.SourceSlot);

				pMsgMP.TargetSlot = 0xFF;

				pMsgMP.type = 0;

				if (INVENTORY_FULL_RANGE(pMsgMP.SourceSlot) != 0)
				{
					gItemManager->CGItemUseRecv(&pMsgMP, lpObj->Index);
				}
				else
				{
					return;
				}
			}

			int MultiPlicador = (lpObj->Class == CLASS_RF) ? 1 : 5;

			if ((GetTickCount() - ((DWORD)lpObj->AttackCustomDelay)) >= (((((DWORD)lpObj->PhysiSpeed) * MultiPlicador) > 1500) ? 0 : (1500 - (((DWORD)lpObj->PhysiSpeed) * MultiPlicador))))
			{
				lpObj->AttackCustomDelay = GetTickCount();

				if (SkillRender->m_skill != SKILL_FLAME
					&& SkillRender->m_skill != SKILL_TWISTER
					&& SkillRender->m_skill != SKILL_EVIL_SPIRIT
					&& SkillRender->m_skill != SKILL_HELL_FIRE
					&& SkillRender->m_skill != SKILL_AQUA_BEAM
					&& SkillRender->m_skill != SKILL_BLAST
					&& SkillRender->m_skill != SKILL_INFERNO
					&& SkillRender->m_skill != SKILL_TRIPLE_SHOT
					&& SkillRender->m_skill != SKILL_IMPALE
					&& SkillRender->m_skill != SKILL_MONSTER_AREA_ATTACK
					&& SkillRender->m_skill != SKILL_PENETRATION
					&& SkillRender->m_skill != SKILL_FIRE_SLASH
					&& SkillRender->m_skill != SKILL_FIRE_SCREAM)
				{
					if (SkillRender->m_skill != SKILL_DARK_SIDE)
					{

						PMSG_DURATION_SKILL_ATTACK_RECV pMsg;

						pMsg.header.set(0x1E, sizeof(pMsg));

						pMsg.skill = (BYTE)SkillRender->m_index;  // Original: single byte

						pMsg.x = (BYTE)gObj[KillUser].X;

						pMsg.y = (BYTE)gObj[KillUser].Y;

						pMsg.dir = (gSkillManager->GetSkillAngle(gObj[KillUser].X, gObj[KillUser].Y, lpObj->X, lpObj->Y) * 255) / 360;

						pMsg.dis = 0;

						pMsg.angle = (gSkillManager->GetSkillAngle(lpObj->X, lpObj->Y, gObj[KillUser].X, gObj[KillUser].Y) * 255) / 360;


						pMsg.index[0] = SET_NUMBERHB(KillUser);

						pMsg.index[1] = SET_NUMBERLB(KillUser);


						pMsg.MagicKey = 0;

						gSkillManager->CGDurationSkillAttackRecv(&pMsg, lpObj->Index);
						gAttack->Attack(lpObj, &gObj[KillUser], SkillRender, FALSE, 1, 0, FALSE, 0);
					}
					else
					{
						this->SendRFSkillAttack(lpObj, KillUser, SkillRender->m_index);
					}
				}
				else
				{
					this->SendMultiSkillAttack(lpObj, KillUser, SkillRender->m_index);
				}
			}
		}

		return;
	}
	//=============================================================

	
	if (this->GetTargetMonster(lpObj, SkillRender->m_index, &tObjNum) != 0)
	{


		atacar = 0;

		if (gObj[tObjNum].Live == 0 || gObj[tObjNum].State == OBJECT_EMPTY || gObj[tObjNum].RegenType != 0)
		{

			return;
		}

		if (OBJMAX_RANGE(tObjNum) == FALSE)
		{
			return;
		}

		if (gObj[tObjNum].Type != OBJECT_MONSTER)
		{
			return;
		}

		if (gServerInfo->InSafeZone(tObjNum) == true)
		{
			return;
		}

		int dis = (int)sqrt((float)((lpObj->X - gObj[tObjNum].X) * (lpObj->X - gObj[tObjNum].X) + (lpObj->Y - gObj[tObjNum].Y) * (lpObj->Y - gObj[tObjNum].Y)));

		if (dis > distance)
		{
			return;
		}
		else
		{
			if (gSkillManager->CheckSkillRange(lpObj, SkillRender->m_index, lpObj->X, lpObj->Y, gObj[tObjNum].X, gObj[tObjNum].Y) != 0)
			{
				caminar = 0;
			}
			else
			{
				caminar = 1;

			}

			if (gSkillManager->CheckSkillRadio(SkillRender->m_index, lpObj->X, lpObj->Y, gObj[tObjNum].X, gObj[tObjNum].Y) != 0)
			{
				caminar = 0;
			}
			else
			{
				caminar = 1;
			}

			if (caminar == 1 /*|| ((GetTickCount() - lpObj->m_OfflineMoveDelay) >= 5000)*/);//Time di chuyen)
			{
				FakeAnimationMove(lpObj->Index, gObj[tObjNum].X, gObj[tObjNum].Y, false);
			}

			atacar = 1;
		}

		if (atacar != 0)
		{
			if (lpObj->Mana < gSkillManager->GetSkillMana(SkillRender->m_index))
			{
				//-- AUTO POTION MP PRIMERO VALIDA QUE NO ESTE MUERTO
				PMSG_ITEM_USE_RECV pMsgMP;

				pMsgMP.header.set(0x26, sizeof(pMsgMP));

				pMsgMP.SourceSlot = 0xFF;

				pMsgMP.SourceSlot = ((pMsgMP.SourceSlot == 0xFF) ? gItemManager->GetInventoryItemSlot(lpObj, GET_ITEM(14, 6), -1) : pMsgMP.SourceSlot);

				pMsgMP.SourceSlot = ((pMsgMP.SourceSlot == 0xFF) ? gItemManager->GetInventoryItemSlot(lpObj, GET_ITEM(14, 5), -1) : pMsgMP.SourceSlot);

				pMsgMP.SourceSlot = ((pMsgMP.SourceSlot == 0xFF) ? gItemManager->GetInventoryItemSlot(lpObj, GET_ITEM(14, 4), -1) : pMsgMP.SourceSlot);

				pMsgMP.TargetSlot = 0xFF;

				pMsgMP.type = 0;

				if (INVENTORY_FULL_RANGE(pMsgMP.SourceSlot) != 0)
				{
					gItemManager->CGItemUseRecv(&pMsgMP, lpObj->Index);
				}
				else
				{
					return;
				}
			}

			int MultiPlicador = (lpObj->Class == CLASS_RF) ? 1 : 5;

			if ((GetTickCount() - ((DWORD)lpObj->AttackCustomDelay)) >= (((((DWORD)lpObj->PhysiSpeed) * MultiPlicador) > 1500) ? 0 : (1500 - (((DWORD)lpObj->PhysiSpeed) * MultiPlicador))))
			{
				lpObj->AttackCustomDelay = GetTickCount();

				if (SkillRender->m_skill != SKILL_FLAME
					&& SkillRender->m_skill != SKILL_TWISTER
					&& SkillRender->m_skill != SKILL_EVIL_SPIRIT
					&& SkillRender->m_skill != SKILL_HELL_FIRE
					&& SkillRender->m_skill != SKILL_AQUA_BEAM
					&& SkillRender->m_skill != SKILL_BLAST
					&& SkillRender->m_skill != SKILL_INFERNO
					&& SkillRender->m_skill != SKILL_TRIPLE_SHOT
					&& SkillRender->m_skill != SKILL_IMPALE
					&& SkillRender->m_skill != SKILL_MONSTER_AREA_ATTACK
					&& SkillRender->m_skill != SKILL_PENETRATION
					&& SkillRender->m_skill != SKILL_FIRE_SLASH
					&& SkillRender->m_skill != SKILL_FIRE_SCREAM)
				{
					if (SkillRender->m_skill != SKILL_DARK_SIDE)
					{

						PMSG_DURATION_SKILL_ATTACK_RECV pMsg;

						pMsg.header.set(0x1E, sizeof(pMsg));


						pMsg.skill = (BYTE)SkillRender->m_index;  // Original: single byte


						pMsg.x = (BYTE)gObj[tObjNum].X;

						pMsg.y = (BYTE)gObj[tObjNum].Y;

						pMsg.dir = (gSkillManager->GetSkillAngle(gObj[tObjNum].X, gObj[tObjNum].Y, lpObj->X, lpObj->Y) * 255) / 360;

						pMsg.dis = 0;

						pMsg.angle = (gSkillManager->GetSkillAngle(lpObj->X, lpObj->Y, gObj[tObjNum].X, gObj[tObjNum].Y) * 255) / 360;

						pMsg.index[0] = SET_NUMBERHB(tObjNum);

						pMsg.index[1] = SET_NUMBERLB(tObjNum);


						pMsg.MagicKey = 0;

						gSkillManager->CGDurationSkillAttackRecv(&pMsg, lpObj->Index);
						gAttack->Attack(lpObj, &gObj[tObjNum], SkillRender, FALSE, 1, 0, FALSE, 0);
					}
					else
					{
						this->SendRFSkillAttack(lpObj, tObjNum, SkillRender->m_index);
					}
				}
				else
				{
					this->SendMultiSkillAttack(lpObj, tObjNum, SkillRender->m_index);
				}
			}
		}
	}
}
//================ Attack Custom

void CFakeOnline::SendSkillAttack(LPOBJ lpObj, int aIndex, int SkillNumber)
{
	if (lpObj->IsFakeOnline == 0 || OBJECT_RANGE(aIndex) == 0)
	{
		return;
	}

	LPOBJ lpTarget = &gObj[aIndex];

	if (lpTarget->Live == 0)
	{
		return;
	}

	// Get the skill
	CSkill* lpSkill = gSkillManager->GetSkill(lpObj, SkillNumber);

	if (lpSkill == 0)
	{
		return;
	}

	// Simple direct attack - no fancy checks
	gAttack->Attack(lpObj, lpTarget, lpSkill, FALSE, 1, 0, FALSE, 0);

	lpObj->IsFakeTimeLag = GetTickCount();
}

void CFakeOnline::SendMultiSkillAttack(LPOBJ lpObj, int aIndex, int SkillNumber)
{
	if (lpObj->IsFakeOnline == 0)
	{
		return;
	}

	// Safety check for VpPlayer2



	if (lpObj->VpPlayer2 == NULL)


	{


		return;


	}

	int attackCount = 0;

	for (int n = 0; n < MAX_VIEWPORT; n++)
	{
		if (lpObj->VpPlayer2[n].state == VIEWPORT_NONE || OBJECT_RANGE(lpObj->VpPlayer2[n].index) == 0)
		{
			continue;
		}

		int index = lpObj->VpPlayer2[n].index;
		LPOBJ lpTarget = &gObj[index];

		if (lpTarget->Live == 0)
		{
			continue;
		}

		// Get the skill
		CSkill* lpSkill = gSkillManager->GetSkill(lpObj, SkillNumber);

		if (lpSkill == 0)
		{
			continue;
		}

		// Simple radio check
		if (gSkillManager->CheckSkillRadio(SkillNumber, lpObj->X, lpObj->Y, lpTarget->X, lpTarget->Y) == 0)
		{
			continue;
		}

		// Simple direct attack
		gAttack->Attack(lpObj, lpTarget, lpSkill, FALSE, 1, 0, FALSE, 0);

		attackCount++;

		if (attackCount >= 5)
		{
			break;
		}
	}

	lpObj->IsFakeTimeLag = GetTickCount();
}
void CFakeOnline::SendDurationSkillAttack(LPOBJ lpObj, int aIndex, int SkillNumber) // OK
{
	PMSG_DURATION_SKILL_ATTACK_RECV pMsg;

	pMsg.header.set(0x1E, sizeof(pMsg));


	pMsg.skill = (BYTE)SkillNumber;  // Original: single byte


	pMsg.x = (BYTE)gObj[aIndex].X;

	pMsg.y = (BYTE)gObj[aIndex].Y;

	pMsg.dir = (gSkillManager->GetSkillAngle(gObj[aIndex].X, gObj[aIndex].Y, lpObj->X, lpObj->Y) * 255) / 360;

	pMsg.dis = 0;

	pMsg.angle = (gSkillManager->GetSkillAngle(lpObj->X, lpObj->Y, gObj[aIndex].X, gObj[aIndex].Y) * 255) / 360;

	pMsg.index[0] = SET_NUMBERHB(aIndex);

	pMsg.index[1] = SET_NUMBERLB(aIndex);

	pMsg.MagicKey = 0;
	lpObj->IsFakeTimeLag = GetTickCount();
	gSkillManager->CGDurationSkillAttackRecv(&pMsg, lpObj->Index);
}

void CFakeOnline::SendRFSkillAttack(LPOBJ lpObj, int aIndex, int SkillNumber) // OK
{
	PMSG_SKILL_DARK_SIDE_RECV Msg;

	Msg.skill[0] = SET_NUMBERHB(SkillNumber);

	Msg.skill[1] = SET_NUMBERLB(SkillNumber);

	Msg.index[0] = SET_NUMBERHB(aIndex);

	Msg.index[1] = SET_NUMBERLB(aIndex);

	gSkillManager->CGSkillDarkSideRecv(&Msg, lpObj->Index);

	PMSG_RAGE_FIGHTER_SKILL_ATTACK_RECV pMsg;

	pMsg.header.set(0x19, sizeof(pMsg));

	pMsg.skill[0] = SET_NUMBERHB(SkillNumber);

	pMsg.skill[1] = SET_NUMBERLB(SkillNumber);

	pMsg.index[0] = SET_NUMBERHB(aIndex);

	pMsg.index[1] = SET_NUMBERLB(aIndex);

	pMsg.dis = 0;

	//gSkillManager.CGSkillAttackRecv(&pMsg,lpObj->Index);
	gSkillManager->CGRageFighterSkillAttackRecv(&pMsg, lpObj->Index);
	lpObj->IsFakeTimeLag = GetTickCount();
	this->SendDurationSkillAttack(lpObj, aIndex, SkillNumber);
}

void CFakeOnline::GuiYCParty(int aIndex, int bIndex) // OK
{
	LPOBJ lpObj = &gObj[aIndex];

	if (gObjIsConnectedGP(aIndex) == 0)
	{
		return;
	}

	if (gObjIsConnectedGP(bIndex) == 0)
	{
		return;
	}

	LPOBJ lpTarget = &gObj[bIndex];

	if (lpObj->Interface.use != 0 || lpTarget->Interface.use != 0)
	{
		return;
	}
#if(CHONPHEDOILAP)
	if (!CheckChonPhe(lpObj->Index, lpTarget->Index))
	{
		return;
	}
#endif
	//-- PatyLevel
	if (gServerInfo->m_PartyRestrict == 1 && gParty->IsParty(lpTarget->PartyNumber) == 0)
	{
		if (gObj[aIndex].PartyNumber >= 0)
		{
			if (gParty->GetLevel(gObj[aIndex].PartyNumber) == TRUE)
			{
				int limmaxlevel;
				int limmaxlevel2;

				if (gParty->maxlevel > gObj[bIndex].Level)
				{
					limmaxlevel = gParty->maxlevel;
					limmaxlevel2 = gObj[bIndex].Level;
				}
				else
				{
					limmaxlevel = gObj[bIndex].Level;
					limmaxlevel2 = gParty->maxlevel;
				}

				if ((limmaxlevel - limmaxlevel2) > gServerInfo->m_DifferenceMaxLevelParty)
				{
					gNotice->GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 2, 0, gMessage->GetMessageA(861), gServerInfo->m_DifferenceMaxLevelParty);
					return;
				}

				int limminlevel;
				int limminlevel2;

				if (gParty->minlevel > gObj[bIndex].Level)
				{
					limminlevel = gParty->minlevel;
					limminlevel2 = gObj[bIndex].Level;
				}
				else
				{
					limminlevel = gObj[bIndex].Level;
					limminlevel2 = gParty->minlevel;
				}
				if ((limminlevel - limminlevel2) > gServerInfo->m_DifferenceMaxLevelParty)
				{
					gNotice->GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 2, 0, gMessage->GetMessageA(861), gServerInfo->m_DifferenceMaxLevelParty);
					return;
				}
			}
		}
		else
		{
			short sMaxMinLevel[2];
			if (gObj[aIndex].Level > gObj[bIndex].Level)
			{
				sMaxMinLevel[1] = gObj[aIndex].Level;
				sMaxMinLevel[0] = gObj[bIndex].Level;
			}
			else
			{
				sMaxMinLevel[1] = gObj[bIndex].Level;
				sMaxMinLevel[0] = gObj[aIndex].Level;
			}
			if ((sMaxMinLevel[1] - sMaxMinLevel[0]) >gServerInfo->m_DifferenceMaxLevelParty)
			{
				gNotice->GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 2, 0, gMessage->GetMessageA(861), gServerInfo->m_DifferenceMaxLevelParty);
				return;
			}
		}
	}
	//--FinPartyLevel

	if (lpTarget->Map == 11 || lpTarget->Map == 18 || lpTarget->Map == 24 ||
		lpTarget->Map == 52 || lpTarget->Map == 53) 
	{
		gParty->GCPartyResultSend(aIndex, 0);
		return;
	}

	if (OBJECT_RANGE(lpObj->PartyTargetUser) != 0 || OBJECT_RANGE(lpTarget->PartyTargetUser) != 0)
	{
		gParty->GCPartyResultSend(aIndex, 0);
		return;
	}

	if (gServerInfo->m_GensSystemPartyLock != 0 && lpObj->GensFamily != lpTarget->GensFamily)
	{
		gParty->GCPartyResultSend(aIndex, 6);
		return;
	}

	if (gParty->AutoAcceptPartyRequest(lpObj, lpTarget) != 0)
	{
		return;
	}

	if (gParty->IsParty(lpObj->PartyNumber) != 0 && gParty->IsLeader(lpObj->PartyNumber, aIndex) == 0)
	{
		gParty->GCPartyResultSend(aIndex, 0);
		return;
	}

	if ((lpTarget->Option & 1) == 0)
	{
		gParty->GCPartyResultSend(aIndex, 1);
		return;
	}

	if (gParty->IsParty(lpTarget->PartyNumber) != 0)
	{
		gParty->GCPartyResultSend(aIndex, 4);
		return;
	}

	lpObj->Interface.use = 1;
	lpObj->Interface.type = INTERFACE_PARTY;
	lpObj->Interface.state = 0;
	lpObj->InterfaceTime = GetTickCount();
	lpObj->TargetNumber = bIndex;
	lpObj->PartyTargetUser = bIndex;

	lpTarget->Interface.use = 1;
	lpTarget->Interface.type = INTERFACE_PARTY;
	lpTarget->Interface.state = 0;
	lpTarget->InterfaceTime = GetTickCount();
	lpTarget->TargetNumber = aIndex;

	PMSG_PARTY_REQUEST_SEND pMsg;

	pMsg.header.set(0x40, sizeof(pMsg));

	pMsg.index[0] = SET_NUMBERHB(aIndex);
	pMsg.index[1] = SET_NUMBERLB(aIndex);

	DataSend(bIndex, (BYTE*)&pMsg, pMsg.header.size);
}




// IMPORTANT: Helper functions OUTSIDE the #if block and OUTSIDE the class
void LoadBotPhrasesFromFile(const char* filename)
{
	g_BotPhrasesGeneral.clear();
	g_BotPhrasesNear.clear();
	g_BotPhrasesInParty.clear();
	g_BotPhrasesByMap.clear();

	std::ifstream file(filename);
	if (!file.is_open()) {
		LogAdd(LOG_RED, "[FakeOnline] Error al abrir archivo: %s", filename);
		return;
	}

	std::string line;
	int mode = 0;
	int currentMap = -1;
	const int MODE_GENERAL = 1;
	const int MODE_NEAR = 2;
	const int MODE_IN_PARTY = 3;
	const int MODE_MAP = 4;

	while (std::getline(file, line)) {
		if (line.empty()) continue;
		
		// Remove \r if present
		if (!line.empty() && line.back() == '\r')
			line.pop_back();

		if (line[0] == '#') {
			if (line == "#GENERAL") { mode = MODE_GENERAL; currentMap = -1; }
			else if (line == "#NEAR_REAL_PLAYER") { mode = MODE_NEAR; currentMap = -1; }
			else if (line == "#IN_PARTY") { mode = MODE_IN_PARTY; currentMap = -1; }
			else if (line.rfind("#MAP_", 0) == 0) {
				mode = MODE_MAP;
				try { currentMap = std::stoi(line.substr(5)); }
				catch (...) { currentMap = -1; mode = 0; }
			}
			else { mode = 0; currentMap = -1; }
			continue;
		}

		switch (mode) {
		case MODE_GENERAL:
			g_BotPhrasesGeneral.push_back(line);
			break;
		case MODE_NEAR:
			g_BotPhrasesNear.push_back(line);
			break;
		case MODE_IN_PARTY:
			g_BotPhrasesInParty.push_back(line);
			break;
		case MODE_MAP:
			if (currentMap >= 0)
				g_BotPhrasesByMap[currentMap].push_back(line);
			break;
		}
	}

	file.close();
	LogAdd(LOG_BLUE, "[FakeOnline] Frases cargadas: General=%d, Cerca=%d, EnParty=%d, Mapas=%d",
		g_BotPhrasesGeneral.size(), g_BotPhrasesNear.size(), g_BotPhrasesInParty.size(), (int)g_BotPhrasesByMap.size());
}
}

std::string GetRandomBotPhrase(bool realPlayerNearby, bool inParty)
{
	const std::vector<std::string>* pSelectedList = nullptr;

	if (inParty && !g_BotPhrasesInParty.empty()) {
		pSelectedList = &g_BotPhrasesInParty;
	}
	else if (realPlayerNearby && !g_BotPhrasesNear.empty()) {
		pSelectedList = &g_BotPhrasesNear;
	}
	else if (!g_BotPhrasesGeneral.empty()) {
		pSelectedList = &g_BotPhrasesGeneral;
	}

	if (pSelectedList == nullptr || pSelectedList->empty()) {
		return "";
	}

	int index = rand() % pSelectedList->size();
	return (*pSelectedList)[index];
}

// AttemptRandomBotComment - melhorado (A até G)
#if USE_FAKE_ONLINE == TRUE


static const BYTE g_BotActions[] = {
	ACTION_GREETING1,	// 131
	ACTION_GOODBYE1,	// 132
	ACTION_CLAP1,		// 133
	ACTION_SMILE1,		// 142
	ACTION_CHEER1,		// 138
	ACTION_SALUTE1,		// 147
	ACTION_SIT1,		// 128
	ACTION_GESTURE1		// 134
};
static const int g_BotActionsCount = sizeof(g_BotActions) / sizeof(g_BotActions[0]);

// ==================== E: REAÇÃO A CHAT DE PLAYERS ====================

struct RECENT_CHAT
{
	int aIndex;
	int Map;
	DWORD Tick;
	char Name[11];
	char Message[60];
};

static const int MAX_RECENT_CHATS = 20;
static RECENT_CHAT g_RecentChats[MAX_RECENT_CHATS];
static int g_RecentChatPos = 0;

// Palavras-chave simples e respostas (pode expandir depois)
struct CHAT_REACTION
{
	const char* keywords[6];   // até 6 palavras-chave (qualquer uma)
	const char* replies[5];    // até 5 respostas possíveis
};

static CHAT_REACTION g_ChatReactions[] = {
	// Saudações
	{ {"oi", "ola", "olá", "eae", "eai", "salve"}, 
	  {"eae!", "opa, blz?", "falae", "suave?", "oi!"} },

	// Perguntas de farm / drop
	{ {"drop", "farm", "dropou", "item", "rate"}, 
	  {"to farmando tbm", "drop ta fraco hj", "boa sorte no farm", "vi um drop ali", "bora farmar"} },

	// Party
	{ {"party", "pt", "grupo", "vaga"}, 
	  {"tem vaga?", "manda pt", "to em pt ja", "fecha pt ae", "partiu"} },

	// Level / reset
	{ {"level", "lvl", "reset", "rr"}, 
	  {"to upando", "quase reset", "gg no up", "bom up", "força no reset"} },

	// Help / ajuda
	{ {"help", "ajuda", "socorro", "alguem", "alguém"}, 
	  {"qual foi?", "precisa de ajuda?", "fala", "to aqui", "diz ae"} },

	// Trade
	{ {"trade", "vendo", "compro", "wts", "wtb"}, 
	  {"manda trade", "quanto?", "tenho interesse", "depois vejo", "gg"} },

	// GG / free
	{ {"gg", "free", "nice", "top"}, 
	  {"gg", "nice", "top mesmo", "haha", "boa"} },

	// Afk / sumiu
	{ {"afk", "sumiu", "cadê", "cade"}, 
	  {"voltei", "to aqui", "foi nada", "kk", "opa"} },
};

static const int g_ChatReactionsCount = sizeof(g_ChatReactions) / sizeof(g_ChatReactions[0]);

void CFakeOnline::RecordPlayerChat(int aIndex, const char* message)
{
	if (!OBJECT_RANGE(aIndex) || message == NULL || message[0] == 0)
		return;

	LPOBJ lpObj = &gObj[aIndex];

	// Só grava chat de player REAL
	if (lpObj->Type != OBJECT_USER || lpObj->IsFakeOnline != 0)
		return;

	// Ignora comandos e chats especiais
	if (message[0] == '/' || message[0] == '~' || message[0] == '@' || message[0] == '!')
		return;

	RECENT_CHAT& slot = g_RecentChats[g_RecentChatPos % MAX_RECENT_CHATS];
	slot.aIndex = aIndex;
	slot.Map = lpObj->Map;
	slot.Tick = GetTickCount();
	strncpy_s(slot.Name, lpObj->Name, _TRUNCATE);
	strncpy_s(slot.Message, message, _TRUNCATE);

	g_RecentChatPos++;
}

// Função C exportada para Protocol.cpp
void FakeOnline_RecordPlayerChat(int aIndex, const char* message)
{
#if USE_FAKE_ONLINE == TRUE
	s_FakeOnline.RecordPlayerChat(aIndex, message);
#endif
}

// Tenta reagir a uma mensagem recente no mesmo mapa
bool CFakeOnline::TryReactToRecentChat(int aIndex)
{
	if (!OBJECT_RANGE(aIndex))
		return false;

	LPOBJ lpObj = &gObj[aIndex];
	if (lpObj->Connected != OBJECT_ONLINE || lpObj->Type != OBJECT_USER)
		return false;

	const DWORD MAX_AGE_MS = 18000; // 18 segundos
	DWORD now = GetTickCount();

	// Procura a mensagem mais recente válida no mesmo mapa
	RECENT_CHAT* best = nullptr;

	for (int i = 0; i < MAX_RECENT_CHATS; i++)
	{
		RECENT_CHAT& chat = g_RecentChats[i];
		if (chat.Message[0] == 0)
			continue;
		if (chat.Map != lpObj->Map)
			continue;
		if ((now - chat.Tick) > MAX_AGE_MS)
			continue;
		if (chat.aIndex == aIndex) // não reage à própria
			continue;

		// Prefere mensagens mais novas
		if (best == nullptr || chat.Tick > best->Tick)
			best = &chat;
	}

	if (best == nullptr)
		return false;

	// Converte mensagem para minúsculo para comparação
	char lowerMsg[60] = {0};
	strncpy_s(lowerMsg, best->Message, _TRUNCATE);
	for (int i = 0; lowerMsg[i]; i++)
		lowerMsg[i] = (char)tolower((unsigned char)lowerMsg[i]);

	// Procura reação por palavra-chave
	const char* chosenReply = nullptr;

	for (int r = 0; r < g_ChatReactionsCount; r++)
	{
		bool matched = false;
		for (int k = 0; k < 6; k++)
		{
			if (g_ChatReactions[r].keywords[k] == nullptr)
				break;
			if (strstr(lowerMsg, g_ChatReactions[r].keywords[k]) != nullptr)
			{
				matched = true;
				break;
			}
		}

		if (matched)
		{
			// Escolhe uma resposta aleatória válida
			int valid = 0;
			for (int p = 0; p < 5; p++)
			{
				if (g_ChatReactions[r].replies[p] != nullptr)
					valid++;
			}
			if (valid > 0)
			{
				chosenReply = g_ChatReactions[r].replies[rand() % valid];
				break;
			}
		}
	}

	// Se não achou palavra-chave, 35% de chance de responder genérico
	if (chosenReply == nullptr)
	{
		if ((rand() % 100) >= 35)
			return false;

		static const char* genericReplies[] = {
			"haha", "gg", "true", "real", "kk", "sim", "né", "pois é"
		};
		chosenReply = genericReplies[rand() % 8];
	}

	// Envia a resposta como chat normal (bolha)
	PMSG_CHAT_SEND pMsg;
	pMsg.header.set(0x00, sizeof(pMsg));
	memcpy(pMsg.name, lpObj->Name, sizeof(pMsg.name));
	memset(pMsg.message, 0, sizeof(pMsg.message));
	strncpy_s(pMsg.message, chosenReply, _TRUNCATE);

	DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
	MsgSendV2(lpObj, (BYTE*)&pMsg, pMsg.header.size);

	// Pequena chance de emote junto
	if ((rand() % 100) < 40)
	{
		BYTE action = g_BotActions[rand() % g_BotActionsCount];
		GCActionSend(lpObj, action, aIndex, 0);
	}

	this->m_dwLastCommentTick[aIndex] = GetTickCount();
	return true;
}


// ==================== BOT CHAT IMPROVEMENTS ====================
// A: Evita frase repetida (últimas 4)
// B: Chance maior quando tem player real perto
// C: Suporte básico a frases por mapa (#MAP_0, #MAP_1, etc no BotPhrases.txt)
// D: Chance de Whisper para player real próximo
// F: Chance de fazer emote/ação junto com a fala
// G: Reduz chance quando servidor está cheio
// ===============================================================

static std::string g_LastBotPhrases[MAX_OBJECT][4];
static int g_LastBotPhraseIndex[MAX_OBJECT] = {0};

static bool WasPhraseUsedRecently(int aIndex, const std::string& phrase)
{
	for (int i = 0; i < 4; i++)
	{
		if (g_LastBotPhrases[aIndex][i] == phrase)
			return true;
	}
	return false;
}

static void RememberPhrase(int aIndex, const std::string& phrase)
{
	int idx = g_LastBotPhraseIndex[aIndex] % 4;
	g_LastBotPhrases[aIndex][idx] = phrase;
	g_LastBotPhraseIndex[aIndex]++;
}

// Override / extend GetRandomBotPhrase to support map + avoid recent
std::string GetRandomBotPhraseEx(int aIndex, int mapNumber, bool realPlayerNearby, bool inParty)
{
	const std::vector<std::string>* pSelectedList = nullptr;

	// Prioridade: mapa específico > party > near > general
	auto it = g_BotPhrasesByMap.find(mapNumber);
	if (it != g_BotPhrasesByMap.end() && !it->second.empty())
	{
		pSelectedList = &it->second;
	}
	else if (inParty && !g_BotPhrasesInParty.empty())
	{
		pSelectedList = &g_BotPhrasesInParty;
	}
	else if (realPlayerNearby && !g_BotPhrasesNear.empty())
	{
		pSelectedList = &g_BotPhrasesNear;
	}
	else if (!g_BotPhrasesGeneral.empty())
	{
		pSelectedList = &g_BotPhrasesGeneral;
	}

	if (pSelectedList == nullptr || pSelectedList->empty())
		return "";

	// Tenta achar uma frase que não foi usada recentemente (até 8 tentativas)
	for (int attempt = 0; attempt < 8; attempt++)
	{
		int index = rand() % pSelectedList->size();
		const std::string& candidate = (*pSelectedList)[index];
		if (!WasPhraseUsedRecently(aIndex, candidate))
		{
			RememberPhrase(aIndex, candidate);
			return candidate;
		}
	}

	// Se todas recentes, pega qualquer uma
	int index = rand() % pSelectedList->size();
	RememberPhrase(aIndex, (*pSelectedList)[index]);
	return (*pSelectedList)[index];
}

// Ações possíveis para os bots (F)
// (g_BotActions moved up)

void CFakeOnline::AttemptRandomBotComment(int aIndex)
{
	if (!OBJECT_RANGE(aIndex))
		return;

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Connected != OBJECT_ONLINE || lpObj->Type != OBJECT_USER)
		return;

	OFFEXP_DATA* pBotData = this->GetOffExpInfo(lpObj);
	if (pBotData == nullptr)
		return;

	if (lpObj->VpPlayer2 == NULL)
		return;

	// Detecta player real próximo + pega um alvo para whisper (D)
	bool realPlayerNearby = false;
	int nearbyRealPlayerIndex = -1;

	for (int i = 0; i < MAX_VIEWPORT; i++)
	{
		int idx = lpObj->VpPlayer2[i].index;
		if (OBJMAX_RANGE(idx) && gObj[idx].Type == OBJECT_USER && gObj[idx].IsFakeOnline == 0)
		{
			realPlayerNearby = true;
			if (nearbyRealPlayerIndex == -1)
				nearbyRealPlayerIndex = idx;
		}
	}

	bool isInParty = (lpObj->PartyNumber >= 0);

	// === G: Reduz chance quando servidor está cheio ===
	// Base equilibrada: 10% sozinho / 20% party
	int baseChance = isInParty ? 20 : 10;

	// B: Aumenta se tem player real perto
	if (realPlayerNearby)
		baseChance += 8;

	// G: Penalidade por população
	// 0-50 players = normal | 50-100 = -5 | 100-150 = -10 | 150+ = -15
	if (gObjTotalUser > 150)
		baseChance -= 15;
	else if (gObjTotalUser > 100)
		baseChance -= 10;
	else if (gObjTotalUser > 50)
		baseChance -= 5;

	if (baseChance < 3)
		baseChance = 3; // mínimo

	const int COMMENT_COOLDOWN_MS = 120000; // 2 minutos (equilibrado)

	if ((GetTickCount() - this->m_dwLastCommentTick[aIndex]) < (DWORD)COMMENT_COOLDOWN_MS)
		return;

	// === E: Tenta reagir a chat recente primeiro (prioridade) ===
	// 40% de chance de tentar reagir em vez de falar aleatório
	if ((rand() % 100) < 40)
	{
		if (this->TryReactToRecentChat(aIndex))
			return; // reagiu, não fala frase aleatória agora
	}

	if ((rand() % 100) >= baseChance)
		return;

	// Pega frase (A + C)
	std::string phrase = GetRandomBotPhraseEx(aIndex, lpObj->Map, realPlayerNearby, isInParty);

	if (phrase.empty())
		return;

	// === D: 18% de chance de Whisper em vez de chat público ===
	bool doWhisper = false;
	if (nearbyRealPlayerIndex != -1 && (rand() % 100) < 18)
	{
		doWhisper = true;
	}

	if (doWhisper)
	{
		// Whisper para o player real próximo
		GCChatWhisperSend(nearbyRealPlayerIndex, lpObj->Name, (char*)phrase.c_str());
	}
	else
	{
		// Chat normal (bolha)
		PMSG_CHAT_SEND pMsg;
		pMsg.header.set(0x00, sizeof(pMsg));

		memcpy(pMsg.name, lpObj->Name, sizeof(pMsg.name));
		memset(pMsg.message, 0, sizeof(pMsg.message));
		strncpy_s(pMsg.message, phrase.c_str(), _TRUNCATE);

		DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
		MsgSendV2(lpObj, (BYTE*)&pMsg, pMsg.header.size);

		// Também no /post
		gCommandManager->CommandPost(lpObj, (char*)phrase.c_str());
	}

	// === F: 28% de chance de fazer uma ação/emote ===
	if ((rand() % 100) < 28)
	{
		BYTE action = g_BotActions[rand() % g_BotActionsCount];
		GCActionSend(lpObj, action, aIndex, 0);
	}

	this->m_dwLastCommentTick[aIndex] = GetTickCount();
}


#endif