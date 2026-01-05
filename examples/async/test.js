const { AsyncRunner } = require('bindings')('async_addon');

console.log("=== NodeBind11 ThreadSafeCallback Example ===\n");

const runner = new AsyncRunner();

// Test 1: Single async task
console.log("1. Running async task (50ms work)...");
console.log("   Main thread continues immediately!");

runner.runAsync(50, (result) => {
    console.log(`   ✓ Async callback received: ${result}`);
    runTest2();
});

// Test 2: Batch of parallel tasks
function runTest2() {
    console.log("\n2. Running batch of 5 parallel tasks...");

    let completed = 0;
    runner.runBatch(5, 20, (taskId, value) => {
        console.log(`   Task ${taskId} completed with value ${value}`);
        completed++;

        if (completed === 5) {
            console.log("   ✓ All batch tasks completed!");
            runTest3();
        }
    });
}

// Test 3: Non-blocking callback
function runTest3() {
    console.log("\n3. Testing non-blocking callback...");

    runner.runNonBlocking(42, (result) => {
        console.log(`   ✓ Non-blocking callback: ${result}`);
        console.log("\n✅ ThreadSafeCallback example completed!");
    });

    console.log("   Main thread didn't wait for callback!");
}
