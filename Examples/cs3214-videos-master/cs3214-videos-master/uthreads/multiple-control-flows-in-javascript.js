
function *control_flow_1() {
  for (let i = 0; i < 10; i++) {
    console.log(`thread 1 ${3*i}`)
    yield
  }
}

function *control_flow_2() {
  for (let i = 0; i < 6; i++) {
    console.log(`thread 2 ${5*i}`)
    yield
  }
}

// create 2 flows
let flows = [control_flow_1(), 
             control_flow_2()]

// run them to exhaustion
while (flows.length > 0)
  for (let i = 0; i < flows.length; i++)
    if (flows[i].next().done)
      flows.splice(i, 1);   // remove i'th elem
