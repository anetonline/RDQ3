#ifndef RDQ3_IBBS_CFG_H
#define RDQ3_IBBS_CFG_H

#include <stddef.h>

typedef struct {
    char bbs_name[64];
    char sysop_name[64];
    char node_id[32];
    int is_hub;
    char in_dir[260];
    char out_dir[260];
    char archive_dir[260];
    char bad_dir[260];
    char routing_file[260];
    char scores_file[260];
} RDQ3IBBSCfg;

int rdq3_ibbs_load_cfg(const char *path, RDQ3IBBSCfg *cfg);
void rdq3_ibbs_default_cfg(RDQ3IBBSCfg *cfg);
int rdq3_ibbs_save_cfg(const char *path, const RDQ3IBBSCfg *cfg);

#endif
