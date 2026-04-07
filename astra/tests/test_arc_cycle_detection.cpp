/**
 * test_arc_cycle_detection.cpp - Unit tests for ARC cycle detection
 *
 * Standalone tests without Catch2 dependency.
 */

#include "runtime/Value.hpp"
#include <iostream>
#include <cassert>
#include <string>

using namespace astra;

int tests_run = 0;
int tests_passed = 0;

#define TEST(name) void name()
#define RUN_TEST(name) do { \
    tests_run++; \
    std::cout << "Running " << #name << "... "; \
    try { \
        name(); \
        tests_passed++; \
        std::cout << "PASSED\n"; \
    } catch (const std::exception& e) { \
        std::cout << "FAILED: " << e.what() << "\n"; \
    } catch (...) { \
        std::cout << "FAILED: Unknown exception\n"; \
    } \
} while(0)

#define ASSERT_TRUE(expr) do { if (!(expr)) throw std::runtime_error("Assertion failed: " #expr); } while(0)
#define ASSERT_FALSE(expr) do { if (expr) throw std::runtime_error("Assertion failed: !" #expr); } while(0)
#define ASSERT_EQ(a, b) do { if ((a) != (b)) throw std::runtime_error("Assertion failed: " #a " == " #b); } while(0)

TEST(test_arcobject_refcount) {
    auto* obj = new StringObject("test");
    ASSERT_EQ(obj->getRefCount(), 1);

    obj->retain();
    ASSERT_EQ(obj->getRefCount(), 2);

    bool shouldDelete = obj->release();
    ASSERT_FALSE(shouldDelete);

    shouldDelete = obj->release();
    ASSERT_TRUE(shouldDelete);
    delete obj;
}

TEST(test_arcptr_basic) {
    ArcPtr<StringObject> ptr1(new StringObject("obj1"));
    ASSERT_EQ(ptr1->getRefCount(), 1);

    {
        ArcPtr<StringObject> ptr2 = ptr1;
        ASSERT_EQ(ptr1->getRefCount(), 2);
        ASSERT_EQ(ptr2->getRefCount(), 2);
    }
    ASSERT_EQ(ptr1->getRefCount(), 1);
}

TEST(test_cycledetector_singleton) {
    auto& detector = CycleDetector::instance();
    ASSERT_EQ(detector.trackedCount(), 0);
}

TEST(test_cycle_registration) {
    auto* obj = new StringObject("tracked");
    {
        CycleRegistration reg(obj);
        ASSERT_EQ(CycleDetector::instance().trackedCount(), 1);
    }
    ASSERT_EQ(CycleDetector::instance().trackedCount(), 0);
    delete obj;
}

TEST(test_cycle_registration_multiple_objects) {
    auto* obj1 = new StringObject("one");
    auto* obj2 = new StringObject("two");

    ASSERT_EQ(CycleDetector::instance().trackedCount(), 0);

    {
        CycleRegistration reg1(obj1);
        ASSERT_EQ(CycleDetector::instance().trackedCount(), 1);

        {
            CycleRegistration reg2(obj2);
            ASSERT_EQ(CycleDetector::instance().trackedCount(), 2);
        }

        ASSERT_EQ(CycleDetector::instance().trackedCount(), 1);
    }

    ASSERT_EQ(CycleDetector::instance().trackedCount(), 0);

    delete obj1;
    delete obj2;
}

TEST(test_arcptr_assignment_updates_refcounts) {
    auto first = makeArc<StringObject>("first");
    auto second = makeArc<StringObject>("second");

    ArcPtr<StringObject> alias = first;
    ASSERT_EQ(first->getRefCount(), 2);
    ASSERT_EQ(second->getRefCount(), 1);

    alias = second;

    ASSERT_EQ(first->getRefCount(), 1);
    ASSERT_EQ(second->getRefCount(), 2);
}

TEST(test_array_children) {
    auto innerArray = makeArc<ArrayObject>();
    auto outerArray = makeArc<ArrayObject>();

    outerArray->mutableElements().push_back(Value(innerArray));

    auto children = outerArray->getChildren();
    ASSERT_EQ(children.size(), 1);
}

TEST(test_map_children) {
    auto mapObj = makeArc<MapObject>();
    auto arrayObj = makeArc<ArrayObject>();

    mapObj->set("data", Value(arrayObj));

    auto children = mapObj->getChildren();
    ASSERT_EQ(children.size(), 1);
}

TEST(test_string_no_children) {
    auto strObj = makeArc<StringObject>("hello");
    auto children = strObj->getChildren();
    ASSERT_EQ(children.size(), 0);
}

TEST(test_nested_array_children) {
    auto innermost = makeArc<ArrayObject>();
    auto middle = makeArc<ArrayObject>();
    auto outer = makeArc<ArrayObject>();

    middle->mutableElements().push_back(Value(innermost));
    outer->mutableElements().push_back(Value(middle));

    auto children = outer->getChildren();
    ASSERT_EQ(children.size(), 1);

    auto grandchildren = middle->getChildren();
    ASSERT_EQ(grandchildren.size(), 1);
}

TEST(test_nested_map_children) {
    auto innerMap = makeArc<MapObject>();
    auto outerMap = makeArc<MapObject>();

    outerMap->set("inner", Value(innerMap));

    auto children = outerMap->getChildren();
    ASSERT_EQ(children.size(), 1);
}

TEST(test_mixed_children) {
    auto container = makeArc<MapObject>();
    auto arr = makeArc<ArrayObject>();
    auto innerMap = makeArc<MapObject>();

    container->set("array", Value(arr));
    container->set("map", Value(innerMap));

    auto children = container->getChildren();
    ASSERT_EQ(children.size(), 2);
}

TEST(test_array_children_ignore_primitives) {
    auto array = makeArc<ArrayObject>();
    auto child = makeArc<StringObject>("child");

    array->mutableElements().push_back(Value(static_cast<int64_t>(42)));
    array->mutableElements().push_back(Value(child));
    array->mutableElements().push_back(Value(static_cast<int64_t>(99)));

    auto children = array->getChildren();
    ASSERT_EQ(children.size(), 1);
}

TEST(test_map_children_ignore_primitives) {
    auto mapObj = makeArc<MapObject>();
    auto child = makeArc<ArrayObject>();

    mapObj->set("number", Value(static_cast<int64_t>(7)));
    mapObj->set("child", Value(child));

    auto children = mapObj->getChildren();
    ASSERT_EQ(children.size(), 1);
}

TEST(test_function_no_children) {
    auto fnObj = makeArc<FunctionObject>(
        [](const std::vector<Value>&) -> Value { return Value(); },
        "test_fn"
    );
    auto children = fnObj->getChildren();
    ASSERT_EQ(children.size(), 0);
}

TEST(test_copy_on_write) {
    auto ptr1 = makeArc<ArrayObject>();
    ptr1->mutableElements().push_back(Value(static_cast<int64_t>(1)));
    ptr1->mutableElements().push_back(Value(static_cast<int64_t>(2)));

    ASSERT_EQ(ptr1->getRefCount(), 1);

    ArcPtr<ArrayObject> ptr2 = ptr1;
    ASSERT_EQ(ptr1->getRefCount(), 2);

    auto ptr3 = ptr1.copyOnWrite<ArrayObject>();
    ASSERT_TRUE(ptr3);
    ASSERT_TRUE(ptr3.get() != ptr1.get());
    ASSERT_EQ(ptr3->getRefCount(), 1);
}

TEST(test_copy_on_write_preserves_array_contents) {
    auto original = makeArc<ArrayObject>();
    original->mutableElements().push_back(Value(static_cast<int64_t>(1)));
    original->mutableElements().push_back(Value(static_cast<int64_t>(2)));

    ArcPtr<ArrayObject> shared = original;
    auto copy = original.copyOnWrite<ArrayObject>();

    ASSERT_TRUE(copy);
    ASSERT_TRUE(copy.get() != original.get());
    ASSERT_EQ(copy->mutableElements().size(), 2);
    ASSERT_EQ(copy->mutableElements()[0].asInt(), 1);
    ASSERT_EQ(copy->mutableElements()[1].asInt(), 2);

    copy->mutableElements().push_back(Value(static_cast<int64_t>(3)));

    ASSERT_EQ(copy->mutableElements().size(), 3);
    ASSERT_EQ(original->mutableElements().size(), 2);
}

TEST(test_function_copy_on_write_clones) {
    auto fn1 = makeArc<FunctionObject>(
        [](const std::vector<Value>& args) -> Value {
            return Value(static_cast<int64_t>(args.size()));
        },
        "count_args",
        true
    );

    ArcPtr<FunctionObject> fn2 = fn1;
    ASSERT_EQ(fn1->getRefCount(), 2);

    auto fn3 = fn1.copyOnWrite<FunctionObject>();
    ASSERT_TRUE(fn3);
    ASSERT_TRUE(fn3.get() != fn1.get());
    ASSERT_EQ(fn3->getRefCount(), 1);
    ASSERT_EQ(fn1->getRefCount(), 2);
    ASSERT_EQ(fn3->name(), "count_args");
    ASSERT_TRUE(fn3->isAsync());

    std::vector<Value> args = {Value(static_cast<int64_t>(1)), Value(static_cast<int64_t>(2))};
    Value result = fn3->call(args);
    ASSERT_EQ(result.type(), Value::Type::Int);
    ASSERT_EQ(result.asInt(), 2);
}

TEST(test_function_copy_on_write_preserves_independent_callable) {
    auto fn1 = makeArc<FunctionObject>(
        [](const std::vector<Value>& args) -> Value {
            int64_t sum = 0;
            for (const auto& arg : args) {
                sum += arg.asInt();
            }
            return Value(sum);
        },
        "sum_args"
    );

    ArcPtr<FunctionObject> fn2 = fn1;
    auto fn3 = fn1.copyOnWrite<FunctionObject>();

    ASSERT_TRUE(fn3);
    ASSERT_TRUE(fn3.get() != fn1.get());
    ASSERT_EQ(fn1->getRefCount(), 2);
    ASSERT_EQ(fn3->getRefCount(), 1);
    ASSERT_EQ(fn3->name(), "sum_args");

    std::vector<Value> args = {
        Value(static_cast<int64_t>(3)),
        Value(static_cast<int64_t>(4)),
        Value(static_cast<int64_t>(5))
    };

    ASSERT_EQ(fn1->call(args).asInt(), 12);
    ASSERT_EQ(fn3->call(args).asInt(), 12);
}

TEST(test_function_copy_on_write_unique_retains_owner) {
    auto fn = makeArc<FunctionObject>(
        [](const std::vector<Value>&) -> Value {
            return Value(static_cast<int64_t>(123));
        },
        "stable_fn"
    );

    ASSERT_EQ(fn->getRefCount(), 1);

    {
        auto alias = fn.copyOnWrite<FunctionObject>();
        ASSERT_TRUE(alias);
        ASSERT_TRUE(alias.get() == fn.get());
        ASSERT_EQ(fn->getRefCount(), 2);
        ASSERT_EQ(alias->call({}).asInt(), 123);
    }

    ASSERT_EQ(fn->getRefCount(), 1);
    ASSERT_EQ(fn->call({}).asInt(), 123);
}

int main() {
    std::cout << "=== ARC Cycle Detection Tests ===\n\n";

    RUN_TEST(test_arcobject_refcount);
    RUN_TEST(test_arcptr_basic);
    RUN_TEST(test_cycledetector_singleton);
    RUN_TEST(test_cycle_registration);
    RUN_TEST(test_cycle_registration_multiple_objects);
    RUN_TEST(test_arcptr_assignment_updates_refcounts);
    RUN_TEST(test_array_children);
    RUN_TEST(test_map_children);
    RUN_TEST(test_string_no_children);
    RUN_TEST(test_nested_array_children);
    RUN_TEST(test_nested_map_children);
    RUN_TEST(test_mixed_children);
    RUN_TEST(test_array_children_ignore_primitives);
    RUN_TEST(test_map_children_ignore_primitives);
    RUN_TEST(test_function_no_children);
    RUN_TEST(test_copy_on_write);
    RUN_TEST(test_copy_on_write_preserves_array_contents);
    RUN_TEST(test_function_copy_on_write_clones);
    RUN_TEST(test_function_copy_on_write_preserves_independent_callable);
    RUN_TEST(test_function_copy_on_write_unique_retains_owner);

    std::cout << "\n=== Results ===\n";
    std::cout << "Passed: " << tests_passed << "/" << tests_run << "\n";

    return (tests_passed == tests_run) ? 0 : 1;
}