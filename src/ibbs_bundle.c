#include "../include/rdq3.h"
#include "../include/rdq3_ibbs.h"
#include <dirent.h>

#define RDQ3_BUNDLE_MAGIC "RDQ3BNDL"
#define RDQ3_BUNDLE_VER   1

typedef struct {
    char magic[8];
    uint16_t version;
    uint16_t count;
} RDQ3BundleHeader;

typedef struct {
    char name[64];
    uint32_t size;
} RDQ3BundleEntry;

static int is_rdp(const char *name) {
    const char *p = strrchr(name, '.');
    return p && strcasecmp(p, ".rdp") == 0;
}

static void copy_trunc_local(char *dst, size_t dstsz, const char *src) {
    size_t n;
    if (!dst || dstsz == 0) return;
    if (!src) {
        dst[0] = 0;
        return;
    }
    n = strlen(src);
    if (n >= dstsz) n = dstsz - 1;
    memcpy(dst, src, n);
    dst[n] = 0;
}

int rdq3_ibbs_build_native_bundles(const char *out_root) {
    DIR *dir, *sub;
    struct dirent *de, *de2;
    char path[512], subdir[512], outfile[512];
    FILE *out;
    RDQ3BundleHeader hdr;
    RDQ3BundleEntry entry;
    int total = 0;

    dir = opendir(out_root);
    if (!dir) return 0;

    while ((de = readdir(dir)) != NULL) {
        if (de->d_name[0] == '.') continue;

        snprintf(subdir, sizeof(subdir), "%s/%s", out_root, de->d_name);
        sub = opendir(subdir);
        if (!sub) continue;

        snprintf(outfile, sizeof(outfile), "%s/rdq3_%s.bndl", subdir, de->d_name);
        out = fopen(outfile, "wb");
        if (!out) { closedir(sub); continue; }

        memset(&hdr, 0, sizeof(hdr));
        memcpy(hdr.magic, RDQ3_BUNDLE_MAGIC, 8);
        hdr.version = RDQ3_BUNDLE_VER;

        long count_pos = ftell(out);
        fwrite(&hdr, sizeof(hdr), 1, out);

        int count = 0;

        while ((de2 = readdir(sub)) != NULL) {
            if (!is_rdp(de2->d_name)) continue;

            snprintf(path, sizeof(path), "%s/%s", subdir, de2->d_name);

            FILE *fp = fopen(path, "rb");
            if (!fp) continue;

            fseek(fp, 0, SEEK_END);
            long sz = ftell(fp);
            fseek(fp, 0, SEEK_SET);

            memset(&entry, 0, sizeof(entry));
            strncpy(entry.name, de2->d_name, sizeof(entry.name) - 1);
            entry.size = (uint32_t)sz;

            fwrite(&entry, sizeof(entry), 1, out);

            char buf[1024];
            size_t n;
            while ((n = fread(buf, 1, sizeof(buf), fp)) > 0)
                fwrite(buf, 1, n, out);

            fclose(fp);
            count++;
        }

        fseek(out, count_pos, SEEK_SET);
        hdr.count = count;
        fwrite(&hdr, sizeof(hdr), 1, out);

        fclose(out);

        if (count > 0) {
            printf("%s\n", outfile);
            total += count;
        }
    }

    closedir(dir);
    return total;
}

int rdq3_ibbs_is_native_bundle(const char *path) {
    FILE *fp = fopen(path, "rb");
    if (!fp) return 0;
    char magic[8];
    fread(magic, 1, 8, fp);
    fclose(fp);
    return memcmp(magic, RDQ3_BUNDLE_MAGIC, 8) == 0;
}
int rdq3_ibbs_import_native_bundle(const char *bundle_path) {
    FILE *fp = fopen(bundle_path, "rb");
    RDQ3BundleHeader hdr;
    int imported = 0;
    int i;

    if (!fp) return 0;
    if (fread(&hdr, sizeof(hdr), 1, fp) != 1) {
        fclose(fp);
        return 0;
    }
    if (memcmp(hdr.magic, RDQ3_BUNDLE_MAGIC, 8) != 0) {
        fclose(fp);
        return 0;
    }

    mkdir_p("interbbs");
    mkdir_p("data");

    for (i = 0; i < hdr.count; ++i) {
        RDQ3BundleEntry ent;
        uint8_t *buf = NULL;
        RDQ3IBBSHeader ph;
        uint8_t payload[RDQ3_IBBS_PAYLOAD_MAX];
        Packet pkt;
        char source_node[RDQ3_IBBS_NODE];
        char target_node[RDQ3_IBBS_NODE];
        char parts[RDQ3_IBBS_PAYLOAD_MAX];
        char *a1, *a2, *a3, *a4;
        FILE *qf, *mf;

        if (fread(&ent, sizeof(ent), 1, fp) != 1)
            break;

        buf = (uint8_t *)malloc(ent.size);
        if (!buf) {
            fclose(fp);
            return imported > 0;
        }

        if (fread(buf, 1, ent.size, fp) != ent.size) {
            free(buf);
            break;
        }

        if (ent.size < sizeof(RDQ3IBBSHeader)) {
            free(buf);
            continue;
        }

        memcpy(&ph, buf, sizeof(ph));
        if (memcmp(ph.magic, RDQ3_IBBS_MAGIC, 8) != 0) {
            free(buf);
            continue;
        }
        if (ph.payload_len > RDQ3_IBBS_PAYLOAD_MAX) {
            free(buf);
            continue;
        }
        if ((uint32_t)ent.size < (uint32_t)sizeof(ph) + ph.payload_len) {
            free(buf);
            continue;
        }

        memcpy(payload, buf + sizeof(ph), ph.payload_len);
        if (rdq3_ibbs_crc32(payload, ph.payload_len) != ph.crc32) {
            free(buf);
            continue;
        }

        memset(source_node, 0, sizeof(source_node));
        memset(target_node, 0, sizeof(target_node));
        copy_trunc_local(source_node, sizeof(source_node), ph.source_node);
        copy_trunc_local(target_node, sizeof(target_node), ph.target_node);

        if (rdq3_ibbs_seen_before(ph.packet_id, source_node)) {
            free(buf);
            continue;
        }
        rdq3_ibbs_mark_seen(ph.packet_id, source_node);

        memset(&pkt, 0, sizeof(pkt));
        copy_trunc_local(pkt.from_bbs, sizeof(pkt.from_bbs), ph.source_bbs);
        copy_trunc_local(pkt.from_player, sizeof(pkt.from_player), ph.source_player);
        copy_trunc_local(pkt.type, sizeof(pkt.type), ph.type);

        memset(parts, 0, sizeof(parts));
        memcpy(parts, payload, ph.payload_len);

        a1 = strtok(parts, "|");
        a2 = strtok(NULL, "|");
        a3 = strtok(NULL, "|");
        a4 = strtok(NULL, "|");

        if (a1) copy_trunc_local(pkt.arg1, sizeof(pkt.arg1), a1);
        if (a2) copy_trunc_local(pkt.arg2, sizeof(pkt.arg2), a2);
        pkt.value1 = (a3 && *a3) ? (uint32_t)strtoul(a3, NULL, 10) : 0;
        pkt.value2 = (a4 && *a4) ? (uint32_t)strtoul(a4, NULL, 10) : 0;

        qf = fopen(IBBS_DIR "/queue.dat", "ab");
        if (qf) {
            fwrite(&pkt, sizeof(pkt), 1, qf);
            fclose(qf);
        }

        mf = fopen(IBBS_DIR "/queue_meta.txt", "a");
        if (mf) {
            fprintf(mf, "%u|%s|%s|%s|%s\n",
                    ph.packet_id,
                    target_node[0] ? target_node : "HUB01",
                    pkt.type,
                    pkt.from_bbs,
                    pkt.from_player);
            fclose(mf);
        }

        {
            FILE *lf = fopen(IBBS_DIR "/toss_log.txt", "a");
            if (lf) {
                fprintf(lf, "IMPORTED %s from=%s to=%s id=%u type=%s\n",
                        ent.name,
                        source_node[0] ? source_node : "UNKNOWN",
                        target_node[0] ? target_node : "HUB01",
                        ph.packet_id,
                        pkt.type);
                fclose(lf);
            }
        }

        imported++;
        free(buf);
    }

    fclose(fp);
    return imported > 0;
}
