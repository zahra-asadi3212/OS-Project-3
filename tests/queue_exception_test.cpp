#include "bounded_queue.hpp"

#include <iostream>
#include <stdexcept>

struct TestItem {

    int value = 0;

    static inline bool fail_copy = false;

    TestItem() = default;

    explicit TestItem(int v)
        : value(v) {}

    TestItem(const TestItem& other) {

        if (fail_copy) {

            throw std::runtime_error(
                "Simulated copy failure"
            );
        }

        value = other.value;
    }

    TestItem& operator=(const TestItem& other) {

        if (fail_copy) {

            throw std::runtime_error(
                "Simulated assignment failure"
            );
        }

        value = other.value;

        return *this;
    }
};


template <typename Function>
void expect_exception(Function function) {

    try {

        function();

    } catch (const std::runtime_error&) {

        return;
    }

    throw std::logic_error(
        "Expected exception did not occur"
    );
}


void require(bool condition) {

    if (!condition) {

        throw std::logic_error(
            "Queue invariant violated"
        );
    }
}


int main() {

    BoundedQueue<TestItem> queue(1);

    TestItem item(42);

    // Test 1: Copy failure during push.

    TestItem::fail_copy = true;

    expect_exception([&]() {

        queue.push(item);
    });

    TestItem::fail_copy = false;

    require(queue.size() == 0);

    queue.push(item);

    require(queue.pop().value == 42);

    std::cout
        << "Push copy failure: PASS\n";


    // Test 2: Callback failure after insertion.

    expect_exception([&]() {

        queue.push(
            item,
            [](const TestItem&, std::size_t) {

                throw std::runtime_error(
                    "Simulated callback failure"
                );
            }
        );
    });

    require(queue.size() == 1);

    require(queue.pop().value == 42);

    std::cout
        << "Push callback failure: PASS\n";


    // Test 3: Assignment failure during pop.

    queue.push(item);

    TestItem::fail_copy = true;

    expect_exception([&]() {

        queue.pop();
    });

    TestItem::fail_copy = false;

    require(queue.size() == 1);

    require(queue.pop().value == 42);

    std::cout
        << "Pop assignment failure: PASS\n";


    // Test 4: Callback failure after removal.

    queue.push(item);

    expect_exception([&]() {

        queue.pop_with_size(
            [](const TestItem&, std::size_t) {

                throw std::runtime_error(
                    "Simulated callback failure"
                );
            }
        );
    });

    require(queue.size() == 0);

    queue.push(item);

    require(queue.pop().value == 42);

    require(queue.size() == 0);

    std::cout
        << "Pop callback failure: PASS\n";

    std::cout
        << "All queue exception tests passed!\n";

    return 0;
}
