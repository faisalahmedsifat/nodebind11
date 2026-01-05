const { Circle, Rectangle } = require('bindings')('shapes_addon');

console.log("🔺 NodeBind11 Shapes Example");
console.log("============================");

// Circle
const c = new Circle(10.0);
console.log(`Circle(10.0) Area: ${c.area().toFixed(2)}`);
if (Math.abs(c.area() - 314.16) > 0.1) throw new Error("Circle Area Failed");

c.radius = 5.0;
console.log(`Circle(5.0) Area: ${c.area().toFixed(2)}`);

// Rectangle
const r = new Rectangle(10.0, 5.0);
console.log(`Rectangle(10, 5) Area: ${r.area()}`);
if (r.area() !== 50) throw new Error("Rectangle Area Failed");

r.width = 20;
console.log(`Rectangle(20, 5) Area: ${r.area()}`);
if (r.area() !== 100) throw new Error("Rectangle Resize Failed");

console.log("\n✅ Shapes works!");
