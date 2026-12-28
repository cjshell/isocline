/*
  cpp_repl.cpp

  C++17 consumer linking against isocline::isocline with an RAII deleter for
  buffers returned by ic_readline_with_status().
  MIT License -- see LICENSE.
*/

#include <isocline.h>

#include <iostream>
#include <memory>
#include <string>

namespace {

struct IcDeleter {
    void operator()(char* ptr) const noexcept {
        ic_free(ptr);
    }
};

using IcString = std::unique_ptr<char, IcDeleter>;

}  // namespace

int main() {
    ic_set_history(nullptr, 100);
    ic_println("C++17 REPL. Type [bold]exit[/] or press Ctrl+D to quit.");

    for (;;) {
        ic_readline_result_t result = ic_readline_with_status("cpp", nullptr, nullptr);
        IcString owned(result.input);

        if (result.disposition == IC_READLINE_DISPOSITION_SUBMIT && owned) {
            std::string line(owned.get());
            if (line == "exit") {
                return 0;
            }
            std::cout << line << '\n';
            continue;
        }

        if (result.disposition == IC_READLINE_DISPOSITION_INTERRUPT) {
            continue;
        }
        if (result.disposition == IC_READLINE_DISPOSITION_EOF) {
            return 0;
        }
        return 1;
    }
}
