// Copyright (C) 1999-2000 Id Software, Inc.
//
// g_local.h -- local definitions for game module

#include "q_shared.h"
#include "bg_public.h"
#include "g_public.h"
#include "bg_defrag_global.h"
#include "bg_modes.h"
#include "bg_debug.h"
#include "bg_cmd.h"
#include "g_defrag.h"
#include "g_modes.h"
#include "g_dbcmds.h"


//==================================================================

// the "gameversion" client command will print this plus compile date
#define	GAMEVERSION	"tommyternal_mv"

#define BODY_QUEUE_SIZE		8

#define INFINITE			1000000
#define Q3_INFINITE			16777216 // (1 << 24)

#define	FRAMETIME			100					// msec
#define	CARNAGE_REWARD_TIME	3000
#define REWARD_SPRITE_TIME	2000

#define	INTERMISSION_DELAY_TIME	1000
#define	SP_INTERMISSION_DELAY_TIME	5000

// gentity->flags
#define	FL_GODMODE				0x00000010
#define	FL_NOTARGET				0x00000020
#define	FL_TEAMSLAVE			0x00000400	// not the first on the team
#define FL_NO_KNOCKBACK			0x00000800
#define FL_DROPPED_ITEM			0x00001000
#define FL_NO_BOTS				0x00002000	// spawn point not for bot use
#define FL_NO_HUMANS			0x00004000	// spawn point just for bots
#define FL_FORCE_GESTURE		0x00008000	// force gesture on client

#define ANIMENT_SPAWNER //allow animent spawners

// movers are things like doors, plats, buttons, etc
typedef enum {
	MOVER_POS1,
	MOVER_POS2,
	MOVER_1TO2,
	MOVER_2TO1
} moverState_t;

typedef enum //# material_e
{
	MAT_METAL = 0,
	MAT_GLASS,		
	MAT_ELECTRICAL,// (sparks)
	MAT_ORGANIC,// (not implemented)
	MAT_BORG,//borg chunks
	MAT_STASIS,//stasis chunks
	MAT_GLASS_METAL,//mixed chunk type
	NUM_MATERIALS
} material_t;

#define SP_PODIUM_MODEL		"models/mapobjects/podium/podium4.md3"

typedef enum 
{
	HL_NONE = 0,
	HL_FOOT_RT,
	HL_FOOT_LT,
	HL_LEG_RT,
	HL_LEG_LT,
	HL_WAIST,
	HL_BACK_RT,
	HL_BACK_LT,
	HL_BACK,
	HL_CHEST_RT,
	HL_CHEST_LT,
	HL_CHEST,
	HL_ARM_RT,
	HL_ARM_LT,
	HL_HAND_RT,
	HL_HAND_LT,
	HL_HEAD,
	HL_GENERIC1,
	HL_GENERIC2,
	HL_GENERIC3,
	HL_GENERIC4,
	HL_GENERIC5,
	HL_GENERIC6,
	HL_MAX
} HL_t;

//============================================================================



extern void *precachedKyle;
extern void *g2SaberInstance;

extern qboolean gEscaping;
extern int gEscapeTime;

#define TT_ACCOUNTFLAG_A_CHANGEMAPDEFAULTRACESTYLE		(1<<0)
#define TT_ACCOUNTFLAG_A_VOTEBESIDESMAP					(1<<1)
#define TT_ACCOUNTFLAG_A_ARENAGEN						(1<<2)
#define TT_ACCOUNTFLAG_A_USERSFORCELOGIN				(1<<3)
#define TT_ACCOUNTFLAG_A_ARENALESSMAPS					(1<<4) // list/callvote maps without arena files
#define TT_ACCOUNTFLAG_A_UPDATERANKS					(1<<5) 
#define TT_ACCOUNTFLAG_A_BLACKLISTMAPS					(1<<6) 
#define TT_ACCOUNTFLAG_A_DEMOMANAGE						(1<<7) 
#define TT_ACCOUNTFLAG_A_CHANGEMAP						(1<<8) 
#define TT_ACCOUNTFLAG_A_SANCTION						(1<<9) 

typedef enum getUserCmdType_s
{
	GETUSERCMD_NOADVANCE,
	GETUSERCMD_ADVANCECLIENTTHINK,
	GETUSERCMD_ADVANCERUNCLIENT,
} getUserCmdType_t;

typedef struct hashEntry_s {
	const char* text;
	struct hashEntry_s* next;
} hashEntry_t;


typedef struct cvarTable_s {
	vmCvar_t* vmCvar;
	char* cvarName;
	char* defaultString;
	int			cvarFlags;
	int			modificationCount;  // for tracking changes
	qboolean	trackChange;	    // track this variable, and announce if changed
	qboolean	teamShader;        // track and if changed, update shader state
	const char* desc;			//add description of cvar 
	struct {
		void		(*func)(struct cvarTable_s*);
		void* pparam1; // some pointer
		const char* cparam1;
		int			iparam1;
	} update;
} cvarTable_t;

#define TEAM_PLAYING	99		// team is != spectator

typedef struct gentity_s gentity_t;
typedef struct gclient_s gclient_t;

typedef enum simpleEntityClass_s { // so we can quickly check for some entity classes without string comparisons
	SEC_UNSPECIFIED,
	SEC_LASERTRAP,
	SEC_DETPACK,
	SEC_IRONMANFLAG
} simpleEntityClass_t;

typedef enum entityCollisionFlags_s {
	ECF_NORACERS = (1<<0),
	ECF_NODUELERS = (1<<1),
} entityCollisionFlags_t;

struct gentity_s {
	entityState_t	s;				// communicated by server to clients
	entityShared_t	r;				// shared by both the server system and game

	// DO NOT MODIFY ANYTHING ABOVE THIS, THE SERVER
	// EXPECTS THE FIELDS IN THAT ORDER!
	//================================

	struct gclient_s	*client;			// NULL if not a client

	qboolean	inuse;

	char		*classname;			// set in QuakeEd
	int			spawnflags;			// set in QuakeEd
	int			ttFlags;			// tommyternal flags :)

	int			teamnodmg;			// set in QuakeEd

	char		*roffname;			// set in QuakeEd
	char		*rofftarget;		// set in QuakeEd

	int			objective;
	int			side;

	int			passThroughNum;		// set to index to pass through (+1) for missiles

	int			aimDebounceTime;	// used only by turrets (PAS)
	int			painDebounceTime;	// used only by turrets (PAS)
	int			attackDebounceTime;	// used only by turrets (PAS)
	team_t		noDamageTeam;		// used only by turrets (PAS)

	int			roffid;				// if roffname != NULL then set on spawn

	qboolean	neverFree;			// if true, FreeEntity will only unlink
									// bodyque uses this

	int			flags;				// FL_* variables

	char		*model;
	char		*model2;
	int			freetime;			// level.time when the object was freed
	
	int			eventTime;			// events will be cleared EVENT_VALID_MSEC after set
	qboolean	freeAfterEvent;
	qboolean	unlinkAfterEvent;

	qboolean	physicsObject;		// if true, it can be pushed by movers and fall off edges
									// all game items are physicsObjects, 
	float		physicsBounce;		// 1.0 = continuous bounce, 0.0 = no bounce
	int			clipmask;			// brushes with this content value will be collided against
									// when moving.  items and corpses do not collide against
									// players, for instance

	// movers
	moverState_t moverState;
	int			soundPos1;
	int			sound1to2;
	int			sound2to1;
	int			soundPos2;
	int			soundLoop;
	gentity_t	*parent;
	gentity_t	*nextTrain;
	gentity_t	*prevTrain;
	vec3_t		pos1, pos2;

	const char	*message;
	const char	*overrideMessage;

	int			timestamp;		// body queue sinking, etc
	//int			hurt_timestamp; // for racemode clients, we reverse timestamp on tar

	float		angle;			// set in editor, -1 = up, -2 = down
	char		*target;
	char		*targetname;
	char		*team;
	char		*targetShaderName;
	char		*targetShaderNewName;
	gentity_t	*target_ent;

	float		speed;
	vec3_t		movedir;
	float		mass;
	int			setTime;

//Think Functions
	int			nextthink;
	void		(*think)(gentity_t *self);
	void		(*reached)(gentity_t *self);	// movers call this when hitting endpoint
	void		(*blocked)(gentity_t *self, gentity_t *other);
	void		(*touch)(gentity_t *self, gentity_t *other, trace_t *trace);
	void		(*leave)(gentity_t *self, gentity_t *other, trace_t *trace); // for defrag start triggers. they start when we LEAVE the trigger
	void		(*use)(gentity_t *self, gentity_t *other, gentity_t *activator);
	void		(*pain)(gentity_t *self, gentity_t *attacker, int damage);
	void		(*die)(gentity_t *self, gentity_t *inflictor, gentity_t *attacker, int damage, int mod);

	int			pain_debounce_time;
	int			fly_sound_debounce_time;	// wind tunnel
	int			last_move_time;

//Health and damage fields
	int			health;
	qboolean	takedamage;
	qboolean	damageindefrag;
	material_t	material;

	int			damage;
	int			dflags;
	int			splashDamage;	// quad will increase this without increasing radius
	int			splashRadius;
	int			methodOfDeath;
	int			splashMethodOfDeath;

	int			count;
	int			bounceCount;
	qboolean	alt_fire;

	gentity_t	*chain;
	gentity_t	*enemy;
	gentity_t	*activator;
	gentity_t	*teamchain;		// next entity in team
	gentity_t	*teammaster;	// master of the team

	// for running movers on client time
	gentity_t*	activatorReal; // same as activator, but gets cleared and is used for actual timing check. normal activator doesnt get cleared because places in code might rely on it not being NULL
	int			activatorLevelTimeDelta; // when we touch a mover, we log the time difference between usercmd time and level.time. Then we evaluate the mover position based on usercmd time + the offset.
	gentity_t*	activatedEntities;
	gentity_t*	nextActivatedEntity;

	int			watertype;
	int			waterlevel;

	int			contenttype; // e.g. if we're in CONTENTS_NOSPAWN

	int			noise_index;
	int			courseID;

	int			notVQ3; // q3 defrag thing
	int			notCPM; // q3 defrag thing

	// timing variables
	float		wait;
	float		random;
	int			delay;

	//rww - these values were created when we needed to keep track of things like this on the server
	//more, but now only clients really have a server g2 instance (though it is possible to create a
	//server-side g2 instance for a non-client). As with their client and shared counterparts, these
	//values have become somewhat generic values which are used out of convenience for a number of value
	//placeholders.
	int			boltpoint1;
	int			boltpoint2;
	int			boltpoint3;
	int			boltpoint4;

	int			bolt_Head;
	int			bolt_LArm;
	int			bolt_RArm;
	int			bolt_LLeg;
	int			bolt_RLeg;
	int			bolt_Waist;
	int			bolt_Motion;

	qboolean	isSaberEntity;

	int			damageRedirect; //if entity takes damage, redirect to..
	int			damageRedirectTo; //this entity number

	gitem_t		*item;			// for bonus items
	int			triggerLastPlayerContact[MAX_CLIENTS]; // if we are a trigger, when's the last time the player touched us? dont use this for anything gameplay relevaant, as respos does not restore it
	qboolean	triggerOnlyTraced; // if this is true for a trigger, we can only reach it via trace (so only trigger it while entering/leaving it)
	qboolean	triggerClientSpecific; // only works for a specific player (parent)
	checkpointSeed_t	checkpointSeed; // custom checkpoints get this to be able to save/load from db.

	checkpointTime_t	checkpointTimes[MAX_CLIENTS];
	checkpointTime_t	checkpointTimesSegNonReplay[MAX_CLIENTS];
	
	const char*	specialType; // for ez finding with G_Find

	qboolean	isLogical;		// Determines if this ent is logical or not
	int			laserPointerLastEventFlip;

	int			checkpointScore; // when stats.score for defrag run must be a certain value

	int			number; // q3 rally map support
	int			laps; // q3 rally map support

	int			spawnDefragPriority;

	gentity_t*	nextHashed; // next with same classname hash
	qboolean	belongsToParent; // when sending customized snapshots and someone has solo mode activated, don't show him this item if it doesn't belong to himself (sniper shots etc)

	int			bactaExtra; // extra heal amount for bacta (e.g. q3 bacta)
	qboolean	goneForNonRacers;
	int			availableTimeForNonRacers;

	// g_pushItems (thanks to Tr!Force and DeathSpike)
	vec3_t		origOrigin;

	qboolean	hideFromActiveRacers;

	struct {
		qboolean useable;
		vec3_t spawn1;
		vec3_t spawn2;
		float floorarea;
	} duelQueueSpawn;

	simpleEntityClass_t		simpleClass;
	entityCollisionFlags_t	collisionFlags;
	playerMode_e			belongsToMode;
};

#define SHOWNAME( x ) g_entities[x].client->pers.netname

#define DAMAGEREDIRECT_HEAD		1
#define DAMAGEREDIRECT_RLEG		2
#define DAMAGEREDIRECT_LLEG		3

typedef enum {
	CON_DISCONNECTED,
	CON_CONNECTING,
	CON_CONNECTED
} clientConnected_t;

typedef enum {
	SPECTATOR_NOT,
	SPECTATOR_FREE,
	SPECTATOR_FOLLOW,
	SPECTATOR_SCOREBOARD
} spectatorState_t;

typedef enum {
	TEAM_BEGIN,		// Beginning a team game, spawn at base
	TEAM_ACTIVE		// Now actively playing
} playerTeamStateState_t;

typedef struct {
	playerTeamStateState_t	state;

	int			location;

	int			captures;
	int			basedefense;
	int			carrierdefense;
	int			flagrecovery;
	int			fragcarrier;
	int			assists;
	int			flagsteal, flaghold;

	int			lasthurtcarrier;
	int			lastreturnedflag;
	int			flagsince;		//why was this a float!!?
	int			lastfraggedcarrier;
} playerTeamState_t;

typedef struct {
	int			clientSetting; // what the client hast actually set
	qboolean	clientSettingValid; // Did the client set something that is valid in principle?
	int			acceptedSetting; // what we have accepted as a valid setting from him 
	int			acceptedSettingMsec; // msec representation of the allowed setting. if toggle limiting is enabled, the client packet timing must be equal to this
	int			lastChange; // last time we have accepted a valid setting from the client
	int			lastNotification; // last time we have notified the client about the need to set a different com_physicsFps value. We do le center print, but don't wanna spam it on every frame, just every 2.5 seconds or so to be constant on the client's screen
	//int			wrongTimingToleratedCount; // Counts how many times the timing was wrong in a row, so we can allow a bit of leniency for people who get a lag.
	//int			goodTimingCount;
	//qboolean	lastTimingWasGood;
	qboolean	clientSendsPhysicsFps;
} physicsFpsState_t;

// the auto following clients don't follow a specific client
// number, but instead follow the first two active players
#define	FOLLOW_ACTIVE1	-1
#define	FOLLOW_ACTIVE2	-2

// vvv-serverside amflags
#define AMFLAG_MUTED 			1
#define AMFLAG_MUTED_PUBONLY 	2
#define AMFLAG_LOCKEDNAME		4
#define AMFLAG_LOCKEDTEAM		8
#define AMFLAG_ALTFOLLOW		16  //client can use alt-attack to follow prev client in spec

// client data that stays across multiple levels or tournament restarts
// this is achieved by writing all the data to cvar strings at game shutdown
// time and reading them back at connection time.  Anything added here
// MUST be dealt with in G_InitSessionData() / G_ReadSessionData() / G_WriteSessionData()
typedef struct {
	team_t		sessionTeam;
	int			spectatorOrder;		// for determining next-in-line to play
	spectatorState_t	spectatorState;
	int			spectatorClient;	// for chasecam and follow mode
	int			wins, losses;		// tournament stats
	int			selectedFP;			// check against this, if doesn't match value in playerstate then update userinfo
	int			saberLevel;			// similar to above method, but for current saber attack level
	qboolean	setForce;			// set to true once player is given the chance to set force powers
	int			updateUITime;		// only update userinfo for FP/SL if < level.time
	qboolean	teamLeader;			// true when this client is a team leader

	int			sessionId;			// to identify a unique session during this run of the executable

	playerMode_e	mode; // 1 when normal, 2 when racemode, and then theres extra modes so ppl can play different gamestyles of their choice (duel, all force, ironman...)
	modeTeam_e	modeTeam;
	qboolean	raceMode;
	raceStyle_t	raceStyle;
	raceStyle_t	mapStyleBaseline;	// The racestyle these settings are relative to. So that when we update a map style, we can update only the values that the player didn't customize.
	// noclip or sth similar was used. we cannot run or set spawns until we /kill and respawn. Only jump level and runFlags are relevant here. msec and style never gets overwritten, variant gets always overwritten

	qboolean	raceStateInvalidated;	
	qboolean	raceStateSoftInvalidated;	// can still set spawn but not start run. used to prevent teleport starts.
	qboolean	rollAngleInvalidated; // when we switch to or from strafebot mode... invalidate our roll angle since we are using it to tunnel. (this means we will only allow 0 until we get an actual 0, for safety)

	qboolean		hideLasers;
	soloState_t		solo;
	unsigned int	ignore;      // contains bits of all clients to be ignored, 0 - no one ignored, 0xFFFFFFFF - ignore all

	struct {
		int			id;
		int			flags;
		char		name[USERNAME_MAX_LEN + 1];
		qboolean	loggedIn;
		qboolean	forceLoggedIn;
	} login;

	subContestState_t subcontestVals[SUBCONTESTS_COUNT];

	int			lastHereTime; // for cross-map afk checking
	int			oldbuttons_immediate; // since we switched stuff up a bit with usercmd store and segmented replays... and also to carry on through sessions
	qboolean	sessionInitialized; // so for afk detection, when comparing to old buttons, we are comparing to a real value.

	nameTagType_t	nameTag;

	// vvv-serverside
	int					amflags;

	qboolean			firstEnterTimeSet;
	int					firstEnterTime;		// level.time the client first entered the game. could be negative when carried across map changes.
} clientSession_t;

// JK2MV
typedef struct {
	int			clientIP[4];
	qboolean	localClient;
} mvclientSession_t;

//
#define MAX_NETNAME			96	// was 36
#define	MAX_VOTE_COUNT		3


#define ANALYZE_BS
#define DEBUGFPS

#ifdef ANALYZE_BS

#define BUTTON_DBS			4096
#define ANGLES_HISTORY		32	//must be power of 2
#define ANGLES_MASK			(ANGLES_HISTORY-1)

typedef struct {
	//8 bytes. can we make it 4?
	byte tm_sec;     /* seconds after the minute - [0,59] */
	byte tm_min;     /* minutes after the hour - [0,59] */
	byte tm_hour;    /* hours since midnight - [0,23] */
	byte tm_mday;    /* day of the month - [1,31] */
	byte tm_mon;     /* months since January - [0,11] */
	byte tm_year;    /* years since 1900 */		//as of 2015, value is 115, so we still have a few years before we hit 127
	byte tm_wday;	 /* days since Sunday - [0,6] */
	byte tm_isdst;	 /* daylight savings time flag */
} smallTime_t;

void QtimeToSmallTime(qtime_t* qt, smallTime_t* st);

typedef struct {
	char	frametime;	//ms since previous usercmd_t
	char 	moves;		//bitmask of movement buttons held
	short	buttons;	//button_attack etc, buttons held this frame
	float	yawdelta;	//how many degrees did he turn in yaw, from previous frame till this?
} bsFrameSample_t;

#define NUM_BS_FRAME_SAMPLES		(ANGLES_HISTORY-1)	//-1 because we need one extra for making "delta" frames
typedef struct {
	bsFrameSample_t	frame[NUM_BS_FRAME_SAMPLES];
} bsRecord_t;

typedef struct {
	usercmd_t		frame[ANGLES_HISTORY];
	char			name[21];
	char			uname[USERNAME_MAX_LEN+1];
	int				sessionId;
	int				clientNum;
	int				unixtimeGameStart;
	int				unixtime;
	smallTime_t		time;
	unsigned int	checksum;
} bsRecordBig_t;

#define MOVE_FORWARD		1
#define MOVE_BACK			2
#define MOVE_LEFT			4
#define MOVE_RIGHT			8
#define MOVE_UP				16
#define MOVE_DOWN			32

void QDECL G_LogBsEvent(bsRecord_t* bsr, gentity_t* ent);
void QDECL G_LogBsEventBig(bsRecordBig_t* bsr, gentity_t* ent);

const char* BsRecordText(int i, bsFrameSample_t* frame);
void BuildBsRecord(bsRecord_t* bsr, gclient_t* client);
#endif



// ip sanctions
// temporary sanctions for bad behavior
// these aren't persisted across mapchanges atm.
//#define MAX_SANCTIONS_CLIENT 5//10
#define MAX_SANCTIONS_GLOBAL 200//1000
typedef enum sanctionType_s {
	SANCTION_INVALID,
	SANCTION_MODERESTRICTION,
} sanctionType_t;
typedef struct sanction_s {
	sanctionType_t	type;
	int				param1;
	unsigned		param2;
	int				expires;
	char			reason[30];
} sanction_t;
typedef struct ipSanction_s {
	int						ip[4];
	sanction_t				sanction;
	struct ipSanction_s*	next;
} ipSanction_t;

extern ipSanction_t ipSanctions[MAX_SANCTIONS_GLOBAL];
extern ipSanction_t* ipSanctionsFree;
extern ipSanction_t* ipSanctionsActive;

void G_InitIPSanctions(void);
void G_AddIPSanction(gentity_t* ent, int seconds, sanctionType_t type, int param1, unsigned int param2, const char* reason);
sanction_t* G_CheckIPSanctionMatchParam1(gentity_t* ent, sanctionType_t type, int param1);
sanction_t* G_CheckIPSanctionMatchParam2(gentity_t* ent, sanctionType_t type, unsigned int param2);
sanction_t* G_CheckIPSanctionMatchParams(gentity_t* ent, sanctionType_t type, int param1, unsigned int param2);



typedef struct runStats_s { // zero'd out every time we leave start timer
	int	startLevelTime;
	int startLessTime;
	float distanceTraveled;
	float distanceTraveled2D;
	float topSpeed;
	int saveposCount;
	int resposCount;
	int discardCount;
	int discardResposCount;
	int discardMaxDepth;
	float startTriggerSpeed;
	int courseId;
	char overrideMessage[COURSENAME_MAX_LEN + 1]; // on some maps we may wanna do this via start trigger
	int checkpoints;
	int score; // target_score uses this in defrag mode
	int warningFlags;
	rollState_t roll;
	runFpsStats_t fpsStats;
	q3TrackStatus_t q3RallyState;
} runStats_t;
typedef struct raceDropped_s { // zero'd out every time we leave start timer
	int			msecTime; // in non-toggle mode, packets get soft-"dropped" (not evaluated) if the msec value is wrong. We accumulate the loss here
	int			packetCount;
	int			lastNotification;
	int			lastNotificationMsecTime;
	int			lastNotificationPacketCount;
} raceDropped_t ;

typedef enum doubleTapType_s {
	DOUBLETAP_NONE,
	DOUBLETAP_KILL,
	DOUBLETAP_RESPOS,
	DOUBLETAP_NOCLIP,
	DOUBLETAP_LAUNCH,
	DOUBLETAP_AMTELE,
	DOUBLETAP_SETVIEWPOS,
	DOUBLETAP_TEAM,
} doubleTapType_t;

#define MAX_CUSTOM_CHECKPOINT_COUNT 10
#define MAX_TOTAL_CHECKPOINT_COUNT 200

typedef struct playerDamageSubTracker_s {
	int		damageDealt;
	int		damageReceived;
} playerDamageSubTracker_t;
typedef struct playerDamageTracker_s {
	playerDamageSubTracker_t	norm;
	playerDamageSubTracker_t	team;
} playerDamageTracker_t;
typedef struct tffaStats_s {
	int						kills;
	int						deaths;
	int						suicides;
	int						teamkills;
	playerDamageTracker_t	dmg;		// how much potential damage happened (quality of attack)
	playerDamageTracker_t	dmgReal;	// how much real damage transpired (after accounting for absorb, shield, rage etc)
} tffaStats_t;


typedef struct {
	int		rets;
	int		defense;
	int		assist;
	int		flaghold;
	int		flaggrabs;
	int		frags;
	int		score;
} teamStats_t;


#define TASCLIENT_TASMODE			(1<<0)
#define TASCLIENT_MACHINELEARNING	(1<<1)

typedef struct mapRating_s {
	qboolean	rated;
	float		rating;
} mapRating_t;

typedef struct gitRevision_s {
	const char* commitHashShort;
	unsigned int			unixtime;
	int						year; // qvm doesnt support short initialization
#if Q3_VM // for some reason qvm loses its shit when you have bytes in structs :)
	int					month;
	int					day;
	int					hour;
	int					minutes;
	int					seconds;
	int					pad;
#else
	byte				month;
	byte				day;
	byte				hour;
	byte				minutes;
	byte				seconds;
	byte				pad;
#endif
	struct gitRevision_s* next; // for hashtable
} gitRevision_t;

// client data that stays across multiple respawns, but is cleared
// on each level change or team change at ClientBegin()
typedef struct {
	clientConnected_t	connected;	
	usercmd_t	cmd;				// we would lose angles if not persistant
	qboolean	localClient;		// true if "ip" info key is "localhost"
	qboolean	initialSpawn;		// the first spawn should be at a cool location
	qboolean	predictItemPickup;	// based on cg_predictItems userinfo
	qboolean	pmoveFixed;			//
	char		netname[MAX_NETNAME];
	char		netnameNoModeTeam[MAX_NETNAME];
	char		netnameClean[MAX_NETNAME]; // from vvv-serverside. to search for clients ez i guess

	// name dedupe
	char		wantedNameColor[MAX_NETNAME];
	char		wantedNameBlank[MAX_NETNAME];
	int			nameNumber;

	int			maxHealth;			// for handicapping
	int			enterTime;			// level.time the client entered the game
	playerTeamState_t teamState;	// status in teamplay games
	int			voteCount;			// to prevent people from constantly calling votes
	int			voteValue;			// to prevent people from constantly calling votes
	int			teamVoteCount;		// to prevent people from constantly calling votes
	int			teamInfo;			// send team overlay updates?
	qboolean	botDelayed;			// Is ClientBegin still outstanding for this bot, because it was delayed?

	// savepos/respos
	//vec3_t		savePosPosition;
	//vec3_t		savePosVelocity;
	//vec3_t		savePosAngle;
	//playerState_t	savePosPlayerState;
	//raceStyle_t		savePosRaceStyle;
	savedPosition_t	savedPosition;
	qboolean		savePosUsed;
	savedPosition_t	savedSpawn;
	qboolean		savedSpawnUsed;
	raceStyle_t		savedSpawnRaceStyle;

	int			raceStartCommandTime;
	int			lastRaceResetTime;
	int			lastRaceFinishTime;
	int			raceBestTime;
	int			raceLastCheckpointTime;
	segmented_t segmented; // segmented run

	physicsFpsState_t	physicsFps;
	runStats_t			stats;
	raceDropped_t		raceDropped;

	struct {
		int checkpointNumbers[MAX_CUSTOM_CHECKPOINT_COUNT];
		int count;
	} df_checkpointData;

	int			laserPointerNum;
	int			laserPointerKeyStarted;

	qboolean	recordingDemo;//japro autodemo for defrag... :S
	qboolean	keepDemoMaybe;//japro autodemo for defrag... :S
	//qboolean	keepDemo;//japro autodemo for defrag... :S
	char		tempDemoName[MAX_QPATH];
	//char		demoName[MAX_QPATH];
	int			demoStartedTime;
	int			demoStoppedTime;
	int			stopRecordingTime;
	char		lastSubcourseFinishedName[COURSENAME_MAX_LEN + 1];

	qboolean	demoClipsPending;

	fpsMeasure_t	fpsMeasure;

	antiLoopState_t antiLoop;
	rollState_t roll;
	int			lastRaceTimerStartedCP;
	int			lastIronmanFlagGiven;
	int			lastDuel;
	int			lastDuelStart;
	int			lastDuelStatus; // -1 loss, 0 tie, 1 victory
	qboolean	stayOnMap; // when g_slowvote enabled

	struct {
		doubleTapType_t lastType;
		int lastTime;
	} doubleTap;

	int			lastSpawnPoint;
	int			chosenDefragSpawnPoint;
	int			normalFollowerPing;

	int			lastMovementTime; // for letting people /kill after not moving 10 seconds (when stuck somewhere or so)
	
	tffaStats_t	tffaStats;

	int			lastDebugFieldsUpdateTime;

	int			tasClient; // this client has identified itself as a TAS/hack client, so always force it into TAS mode in defrag. bitmask. 1 = force tas mode. 2 = hide from ingame players and follow spectators (for machine learning)
	qboolean	isHeadlessClient;
	int			ttClientFlags;

	int			inactivityToSpecTime;		// prevent ppl from being sent to spec for inactivity if this level.time is smaller than this

	// connectTime must be here so it clears on map_restart, cus else the time is fucked.
	int			connectTime;			//level.time the client connected

#ifdef ANALYZE_BS
	usercmd_t	backupcmd[ANGLES_HISTORY];	//a circular buffer containing info from latest usercmd_t's
	int			cmdstack;

	//after someone just succeeded in getting bs animation, collect few more samples so we can analyse
	//the client's yaw angles before and after the move
	//the d/bs sample will be in the "middle" and we get equally many samples before and after the bs move
#define BS_ANALYZE_SAMPLES			(ANGLES_HISTORY / 2)
	int			analyzestart;

	bsRecord_t	savedbs;
	int			numbs;

	float		lastDbsSpeed;
#endif

	int			lastDueled[MAX_CLIENTS]; // when we last dueled someone
	mapRating_t	mapRatings[MV_NUMSTYLES];

	int			lastLevelSpawnTime; // for scheduling FP_SEE in duel queue. always the level.time, not commandtime. never use for gameplay sensitive things (that could mess up a segmented replay)

	// this is for ironman spawns, to see how far the capper has traveled since any given saved pos
	int			distanceTraveled;
	float		distanceTraveledFraction;

	char		lastTeamInfoMessage[1400]; // very cringe but reasonably readable. TODO do something more efficient
	int			lastTeamInfoMessageSent;

	gitRevision_t*	mvsdkVersion;
	gitRevision_t*	mvVersion;

	struct {
		qboolean	flag;
		qboolean	mvsdk;
		qboolean	jk2mv;
		qboolean	uid;
	} nwh;

	int			ingameTime; // amount of time spent ingame non-afk not on spectator team. so we can decide if this player should be relevant for g_modesDefaultMajority

	int			antiWallhackBoxIndex; // each time we update the player's antiwh box, we increment this. that way we can determine if the vis status between 2 players needs to be updated (we remember the last status and boxindex for both players)
	//sanction_t	sanctions[MAX_SANCTIONS_CLIENT];
} clientPersistant_t;

typedef struct bufferPrint_s {
	char		buffer[MAX_STRING_CHARS]; // if we have a LOT of prints to send... concatenate them a bit.
	int			bufferLastFlushedOrUpdated; // so we dont accidentally forget or through an error
	int			curLen;
} bufferedPrint_t; 

#define ANTIWH_PRETRACE 0 // this was a fun experiment but its actually slower in release builds. the bsp-tree trace is much faster. don't wanna keep maintaining it so i'm defining it out and keeping it only as a historical curiosity.

typedef enum awhHiddenReasons_s {
	AWHFAIL_NOPATHFOUND,
	AWHFAIL_INSURFACE,
	AWHFAIL_INPVS_SKIP,
	AWHFAIL_IMPOSS_VIEWERPOINT_SKIP,
	AWHFAIL_VIEWERPOINT_WALLBLOCK_PLANE_SKIP,
	AWHFAIL_VIEWERPOINT_WALLBLOCK_PLANE_SKIP_HARD,
	AWHFAIL_VIEWEEPOINT_WALLBLOCK_PLANE_SKIP,
	AWHFAIL_VIEWEEPOINT_WALLBLOCK_PLANE_SKIP_HARD,
	AWHFAIL_VIEWERPOINT_DIRCHECK_SKIP,
	AWHFAIL_VIEWERPOINT_TRACE_FAIL,
	AWHFAIL_COUNT_REASONS
}awhHiddenReasons_t;

extern const char* awhHiddenReasonStrings[AWHFAIL_COUNT_REASONS];

typedef struct awhVis_s {
	int			hidden; // bitmask of reasons (awhHiddenReasons_t)
	int			winLineViewer;
	int			winLineViewee;
	int			lastCheck;
	int			viewerBoxIndex;
	int			vieweeBoxIndex;
	int			traces;
	int			tracesTotal;
} awhVis_t;

typedef struct awhBoxPt_s {
	vec3_t		pos;
	int			wallblocked; // 0 = not blocked; 1 = hit wall; 2 = all/startsolid
	vec3_t		wallblocknormal;
	float		wallblockdist;
} awhBoxPt_t;


#define ANTIWH_BOX_BASESIZE 9
#define ANTIWH_WIDEBOX_SIZE (ANTIWH_BOX_BASESIZE + 2) // viewer: same as viewee, but also firstpersonpos. no thirdpersonpos, it kills our optimization ideas
#define ANTIWH_WIDEBOX_FIRSTPERSONPOS (ANTIWH_WIDEBOX_SIZE - 2) // previous to last entry in widebox is firstperson
#define ANTIWH_WIDEBOX_THIRDPERSONPOS (ANTIWH_WIDEBOX_SIZE - 1) // last entry in widebox is thirdpersonpos (unused if viewer box is enabled)
#define ANTIWH_ALTORIGIN_POINTMASK ((1<<5)|(1<<6)|(1<<7)|(1<<8)) // see SE_RenderPlayerPoints. these indexes are offset from an alternate origin point inside the bounding box
#define ANTIWH_DIRCHECK_POINTMASK ((1<<1)|(1<<2)|(1<<3)|(1<<4)|(1<<5)|(1<<6)|(1<<7)|(1<<8)) // these are the points forming the large outer viewerbox. we can skip checking some of them if the dot product between the vector pointing back at the origin and the vector from the enemy point to the point is negative. the camera at that position would have no way of seeing him
typedef struct antiWallhackPlayerData_s {
	int			boxIndex; // based on continuously incrementing antiWallhackBoxIndex in pers
	float		boxSize;
	int			boxCreatedBitmask; // which indexes are already updated for given origin and crouching in this same struct
#if ANTIWH_PRETRACE
	vec3_t		boxCenter, boxMins, boxMaxs;
#endif
	vec3_t		origin;
	vec3_t		altOrigin; // for the top box parts, we trace from here
	vec3_t		rOrigin; // linked entity origin
	vec3_t		realViewHeightOrigin;
	int			maxsZ;
	awhBoxPt_t	box[ANTIWH_BOX_BASESIZE];		// viewee
	float		boxMaxDiagonal;

	float		viewerBoxSize;
	int			wideBoxCheckMask; // which indexes to check.
	awhBoxPt_t	viewerBox[ANTIWH_WIDEBOX_SIZE];  // base ANTIWH_BOX_BASESIZE indexes same as box
	float		viewerBoxMaxDiagonal;

	awhVis_t	visibleTo[MAX_CLIENTS];

	int			nextTestLine;
	int			nextTestLineWin;
	int			nextTestLineBox;
	int			lastBoxUpdate;
} antiWallhackPlayerData_t;

// this structure is cleared on each ClientSpawn(),
// except for 'client->pers' and 'client->sess'
struct gclient_s {
	// ps MUST be the first element, because the server expects it
	playerState_t	ps;				// communicated by server to clients

	// the rest of the structure is private to game
	clientPersistant_t	pers;
	clientSession_t		sess;

	int			invulnerableTimer;

	int			saberCycleQueue;

	qboolean	readyToExit;		// wishes to leave the intermission

	qboolean	noclip;

	int			lastCmdTime;		// level.time of last usercmd_t, for EF_CONNECTION
									// we can't just use pers.lastCommand.time, because
									// of the g_sycronousclients case
	int			buttons;
	int			oldbuttons;
	int			latched_buttons;

	//vec3_t		oldOrigin;

	// sum up damage over an entire frame, so
	// shotgun blasts give a single big kick
	int			damage_armor;		// damage absorbed by armor
	int			damage_blood;		// damage taken out of health
	int			damage_knockback;	// impact damage
	vec3_t		damage_from;		// origin for vector calculation
	qboolean	damage_fromWorld;	// if true, don't use the damage_from vector

	int			damageBoxHandle_Head; //entity number of head damage box
	int			damageBoxHandle_RLeg; //entity number of right leg damage box
	int			damageBoxHandle_LLeg; //entity number of left leg damage box

	int			accurateCount;		// for "impressive" reward sound

	int			accuracy_shots;		// total number of shots
	int			accuracy_hits;		// total number of hits

	//
	int			lastkilled_client;	// last client that this client killed
	int			lasthurt_client;	// last client that damaged this client
	int			lasthurt_mod;		// type of damage the client did

	// timers
	int			respawnTime;		// can respawn when time > this, force after g_forcerespwan
	int			inactivityTime;		// kick players when time > this
	qboolean	markedAsInactive;
	int			lastHereTime;		//japro to optimize bots / autorecord
	qboolean	inactivityWarning;	// qtrue if the five seoond warning has been given
	int			rewardTime;			// clear the EF_AWARD_IMPRESSIVE, etc when time > this

	int			airOutTime;

	int			lastKillTime;		// for multiple kill rewards

	qboolean	fireHeld;			// used for hook
	gentity_t	*hook;				// grapple hook if out

	int			switchTeamTime;		// time the player switched teams

	// timeResidual is used to handle events that happen every second
	// like health / armor countdowns and regeneration
	int			timeResidual;

	char		*areabits;

	void		*ghoul2;		// In parallel with the centity, there is a corresponding ghoul2 model for players.
								// This is an instance that is maintained on the server side that is used for 
								// determining saber position and per-poly collision

	vec3_t		lastSaberTip;		//position of saber tip last update
	vec3_t		lastSaberBase;		//position of saber base last update

	vec3_t		lastSaberDir_Always; //every getboltmatrix, set to saber dir
	vec3_t		lastSaberBase_Always; //every getboltmatrix, set to saber base
	int			lastSaberStorageTime; //server time that the above two values were updated (for making sure they aren't out of date)

	qboolean	hasCurrentPosition;	//are lastSaberTip and lastSaberBase valid?

	int			dangerTime;		// level.time when last attack occured

	int			forcePowerSoundDebounce; //if > level.time, don't do certain sound events again (drain sound, absorb sound, etc)

	qboolean	fjDidJump;

	vec3_t		pauseSavedViewangles;

	// TODO how does restoreposition affect this?
	vec3_t		prePmovePosition;
	vec3_t		prePmoveMins;
	vec3_t		prePmoveMaxs;
	vec3_t		postPmovePosition; // because we might get teleported in a trigger and then get wrong interpolation when using ps.origin in a later defrag trigger
	vec3_t		postPmoveMins;
	vec3_t		postPmoveMaxs;
	qboolean	prePmovePositionSet;
	qboolean	prePmoveEFlags;
	int			prePmoveCommandTime;
	vec3_t		triggerMins; //mins/maxes used for evaluating triggers, for consistency. used for race triggers.
	vec3_t		triggerMaxs; 

	int			lastMsecValue;

	qboolean	lastSnapshotSentCommandTime;
	qboolean	lastSnapshotSent;
	qboolean	anyClientMovedSinceSnapshot;

	int			forcePowerMicroRegenBuffer; // forcepower regen buffer multiplied by 1000. when we get above 1000, we divide by 1000 and add to forcepower and subtract from this
	int			triggerTimes[MAX_GENTITIES]; // to have SLIGHTLY more deterministic behavior with trigger_multiple etc.
	int			entityStates[MAX_GENTITIES]; // allow us to store some simplistic states about other entities, like func_usable. letting us know if the func_usable is turned on/off for this player
	
	int			randomLastCenterprint;

	qboolean	clientIsZombified; // technically disconnected but we're necromancing and keeping him around to finish a segmented replay

	vec3_t		oldPostPmovePosition;

	bufferedPrint_t	bufferedPrint;

	int			lastScoresMessage;

	//qboolean	isIronMan;
	int			ironmanDangerPoints; // for every 10 seconds of being near an enemy, you gain 1 point as ironman

	int			bactaExtra; // extra amount restored by bacta (e.g. q3 bacta)
	int			messageSystemWarningShowed;

	vec3_t		preKnockbackVelocity;

	antiWallhackPlayerData_t	antiwh;
};


typedef enum debugType_s {
	DEBUG_NONE,
	DEBUG_ANTIWALLHACK,
	DEBUG_IRONMANSPAWNS
} debugType_t;
typedef struct antiWallhackDebug_s {
	debugField_t*	tracesPerSecondCountFloat;
	debugField_t*	tracesPerSecondSpeedFloat;
	debugField_t*	pointContentsPerSecondCountFloat;
	int				tracesDone;
	int				pointContentsDone;
	int				lastServerTime;
} antiWallhackDebug_t;
typedef struct debugState_s {
	debugType_t		debug;
	gentity_t*		ent;
	debugVar_t		debugVars[MAXDEBUGVARS];
	int				debugVarCount;
} debugState_t;

extern antiWallhackDebug_t antiWhDebug;

#define MAX_QUEUED_DEMO_CLIPS 10
typedef enum queuedDemoClipState_s {
	QDC_INACTIVE,
	QDC_WAITING,
	QDC_EXECUTING,
} queuedDemoClipState_t;
typedef struct queuedDemoClip_s {
	queuedDemoClipState_t	state;
	qboolean	executing;
	int			clientNum;
	int			when;
	char		cmd[MAX_STRING_CHARS];
} queuedDemoClip_t;

typedef struct leakyBucket_s {
	int					lastTime;
	int					burst;
} leakyBucket_t;

typedef enum miniMapAutoGenState_s {
	MMAGS_QUEUED,
	MMAGS_CHECKEXISTENCE,
	MMAGS_EXISTS,
	MMAGS_NOTEXISTS,
}miniMapAutoGenState_t;

//
// this structure is cleared as each map is entered
//
#define	MAX_SPAWN_VARS			64
#define	MAX_SPAWN_VARS_CHARS	4096

typedef struct {
	struct gclient_s	*clients;		// [maxclients]

	struct gentity_s	*gentities;
	int			gentitySize;
	int			num_entities;		// current number, <= MAX_GENTITIES
	int			num_logicalents;	// current numner of logical ents, > MAX_GENTIIES, <= MAX_LOGICALENTS

	int			warmupTime;			// restart match at this time

	fileHandle_t	logFile;	
#ifdef ANALYZE_BS
	fileHandle_t	bsLogFile;
	fileHandle_t	bsLogFileBig;
#endif

	// store latched cvars here that we want to get at often
	int			maxclients;

	int			framenum;
	int			time;					// in msec
	int			previousTime;			// so movers can back up when blocked

	int			frameTimeMsec;

	int			startTime;				// level.time the map was started
	int			startUnixTime;

	int			teamScores[TEAM_NUM_TEAMS];
	int			lastTeamLocationTime;		// last time of client team location update
	int			teamLocationChanged;		// when health/armor changes. send early updates
	leakyBucket_t	teamLocationRateLimiter;

	qboolean	newSession;				// don't use any old session data, because
										// we changed gametype

	qboolean	restarted;				// waiting for a map_restart to fire

#ifdef DEBUGFPS
	float	avgfps;
	int		fpsSamples;
	int		fpsFrameTime;
#endif

	int 		lockedTeams;

#define G_BLUETEAM		0
#define G_REDTEAM		1
	teamStats_t	teamstats[2];

	int			numConnectedClients;
	int			numFullyConnectedClients;
	int			numNonSpectatorClients;	// includes connecting clients
	int			numPlayingClients;		// connected, non-spectators
	int			sortedClients[MAX_CLIENTS];		// sorted by score
	int			follow1, follow2;		// clientNums for auto-follow spectators

	int			snd_fry;				// sound index for standing in lava

	int			warmupModificationCount;	// for detecting if g_warmup is changed

	// voting state
	char		voteString[MAX_STRING_CHARS];
	char		voteDisplayString[MAX_STRING_CHARS];
	int			voteTime;				// level.time vote was called
	int			voteExecuteTime;		// time the vote is executed
	int			voteYes;
	int			voteNo;
	int			numVotingClients;		// set by CalculateRanks

#ifdef ANALYZE_BS
	int 		lastBsClient;
	bsRecord_t	lastSuspiciousBs;
	char		lastSuspiciousBsInfo[256];
#endif

	qboolean	votingOpinion;
	qboolean	votingOpinionAll;

	qboolean	votingGametype;
	int			votingGametypeTo;

	// team voting state
	char		teamVoteString[2][MAX_STRING_CHARS];
	int			teamVoteTime[2];		// level.time vote was called
	int			teamVoteYes[2];
	int			teamVoteNo[2];
	int			numteamVotingClients[2];// set by CalculateRanks

	// spawn variables
	qboolean	spawning;				// the G_Spawn*() functions are valid
	int			numSpawnVars;
	char		*spawnVars[MAX_SPAWN_VARS][2];	// key / value pairs
	int			numSpawnVarChars;
	char		spawnVarChars[MAX_SPAWN_VARS_CHARS];

	#define		UNPAUSE_COUNTDOWN	5000
	int			unpauseTime;			//when level.time hits this, unpause the game if it is paused.
	int			unpauseClient;

	// intermission state
	int			intermissionQueued;		// intermission was qualified, but
										// wait INTERMISSION_DELAY_TIME before
										// actually going there so the last
										// frag can be watched.  Disable future
										// kills during this delay
	int			intermissiontime;		// time the intermission was started
	char		*changemap;
	qboolean	readyToExit;			// at least one client wants to exit
	int			exitTime;
	vec3_t		intermission_origin;	// also used for spectator spawns
	vec3_t		intermission_angle;

	qboolean	locationLinked;			// target_locations get linked
	gentity_t	*locationHead;			// head of the location list
	int			bodyQueIndex;			// dead bodies
	gentity_t	*bodyQue[BODY_QUEUE_SIZE];
	int			portalSequence;

	raceStyle_t	mapDefaultRaceStyle;
	qboolean	mapDefaultsConfirmed;
	qboolean	mapDefaultsLoadFailed;
	int			mapDefaultsProblemLastAnnounced;

	//raceStyle_t	mapDefaultRaceStyleOld;

	// MVSDK
	qboolean	bboxEncoding;
	qboolean	modelindexTime2;

	// tommyternal
	int			nonDeterministicEntities; // if the level contains any movers or certain target_ things, show a warning to people doing segmented runs
	gentity_t*	playerStats[MAX_CLIENTS];

	int			dfStartTriggerTypes;			//bitmask of dfTriggerTypes_t
	int			dfEndTriggerTypes;				//bitmask of dfTriggerTypes_t
	int			dfCheckPointTriggerTypes;		//bitmask of dfTriggerTypes_t


	char		courseName[MAX_COURSE_COUNT][COURSENAME_MAX_LEN + 1];//japro defrag
	int			numCourses;
	qboolean	emptyNameCourseExists;
	qboolean	hasArenaInfo;
	qboolean	hasQ3StyleSpecificSpawns;
	qboolean	mustGenerateArena;
	qboolean	allRaceGenerationAlreadyCalled;
	struct {
		int mapIterator;
		int lastUpdate;
		miniMapAutoGenState_t state;
	} minimap;
	int			minimapGenerationIterator;
	int			lastMinimapGeneration;
	qboolean	arenasLoaded;
	qboolean	blacklistsLoaded;
	qboolean	shouldUpdateMapRanks;
	char		message[MAX_STRING_CHARS]; // map message (some maps provide it and its like a long level name, can use for arena auto gen

	// q3 rally map support
	//int			startRaceTime;
	//int			finishRaceTime;
	//int			winnerNumber;
	qboolean	q3r_trackIsReversable;
	int			q3r_numberOfLaps;

	// map variables
	qboolean	q3r_hasStartFinish;
	int			q3r_numCheckpoints;

	int			lastAllRankUpdate;
	int			nextRandomTip;
	int			lastIronManKilled;
	simplePos_t	ironManCurrentPosition;
	qboolean	ironManCurrentPositionSet;
	int			ironManClientNum;
	simplePos_t	ironManPos[IRONMAN_MAX_PAST_POSITIONS_COUNT];
	int			ironManPosCount;
	int			lastIronManPosSaved;
	simplePos_t	ironManPosQuick[IRONMAN_MAX_PAST_POSITIONS_COUNT_QUICK];
	int			ironManPosCountQuick;
	int			lastIronManQuickPosSaved;
	
	int			highestDefragSpawnPriority;
	int			deathMatchSpawnCount;

	char		tempDemoNamePrefix[20];

	debugState_t	debugState;

	queuedDemoClip_t	queuedDemoClips[MAX_QUEUED_DEMO_CLIPS];
	qboolean	playerSnapshotsConfirmed; // we have confirmed that we are receiving playersnapshot api calls from the engine.
} level_locals_t;


//
// g_spawn.c
//
qboolean	G_SpawnString( const char *key, const char *defaultString, char **out );
// spawn string returns a temporary reference, you must CopyString() if you want to keep it
qboolean	G_SpawnFloat( const char *key, const char *defaultString, float *out );
qboolean	G_SpawnInt( const char *key, const char *defaultString, int *out );
qboolean	G_SpawnVector( const char *key, const char *defaultString, float *out );
void		G_SpawnEntitiesFromString( void );
char *G_NewString( const char *string );

//
// g_cmds.c
//
qboolean G_IsRegisteredKeyword(const char* s, qboolean allowModeNames, qboolean allowMovementModes, qboolean allowLeaderboardNames, qboolean allowAllNumbers);
void Cmd_Score_f (gentity_t *ent);
void StopFollowing( gentity_t *ent );
void StopFollowingClient(gentity_t* ent);
void BroadcastTeamChange( gclient_t *client, int oldTeam );
qboolean SetTeam( gentity_t *ent, const char *s );
void Cmd_FollowCycle_f( gentity_t *ent, int dir );
void Cmd_SaberAttackCycle_f(gentity_t *ent);
int G_ItemUsable(playerState_t *ps, int forcedUse,gentity_t* ent);
void Cmd_ToggleSaber_f(gentity_t *ent);
void Cmd_EngageDuel_f(gentity_t *ent);
void G_SayTo(gentity_t* ent, gentity_t* other, int mode, int color, const char* name, const char* message, const char* append);
char* ConcatArgsQuoted(int start);
void G_ResetClientVote(gclient_t* client);
const char* G_Argv(int arg); 
int G_FindPlayerFromString(const char* buf);
const char* G_ClientNameWithPrefix(gentity_t* ent, const int maxNameChars);
const char* G_ClientNameFixedLength(gentity_t* ent, const int numChars);
char ColorCodeForClient(gentity_t* target, qboolean botSpecialColor);
char* ConcatArgs(int start);
void G_SendPlayerMapRatingsUIInfo(gentity_t* ent); 
void G_CheckPlayerMapRatings(gentity_t* ent);
qboolean G_SlowVoteActive();
void G_MiniMapInsert(const char* course, const char* minimap);
void G_MiniMapCheckExistence(const char* requestmap);

gentity_t *G_GetDuelWinner(gclient_t *client); 
qboolean G_PlayerCanDuel(gentity_t* ent, qboolean message, qboolean challenged);
void G_StartDuel(gentity_t* ent, gentity_t* challenged, qboolean message);

//
// g_items.c
//
void ItemUse_Binoculars(gentity_t *ent);
void ItemUse_Shield(gentity_t *ent);
void ItemUse_Sentry(gentity_t *ent);
void ItemUse_Seeker(gentity_t *ent);
void ItemUse_MedPack(gentity_t *ent);

void G_CheckTeamItems( void );
void G_RunItem( gentity_t *ent );
void RespawnItem( gentity_t *ent );

void UseHoldableItem( gentity_t *ent );
void PrecacheItem (gitem_t *it);
gentity_t *Drop_Item( gentity_t *ent, gitem_t *item, float angle, int ammoCount);
gentity_t *LaunchItem( gentity_t* oldOwner, gitem_t *item, vec3_t origin, vec3_t velocity, int ammoCount);
void SetRespawn (gentity_t *ent, float delay);
void G_SpawnItem (gentity_t *ent, gitem_t *item);
void FinishSpawningItem( gentity_t *ent );
void Think_Weapon (gentity_t *ent);
int ArmorIndex (gentity_t *ent);
void	Add_Ammo (gentity_t *ent, int weapon, int count);
void Touch_Item (gentity_t *ent, gentity_t *other, trace_t *trace);

void ClearRegisteredItems( void );
void RegisterItem( gitem_t *item );
void SaveRegisteredItems( void );

//
// g_modes.c
//
void ModeClientRespawning(gentity_t* ent);
qboolean ModePreventDamage(gentity_t* attacker, gentity_t* target);
team_t ValidateClientModeTeam(gentity_t* ent, team_t wishTeam);
qboolean ClientSetModeTeam(gentity_t* ent, modeTeam_e modeTeam);
void SetClientMode(gentity_t* ent, playerMode_e mode);
int G_ClientIsIronmanCapper(gentity_t* ent, qboolean strict);
void ClientSetDefaultMode(gentity_t* ent, qboolean allowDefrag);
void ClientSetModeReal(gentity_t* ent, playerMode_e mode);
int GetDefaultPlayerMode(qboolean allowDefrag, int clientNum);

//
// g_utils.c
//
int G_ModelIndex( const char *name );
int		G_SoundIndex( const char *name );
int		G_EffectIndex( const  char *name );
void	G_TeamCommand( team_t team, char *cmd );
void	G_KillBox (gentity_t *ent);
gentity_t *G_Find (gentity_t *from, int fieldofs, const char *match);
gentity_t *G_FindByClassName (gentity_t *from, const char *match);
gentity_t *G_FindByClassNameFast (gentity_t *from, const char *match);
int		G_RadiusList ( vec3_t origin, float radius,	gentity_t *ignore, qboolean takeDamage, gentity_t *ent_list[MAX_GENTITIES]);
gentity_t *G_PickTarget (char *targetname, qboolean allowRandom, int* numChoices);
void	G_UseTargets (gentity_t *ent, gentity_t *activator);
void	G_SetMovedir ( vec3_t angles, vec3_t movedir);
void	G_SetAngles( gentity_t *ent, vec3_t angles );

void	G_InitGentity( gentity_t *e ); 
void		G_UnlistFromHashTable(gentity_t* ent);
void		G_SetClassName(gentity_t* ent, char* classname);
gentity_t	*G_Spawn (void); 
gentity_t	*G_SpawnAfter (gentity_t* ent); 
gentity_t	*G_SpawnLogical(void);
gentity_t *G_TempEntity( vec3_t origin, int event );
gentity_t	*G_PlayEffect(int fxID, vec3_t org, vec3_t ang);
gentity_t *G_ScreenShake(vec3_t org, gentity_t *target, float intensity, int duration, qboolean global);
void	G_MuteSound( int entnum, int channel );
gentity_t* G_Sound( gentity_t *ent, int channel, int soundIndex );
void	G_SoundAtLoc( vec3_t loc, int channel, int soundIndex );
void	G_EntitySound( gentity_t *ent, int channel, int soundIndex );
void	TryUse( gentity_t *ent );
void	G_SendG2KillQueue(void);
void	G_KillG2Queue(int entNum);
void	G_FreeEntity( gentity_t *e );
qboolean	G_EntitiesFree( void );
int		generateHashValue(const char* fname, const int size);
void	G_GetClientsPVSMask(gentity_t* entityToSee, qboolean serverLike, int clientMask[2]);

void	G_TouchTriggers (gentity_t *ent);
void	G_TouchSolids (gentity_t *ent);

//
// g_object.c
//

extern void G_RunObject			( gentity_t *ent );


float	*tv (float x, float y, float z);
char	*vtos( const vec3_t v );

void G_AddPredictableEvent( gentity_t *ent, int event, int eventParm );
void G_AddEvent( gentity_t *ent, int event, int eventParm );
void G_SetOrigin( gentity_t *ent, vec3_t origin );
void AddRemap(const char *oldShader, const char *newShader, float timeOffset);
const char *BuildShaderStateConfig(void);
/*
Ghoul2 Insert Start
*/
int G_SkinIndex( const char *name );

// CG specific API access
void		trap_G2_ListModelSurfaces(void *ghlInfo);
void		trap_G2_ListModelBones(void *ghlInfo, int frame);
void		trap_G2_SetGhoul2ModelIndexes(void *ghoul2, qhandle_t *modelList, qhandle_t *skinList);
qboolean	trap_G2_HaveWeGhoul2Models(void *ghoul2);
qboolean	trap_G2API_GetBoltMatrix(void *ghoul2, const int modelIndex, const int boltIndex, mdxaBone_t *matrix,
								const vec3_t angles, const vec3_t position, const int frameNum, qhandle_t *modelList, vec3_t scale);
qboolean	trap_G2API_GetBoltMatrix_NoReconstruct(void *ghoul2, const int modelIndex, const int boltIndex, mdxaBone_t *matrix,
								const vec3_t angles, const vec3_t position, const int frameNum, qhandle_t *modelList, vec3_t scale);
/*
qboolean	trap_G2API_GetBoltMatrix_NoRecNoRot(void *ghoul2, const int modelIndex, const int boltIndex, mdxaBone_t *matrix,
								const vec3_t angles, const vec3_t position, const int frameNum, qhandle_t *modelList, vec3_t scale);
int			trap_G2API_InitGhoul2Model(void **ghoul2Ptr, const char *fileName, int modelIndex, qhandle_t customSkin,
						  qhandle_t customShader, int modelFlags, int lodBias);
int			trap_G2API_AddBolt(void *ghoul2, int modelIndex, const char *boneName);
void		trap_G2API_SetBoltInfo(void *ghoul2, int modelIndex, int boltInfo);

int			trap_G2API_CopyGhoul2Instance(void *g2From, void *g2To, int modelIndex);
void		trap_G2API_CopySpecificGhoul2Model(void *g2From, int modelFrom, void *g2To, int modelTo);
void		trap_G2API_DuplicateGhoul2Instance(void *g2From, void **g2To);
qboolean	trap_G2API_HasGhoul2ModelOnIndex(void *ghlInfo, int modelIndex);
qboolean	trap_G2API_RemoveGhoul2Model(void *ghlInfo, int modelIndex);
void		trap_G2API_CleanGhoul2Models(void **ghoul2Ptr);
void		trap_G2API_CollisionDetect ( CollisionRecord_t *collRecMap, void* ghoul2, const vec3_t angles, const vec3_t position,
								int frameNumber, int entNum, vec3_t rayStart, vec3_t rayEnd, vec3_t scale, int traceFlags, int useLod, float fRadius );

qboolean	trap_G2API_SetBoneAngles(void *ghoul2, int modelIndex, const char *boneName, const vec3_t angles, const int flags,
								const int up, const int right, const int forward, qhandle_t *modelList,
								int blendTime , int currentTime );
void		trap_G2API_GetGLAName(void *ghoul2, int modelIndex, char *fillBuf);
qboolean	trap_G2API_SetBoneAnim(void *ghoul2, const int modelIndex, const char *boneName, const int startFrame, const int endFrame,
							  const int flags, const float animSpeed, const int currentTime, const float setFrame , const int blendTime );
*/
/*
Ghoul2 Insert End
*/

int trap_G_COOL_API_SetBrushModelContentFlags(gentity_t* entity, int flags, coolApiSetBModelCFlagsMode_t mode);

int trap_G_COOL_API_PlayerUserCmdAdd(int clientNum, usercmd_t* ucmd, posHashType_t posHash); // returns index
int trap_G_COOL_API_PlayerUserCmdRemove(int clientNum, int from, int to); // from and to are inclusive
int trap_G_COOL_API_PlayerUserCmdClear(int clientNum);
qboolean trap_G_COOL_API_PlayerUserCmdGet(int clientNum, int index, usercmd_t* ucmd, posHashType_t* posHash);
int trap_G_COOL_API_PlayerUserCmdGetCount(int clientNum);
void trap_G_COOL_API_NonEpsilonTrace(trace_t* results, const vec3_t start, const vec3_t mins, const vec3_t maxs, const vec3_t end, int passEntityNum, int contentmask);
void trap_G_COOL_API_NonEpsilonTraceCapsule(trace_t* results, const vec3_t start, const vec3_t mins, const vec3_t maxs, const vec3_t end, int passEntityNum, int contentmask);
void trap_G_COOL_API_SendBackUCMD_GameGenerated(int clientNum, usercmd_t* ucmd);
void trap_G_COOL_API_CustomEpsilonTrace(trace_t* results, const vec3_t start, const vec3_t mins, const vec3_t maxs, const vec3_t end, int passEntityNum, int contentmask, qboolean customEpsilonTrace, float customEpsilon, int traceCustomFlags);
void trap_G_COOL_API_CustomEpsilonTraceCapsule(trace_t* results, const vec3_t start, const vec3_t mins, const vec3_t maxs, const vec3_t end, int passEntityNum, int contentmask, qboolean customEpsilonTrace, float customEpsilon, int traceCustomFlags);
void trap_G_COOL_API_CrossServerCommand(const char* cmd);
int	trap_G_COOL_API_Benchmark(const int flags, const int param1, const int param2, const int param3, float* multiResultArr, const int multiResultArrSize);
int trap_G_COOL_API_PointContentsHullFast(const vec3_t point);
qboolean trap_G_COOL_API_MakeASCIIMinimap(const char* bspFile, char* buffer, int buffersize, int width, int height, qboolean autoshrink, byte* floatbuf, int floatbufsize, int* finalWidth, int* finalHeight); // floatbuf is optional for raw normal data returned
int trap_G_COOL_API_InPVSEntity(const vec3_t p1, gentity_t* ent);

//qboolean	trap_G_COOL_API_DB_EscapeString(char* input, int size);
//qboolean	trap_G_COOL_API_DB_AddRequest(byte* reference, int referenceLength, int requestType, const char* request);
//qboolean	trap_G_COOL_API_DB_AddRequestTyped(byte* reference, int referenceLength, int requestType, const char* request, DBRequestType_t dbRequestType);
//qboolean	trap_G_COOL_API_DB_NextResponse(int* requestType, int* affectedRows, int* status, char* errorMessage, int errorMessageSize, byte* reference, int referenceLength);
//qboolean	trap_G_COOL_API_DB_GetReference(byte* reference, int referenceLength);
//qboolean	trap_G_COOL_API_DB_NextRow();
//int			trap_G_COOL_API_DB_GetInt(int place);
//void		trap_G_COOL_API_DB_GetFloat(int place, float* value);
//qboolean	trap_G_COOL_API_DB_GetString(int place, char* out, int outSize);
//
//qboolean	trap_G_COOL_API_DB_AddPreparedStatement(byte* reference, int referenceLength, int requestType, const char* request);
//qboolean	trap_G_COOL_API_DB_PreparedBindString(const char* string);
//qboolean	trap_G_COOL_API_DB_PreparedBindFloat(float number);
//qboolean	trap_G_COOL_API_DB_PreparedBindInt(int number);
//qboolean	trap_G_COOL_API_DB_PreparedBindBinary(byte* data, int dataLength);
//qboolean	trap_G_COOL_API_DB_FinishAndSendPreparedStatement();
//int			trap_G_COOL_API_DB_GetBinary(int place, byte* out, int outSize);
//qboolean	trap_G_COOL_API_DB_PreparedBindNull();
//qboolean	trap_G_COOL_API_DB_GetMoreResults(int* affectedRows);

qboolean	G_COOL_API_DB_EscapeString(char* input, int size);
qboolean	G_COOL_API_DB_AddRequest(byte* reference, int referenceLength, int requestType, const char* request);
qboolean	G_COOL_API_DB_AddRequestTyped(byte* reference, int referenceLength, int requestType, const char* request, DBRequestType_t dbRequestType);
qboolean	G_COOL_API_DB_NextResponse(int* requestType, int* affectedRows, int* status, char* errorMessage, int errorMessageSize, byte* reference, int referenceLength);
qboolean	G_COOL_API_DB_GetReference(byte* reference, int referenceLength);
qboolean	G_COOL_API_DB_NextRow();
int			G_COOL_API_DB_GetInt(int place);
void		G_COOL_API_DB_GetFloat(int place, float* value);
qboolean	G_COOL_API_DB_GetString(int place, char* out, int outSize);

qboolean	G_COOL_API_DB_AddPreparedStatement(byte* reference, int referenceLength, int requestType, const char* request);
qboolean	G_COOL_API_DB_PreparedBindString(const char* string);
qboolean	G_COOL_API_DB_PreparedBindFloat(float number);
qboolean	G_COOL_API_DB_PreparedBindInt(int number);
qboolean	G_COOL_API_DB_PreparedBindBinary(byte* data, int dataLength);
qboolean	G_COOL_API_DB_FinishAndSendPreparedStatement();
int			G_COOL_API_DB_GetBinary(int place, byte* out, int outSize);
qboolean	G_COOL_API_DB_PreparedBindNull();
qboolean	G_COOL_API_DB_GetMoreResults(int* affectedRows);

// COOL_APIFEATURE_JEDI_ACADEMY
int         trap_G_COOL_API_GetNumLanguages(void);
void        trap_G_COOL_API_GetLanguageName(int languageIndex, char *buffer, unsigned int bufferSize);
void        trap_G_COOL_API_GiveMeVectorFromMatrix(mdxaBone_t *boltMatrix, int flags, vec3_t vec);
qboolean    trap_G_COOL_API_SetSkin(void *ghoul2, int modelIndex, qhandle_t customSkin, qhandle_t renderSkin);
qboolean    trap_G_COOL_API_SkinlessModel(void *ghlInfo, int modelIndex);
int         trap_G_COOL_API_GetSurfaceRenderStatus(void *ghoul2, int modelIndex, const char *surfaceName);
qboolean    trap_G_COOL_API_AttachG2Model(void *ghoul2From, int modelIndexFrom, void *ghoul2To, int toBoltIndex, int toModel);
uint32_t    trap_G_COOL_API_GetFileVersion(const char *fileName);

//qboolean	G_InsertRun(gentity_t* ent, int milliseconds, float topspeed, float average, float distance, int warningFlags, int levelTimeFinish, int commandTimeFinish, int runId);
qboolean	G_InsertRun(finishedRunInfo_t* runInfo);
gentity_t*	DB_VerifyClient(int clientNum, ip_t ip);

//
// g_combat.c
//
qboolean CanDamage (gentity_t *targ, vec3_t origin);
void G_Damage (gentity_t *targ, gentity_t *inflictor, gentity_t *attacker, vec3_t dir, vec3_t point, int damage, int dflags, int mod);
qboolean G_RadiusDamage (vec3_t origin, gentity_t *attacker, float damage, float radius, gentity_t *ignore, int mod);
void body_die( gentity_t *self, gentity_t *inflictor, gentity_t *attacker, int damage, int meansOfDeath );
void TossClientWeapon(gentity_t *self, vec3_t direction, float speed);
void TossClientItems( gentity_t *self, int meansOfDeath);
void TossClientCubes( gentity_t *self );
void ExplodeDeath( gentity_t *self );
void G_CheckForDismemberment(gentity_t *ent, vec3_t point, int damage, int deathAnim);
extern int gGAvoidDismember;


// damage flags
#define DAMAGE_NORMAL				0x00000000	// No flags set.
#define DAMAGE_RADIUS				0x00000001	// damage was indirect
#define DAMAGE_NO_ARMOR				0x00000002	// armour does not protect from this damage
#define DAMAGE_NO_KNOCKBACK			0x00000004	// do not affect velocity, just view angles
#define DAMAGE_NO_PROTECTION		0x00000008  // armor, shields, invulnerability, and godmode have no effect
#define DAMAGE_NO_TEAM_PROTECTION	0x00000010  // armor, shields, invulnerability, and godmode have no effect
//JK2 flags
#define DAMAGE_EXTRA_KNOCKBACK		0x00000040	// add extra knockback to this damage
#define DAMAGE_DEATH_KNOCKBACK		0x00000080	// only does knockback on death of target
#define DAMAGE_IGNORE_TEAM			0x00000100	// damage is always done, regardless of teams
#define DAMAGE_NO_DAMAGE			0x00000200	// do no actual damage but react as if damage was taken
#define DAMAGE_HALF_ABSORB			0x00000400	// half shields, half health
#define DAMAGE_HALF_ARMOR_REDUCTION	0x00000800	// This damage doesn't whittle down armor as efficiently.

#define DAMAGE_IN_RACEMODE			0x00001000	// Damages even in racemode
#define FAKE_DAMAGE_IN_RACEMODE		0x00002000	// "Damages" in racemode. Applies effects/knockback but no real harm.
#define DAMAGE_LIGHTNING			0x00004000	// marks damage as force lightning for teaminfo message timing :/


// 
// g_messages.c
// 
void G_Cmd_UserMessages(gentity_t* ent);
void G_UserMessagesPrune();
void G_CheckForUnreadUserMessages(gentity_t* ent);

//
// g_missile.c
//
void G_ReflectMissile( gentity_t *ent, gentity_t *missile, vec3_t forward );

void G_RunMissile( gentity_t *ent );

gentity_t *CreateMissile( vec3_t org, vec3_t dir, float vel, int life, 
							gentity_t *owner, qboolean altFire);
void G_BounceProjectile( vec3_t start, vec3_t impact, vec3_t dir, vec3_t endout );
void G_ExplodeMissile( gentity_t *ent );

void WP_FireBlasterMissile( gentity_t *ent, vec3_t start, vec3_t dir, qboolean altFire );


//
// g_mover.c
//
#define SPF_BUTTON_USABLE		1
#define SPF_BUTTON_FPUSHABLE	2

void G_RunMover( gentity_t *ent );
void Touch_DoorTrigger( gentity_t *ent, gentity_t *other, trace_t *trace );

void G_ClearEntityActivator(gentity_t* ent);
void G_ClearActivatedEntities(gentity_t* activator); // dont do this, prolly unsafe
void G_SetActivator(gentity_t* ent, gentity_t* activator);
int G_ResetActivatorTimeDelta(gentity_t* ent, gentity_t* activator);

//
// g_trigger.c
//
void trigger_teleporter_touch (gentity_t *self, gentity_t *other, trace_t *trace );


//
// g_misc.c
//
void TeleportPlayer( gentity_t *player, vec3_t origin, vec3_t angles );
void ATST_ManageDamageBoxes(gentity_t *ent);
int G_PlayerBecomeATST(gentity_t *ent);
void G_CreateExampleAnimEnt(gentity_t *ent);


//
// g_weapon.c
//
void WP_FireTurretMissile( gentity_t *ent, vec3_t start, vec3_t dir, qboolean altFire, int damage, int velocity, int mod, gentity_t *ignore );
void WP_FireGenericBlasterMissile( gentity_t *ent, vec3_t start, vec3_t dir, qboolean altFire, int damage, int velocity, int mod );
qboolean LogAccuracyHit( gentity_t *target, gentity_t *attacker );
void CalcMuzzlePoint ( gentity_t *ent, vec3_t forward, vec3_t right, vec3_t up, vec3_t muzzlePoint );
void SnapVectorTowards( vec3_t v, vec3_t to );
qboolean CheckGauntletAttack( gentity_t *ent );


//
// g_client.c
//
team_t TeamCount( int ignoreClientNum, team_t team );
int TeamLeader( team_t team );
team_t PickTeam( int ignoreClientNum );
void SetClientViewAngle( gentity_t *ent, vec3_t angle );
gentity_t *SelectSpawnPoint ( gentity_t* spawningEnt, vec3_t avoidPoint, vec3_t origin, vec3_t angles );
void CopyToBodyQue( gentity_t *ent );
void respawn (gentity_t *ent);
void BeginIntermission (void);
void InitBodyQue (void);
void InitPlayerStats(void);
void ClientSpawn( gentity_t *ent );
void G_Kill(gentity_t* ent);
void player_die (gentity_t *self, gentity_t *inflictor, gentity_t *attacker, int damage, int mod);
void AddScore( gentity_t *ent, vec3_t origin, int score );
void CalculateRanks( void );
qboolean SpotWouldTelefrag( vec3_t origin, gentity_t* spawningEnt );
qboolean WiggleSpotTelefrag(vec3_t origin, gentity_t* spawningEnt);
gentity_t* SelectNearestDeathmatchSpawnPoint(vec3_t from);
gentity_t* SelectRandomFurthestDuelQueueSpawnPoint(gentity_t* spawningEnt, vec3_t* existingDuelers, int existingDuelersCount, vec3_t origin, vec3_t angles); // picks an initial spawn
gentity_t* SelectRandomFurthestDuelQueueSpawnPointV2(gentity_t* spawningEnt, gentity_t* spawningEnt2, vec3_t* existingDuelers, int existingDuelersCount, vec3_t origin, vec3_t origin2);
qboolean G_CheckForNearbyDuelSpawn(gentity_t* ent, vec3_t opponentOrigin, vec3_t spawn_origin, vec3_t spawn_angles); // picks nearby place for the opponent
void G_AnalyzeDuelQueueSpawns(); // called at level load
void G_NameToNetname(char* userinfo, char* netname, int netnameBufferSize, int clientNum);

void G_CenterPrint( int targetNum, int autoLineWraps, const char *message, qboolean printInDefrag, qboolean alsoFollowers, qboolean alwaysPrint, const char* extra);
void G_CenterPrintOrPrint(int targetNum, int autoLineWraps, const char* message, qboolean printInDefrag, qboolean alsoFollowers, qboolean alwaysPrint, const char* extra, qboolean onlyPrint, qboolean noop);
void G_SendServerCommand(int targetnum, const char* cmd, qboolean alsoFollowers);

extern gentity_t *gJMSaberEnt;

//
// g_svcmds.c
//
const char* G_ByRconUser(const char* normal);
void G_PrintRconUser(const char* start, qboolean onlyIfRcon);
qboolean	ConsoleCommand( void );
void G_ProcessIPBans(void);
qboolean G_FilterPacket (char *from);
const char* G_MsToStringVVV(const int ms);
qboolean G_IsBot(int client);
void FPS_ResetStats(void);

//
// g_weapon.c
//
void FireWeapon( gentity_t *ent, qboolean altFire );
void BlowDetpacks(gentity_t *ent);

//
// p_hud.c
//
void MoveClientToIntermission (gentity_t *client);
void G_SetStats (gentity_t *ent);
void DeathmatchScoreboardMessage (gentity_t *client);
void TFFAEndGameStatsMessage(int recipient, qboolean final);

//
// g_cmds.c
//

//
// g_pweapon.c
//


//
// g_main.c
//
extern vmCvar_t g_ff_objectives;
extern qboolean gDoSlowMoDuel;
extern int gSlowMoDuelTime;
extern gclient_t g_clients[MAX_CLIENTS];

extern mvsharedEntity_t  mv_entities[MAX_GENTITIES];
extern mvclientSession_t mv_clientSessions[MAX_CLIENTS];

void FindIntermissionPoint( void );
void SetLeader(team_t team, int client);
void CheckTeamLeader( team_t team );
void G_RunThink (gentity_t *ent);
void QDECL G_LogPrintf(PRINTF_FORMAT_STRING const char *fmt, ... ) __attribute__ ((format (printf, 1, 2)));
void SendScoreboardMessageToAllClients( void );
void QDECL G_Printf(PRINTF_FORMAT_STRING const char *fmt, ... ) __attribute__ ((format (printf, 1, 2)));
Q_NORETURN void QDECL G_Error(PRINTF_FORMAT_STRING const char *fmt, ... ) __attribute__ ((format (printf, 1, 2)));
const char *G_GetStripEdString(char *refSection, char *refName);

void MV_UpdateMvsdkConfigstring( char *key, char *value );
void MV_UpdateSvFlags( void );

qboolean G_RateLimit(leakyBucket_t* bucket, int burst, int period, int now, const char* purpose);

void G_StringAppendSubstring( char *dst, size_t dstSize, const char *src, size_t srcLen );

// On linux rand() behaves different than on Winodws or in a qvm, ...
void mysrand( unsigned seed );
int myrand( void );

void MV_BBoxToTime2( gentity_t *ent );
void MV_ModelindexToTime2( gentity_t *ent );

//
// g_client.c
//
char *ClientConnect( int clientNum, qboolean firstTime, qboolean isBot );
void G_InitGitHistoryHashTable();
void ClientUserinfoChanged( int clientNum );
qboolean ClientPhysicsFpsChanged( int clientNum );
void ClientDisconnect( int clientNum );
void ClientBegin( int clientNum, qboolean allowTeamReset );
void ClientCommand( int clientNum );

//
// g_crossserver.c
//
qboolean G_CrossServerCommand();
void G_SendCrossServerCommand(const char* cmd);

//
// g_active.c
//
void G_CheckClientTimeouts	( gentity_t *ent );
void ClientThink			( int clientNum );
void ClientEndFrame			( gentity_t *ent, qboolean forceFull);
void ClientEndFrameInClientThink(gentity_t* ent);
void SpectatorClientEndFrame(gentity_t* ent);
void G_RunClient			( gentity_t *ent );
qboolean G_GetUserCmd			(int clientNum, usercmd_t* ucmd, getUserCmdType_t advance); 
void G_ResetUserCmdStore(int clientNum);
void G_SetSpecAllEntsBroadcasts(int broadcastClients[2]);
void ClientInactivitySpecTimerReset(gentity_t* ent, int delay);
void CheckBackStab(int clientNum);
void G_UpdateClientBroadcasts ( gentity_t *self );

//
// g_anticheat.c
//
void G_UpdateClientBroadcastsAntiWallhack(gentity_t* self);
void G_ClearAllAntiWallhackSendStates();
void G_InitIPSanctions(void);

//
// g_debug.c
//
void G_DebugHandleState();
void G_SetDebugVar(debugField_t* field, int value, float floatValue);
float G_COOL_API_Benchmark(const int flags, const int param1, const int param2, const int param3, float* multiResultArr, const int multiResultArrSize);
void G_WriteDump(const char* name, void* data, int length);


// 
// g_defrag.c
// 
void DF_PreDeltaAngleChange(gclient_t* client);
void DF_PostDeltaAngleChange(gclient_t* client, qboolean setResettable);
qboolean DF_ClientInSegmentedRunMode(gclient_t* client);
void DF_SetPlayerSubContestValue(gentity_t* ent, subContests_t subcontest, float value, float extraParam1, float extraParam2, int extraParam3, int extraParam4);
qboolean DF_SetPlayerSubContestValueSafeguarded(gentity_t* ent, subContests_t subcontest, float value, float extraParam1, float extraParam2, int extraParam3, int extraParam4);
void DF_RequestSubContestLeaderboard(gentity_t* ent, subContests_t contest, int page);
qboolean DF_KeepClientZombie(gentity_t* ent);
void DF_UpdateRanksMainRequest(gentity_t* requesterOrNull, const char* courseNameOrNull, qboolean forceAll, int limitCount);
void G_SaveClipDemo(gentity_t* ent, const char* demoname, const char* clipPrint);
const char* G_GetSanitizedCourseName();
void G_FastDBSEffects(gentity_t* ent, gentity_t* target, float speed, qboolean isReturn);
void G_SendOrPrint(gentity_t* playerOrNull, const char* text);
void G_BufferedSendOrPrint(gentity_t* playerOrNull, qboolean broadcast, qboolean normalPrint, const char* text, qboolean includeSpectators);
void G_BufferedSendOrPrintFlush(gentity_t* playerOrNull, qboolean broadcast, qboolean includeSpectators);
void G_BufferedSendOrPrintFlushIfNeeded(gentity_t* playerOrNull, qboolean broadcast, qboolean includeSpectators);
void G_CheckEnqueuedClips(qboolean force); 
void UpdateClientRaceVars(gclient_t* client);
gentity_t* GetClientNumArg();
qboolean ShouldNotCollide(gentity_t* entity, gentity_t* other);


//
// g_team.c
//
qboolean OnSameTeam( gentity_t *ent1, gentity_t *ent2 );
void Team_CheckDroppedItem( gentity_t *dropped ); 
int BinaryTeam(gentity_t* ent);
qboolean IsCapper(gentity_t* ent);
void ClientSetStatHealth(gclient_t* client, int value);
void ClientSetStatArmor(gclient_t* client, int value);

//
// g_mem.c
//
void *G_Alloc( int size );
void G_InitMemory( void );
void Svcmd_GameMem_f( void );

//
// g_session.c
//
void G_ReadSessionData( gclient_t *client );
void G_InitSessionData( gclient_t *client, char *userinfo, qboolean isBot );

void MV_ReadSessionData( int clientNum );

void G_InitWorldSession( void );
void G_WriteSessionData( void );

//
// g_arenas.c
//
void UpdateTournamentInfo( void );
//void SpawnModelsOnVictoryPads( void );
//void Svcmd_AbortPodium_f( void );

//
// g_bot.c
//
void G_InitBots( qboolean restart );
char *G_GetBotInfoByNumber( int num );
infoHashed_t *G_GetBotInfoByName( const char *name );
infoHashed_t *G_GetArenaInfoByMap(const char* map);
qboolean G_IsMapBlacklisted(const char* map);
void G_CheckBotSpawn( void );
void G_RemoveQueuedBotBegin( int clientNum );
qboolean G_BotConnect( int clientNum, qboolean restart );
void Svcmd_AddBot_f( void );
void Svcmd_BotList_f( void );
void BotInterbreedEndMatch( void );
qboolean G_DoesMapSupportGametype(const char *mapname, int gametype);
qboolean G_DoesMapHaveArena(const char* mapname);
const char *G_RefreshNextMap(int gametype, qboolean forced);
void G_MapMetaSetLastPlayed(const char* map);

// w_force.c / w_saber.c
void G_FlushSaberStance(gentity_t* self);
gentity_t *G_PreDefSound(vec3_t org, int pdSound);
qboolean HasSetSaberOnly(void);
void SaberUpdateSelf(gentity_t *ent);
void SaberGotHit( gentity_t *self, gentity_t *other, trace_t *trace );
void thrownSaberTouch (gentity_t *saberent, gentity_t *other, trace_t *trace);
void MakeDeadSaber(gentity_t *ent);
void WP_ForcePowerStop( gentity_t *self, forcePowers_t forcePower );
void WP_SaberPositionUpdate( gentity_t *self, usercmd_t *ucmd);
int WP_SaberCanBlock(gentity_t *self, vec3_t point, int dflags, int mod, qboolean projectile, int attackStr);
void WP_SaberInitBladeData( gentity_t *ent );
void WP_InitForcePowers( gentity_t *ent );
void WP_SpawnInitForcePowers( gentity_t *ent );
void WP_ForcePowersUpdate( gentity_t *self, usercmd_t *ucmd ); // robust = based on commandtime instead of level.time to make it reproducible
int ForcePowerUsableOn(gentity_t *attacker, gentity_t *other, forcePowers_t forcePower);
void ForceHeal( gentity_t *self );
void ForceSpeed( gentity_t *self, int forceDuration );
void ForceRage( gentity_t *self );
void ForceGrip( gentity_t *self );
void ForceProtect( gentity_t *self );
void ForceAbsorb( gentity_t *self );
void ForceTeamHeal( gentity_t *self );
void ForceTeamForceReplenish( gentity_t *self );
void ForceSeeing( gentity_t *self );
void ForceThrow( gentity_t *self, qboolean pull );
void ForceTelepathy(gentity_t *self);
qboolean Jedi_DodgeEvasion( gentity_t *self, gentity_t *shooter, trace_t *tr, int hitLoc );

// g_log.c
void QDECL G_LogWeaponPickup(int client, int weaponid);
void QDECL G_LogWeaponFire(int client, int weaponid);
void QDECL G_LogWeaponDamage(int client, int mod, int amount);
void QDECL G_LogWeaponKill(int client, int mod);
void QDECL G_LogWeaponDeath(int client, int weaponid);
void QDECL G_LogWeaponFrag(int attacker, int deadguy);
void QDECL G_LogWeaponPowerup(int client, int powerupid);
void QDECL G_LogWeaponItem(int client, int itemid);
void QDECL G_LogWeaponInit(void);
void QDECL G_LogWeaponOutput(void);
void QDECL G_LogExit( const char *string );
void QDECL G_ClearClientLog(int client);

// g_saga.c
void InitSagaMode(void);

// ai_main.c
#define MAX_FILEPATH			144

int		OrgVisible		( vec3_t org1, vec3_t org2, int ignore);
void	BotOrder		( gentity_t *ent, int clientnum, int ordernum);
int		InFieldOfVision	( vec3_t viewangles, float fov, vec3_t angles);

// ai_util.c
void B_InitAlloc(void);
void B_CleanupAlloc(void);

// ai_wpnav.c
void G_TestLine(vec3_t start, vec3_t end, int color, int time);

//bot settings
typedef struct bot_settings_s
{
	char personalityfile[MAX_FILEPATH];
	float skill;
	char team[MAX_FILEPATH];
} bot_settings_t;

int BotAISetup( int restart );
int BotAIShutdown( int restart );
int BotAILoadMap( int restart );
int BotAISetupClient(int client, struct bot_settings_s *settings, qboolean restart);
int BotAIShutdownClient( int client, qboolean restart );
int BotAIStartFrame( int time );

#include "g_team.h" // teamplay specific stuff

#define ENTITY_HASH_SIZE		1024

extern	level_locals_t	level;
extern	gentity_t		g_entities[MAX_ENTITIESTOTAL];
extern	gentity_t*		g_entitiesHashTable[ENTITY_HASH_SIZE]; 
extern	int				g_entitiesHashTableCount;
extern  gentity_t*		g_logicalents;

#define	FOFS(x) ((size_t)&(((gentity_t *)0)->x))

extern	vmCvar_t	g_dfv;

extern	vmCvar_t	g_gametype;
extern	vmCvar_t	g_dedicated;
extern	vmCvar_t	g_cheats;
extern	vmCvar_t	g_maxclients;			// allow this many total, including spectators
extern	vmCvar_t	g_maxGameClients;		// allow this many active
extern	vmCvar_t	g_restarted;

extern	vmCvar_t	g_trueJedi;

extern	vmCvar_t	g_autoMapCycle;
extern	vmCvar_t	g_dmflags;
extern	vmCvar_t	g_maxForceRank;
extern	vmCvar_t	g_forceBasedTeams;
extern	vmCvar_t	g_forceBadSpec;
extern	vmCvar_t	g_connectSpecAlways;
extern	vmCvar_t	g_privateDuel;
extern	vmCvar_t	g_saberLocking;
extern	vmCvar_t	g_saberLockFactor;
extern	vmCvar_t	g_saberTraceSaberFirst;
extern	vmCvar_t	g_saberFixOffensiveParries;
extern	vmCvar_t	g_saberUnblockableSpecials;

extern	vmCvar_t	g_modes;
extern	vmCvar_t	g_modesDefault;
extern	vmCvar_t	g_modesDefaultMajority;
extern	vmCvar_t	g_modesIsolate;
extern	vmCvar_t	g_modeTeamIronman;

extern	vmCvar_t	g_lastSessionId;

extern	vmCvar_t	g_defrag;
extern	vmCvar_t	g_defragLastRunId;
extern	vmCvar_t	g_defragLastDemoId;
extern	vmCvar_t	g_defragAutoDemo;
extern	vmCvar_t	g_defragKillSafetyMinSecs;
extern	vmCvar_t	g_defragSimpleResetSpawn;
extern	vmCvar_t	g_triggersRobust;
extern	vmCvar_t	g_bubbleSpawn;
extern	vmCvar_t	g_reuseCTFSpawns;
extern	vmCvar_t	g_defragForceRegenFps;
extern	vmCvar_t	g_defragArenaAutoGen;
extern	vmCvar_t	g_specAllEnts;
extern	vmCvar_t	g_sv_specAllEnts;
extern	vmCvar_t	g_snapPlayerPosAngles;
extern	vmCvar_t	g_adjustSentryFireRate;
extern	vmCvar_t	g_sentryPredictMovement;

extern	vmCvar_t	g_arenaAutoGen;

#ifdef G2_COLLISION_ENABLED
extern	vmCvar_t	g_saberGhoul2Collision;
#endif
extern	vmCvar_t	g_saberAlwaysBoxTrace;
extern	vmCvar_t	g_saberBoxTraceSize;

extern	vmCvar_t	g_logClientInfo;

extern	vmCvar_t	g_slowmoDuelEnd;

extern	vmCvar_t	g_saberDamageScale;

extern	vmCvar_t	g_useWhileThrowing;

extern	vmCvar_t	g_alwaysAllowTeamChat;
extern	vmCvar_t	g_forceRegenTime;
extern	vmCvar_t	g_spawnInvulnerability;
extern	vmCvar_t	g_forcePowerDisable;
extern	vmCvar_t	g_weaponDisable;

extern	vmCvar_t	g_allowDuelSuicide;
extern	vmCvar_t	g_fraglimitVoteCorrection;

extern	vmCvar_t	g_duelWeaponDisable;
extern	vmCvar_t	g_duelTimeout;
extern	vmCvar_t	g_duelQueueTimeout;
extern	vmCvar_t	g_duelQueueTimeoutMulti;
extern	vmCvar_t	g_duelQueueAutoRespawn;
extern	vmCvar_t	g_duelSeverDistance;
extern	vmCvar_t	g_fraglimit;
extern	vmCvar_t	g_duel_fraglimit;
extern	vmCvar_t	g_timelimit;
extern	vmCvar_t	g_capturelimit;
extern	vmCvar_t	g_saberInterpolate;
extern	vmCvar_t	g_friendlyFire;
extern	vmCvar_t	g_friendlyForce;
extern	vmCvar_t	g_friendlySaber;
extern	vmCvar_t	g_password;
extern	vmCvar_t	g_needpass;
extern	vmCvar_t	g_gravity;
extern	vmCvar_t	g_speed;
extern	vmCvar_t	g_knockback;
extern	vmCvar_t	g_quadfactor;
extern	vmCvar_t	g_forcerespawn;
extern	vmCvar_t	g_startWeaponAlwaysSaber;
extern	vmCvar_t	g_afkCmdMinSecs;
extern	vmCvar_t	g_inactivity;
extern	vmCvar_t	g_inactivityToSpec;
extern	vmCvar_t	g_inactivityToSpecRacers;
extern	vmCvar_t	g_developer;
extern	vmCvar_t	g_debugCommandsEnable;
extern	vmCvar_t	g_debugMove;
extern	vmCvar_t	g_debugAlloc;
extern	vmCvar_t	g_debugFancy;
extern	vmCvar_t	g_debugDamage;
extern	vmCvar_t	g_weaponRespawn;
extern	vmCvar_t	g_weaponTeamRespawn;
extern	vmCvar_t	g_adaptRespawn;

extern	vmCvar_t	g_mapDefaultMsec;
extern	vmCvar_t	g_mapDefaultJump;
extern	vmCvar_t	g_mapDefaultRunFlags;
extern	vmCvar_t	g_q2trace;
extern	vmCvar_t	g_q2Skims;
extern	vmCvar_t	g_playerBump;

extern	vmCvar_t	g_strafebotSlopeHandling;

extern	vmCvar_t	g_autoScoresInterval;
extern	vmCvar_t	g_printTFFAStats;

extern	vmCvar_t	g_printJoins;

extern	vmCvar_t	g_scorePenaltySuicide;
extern	vmCvar_t	g_scorePenaltySuicideDuel;
extern	vmCvar_t	g_scorePenaltyTeamKill;
extern	vmCvar_t	g_tffaAnyDeathIsEnemyScore;
extern	vmCvar_t	g_stackFirstSpawn;

extern	vmCvar_t	g_intermissionReadyDuration;
extern	vmCvar_t	g_intermissionReadyCheck;

extern	vmCvar_t	g_antiWallhack;
extern	vmCvar_t	g_antiWallhackFast;
extern	vmCvar_t	g_antiWallhackFastPVS;
extern	vmCvar_t	g_antiWallhackEnforceVis;
extern	vmCvar_t	g_antiWallhackBoxSize;
extern	vmCvar_t	g_antiWallhackRecalcOffset;
extern	vmCvar_t	g_antiWallhackVisibleRecalcDelay;
extern	vmCvar_t	g_antiWallhackViewerBoxSize;
extern	vmCvar_t	g_antiWallhackDebugBox;
extern	vmCvar_t	g_antiWallhackDebugWinLine;

extern	vmCvar_t	g_synchronousClients;
extern	vmCvar_t	g_motd;
extern	vmCvar_t	g_warmup;
extern	vmCvar_t	g_doWarmup;
extern	vmCvar_t	g_blood;
extern	vmCvar_t	g_allowVote;
extern	vmCvar_t	g_allowVoteShuffle;
extern	vmCvar_t	g_slowVote;
extern	vmCvar_t	g_slowVoteAFKThreshold;
extern	vmCvar_t	g_teamAutoJoin;
extern	vmCvar_t	g_teamForceBalance;
extern	vmCvar_t	g_banIPs;
extern	vmCvar_t	g_filterBan;
extern	vmCvar_t	g_debugForward;
extern	vmCvar_t	g_debugRight;
extern	vmCvar_t	g_debugUp;
extern	vmCvar_t	g_redteam;
extern	vmCvar_t	g_blueteam;
extern	vmCvar_t	g_smoothClients;
extern	vmCvar_t	g_pmove_fixed;
extern	vmCvar_t	g_pmove_msec;
extern	vmCvar_t	g_pmove_float;
extern	vmCvar_t	g_ttFlags;
extern	vmCvar_t	g_fixHighFPSAbuse;
extern	vmCvar_t	g_entHUDFields;
extern	vmCvar_t	g_rankings;
extern	vmCvar_t	g_enableDust;
extern	vmCvar_t	g_enableBreath;
extern	vmCvar_t	g_singlePlayer;
extern	vmCvar_t	g_dismember;
extern	vmCvar_t	g_forceDodge;
extern	vmCvar_t	g_timeouttospec;
extern	vmCvar_t	g_timescale;
extern	vmCvar_t	g_sv_fps;
extern	vmCvar_t	g_sv_gameFps;
extern	vmCvar_t	g_sv_gameFpsAllowIrregular;
extern	vmCvar_t	g_sv_rconUser;
extern	vmCvar_t	g_cm_checksumBsp;
extern	vmCvar_t	g_cm_checksumPak;
extern	vmCvar_t	g_cm_miniMapASCII;

extern	vmCvar_t	g_fpsToggleDelay;

extern	vmCvar_t	g_allowNameDupes;

extern	vmCvar_t	g_saberDmgVelocityScale;
extern	vmCvar_t	g_saberDmgDelay_Idle;
extern	vmCvar_t	g_saberDmgDelay_Wound;

extern	vmCvar_t	g_saberDebugPrint;
extern	vmCvar_t	g_saberDebugBox;

extern	vmCvar_t	g_austrian;

extern	vmCvar_t	g_pushItems; // thanks to: TriForce's JediKnightPlus jk_itemForcePhysics and the original DS-Online g_dsPushItems (https://github.com/TriForceX/JediKnightPlus)

extern	vmCvar_t	g_debugMelee;

extern	vmCvar_t	g_mv_fixgalaking;
extern	vmCvar_t	g_mv_fixbrokenmodels;
extern	vmCvar_t	g_mv_blockchargejump;
extern	vmCvar_t	g_mv_blockspeedhack;
extern	vmCvar_t	g_mv_fixturretcrash;
extern	vmCvar_t	g_connectionlimit;
extern	vmCvar_t	g_connectinglimit;
extern	vmCvar_t	g_mv_forcePowerDisableMode;

extern	vmCvar_t	g_submodelWorkaround;
extern	vmCvar_t	g_botTeamAutoBalance;

extern	vmCvar_t	g_userCmdBuffer;
extern	vmCvar_t	g_userCmdBufferSmoothen;
extern	vmCvar_t	g_blockIdenticalUserSnaps;
extern	vmCvar_t	g_blockIdenticalUserSnapsMinFps;

extern	vmCvar_t	g_randomTipInterval;

extern	vmCvar_t	g_unlockRandom;
extern	vmCvar_t	g_mineSwitchFix;
extern	vmCvar_t	g_mineCollisionFix;
extern	vmCvar_t	g_fastWeaponSwitches;
extern	vmCvar_t	g_kickoffFix;

extern	vmCvar_t	g_crossServerChat;
extern	vmCvar_t	g_crossServerDefragTimes;

extern	vmCvar_t	g_teamOverlaySpecAll;
extern	vmCvar_t	g_teamOverlayDynamic;
extern	vmCvar_t	g_teamOverlayDynamicIgnoreDecay;


extern	vmCvar_t	g_dbsShake;
extern	vmCvar_t	g_dbsShakeIntensity;

// vvv-serverSide features port
extern	vmCvar_t	g_pauseGame;
extern	vmCvar_t	g_minefix;
extern	vmCvar_t	g_pauseTimerFreeze;
extern	vmCvar_t	g_allowChatPause;
extern	vmCvar_t	g_analyzebs;
extern	vmCvar_t	g_logbs;
extern	vmCvar_t	g_logbsBig;
extern	vmCvar_t	g_voteAsSpec;
extern	vmCvar_t	g_debugFps;
extern	vmCvar_t	g_fairFlag;
extern	vmCvar_t	g_moverfix;
extern	vmCvar_t	g_ctfPersStats;


void	trap_Printf( const char *fmt );
Q_NORETURN void	trap_Error( const char *fmt );
int		trap_Milliseconds( void );
int		trap_Argc( void );
void	trap_Argv( int n, char *buffer, int bufferLength );
void	trap_Args( char *buffer, int bufferLength );
int		trap_FS_FOpenFile( const char *qpath, fileHandle_t *f, fsMode_t mode );
void	trap_FS_Read( void *buffer, int len, fileHandle_t f );
void	trap_FS_Write( const void *buffer, int len, fileHandle_t f );
void	trap_FS_FCloseFile( fileHandle_t f );
int		trap_FS_GetFileList( const char *path, const char *extension, char *listbuf, int bufsize );
void	trap_SendConsoleCommand( int exec_when, const char *text );
void	trap_Cvar_Register( vmCvar_t *cvar, const char *var_name, const char *value, int flags );
void	trap_Cvar_Update( vmCvar_t *cvar );
void	trap_Cvar_Set( const char *var_name, const char *value );
int		trap_Cvar_VariableIntegerValue( const char *var_name );
float	trap_Cvar_VariableValue( const char *var_name );
void	trap_Cvar_VariableStringBuffer( const char *var_name, char *buffer, int bufsize );
void	trap_LocateGameData( gentity_t *gEnts, int numGEntities, int sizeofGEntity_t, playerState_t *gameClients, int sizeofGameClient );
void	trap_DropClient( int clientNum, const char *reason );
void	trap_SendServerCommand( int clientNum, const char *text );
void	trap_SetConfigstring( int num, const char *string );
void	trap_GetConfigstring( int num, char *buffer, int bufferSize );
void	trap_GetUserinfo( int num, char *buffer, int bufferSize );
void	trap_SetUserinfo( int num, const char *buffer );
void	trap_GetServerinfo( char *buffer, int bufferSize );
void	trap_SetBrushModel( gentity_t *ent, const char *name );
void	trap_Trace( trace_t *results, const vec3_t start, const vec3_t mins, const vec3_t maxs, const vec3_t end, int passEntityNum, int contentmask );
void	JP_Trace(trace_t* results, const vec3_t start, const vec3_t mins, const vec3_t maxs, const vec3_t end, int passEntityNum, int contentmask);
void	JP_TracePrecise(trace_t* results, const vec3_t start, const vec3_t mins, const vec3_t maxs, const vec3_t end, int passEntityNum, int contentmask);
void	JP_TraceCustomEpsilonQ2(trace_t* results, const vec3_t start, const vec3_t mins, const vec3_t maxs, const vec3_t end, int passEntityNum, int contentmask);
void	JP_TraceCustomEpsilonQ2Lite(trace_t* results, const vec3_t start, const vec3_t mins, const vec3_t maxs, const vec3_t end, int passEntityNum, int contentmask);
void	JP_TraceBenchmarked(trace_t* results, const vec3_t start, const vec3_t mins, const vec3_t maxs, const vec3_t end, int passEntityNum, int contentmask, int customizationFlags);
void	JP_TraceCustomized(trace_t* results, const vec3_t start, const vec3_t mins, const vec3_t maxs, const vec3_t end, int passEntityNum, int contentmask, int customizationFlags);
int		trap_PointContents( const vec3_t point, int passEntityNum );
int		trap_InPVS( const vec3_t p1, const vec3_t p2 );
int		trap_InPVSIgnorePortals( const vec3_t p1, const vec3_t p2 );
void	trap_AdjustAreaPortalState( gentity_t *ent, qboolean open );
qboolean trap_AreasConnected( int area1, int area2 );
void	trap_LinkEntity( gentity_t *ent );
void	trap_UnlinkEntity( gentity_t *ent );
int		trap_EntitiesInBox( const vec3_t mins, const vec3_t maxs, int *entityList, int maxcount );
qboolean trap_EntityContact( const vec3_t mins, const vec3_t maxs, const gentity_t *ent );
int		trap_BotAllocateClient( void );
void	trap_BotFreeClient( int clientNum );
void	trap_GetUsercmd( int clientNum, usercmd_t *cmd );
qboolean	trap_GetEntityToken( char *buffer, int bufferSize );

#ifdef BOT_ZMALLOC
void	*trap_BotGetMemoryGame(int size);
void	trap_BotFreeMemoryGame(void *ptr);
#endif

int		trap_DebugPolygonCreate(int color, int numPoints, vec3_t *points);
void	trap_DebugPolygonDelete(int id);

int		trap_BotLibSetup( void );
int		trap_BotLibShutdown( void );
int		trap_BotLibVarSet(char *var_name, char *value);
int		trap_BotLibVarGet(char *var_name, char *value, int size);
int		trap_BotLibDefine(char *string);
int		trap_BotLibStartFrame(float time);
int		trap_BotLibLoadMap(const char *mapname);
int		trap_BotLibUpdateEntity(int ent, void /* struct bot_updateentity_s */ *bue);
int		trap_BotLibTest(int parm0, char *parm1, vec3_t parm2, vec3_t parm3);

int		trap_BotGetSnapshotEntity( int clientNum, int sequence );
int		trap_BotGetServerCommand(int clientNum, char *message, int size);
void	trap_BotUserCommand(int client, usercmd_t *ucmd);

int		trap_AAS_BBoxAreas(vec3_t absmins, vec3_t absmaxs, int *areas, int maxareas);
int		trap_AAS_AreaInfo( int areanum, void /* struct aas_areainfo_s */ *info );
void	trap_AAS_EntityInfo(int entnum, void /* struct aas_entityinfo_s */ *info);

int		trap_AAS_Initialized(void);
void	trap_AAS_PresenceTypeBoundingBox(int presencetype, vec3_t mins, vec3_t maxs);
float	trap_AAS_Time(void);

int		trap_AAS_PointAreaNum(vec3_t point);
int		trap_AAS_PointReachabilityAreaIndex(vec3_t point);
int		trap_AAS_TraceAreas(vec3_t start, vec3_t end, int *areas, vec3_t *points, int maxareas);

int		trap_AAS_PointContents(vec3_t point);
int		trap_AAS_NextBSPEntity(int ent);
int		trap_AAS_ValueForBSPEpairKey(int ent, char *key, char *value, int size);
int		trap_AAS_VectorForBSPEpairKey(int ent, char *key, vec3_t v);
int		trap_AAS_FloatForBSPEpairKey(int ent, char *key, float *value);
int		trap_AAS_IntForBSPEpairKey(int ent, char *key, int *value);

int		trap_AAS_AreaReachability(int areanum);

int		trap_AAS_AreaTravelTimeToGoalArea(int areanum, vec3_t origin, int goalareanum, int travelflags);
int		trap_AAS_EnableRoutingArea( int areanum, int enable );
int		trap_AAS_PredictRoute(void /*struct aas_predictroute_s*/ *route, int areanum, vec3_t origin,
							int goalareanum, int travelflags, int maxareas, int maxtime,
							int stopevent, int stopcontents, int stoptfl, int stopareanum);

int		trap_AAS_AlternativeRouteGoals(vec3_t start, int startareanum, vec3_t goal, int goalareanum, int travelflags,
										void /*struct aas_altroutegoal_s*/ *altroutegoals, int maxaltroutegoals,
										int type);
int		trap_AAS_Swimming(vec3_t origin);
int		trap_AAS_PredictClientMovement(void /* aas_clientmove_s */ *move, int entnum, vec3_t origin, int presencetype, int onground, vec3_t velocity, vec3_t cmdmove, int cmdframes, int maxframes, float frametime, int stopevent, int stopareanum, int visualize);


void	trap_EA_Say(int client, char *str);
void	trap_EA_SayTeam(int client, char *str);
void	trap_EA_Command(int client, char *command);

void	trap_EA_Action(int client, int action);
void	trap_EA_Gesture(int client);
void	trap_EA_Talk(int client);
void	trap_EA_Attack(int client);
void	trap_EA_Use(int client);
void	trap_EA_Respawn(int client);
void	trap_EA_Crouch(int client);
void	trap_EA_MoveUp(int client);
void	trap_EA_MoveDown(int client);
void	trap_EA_MoveForward(int client);
void	trap_EA_MoveBack(int client);
void	trap_EA_MoveLeft(int client);
void	trap_EA_MoveRight(int client);
void	trap_EA_SelectWeapon(int client, int weapon);
void	trap_EA_Jump(int client);
void	trap_EA_DelayedJump(int client);
void	trap_EA_Move(int client, vec3_t dir, float speed);
void	trap_EA_View(int client, vec3_t viewangles);
void	trap_EA_Alt_Attack(int client);
void	trap_EA_ForcePower(int client);

void	trap_EA_EndRegular(int client, float thinktime);
void	trap_EA_GetInput(int client, float thinktime, void /* struct bot_input_s */ *input);
void	trap_EA_ResetInput(int client);


int		trap_BotLoadCharacter(char *charfile, float skill);
void	trap_BotFreeCharacter(int character);
float	trap_Characteristic_Float(int character, int index);
float	trap_Characteristic_BFloat(int character, int index, float min, float max);
int		trap_Characteristic_Integer(int character, int index);
int		trap_Characteristic_BInteger(int character, int index, int min, int max);
void	trap_Characteristic_String(int character, int index, char *buf, int size);

int		trap_BotAllocChatState(void);
void	trap_BotFreeChatState(int handle);
void	trap_BotQueueConsoleMessage(int chatstate, int type, char *message);
void	trap_BotRemoveConsoleMessage(int chatstate, int handle);
int		trap_BotNextConsoleMessage(int chatstate, void /* struct bot_consolemessage_s */ *cm);
int		trap_BotNumConsoleMessages(int chatstate);
void	trap_BotInitialChat(int chatstate, char *type, int mcontext, char *var0, char *var1, char *var2, char *var3, char *var4, char *var5, char *var6, char *var7 );
int		trap_BotNumInitialChats(int chatstate, char *type);
int		trap_BotReplyChat(int chatstate, char *message, int mcontext, int vcontext, char *var0, char *var1, char *var2, char *var3, char *var4, char *var5, char *var6, char *var7 );
int		trap_BotChatLength(int chatstate);
void	trap_BotEnterChat(int chatstate, int client, int sendto);
void	trap_BotGetChatMessage(int chatstate, char *buf, int size);
int		trap_StringContains(char *str1, char *str2, int casesensitive);
int		trap_BotFindMatch(char *str, void /* struct bot_match_s */ *match, unsigned long int context);
void	trap_BotMatchVariable(void /* struct bot_match_s */ *match, int variable, char *buf, int size);
void	trap_UnifyWhiteSpaces(char *string);
void	trap_BotReplaceSynonyms(char *string, unsigned long int context);
int		trap_BotLoadChatFile(int chatstate, char *chatfile, char *chatname);
void	trap_BotSetChatGender(int chatstate, int gender);
void	trap_BotSetChatName(int chatstate, char *name, int client);
void	trap_BotResetGoalState(int goalstate);
void	trap_BotRemoveFromAvoidGoals(int goalstate, int number);
void	trap_BotResetAvoidGoals(int goalstate);
void	trap_BotPushGoal(int goalstate, void /* struct bot_goal_s */ *goal);
void	trap_BotPopGoal(int goalstate);
void	trap_BotEmptyGoalStack(int goalstate);
void	trap_BotDumpAvoidGoals(int goalstate);
void	trap_BotDumpGoalStack(int goalstate);
void	trap_BotGoalName(int number, char *name, int size);
int		trap_BotGetTopGoal(int goalstate, void /* struct bot_goal_s */ *goal);
int		trap_BotGetSecondGoal(int goalstate, void /* struct bot_goal_s */ *goal);
int		trap_BotChooseLTGItem(int goalstate, vec3_t origin, int *inventory, int travelflags);
int		trap_BotChooseNBGItem(int goalstate, vec3_t origin, int *inventory, int travelflags, void /* struct bot_goal_s */ *ltg, float maxtime);
int		trap_BotTouchingGoal(vec3_t origin, void /* struct bot_goal_s */ *goal);
int		trap_BotItemGoalInVisButNotVisible(int viewer, vec3_t eye, vec3_t viewangles, void /* struct bot_goal_s */ *goal);
int		trap_BotGetNextCampSpotGoal(int num, void /* struct bot_goal_s */ *goal);
int		trap_BotGetMapLocationGoal(char *name, void /* struct bot_goal_s */ *goal);
int		trap_BotGetLevelItemGoal(int index, char *classname, void /* struct bot_goal_s */ *goal);
float	trap_BotAvoidGoalTime(int goalstate, int number);
void	trap_BotSetAvoidGoalTime(int goalstate, int number, float avoidtime);
void	trap_BotInitLevelItems(void);
void	trap_BotUpdateEntityItems(void);
int		trap_BotLoadItemWeights(int goalstate, char *filename);
void	trap_BotFreeItemWeights(int goalstate);
void	trap_BotInterbreedGoalFuzzyLogic(int parent1, int parent2, int child);
void	trap_BotSaveGoalFuzzyLogic(int goalstate, char *filename);
void	trap_BotMutateGoalFuzzyLogic(int goalstate, float range);
int		trap_BotAllocGoalState(int state);
void	trap_BotFreeGoalState(int handle);

void	trap_BotResetMoveState(int movestate);
void	trap_BotMoveToGoal(void /* struct bot_moveresult_s */ *result, int movestate, void /* struct bot_goal_s */ *goal, int travelflags);
int		trap_BotMoveInDirection(int movestate, vec3_t dir, float speed, int type);
void	trap_BotResetAvoidReach(int movestate);
void	trap_BotResetLastAvoidReach(int movestate);
int		trap_BotReachabilityArea(vec3_t origin, int testground);
int		trap_BotMovementViewTarget(int movestate, void /* struct bot_goal_s */ *goal, int travelflags, float lookahead, vec3_t target);
int		trap_BotPredictVisiblePosition(vec3_t origin, int areanum, void /* struct bot_goal_s */ *goal, int travelflags, vec3_t target);
int		trap_BotAllocMoveState(void);
void	trap_BotFreeMoveState(int handle);
void	trap_BotInitMoveState(int handle, void /* struct bot_initmove_s */ *initmove);
void	trap_BotAddAvoidSpot(int movestate, vec3_t origin, float radius, int type);

int		trap_BotChooseBestFightWeapon(int weaponstate, int *inventory);
void	trap_BotGetWeaponInfo(int weaponstate, int weapon, void /* struct weaponinfo_s */ *weaponinfo);
int		trap_BotLoadWeaponWeights(int weaponstate, char *filename);
int		trap_BotAllocWeaponState(void);
void	trap_BotFreeWeaponState(int weaponstate);
void	trap_BotResetWeaponState(int weaponstate);

int		trap_GeneticParentsAndChildSelection(int numranks, float *ranks, int *parent1, int *parent2, int *child);

void	trap_SnapVector( float *v );

int		trap_RealTime(qtime_t* qtime);

qboolean trap_SP_RegisterServer( const char *package );
qboolean trap_SP_Register(char *file );
int trap_SP_GetStringTextString(const char *text, char *buffer, int bufferLength);

qboolean	trap_ROFF_Clean( void );
void		trap_ROFF_UpdateEntities( void );
int			trap_ROFF_Cache( char *file );
qboolean	trap_ROFF_Play( int entID, int roffID, qboolean doTranslation );
qboolean	trap_ROFF_Purge_Ent( int entID );

#include "g_multiversion_syscalls.h"

#define SABER_BOX_SIZE /*16.0f*/(jk2gameplay == VERSION_1_02 ? 8.0f : 16.0f) //MVSDK: Moved from w_saber.c


extern int coolApi;
extern int coolApi_dbVersion;
extern int coolApi_jkaVersion;
extern int coolApi_userCmdVersion;
extern int coolApi_supportedVMFeatures;

extern int gRandomUnlockAdd;

extern int mvapi;

extern int pauseGameStartTime;

extern qboolean mvStructConversionDisabled;

// JK2MV API Functions
int MVAPI_Init( int apilevel );
void MVAPI_AfterInit( void );


// JK2MV Syscalls [Universal]
/* Level 1 */
qboolean trap_MVAPI_ControlFixes( int fixes );                                                                    // Level: 1
int trap_MVAPI_GetVersion( void );                                                                                // Level: 1

/* Level 3 */
int trap_FS_FLock( fileHandle_t h, flockCmd_t cmd, qboolean nb );                                                 // Level: 3
void trap_MVAPI_SetVersion( mvversion_t version );                                                                // Level: 3

/* Level 4 */
void trap_MVAPI_Print( int flags, const char *string );                                                           // Level: 4

// JK2MV Syscalls [Game]
/* Level 1 */
qboolean trap_MVAPI_SendConnectionlessPacket( const mvaddr_t *addr, const char *message );                        // Level: 1
qboolean trap_MVAPI_GetConnectionlessPacket( mvaddr_t *addr, char *buf, unsigned int bufsize );                   // Level: 1
qboolean trap_MVAPI_LocateGameData( mvsharedEntity_t *mvEnts, int numGEntities, int sizeofmvsharedEntity_t );     // Level: 1

/* Level 2 */
qboolean trap_MVAPI_DisableStructConversion( qboolean disable );                                                  // Level: 2

/* Level 4 */
qboolean trap_MVAPI_ResetServerTime( qboolean enable );                                                           // Level: 4
qboolean trap_MVAPI_EnablePlayerSnapshots( qboolean enable );                                                     // Level: 4
qboolean trap_MVAPI_EnableSubmodelBypass( qboolean enable );                                                      // Level: 4

#include "../api/mvapi.h"
#include "g_multiversion.h"


typedef struct helpTip_s {
	const char* helpPrint;
	const char* randomTipPrint;
	qboolean header;
	qboolean raceOnly;
	qboolean(*allowfunc)(gentity_t*); // whether to show tip. must allow ent to be NULL for randomtip check
} helpTip_t;

extern helpTip_t helpTips[];
extern const int helpTipCount;



