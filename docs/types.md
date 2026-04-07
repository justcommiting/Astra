# Types

Astra supports custom type definitions including structs, classes with inheritance, and traits.

## Structs

Structs are simple data containers with named fields.

### Defining Structs

```astra
struct Point {
    x: float
    y: float
}
```

### Creating Instances

```astra
let p1 = Point(3.0, 4.0)
let p2 = Point(0.0, 0.0)
```

### Accessing Fields

```astra
let p = Point(10.0, 20.0)

print(p.x)  // 10.0
print(p.y)  // 20.0
```

### Struct Examples

```astra
struct Person {
    name: string
    age: int
}

let alice = Person("Alice", 30)
let bob = Person("Bob", 25)

print(alice.name + " is " + str(alice.age) + " years old")
// Output: Alice is 30 years old
```

```astra
struct Rectangle {
    width: float
    height: float
}

fn area(rect: Rectangle) -> float {
    return rect.width * rect.height
}

fn perimeter(rect: Rectangle) -> float {
    return 2 * (rect.width + rect.height)
}

let r = Rectangle(5.0, 3.0)
print("Area: " + str(area(r)))        // Area: 15.0
print("Perimeter: " + str(perimeter(r)))  // Perimeter: 16.0
```

## Classes

Classes support methods and inheritance.

### Defining Classes

```astra
class Animal {
    name: string
    
    fn speak(self) -> string {
        return "..."
    }
}
```

### Creating Instances

```astra
let animal = Animal("Generic")
print(animal.name)    // Generic
print(animal.speak()) // ...
```

### Methods

Methods are functions defined inside a class that take `self` as the first parameter:

```astra
class Counter {
    value: int
    
    fn increment(self) -> int {
        return self.value + 1
    }
    
    fn decrement(self) -> int {
        return self.value - 1
    }
    
    fn is_zero(self) -> bool {
        return self.value == 0
    }
}

let c = Counter(5)
print(c.increment())  // 6
print(c.decrement())  // 4
print(c.is_zero())    // false
```

### Inheritance

Use `:` to inherit from a parent class:

```astra
class Animal {
    name: string
    
    fn speak(self) -> string {
        return "..."
    }
}

class Dog : Animal {
    fn speak(self) -> string {
        return "Woof!"
    }
}

class Cat : Animal {
    fn speak(self) -> string {
        return "Meow!"
    }
}

let dog = Dog("Buddy")
let cat = Cat("Whiskers")

print(dog.name + " says: " + dog.speak())  // Buddy says: Woof!
print(cat.name + " says: " + cat.speak())  // Whiskers says: Meow!
```

### Method Override

Child classes can override parent methods:

```astra
class Shape {
    fn area(self) -> float {
        return 0.0
    }
    
    fn describe(self) -> string {
        return "A shape"
    }
}

class Circle : Shape {
    radius: float
    
    fn area(self) -> float {
        return 3.14159 * self.radius * self.radius
    }
    
    fn describe(self) -> string {
        return "A circle with radius " + str(self.radius)
    }
}

let circle = Circle(5.0)
print(circle.describe())  // A circle with radius 5.0
print("Area: " + str(circle.area()))  // Area: 78.53975
```

## Traits

Traits define interfaces that types can implement.

### Defining Traits

```astra
trait Drawable {
    fn draw(self)
    
    // Traits can have default implementations
    fn visible(self) -> bool {
        return true
    }
}
```

### Implementing Traits

Use `impl` to implement a trait for a type:

```astra
struct Circle {
    radius: float
}

impl Drawable for Circle {
    fn draw(self) {
        print("Drawing circle with radius " + str(self.radius))
    }
}

let c = Circle(5.0)
c.draw()  // Drawing circle with radius 5.0
```

### Class Trait Declarations

Classes can declare implemented traits directly in the class header.

```astra
trait Drawable {
    fn draw(self)
}

trait Speakable {
    fn speak(self) -> string
}

class Animal {
    name: string
}

// Base class first, then traits
class Dog : Animal impl Drawable, Speakable {
    fn draw(self) {
        print("Drawing dog")
    }

    fn speak(self) -> string {
        return "Woof!"
    }
}

// Traits first, then base class
class Cat impl Drawable, Speakable : Animal {
    fn draw(self) {
        print("Drawing cat")
    }

    fn speak(self) -> string {
        return "Meow!"
    }
}
```

### Multiple Traits

A type can implement multiple traits:

```astra
trait Printable {
    fn to_string(self) -> string
}

trait Comparable {
    fn equals(self, other: Point) -> bool
}

struct Point {
    x: float
    y: float
}

impl Printable for Point {
    fn to_string(self) -> string {
        return "(" + str(self.x) + ", " + str(self.y) + ")"
    }
}

impl Comparable for Point {
    fn equals(self, other: Point) -> bool {
        return self.x == other.x and self.y == other.y
    }
}

let p = Point(3.0, 4.0)
print(p.to_string())  // (3.0, 4.0)
```

### Trait with Default Implementation

Traits can provide default implementations that can be overridden:

```astra
trait Greetable {
    fn name(self) -> string
    
    // Default implementation using name()
    fn greet(self) -> string {
        return "Hello, " + self.name() + "!"
    }
}

struct User {
    username: string
}

impl Greetable for User {
    fn name(self) -> string {
        return self.username
    }
    // greet() uses the default implementation
}

let user = User("Alice")
print(user.greet())  // Hello, Alice!
```

## Type Patterns

### Value Objects

Structs are great for representing immutable value objects:

```astra
struct Money {
    amount: float
    currency: string
}

fn add_money(a: Money, b: Money) -> Money {
    if a.currency != b.currency {
        print("Cannot add different currencies!")
        return a
    }
    return Money(a.amount + b.amount, a.currency)
}

let price = Money(10.00, "USD")
let tax = Money(0.80, "USD")
let total = add_money(price, tax)
print(str(total.amount) + " " + total.currency)  // 10.8 USD
```

### Entity Classes

Classes work well for entities with behavior:

```astra
class BankAccount {
    owner: string
    balance: float
    
    fn deposit(self, amount: float) -> float {
        return self.balance + amount
    }
    
    fn withdraw(self, amount: float) -> float {
        if amount > self.balance {
            print("Insufficient funds!")
            return self.balance
        }
        return self.balance - amount
    }
    
    fn display(self) {
        print(self.owner + "'s account: $" + str(self.balance))
    }
}

let account = BankAccount("Alice", 100.0)
account.display()  // Alice's account: $100.0
```

### Polymorphism with Traits

Use traits for polymorphic behavior:

```astra
trait Area {
    fn area(self) -> float
}

struct Square {
    side: float
}

struct Rectangle {
    width: float
    height: float
}

impl Area for Square {
    fn area(self) -> float {
        return self.side * self.side
    }
}

impl Area for Rectangle {
    fn area(self) -> float {
        return self.width * self.height
    }
}

let sq = Square(4.0)
let rect = Rectangle(3.0, 5.0)

print("Square area: " + str(sq.area()))      // 16.0
print("Rectangle area: " + str(rect.area())) // 15.0
```

## Best Practices

### Use Structs for Data

```astra
// Good: Simple data container
struct Config {
    host: string
    port: int
    debug: bool
}
```

### Use Classes for Behavior

```astra
// Good: Entity with methods
class Server {
    config: Config
    
    fn start(self) {
        print("Starting server on " + self.config.host)
    }
    
    fn stop(self) {
        print("Stopping server")
    }
}
```

### Use Traits for Abstraction

```astra
// Good: Define interface for multiple implementations
trait Logger {
    fn log(self, message: string)
}

struct ConsoleLogger {}
struct FileLogger { path: string }

impl Logger for ConsoleLogger {
    fn log(self, message: string) {
        print("[CONSOLE] " + message)
    }
}

impl Logger for FileLogger {
    fn log(self, message: string) {
        append_file(self.path, message + "\n")
    }
}
```

---

[← Data Structures](data-structures.md) | [Modules →](modules.md)
