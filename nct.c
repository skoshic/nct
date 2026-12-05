#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>
#include <pwd.h>

#define EDITOR_FILE "/etc/nixos/configuration.nix"

static char editor[256] = "nano";
static char su[256] = "sudo";
static int flakes = 0;

static char *xstrdup(const char *s)
{
    char *r = strdup(s);
    if (!r) {
        fprintf(stderr, "nct: out of memory\n");
        exit(1);
    }
    return r;
}

static void trim(char *s)
{
    size_t len = strlen(s);
    while (len && (s[len - 1] == '\n' || s[len - 1] == '\r' ||
                   s[len - 1] == ' '  || s[len - 1] == '\t'))
        s[--len] = 0;
    char *start = s;
    while (*start == ' ' || *start == '\t') start++;
    if (start != s) memmove(s, start, strlen(start) + 1);
}

static void read_line(char *buf, size_t size)
{
    if (!fgets(buf, (int)size, stdin)) buf[0] = 0;
    trim(buf);
}

static const char *home_dir(void)
{
    const char *home = getenv("HOME");
    if (home && home[0]) return home;
    struct passwd *pw = getpwuid(getuid());
    if (pw && pw->pw_dir && pw->pw_dir[0]) return pw->pw_dir;
    return "/";
}

static char *shell_quote(const char *s)
{
    size_t need = 3;
    for (const char *p = s; *p; p++)
        need += (*p == '\'') ? 4 : 1;

    char *out = malloc(need);
    if (!out) {
        fprintf(stderr, "nct: out of memory\n");
        exit(1);
    }
    char *o = out;
    *o++ = '\'';
    for (const char *p = s; *p; p++) {
        if (*p == '\'') {
            memcpy(o, "'\\''", 4);
            o += 4;
        } else {
            *o++ = *p;
        }
    }
    *o++ = '\'';
    *o = 0;
    return out;
}

static int append_arg(char *buf, size_t size, size_t *len, const char *arg)
{
    char *quoted = shell_quote(arg);
    int n = snprintf(buf + *len, size - *len, " %s", quoted);
    free(quoted);
    if (n < 0 || (size_t)n >= size - *len) {
        fprintf(stderr, "nct: command too long\n");
        return -1;
    }
    *len += (size_t)n;
    return 0;
}

static const char *su_command(void)
{
    if (su[0] && strcmp(su, "custom")) return su;
    return "sudo";
}

static char *config_path(void)
{
    const char *env = getenv("NCT_CONFIG");
    if (env && env[0]) return xstrdup(env);
    const char *xdg = getenv("XDG_CONFIG_HOME");
    char path[1024];
    if (xdg && xdg[0])
        snprintf(path, sizeof path, "%s/nct/config", xdg);
    else
        snprintf(path, sizeof path, "%s/.config/nct/config", home_dir());
    return xstrdup(path);
}

static void load_settings(void)
{
    char *path = config_path();
    FILE *f = fopen(path, "r");
    free(path);
    if (!f) return;

    char line[1024];
    char legacy_editor[256] = "";
    char legacy_su[256] = "";
    while (fgets(line, sizeof line, f)) {
        trim(line);
        if (!line[0] || line[0] == '#') continue;
        char *eq = strchr(line, '=');
        if (!eq) continue;
        *eq = 0;
        char *key = line;
        char *val = eq + 1;
        if (!strcmp(key, "editor")) snprintf(editor, sizeof editor, "%s", val);
        else if (!strcmp(key, "custom_editor")) snprintf(legacy_editor, sizeof legacy_editor, "%s", val);
        else if (!strcmp(key, "su")) snprintf(su, sizeof su, "%s", val);
        else if (!strcmp(key, "custom_su")) snprintf(legacy_su, sizeof legacy_su, "%s", val);
        else if (!strcmp(key, "flakes"))
            flakes = !strcasecmp(val, "yes") || !strcasecmp(val, "on") ||
                     !strcasecmp(val, "true") || atoi(val);
    }
    fclose(f);

    /* migrate old split custom_editor/custom_su keys */
    if (!strcmp(editor, "custom") && legacy_editor[0])
        snprintf(editor, sizeof editor, "%s", legacy_editor);
    if (!strcmp(su, "custom") && legacy_su[0])
        snprintf(su, sizeof su, "%s", legacy_su);
}

static void save_settings(void)
{
    char *path = config_path();
    char dir[1024];
    snprintf(dir, sizeof dir, "%s", path);
    char *slash = strrchr(dir, '/');
    if (slash) {
        *slash = 0;
        char *quoted = shell_quote(dir);
        char mkdir_cmd[2048];
        snprintf(mkdir_cmd, sizeof mkdir_cmd, "mkdir -p %s", quoted);
        free(quoted);
        if (system(mkdir_cmd) != 0)
            fprintf(stderr, "nct: warning: could not create %s\n", dir);
    }
    FILE *f = fopen(path, "w");
    if (!f) {
        fprintf(stderr, "nct: cannot write settings file %s\n", path);
        free(path);
        return;
    }
    fprintf(f, "editor=%s\n", editor);
    fprintf(f, "su=%s\n", su);
    fprintf(f, "flakes=%s\n", flakes ? "yes" : "no");
    fclose(f);
    free(path);
}

static void print_desc(void)
{
    printf("nct: NixOS Command Tool\n");
    printf("\n");
    printf("  Name:    NixOS Command Tool (nct)\n");
    printf("  Author:  @skoshic\n");
    printf("  Purpose: for lazy nix users\n");
    printf("\n");
    printf("A small C wrapper for the NixOS commands my lazy ahh doesn't want to remember: edit your config, open a temp shell with some packages,\n");
    printf("search nixpkgs, upgrade the whole system!\n");
    printf("\n");
    printf("Run 'nct help' to see the commands.\n");
}

static void print_help(void)
{
    printf("nct: NixOS Command Tool\n");
    printf("\n");
    printf("  h, help     Print this help\n");
    printf("  d, desc     Describe nct (name, author, purpose)\n");
    printf("  e, edit     Open /etc/nixos/configuration.nix with your editor\n");
    printf("                 (nano/nvim/custom, sudo/doas/custom, configured via settings)\n");
    printf("  sh, shell   Open a shell with the given packages\n");
    printf("                 (nix-shell -p <pkgs...> / nix shell nixpkgs#<pkgs...>)\n");
    printf("  s, search   Search nixpkgs packages\n");
    printf("                 (nix-env -qaP <query> / nix search nixpkgs <query>)\n");
    printf("  u, upgrade  Upgrade the system\n");
    printf("                 (nixos-rebuild dry-build --upgrade -> Y/n -> nixos-rebuild switch)\n");
    printf("  (none)       Open settings (editor, su/doas, flakes, ...)\n");
    printf("\n");
    printf("Examples:\n");
    printf("  nct e            # edit /etc/nixos/configuration.nix\n");
    printf("  nct sh firefox git\n");
    printf("  nct s firefox    # search for firefox\n");
    printf("  nct u            # upgrade system\n");
}

static int do_edit(void)
{
    const char *ed = editor[0] ? editor : "nano";
    if (!strcmp(ed, "custom")) ed = "nano";

    char *file = shell_quote(EDITOR_FILE);
    char cmd[2048];
    snprintf(cmd, sizeof cmd, "%s %s %s", su_command(), ed, file);
    free(file);

    return system(cmd) == 0 ? 0 : 1;
}

static int do_shell(int nargs, char **argv)
{
    if (nargs < 1) {
        fprintf(stderr, "nct: shell: no packages specified\n");
        fprintf(stderr, "usage: nct shell <package>...\n");
        return 1;
    }

    char cmd[4096];
    int n = snprintf(cmd, sizeof cmd, "%s", flakes ? "nix shell" : "nix-shell -p");
    if (n < 0 || (size_t)n >= sizeof cmd) return 1;
    size_t len = (size_t)n;

    for (int i = 0; i < nargs; i++) {
        if (flakes) {
            char attr[512];
            snprintf(attr, sizeof attr, "nixpkgs#%s", argv[i]);
            if (append_arg(cmd, sizeof cmd, &len, attr) < 0) return 1;
        } else {
            if (append_arg(cmd, sizeof cmd, &len, argv[i]) < 0) return 1;
        }
    }

    return system(cmd) == 0 ? 0 : 1;
}

static int do_search(int nargs, char **argv)
{
    char query[512] = "";
    size_t qlen = 0;
    for (int i = 0; i < nargs; i++) {
        int n = snprintf(query + qlen, sizeof query - qlen, i ? " %s" : "%s", argv[i]);
        if (n < 0 || (size_t)n >= sizeof query - qlen) break;
        qlen += (size_t)n;
    }
    if (!qlen) snprintf(query, sizeof query, "*");

    char cache[1024];
    snprintf(cache, sizeof cache, "%s/.cache/nct-nix", home_dir());
    char *qcache = shell_quote(cache);
    char *qquery = shell_quote(query);

    char cmd[2048];
    snprintf(cmd, sizeof cmd,
             "env XDG_CACHE_HOME=%s nix --extra-experimental-features 'nix-command flakes' search nixpkgs %s 2>/dev/null",
             qcache, qquery);
    free(qcache);
    free(qquery);

    return system(cmd) == 0 ? 0 : 1;
}

static int do_upgrade(void)
{
    char dry[2048], sw[2048];
    const char *suc = su_command();

    if (flakes) {
        if (system("nix flake update") != 0) {
            fprintf(stderr, "nct: nix flake update failed\n");
            return 1;
        }
        char host[256] = "";
        if (gethostname(host, sizeof host) != 0) host[0] = 0;
        char flake[512];
        snprintf(flake, sizeof flake, "/etc/nixos#%s", host);
        char *qflake = shell_quote(flake);
        snprintf(dry, sizeof dry, "%s nixos-rebuild dry-build --flake %s", suc, qflake);
        snprintf(sw, sizeof sw, "%s nixos-rebuild switch --flake %s", suc, qflake);
        free(qflake);
    } else {
        snprintf(dry, sizeof dry, "%s nixos-rebuild dry-build --upgrade", suc);
        snprintf(sw, sizeof sw, "%s nixos-rebuild switch", suc);
    }

    printf("nct: running: %s\n", dry);
    fflush(stdout);
    if (system(dry) != 0) {
        fprintf(stderr, "nct: dry-build failed\n");
        return 1;
    }

    printf("nct: continue with switch? [y/N] ");
    fflush(stdout);
    char answer[64];
    read_line(answer, sizeof answer);
    if (answer[0] == 'y' || answer[0] == 'Y') {
        printf("nct: running: %s\n", sw);
        fflush(stdout);
        return system(sw) == 0 ? 0 : 1;
    }
    return 0;
}

static void open_settings(void)
{
    int running = 1;
    while (running) {
        printf("=== nct settings ===\n");
        printf("  editor: %s%s\n", editor,
               strcmp(editor, "nano") && strcmp(editor, "nvim") ? " (custom)" : "");
        printf("  su:     %s%s\n", su,
               strcmp(su, "doas") && strcmp(su, "sudo") ? " (custom)" : "");
        printf("  flakes: %s\n", flakes ? "on" : "off");
        printf("\n");
        printf("  1) Set editor (nano, nvim, custom)\n");
        printf("  2) Set privilege escalation (doas, sudo, custom)\n");
        printf("  3) Use flakes for nix commands (yes/no)\n");
        printf("  4) Done\n");
        printf("  Select: ");
        fflush(stdout);

        char buf[256];
        read_line(buf, sizeof buf);
        int choice = atoi(buf);

        switch (choice) {
        case 1: {
            char v[256];
            printf("Editor (nano, nvim, custom): ");
            fflush(stdout);
            read_line(v, sizeof v);
            if (!strcmp(v, "custom")) {
                printf("Custom editor command: ");
                fflush(stdout);
                read_line(editor, sizeof editor);
            } else {
                snprintf(editor, sizeof editor, "%s", v);
            }
            break;
        }
        case 2: {
            char v[256];
            printf("Su (doas, sudo, custom): ");
            fflush(stdout);
            read_line(v, sizeof v);
            if (!strcmp(v, "custom")) {
                printf("Custom su/doas command: ");
                fflush(stdout);
                read_line(su, sizeof su);
            } else {
                snprintf(su, sizeof su, "%s", v);
            }
            break;
        }
        case 3: {
            char v[64];
            printf("Use flakes for nix commands? (yes/no): ");
            fflush(stdout);
            read_line(v, sizeof v);
            if (!strcasecmp(v, "on") || !strcasecmp(v, "true") || !strcasecmp(v, "1") || !strcasecmp(v, "yes"))
                flakes = 1;
            else
                flakes = 0;
            break;
        }
        case 4:
            save_settings();
            running = 0;
            break;
        default:
            break;
        }
    }
}

int main(int argc, char **argv)
{
    load_settings();

    if (argc < 2) {
        open_settings();
        return 0;
    }

    const char *cmd = argv[1];

    if (strcmp(cmd, "h") == 0 || strcmp(cmd, "help") == 0) {
        print_help();
        return 0;
    }
    if (strcmp(cmd, "d") == 0 || strcmp(cmd, "desc") == 0) {
        print_desc();
        return 0;
    }
    if (strcmp(cmd, "e") == 0 || strcmp(cmd, "edit") == 0) {
        return do_edit();
    }
    if (strcmp(cmd, "sh") == 0 || strcmp(cmd, "shell") == 0) {
        return do_shell(argc - 2, argv + 2);
    }
    if (strcmp(cmd, "s") == 0 || strcmp(cmd, "search") == 0) {
        return do_search(argc - 2, argv + 2);
    }
    if (strcmp(cmd, "u") == 0 || strcmp(cmd, "upgrade") == 0) {
        return do_upgrade();
    }

    fprintf(stderr, "nct: unknown command '%s'\n", cmd);
    print_help();
    return 1;
}
