#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>

#ifdef _WIN32
#define strdup _strdup
#endif

#include "../include/plugin_declarations.h"
#include "../include/structs.h"
#include "../include/functions.h"
#include "../include/cjson/cJSON.h"

// Forward declarations
typedef struct AsyncHttp AsyncHttp;
struct AsyncHttp {
    bool done;
    bool isJsonRequest;  // Track if this is a JSON request
    ftRequest_t* req;
    int callbackHandle;
    gentity_t* ent;
    AsyncHttp* next;
};

// Global JSON store
typedef struct JsonStoreEntry {
    int id;
    cJSON* json;
    struct JsonStoreEntry* next;
} JsonStoreEntry;

static JsonStoreEntry* jsonStore = NULL;
static AsyncHttp* openRequests = NULL;
static int nextJsonId = 1;

// Debug print function
#ifdef DEBUG
#define dbgwriteln(...) do { \
    char buf[1024]; \
    snprintf(buf, sizeof(buf), __VA_ARGS__); \
    Plugin_Printf("Http-Plugin: %s\n", buf); \
} while(0)
#else
#define dbgwriteln(...)
#endif

// Plugin meta info
void OnInfoRequest(pluginInfo_t *info) {
    info->handlerVersion.major = PLUGIN_HANDLER_VERSION_MAJOR;
    info->handlerVersion.minor = PLUGIN_HANDLER_VERSION_MINOR;
    info->pluginVersion.major = 1;
    info->pluginVersion.minor = 1;
}

// JSON store management
static int newJsonId(void) {
    int id = nextJsonId++;
    // Simple incrementing ID, could be improved with reuse
    return id;
}

static void jsonStoreAdd(int id, cJSON* json) {
    JsonStoreEntry* entry = (JsonStoreEntry*)malloc(sizeof(JsonStoreEntry));
    entry->id = id;
    entry->json = json;
    entry->next = jsonStore;
    jsonStore = entry;
}

static cJSON* jsonStoreGet(int id) {
    JsonStoreEntry* entry = jsonStore;
    while (entry) {
        if (entry->id == id) {
            return entry->json;
        }
        entry = entry->next;
    }
    return NULL;
}

static void jsonStoreRemove(int id) {
    JsonStoreEntry* entry = jsonStore;
    JsonStoreEntry* prev = NULL;
    
    while (entry) {
        if (entry->id == id) {
            if (prev) {
                prev->next = entry->next;
            } else {
                jsonStore = entry->next;
            }
            cJSON_Delete(entry->json);
            free(entry);
            return;
        }
        prev = entry;
        entry = entry->next;
    }
}

static int parseJsonString(const char* str) {
    cJSON* json = cJSON_Parse(str);
    if (!json) {
        const char* error_ptr = cJSON_GetErrorPtr();
        if (error_ptr != NULL) {
            Plugin_Printf("Error parsing Json: %s\n", error_ptr);
        }
        return 0;
    }
    
    int id = newJsonId();
    jsonStoreAdd(id, json);
    return id;
}

static cJSON* jsonGet(cJSON* root, const char* path, bool createIfNotExists, int* size, char** lastKey) {
    if (!root) return NULL;
    
    *size = -1;
    if (lastKey) *lastKey = NULL;
    
    if (!path || strlen(path) == 0) {
        return root;
    }
    
    char* pathCopy = strdup(path);
    char* token = strtok(pathCopy, ".");
    cJSON* current = root;
    char* prevToken = NULL;
    
    while (token) {
        prevToken = token;
        
        if (cJSON_IsArray(current)) {
            if (strcmp(token, "size") == 0) {
                *size = cJSON_GetArraySize(current);
                free(pathCopy);
                return NULL;
            }
            
            int index = atoi(token);
            int arraySize = cJSON_GetArraySize(current);
            if (index < 0 || index >= arraySize) {
                Plugin_Printf("Error getting json for path=%s, position=%s exception=Array index out of range. Allowed range: 0 to %d\n", 
                             path, token, arraySize - 1);
                free(pathCopy);
                return NULL;
            }
            current = cJSON_GetArrayItem(current, index);
        } else if (cJSON_IsObject(current)) {
            cJSON* item = cJSON_GetObjectItem(current, token);
            if (item) {
                current = item;
            } else if (createIfNotExists) {
                cJSON* newItem = cJSON_CreateObject();
                cJSON_AddItemToObject(current, token, newItem);
                current = newItem;
            } else {
                free(pathCopy);
                return NULL;
            }
        } else {
            free(pathCopy);
            return NULL;
        }
        
        token = strtok(NULL, ".");
    }
    
    if (lastKey && prevToken) {
        *lastKey = strdup(prevToken);
    }
    
    free(pathCopy);
    return current;
}

// Async HTTP request management
static void asyncHttpUpdateRequests(void) {
    AsyncHttp* req = openRequests;
    AsyncHttp* prev = NULL;
    
    while (req) {
        if (!req->done) {
            if (req->req == NULL) {
                Plugin_Printf("[ERROR] couldn't create request\n");
                req->done = true;
            } else {
                int errCode = Plugin_HTTP_SendReceiveData(req->req);
                
                if (errCode == 1 || errCode == -1) {
                    req->done = true;
                }
                
                if (req->done && req->req->contentLength > 0) {
                    unsigned char* data = req->req->recvmsg.data + req->req->headerLength;
                    int buflen = req->req->contentLength;
                    
                    if (req->callbackHandle != 0) {
                        // Create a null-terminated string from the data
                        char* str = (char*)malloc(buflen + 1);
                        memcpy(str, data, buflen);
                        str[buflen] = '\0';
                        
                        if (req->isJsonRequest) {
                            // Parse as JSON
                            int handle = parseJsonString(str);
                            Plugin_Scr_AddInt(handle);
                        } else {
                            // Return as string
                            Plugin_Scr_AddString(str);
                        }
                        free(str);
                        
                        short result;
                        if (!req->ent) {
                            result = Scr_ExecThread(req->callbackHandle, 1);
                        } else {
                            result = Scr_ExecEntThread(req->ent, req->callbackHandle, 1);
                        }
                        Scr_FreeThread(result);
                    }
                }
            }
        }
        
        AsyncHttp* next = req->next;
        if (req->done) {
            Plugin_HTTP_FreeObj(req->req);
            if (prev) {
                prev->next = next;
            } else {
                openRequests = next;
            }
            free(req);
            req = next;
        } else {
            prev = req;
            req = next;
        }
    }
}

static AsyncHttp* asyncHttpCreate(const char* url, const char* method, int callbackHandle, gentity_t* ent, const char* postdata, bool isJson) {
    AsyncHttp* http = (AsyncHttp*)malloc(sizeof(AsyncHttp));
    http->done = false;
    http->isJsonRequest = isJson;
    http->callbackHandle = callbackHandle;
    http->ent = ent;
    http->next = openRequests;
    openRequests = http;
    
    if (strcmp(method, "GET") == 0) {
        http->req = Plugin_HTTP_MakeHttpRequest(url, method, NULL, 0, NULL);
    } else if (strcmp(method, "POST") == 0) {
        char* postdataCopy = postdata ? _strdup(postdata) : NULL;
        http->req = Plugin_HTTP_MakeHttpRequest(url, method, postdataCopy, 
                                                postdata ? (int)strlen(postdataCopy) : 0,
                                                "ContentType: application/json\r\n");
        if (postdataCopy) free(postdataCopy);
    } else {
        http->req = NULL;
    }
    
    return http;
}

// Forward declarations for GSC functions
void httpget(void);
void httpGetJson(void);
void httpPostJson(void);
void jsonGetInt(void);
void jsonGetFloat(void);
void jsonSetInt(void);
void jsonGetString(void);
void jsonSetString(void);
void releaseJsonObject(void);

// Plugin callbacks
int OnInit(void) {
    Plugin_Printf("HTTP plugin init\n");
    Plugin_ScrAddFunction("httpGet", (Fun)httpget);
    Plugin_ScrAddFunction("httpGetJson", (Fun)httpGetJson);
    Plugin_ScrAddFunction("httpPostJson", (Fun)httpPostJson);
    Plugin_ScrAddFunction("jsonGetInt", (Fun)jsonGetInt);
    Plugin_ScrAddFunction("jsonGetFloat", (Fun)jsonGetFloat);
    Plugin_ScrAddFunction("jsonSetInt", (Fun)jsonSetInt);
    Plugin_ScrAddFunction("jsonGetString", (Fun)jsonGetString);
    Plugin_ScrAddFunction("jsonSetString", (Fun)jsonSetString);
    Plugin_ScrAddFunction("jsonReleaseObject", (Fun)releaseJsonObject);
    return 0;
}

void OnExitLevel(void) {
    // Clean up all open requests
    AsyncHttp* req = openRequests;
    while (req) {
        AsyncHttp* next = req->next;
        Plugin_HTTP_FreeObj(req->req);
        free(req);
        req = next;
    }
    openRequests = NULL;
    
    // Clean up JSON store
    JsonStoreEntry* entry = jsonStore;
    while (entry) {
        JsonStoreEntry* next = entry->next;
        cJSON_Delete(entry->json);
        free(entry);
        entry = next;
    }
    jsonStore = NULL;
}

void OnFrame(void) {
    asyncHttpUpdateRequests();
}

// GSC function implementations
void httpget(void) {
    const char* host = Plugin_Scr_GetString(0);
    int cbhandle = Scr_GetFunc(1);
    
    asyncHttpCreate(host, "GET", cbhandle, NULL, NULL, false);
}

void httpGetJson(void) {
    const char* host = Plugin_Scr_GetString(0);
    int cbhandle = Scr_GetFunc(1);
    
    gentity_t* ent = NULL;
    if (Plugin_Scr_GetNumParam() > 2) {
        ent = Plugin_Scr_GetEntity(2);
    }
    
    asyncHttpCreate(host, "GET", cbhandle, ent, NULL, true);
}

void httpPostJson(void) {
    const char* host = Plugin_Scr_GetString(0);
    const char* jsonParams = Plugin_Scr_GetString(1);
    int cbhandle = Scr_GetFunc(2);
    
    gentity_t* ent = NULL;
    if (Plugin_Scr_GetNumParam() > 3) {
        ent = Plugin_Scr_GetEntity(3);
    }
    
    asyncHttpCreate(host, "POST", cbhandle, ent, jsonParams, true);
}

void jsonGetInt(void) {
    int handle = Plugin_Scr_GetInt(0);
    int size;
    
    cJSON* root = jsonStoreGet(handle);
    if (!root) {
        dbgwriteln("handle %d not found", handle);
        Plugin_Scr_AddUndefined();
        return;
    }
    
    const char* path = Plugin_Scr_GetString(1);
    cJSON* val = jsonGet(root, path, false, &size, NULL);
    
    if (val == NULL && size > -1) {
        Plugin_Scr_AddInt(size);
        return;
    }
    
    if (val == NULL) {
        dbgwriteln("Value not found");
        Plugin_Scr_AddUndefined();
        return;
    }
    
    int x;
    if (cJSON_IsNumber(val)) {
        x = (int)cJSON_GetNumberValue(val);
    } else if (cJSON_IsString(val)) {
        x = atoi(cJSON_GetStringValue(val));
    } else {
        Plugin_Scr_AddUndefined();
        return;
    }
    
    Plugin_Scr_AddInt(x);
}

void jsonGetFloat(void) {
    int handle = Plugin_Scr_GetInt(0);
    int size;
    
    cJSON* root = jsonStoreGet(handle);
    if (!root) {
        dbgwriteln("handle %d not found", handle);
        Plugin_Scr_AddUndefined();
        return;
    }
    
    const char* path = Plugin_Scr_GetString(1);
    cJSON* val = jsonGet(root, path, false, &size, NULL);
    
    if (val == NULL && size > -1) {
        Plugin_Scr_AddInt(size);
        return;
    }
    
    if (val == NULL) {
        dbgwriteln("Value not found");
        Plugin_Scr_AddUndefined();
        return;
    }
    
    float x;
    if (cJSON_IsNumber(val)) {
        x = (float)cJSON_GetNumberValue(val);
    } else if (cJSON_IsString(val)) {
        x = (float)atof(cJSON_GetStringValue(val));
    } else {
        Plugin_Scr_AddUndefined();
        return;
    }
    
    Plugin_Scr_AddFloat(x);
}

void jsonGetString(void) {
    int handle = Plugin_Scr_GetInt(0);
    
    cJSON* root = jsonStoreGet(handle);
    if (!root) {
        dbgwriteln("handle %d not found", handle);
        Plugin_Scr_AddUndefined();
        return;
    }
    
    int size;
    const char* path = Plugin_Scr_GetString(1);
    cJSON* val = jsonGet(root, path, false, &size, NULL);
    
    if (val == NULL) {
        dbgwriteln("String not found");
        Plugin_Scr_AddUndefined();
        return;
    }
    
    if (cJSON_IsString(val)) {
        Plugin_Scr_AddString(cJSON_GetStringValue(val));
    } else {
        Plugin_Scr_AddUndefined();
    }
}

void jsonSetString(void) {
    int handle = Plugin_Scr_GetInt(0);
    
    cJSON* root = jsonStoreGet(handle);
    if (!root) {
        dbgwriteln("handle %d not found", handle);
        Plugin_Scr_AddUndefined();
        return;
    }
    
    int size;
    const char* path = Plugin_Scr_GetString(1);
    const char* value = Plugin_Scr_GetString(2);
    
    // Check if path contains a dot (nested path)
    if (strchr(path, '.') == NULL) {
        // Root level - set directly on root object
        if (cJSON_IsObject(root)) {
            cJSON* val = cJSON_GetObjectItem(root, path);
            if (!val) {
                cJSON_AddStringToObject(root, path, value);
            } else {
                cJSON_SetValuestring(val, value);
            }
        } else {
            Plugin_Scr_AddUndefined();
        }
        return;
    }
    
    // Nested path
    char* lastKey = NULL;
    cJSON* parent = jsonGet(root, path, true, &size, &lastKey);
    
    if (!parent || !lastKey) {
        if (lastKey) free(lastKey);
        Plugin_Scr_AddUndefined();
        return;
    }
    
    // Get or create the value node
    cJSON* val = cJSON_GetObjectItem(parent, lastKey);
    if (!val) {
        val = cJSON_CreateString("");
        cJSON_AddItemToObject(parent, lastKey, val);
    }
    
    cJSON_SetValuestring(val, value);
    free(lastKey);
}

void jsonSetInt(void) {
    int handle = Plugin_Scr_GetInt(0);
    
    cJSON* root = jsonStoreGet(handle);
    if (!root) {
        dbgwriteln("handle %d not found", handle);
        Plugin_Scr_AddUndefined();
        return;
    }
    
    int size;
    const char* path = Plugin_Scr_GetString(1);
    int value = Plugin_Scr_GetInt(2);
    
    // Check if path contains a dot (nested path)
    if (strchr(path, '.') == NULL) {
        // Root level - set directly on root object
        if (cJSON_IsObject(root)) {
            cJSON* val = cJSON_GetObjectItem(root, path);
            if (!val) {
                cJSON_AddNumberToObject(root, path, value);
            } else {
                cJSON_SetNumberValue(val, value);
            }
        } else {
            Plugin_Scr_AddUndefined();
        }
        return;
    }
    
    // Nested path
    char* lastKey = NULL;
    cJSON* parent = jsonGet(root, path, true, &size, &lastKey);
    
    if (!parent || !lastKey) {
        if (lastKey) free(lastKey);
        Plugin_Scr_AddUndefined();
        return;
    }
    
    // Get or create the value node
    cJSON* val = cJSON_GetObjectItem(parent, lastKey);
    if (!val) {
        val = cJSON_CreateNumber(value);
        cJSON_AddItemToObject(parent, lastKey, val);
    } else {
        cJSON_SetNumberValue(val, value);
    }
    
    free(lastKey);
}

void releaseJsonObject(void) {
    int handle = Plugin_Scr_GetInt(0);
    jsonStoreRemove(handle);
}


