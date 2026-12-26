#include "Index.h"
#include "cli.h"
#include <filesystem>

int main(int argc, char** argv) {
    return run(argc == 3, "index_builder LIST INDEX", [&] {
        List list(argv[1]);
        if (std::filesystem::exists(argv[2]) && std::filesystem::equivalent(argv[1], argv[2]))
            throw std::invalid_argument("Для индекса нужен отдельный файл");
        Index index(&list);
        index.serialize(argv[2]);
    });
}
