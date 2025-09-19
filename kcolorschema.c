// build:
// gcc -O2 -Wl,-O1,-z,norelro,--gc-sections,--build-id=none,--as-needed,--icf=all,--hash-style=gnu,--discard-all,--strip-all -fstrict-aliasing -flto -fuse-ld=gold -ffunction-sections -fdata-sections -fno-stack-protector -fno-ident -fno-builtin -fno-plt  -fno-asynchronous-unwind-tables -fno-unwind-tables -fno-exceptions -fomit-frame-pointer -fvisibility=hidden -fno-math-errno -fmerge-all-constants kcolorschema.c -s -o kcolorschema && strip --strip-all --remove-section=.comment --remove-section=.note ./kcolorschema  && sstrip ./kcolorschema
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>

#define MAX_LINE_LEN 256
#define MAX_PATH_LEN 1024

typedef struct {
    char title[100];
    int colors[20][3];
    int set_flags[20];
} ColorScheme;

int get_slot_from_section(const char* section) {
if (strcmp(section, "Foreground") == 0) return 0;
if (strcmp(section, "Background") == 0) return 1;
if (strcmp(section, "Color0") == 0) return 2;
if (strcmp(section, "Color1") == 0) return 3;
if (strcmp(section, "Color2") == 0) return 4;
if (strcmp(section, "Color3") == 0) return 5;
if (strcmp(section, "Color4") == 0) return 6;
if (strcmp(section, "Color5") == 0) return 7;
if (strcmp(section, "Color6") == 0) return 8;
if (strcmp(section, "Color7") == 0) return 9;
if (strcmp(section, "ForegroundIntense") == 0) return 10;
if (strcmp(section, "BackgroundIntense") == 0) return 11;
if (strcmp(section, "Color0Intense") == 0) return 12;
if (strcmp(section, "Color1Intense") == 0) return 13;
if (strcmp(section, "Color2Intense") == 0) return 14;
if (strcmp(section, "Color3Intense") == 0) return 15;
if (strcmp(section, "Color4Intense") == 0) return 16;
if (strcmp(section, "Color5Intense") == 0) return 17;
if (strcmp(section, "Color6Intense") == 0) return 18;
if (strcmp(section, "Color7Intense") == 0) return 19;
return -1;
}

void parse_konsole_scheme(FILE* fp, ColorScheme* scheme) {
    char line[MAX_LINE_LEN];
    char current_section[100] = "";
    int current_slot = -1;
    memset(scheme, 0, sizeof(ColorScheme));

    while (fgets(line, sizeof(line), fp)) {
        line[strcspn(line, "\n\r")] = 0;
        if (line[0] == '[' && line[strlen(line) - 1] == ']') {
            strncpy(current_section, line + 1, strlen(line) - 2);
            current_section[strlen(line) - 2] = '\0';
            current_slot = get_slot_from_section(current_section);
        } else if (strncmp(line, "Description=", 12) == 0) {
            strncpy(scheme->title, line + 12, sizeof(scheme->title) - 1);
        } else if (strncmp(line, "Color=", 6) == 0 && current_slot != -1) {
            int r, g, b;
            if (sscanf(line + 6, "%d,%d,%d", &r, &g, &b) == 3) {
                scheme->colors[current_slot][0] = r;
                scheme->colors[current_slot][1] = g;
                scheme->colors[current_slot][2] = b;
                scheme->set_flags[current_slot] = 1;
            }
        }
    }
}

void write_schema_file(FILE* fp, ColorScheme* scheme, const char* original_filename) {
    fprintf(fp, "# Converted from %s\n", original_filename);
    char sanitized_title[100];
    strncpy(sanitized_title, scheme->title, sizeof(sanitized_title));
    for (char *p = sanitized_title; *p; ++p) {
        if (*p == ' ') *p = '_';
    }
    fprintf(fp, "title %s\n\n", sanitized_title);

    for (int i = 0; i < 20; ++i) {
        if (scheme->set_flags[i]) {
            int is_transparent = (i == 1);
            int is_bold = 0;
            fprintf(fp, "color %-2d %3d %3d %3d  %d %d\n", i, scheme->colors[i][0], scheme->colors[i][1], scheme->colors[i][2], is_transparent, is_bold);
        }
    }
}

int main(int argc, char* argv[]) {
    printf("\n             -====   kcolorschema  ====-\n   > fast '.colorscheme' to '.schema' files converter\n   >  ( •̀_•́ )  by seb3773\n\n");
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <input_dir> <output_dir>\n\n", argv[0]);
        return 1;
    }
    const char* input_dir_path = argv[1];
    const char* output_dir_path = argv[2];
    struct stat path_stat;
    stat(input_dir_path, &path_stat);
    if (!S_ISDIR(path_stat.st_mode)) {
        fprintf(stderr, "Error: Input path \"%s\" is not a valid directory.\n", input_dir_path);
        return 1;
    }
    mkdir(output_dir_path, 0755);

    DIR* d = opendir(input_dir_path);
    if (!d) {
        fprintf(stderr, "Error: Could not open input directory \"%s\".\n", input_dir_path);
        return 1;
    }

    struct dirent* dir;
    int total_files = 0;
    while ((dir = readdir(d)) != NULL) {
        if (strstr(dir->d_name, ".colorscheme")) {
            total_files++;
        }
    }
    rewinddir(d);

    int files_converted = 0;
    while ((dir = readdir(d)) != NULL) {
        if (strstr(dir->d_name, ".colorscheme")) {
            files_converted++;
            printf("\r%d/%d files converted", files_converted, total_files);
            fflush(stdout);

            char in_path[MAX_PATH_LEN];
            snprintf(in_path, sizeof(in_path), "%s/%s", input_dir_path, dir->d_name);

            FILE* in_fp = fopen(in_path, "r");
            if (!in_fp) continue;

            ColorScheme scheme;
            parse_konsole_scheme(in_fp, &scheme);
            fclose(in_fp);

            char out_filename[100];
            strncpy(out_filename, dir->d_name, sizeof(out_filename));
            char* dot = strstr(out_filename, ".colorscheme");
            if (dot) strcpy(dot, ".schema");

            char out_path[MAX_PATH_LEN];
            snprintf(out_path, sizeof(out_path), "%s/%s", output_dir_path, out_filename);

            FILE* out_fp = fopen(out_path, "w");
            if (!out_fp) continue;

            write_schema_file(out_fp, &scheme, dir->d_name);
            fclose(out_fp);
        }
    }
    closedir(d);

    printf("\nSuccess! All %d files converted.\n\n", files_converted);

    return 0;
}
