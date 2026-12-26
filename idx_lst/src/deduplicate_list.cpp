#include "List.h"
#include "cli.h"
#include <unordered_set>

int main(int argc, char** argv) {
    return run(argc == 2, "deduplicate_list LIST", [&] {
        List list(argv[1]);
        std::unordered_set<int> seen;
        for (auto* p = list.head; p;) {
            auto* next = p->next;
            if (!seen.insert(p->value).second) list.remove(p);
            p = next;
        }
        list.serialize(argv[1]);
    });
}
