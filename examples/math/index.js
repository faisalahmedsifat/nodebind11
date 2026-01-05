const { Math } = require('bindings')('math_addon');

console.log("🧮 NodeBind11 Math Example");
console.log("==========================");

const m = new Math();

console.log(`Initial Multiplier: ${m.multiplier}`);
console.log(`Add(10, 5): ${m.add(10, 5)}`); // Should be 15

console.log("\nChanging multiplier to 2.0...");
m.multiplier = 2.0;

console.log(`New Multiplier: ${m.multiplier}`);
console.log(`Add(10, 5): ${m.add(10, 5)}`); // Should be 30
console.log(`Subtract(10, 5): ${m.subtract(10, 5)}`); // Should be 10

if (m.add(10, 5) !== 30) {
    throw new Error("Math verification failed!");
}

console.log("\n✅ Math works!");
