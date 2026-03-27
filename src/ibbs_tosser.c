#include "../include/rdq3.h"
#include "../include/rdq3_ibbs.h"
#include "../include/rdq3_ibbs_cfg.h"
#include <dirent.h>

#define IBBS_ID_FILE   IBBS_DIR "/packet_id.dat"
#define IBBS_SEEN_FILE IBBS_DIR "/seen_ids.txt"
#define IBBS_META_FILE IBBS_DIR "/queue_meta.txt"
#define IBBS_QUEUE_FILE IBBS_DIR "/queue.dat"

static void copy_trunc_local(char *dst, size_t dstsz, const char *src) {
    if (!dst || dstsz == 0) return;
    if (!src) { dst[0] = 0; return; }
    size_t n = strlen(src);
    if (n >= dstsz) n = dstsz - 1;
    memcpy(dst, src, n);
    dst[n] = 0;
}

static void mkpath_local(const char *path) {
    char tmp[512];
    size_t len;
    char *p;
    if (!path || !*path) return;
    copy_trunc_local(tmp, sizeof(tmp), path);
    len = strlen(tmp);
    if (len == 0) return;
    for (p = tmp + 1; *p; ++p) {
        if (*p == '/' || *p == '\\') {
            char save = *p;
            *p = 0;
            mkdir_p(tmp);
            *p = save;
        }
    }
    mkdir_p(tmp);
}

static void truncate_file_local(const char *path) {
    FILE *fp = fopen(path, "wb");
    if (fp) fclose(fp);
}

uint32_t rdq3_ibbs_crc32(const uint8_t *data, uint32_t len) {
    uint32_t crc = 0xFFFFFFFFu;
    for (uint32_t i = 0; i < len; ++i) {
        crc ^= data[i];
        for (int j = 0; j < 8; ++j)
            crc = (crc >> 1) ^ (0xEDB88320u & (-(int32_t)(crc & 1u)));
    }
    return ~crc;
}

uint32_t rdq3_ibbs_next_id(void) {
    FILE *fp = fopen(IBBS_ID_FILE, "rb");
    uint32_t id = 1;
    if (fp) {
        if (fread(&id, sizeof(id), 1, fp) != 1) id = 1;
        fclose(fp);
        if (id == 0) id = 1;
    }
    fp = fopen(IBBS_ID_FILE, "wb");
    if (fp) {
        uint32_t next = id + 1;
        fwrite(&next, sizeof(next), 1, fp);
        fclose(fp);
    }
    return id;
}

int rdq3_ibbs_write_packet_file(const char *path, const RDQ3IBBSHeader *hdr, const uint8_t *payload) {
    FILE *fp = fopen(path, "wb");
    if (!fp) return 0;
    fwrite(hdr, sizeof(*hdr), 1, fp);
    if (hdr->payload_len)
        fwrite(payload, 1, hdr->payload_len, fp);
    fclose(fp);
    return 1;
}

int rdq3_ibbs_read_packet_file(const char *path, RDQ3IBBSHeader *hdr, uint8_t *payload, uint32_t payload_max) {
    FILE *fp = fopen(path, "rb");
    if (!fp) return 0;
    if (fread(hdr, sizeof(*hdr), 1, fp) != 1) { fclose(fp); return 0; }
    if (memcmp(hdr->magic, RDQ3_IBBS_MAGIC, 8) != 0) { fclose(fp); return 0; }
    if (hdr->payload_len > payload_max) { fclose(fp); return 0; }
    if (hdr->payload_len && fread(payload, 1, hdr->payload_len, fp) != hdr->payload_len) { fclose(fp); return 0; }
    fclose(fp);
    if (rdq3_ibbs_crc32(payload, hdr->payload_len) != hdr->crc32) return 0;
    return 1;
}

int rdq3_ibbs_seen_before(uint32_t packet_id, const char *source_node) {
    FILE *fp = fopen(IBBS_SEEN_FILE, "r");
    char line[128], node[RDQ3_IBBS_NODE];
    uint32_t id;
    if (!fp) return 0;
    while (fgets(line, sizeof(line), fp)) {
        if (sscanf(line, "%31[^|]|%u", node, &id) == 2) {
            if (id == packet_id && strcasecmp(node, source_node ? source_node : "") == 0) {
                fclose(fp);
                return 1;
            }
        }
    }
    fclose(fp);
    return 0;
}

void rdq3_ibbs_mark_seen(uint32_t packet_id, const char *source_node) {
    FILE *fp = fopen(IBBS_SEEN_FILE, "a");
    if (!fp) return;
    fprintf(fp, "%s|%u\n", source_node ? source_node : "UNKNOWN", packet_id);
    fclose(fp);
}

static int read_node_id(char *buf, size_t bufsz) {
    FILE *fp = fopen("cfg/rdq3.cfg", "r");
    char line[256];
    if (!buf || bufsz == 0) return 0;
    buf[0] = 0;
    if (!fp) return 0;
    while (fgets(line, sizeof(line), fp)) {
        if (strncmp(line, "node_id=", 8) == 0) {
            char *v = line + 8;
            trim_newline(v);
            copy_trunc_local(buf, bufsz, v);
            fclose(fp);
            return 1;
        }
    }
    fclose(fp);
    return 0;
}

static int read_route(const char *routing_file, const char *target, char *out, size_t outsz) {
    FILE *fp = fopen(routing_file, "r");
    char line[512];

    if (!fp) return 0;

    while (fgets(line, sizeof(line), fp)) {
        char *p1, *p2, *p3, *p4;
        trim_newline(line);
        if (!line[0] || line[0] == '#') continue;

        p1 = strtok(line, "|");
        p2 = strtok(NULL, "|");
        p3 = strtok(NULL, "|");
        p4 = strtok(NULL, "|");

        if (!p1 || !p2 || !p3) continue;

        if (strcasecmp(p1, target) == 0 || strcasecmp(p2, target) == 0) {
            copy_trunc_local(out, outsz, p3);
            fclose(fp);
            return 1;
        }
    }

    fclose(fp);
    return 0;
}

int rdq3_ibbs_build_from_queue(const char *routing_file, const char *out_root) {
    FILE *qf = fopen(IBBS_QUEUE_FILE, "rb");
    FILE *mf = fopen(IBBS_META_FILE, "r");
    Packet pkt;
    char meta_line[512];
    char local_node[RDQ3_IBBS_NODE] = "LOCAL";
    int built = 0;

    ensure_dirs();
    (void)read_node_id(local_node, sizeof(local_node));
    if (!qf || !mf) {
        if (qf) fclose(qf);
        if (mf) fclose(mf);
        return 0;
    }

    while (fread(&pkt, sizeof(pkt), 1, qf) == 1 && fgets(meta_line, sizeof(meta_line), mf)) {
        RDQ3IBBSHeader hdr;
        char target[RDQ3_IBBS_NODE] = {0};
        char route_target[RDQ3_IBBS_NODE] = {0};
        char outdir[512] = {0};
        char outfile[768];
        uint8_t payload[RDQ3_IBBS_PAYLOAD_MAX];
        uint32_t payload_len;
        char *p1 = strchr(meta_line, '|');
        char *p2 = p1 ? strchr(p1 + 1, '|') : NULL;

        if (p1 && p2) {
            *p1++ = 0;
            *p2++ = 0;
            copy_trunc_local(target, sizeof(target), p1);
        }

        memset(&hdr, 0, sizeof(hdr));
        memcpy(hdr.magic, RDQ3_IBBS_MAGIC, 8);
        hdr.version = RDQ3_IBBS_VER;
        hdr.header_size = (uint16_t)sizeof(hdr);
        hdr.packet_id = rdq3_ibbs_next_id();
        if (rdq3_ibbs_seen_before(hdr.packet_id, local_node))
            continue;
        rdq3_ibbs_mark_seen(hdr.packet_id, local_node);
        copy_trunc_local(hdr.source_node, sizeof(hdr.source_node), local_node);
        copy_trunc_local(hdr.target_node, sizeof(hdr.target_node), target);
        copy_trunc_local(hdr.source_bbs, sizeof(hdr.source_bbs), pkt.from_bbs);
        copy_trunc_local(hdr.source_player, sizeof(hdr.source_player), pkt.from_player);
        copy_trunc_local(hdr.type, sizeof(hdr.type), pkt.type);

        memset(payload, 0, sizeof(payload));
        snprintf((char *)payload, sizeof(payload), "%s|%s|%u|%u", pkt.arg1, pkt.arg2, pkt.value1, pkt.value2);
        payload_len = (uint32_t)strlen((char *)payload);
        hdr.payload_len = payload_len;
        hdr.crc32 = rdq3_ibbs_crc32(payload, payload_len);
        
        if (!target[0])
            snprintf(target, sizeof(target), "%s", "HUB01");
        rdq3_ibbs_route_target_node(target, route_target, sizeof(route_target));
        if (!route_target[0])
            snprintf(route_target, sizeof(route_target), "%s", target);
        if (!read_route(routing_file, route_target, outdir, sizeof(outdir)))
            snprintf(outdir, sizeof(outdir), "ibbs/out/%s", route_target);
        mkpath_local(outdir);
        snprintf(outfile, sizeof(outfile), "%s/%08u.rdp", outdir, hdr.packet_id);
        if (rdq3_ibbs_write_packet_file(outfile, &hdr, payload)) {
            rdq3_record_bundle_manifest(outfile, route_target, 1);
            built++;
        }
    }

    fclose(qf);
    fclose(mf);
    truncate_file_local(IBBS_QUEUE_FILE);
    truncate_file_local(IBBS_META_FILE);
    return built;
}

int rdq3_ibbs_import_bundle(const char *bundle_path) {
    if (rdq3_ibbs_is_native_bundle(bundle_path)) {
        return rdq3_ibbs_import_native_bundle(bundle_path);
    }
    return 0;
}

int rdq3_ibbs_run_inbound_import(void) {
    RDQ3IBBSCfg cfg;
    DIR *dir;
    struct dirent *de;
    char path[768];
    char arch[768];
    int ok = 0;

    rdq3_ibbs_load_cfg("cfg/rdq3-ibbs.cfg", &cfg);
    mkdir_p(cfg.in_dir);
    mkdir_p(cfg.archive_dir);
    mkdir_p(cfg.bad_dir);

    dir = opendir(cfg.in_dir);
    if (!dir) return 1;

    while ((de = readdir(dir)) != NULL) {
        if (de->d_name[0] == '.') continue;
        if (!strstr(de->d_name, ".zip") &&
            !strstr(de->d_name, ".2plus") &&
            !strstr(de->d_name, ".bndl")) continue;

        snprintf(path, sizeof(path), "%s/%s", cfg.in_dir, de->d_name);
        if (rdq3_ibbs_import_bundle(path)) {
            snprintf(arch, sizeof(arch), "%s/%s", cfg.archive_dir, de->d_name);
            rename(path, arch);
            ok = 1;
        } else {
            snprintf(arch, sizeof(arch), "%s/%s", cfg.bad_dir, de->d_name);
            rename(path, arch);
        }
    }

    closedir(dir);
    return ok ? 0 : 0;
}
