#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_NOTES 100
#define MAX_TEXT 512
#define MAX_TITLE 128
#define MAX_TAGS 64
#define DB_FILE "notes.dat"
#define ANSI_RED "\x1b[31m"
#define ANSI_GREEN "\x1b[32m"
#define ANSI_BLUE "\x1b[34m"
#define ANSI_RESET "\x1b[0m"

typedef struct {
    int id;
    char title[MAX_TITLE];
    char text[MAX_TEXT];
    char tags[MAX_TAGS];
    time_t timestamp;
} Note;

Note notes[MAX_NOTES];
int note_count = 0;

void xor_crypt(char *data, int len, const char *key) {
    int key_len = strlen(key);
    for (int i = 0; i < len; i++) {
        data[i] ^= key[i % key_len];
    }
}

void load_notes(const char *password) {
    FILE *f = fopen(DB_FILE, "rb");
    if (!f) return;
    fread(&note_count, sizeof(int), 1, f);
    fread(notes, sizeof(Note), note_count, f);
    fclose(f);
    xor_crypt((char*)notes, sizeof(Note) * note_count, password);
}

void save_notes(const char *password) {
    Note temp[MAX_NOTES];
    memcpy(temp, notes, sizeof(Note) * note_count);
    xor_crypt((char*)temp, sizeof(Note) * note_count, password);
    FILE *f = fopen(DB_FILE, "wb");
    fwrite(&note_count, sizeof(int), 1, f);
    fwrite(temp, sizeof(Note), note_count, f);
    fclose(f);
}

char* smart_date(time_t t) {
    static char buf[32];
    time_t now = time(NULL);
    int diff = (now - t) / 3600;
    if (diff < 1) strcpy(buf, "только что");
    else if (diff < 24) strcpy(buf, "сегодня");
    else if (diff < 48) strcpy(buf, "вчера");
    else if (diff < 168) strcpy(buf, "недавно");
    else strftime(buf, 32, "%d.%m.%Y", localtime(&t));
    return buf;
}

void highlight_search(const char *text, const char *query, const char *color) {
    char *pos = strcasestr(text, query);
    if (pos) {
        int offset = pos - text;
        printf("%.*s%s%.*s%s%s", offset, text, color, (int)strlen(query), pos, ANSI_RESET, pos + strlen(query));
    } else {
        printf("%s", text);
    }
}

void add_note(const char *title, const char *text, const char *tags) {
    if (note_count >= MAX_NOTES) {
        printf("Достигнут лимит заметок\n");
        return;
    }
    Note *n = &notes[note_count];
    n->id = note_count + 1;
    strncpy(n->title, title, MAX_TITLE - 1);
    strncpy(n->text, text, MAX_TEXT - 1);
    strncpy(n->tags, tags, MAX_TAGS - 1);
    n->timestamp = time(NULL);
    note_count++;
    printf("Заметка #%d создана\n", n->id);
}

void list_notes() {
    if (note_count == 0) {
        printf("Нет заметок\n");
        return;
    }
    printf("\n╔════════════════════════════════════════════════════════╗\n");
    for (int i = 0; i < note_count; i++) {
        printf("║ #%-3d │ %-30s │ %-12s ║\n", notes[i].id, notes[i].title, smart_date(notes[i].timestamp));
        if (strlen(notes[i].tags) > 0) {
            printf("║      │ теги: %-40s ║\n", notes[i].tags);
        }
    }
    printf("╚════════════════════════════════════════════════════════╝\n");
}

void view_note(int id) {
    for (int i = 0; i < note_count; i++) {
        if (notes[i].id == id) {
            printf("\n┌─ Заметка #%d ─────────────────────────────────────────\n", id);
            printf("│ Заголовок: %s\n", notes[i].title);
            printf("│ Дата: %s\n", smart_date(notes[i].timestamp));
            printf("│ Теги: %s\n", notes[i].tags);
            printf("├───────────────────────────────────────────────────────\n");
            printf("│ %s\n", notes[i].text);
            printf("└───────────────────────────────────────────────────────\n");
            return;
        }
    }
    printf("Заметка не найдена\n");
}

void search_notes(const char *query) {
    int found = 0;
    printf("\nПоиск: '%s'\n", query);
    printf("─────────────────────────────────────────────────────────\n");
    for (int i = 0; i < note_count; i++) {
        int match = 0;
        if (strcasestr(notes[i].title, query) || strcasestr(notes[i].text, query) || strcasestr(notes[i].tags, query)) {
            match = 1;
            found++;
            printf("\n#%d │ ", notes[i].id);
            highlight_search(notes[i].title, query, ANSI_RED);
            printf(" │ %s\n", smart_date(notes[i].timestamp));
            if (strcasestr(notes[i].tags, query)) {
                printf("    теги: ");
                highlight_search(notes[i].tags, query, ANSI_BLUE);
                printf("\n");
            }
            if (strcasestr(notes[i].text, query)) {
                printf("    ");
                highlight_search(notes[i].text, query, ANSI_GREEN);
                printf("\n");
            }
        }
    }
    printf("─────────────────────────────────────────────────────────\n");
    printf("Найдено: %d\n", found);
}

void delete_note(int id) {
    for (int i = 0; i < note_count; i++) {
        if (notes[i].id == id) {
            for (int j = i; j < note_count - 1; j++) {
                notes[j] = notes[j + 1];
            }
            note_count--;
            printf("Заметка #%d удалена\n", id);
            return;
        }
    }
    printf("Заметка не найдена\n");
}

void print_usage() {
    printf("Утилита управления зашифрованными заметками\n\n");
    printf("Использование:\n");
    printf("  ./notes <пароль> add <заголовок> <текст> [теги]\n");
    printf("  ./notes <пароль> list\n");
    printf("  ./notes <пароль> view <id>\n");
    printf("  ./notes <пароль> search <запрос>\n");
    printf("  ./notes <пароль> delete <id>\n\n");
    printf("Примеры:\n");
    printf("  ./notes mypass add \"Идея\" \"Создать библиотеку для работы с JSON\" \"разработка,C\"\n");
    printf("  ./notes mypass search JSON\n");
    printf("  ./notes mypass list\n");
}

int main(int argc, char *argv[]) {
    if (argc < 3) {
        print_usage();
        return 1;
    }

    char *password = argv[1];
    char *command = argv[2];

    load_notes(password);

    if (strcmp(command, "add") == 0 && argc >= 5) {
        char *title = argv[3];
        char *text = argv[4];
        char *tags = argc > 5 ? argv[5] : "";
        add_note(title, text, tags);
        save_notes(password);
    } else if (strcmp(command, "list") == 0) {
        list_notes();
    } else if (strcmp(command, "view") == 0 && argc >= 4) {
        view_note(atoi(argv[3]));
    } else if (strcmp(command, "search") == 0 && argc >= 4) {
        search_notes(argv[3]);
    } else if (strcmp(command, "delete") == 0 && argc >= 4) {
        delete_note(atoi(argv[3]));
        save_notes(password);
    } else {
        print_usage();
        return 1;
    }

    return 0;
}
