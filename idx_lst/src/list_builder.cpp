#include "List.h"
#include "cli.h"

int main(int argc, char** argv) {
    return run(argc >= 2, "list_builder FILE [NUMBER ...]", [&] {
        List list;
        for (int i = 2; i < argc; ++i) list.add(integer(argv[i]));
        list.serialize(argv[1]);
    });
}
