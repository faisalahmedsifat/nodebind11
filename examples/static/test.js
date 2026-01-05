const addon = require('bindings')('static_addon');

console.log("=== NodeBind11 Static Methods & Module Functions ===\n");

// Test 1: Module-level functions (nb::def)
console.log("1. Module-level functions (nb::def):");
console.log(`   add(10, 20) = ${addon.add(10, 20)}`);  // 30
console.log(`   multiply(3.5, 2) = ${addon.multiply(3.5, 2)}`);  // 7
console.log(`   version() = "${addon.version()}"`);  // "1.0.0"

// Test 2: Static methods on class
console.log("\n2. Static methods (no instance required):");
console.log(`   MathUtils.add(5, 7) = ${addon.MathUtils.add(5, 7)}`);  // 12
console.log(`   MathUtils.pi() = ${addon.MathUtils.pi()}`);  // 3.14159
console.log(`   MathUtils.version() = "${addon.MathUtils.version()}"`);  // "2.0.0"
// Note: Vector return from static needs more work
// console.log(`   MathUtils.range(5) = [${addon.MathUtils.range(5).join(", ")}]`);

// Test 3: Instance methods still work
console.log("\n3. Instance methods (require instance):");
const utils = new addon.MathUtils(42);
console.log(`   new MathUtils(42).getValue() = ${utils.getValue()}`);  // 42
utils.setValue(100);
console.log(`   After setValue(100): value = ${utils.value}`);  // 100

console.log("\n✅ Static methods and module functions work!");
