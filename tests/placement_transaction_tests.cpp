#include "PlacementTransaction.hpp"

#include <cstdlib>
#include <iostream>
#include <vector>

#define CHECK(condition) do { if (!(condition)) { \
    std::cerr << __FILE__ << ':' << __LINE__ << ": CHECK failed: " \
              << #condition << '\\n'; std::exit(EXIT_FAILURE); \
} } while (false)

int main() {
    using namespace geodecor;
    const PlacementRecord converted{1, 700, 120.5, 45.0};
    CHECK(validPlacement(converted));
    CHECK(!validPlacement({0, 700, 0.0, 0.0}));
    CHECK(!validPlacement({1, -1, 0.0, 0.0}));

    std::vector<PlacementRecord> existing{{2, 4, 30.0, 30.0}};
    const PlacementRect gameplay{0.0, 0.0, 30.0, 30.0};
    CHECK(!isSafePlacement({3, 700, 15.0, 15.0},
        {0.0, 0.0, 20.0, 20.0}, {gameplay}, existing));
    CHECK(isSafePlacement(converted, {110.0, 35.0, 130.0, 55.0},
        {gameplay}, existing));
    CHECK(isDuplicatePlacement({5, 4, 30.005, 30.0}, existing));
    CHECK(!isDuplicatePlacement({5, 4, 31.0, 30.0}, existing));

    PlacementTransaction transaction;
    CHECK(transaction.record({10, 700, 120.5, 45.0}));
    CHECK(!transaction.record({11, 700, 120.5, 45.0}));
    CHECK(transaction.size() == 1);
    const auto removed = transaction.takeForUndo();
    CHECK(removed.size() == 1);
    CHECK(removed[0].token == 10);
    CHECK(transaction.empty());
    CHECK(transaction.takeForUndo().empty());

    std::cout << "GeoDecor placement tests passed\\n";
    return 0;
}