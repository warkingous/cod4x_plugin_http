#ifndef FUNCTIONS_H
#define FUNCTIONS_H

#include "structs.h"

#ifdef __cplusplus
extern "C" {
#endif

// Common
void Plugin_Printf(const char *fmt, ...);
void Plugin_PrintWarning(const char *fmt, ...);
void Plugin_PrintError(const char *fmt, ...);
void Plugin_DPrintf(const char *fmt, ...);
void Plugin_Cbuf_AddText(const char* text);

// Cvars
void* Plugin_Cvar_RegisterString(const char *var_name, const char *var_value, int flags, const char *var_description);
const char* Plugin_Cvar_GetString(const char *var);
void Plugin_Cvar_VariableStringBuffer(const char* cvarname, char* buff, size_t size);
int Plugin_Cvar_VariableIntegerValue(const char *var_name);
void Plugin_Cvar_Set(const char *var_name, const char* value);

// Client functions
void Plugin_DropClient(int clientnum, const char *reason);
void Plugin_ChatPrintf(int slot, const char *fmt, ...);
void Plugin_BoldPrintf(int slot, const char *fmt, ...);
char *Plugin_GetPlayerName(int slot);
unsigned long Plugin_GetPlayerID(int clientslot);
unsigned long Plugin_GetPlayerSteamID(int clientslot);

// System
int Plugin_Milliseconds();

// Script functions
typedef void (*Fun)(void);
void Plugin_ScrAddFunction(const char* name, Fun fun);
int Plugin_Scr_GetNumParam();
int Plugin_Scr_GetInt(int);
float Plugin_Scr_GetFloat(int);
const char* Plugin_Scr_GetString(int);
gentity_t* Plugin_Scr_GetEntity(int);
void Plugin_Scr_AddInt(int value);
void Plugin_Scr_AddFloat(float);
void Plugin_Scr_AddBool(qboolean);
void Plugin_Scr_AddString(const char *string);
void Plugin_Scr_AddUndefined();
unsigned short Plugin_Scr_AllocString(const char*);

// HTTP functions (from cod4x)
ftRequest_t* Plugin_HTTP_MakeHttpRequest(const char* url, const char* method, char* requestpayload, int payloadlen, const char* additionalheaderlines);
int Plugin_HTTP_SendReceiveData(ftRequest_t* request);
int Plugin_HTTP_FreeObj(ftRequest_t* request);

// Script execution functions
int Scr_GetFunctionHandle(const char* scriptName, const char* labelName);
int Scr_GetFunc(int i);
short Scr_ExecThread(int callbackHook, unsigned int numArgs);
short Scr_ExecEntThread(gentity_t* ent, int callbackHook, unsigned int numArgs);
void Scr_FreeThread(short threadId);
int Scr_AllocString(const char* string);
void Scr_MakeArray();
void Scr_AddArray();
void Scr_AddArrayStringIndexed(int key);
void Scr_AddBool(int boolean);
void Scr_AddInt(int val);
void Scr_AddFloat(float val);
void Scr_AddString(const char *string);
void Scr_AddConstString(int strindex);
void Scr_AddUndefined();

#ifdef __cplusplus
}
#endif

#endif // FUNCTIONS_H

