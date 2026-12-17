#include "Index.h"
#include "cli.h"

int main(int argc, char** argv) {
    return run(argc == 4, "index_search LIST INDEX NUMBER", [&] {
        int number = integer(argv[3]);
        List list(argv[1]);
        Index index(argv[2], &list);
        auto* result = index.search(number);
        if (!result->first) throw std::runtime_error("Список пуст");
        std::cout << result->first->value;
        if (result->second) std::cout << ' ' << result->second->value;
        std::cout << '\n';
    });
}
