/*
  test_cpp_consumer.cpp

  Verify strict C++17 compatibility for both the built Isocline library and
  the isolated single-header C object.
  MIT License -- see LICENSE.
*/

#include "isocline.h"
#include "isocline.h"  // Repeated includes must be safe in C++.

#include <cstdio>
#include <cstring>
#include <memory>
#include <string>

namespace {

struct IcDeleter {
    void operator()(char* ptr) const noexcept {
        ic_free(ptr);
    }
};

using IcString = std::unique_ptr<char, IcDeleter>;

bool check(bool condition, const char* expr, int line) {
    if (!condition) {
        std::fprintf(stderr, "line %d: %s failed\n", line, expr);
        return false;
    }
    return true;
}

#define CHECK(cond)                            \
    do {                                       \
        if (!check((cond), #cond, __LINE__)) { \
            return 1;                          \
        }                                      \
    } while (0)

}  // namespace

int main() {
    CHECK(IC_VERSION >= 104);
    CHECK(std::strcmp(ic_readline_disposition_name(IC_READLINE_DISPOSITION_SUBMIT), "submit") == 0);
    CHECK(std::strcmp(ic_readline_disposition_name(IC_READLINE_DISPOSITION_EOF), "eof") == 0);

    // Verify strongly-typed enum width under C++.
    static_assert(sizeof(ic_key_action_t) == 1, "ic_key_action_t must be 1 byte");
    ic_keycode_t key = 0;
    ic_key_action_t action = IC_KEY_ACTION_NONE;
    CHECK(ic_parse_key_spec("ctrl+k", &key));
    CHECK(ic_bind_key(key, IC_KEY_ACTION_COMMAND_PALETTE));
    CHECK(ic_get_key_binding(key, &action) && action == IC_KEY_ACTION_COMMAND_PALETTE);
    ic_reset_key_bindings();

    IcString escaped(ic_escape_bbcode("[cpp]\\test"));
    CHECK(escaped != nullptr);
    CHECK(std::string(escaped.get()) == "\\[cpp]\\\\test");

    const char* duplicated = ic_strdup("isocline-cpp");
    CHECK(duplicated != nullptr);
    CHECK(std::string(duplicated) == "isocline-cpp");
    ic_free(const_cast<char*>(duplicated));

    CHECK(ic_get_buffer() == nullptr);
    CHECK(!ic_set_buffer("inactive"));
    return 0;
}
