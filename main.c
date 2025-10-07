#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <ctype.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

#define MAX_PREVIEW_LINES 99999 // i couldnt decide on a limit so i made it very high LOL!
#define PREVIEW_CHARS 120

int is_text(const unsigned char *buf, size_t len) {
    size_t i;
    for (i = 0; i < len; i++) {
        if (buf[i] == 0) return 0;
        if (buf[i] < 0x09) return 0;
        if (buf[i] > 0x7E && buf[i] < 0xA0) return 0;
    }
    return 1;
}

int is_text_file(const char* filename) {
    FILE* f = fopen(filename, "rb");
    if (!f) return 0;
    unsigned char buf[256];
    size_t n = fread(buf, 1, sizeof(buf), f);
    fclose(f);
    return is_text(buf, n);
}

void copy_to_clipboard(const char* text) {
#ifdef _WIN32
    const size_t len = strlen(text) + 1;
    HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, len);
    memcpy(GlobalLock(hMem), text, len);
    GlobalUnlock(hMem);
    OpenClipboard(0);
    EmptyClipboard();
    SetClipboardData(CF_TEXT, hMem);
    CloseClipboard();
    printf("Prompt copied to clipboard!\n");
#else
    FILE* pipe;
    #ifdef __APPLE__
        pipe = popen("pbcopy", "w");
    #else
        pipe = popen("xclip -selection clipboard", "w");
    #endif
    if (pipe) {
        fputs(text, pipe);
        pclose(pipe);
        printf("Prompt copied to clipboard!\n");
    } else {
        printf("Unable to copy to clipboard. Please copy manually.\n");
    }
#endif
}

void preview_file(const char *filepath, FILE *out) {
    FILE *f = fopen(filepath, "r");
    if (!f) return;
    char buf[PREVIEW_CHARS];
    int linecount = 0;
    fprintf(out, "================================================\nFILE: %s\n================================================\n", filepath);
    while (linecount < MAX_PREVIEW_LINES && fgets(buf, PREVIEW_CHARS, f)) {
        fprintf(out, "%s", buf);
        linecount++;
    }
    fprintf(out, "\n");
    fclose(f);
}

void format_folder(const char* base, FILE* out, int show_files, int show_folders, int preview) {
    DIR *dir = opendir(base);
    if (!dir) return;
    struct dirent *entry;
    struct stat st;
    char path[4096];
    fprintf(out, "%s\n", show_folders ? "Folder structure:" : "Files:");
    while ((entry = readdir(dir)) != NULL) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) continue;
        snprintf(path, sizeof(path), "%s/%s", base, entry->d_name);
        stat(path, &st);
        if (S_ISDIR(st.st_mode) && show_folders)
            fprintf(out, "- %s/\n", entry->d_name);
        else if (S_ISREG(st.st_mode) && show_files && is_text_file(path)) {
            fprintf(out, "- %s\n", entry->d_name);
            if (preview)
                preview_file(path, out);
        }
    }
    closedir(dir);
    fprintf(out, "\n");
}

int main(int argc, char* argv[]) {
    const char* folder = argc > 1 ? argv[1] : ".";

    char* entire = malloc(65536);
    if (!entire) return 1;
    FILE* mem = fmemopen(entire, 65536, "w");
    if (!mem) {
        free(entire);
        return 1;
    }

    format_folder(folder, mem, 0, 1, 0);
    format_folder(folder, mem, 1, 0, 0);

    DIR *dir = opendir(folder);
    struct dirent *entry;
    struct stat st;
    char path[4096];
    if (dir) {
        while ((entry = readdir(dir)) != NULL) {
            if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) continue;
            snprintf(path, sizeof(path), "%s/%s", folder, entry->d_name);
            stat(path, &st);
            if (S_ISREG(st.st_mode) && is_text_file(path))
                preview_file(path, mem);
        }
        closedir(dir);
    }

    fclose(mem);

    printf("%s\n", entire);
    copy_to_clipboard(entire);
    free(entire);
    return 0;
}
