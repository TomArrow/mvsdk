// Copyright (C) 1999-2000 Id Software, Inc.
//
// g_bot.c

#include "g_local.h"


static int		g_numBots;
infoHashed_t	g_botInfosHashed[MAX_BOTS];
infoHashed_t*	g_botInfosHashTable[INFO_HASH_SIZE] = {NULL};

int					g_numArenas;
infoHashed_t		g_arenaInfosHashed[MAX_ARENAS];
infoHashed_t*		g_arenaInfosHashTable[INFO_HASH_SIZE] = { NULL };

int					g_numBlacklistedMaps;
infoHashed_t		g_blacklistedMaps[MAX_ARENAS];
infoHashed_t*		g_blacklistedMapsHashTable[INFO_HASH_SIZE] = { NULL };


#define BOT_BEGIN_DELAY_BASE		2000
#define BOT_BEGIN_DELAY_INCREMENT	1500

#define BOT_SPAWN_QUEUE_DEPTH	16

typedef struct {
	int		clientNum;
	int		spawnTime;
} botSpawnQueue_t;

//static int			botBeginDelay = 0;  // bk001206 - unused, init
static botSpawnQueue_t	botSpawnQueue[BOT_SPAWN_QUEUE_DEPTH];

vmCvar_t bot_minplayers;

extern gentity_t	*podium1;
extern gentity_t	*podium2;
extern gentity_t	*podium3;

float trap_Cvar_VariableValue( const char *var_name ) {
	char buf[128];

	trap_Cvar_VariableStringBuffer(var_name, buf, sizeof(buf));
	return atof(buf);
}




/*
===============
G_ParseInfos
===============
*/
int G_ParseInfos( char *buf, int max, infoHashed_t infos[], infoHashed_t *hashTable[], const char* hashKey, const char* bspList, int bspCount) {
	char		*token;
	int			count;
	char		key[MAX_TOKEN_CHARS];
	char		info[MAX_INFO_STRING];
	const char* keyValue;
	int			hash;

	count = 0;

	while ( 1 ) {
		token = COM_Parse( (const char **)(&buf) );
		if ( !token[0] ) {
			break;
		}
		if ( strcmp( token, "{" ) ) {
			Com_Printf( "Missing { in info file\n" );
			break;
		}

		if ( count == max ) {
			Com_Printf( "Max infos exceeded\n" );
			break;
		}

		info[0] = '\0';
		while ( 1 ) {
			token = COM_ParseExt( (const char **)(&buf), qtrue );
			if ( !token[0] ) {
				Com_Printf( "Unexpected end of info file\n" );
				break;
			}
			if ( !strcmp( token, "}" ) ) {
				break;
			}
			Q_strncpyz( key, token, sizeof( key ) );

			token = COM_ParseExt( (const char **)(&buf), qfalse );
			if ( !token[0] ) {
				Q_strncpyz( token, "<NULL>", MAX_TOKEN_CHARS);
			}
			Info_SetValueForKey( info, key, token );
		}

		// check that the bsp exists
		if (bspList) {
			const char* bspptr = bspList;
			int bspLen;
			int i;
			const char* mapNameRaw =Info_ValueForKey(info, "map");
			const char* mapName = va("%s.bsp", mapNameRaw);
			if (!strstr(mapName, "/")) { // that bsp list only returns files in the maps folder, not subfolders. just allow it then whatever
				qboolean found = qfalse;
				for (i = 0; i < bspCount; i++, bspptr += bspLen + 1) {
					bspLen = strlen(bspptr);
					if (!Q_stricmp(bspptr, mapName)) {
						found = qtrue;
						break;
					}
				}
				if (!found) {
					if (g_developer.integer) {
						Com_Printf("^3Arenas: Did not find %s. Skipping %s.\n", mapName, mapNameRaw);
					}
					continue; // skip this map, it doesn't exist anymore
				}
			}

			if (G_IsMapBlacklisted(mapNameRaw)) {
				continue;
			}
		}

		//NOTE: extra space for arena number
		keyValue = Info_ValueForKey(info, hashKey);
		hash = generateHashValue(keyValue,INFO_HASH_SIZE);
		infos[count].name = G_Alloc(strlen(keyValue) + 1);
		if (infos[count].name) {
			int infoLen = strlen(info) + strlen("\\num\\") + strlen(va("%d", MAX_ARENAS)) + 1;
			Q_strncpyz(infos[count].name, keyValue, strlen(keyValue) + 1);
			infos[count].info = G_Alloc(infoLen);
			if (infos[count].info) {
				infoHashed_t* cmp;
				qboolean dupe = qfalse;
				Q_strncpyz(infos[count].info, info, infoLen);

				// check for dupes
				for (cmp = hashTable[hash]; cmp; cmp = cmp->next) {
					//if( Q_stricmp( Info_ValueForKey( g_arenaInfos[n], "map" ), map ) == 0 ) {
					if (Q_stricmp(cmp->name, keyValue) == 0) {
						dupe = qtrue;
						break;
					}
				}

				if (!dupe) {
					infos[count].next = hashTable[hash];
					hashTable[hash] = &infos[count];
					count++;
				}
				else {
					if (g_developer.integer) {
						Com_Printf("^3G_ParseInfos: %s is a dupe. Skipping.\n", keyValue);
					}
				}
			}
			else {
				if (g_developer.integer) {
					Com_Printf("^3G_ParseInfos: Failed to alloc string for %s.\n", keyValue);
				}
			}
		}
		else {
			if (g_developer.integer) {
				Com_Printf("^3G_ParseInfos: Failed to alloc name string for %s.\n", keyValue);
			}
		}
	}
	return count;
}

/*
===============
G_LoadArenasFromFile
===============
*/
static void G_LoadArenasFromFile( char *filename, const char* bspList, int bspCount ) {
	int				len;
	fileHandle_t	f;
	static char		buf[MAX_ARENAS_TEXT];
	int				countHere;

	if (g_developer.integer) {
		trap_Printf(va("Arenas: opening %s; ", filename));
	}

	len = trap_FS_FOpenFile( filename, &f, FS_READ );
	if ( !f ) {
		trap_Printf( va( S_COLOR_RED "file not found: %s\n", filename ) );
		return;
	}
	if ( len >= MAX_ARENAS_TEXT ) {
		trap_Printf( va( S_COLOR_RED "file too large: %s is %i, max allowed is %i", filename, len, MAX_ARENAS_TEXT ) );
		trap_FS_FCloseFile( f );
		return;
	}

	trap_FS_Read( buf, len, f );
	buf[len] = 0;
	trap_FS_FCloseFile( f );

	countHere = G_ParseInfos(buf, MAX_ARENAS - g_numArenas, &g_arenaInfosHashed[g_numArenas],g_arenaInfosHashTable,"map", bspList, bspCount);
	g_numArenas += countHere;

	if (g_developer.integer) {
		trap_Printf(va("%d arenas found\n", countHere));
	}
}

int G_GetMapTypeBits(char *type)
{
	int typeBits = 0;

	if( *type ) {
		if( strstr( type, "ffa" ) ) {
			typeBits |= (1 << GT_FFA);
			typeBits |= (1 << GT_TEAM);
		}
		if( strstr( type, "holocron" ) ) {
			typeBits |= (1 << GT_HOLOCRON);
		}
		if( strstr( type, "jedimaster" ) ) {
			typeBits |= (1 << GT_JEDIMASTER);
		}
		if( strstr( type, "duel" ) ) {
			typeBits |= (1 << GT_TOURNAMENT);
		}
		if( strstr( type, "saga" ) ) {
			typeBits |= (1 << GT_SAGA);
		}
		if( strstr( type, "ctf" ) ) {
			typeBits |= (1 << GT_CTF);
		}
		if( strstr( type, "cty" ) ) {
			typeBits |= (1 << GT_CTY);
		}
	} else {
		typeBits |= (1 << GT_FFA);
	}

	return typeBits;
}

qboolean G_DoesMapSupportGametype(const char *mapname, int gametype)
{
	int				typeBits = 0;
	//int				thisLevel = -1;
	int				n = 0;
	char			*type = NULL;
	infoHashed_t*	mapInfo;

	if (!g_arenaInfosHashed[0].info)
	{
		return qfalse;
	}

	if (!mapname || !mapname[0])
	{
		return qfalse;
	}

	mapInfo = G_GetArenaInfoByMap(mapname);
	//for( n = 0; n < g_numArenas; n++ )
	//{
	//	//type = Info_ValueForKey( g_arenaInfos[n], "map" );
	//	type = g_arenaInfosHashed[n].name;

	//	if (Q_stricmp(mapname, type) == 0)
	//	{
	//		thisLevel = n;
	//		break;
	//	}
	//}

	if (!mapInfo)
	{
		return qfalse;
	}

	if (!g_defrag.integer && gametype == GT_FFA) {
		return qtrue; // fair? no map that doesnt support ffa is there? it would have to have no spawn at all. wait, will we even get this far if it has no arena file?
	}

	type = Info_ValueForKey(mapInfo->info, "type");

	typeBits = G_GetMapTypeBits(type);
	if (typeBits & (1 << gametype))
	{ //the map in question supports the gametype in question, so..
		return qtrue;
	}

	return qfalse;
}
qboolean G_DoesMapHaveArena(const char *mapname)
{
	int			n = 0;
	char		*type = NULL;

	if (!g_arenaInfosHashed[0].info)
	{
		return qfalse;
	}

	if (!mapname || !mapname[0])
	{
		return qfalse;
	}

	for( n = 0; n < g_numArenas; n++ )
	{
		//type = Info_ValueForKey( g_arenaInfos[n], "map" );
		type = g_arenaInfosHashed[n].name;

		if (Q_stricmp(mapname, type) == 0)
		{
			return qtrue;
			break;
		}
	}
	return qfalse;
}

//rww - auto-obtain nextmap. I could've sworn Q3 had something like this, but I guess not.
const char *G_RefreshNextMap(int gametype, qboolean forced)
{
	int			typeBits = 0;
	int			thisLevel = 0;
	int			desiredMap = 0;
	int			n = 0;
	char		*type = NULL;
	qboolean	loopingUp = qfalse;
	vmCvar_t	mapname;

	if (!g_autoMapCycle.integer && !forced)
	{
		return NULL;
	}

	if (!g_arenaInfosHashed[0].info)
	{
		return NULL;
	}

	trap_Cvar_Register( &mapname, "mapname", "", CVAR_SERVERINFO | CVAR_ROM );
	for( n = 0; n < g_numArenas; n++ )
	{
		//type = Info_ValueForKey( g_arenaInfos[n], "map" );
		type = g_arenaInfosHashed[n].name;

		if (Q_stricmp(mapname.string, type) == 0)
		{
			thisLevel = n;
			level.hasArenaInfo = qtrue;
			break;
		}
	}

	desiredMap = thisLevel;

	n = thisLevel+1;
	while (n != thisLevel)
	{ //now cycle through the arena list and find the next map that matches the gametype we're in
		if (!g_arenaInfosHashed[n].info || n >= g_numArenas)
		{
			if (loopingUp)
			{ //this shouldn't happen, but if it does we have a null entry break in the arena file
			  //if this is the case just break out of the loop instead of sticking in an infinite loop
				break;
			}
			n = 0;
			loopingUp = qtrue;
		}

		type = Info_ValueForKey(g_arenaInfosHashed[n].info, "type");
		
		typeBits = G_GetMapTypeBits(type);
		if (typeBits & (1 << gametype))
		{
			desiredMap = n;
			break;
		}

		n++;
	}

	if (desiredMap == thisLevel)
	{ //If this is the only level for this game mode or we just can't find a map for this game mode, then nextmap
	  //will always restart.
		trap_Cvar_Set( "nextmap", "map_restart 0");
	}
	else
	{ //otherwise we have a valid nextmap to cycle to, so use it.
		//type = Info_ValueForKey( g_arenaInfos[desiredMap], "map" );
		type = g_arenaInfosHashed[desiredMap].name;
		trap_Cvar_Set( "nextmap", va("map %s", type));
	}

	//return Info_ValueForKey( g_arenaInfos[desiredMap], "map" );
	return g_arenaInfosHashed[desiredMap].name;
}


void G_CheckMapHasArenaInfo()
{
	int			n = 0;
	char* type = NULL;
	vmCvar_t	mapname;

	level.hasArenaInfo = qfalse;

	if (!g_arenaInfosHashed[0].info)
	{
		return;
	}

	trap_Cvar_Register(&mapname, "mapname", "", CVAR_SERVERINFO | CVAR_ROM);
	for (n = 0; n < g_numArenas; n++)
	{
		//type = Info_ValueForKey(g_arenaInfos[n], "map");
		type = g_arenaInfosHashed[n].name;

		if (Q_stricmp(mapname.string, type) == 0)
		{
			level.hasArenaInfo = qtrue;
			return;
		}
	}

	G_Printf("^3Map is missing an arena info.\n");
}

//int arenasort(void const* a, void const* b) {
//	char const* aa = *(char const**)a;
//	char const* bb = *(char const**)b;
//	const char* map1 = Info_ValueForKey(aa, "map");
//	const char* map2 = Info_ValueForKey(bb, "map");
//
//	return strcmp(map1,map2);
//}
int arenasort(void const* a, void const* b) {
	infoHashed_t* aa = (infoHashed_t*)a;
	infoHashed_t* bb = (infoHashed_t*)b;

	return strcmp(aa->name, bb->name);
}

qboolean G_IsMapBlacklisted(const char* map) {
	int				n;
	int				hash = generateHashValue(map, INFO_HASH_SIZE);
	infoHashed_t* info;

	for (info = g_blacklistedMapsHashTable[hash]; info; info = info->next) {
		if (Q_stricmp(info->name, map) == 0) {
			return qtrue;
		}
	}

	return qfalse;
}

static void G_AddMapToBlacklist(const char* mapname) {
	infoHashed_t* blMap;
	int				nameLen;
	int				hash;
	if (G_IsMapBlacklisted(mapname)) {
		// already in the blacklist, dont dupe.
		return;
	}
	blMap = &g_blacklistedMaps[g_numBlacklistedMaps];
	nameLen = strlen(mapname);
	blMap->name = G_Alloc(nameLen + 1);
	if (blMap->name) {
		Q_strncpyz(blMap->name, mapname, nameLen + 1);
		blMap->info = NULL;
		hash = generateHashValue(blMap->name, INFO_HASH_SIZE);
		blMap->next = g_blacklistedMapsHashTable[hash];
		g_blacklistedMapsHashTable[hash] = blMap;
		g_numBlacklistedMaps++;
	}
}

static void G_LoadMapBlacklist(const char* mapBlacklistFile) {
	fileHandle_t	f;
	static char		buf[MAX_ARENAS_TEXT];
	char			mapname[128];
	const char		*s = buf;
	const char		*token;
	int				fileLen;

	fileLen = trap_FS_FOpenFile(mapBlacklistFile, &f, FS_READ);
	if (!f) {
		return;
	}

	trap_FS_Read(buf, sizeof(buf), f);
	buf[fileLen] = 0;

	while (s) {
		token = COM_ParseExt(&s, qtrue);
		if (*token) {
			G_AddMapToBlacklist(token);
		}
	}

	trap_FS_FCloseFile(f);
}

static void G_LoadMapBlacklists() {

	int			numdirs;
	int			numBsps;
	static char		dirlist[32768];
	char* dirptr;
	int i;
	int			dirlen;
	char		filename[128];
	int			numBlacklists = 0;

	g_numBlacklistedMaps = 0;

	numdirs = trap_FS_GetFileList("mapblacklists", ".txt", dirlist, sizeof(dirlist));
	dirptr = dirlist;
	for (i = 0; i < numdirs; i++, dirptr += dirlen + 1) {
		dirlen = strlen(dirptr);
		Q_strncpyz(filename, "mapblacklists/",sizeof(filename));
		Q_strcat(filename,sizeof(filename), dirptr);
		G_LoadMapBlacklist(filename);
		numBlacklists++;
	}

	if (numBlacklists) {
		Com_Printf("%d blacklist files were parsed.\n", numBlacklists);
	}

	if (g_defrag.integer) {

		// don't show normal mp maps in defrag mode
		G_AddMapToBlacklist("ctf_bespin");
		G_AddMapToBlacklist("ctf_imperial");
		G_AddMapToBlacklist("ctf_ns_streets");
		G_AddMapToBlacklist("ctf_yavin");
		G_AddMapToBlacklist("duel_bay");
		G_AddMapToBlacklist("duel_bespin");
		G_AddMapToBlacklist("duel_carbon");
		G_AddMapToBlacklist("duel_hangar");
		G_AddMapToBlacklist("duel_jedi");
		G_AddMapToBlacklist("duel_pit");
		G_AddMapToBlacklist("duel_temple");
		G_AddMapToBlacklist("duel_training");
		G_AddMapToBlacklist("ffa_bespin");
		G_AddMapToBlacklist("ffa_deathstar");
		G_AddMapToBlacklist("ffa_imperial");
		G_AddMapToBlacklist("ffa_ns_hideout");
		G_AddMapToBlacklist("ffa_ns_streets");
		G_AddMapToBlacklist("ffa_raven");
		G_AddMapToBlacklist("ffa_yavin");
	}

	// block sp maps from maplist by default (unless we have some cool way to deal with them?)
	G_AddMapToBlacklist("artus_detention");
	G_AddMapToBlacklist("artus_mine");
	G_AddMapToBlacklist("artus_topside");
	G_AddMapToBlacklist("bespin_platform");
	G_AddMapToBlacklist("bespin_streets");
	G_AddMapToBlacklist("bespin_undercity");
	G_AddMapToBlacklist("cairn_assembly");
	G_AddMapToBlacklist("cairn_bay");
	G_AddMapToBlacklist("cairn_dock1");
	G_AddMapToBlacklist("cairn_reactor");
	G_AddMapToBlacklist("doom_comm");
	G_AddMapToBlacklist("doom_detention");
	G_AddMapToBlacklist("doom_shields");
	G_AddMapToBlacklist("kejim_base");
	G_AddMapToBlacklist("kejim_post");
	G_AddMapToBlacklist("ns_hideout");
	G_AddMapToBlacklist("ns_starpad");
	G_AddMapToBlacklist("ns_streets");
	G_AddMapToBlacklist("pit");
	G_AddMapToBlacklist("valley");
	G_AddMapToBlacklist("yavin_canyon");
	G_AddMapToBlacklist("yavin_courtyard");
	G_AddMapToBlacklist("yavin_final");
	G_AddMapToBlacklist("yavin_swamp");
	G_AddMapToBlacklist("yavin_temple");
	G_AddMapToBlacklist("yavin_trial");
	

	level.blacklistsLoaded = qtrue;
}


#define BLACKLIST_NAME "_blacklist" // changed back to _ from 0. doesnt affect ordering anyway
/*
=============
G_BlacklistMap
=============
*/
void G_BlacklistMap(const char* thisMapName)
{
	vmCvar_t		mapname;
	int				len = 0;
	fileHandle_t	f;
	static char		arenaText[MAX_ARENAS_TEXT];
	int				arenaTextLength;
	int				arenaFileIndex = 0;
	const char* tmp;

	if (!level.blacklistsLoaded) {
		G_SendServerCommand(-1, "print \"^1Can't add to blacklist, blacklists weren't loaded (can't avoid dupes).\n\"", qtrue);
		return;
	}


	Q_strncpyz(arenaText, va("\n%s", thisMapName), sizeof(arenaText));

	arenaTextLength = strlen(arenaText);
	while (((len = trap_FS_FOpenFile(va("mapblacklists/" BLACKLIST_NAME "%d.txt", arenaFileIndex), &f, FS_READ)) + arenaTextLength + 2) > MAX_ARENAS_TEXT) {
		if (!f) {

			// file doesnt exist yet. good. wait, we would prolly never get here then. oh well
			break;
		}
		trap_FS_FCloseFile(f);
		f = 0;
		arenaFileIndex++;
	}
	if (f) {
		trap_FS_FCloseFile(f); // we need to close and reopen it. the first open was in FS_READ mode to get the filesize. second open is in FS_APPEND mode. if the file doesnt yet exist thats fine, we will create it.
		f = 0;
	}

	trap_FS_FOpenFile(va("mapblacklists/" BLACKLIST_NAME "%d.txt", arenaFileIndex), &f, FS_APPEND);

	if (!f) {
		G_SendServerCommand(-1, va("print \"^1Blacklist addition failed, cannot open mapblacklists/" BLACKLIST_NAME "%d.txt for writing.\n\"", arenaFileIndex), qtrue);
		return;
	}
	else {
		G_AddMapToBlacklist(thisMapName);
		G_SendServerCommand(-1, va("print \"^2Adding to blacklist for %s (length %d) in mapblacklists/" BLACKLIST_NAME "%d.txt (length %d).\n\"", thisMapName, arenaTextLength, arenaFileIndex, len), qtrue);
	}

	trap_FS_Write(arenaText, arenaTextLength, f);

	trap_FS_FCloseFile(f);
}


/*
===============
G_LoadArenas
===============
*/
static void G_LoadArenas( void ) {
	int			numdirs;
	int			numBsps;
	vmCvar_t	arenasFile;
	char		filename[128];
	char*		dirptr;
	static char	dirlistBsp[32768];
	static char	dirlist[32768];
	int			i, n;
	int			dirlen;
	int			hash;

	g_numArenas = 0;

	numBsps = trap_FS_GetFileList("maps", ".bsp", dirlistBsp, sizeof(dirlistBsp));

	trap_Cvar_Register( &arenasFile, "g_arenasFile", "", CVAR_INIT|CVAR_ROM );
	if( *arenasFile.string ) {
		G_LoadArenasFromFile(arenasFile.string, dirlistBsp, numBsps);
	}
	else {
		G_LoadArenasFromFile("scripts/arenas.txt", dirlistBsp, numBsps);
	}

	// get all arenas from .arena files
	numdirs = trap_FS_GetFileList("scripts", ".arena", dirlist, sizeof(dirlist));
	dirptr  = dirlist;
	for (i = 0; i < numdirs; i++, dirptr += dirlen+1) {
		dirlen = strlen(dirptr);
		Q_strncpyz(filename, "scripts/",sizeof(filename));
		Q_strcat(filename,sizeof(filename), dirptr);
		G_LoadArenasFromFile(filename, dirlistBsp, numBsps);
	}
	trap_Printf( va( "%i arenas parsed\n", g_numArenas ) );
	
	for( n = 0; n < g_numArenas; n++ ) {
		//Info_SetValueForKey( g_arenaInfos[n], "num", va( "%i", n ) );
		Info_SetValueForKey( g_arenaInfosHashed[n].info, "num", va( "%i", n ) );
	}

	level.arenasLoaded = qtrue;

	qsort((void*)g_arenaInfosHashed, g_numArenas, sizeof(g_arenaInfosHashed[0]), arenasort);

	// after qsort we need to redo the hash table
	memset(g_arenaInfosHashTable, 0, sizeof(g_arenaInfosHashTable));
	for (n = 0; n < g_numArenas; n++) {
		hash = generateHashValue(g_arenaInfosHashed[n].name, INFO_HASH_SIZE);
		g_arenaInfosHashed[n].next = g_arenaInfosHashTable[hash];
		g_arenaInfosHashTable[hash] = &g_arenaInfosHashed[n];
	}

	G_CheckMapHasArenaInfo();

	G_RefreshNextMap(g_gametype.integer, qfalse); // this also sets level.hasArenaInfo
}


/*
===============
G_GetArenaInfoByNumber
===============
*/
infoHashed_t *G_GetArenaInfoByMap( const char *map ) {
	int				n;
	int				hash = generateHashValue(map,INFO_HASH_SIZE);
	infoHashed_t*	info;

	for (info = g_arenaInfosHashTable[hash]; info; info = info->next) {
		//if( Q_stricmp( Info_ValueForKey( g_arenaInfos[n], "map" ), map ) == 0 ) {
		if (Q_stricmp(info->name, map) == 0) {
			return info;
		}
	}

	/*for (n = 0; n < g_numArenas; n++) {
		//if( Q_stricmp( Info_ValueForKey( g_arenaInfos[n], "map" ), map ) == 0 ) {
		if( Q_stricmp( g_arenaInfosHashed[n].name, map ) == 0 ) {
			return &g_arenaInfosHashed[n];
		}
	}*/

	return NULL;
}

#if 0
/*
=================
PlayerIntroSound
=================
*/
static void PlayerIntroSound( const char *modelAndSkin ) {
	char	model[MAX_QPATH];
	char	*skin;

	Q_strncpyz( model, modelAndSkin, sizeof(model) );
	skin = Q_strrchr( model, '/' );
	if ( skin ) {
		*skin++ = '\0';
	}
	else {
		skin = model;
	}

	if( Q_stricmp( skin, "default" ) == 0 ) {
		skin = model;
	}

	trap_SendConsoleCommand( EXEC_APPEND, va( "play sound/player/announce/%s.wav\n", skin ) );
}
#endif

/*
===============
G_AddRandomBot
===============
*/
void G_AddRandomBot( int team ) {
	int		i, n, num;
	float	skill;
	char	*value, netname[36], *teamstr;
	gclient_t	*cl;

	num = 0;
	for ( n = 0; n < g_numBots ; n++ ) {
		//value = Info_ValueForKey( g_botInfos[n], "name" );
		value = g_botInfosHashed[n].name;
		//
		for ( i=0 ; i< g_maxclients.integer ; i++ ) {
			cl = level.clients + i;
			if ( cl->pers.connected != CON_CONNECTED ) {
				continue;
			}
			if ( !(g_entities[i].r.svFlags & SVF_BOT) ) {
				continue;
			}
			if ( team >= 0 && (int)cl->sess.sessionTeam != team ) {
				continue;
			}
			if ( !Q_stricmp( value, cl->pers.netname ) ) {
				break;
			}
		}
		if (i >= g_maxclients.integer) {
			num++;
		}
	}
	num = random() * num;
	for ( n = 0; n < g_numBots ; n++ ) {
		//value = Info_ValueForKey( g_botInfos[n], "name" );
		value = g_botInfosHashed[n].name;
		//
		for ( i=0 ; i< g_maxclients.integer ; i++ ) {
			cl = level.clients + i;
			if ( cl->pers.connected != CON_CONNECTED ) {
				continue;
			}
			if ( !(g_entities[i].r.svFlags & SVF_BOT) ) {
				continue;
			}
			if ( team >= 0 && (int)cl->sess.sessionTeam != team ) {
				continue;
			}
			if ( !Q_stricmp( value, cl->pers.netname ) ) {
				break;
			}
		}
		if (i >= g_maxclients.integer) {
			num--;
			if (num <= 0) {
				skill = trap_Cvar_VariableValue( "g_spSkill" );
				if (team == TEAM_RED) teamstr = "red";
				else if (team == TEAM_BLUE) teamstr = "blue";
				else teamstr = "";
				Q_strncpyz(netname, value, sizeof(netname));
				netname[sizeof(netname)-1] = '\0';
				Q_CleanStr(netname, (qboolean)(jk2startversion == VERSION_1_02),qtrue);
				trap_SendConsoleCommand( EXEC_INSERT, va("addbot %s %f %s %i\n", netname, skill, teamstr, 0) );
				return;
			}
		}
	}
}

/*
===============
G_RemoveRandomBot
===============
*/
int G_RemoveRandomBot( int team ) {
	int i;
	gclient_t	*cl;

	for ( i=0 ; i< g_maxclients.integer ; i++ ) {
		cl = level.clients + i;
		if ( cl->pers.connected != CON_CONNECTED ) {
			continue;
		}
		if ( !(g_entities[i].r.svFlags & SVF_BOT) ) {
			continue;
		}
		if ( team >= 0 && (int)cl->sess.sessionTeam != team ) {
			continue;
		}

		// Drop the client
		trap_DropClient( i, G_GetStripEdString("SVINGAME","WAS_KICKED") );

		return qtrue;
	}
	return qfalse;
}

/*
===============
G_CountHumanPlayers
===============
*/
int G_CountHumanPlayers( int team ) {
	int i, num;
	gclient_t	*cl;

	num = 0;
	for ( i=0 ; i< g_maxclients.integer ; i++ ) {
		cl = level.clients + i;
		if ( cl->pers.connected != CON_CONNECTED ) {
			continue;
		}
		if ( g_entities[i].r.svFlags & SVF_BOT ) {
			continue;
		}
		if ( team >= 0 && (int)cl->sess.sessionTeam != team ) {
			continue;
		}
		num++;
	}
	return num;
}

/*
===============
G_CountBotPlayers
===============
*/
int G_CountBotPlayers( int team ) {
	int i, n, num;
	gclient_t	*cl;

	num = 0;
	for ( i=0 ; i< g_maxclients.integer ; i++ ) {
		cl = level.clients + i;
		if ( cl->pers.connected != CON_CONNECTED ) {
			continue;
		}
		if ( !(g_entities[i].r.svFlags & SVF_BOT) ) {
			continue;
		}
		if ( team >= 0 && (int)cl->sess.sessionTeam != team ) {
			continue;
		}
		num++;
	}
	for( n = 0; n < BOT_SPAWN_QUEUE_DEPTH; n++ ) {
		if( !botSpawnQueue[n].spawnTime ) {
			continue;
		}
		if ( botSpawnQueue[n].spawnTime > level.time ) {
			continue;
		}
		num++;
	}
	return num;
}

/*
===============
G_CheckMinimumPlayers
===============
*/
void G_CheckMinimumPlayers( void ) {
	int minplayers;
	int humanplayers, botplayers;
	static int checkminimumplayers_time;

	if (level.intermissiontime) return;
	//only check once each 10 seconds
	if (checkminimumplayers_time > level.time - 10000) {
		return;
	}
	checkminimumplayers_time = level.time;
	trap_Cvar_Update(&bot_minplayers);
	minplayers = bot_minplayers.integer;
	if (minplayers <= 0) return;

	if (g_gametype.integer >= GT_TEAM) {
		if (minplayers >= g_maxclients.integer / 2) {
			minplayers = (g_maxclients.integer / 2) -1;
		}

		humanplayers = G_CountHumanPlayers( TEAM_RED );
		botplayers = G_CountBotPlayers(	TEAM_RED );
		//
		if (humanplayers + botplayers < minplayers) {
			G_AddRandomBot( TEAM_RED );
		} else if (humanplayers + botplayers > minplayers && botplayers) {
			G_RemoveRandomBot( TEAM_RED );
		}
		//
		humanplayers = G_CountHumanPlayers( TEAM_BLUE );
		botplayers = G_CountBotPlayers( TEAM_BLUE );
		//
		if (humanplayers + botplayers < minplayers) {
			G_AddRandomBot( TEAM_BLUE );
		} else if (humanplayers + botplayers > minplayers && botplayers) {
			G_RemoveRandomBot( TEAM_BLUE );
		}
	}
	else if (g_gametype.integer == GT_TOURNAMENT ) {
		if (minplayers >= g_maxclients.integer) {
			minplayers = g_maxclients.integer-1;
		}
		humanplayers = G_CountHumanPlayers( -1 );
		botplayers = G_CountBotPlayers( -1 );
		//
		if (humanplayers + botplayers < minplayers) {
			G_AddRandomBot( TEAM_FREE );
		} else if (humanplayers + botplayers > minplayers && botplayers) {
			// try to remove spectators first
			if (!G_RemoveRandomBot( TEAM_SPECTATOR )) {
				// just remove the bot that is playing
				G_RemoveRandomBot( -1 );
			}
		}
	}
	else if (g_gametype.integer == GT_FFA) {
		if (minplayers >= g_maxclients.integer) {
			minplayers = g_maxclients.integer-1;
		}
		humanplayers = G_CountHumanPlayers( TEAM_FREE );
		botplayers = G_CountBotPlayers( TEAM_FREE );
		//
		if (humanplayers + botplayers < minplayers) {
			G_AddRandomBot( TEAM_FREE );
		} else if (humanplayers + botplayers > minplayers && botplayers) {
			G_RemoveRandomBot( TEAM_FREE );
		}
	}
	else if (g_gametype.integer == GT_HOLOCRON || g_gametype.integer == GT_JEDIMASTER) {
		if (minplayers >= g_maxclients.integer) {
			minplayers = g_maxclients.integer-1;
		}
		humanplayers = G_CountHumanPlayers( TEAM_FREE );
		botplayers = G_CountBotPlayers( TEAM_FREE );
		//
		if (humanplayers + botplayers < minplayers) {
			G_AddRandomBot( TEAM_FREE );
		} else if (humanplayers + botplayers > minplayers && botplayers) {
			G_RemoveRandomBot( TEAM_FREE );
		}
	}
}

/*
===============
G_CheckBotSpawn
===============
*/
void G_CheckBotSpawn( void ) {
	int		n;

	G_CheckMinimumPlayers();

	for( n = 0; n < BOT_SPAWN_QUEUE_DEPTH; n++ ) {
		if( !botSpawnQueue[n].spawnTime ) {
			continue;
		}
		if ( botSpawnQueue[n].spawnTime > level.time ) {
			continue;
		}
		ClientBegin( botSpawnQueue[n].clientNum, qfalse );
		botSpawnQueue[n].spawnTime = 0;

		/*
		if( g_gametype.integer == GT_SINGLE_PLAYER ) {
			trap_GetUserinfo( botSpawnQueue[n].clientNum, userinfo, sizeof(userinfo) );
			PlayerIntroSound( Info_ValueForKey (userinfo, "model") );
		}
		*/
	}
}


/*
===============
AddBotToSpawnQueue
===============
*/
static void AddBotToSpawnQueue( int clientNum, int delay ) {
	int		n;

	for( n = 0; n < BOT_SPAWN_QUEUE_DEPTH; n++ ) {
		if( !botSpawnQueue[n].spawnTime ) {
			botSpawnQueue[n].spawnTime = level.time + delay;
			botSpawnQueue[n].clientNum = clientNum;
			return;
		}
	}

	G_Printf( S_COLOR_YELLOW "Unable to delay spawn\n" );
	ClientBegin( clientNum, qfalse );
}


/*
===============
G_RemoveQueuedBotBegin

Called on client disconnect to make sure the delayed spawn
doesn't happen on a freed index
===============
*/
void G_RemoveQueuedBotBegin( int clientNum ) {
	int		n;

	for( n = 0; n < BOT_SPAWN_QUEUE_DEPTH; n++ ) {
		if( botSpawnQueue[n].clientNum == clientNum ) {
			botSpawnQueue[n].spawnTime = 0;
			return;
		}
	}
}


/*
===============
G_BotConnect
===============
*/
qboolean G_BotConnect( int clientNum, qboolean restart ) {
	bot_settings_t	settings;
	char			userinfo[MAX_INFO_STRING];

	trap_GetUserinfo( clientNum, userinfo, sizeof(userinfo) );

	Q_strncpyz( settings.personalityfile, Info_ValueForKey( userinfo, "personality" ), sizeof(settings.personalityfile) );
	settings.skill = atof( Info_ValueForKey( userinfo, "skill" ) );
	Q_strncpyz( settings.team, Info_ValueForKey( userinfo, "team" ), sizeof(settings.team) );

	if (!BotAISetupClient( clientNum, &settings, restart )) {
		trap_DropClient( clientNum, "BotAISetupClient failed" );
		return qfalse;
	}

	return qtrue;
}


/*
===============
G_AddBot
===============
*/
static void G_AddBot( const char *name, float skill, const char *team, int delay, char *altname) {
	int				clientNum;
	infoHashed_t	*botinfo;
	gentity_t		*bot;
	char			*key;
	char			*s;
	char			*botname;
	char			*model;
//	char			*headmodel;
	char			userinfo[MAX_INFO_STRING];
	team_t			preTeam;

	// get the botinfo from bots.txt
	botinfo = G_GetBotInfoByName( name );
	if ( !botinfo ) {
		G_Printf( S_COLOR_RED "Error: Bot '%s' not defined\n", name );
		return;
	}

	// create the bot's userinfo
	userinfo[0] = '\0';

	botname = Info_ValueForKey( botinfo->info, "funname" );
	if( !botname[0] ) {
		botname = Info_ValueForKey( botinfo->info, "name" );
	}
	// check for an alternative name
	if (altname && altname[0]) {
		botname = altname;
	}
	Info_SetValueForKey( userinfo, "name", botname );
	if (coolApi & COOL_APIFEATURE_CLIENTREALNAME) {
		Info_SetValueForKey(userinfo, "ttrn", botname);
	}
	Info_SetValueForKey( userinfo, "ttrn", botname );
	Info_SetValueForKey( userinfo, "rate", "25000" );
	Info_SetValueForKey( userinfo, "snaps", "20" );
	Info_SetValueForKey( userinfo, "skill", va("%1.2f", skill) );

	if ( skill >= 1 && skill < 2 ) {
		Info_SetValueForKey( userinfo, "handicap", "50" );
	}
	else if ( skill >= 2 && skill < 3 ) {
		Info_SetValueForKey( userinfo, "handicap", "70" );
	}
	else if ( skill >= 3 && skill < 4 ) {
		Info_SetValueForKey( userinfo, "handicap", "90" );
	}

	key = "model";
	model = Info_ValueForKey( botinfo->info, key );
	if ( !*model ) {
		model = "visor/default";
	}
	Info_SetValueForKey( userinfo, key, model );
	key = "team_model";
	Info_SetValueForKey( userinfo, key, model );

/*	key = "headmodel";
	headmodel = Info_ValueForKey( botinfo, key );
	if ( !*headmodel ) {
		headmodel = model;
	}
	Info_SetValueForKey( userinfo, key, headmodel );
	key = "team_headmodel";
	Info_SetValueForKey( userinfo, key, headmodel );
*/
	key = "gender";
	s = Info_ValueForKey( botinfo->info, key );
	if ( !*s ) {
		s = "male";
	}
	Info_SetValueForKey( userinfo, "sex", s );

	key = "color1";
	s = Info_ValueForKey( botinfo->info, key );
	if ( !*s ) {
		s = "4";
	}
	Info_SetValueForKey( userinfo, key, s );

	key = "color2";
	s = Info_ValueForKey( botinfo->info, key );
	if ( !*s ) {
		s = "5";
	}
	Info_SetValueForKey( userinfo, key, s );

	s = Info_ValueForKey(botinfo->info, "personality");
	if (!*s )
	{
		Info_SetValueForKey( userinfo, "personality", "botfiles/default.jkb" );
	}
	else
	{
		Info_SetValueForKey( userinfo, "personality", s );
	}

	// have the server allocate a client slot
	clientNum = trap_BotAllocateClient();
	if ( clientNum == -1 ) {
//		G_Printf( S_COLOR_RED "Unable to add bot.  All player slots are in use.\n" );
//		G_Printf( S_COLOR_RED "Start server with more 'open' slots.\n" );
		trap_SendServerCommand( -1, va("print \"%s\n\"", G_GetStripEdString("SVINGAME", "UNABLE_TO_ADD_BOT")));
		return;
	}

	// initialize the bot settings
	if( !team || !*team ) {
		if( g_gametype.integer >= GT_TEAM ) {
			if( PickTeam(clientNum) == TEAM_RED) {
				team = "red";
			}
			else {
				team = "blue";
			}
		}
		else {
			team = "red";
		}
	}
//	Info_SetValueForKey( userinfo, "characterfile", Info_ValueForKey( botinfo, "aifile" ) );
	Info_SetValueForKey( userinfo, "skill", va( "%5.2f", skill ) );
	Info_SetValueForKey( userinfo, "team", team );

	bot = &g_entities[ clientNum ];
	bot->r.svFlags |= SVF_BOT;
	bot->inuse = qtrue;

	// register the userinfo
	trap_SetUserinfo( clientNum, userinfo );

	if (g_gametype.integer >= GT_TEAM)
	{
		if (team && Q_stricmp(team, "red") == 0)
		{
			bot->client->sess.sessionTeam = TEAM_RED;
		}
		else if (team && Q_stricmp(team, "blue") == 0)
		{
			bot->client->sess.sessionTeam = TEAM_BLUE;
		}
		else
		{
			bot->client->sess.sessionTeam = PickTeam( -1 );
		}
	}

	preTeam = bot->client->sess.sessionTeam;

	// have it connect to the game as a normal client
	if ( ClientConnect( clientNum, qtrue, qtrue ) ) {
		return;
	}

	if (bot->client->sess.sessionTeam != preTeam)
	{
		trap_GetUserinfo(clientNum, userinfo, MAX_INFO_STRING);

		if (bot->client->sess.sessionTeam == TEAM_SPECTATOR)
		{
			bot->client->sess.sessionTeam = preTeam;
		}

		if (bot->client->sess.sessionTeam == TEAM_RED)
		{
			team = "Red";
		}
		else
		{
			team = "Blue";
		}

		Info_SetValueForKey( userinfo, "team", team );

		trap_SetUserinfo( clientNum, userinfo );

		bot->client->ps.persistant[ PERS_TEAM ] = bot->client->sess.sessionTeam;

		G_ReadSessionData( bot->client );
		ClientUserinfoChanged( clientNum );
	}

	if( delay == 0 ) {
		ClientBegin( clientNum, qfalse );
		return;
	}

	AddBotToSpawnQueue( clientNum, delay );
}


/*
===============
Svcmd_AddBot_f
===============
*/
void Svcmd_AddBot_f( void ) {
	float			skill;
	int				delay;
	char			name[MAX_TOKEN_CHARS];
	char			altname[MAX_TOKEN_CHARS];
	char			string[MAX_TOKEN_CHARS];
	char			team[MAX_TOKEN_CHARS];

	// are bots enabled?
	if ( !trap_Cvar_VariableIntegerValue( "bot_enable" ) ) {
		return;
	}

	// name
	trap_Argv( 1, name, sizeof( name ) );
	if ( !name[0] ) {
		trap_Printf( "Usage: Addbot <botname> [skill 1-5] [team] [msec delay] [altname]\n" );
		return;
	}

	// skill
	trap_Argv( 2, string, sizeof( string ) );
	if ( !string[0] ) {
		skill = 4;
	}
	else {
		skill = atof( string );
	}

	// team
	trap_Argv( 3, team, sizeof( team ) );

	// delay
	trap_Argv( 4, string, sizeof( string ) );
	if ( !string[0] ) {
		delay = 0;
	}
	else {
		delay = atoi( string );
	}

	// alternative name
	trap_Argv( 5, altname, sizeof( altname ) );

	G_AddBot( name, skill, team, delay, altname );
	G_PrintRconUser("Bot was added by %s", qtrue);

	// if this was issued during gameplay and we are playing locally,
	// go ahead and load the bot's media immediately
	if ( level.time - level.startTime > 1000 &&
		trap_Cvar_VariableIntegerValue( "cl_running" ) ) {
		trap_SendServerCommand( -1, "loaddefered\n" );	// FIXME: spelled wrong, but not changing for demo
	}
}

/*
===============
Svcmd_BotList_f
===============
*/
void Svcmd_BotList_f( void ) {
	int i;
	char name[MAX_TOKEN_CHARS];
	char funname[MAX_TOKEN_CHARS];
	char model[MAX_TOKEN_CHARS];
	char personality[MAX_TOKEN_CHARS];

	trap_Printf("^1name             model            personality              funname\n");
	for (i = 0; i < g_numBots; i++) {
		//Q_strncpyz(name, Info_ValueForKey( g_botInfos[i], "name" ));
		Q_strncpyz(name, g_botInfosHashed[i].name,sizeof(name));
		if ( !*name ) {
			Q_strncpyz(name, "Padawan", sizeof(name));
		}
		Q_strncpyz(funname, Info_ValueForKey(g_botInfosHashed[i].info, "funname" ),sizeof(funname));
		if ( !*funname ) {
			Q_strncpyz(funname, "", sizeof(funname));
		}
		Q_strncpyz(model, Info_ValueForKey(g_botInfosHashed[i].info, "model" ),sizeof(model));
		if ( !*model ) {
			Q_strncpyz(model, "visor/default",sizeof(model));
		}
		Q_strncpyz(personality, Info_ValueForKey(g_botInfosHashed[i].info, "personality"),sizeof(personality));
		if (!*personality ) {
			Q_strncpyz(personality, "botfiles/default.jkb", sizeof(personality));
		}
		trap_Printf(va("%-16s %-16s %-20s %-20s\n", name, model, personality, funname));
	}
}

#if 0
/*
===============
G_SpawnBots
===============
*/
static void G_SpawnBots( char *botList, int baseDelay ) {
	char		*bot;
	char		*p;
	float		skill;
	int			delay;
	char		bots[MAX_INFO_VALUE];

	podium1 = NULL;
	podium2 = NULL;
	podium3 = NULL;

	skill = trap_Cvar_VariableValue( "g_spSkill" );
	if( skill < 1 ) {
		trap_Cvar_Set( "g_spSkill", "1" );
		skill = 1;
	}
	else if ( skill > 5 ) {
		trap_Cvar_Set( "g_spSkill", "5" );
		skill = 5;
	}

	Q_strncpyz( bots, botList, sizeof(bots) );
	p = &bots[0];
	delay = baseDelay;
	while( *p ) {
		//skip spaces
		while( *p && *p == ' ' ) {
			p++;
		}
		if( !p ) {
			break;
		}

		// mark start of bot name
		bot = p;

		// skip until space of null
		while( *p && *p != ' ' ) {
			p++;
		}
		if( *p ) {
			*p++ = 0;
		}

		// we must add the bot this way, calling G_AddBot directly at this stage
		// does "Bad Things"
		trap_SendConsoleCommand( EXEC_INSERT, va("addbot %s %f free %i\n", bot, skill, delay) );

		delay += BOT_BEGIN_DELAY_INCREMENT;
	}
}
#endif


/*
===============
G_LoadBotsFromFile
===============
*/
static void G_LoadBotsFromFile( char *filename ) {
	int				len;
	fileHandle_t	f;
	char			buf[MAX_BOTS_TEXT];

	len = trap_FS_FOpenFile( filename, &f, FS_READ );
	if ( !f ) {
		trap_Printf( va( S_COLOR_RED "file not found: %s\n", filename ) );
		return;
	}
	if ( len >= MAX_BOTS_TEXT ) {
		trap_Printf( va( S_COLOR_RED "file too large: %s is %i, max allowed is %i", filename, len, MAX_BOTS_TEXT ) );
		trap_FS_FCloseFile( f );
		return;
	}

	trap_FS_Read( buf, len, f );
	buf[len] = 0;
	trap_FS_FCloseFile( f );

	g_numBots += G_ParseInfos( buf, MAX_BOTS - g_numBots, &g_botInfosHashed[g_numBots], g_botInfosHashTable, "name", NULL, 0);
}

/*
===============
G_LoadBots
===============
*/
static void G_LoadBots( void ) {
	vmCvar_t	botsFile;
	int			numdirs;
	char		filename[128];
	char		dirlist[1024];
	char*		dirptr;
	int			i;
	int			dirlen;

	if ( !trap_Cvar_VariableIntegerValue( "bot_enable" ) ) {
		return;
	}

	g_numBots = 0;

	trap_Cvar_Register( &botsFile, "g_botsFile", "", CVAR_INIT|CVAR_ROM );
	if( *botsFile.string ) {
		G_LoadBotsFromFile(botsFile.string);
	}
	else {
		//G_LoadBotsFromFile("scripts/bots.txt");
		G_LoadBotsFromFile("botfiles/bots.txt");
	}

	// get all bots from .bot files
	numdirs = trap_FS_GetFileList("scripts", ".bot", dirlist, 1024 );
	dirptr  = dirlist;
	for (i = 0; i < numdirs; i++, dirptr += dirlen+1) {
		dirlen = strlen(dirptr);
		Q_strncpyz(filename, "scripts/",sizeof(filename));
		Q_strcat(filename,sizeof(filename), dirptr);
		G_LoadBotsFromFile(filename);
	}
	trap_Printf( va( "%i bots parsed\n", g_numBots ) );
}



/*
===============
G_GetBotInfoByNumber
===============
*/
char *G_GetBotInfoByNumber( int num ) {
	if( num < 0 || num >= g_numBots ) {
		trap_Printf( va( S_COLOR_RED "Invalid bot number: %i\n", num ) );
		return NULL;
	}
	return g_botInfosHashed[num].info;
}


/*
===============
G_GetBotInfoByName
===============
*/
infoHashed_t *G_GetBotInfoByName( const char *name ) {
	int				n;
	int				hash = generateHashValue(name, INFO_HASH_SIZE);
	infoHashed_t*	info;

	for (info = g_botInfosHashTable[hash]; info; info = info->next) {
		//if( Q_stricmp( Info_ValueForKey( g_arenaInfos[n], "map" ), map ) == 0 ) {
		if (Q_stricmp(info->name, name) == 0) {
			return info;
		}
	}
	/*for (n = 0; n < g_numBots; n++) {
		value = g_botInfosHashed[n].name;
		if ( !Q_stricmp( value, name ) ) {
			return &g_botInfosHashed[n];
		}
	}*/

	return NULL;
}

//rww - pd
void LoadPath_ThisLevel(void);
//end rww

void G_TouchMapMetaForRegisteredArenas();

/*
===============
G_InitBots
===============
*/
void G_InitBots( qboolean restart ) {
	G_LoadBots();
	G_LoadMapBlacklists();
	G_LoadArenas();
	G_TouchMapMetaForRegisteredArenas();
	G_MapMetaSetLastPlayed(DF_GetCourseName(qfalse));

	trap_Cvar_Register( &bot_minplayers, "bot_minplayers", "0", CVAR_SERVERINFO );

	//rww - new bot route stuff
	LoadPath_ThisLevel();
	//end rww
}






typedef enum mapMetaSubCmd_s {
	MMSC_ADDMAPS,
	MMSC_SETMAPLASTPLAYED,
} mapMetaSubCmd_t;
static qboolean QDECL MapMetacallBack(gentity_t* ent, genericDbRequestStruct_t* data) {
	int row = 0;
	switch (data->specifics.mapmeta.requestType) {
		case MMSC_ADDMAPS:
		case MMSC_SETMAPLASTPLAYED:
		break;
	}
	return qtrue;
}

REGISTER_DBREQUEST_CALLBACK(GDBREQUEST_MAPMETA, MapMetacallBack);


void G_MapMetaSetLastPlayed(const char* map) {

	genericDbRequestStruct_t data = G_DB_GenericRequest_Prepare(NULL, GDBREQUEST_MAPMETA, (1 << DBT_MAPMETA), "mapmeta", 0);
	data.specifics.mapmeta.requestType = MMSC_SETMAPLASTPLAYED;
	data.flags |= GDBRF_NOENT;
	Q_strncpyz(data.specifics.mapmeta.course, map, sizeof(data.specifics.mapmeta.course));
	if (!G_DB_GenericRequest_Send(data, qtrue,
		"INSERT INTO mapmeta (course,firstseen,lastplayed) VALUES (%s,NOW(),NOW()) "
		"ON DUPLICATE KEY UPDATE lastplayed=NOW()", // order stuff nicely and logically. best match comes first,
		data.specifics.mapmeta.course)) {
		Com_Printf("Error setting mapmeta lastplayed.\n");
	}
}

#define MAPMETAROW_INSERT "(?,NOW())"
void G_TouchMapMetaForRegisteredArenas() {
	char request[MAX_STRING_CHARS];
	int i, start = 0;
	int len = 0;
	char* s = request;
	int insertlen = strlen(MAPMETAROW_INSERT)+1;//the (a,b,c) plus the comma
	*request = '\0';

	for (i = 0; i < g_numArenas; i++) {
		if (len + insertlen >= sizeof(request)) {
			// flush

			if (!G_COOL_API_DB_AddPreparedStatement(NULL, 0, DBREQUEST_TOUCHMAPMETA, request)) {
				Com_Printf("^1Error touching map meta.\n");
				return;
			}
			for (; start < i; start++) {
				infoHashed_t* map = &g_arenaInfosHashed[start];
				G_COOL_API_DB_PreparedBindString(map->name);
			}
			G_COOL_API_DB_FinishAndSendPreparedStatement();
			*request = '\0';
			s = request;
			len = 0;
			start = i;
		}

		if (!len) {
			start = i;
			Q_strncpyz(request,"INSERT IGNORE INTO mapmeta (course,firstseen) VALUES " MAPMETAROW_INSERT,sizeof(request));
			len = strlen(request);
			s = request + len;
			continue;
		}

		Q_strncpyz(s,"," MAPMETAROW_INSERT, sizeof(request)-len);
		len += insertlen;
		s += insertlen;
	}	
	if (*request) {
		// flush final

		if (!G_COOL_API_DB_AddPreparedStatement(NULL, 0, DBREQUEST_TOUCHMAPMETA, request)) {
			Com_Printf("^1Error touching map meta (2).\n");
			return;
		}
		for (; start < i; start++) {
			infoHashed_t* map = &g_arenaInfosHashed[start];
			G_COOL_API_DB_PreparedBindString(map->name);
		}
		G_COOL_API_DB_FinishAndSendPreparedStatement();
		return;
	}

}






