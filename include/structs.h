#ifndef STRUCTS_H
#define STRUCTS_H

#include <stdint.h>

#define MAX_STRING_CHARS 1024

typedef int qboolean;

typedef void gentity_t;

typedef float vec_t;
typedef vec_t vec2_t[2];
typedef vec_t vec3_t[3];
typedef vec_t vec4_t[4];
typedef vec_t vec5_t[5];

typedef enum {
    NA_BAD = 0,
    NA_BOT = 0,
    NA_LOOPBACK = 2,
    NA_BROADCAST = 3,
    NA_IP = 4,
    NA_IP6 = 5,
    NA_TCP = 6,
    NA_TCP6 = 7,
    NA_MULTICAST6 = 8,
    NA_UNSPEC = 9,
    NA_DOWN = 10
} netadrtype_t;

typedef enum {
    NS_CLIENT,
    NS_SERVER
} netsrc_t;

#define NET_ADDRSTRMAXLEN 48

typedef struct {
    netadrtype_t type;
    int scope_id;
    unsigned short port;
    unsigned short pad;
    int sock;
    union {
        unsigned char ip[4];
        unsigned char ipx[10];
        unsigned char ip6[16];
    };
} netadr_t;

typedef struct {
    qboolean overflowed;
    qboolean readonly;
    unsigned char *data;
    unsigned char *splitdata;
    int maxsize;
    int cursize;
    int splitcursize;
    int readcount;
    int bit;
    int lastRefEntity;
} msg_t;

typedef enum {
    FT_PROTO_HTTP,
    FT_PROTO_FTP
} ftprotocols_t;

typedef struct {
    qboolean lock;
    qboolean active;
    qboolean transferactive;
    int transferStartTime;
    int socket;
    int transfersocket;
    int sentBytes;
    int finallen;
    int totalreceivedbytes;
    int transfertotalreceivedbytes;
    msg_t *extrecvmsg;
    msg_t *extsendmsg;
    msg_t sendmsg;
    msg_t recvmsg;
    msg_t transfermsg;
    qboolean complete;
    int code;
    int version_;
    char status[32];
    char url[MAX_STRING_CHARS];
    char address[MAX_STRING_CHARS];
    char username[256];
    char password[256];
    char contentType[64];
    char cookie[MAX_STRING_CHARS];
    int mode;
    int headerLength;
    int contentLength;
    int contentLengthArrived;
    int currentChunkLength;
    int currentChunkReadOffset;
    int chunkedEncoding;
    int startTime;
    int stage;
    ftprotocols_t protocol;
    netadr_t remote;
} ftRequest_t;

#endif // STRUCTS_H

