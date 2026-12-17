#include "List.h"
#include <fstream>
#include <limits>
#include <stdexcept>

static_assert(sizeof(int) == 4);

List::List(List* list, int number)
    : value(number), owner(list), head(list->head), tail(list->tail) {}

List::List(const char* path) : List() {
    std::ifstream input(path, std::ios::binary);
    if (!input) throw std::runtime_error("Не удалось открыть список");
    int number;
    while (input.read(reinterpret_cast<char*>(&number), sizeof number))
        add(number);
    if (!input.eof() || input.gcount() != 0)
        throw std::runtime_error("Ошибка чтения списка");
}

List::~List() {
    if (owner == this)
        while (head) remove(head);
}

void List::add(int number) {
    if (size() == std::numeric_limits<int>::max())
        throw std::length_error("Список слишком длинный");
    auto* node = new List(owner, number);
    node->previous = tail;
    if (tail) tail->next = node;
    else head = node;
    tail = node;
    ++owner->count;
}

void List::remove(List* node) {
    if (!node || node == owner || node->owner != owner)
        throw std::invalid_argument("Неверный элемент списка");
    if (node->previous) node->previous->next = node->next;
    else head = node->next;
    if (node->next) node->next->previous = node->previous;
    else tail = node->previous;
    --owner->count;
    delete node;
}

void List::serialize(const char* path) const {
    std::ofstream output;
    output.exceptions(std::ios::failbit | std::ios::badbit);
    output.open(path, std::ios::binary);
    for (auto* p = head; p; p = p->next)
        output.write(reinterpret_cast<const char*>(&p->value), sizeof p->value);
    output.close();
}
