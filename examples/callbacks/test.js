const { Button, EventEmitter } = require('bindings')('callbacks_addon');

console.log("=== NodeBind11 Callbacks Example ===\n");

// Test 1: Simple callback (no args)
console.log("1. Simple onClick callback:");
const btn = new Button();
btn.onClick(() => {
    console.log("   Button was clicked!");
});

// Test 2: Callback with arguments
console.log("\n2. onHover callback with coordinates:");
btn.onHover((x, y) => {
    console.log(`   Mouse hovered at (${x}, ${y})`);
});

// Test 3: Callback with return value
console.log("\n3. compute() with return value:");
const result = btn.compute((a, b) => {
    console.log(`   Computing ${a} + ${b}...`);
    return a + b;
});
console.log(`   Result: ${result}`);

// Test 4: Callback that transforms data
console.log("\n4. transform() array with callback:");
const data = [1.0, 2.0, 3.0, 4.0, 5.0];
const squared = btn.transform(data, x => x * x);
console.log(`   Input:  [${data.join(", ")}]`);
console.log(`   Output: [${squared.join(", ")}]`);

// Test 5: Event emitter pattern
console.log("\n5. EventEmitter pattern:");
const emitter = new EventEmitter();

emitter.setOnMessage(msg => {
    console.log(`   Message received: "${msg}"`);
});

emitter.setOnError((code, msg) => {
    console.log(`   Error ${code}: ${msg}`);
});

emitter.emit("Hello from C++!");
emitter.emitError(404, "Not found");

console.log("\n✅ Callbacks example completed!");
