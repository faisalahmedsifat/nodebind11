const { Status, Color, Task } = require('bindings')('enums_addon');

console.log("=== NodeBind11 Enums Example ===\n");

// Test enum values
console.log("Status enum:");
console.log("  Status.Pending =", Status.Pending);  // 0
console.log("  Status.Active =", Status.Active);    // 1
console.log("  Status.Completed =", Status.Completed); // 2
console.log("  Status.Failed =", Status.Failed);    // 3

console.log("\nColor enum:");
console.log("  Color.Red =", Color.Red);      // 0
console.log("  Color.Green =", Color.Green);  // 1
console.log("  Color.Blue =", Color.Blue);    // 2

// Reverse mapping (number -> name)
console.log("\nReverse mapping:");
console.log("  Status[1] =", Status[1]);  // "Active"
console.log("  Color[2] =", Color[2]);    // "Blue"

// Use with a class
console.log("\nTask class with enum:");
const task = new Task();
console.log("  Initial status:", task.getStatusName());  // "Pending"

task.setStatus(Status.Active);
console.log("  After setStatus(Status.Active):", task.getStatusName());  // "Active"

task.setStatus(Status.Completed);
console.log("  After setStatus(Status.Completed):", task.getStatusName());  // "Completed"

console.log("\n✅ Enums example completed!");
