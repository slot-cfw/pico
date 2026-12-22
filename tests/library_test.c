#include "check.h"
#include "library.h"

static void cleans_titles(void)
{
    char out[64];
    clean_title("Pokemon - Emerald Version (USA, Europe)", out, sizeof out);
    CHECK(strcmp(out, "Pokemon Emerald Version") == 0);
    clean_title("(Prototype)", out, sizeof out);
    CHECK(strcmp(out, "(Prototype)") == 0);
    char tiny[4];
    clean_title("Tetris", tiny, sizeof tiny);
    CHECK(strcmp(tiny, "Tet") == 0);
}

static void finds_games_per_system(void)
{
    const char *root = temp_root();
    put_text(root, "Games/NDS/b.nds", "");
    put_text(root, "Games/NDS/A.NDS", "");
    put_text(root, "Games/GB/x.gbc", "");
    put_text(root, "Games/GBC/y.gb", "");
    put_text(root, "Games/GBA/z.gba", "");
    library_t library;
    CHECK(library_scan(&library, root));
    CHECK(library.count == 5);
    const char *stems[] = { "A", "b", "z", "y", "x" };
    system_id_t systems[] = { SYSTEM_NDS, SYSTEM_NDS, SYSTEM_GBA, SYSTEM_GBC, SYSTEM_GB };
    for (int i = 0; i < 5; i++)
    {
        CHECK(strcmp(library.games[i].stem, stems[i]) == 0);
        CHECK(library.games[i].system == systems[i]);
    }
    CHECK(library.first[SYSTEM_NDS] == 0 && library.size[SYSTEM_NDS] == 2);
    CHECK(library.first[SYSTEM_GBA] == 2 && library.size[SYSTEM_GBA] == 1);
    CHECK(library.first[SYSTEM_GB] == 4 && library.size[SYSTEM_GB] == 1);
    CHECK(strcmp(library.games[0].path, in_root(root, "Games/NDS/A.NDS")) == 0);
    library_free(&library);
    remove_tree(root);
}

static void skips_what_is_not_a_game(void)
{
    const char *root = temp_root();
    put_text(root, "Games/NDS/._a.nds", "");
    put_text(root, "Games/NDS/a.sav", "");
    put_text(root, "Games/NDS/.nds", "");
    put_text(root, "Games/GBA/a.nds", "");
    put_text(root, "Games/GB/dir.gb/inside.txt", "");
    library_t library;
    CHECK(library_scan(&library, root));
    CHECK(library.count == 0);
    library_free(&library);
    remove_tree(root);
}

static void sorts_like_slot(void)
{
    const char *root = temp_root();
    const char *order[] = { "1942", "Advance", "zelda", "!bang" };
    put_text(root, "Games/GB/zelda.gb", "");
    put_text(root, "Games/GB/Advance.gb", "");
    put_text(root, "Games/GB/1942.gb", "");
    put_text(root, "Games/GB/!bang.gb", "");
    library_t library;
    CHECK(library_scan(&library, root));
    CHECK(library.count == 4);
    for (int i = 0; i < 4; i++)
        CHECK(strcmp(library.games[i].stem, order[i]) == 0);
    library_free(&library);
    remove_tree(root);
}

static void tells_twins_apart(void)
{
    const char *root = temp_root();
    put_text(root, "Games/GB/Tetris (USA).gb", "");
    put_text(root, "Games/GB/Tetris (Japan).gb", "");
    put_text(root, "Games/GBC/Tetris (World).gbc", "");
    library_t library;
    CHECK(library_scan(&library, root));
    CHECK(library.count == 3);
    CHECK(strcmp(library.games[0].title, "Tetris") == 0);
    CHECK(strcmp(library.games[1].title, "Tetris (Japan)") == 0);
    CHECK(strcmp(library.games[2].title, "Tetris (USA)") == 0);
    library_free(&library);
    remove_tree(root);
}

static void keeps_names_byte_for_byte(void)
{
    const char *root = temp_root();
    put_text(root, "Games/GB/Pok\xc3\xa9mon.gb", "");
    put_text(root, "Games/GBA/Poke\xcc\x81mon.gba", "");
    put_text(root, "Games/GB/\xe3\x82\xbc\xe3\x83\xab\xe3\x83\x80.gb", "");
    library_t library;
    CHECK(library_scan(&library, root));
    CHECK(library.count == 3);
    CHECK(strcmp(library.games[0].stem, "Poke\xcc\x81mon") == 0);
    for (int i = 0; i < 3; i++)
    {
        FILE *file = fopen(library.games[i].path, "rb");
        CHECK(file);
        fclose(file);
    }
    library_free(&library);
    remove_tree(root);
}

static void handles_two_thousand_games(void)
{
    const char *root = temp_root();
    for (int i = 0; i < 2000; i++)
    {
        char name[96];
        snprintf(name, sizeof(name), "Games/GBA/%04d A Fairly Usual Game Name (USA, Europe).gba", (i * 7) % 2000);
        put_text(root, name, "");
    }
    library_t library;
    CHECK(library_scan(&library, root));
    CHECK(library.count == 2000);
    for (int i = 0; i < 2000; i++)
        CHECK(atoi(library.games[i].stem) == i);
    CHECK(library_bytes(&library) <= 512 * 1024);
    library_free(&library);
    remove_tree(root);
}

static void missing_folders_are_empty(void)
{
    const char *root = temp_root();
    library_t library;
    CHECK(library_scan(&library, root));
    CHECK(library.count == 0);
    library_free(&library);
    remove_tree(root);
}

int main(void)
{
    cleans_titles();
    finds_games_per_system();
    skips_what_is_not_a_game();
    sorts_like_slot();
    tells_twins_apart();
    keeps_names_byte_for_byte();
    handles_two_thousand_games();
    missing_folders_are_empty();
    return 0;
}
