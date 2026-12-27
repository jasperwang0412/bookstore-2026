#include <iostream>
#include "bookstore.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    Bookstore app;
    app.run();
    return 0;
}