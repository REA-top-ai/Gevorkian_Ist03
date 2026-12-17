#pragma once

// The default object owns the chain. Its head points to the first data node.
class List {
public:
    List() = default;
    explicit List(const char* path);
    ~List();
    List(const List&) = delete;
    List& operator=(const List&) = delete;

    List *next = nullptr, *previous = nullptr;
    int value = 0;

private:
    List* owner = this;
    int count = 0;
    List *first = nullptr, *last = nullptr;
    List(List* list, int number);

public:
    // All nodes share the owner's endpoints.
    List*& head = first;
    List*& tail = last;
    void add(int number);
    void remove(List* node);
    int size() const { return owner->count; }
    void serialize(const char* path) const;
};
