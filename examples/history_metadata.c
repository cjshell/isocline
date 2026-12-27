/*
  history_metadata.c

  Persistent history with metadata, directory scoping, fuzzy sort order, and
  read-only visitor traversal.
  MIT License -- see LICENSE.
*/

#include <isocline.h>

#include <stdio.h>
#include <string.h>

static bool print_record(const ic_history_record_view_t* record, void* arg) {
    size_t* count = (size_t*)arg;
    (*count)++;
    printf("%zu. %s [cwd=%s, code=%s]\n", *count, record->command != NULL ? record->command : "",
           record->cwd != NULL ? record->cwd : "-", record->code != NULL ? record->code : "-");
    return true;
}

int main(int argc, char** argv) {
    const char* history_path = argc > 1 ? argv[1] : NULL;

    ic_set_history_file_limit(500);
    ic_set_history(history_path, 200);
    ic_enable_history_auto_add(false);
    ic_set_history_search_sort(IC_HISTORY_SEARCH_SORT_RECENT, NULL);

    const ic_history_metadata_t meta_build[] = {
        {"cwd", "/workspace/app"},
        {"code", "0"},
        {"timestamp", "0"},
        {"frequency", "0"},
    };
    const ic_history_metadata_t meta_test[] = {
        {"cwd", "/workspace/lib"},
        {"code", "0"},
        {"timestamp", "0"},
        {"frequency", "0"},
    };

    ic_history_add_with_metadata("cmake --build build", meta_build, 4);
    ic_history_add_with_metadata("ctest --test-dir build", meta_test, 4);

    size_t count = 0;
    ic_println("[bold]Recorded history entries:[/]");
    ic_history_visit_entries(&print_record, &count, true);

    ic_set_history_directory("/workspace/app");
    ic_enable_history_directory(true);
    printf("Scoped match /workspace/app: %s\n",
           ic_history_matches_directory("/workspace/app") ? "yes" : "no");
    printf("Scoped match /workspace/lib: %s\n",
           ic_history_matches_directory("/workspace/lib") ? "yes" : "no");
    return 0;
}
