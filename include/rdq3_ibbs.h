#ifndef RDQ3_IBBS_H
#define RDQ3_IBBS_H

#include <stdint.h>

#define RDQ3_IBBS_MAGIC "RDQ3IBBS"
#define RDQ3_IBBS_VER 1
#define RDQ3_IBBS_NAME 32
#define RDQ3_IBBS_TYPE 16
#define RDQ3_IBBS_TEXT 160
#define RDQ3_IBBS_NODE 32
#define RDQ3_IBBS_BBS 64
#define RDQ3_IBBS_PAYLOAD_MAX 4096

typedef struct {
    char magic[8];
    uint16_t version;
    uint16_t header_size;
    uint32_t packet_id;
    uint32_t payload_len;
    uint32_t crc32;
    char source_node[RDQ3_IBBS_NODE];
    char target_node[RDQ3_IBBS_NODE];
    char source_bbs[RDQ3_IBBS_BBS];
    char source_player[RDQ3_IBBS_NAME];
    char type[RDQ3_IBBS_TYPE];
} RDQ3IBBSHeader;

typedef struct {
    char target_node[RDQ3_IBBS_NODE];
    char type[RDQ3_IBBS_TYPE];
    char from_bbs[RDQ3_IBBS_BBS];
    char from_player[RDQ3_IBBS_NAME];
    char payload[RDQ3_IBBS_TEXT];
    uint32_t packet_id;
} RDQ3IBBSMeta;

uint32_t rdq3_ibbs_crc32(const uint8_t *data, uint32_t len);
uint32_t rdq3_ibbs_next_id(void);
int rdq3_ibbs_write_packet_file(const char *path, const RDQ3IBBSHeader *hdr, const uint8_t *payload);
int rdq3_ibbs_read_packet_file(const char *path, RDQ3IBBSHeader *hdr, uint8_t *payload, uint32_t payload_max);
int rdq3_ibbs_seen_before(uint32_t packet_id, const char *source_node);
void rdq3_ibbs_mark_seen(uint32_t packet_id, const char *source_node);
int rdq3_ibbs_build_from_queue(const char *routing_file, const char *out_root);
int rdq3_ibbs_import_bundle(const char *bundle_path);
int rdq3_ibbs_build_native_bundles(const char *out_root);
int rdq3_ibbs_import_native_bundle(const char *bundle_path);
int rdq3_ibbs_is_native_bundle(const char *bundle_path);

#endif
