# Each must appear, in this order. The numbers of the pings show that nothing else was sent.
set(expected
    "move [a-h][1-8][a-h][1-8]\ntellusererror Illegal position\nIllegal move: d2d4\npong 1"
    "\nIllegal move: g1f3\npong 2"
    "\nError .illegal position.: go\npong 3"
    "\nIllegal move: d2d4\nError .illegal position.: playother\npong 4"
    "\nmove a1a8\n1-0 {White mates}\npong 5"
)
